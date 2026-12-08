/*
 * sqrtsf2.c -- single-precision square root, one result bit per step
 * (FP_SQRT_S); not called by GCC itself, it is what sqrtf() would be built
 * on.
 *
 * From the GNU C Library 2.17, soft-fp/sqrtsf2.c, with the function body
 * unchanged. It is built with the soft-fp templates and the TC32 machine
 * description in sfp/, at -O3 and without instruction scheduling, which is
 * the TC32 back end's default (see sfp/sfp-machine.h).
 */

/* Software floating-point emulation.
   Return sqrt(a)
   Copyright (C) 1997,1999,2006 Free Software Foundation, Inc.
   This file is part of the GNU C Library.
   Contributed by Richard Henderson (rth@cygnus.com) and
		  Jakub Jelinek (jj@ultra.linux.cz).

   The GNU C Library is free software; you can redistribute it and/or
   modify it under the terms of the GNU Lesser General Public
   License as published by the Free Software Foundation; either
   version 2.1 of the License, or (at your option) any later version.

   In addition to the permissions in the GNU Lesser General Public
   License, the Free Software Foundation gives you unlimited
   permission to link the compiled version of this file into
   combinations with other programs, and to distribute those
   combinations without any restriction coming from the use of this
   file.  (The Lesser General Public License restrictions do apply in
   other respects; for example, they cover modification of the file,
   and distribution when not linked into a combine executable.)

   The GNU C Library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Lesser General Public License for more details.

   You should have received a copy of the GNU Lesser General Public
   License along with the GNU C Library; if not, see
   <http://www.gnu.org/licenses/>.  */

#pragma GCC optimize ("O3", "no-schedule-insns", "no-schedule-insns2")
#include "sfp/soft-fp.h"
#include "sfp/single.h"

/*
 * Return the square root of a, rounded to nearest; a NaN for a negative non-
 * zero a.
 */
SFtype __sqrtsf2(SFtype a)
{
  FP_DECL_EX;
  FP_DECL_S(A); FP_DECL_S(R);
  SFtype r;

  FP_INIT_ROUNDMODE;
  FP_UNPACK_S(A, a);
  FP_SQRT_S(R, A);
  FP_PACK_S(r, R);
  FP_HANDLE_EXCEPTIONS;

  return r;
}
