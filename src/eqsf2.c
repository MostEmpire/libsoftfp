/*
 * eqsf2.c -- are these two floats equal?
 *
 * GCC calls this for `==' and `!=' on a `float' when the target has no
 * hardware comparison, which on this core is always. The contract is the
 * awkward one the language runtime uses: zero means equal, anything
 * non-zero means not equal, and the caller turns that into a boolean whichever
 * way round it needs.
 *
 * GCC's runtime declares two entry points here, `__eqsf2' and `__nesf2', and
 * they are the same code under two names -- the distinction exists so a caller
 * can pick the one whose unordered result suits it, but for equality both
 * answers are "not equal", so the implementation is shared.
 *
 * It is written as soft-fp writes it: FP_UNPACK_RAW_S through the bit-field
 * union (sf_raw_t) and _FP_CMP_EQ's two conditions.
 */

/*
 * Copyright (C) 1997, 1998, 1999, 2000, 2002, 2003, 2005, 2006, 2007, 2012
 *   Free Software Foundation, Inc. (the GNU C Library's soft-fp, whose
 *   algorithm and structure this file follows)
 * Copyright (C) 2026 The libsoftfp authors.
 *
 * This file is part of libsoftfp. libsoftfp is free software; you can
 * redistribute it and/or modify it under the terms of the GNU Lesser General
 * Public License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * In addition to the permissions in the GNU Lesser General Public License,
 * the copyright holders give you unlimited permission to link the compiled
 * version of this file into combinations with other programs, and to
 * distribute those combinations without any restriction coming from the use
 * of this file. (The Lesser General Public License restrictions do apply in
 * other respects; for example, they cover modification of the file, and
 * distribution when not linked into a combined executable.)
 *
 * libsoftfp is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU Lesser General Public
 * License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with libsoftfp; if not, see <http://www.gnu.org/licenses/>.
 */

#include "sf_types.h"

/* Return 0 if a == b, non-zero if they differ or either is a NaN. */
int __nesf2(float fa, float fb)
{
	sf_raw_t a;
	sf_raw_t b;
	u32  aFrac;
	s32  aExp;
	s32  aSign;
	u32  bFrac;
	s32  bExp;
	s32  bSign;
	int  r;

	a.f = fa;
	b.f = fb;

	aExp  = a.bits.exp;
	aFrac = a.bits.frac;
	bFrac = b.bits.frac;
	bExp  = b.bits.exp;
	aSign = a.bits.sign;
	bSign = b.bits.sign;

	/* A NaN is equal to nothing, including itself. */
	if ((aExp == SF_EXP_MAX && aFrac != 0) || (bExp == SF_EXP_MAX && bFrac != 0)) {
		r = 1;
	} else {
		/* Same fields, or the two zeros, which differ only in sign. */
		r = !(aExp == bExp && aFrac == bFrac
		      && (aSign == bSign || (!aExp && aFrac == 0)));
	}
	return r;
}

/* The other name GCC calls for `=='. */
int __eqsf2(float fa, float fb) __attribute__((alias("__nesf2")));
