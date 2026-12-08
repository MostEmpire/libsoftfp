/*
 * lesf2.c -- order two floats, answering +2 when they cannot be ordered.
 *
 * GCC's runtime defines `__lesf2' and `__ltsf2' here as one body under two
 * names. The contract is a three-way comparison -- negative if a < b, zero if
 * they are equal, positive if a > b -- and the only thing this pair and the
 * `__gesf2'/`__gtsf2' pair disagree about is what to answer when one operand
 * is a NaN, where no ordering exists at all. This one answers +2, which is
 * positive, so both `<' and
 * `<=' come out false as IEEE-754 requires. `__gtsf2' in gesf2.c is the same
 * code answering -2 for the same reason from the other side.
 *
 * It is written as soft-fp writes it: FP_UNPACK_RAW_S through the bit-field
 * union (sf_raw_t) and _FP_CMP's if/else chain, one answer variable.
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

/* No ordering exists, and a positive answer makes `<' and `<=' both false. */
#define SF_LE_UNORDERED 2

/* Return -1, 0 or 1 as a < b, a == b or a > b; 2 if either is a NaN. */
int __ltsf2(float fa, float fb)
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

	aFrac = a.bits.frac;
	aExp  = a.bits.exp;
	aSign = a.bits.sign;
	bFrac = b.bits.frac;
	bExp  = b.bits.exp;
	bSign = b.bits.sign;

	SF_CMP_FIELDS(r, SF_LE_UNORDERED);
	return r;
}

/* The other name GCC calls for `<='. */
int __lesf2(float fa, float fb) __attribute__((alias("__ltsf2")));
