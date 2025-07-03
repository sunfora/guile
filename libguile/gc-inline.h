#ifndef SCM_GC_INLINE_H
#define SCM_GC_INLINE_H

/* Copyright 1995-1996,1998-2004,2006-2014,2018-2019,2025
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

/* Much of this file was copied from gc_inline.h, from the BDW
 * collector.  Its copyright notice is:
 *
 * Copyright 1988, 1989 Hans-J. Boehm, Alan J. Demers
 * Copyright 1991-1995 by Xerox Corporation.  All rights reserved.
 * Copyright 2005 Hewlett-Packard Development Company, L.P.
 *
 * THIS MATERIAL IS PROVIDED AS IS, WITH ABSOLUTELY NO WARRANTY EXPRESSED
 * OR IMPLIED.  ANY USE IS AT YOUR OWN RISK.
 *
 * Permission is hereby granted to use or copy this program
 * for any purpose,  provided the above notices are retained on all copies.
 * Permission to modify the code and to distribute modified code is granted,
 * provided the above notices are retained, and a notice that the code was
 * modified is included with the above copyright notice.
 */



#include "libguile/gc.h"
#include "libguile/gc-internal.h"
#include "libguile/threads-internal.h"



static inline void *
scm_inline_allocate_tagged (scm_thread *thread, size_t bytes)
{
  return gc_allocate (thread->mutator, bytes,
                      GC_ALLOCATION_TAGGED);
}

static inline void *
scm_inline_allocate_tagged_pointerless (scm_thread *thread, size_t bytes)
{
  return gc_allocate (thread->mutator, bytes,
                      GC_ALLOCATION_TAGGED_POINTERLESS);
}

static inline void *
scm_inline_allocate_untagged_pointerless (scm_thread *thread, size_t bytes)
{
  return gc_allocate (thread->mutator, bytes,
                      GC_ALLOCATION_UNTAGGED_POINTERLESS);
}

static inline void *
scm_inline_allocate_sloppy (scm_thread *thread, size_t bytes)
{
  return gc_allocate (thread->mutator, bytes,
                      GC_ALLOCATION_UNTAGGED_CONSERVATIVE);
}


#endif  /* SCM_GC_INLINE_H */
