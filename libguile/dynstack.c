/* Copyright 2012-2013,2018,2025
     Free Software Foundation, Inc.

   This file is part of Guile.

   Guile is free software: you can redistribute it and/or modify it
   under the terms of the GNU Lesser General Public License as published
   by the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   Guile is distributed in the hope that it will be useful, but WITHOUT
   ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
   FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public
   License for more details.

   You should have received a copy of the GNU Lesser General Public
   License along with Guile.  If not, see
   <https://www.gnu.org/licenses/>.  */




#ifdef HAVE_CONFIG_H
# include <config.h>
#endif

#include <assert.h>

#ifndef _WIN64
#include <setjmp.h>
#else
#include "setjump-win.h"
#endif

#include "control.h"
#include "eval.h"
#include "fluids-internal.h"
#include "variable.h"
#include "threads-internal.h"
#include "trace.h"

#include "dynstack.h"




#define PROMPT_WORDS 6
#define PROMPT_KEY_LOC(top) ((SCM*)(top))
#define PROMPT_KEY(top) (*PROMPT_KEY_LOC(top))
#define PROMPT_FP(top) ((ptrdiff_t) ((top)[1]))
#define SET_PROMPT_FP(top, fp) do { top[1] = (scm_t_bits)(fp); } while (0)
#define PROMPT_SP(top) ((ptrdiff_t) ((top)[2]))
#define SET_PROMPT_SP(top, sp) do { top[2] = (scm_t_bits)(sp); } while (0)
#define PROMPT_VRA(top) ((uint32_t *) ((top)[3]))
#define PROMPT_MRA(top) ((uint8_t *) ((top)[4]))
#define PROMPT_JMPBUF(top) ((jmp_buf *) ((top)[5]))

#define WINDER_WORDS 2
#define WINDER_PROC(top) ((scm_t_guard) ((top)[0]))
#define WINDER_DATA_LOC(top) ((void **) ((top) + 1))
#define WINDER_DATA(top) (*WINDER_DATA_LOC(top))

#define DYNWIND_WORDS 2
#define DYNWIND_ENTER_LOC(top) ((SCM*)(top))
#define DYNWIND_LEAVE_LOC(top) ((SCM*)(top) + 1)
#define DYNWIND_ENTER(top) (*DYNWIND_ENTER_LOC(top))
#define DYNWIND_LEAVE(top) (*DYNWIND_LEAVE_LOC(top))

#define WITH_FLUID_WORDS 2
#define WITH_FLUID_FLUID_LOC(top) ((SCM*)(top))
#define WITH_FLUID_VALUE_BOX_LOC(top) ((SCM*)(top) + 1)
#define WITH_FLUID_FLUID(top) (*WITH_FLUID_FLUID_LOC(top))
#define WITH_FLUID_VALUE_BOX(top) (*WITH_FLUID_VALUE_BOX_LOC(top))

#define DYNAMIC_STATE_WORDS 1
#define DYNAMIC_STATE_STATE_BOX_LOC(top) ((SCM*)(top))
#define DYNAMIC_STATE_STATE_BOX(top) (*DYNAMIC_STATE_STATE_BOX_LOC(top))




static void
copy_scm_t_bits (scm_t_bits *dst, scm_t_bits *src, size_t n)
{
  size_t i;

  for (i = 0; i < n; i++)
    dst[i] = src[i];
}

static void
clear_scm_t_bits (scm_t_bits *items, size_t n)
{
  size_t i;

  for (i = 0; i < n; i++)
    items[i] = 0;
}

/* Ensure space for N additional words.  */
static void
dynstack_ensure_space (scm_t_dynstack *dynstack, size_t n)
{
  size_t capacity = scm_dynstack_capacity (dynstack);
  size_t height = scm_dynstack_height (dynstack);

  n += SCM_DYNSTACK_HEADER_LEN;

  if (capacity < height + n)
    {
      scm_t_bits *old_base = dynstack->base;
      while (capacity < height + n)
        capacity = (capacity < 4) ? 8 : (capacity * 2);

      dynstack->base = scm_malloc (capacity * sizeof(scm_t_bits));
      dynstack->top = dynstack->base + height;
      dynstack->limit = dynstack->base + capacity;

      copy_scm_t_bits (dynstack->base, old_base, height);
      clear_scm_t_bits (dynstack->base + height, capacity - height);
      free (old_base);
    }
}

void
scm_dynstack_init_for_thread (scm_t_dynstack *dynstack)
{
  dynstack->tag = -1;
  dynstack->base = NULL;
  dynstack->limit = NULL;
  dynstack->top = NULL;
  dynstack_ensure_space (dynstack, 1000);
  dynstack->top += SCM_DYNSTACK_HEADER_LEN;
}

void
scm_trace_dynstack (struct scm_dynstack *dynstack,
                    void (*trace) (struct gc_edge edge,
                                   struct gc_heap *heap,
                                   void *trace_data),
                    struct gc_heap *heap, void *trace_data)
{
  if (dynstack->tag != -1) {
    /* If the tag is set, this is a snapshot.  If the snapshot is
       evacuated, we need to relocate our interior pointers.  */
    ptrdiff_t reloc = dynstack->inline_storage - dynstack->base;
    dynstack->base += reloc;
    dynstack->limit += reloc;
    dynstack->top += reloc;
  }

  for (scm_t_bits *walk = scm_dynstack_prev (dynstack->top);
       walk;
       walk = scm_dynstack_prev (walk))
    {
      scm_t_bits tag = scm_dynstack_tag (walk);

      switch (scm_dynstack_tag_type (tag))
        {
        case SCM_DYNSTACK_TYPE_FRAME:
          break;
        case SCM_DYNSTACK_TYPE_UNWINDER:
        case SCM_DYNSTACK_TYPE_REWINDER:
          if (scm_dynstack_tag_flags (tag) & SCM_F_DYNSTACK_WINDER_MANAGED)
            trace (gc_edge (WINDER_DATA_LOC (walk)), heap, trace_data);
          break;
        case SCM_DYNSTACK_TYPE_WITH_FLUID:
          trace (gc_edge (WITH_FLUID_FLUID_LOC (walk)), heap, trace_data);
          trace (gc_edge (WITH_FLUID_VALUE_BOX_LOC (walk)), heap, trace_data);
          break;
        case SCM_DYNSTACK_TYPE_PROMPT:
          trace (gc_edge (PROMPT_KEY_LOC (walk)), heap, trace_data);
          // No need to trace the jmpbuf; either:
          //   1. the prompt is active and thus the jmpbuf is on the
          //      stack and traced conservatively already
          //   2. the dynstack is part of a delimited continuation, in
          //      which case the jmpbuf is garbage and will be rewound
          //      if the dynstack is reinstated
          //   2. the dynstack is part of an undelimited continuation, in
          //      which case the jmpbuf is conservatively marked as part
          //      of the associated continuation
          break;
        case SCM_DYNSTACK_TYPE_DYNWIND:
          trace (gc_edge (DYNWIND_ENTER_LOC (walk)), heap, trace_data);
          trace (gc_edge (DYNWIND_LEAVE_LOC (walk)), heap, trace_data);
          break;
        case SCM_DYNSTACK_TYPE_DYNAMIC_STATE:
          trace (gc_edge (DYNAMIC_STATE_STATE_BOX_LOC (walk)), heap, trace_data);
          break;
        default:
          abort ();
        }
    }
}

struct trace_pinned_trampoline
{
  void (*trace_pinned) (struct gc_ref ref,
                        struct gc_heap *heap,
                        void *trace_data);
  void *trace_data;
};

static void
trace_pinned_trampoline (struct gc_edge edge,
                         struct gc_heap *heap,
                         void *trace_data)
{
  struct trace_pinned_trampoline *data = trace_data;
  return data->trace_pinned (gc_edge_ref (edge), heap, data->trace_data);
}

void
scm_trace_dynstack_roots (struct scm_dynstack *dynstack,
                          void (*trace_pinned) (struct gc_ref ref,
                                                struct gc_heap *heap,
                                                void *trace_data),
                          struct gc_heap *heap, void *trace_data)
{
  struct trace_pinned_trampoline data = { trace_pinned, trace_data };
  return scm_trace_dynstack (dynstack, trace_pinned_trampoline, heap, &data);
}

static inline scm_t_bits *
push_dynstack_entry_unchecked (scm_t_dynstack *dynstack,
                               scm_t_dynstack_item_type type,
                               scm_t_bits flags, size_t len)
{
  scm_t_bits *ret = dynstack->top;

  scm_dynstack_set_tag (dynstack->top, scm_make_dynstack_tag (type, flags, len));
  dynstack->top += SCM_DYNSTACK_HEADER_LEN + len;
  scm_dynstack_set_tag (dynstack->top, 0);
  scm_dynstack_set_prev_offset (dynstack->top, SCM_DYNSTACK_HEADER_LEN + len);

  return ret;
}

static inline scm_t_bits *
push_dynstack_entry (scm_t_dynstack *dynstack,
                     scm_t_dynstack_item_type type,
                     scm_t_bits flags, size_t len)
{
  if (SCM_UNLIKELY (!scm_dynstack_has_space (dynstack, len)))
    dynstack_ensure_space (dynstack, len);
  return push_dynstack_entry_unchecked (dynstack, type, flags, len);
}
  
void
scm_dynstack_push_frame (scm_t_dynstack *dynstack,
                         scm_t_dynstack_frame_flags flags)
{
  push_dynstack_entry (dynstack, SCM_DYNSTACK_TYPE_FRAME, flags, 0);
}

void
scm_dynstack_push_rewinder (scm_t_dynstack *dynstack,
                            scm_t_dynstack_winder_flags flags,
                            scm_t_guard proc, void *data)
{
  scm_t_bits *words;

  words = push_dynstack_entry (dynstack, SCM_DYNSTACK_TYPE_REWINDER, flags,
                               WINDER_WORDS);
  words[0] = (scm_t_bits) proc;
  words[1] = (scm_t_bits) data;
}

void
scm_dynstack_push_unwinder (scm_t_dynstack *dynstack,
                            scm_t_dynstack_winder_flags flags,
                            scm_t_guard proc, void *data)
{
  scm_t_bits *words;

  words = push_dynstack_entry (dynstack, SCM_DYNSTACK_TYPE_UNWINDER, flags,
                               WINDER_WORDS);
  words[0] = (scm_t_bits) proc;
  words[1] = (scm_t_bits) data;
}

/* The fluid is stored on the stack, but the value has to be stored on the heap,
   so that all continuations that capture this dynamic scope capture the same
   binding.  */
void
scm_dynstack_push_fluid (scm_t_dynstack *dynstack, SCM fluid, SCM value,
                         scm_thread *thread)
{
  scm_t_bits *words;
  SCM value_box;

  if (SCM_UNLIKELY (!SCM_FLUID_P (fluid)))
    scm_wrong_type_arg ("with-fluid*", 0, fluid);

  value_box = scm_make_variable (value);

  words = push_dynstack_entry (dynstack, SCM_DYNSTACK_TYPE_WITH_FLUID, 0,
                               WITH_FLUID_WORDS);
  words[0] = SCM_UNPACK (fluid);
  words[1] = SCM_UNPACK (value_box);

  /* Go ahead and swap them.  */
  scm_swap_fluid (thread, fluid, value_box);
}

void
scm_dynstack_push_prompt (scm_t_dynstack *dynstack,
                          scm_t_dynstack_prompt_flags flags,
                          SCM key,
                          ptrdiff_t fp_offset, ptrdiff_t sp_offset,
                          uint32_t *vra, uint8_t *mra, jmp_buf *registers)
{
  scm_t_bits *words;

  words = push_dynstack_entry (dynstack, SCM_DYNSTACK_TYPE_PROMPT, flags,
                               PROMPT_WORDS);
  words[0] = SCM_UNPACK (key);
  words[1] = (scm_t_bits) fp_offset;
  words[2] = (scm_t_bits) sp_offset;
  words[3] = (scm_t_bits) vra;
  words[4] = (scm_t_bits) mra;
  words[5] = (scm_t_bits) registers;
}

void
scm_dynstack_push_dynwind (scm_t_dynstack *dynstack, SCM enter, SCM leave)
{
  scm_t_bits *words;

  words = push_dynstack_entry (dynstack, SCM_DYNSTACK_TYPE_DYNWIND, 0,
                               DYNWIND_WORDS);
  words[0] = SCM_UNPACK (enter);
  words[1] = SCM_UNPACK (leave);
}

static inline scm_t_bits
dynstack_pop (scm_t_dynstack *dynstack, scm_t_bits **words)
{
  scm_t_bits *prev = scm_dynstack_prev (dynstack->top);
  scm_t_bits tag;

  if (SCM_UNLIKELY (!prev))
    abort ();

  scm_dynstack_set_prev_offset (dynstack->top, 0);
  dynstack->top = prev;

  tag = scm_dynstack_tag (dynstack->top);
  scm_dynstack_set_tag (dynstack->top, 0);
  *words = dynstack->top;

  return tag;
}
  
void
scm_dynstack_push_dynamic_state (scm_t_dynstack *dynstack, SCM state,
                                 scm_t_dynamic_state *dynamic_state)
{
  scm_t_bits *words;
  SCM state_box;

  if (SCM_UNLIKELY (scm_is_false (scm_dynamic_state_p (state))))
    scm_wrong_type_arg ("with-dynamic-state", 0, state);

  state_box = scm_make_variable (scm_set_current_dynamic_state (state));
  words = push_dynstack_entry (dynstack, SCM_DYNSTACK_TYPE_DYNAMIC_STATE, 0,
                               DYNAMIC_STATE_WORDS);
  words[0] = SCM_UNPACK (state_box);
}

void
scm_dynstack_pop (scm_t_dynstack *dynstack)
{
  scm_t_bits tag, *words;
  tag = dynstack_pop (dynstack, &words);
  clear_scm_t_bits (words, scm_dynstack_tag_len (tag));
}
  
scm_t_dynstack *
scm_dynstack_capture_all (scm_t_dynstack *dynstack)
{
  return scm_dynstack_capture (dynstack, scm_dynstack_first (dynstack));
}

scm_t_dynstack *
scm_dynstack_capture (scm_t_dynstack *dynstack, scm_t_bits *item)
{
  scm_t_dynstack *ret;
  size_t len;

  assert (item >= scm_dynstack_first (dynstack));
  assert (item <= dynstack->top);

  len = dynstack->top - item + SCM_DYNSTACK_HEADER_LEN;
  ret = scm_allocate_tagged (SCM_I_CURRENT_THREAD,
                             sizeof (*ret) + len * sizeof(scm_t_bits));
  ret->tag = scm_tc16_dynstack_slice;
  ret->base = ret->inline_storage;
  ret->limit = ret->base + len;
  ret->top = ret->base + len;

  copy_scm_t_bits (ret->base, item - SCM_DYNSTACK_HEADER_LEN, len);
  scm_dynstack_set_prev_offset (scm_dynstack_first (ret), 0);

  return ret;
}

void
scm_dynstack_relocate_prompts (scm_t_dynstack *dynstack, ptrdiff_t base)
{
  scm_t_bits *walk;

  /* Relocate prompts.  */
  for (walk = dynstack->top; walk; walk = scm_dynstack_prev (walk))
    {
      scm_t_bits tag = scm_dynstack_tag (walk);

      if (scm_dynstack_tag_type (tag) == SCM_DYNSTACK_TYPE_PROMPT)
        {
          SET_PROMPT_FP (walk, PROMPT_FP (walk) - base);
          SET_PROMPT_SP (walk, PROMPT_SP (walk) - base);
        }
    }
}

void
scm_dynstack_wind_1 (scm_t_dynstack *dynstack, scm_t_bits *item)
{
  scm_t_bits tag = scm_dynstack_tag (item);
  scm_t_dynstack_item_type type = scm_dynstack_tag_type (tag);
  scm_t_bits flags = scm_dynstack_tag_flags (tag);
  size_t len = scm_dynstack_tag_len (tag);
  
  switch (type)
    {
    case SCM_DYNSTACK_TYPE_FRAME:
      if (!(flags & SCM_F_DYNSTACK_FRAME_REWINDABLE))
        scm_misc_error ("scm_dynstack_wind_1",
                        "cannot invoke continuation from this context",
                        SCM_EOL);
      break;

    case SCM_DYNSTACK_TYPE_UNWINDER:
      break;

    case SCM_DYNSTACK_TYPE_REWINDER:
      WINDER_PROC (item) (WINDER_DATA (item));
      break;

    case SCM_DYNSTACK_TYPE_WITH_FLUID:
      scm_swap_fluid (SCM_I_CURRENT_THREAD,
                      WITH_FLUID_FLUID (item),
                      WITH_FLUID_VALUE_BOX (item));
      break;

    case SCM_DYNSTACK_TYPE_PROMPT:
      /* see vm_reinstate_partial_continuation */
      break;

    case SCM_DYNSTACK_TYPE_DYNWIND:
      scm_call_0 (DYNWIND_ENTER (item));
      break;

    case SCM_DYNSTACK_TYPE_DYNAMIC_STATE:
      scm_variable_set_x (DYNAMIC_STATE_STATE_BOX (item),
                          scm_set_current_dynamic_state
                          (scm_variable_ref (DYNAMIC_STATE_STATE_BOX (item))));
      break;

    case SCM_DYNSTACK_TYPE_NONE:
    default:
      abort ();
    }

  {
    scm_t_bits *words = push_dynstack_entry (dynstack, type, flags, len);

    copy_scm_t_bits (words, item, len);
  }
}

scm_t_bits
scm_dynstack_unwind_1 (scm_t_dynstack *dynstack)
{
  scm_t_bits tag;
  scm_t_bits *words;
  scm_t_dynstack_item_type type;

  tag = dynstack_pop (dynstack, &words);
  
  type = scm_dynstack_tag_type (tag);
  
  switch (type)
    {
    case SCM_DYNSTACK_TYPE_FRAME:
      break;

    case SCM_DYNSTACK_TYPE_UNWINDER:
      WINDER_PROC (words) (WINDER_DATA (words));
      clear_scm_t_bits (words, WINDER_WORDS);
      break;

    case SCM_DYNSTACK_TYPE_REWINDER:
      clear_scm_t_bits (words, WINDER_WORDS);
      break;

    case SCM_DYNSTACK_TYPE_WITH_FLUID:
      scm_swap_fluid (SCM_I_CURRENT_THREAD,
                      WITH_FLUID_FLUID (words),
                      WITH_FLUID_VALUE_BOX (words));
      clear_scm_t_bits (words, WITH_FLUID_WORDS);
      break;

    case SCM_DYNSTACK_TYPE_PROMPT:
      /* we could invalidate the prompt */
      clear_scm_t_bits (words, PROMPT_WORDS);
      break;

    case SCM_DYNSTACK_TYPE_DYNWIND:
      {
        SCM proc = DYNWIND_LEAVE (words);
        clear_scm_t_bits (words, DYNWIND_WORDS);
        scm_call_0 (proc);
      }
      break;

    case SCM_DYNSTACK_TYPE_DYNAMIC_STATE:
      scm_variable_set_x (DYNAMIC_STATE_STATE_BOX (words),
                          scm_set_current_dynamic_state
                          (scm_variable_ref (DYNAMIC_STATE_STATE_BOX (words))));
      clear_scm_t_bits (words, DYNAMIC_STATE_WORDS);
      break;

    case SCM_DYNSTACK_TYPE_NONE:
    default:
      abort ();
    }

  return tag;
}

void
scm_dynstack_wind (scm_t_dynstack *dynstack, scm_t_bits *item)
{
  for (; scm_dynstack_tag (item); item = scm_dynstack_next (item))
    scm_dynstack_wind_1 (dynstack, item);
}

void
scm_dynstack_unwind (scm_t_dynstack *dynstack, scm_t_bits *base)
{
  while (dynstack->top > base)
    scm_dynstack_unwind_1 (dynstack);
}

static int
same_entries (scm_t_bits *walk_a, scm_t_bits *next_a,
              scm_t_bits *walk_b, scm_t_bits *next_b)
{
  if (scm_dynstack_tag (walk_a) != scm_dynstack_tag (walk_b))
    return 0;

  if (next_a - walk_a != next_b - walk_b)
    return 0;

  assert (scm_dynstack_prev_offset (next_a) == next_a - walk_a);
  assert (scm_dynstack_prev_offset (next_b) == next_b - walk_b);

  while (walk_a != next_a)
    if (*(walk_a++) != *(walk_b++))
      return 0;

  return 1;
}

static ptrdiff_t
shared_prefix_length (scm_t_dynstack *a, scm_t_dynstack *b)
{
  scm_t_bits *walk_a, *next_a, *walk_b, *next_b;

  walk_a = scm_dynstack_first (a);
  walk_b = scm_dynstack_first (b);

  next_a = scm_dynstack_next (walk_a);
  next_b = scm_dynstack_next (walk_b);

  while (next_a && next_b && same_entries (walk_a, next_a, walk_b, next_b))
    {
      walk_a = next_a;
      walk_b = next_b;

      next_a = scm_dynstack_next (walk_a);
      next_b = scm_dynstack_next (walk_b);
    }

  return walk_a - a->base;
}

scm_t_bits *
scm_dynstack_unwind_fork (scm_t_dynstack *dynstack, scm_t_dynstack *branch)
{
  ptrdiff_t join_height;

  join_height = shared_prefix_length (dynstack, branch);

  scm_dynstack_unwind (dynstack, dynstack->base + join_height);

  return branch->base + join_height;
}

scm_t_bits*
scm_dynstack_find_prompt (scm_t_dynstack *dynstack, SCM key,
                          scm_t_dynstack_prompt_flags *flags,
                          ptrdiff_t *fp_offset, ptrdiff_t *sp_offset,
                          uint32_t **vra, uint8_t **mra, jmp_buf **registers)
{
  scm_t_bits *walk;

  for (walk = scm_dynstack_prev (dynstack->top); walk;
       walk = scm_dynstack_prev (walk))
    {
      scm_t_bits tag = scm_dynstack_tag (walk);

      if (scm_dynstack_tag_type (tag) == SCM_DYNSTACK_TYPE_PROMPT
          && scm_is_eq (PROMPT_KEY (walk), key))
        {
          if (flags)
            *flags = scm_dynstack_tag_flags (tag);
          if (fp_offset)
            *fp_offset = PROMPT_FP (walk);
          if (sp_offset)
            *sp_offset = PROMPT_SP (walk);
          if (vra)
            *vra = PROMPT_VRA (walk);
          if (mra)
            *mra = PROMPT_MRA (walk);
          if (registers)
            *registers = PROMPT_JMPBUF (walk);
          return walk;
        }
    }

  return NULL;
}

SCM
scm_dynstack_find_old_fluid_value (scm_t_dynstack *dynstack, SCM fluid,
                                   size_t depth, SCM dflt)
{
  scm_t_bits *walk;

  for (walk = scm_dynstack_prev (dynstack->top); walk;
       walk = scm_dynstack_prev (walk))
    {
      scm_t_bits tag = scm_dynstack_tag (walk);

      switch (scm_dynstack_tag_type (tag))
        {
        case SCM_DYNSTACK_TYPE_WITH_FLUID:
          {
            if (scm_is_eq (WITH_FLUID_FLUID (walk), fluid))
              {
                if (depth == 0)
                  return SCM_VARIABLE_REF (WITH_FLUID_VALUE_BOX (walk));
                else
                  depth--;
              }
            break;
          }
        case SCM_DYNSTACK_TYPE_DYNAMIC_STATE:
          {
            SCM state, val;

            /* The previous dynamic state may or may not have
               established a binding for this fluid.  */
            state = scm_variable_ref (DYNAMIC_STATE_STATE_BOX (walk));
            val = scm_dynamic_state_ref (state, fluid, SCM_UNDEFINED);
            if (!SCM_UNBNDP (val))
              {
                if (depth == 0)
                  return val;
                else
                  depth--;
              }
            break;
          }
        default:
          break;
        }
    }

  return dflt;
}

void
scm_dynstack_wind_prompt (scm_t_dynstack *dynstack, scm_t_bits *item,
                          ptrdiff_t base_fp_offset,
                          jmp_buf *registers)
{
  scm_t_bits tag = scm_dynstack_tag (item);

  if (scm_dynstack_tag_type (tag) != SCM_DYNSTACK_TYPE_PROMPT)
    abort ();

  scm_dynstack_push_prompt (dynstack,
                            scm_dynstack_tag_flags (tag),
                            PROMPT_KEY (item),
                            PROMPT_FP (item) + base_fp_offset,
                            PROMPT_SP (item) + base_fp_offset,
                            PROMPT_VRA (item),
                            PROMPT_MRA (item),
                            registers);
}

void
scm_dynstack_unwind_frame (scm_t_dynstack *dynstack)
{
  /* Unwind up to and including the next frame entry.  */
  while (1)
    {
      scm_t_bits tag, *words;

      tag = dynstack_pop (dynstack, &words);

      switch (scm_dynstack_tag_type (tag))
        {
        case SCM_DYNSTACK_TYPE_FRAME:
          return;
        case SCM_DYNSTACK_TYPE_REWINDER:
          clear_scm_t_bits (words, WINDER_WORDS);
          continue;
        case SCM_DYNSTACK_TYPE_UNWINDER:
          {
            scm_t_guard proc = WINDER_PROC (words);
            void *data = WINDER_DATA (words);
            clear_scm_t_bits (words, WINDER_WORDS);
            if (scm_dynstack_tag_flags (tag) & SCM_F_DYNSTACK_WINDER_EXPLICIT)
              proc (data);
            continue;
          }
        default:
          /* We should only see winders.  */
          abort ();
        }
    }
}

/* This function must not allocate.  */
void
scm_dynstack_unwind_fluid (scm_t_dynstack *dynstack, scm_thread *thread)
{
  scm_t_bits tag, *words;
  size_t len;
  
  tag = dynstack_pop (dynstack, &words);
  len = scm_dynstack_tag_len (tag);

  assert (scm_dynstack_tag_type (tag) == SCM_DYNSTACK_TYPE_WITH_FLUID);
  assert (len == WITH_FLUID_WORDS);

  scm_swap_fluid (thread, WITH_FLUID_FLUID (words), WITH_FLUID_VALUE_BOX (words));
  clear_scm_t_bits (words, len);
}

void
scm_dynstack_unwind_dynamic_state (scm_t_dynstack *dynstack,
                                   scm_t_dynamic_state *dynamic_state)
{
  scm_t_bits tag, *words;
  size_t len;

  tag = dynstack_pop (dynstack, &words);
  len = scm_dynstack_tag_len (tag);

  assert (scm_dynstack_tag_type (tag) == SCM_DYNSTACK_TYPE_DYNAMIC_STATE);
  assert (len == DYNAMIC_STATE_WORDS);

  scm_variable_set_x (DYNAMIC_STATE_STATE_BOX (words),
                      scm_set_current_dynamic_state
                      (scm_variable_ref (DYNAMIC_STATE_STATE_BOX (words))));
  clear_scm_t_bits (words, len);
}

