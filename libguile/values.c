/* Copyright 2000-2001,2006,2008-2009,2011-2013,2016-2019,2025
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

#include "feature.h"
#include "gc.h"
#include "gsubr.h"
#include "list.h"
#include "numbers.h"
#include "pairs.h"
#include "threads-internal.h"

#include "values-internal.h"


/* OBJ must be a values object containing exactly two values.
   scm_values_extract_2 puts those two values into *p1 and *p2.  */
void
scm_values_extract_2 (SCM obj, SCM *p1, SCM *p2)
{
  SCM_ASSERT_TYPE (scm_is_values (obj), obj, SCM_ARG1,
		   "scm_values_extract_2", "values");
  struct scm_values *values = scm_to_values (obj);
  if (scm_values_count (values) != 2)
    scm_wrong_type_arg_msg
      ("scm_values_extract_2", SCM_ARG1, obj,
       "a values object containing exactly two values");

  *p1 = scm_values_ref (values, 0);
  *p2 = scm_values_ref (values, 1);
}

size_t
scm_c_nvalues (SCM obj)
{
  if (SCM_LIKELY (scm_is_values (obj)))
    return scm_values_count (scm_to_values (obj));
  else
    return 1;
}

SCM
scm_c_value_ref (SCM obj, size_t idx)
{
  if (scm_is_values (obj))
    {
      struct scm_values *values = scm_to_values (obj);
      if (idx < scm_values_count (values))
        return scm_values_ref (values, idx);
    }
  else
    {
      if (idx == 0)
        return obj;
    }

  scm_error (scm_out_of_range_key,
	     "scm_c_value_ref",
	     "Too few values in ~S to access index ~S",
             scm_list_2 (obj, scm_from_size_t (idx)),
             scm_list_1 (scm_from_size_t (idx)));
}

SCM_DEFINE (scm_values, "values", 0, 0, 1,
	    (SCM args),
	    "Delivers all of its arguments to its continuation.  Except for\n"
	    "continuations created by the @code{call-with-values} procedure,\n"
	    "all continuations take exactly one value.  The effect of\n"
	    "passing no value or more than one value to continuations that\n"
	    "were not created by @code{call-with-values} is unspecified.")
#define FUNC_NAME s_scm_values
{
  long n;

  SCM_VALIDATE_LIST_COPYLEN (1, args, n);
  if (n == 1)
    return SCM_CAR (args);

  size_t i;

  if ((size_t) n > (size_t) (UINTPTR_MAX >> 8))
    scm_error (scm_out_of_range_key, FUNC_NAME, "Too many values",
               SCM_EOL, SCM_EOL);

  struct scm_values *values =
    scm_allocate_tagged (SCM_I_CURRENT_THREAD,
                         sizeof (struct scm_values) + n * sizeof (SCM));
  values->tag_and_count = scm_tc7_values | (n << 8);
  for (i = 0; i < n; i++, args = SCM_CDR (args))
    values->values[i] = SCM_CAR (args);

  return scm_from_values (values);
}
#undef FUNC_NAME

SCM
scm_c_values (SCM *base, size_t nvalues)
{
  size_t i;

  if (nvalues == 1)
    return *base;

  if ((uintptr_t) nvalues > (UINTPTR_MAX >> 8))
    scm_error (scm_out_of_range_key, "scm_c_values", "Too many values",
               SCM_EOL, SCM_EOL);

  struct scm_values *values =
    scm_allocate_tagged (SCM_I_CURRENT_THREAD,
                         sizeof (struct scm_values) + nvalues * sizeof (SCM));

  values->tag_and_count = scm_tc7_values | (nvalues << 8);

  for (i = 0; i < nvalues; i++)
    values->values[i] = base[i];

  return scm_from_values (values);
}

SCM
scm_values_2 (SCM a, SCM b)
{
  struct scm_values *values =
    scm_allocate_tagged (SCM_I_CURRENT_THREAD,
                         sizeof (struct scm_values) + 2 * sizeof (SCM));

  values->tag_and_count = scm_tc7_values | (2 << 8);
  values->values[0] = a;
  values->values[1] = b;

  return scm_from_values (values);
}

SCM
scm_values_3 (SCM a, SCM b, SCM c)
{
  struct scm_values *values =
    scm_allocate_tagged (SCM_I_CURRENT_THREAD,
                         sizeof (struct scm_values) + 3 * sizeof (SCM));

  values->tag_and_count = scm_tc7_values | (3 << 8);
  values->values[0] = a;
  values->values[1] = b;
  values->values[2] = c;

  return scm_from_values (values);
}

void
scm_init_values (void)
{
  scm_add_feature ("values");

#include "values.x"
}
