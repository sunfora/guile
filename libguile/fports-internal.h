#ifndef SCM_FPORTS_INTERNAL_H
#define SCM_FPORTS_INTERNAL_H

/* Copyright 1995-2001,2006,2008-2009,2011-2012,2017-2019,2025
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



#include "libguile/atomics-internal.h"
#include "libguile/fports.h"



enum scm_fport_option
  {
    /* FD's that aren't created by Guile probably need to be checked for
       validity.  We also check that the open mode is valid.  */
    SCM_FPORT_OPTION_VERIFY = 1U<<0,
    /* We know some ports aren't seekable and can elide a syscall in
       that case.  */
    SCM_FPORT_OPTION_NOT_SEEKABLE = 1U<<1,
    /* If reading or writing on this fd returns -1, then we set this
       flag to record that it's nonblocking and we can avoid leaving GC
       around those syscalls.  Similarly we can set this flag in
       response to an explicit request that the port be nonblocking.  */
    SCM_FPORT_OPTION_NONBLOCKING = 1U<<2
  };

static inline int
scm_fport_has_option (scm_t_fport *fp, enum scm_fport_option opt)
{
  return (scm_atomic_ref_bits (&fp->options) & opt) != 0;
}

static inline void
scm_fport_set_option (scm_t_fport *fp, enum scm_fport_option opt)
{
  scm_atomic_set_flags (&fp->options, opt);
}

static inline int
scm_fport_is_nonblocking (scm_t_fport *fp)
{
  return scm_fport_has_option (fp, SCM_FPORT_OPTION_NONBLOCKING);
}

static inline void
scm_fport_set_nonblocking (scm_t_fport *fp)
{
  scm_fport_set_option (fp, SCM_FPORT_OPTION_NONBLOCKING);
}

SCM_INTERNAL int scm_i_mode_to_open_flags (SCM mode, int *is_binary,
                                           const char *FUNC_NAME);
SCM_INTERNAL void scm_init_fports_keywords (void);
SCM_INTERNAL void scm_init_fports (void);

SCM_INTERNAL int scm_i_fdes_is_valid (int fdes, long mode_bits);
SCM_INTERNAL SCM scm_i_fdes_to_port (int fdes, long mode_bits, SCM name,
                                     unsigned options);

#endif  /* SCM_FPORTS_INTERNAL_H */
