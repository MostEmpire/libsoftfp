/*
 * floatunsisf.c -- unsigned int to float, rounding to nearest.
 *
 * GCC emits a call to this for a cast from `unsigned int' to `float'.
 *
 * A 32-bit integer carries up to 32 significant bits and a single-precision
 * float stores 24, so this conversion can lose information, and most of the
 * code below is about losing it correctly: round to nearest, ties to even,
 * which needs to know not just the bits being dropped but whether anything
 * below them was set.
 *
 * The shape is the same as `__floatsisf' next door, minus the sign. Both find
 * the exponent by counting leading zeros -- which is why `__clzsi2' in tc32.c
 * is on the hot path of every such conversion.
 *
 * Written in soft-fp's own shape -- FP_FROM_INT_S followed by
 * _FP_PACK_SEMIRAW and FP_PACK_RAW_S. The exponent is a signed int, the
 * count of leading zeros is __builtin_clz (a __clzsi2 call on this target),
 * PACK_SEMIRAW's NaN check is kept although it cannot fire for an integer,
 * and the result goes out through the bit-field union.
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

/*
 * Return the unsigned int `x' as a float, rounded to nearest, ties to even.
 *
 * The mantissa that will be stored is 23 bits, and rounding needs three more
 * below it -- guard, round and sticky -- so the value is rounded in soft-fp's
 * working form (sf_types.h): the implicit leading one at bit 26 and the three
 * guard bits at 2, 1 and 0. Every path below exists to get the value into that
 * position from wherever it started.
 */
float __floatunsisf(unsigned int x)
{
	sf_raw_t r;
	s32 exp;
	u32 frac;

	if (x) {
		exp = SF_EXP_FOR_MSB31 - __builtin_clz(x);

		if (exp > SF_EXP_EXACT_MAX) {
			if (exp > SF_EXP_SHIFT_UP_MAX) {
				/*
				 * More bits than the working form holds. What falls off
				 * the bottom still matters -- it is the difference between
				 * a tie and a value just above one -- so it is collapsed
				 * into a single sticky bit, by moving exactly those bits to
				 * the top of a word and asking whether any survived.
				 */
				x = ((x << (32 - (exp - SF_EXP_SHIFT_UP_MAX))) != 0)
				    | (x >> (exp - SF_EXP_SHIFT_UP_MAX));
			}

			frac = x;

			SF_ROUND_PACK_SEMIRAW(frac, exp);
		} else {
			/*
			 * Twenty-four bits or fewer: the integer is the mantissa,
			 * shifted up until its leading one reaches bit 23. Nothing is
			 * discarded, so there is nothing to round.
			 */
			frac = x << (SF_EXP_EXACT_MAX - exp);
		}
	} else {
		exp  = 0;
		frac = 0;
	}

	r.bits.exp  = exp;
	r.bits.frac = frac;
	r.bits.sign = 0;

	return r.f;
}
