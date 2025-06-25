#ifndef SCM_DEPRECATED_H
#define SCM_DEPRECATED_H

/* Copyright 2003-2007,2009-2018,2020-2022,2025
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

#include "libguile/snarf.h"

#if (SCM_ENABLE_DEPRECATED == 1)

#define SCM_SMOB_MARK SCM_SMOB_MARK__Gone__Contact_guile_devel_for_alternatives
#define SCM_GLOBAL_SMOB_MARK SCM_GLOBAL_SMOB_MARK__Gone__Contact_guile_devel_for_alternatives
#define scm_mark0 scm_mark0__Gone__Contact_guile_devel_for_alternatives
#define scm_markcdr scm_markcdr__Gone__Contact_guile_devel_for_alternatives
#define scm_free0 scm_free0__Gone__Contact_guile_devel_for_alternatives
#define scm_set_smob_mark scm_set_smob_mark__Gone__Contact_guile_devel_for_alternatives
#define scm_gc_mark scm_gc_mark__Gone__Contact_guile_devel_for_alternatives

SCM_DEPRECATED SCM scm_make_guardian (void);

#define SCM_I_WVECTP(x) (scm_is_weak_vector (x))

SCM_DEPRECATED SCM scm_make_weak_vector (SCM len, SCM fill);
SCM_DEPRECATED SCM scm_weak_vector (SCM l);
SCM_DEPRECATED SCM scm_weak_vector_p (SCM x);
SCM_DEPRECATED SCM scm_weak_vector_length (SCM v);
SCM_DEPRECATED SCM scm_weak_vector_ref (SCM v, SCM k);
SCM_DEPRECATED SCM scm_weak_vector_set_x (SCM v, SCM k, SCM x);

SCM_DEPRECATED SCM scm_c_make_weak_vector (size_t len, SCM fill);
SCM_DEPRECATED int scm_is_weak_vector (SCM obj);
SCM_DEPRECATED size_t scm_c_weak_vector_length (SCM vec);
SCM_DEPRECATED SCM scm_c_weak_vector_ref (SCM v, size_t k);
SCM_DEPRECATED void scm_c_weak_vector_set_x (SCM v, size_t k, SCM x);

SCM_DEPRECATED SCM scm_object_properties (SCM obj);
SCM_DEPRECATED SCM scm_set_object_properties_x (SCM obj, SCM plist);
SCM_DEPRECATED SCM scm_object_property (SCM obj, SCM key);
SCM_DEPRECATED SCM scm_set_object_property_x (SCM obj, SCM key, SCM val);

SCM_DEPRECATED SCM scm_sym_filename;
SCM_DEPRECATED SCM scm_sym_line;
SCM_DEPRECATED SCM scm_sym_column;
SCM_DEPRECATED SCM scm_supports_source_properties_p (SCM obj);
SCM_DEPRECATED SCM scm_source_property (SCM obj, SCM key);
SCM_DEPRECATED SCM scm_set_source_property_x (SCM obj, SCM key, SCM datum);
SCM_DEPRECATED SCM scm_source_properties (SCM obj);
SCM_DEPRECATED SCM scm_set_source_properties_x (SCM obj, SCM props);
SCM_DEPRECATED SCM scm_cons_source (SCM xorig, SCM x, SCM y);

SCM_DEPRECATED SCM scm_array_fill_x (SCM ra, SCM fill);
SCM_DEPRECATED SCM scm_array_copy_x (SCM src, SCM dst);
SCM_DEPRECATED SCM scm_array_map_x (SCM ra0, SCM proc, SCM lra);
SCM_DEPRECATED SCM scm_array_for_each (SCM proc, SCM ra0, SCM lra);
SCM_DEPRECATED SCM scm_array_index_map_x (SCM ra, SCM proc);
SCM_DEPRECATED SCM scm_array_equal_p (SCM ra0, SCM ra1);
SCM_DEPRECATED SCM scm_array_slice_for_each (SCM frank, SCM op, SCM args);
SCM_DEPRECATED SCM scm_array_slice_for_each_in_order (SCM frank, SCM op, SCM args);
SCM_DEPRECATED SCM scm_array_cell_ref (SCM array, SCM indices);
SCM_DEPRECATED SCM scm_array_cell_set_x (SCM array, SCM val, SCM indices);

SCM_DEPRECATED SCM scm_char_set_cursor (SCM cs);
SCM_DEPRECATED SCM scm_char_set_ref (SCM cs, SCM cursor);
SCM_DEPRECATED SCM scm_char_set_cursor_next (SCM cs, SCM cursor);
SCM_DEPRECATED SCM scm_end_of_char_set_p (SCM cursor);

#define SCM_HOOKP SCM_HOOKP__Gone__Use_Ice_9_Hooks
#define SCM_HOOK_ARITY SCM_HOOK_ARITY__Gone__Use_Ice_9_Hooks
#define SCM_HOOK_PROCEDURES SCM_HOOK_PROCEDURES__Gone__Use_Ice_9_Hooks
#define SCM_SET_HOOK_PROCEDURES SCM_SET_HOOK_PROCEDURES__Gone__Use_Ice_9_Hooks
#define SCM_VALIDATE_HOOK SCM_VALIDATE_HOOK__GON__Use_Ice_9_Hooks

SCM_DEPRECATED SCM scm_make_hook (SCM n_args);
SCM_DEPRECATED SCM scm_hook_p (SCM x);
SCM_DEPRECATED SCM scm_hook_empty_p (SCM hook);
SCM_DEPRECATED SCM scm_add_hook_x (SCM hook, SCM thunk, SCM appendp);
SCM_DEPRECATED SCM scm_remove_hook_x (SCM hook, SCM thunk);
SCM_DEPRECATED SCM scm_reset_hook_x (SCM hook);
SCM_DEPRECATED SCM scm_run_hook (SCM hook, SCM args);
SCM_DEPRECATED void scm_c_run_hook (SCM hook, SCM args);
SCM_DEPRECATED void scm_c_run_hookn (SCM hook, SCM *argv, size_t nargs);
SCM_DEPRECATED SCM scm_hook_to_list (SCM hook);

SCM_DEPRECATED void scm_free_print_state (SCM print_state);

SCM_DEPRECATED SCM scm_coerce_outport (SCM x);
SCM_DEPRECATED int scm_valid_oport_value_p (SCM val);
SCM_DEPRECATED SCM scm_make_print_state (void);
SCM_DEPRECATED SCM scm_printer_apply (SCM proc, SCM exp, SCM port, scm_print_state *);
SCM_DEPRECATED SCM scm_port_with_print_state (SCM port, SCM pstate);
SCM_DEPRECATED SCM scm_get_print_state (SCM port);

#define SCM_COERCE_OUTPORT(p) (scm_coerce_outport (p))
#define SCM_VALIDATE_OPORT_VALUE(pos, port) SCM_VALIDATE_OPOUTPORT(pos, port)

SCM_DEPRECATED SCM scm_make_promise (SCM thunk);
SCM_DEPRECATED SCM scm_force (SCM x);
SCM_DEPRECATED SCM scm_promise_p (SCM x);

SCM_DEPRECATED SCM scm_make_regexp (SCM pat, SCM flags);
SCM_DEPRECATED SCM scm_regexp_p (SCM x);
SCM_DEPRECATED SCM scm_regexp_exec (SCM rx, SCM str, SCM start, SCM flags);

#define SCM_RGXP(X)	(scm_is_true (scm_regexp_p (x)))
#define SCM_VALIDATE_RGXP(pos, a) SCM_MAKE_VALIDATE_MSG (pos, a, RGXP, "regexp")

#define SCM_VALIDATE_PAIR(cell, expr) SCM_VALIDATE_PAIR__Gone__Inline_second_argument_at_use

SCM_DEPRECATED size_t scm_i_simple_vector_length (SCM v);
SCM_DEPRECATED SCM scm_i_simple_vector_ref (SCM v, size_t k);
SCM_DEPRECATED void scm_i_simple_vector_set_x (SCM v, size_t k, SCM val);

#define SCM_SIMPLE_VECTOR_LENGTH(x)      (scm_i_simple_vector_length (x))
#define SCM_SIMPLE_VECTOR_REF(x,idx)     (scm_i_simple_vector_ref (x, idx))
#define SCM_SIMPLE_VECTOR_SET(x,idx,val) (scm_i_simple_vector_set_x (x, idx, val))

typedef enum scm_t_c_hook_type {
  SCM_C_HOOK_NORMAL,
  SCM_C_HOOK_OR,
  SCM_C_HOOK_AND
} scm_t_c_hook_type;

typedef void  *(*scm_t_c_hook_function) (void *hook_data, void *fn_data,
					 void *data);

typedef struct scm_t_c_hook_entry {
  struct scm_t_c_hook_entry *next;
  scm_t_c_hook_function func;
  void *data;
} scm_t_c_hook_entry;

typedef struct scm_t_c_hook {
  scm_t_c_hook_entry *first;
  scm_t_c_hook_type type;
  void *data;
} scm_t_c_hook;

SCM_DEPRECATED void scm_c_hook_init (scm_t_c_hook *hook,
                                     void *hook_data,
                                     scm_t_c_hook_type type);
SCM_DEPRECATED void scm_c_hook_add (scm_t_c_hook *hook,
                                    scm_t_c_hook_function func,
                                    void *fn_data, 
                                    int appendp);
SCM_DEPRECATED void scm_c_hook_remove (scm_t_c_hook *hook,
                                       scm_t_c_hook_function func,
                                       void *fn_data);
SCM_DEPRECATED void *scm_c_hook_run (scm_t_c_hook *hook, void *data);
SCM_INTERNAL void *scm_i_c_hook_run (scm_t_c_hook *hook, void *data);

/* Mark a couple of these as SCM_API so that they can be invoked
   internally without triggering deprecation warnings at
   compile-time.  */
SCM_API scm_t_c_hook scm_before_gc_c_hook;
SCM_DEPRECATED scm_t_c_hook scm_before_mark_c_hook;
SCM_DEPRECATED scm_t_c_hook scm_before_sweep_c_hook;
SCM_DEPRECATED scm_t_c_hook scm_after_sweep_c_hook;
SCM_API scm_t_c_hook scm_after_gc_c_hook;

/* Deprecated declarations go here.  */

void scm_i_init_deprecated (void);

#endif

#endif /* SCM_DEPRECATED_H */
