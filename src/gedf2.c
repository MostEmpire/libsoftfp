/*
 * gedf2.c -- double ordering for >= and >: -1, 0 or 1 as a < b, a == b or a
 * > b, and -2 if either is a NaN so that both tests fail. __gtdf2 is the
 * same function.
 *
 * GCC emits a call to this routine for >= and > between doubles.
 *
 * From the GNU C Library 2.17, soft-fp/gedf2.c, with the function body
 * unchanged. It is built with the soft-fp templates and the TC32 machine
 * description in sfp/, at -O3 and without instruction scheduling, which is
 * the TC32 back end's default (see sfp/sfp-machine.h).
 */

/* Software floating-point emulation.
   Return 0 iff a == b, 1 iff a > b, -2 iff a ? b, -1 iff a < b
   Copyright (C) 1997,1999,2006,2007 Free Software Foundation, Inc.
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
#include "sfp/double.h"

/*
 * Order a and b for >= and >: -1, 0 or 1 as a < b, a == b or a > b, and -2
 * if either is a NaN so both tests fail (also __gtdf2).
 */
CMPtype __gedf2(DFtype a, DFtype b)
{
  FP_DECL_EX;
  FP_DECL_D(A); FP_DECL_D(B);
  CMPtype r;

  FP_UNPACK_RAW_D(A, a);
  FP_UNPACK_RAW_D(B, b);
  FP_CMP_D(r, A, B, -2);
  if (r == -2 && (FP_ISSIGNAN_D(A) || FP_ISSIGNAN_D(B)))
    FP_SET_EXCEPTION(FP_EX_INVALID);
  FP_HANDLE_EXCEPTIONS;

  return r;
}

strong_alias(__gedf2, __gtdf2);
