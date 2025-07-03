/* Copyright 1995-2004,2006,2008-2014,2018,2025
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
#  include <config.h>
#endif

#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include "gc-inline.h"
#include "threads-internal.h"

#include "gc.h"


/*
  INIT_MALLOC_LIMIT is the initial amount of malloc usage which will
  trigger a GC.
  
  After startup (at the guile> prompt), we have approximately 100k of
  alloced memory, which won't go away on GC. Let's set the init such
  that we get a nice yield on the next allocation:
*/
#define SCM_DEFAULT_INIT_MALLOC_LIMIT 200*1024
#define SCM_DEFAULT_MALLOC_MINYIELD 40

/* #define DEBUGINFO */




static void*
do_realloc (void *from, size_t new_size)
{
  scm_gc_register_allocation (new_size);
  return realloc (from, new_size);
}

static void*
do_calloc (size_t n, size_t size)
{
  scm_gc_register_allocation (size);
  return calloc (n, size);
}



/* Function for non-cell memory management.
 */

void *
scm_realloc (void *mem, size_t size)
{
  void *ptr;

  ptr = do_realloc (mem, size);

  if (ptr || size == 0)
    return ptr;

  /* Time is hard; attempt to reclaim memory before trying again.  */
  gc_collect (SCM_I_CURRENT_THREAD->mutator, GC_COLLECTION_COMPACTING);

  ptr = do_realloc (mem, size);
  if (ptr)
    return ptr;

  scm_report_out_of_memory ();

  /* Not reached.  */
  return NULL;
}

void *
scm_malloc (size_t sz)
{
  return scm_realloc (NULL, sz);
}

/*
  Hmm. Should we use the C convention for arguments (i.e. N_ELTS,
  SIZEOF_ELT)? --hwn
 */
void *
scm_calloc (size_t sz)
{
  void * ptr;

  /*
    By default, try to use calloc, as it is likely more efficient than
    calling memset by hand.
   */
  ptr = do_calloc (sz, 1);
  if (ptr || sz == 0)
    return ptr;

  ptr = scm_realloc (NULL, sz);
  memset (ptr, 0x0, sz);
  return ptr;
}


char *
scm_strndup (const char *str, size_t n)
{
  char *dst = scm_malloc (n + 1);
  memcpy (dst, str, n);
  dst[n] = 0;
  return dst;
}

char *
scm_strdup (const char *str)
{
  return scm_strndup (str, strlen (str));
}



void
scm_gc_register_collectable_memory (void *mem, size_t size, const char *what)
{
  scm_gc_register_allocation (size);
}


void
scm_gc_unregister_collectable_memory (void *mem, size_t size, const char *what)
{
}

void *
scm_allocate_tagged (struct scm_thread *thr, size_t size)
{
  if (!size) abort();
  return scm_inline_allocate_tagged (thr, size);
}

void *
scm_allocate_tagged_pointerless (struct scm_thread *thr, size_t size)
{
  if (!size) abort();
  return scm_inline_allocate_tagged_pointerless (thr, size);
}

void *
scm_allocate_untagged_pointerless (struct scm_thread *thr, size_t size)
{
  if (!size) abort();
  return scm_inline_allocate_untagged_pointerless (thr, size);
}

void *
scm_allocate_sloppy (struct scm_thread *thr, size_t size)
{
  if (!size) abort();
  return scm_inline_allocate_sloppy (thr, size);
}

/* Allocate SIZE bytes of memory whose contents should not be scanned
   for pointers (useful, e.g., for strings).  The memory is cleared.  */
void *
scm_gc_malloc_pointerless (size_t size, const char *what)
{
  return scm_allocate_untagged_pointerless (SCM_I_CURRENT_THREAD,
                                            size ? size : 1);
}

void *
scm_gc_malloc (size_t size, const char *what)
{
  return scm_allocate_sloppy (SCM_I_CURRENT_THREAD, size ? size : 1);
}

void *
scm_gc_calloc (size_t size, const char *what)
{
  /* `scm_gc_malloc ()' always returns a zeroed buffer.  */
  return scm_gc_malloc (size, what);
}

char *
scm_gc_strndup (const char *str, size_t n, const char *what)
{
  char *dst = scm_gc_malloc_pointerless (n + 1, what);
  memcpy (dst, str, n);
  dst[n] = 0;
  return dst;
}

char *
scm_gc_strdup (const char *str, const char *what)
{
  return scm_gc_strndup (str, strlen (str), what);
}

SCM
scm_cell (scm_t_bits car, scm_t_bits cdr)
{
  scm_t_bits *words = scm_allocate_sloppy (SCM_I_CURRENT_THREAD,
                                           sizeof (scm_t_bits) * 2);

  words[0] = car;
  words[1] = cdr;

  /* Probably the user isn't accessing the object as a "scm_t_bits*", and
     in standard C that would allow the compiler to treat the above
     writes as not aliasing the "struct scm_pair" or whatever that the
     user actually wants, which can result in correctness-breaking
     optimizations.  Therefore Guile compiles with -fno-strict-aliasing,
     and doesn't expose this function for inlining.  It would be nice if
     Guile could be written in fully standard C, but that's not where
     we're at right now.  */

  return SCM_PACK_POINTER (words);
}

SCM
scm_double_cell (scm_t_bits car, scm_t_bits cbr,
		 scm_t_bits ccr, scm_t_bits cdr)
{
  scm_t_bits *words = scm_allocate_sloppy (SCM_I_CURRENT_THREAD,
                                           sizeof (scm_t_bits) * 4);

  words[0] = car;
  words[1] = cbr;
  words[2] = ccr;
  words[3] = cdr;

  /* See above notes about strict aliasing.  */

  return SCM_PACK_POINTER (words);
}

SCM
scm_words (scm_t_bits car, uint32_t n_words)
{
  scm_t_bits *words = scm_allocate_sloppy (SCM_I_CURRENT_THREAD,
                                           sizeof (scm_t_bits) * n_words);
  words[0] = car;

  /* See above notes about strict aliasing.  */

  return SCM_PACK_POINTER (words);
}
