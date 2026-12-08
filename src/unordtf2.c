/*
 * unordtf2.c -- __unordtf2: quad unordered test: nonzero if either is a NaN.
 * With exponent bits that are never written neither can be, so it is `return
 * 0'.
 *
 * On this target TFtype is a 32-bit float, not a 128-bit quad (see
 * sfp/quad.h), so GCC never calls this routine; it is here because the whole
 * of soft-fp is built.
 *
 * From the GNU C Library 2.17, soft-fp/unordtf2.c, with the function body
 * unchanged. It is built with the soft-fp templates and the TC32 machine
 * description in sfp/, at -O3 and without instruction scheduling, which is
 * the TC32 back end's default (see sfp/sfp-machine.h).
 */

/* Software floating-point emulation.
   Return 1 iff a or b is a NaN, 0 otherwise.
   Copyright (C) 2006,2007 Free Software Foundation, Inc.
   This file is part of the GNU C Library.
   Contributed by Joseph Myers (joseph@codesourcery.com).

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
#include "sfp/quad.h"

/*
 * Return 1 if a or b is a NaN, 0 otherwise (nominally: on this target TFtype
 * is not a real quad, see sfp/quad.h).
 */
CMPtype __unordtf2(TFtype a, TFtype b)
{
  FP_DECL_Q(A);
  FP_DECL_Q(B);
  CMPtype r;

  FP_UNPACK_RAW_Q(A, a);
  FP_UNPACK_RAW_Q(B, b);
  FP_CMP_UNORD_Q(r, A, B);

  return r;
}
