/*
 * gesf2.c -- order two floats, answering -2 when they cannot be ordered.
 *
 * GCC's runtime defines `__gesf2' and `__gtsf2' here as one body under two
 * names with identical behavior. The contract is negative if a < b, zero if
 * equal and positive if a > b. The greater-than and less-than comparison
 * families differ on what to answer for NaN, where no ordering
 * exists at all. This family answers -2, which is negative, so both `>' and
 * `>=' come out false as IEEE-754 requires. `__ltsf2' in lesf2.c is the same
 * code answering +2 for the same reason from the other side.
 *
 * It is written as soft-fp writes it, the same way lesf2.c is:
 * FP_UNPACK_RAW_S through the bit-field union (sf_raw_t) and _FP_CMP's
 * if/else chain with one answer variable. The exponents compare signed
 * (soft-fp's _FP_I_TYPE).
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

/* No ordering exists, and a negative answer makes `>' and `>=' both false. */
#define SF_GE_UNORDERED (-2)

/* Return -1, 0 or 1 as a < b, a == b or a > b; -2 if either is a NaN. */
int __gtsf2(float fa, float fb)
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

	aSign = a.bits.sign;
	aFrac = a.bits.frac;
	bFrac = b.bits.frac;
	aExp  = a.bits.exp;
	bExp  = b.bits.exp;
	bSign = b.bits.sign;

	SF_CMP_FIELDS(r, SF_GE_UNORDERED);
	return r;
}

/* GCC emits either comparison name depending on the source operator. */
int __gesf2(float fa, float fb) __attribute__((alias("__gtsf2")));
