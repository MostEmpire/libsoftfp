/*
 * floatsisf.c -- signed int to float, rounding to nearest.
 *
 * GCC emits a call to this for a cast from `int' to `float'.
 *
 * A 32-bit integer carries up to 32 significant bits and a single-precision
 * float stores 24, so this conversion can lose information, and most of the
 * code below is about losing it correctly: round to nearest, ties to even,
 * which needs to know not just the bits being dropped but whether anything
 * below them was set.
 *
 * The shape is the same as `__floatunsisf' next door with a sign in front of
 * it: both find the exponent by counting leading zeros -- which is why
 * `__clzsi2' in tc32.c is on the hot path of every such conversion.
 *
 * The exponent is a signed int: it is compared with 150 and 153 as a signed
 * value, and narrowed to eight bits only by the bit-field store at the end.
 *
 * Written in soft-fp's own shape, as __floatunsisf next door is: FP_FROM_INT
 * -- the sign split off, the magnitude converted to unsigned as `ur', the
 * sticky shift for more than 27 bits, the shift up, the implicit bit dropped
 * before rounding -- then FP_PACK_SEMIRAW's NaN check, which cannot fire for
 * an integer, and the bit-field pack.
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
#include "sf_tc32.h"

/*
 * Return the signed int `value' as a float, rounded to nearest, ties to even.
 *
 * The mantissa that will be stored is 23 bits, and rounding needs three more
 * below it -- guard, round and sticky -- so the value is rounded in soft-fp's
 * working form (sf_types.h): the implicit leading one at bit 26 and the three
 * guard bits at 2, 1 and 0. Every path below exists to get the value into that
 * position from wherever it started.
 */
float __floatsisf(int value)
{
	sf_raw_t r;
	s32 exp;
	u32 frac;
	u32 sign;
	u32 ur;

	if (value) {
		sign = (value < 0);
		if (sign) {
			/*
			 * Through unsigned, so INT_MIN wraps to itself rather than
			 * overflowing; as unsigned it is the right magnitude.
			 */
			value = -(u32)value;
		}
		ur = value;

		exp = SF_EXP_FOR_MSB31 - __builtin_clz(ur);

		if (exp > SF_EXP_EXACT_MAX) {
			if (exp > SF_EXP_SHIFT_UP_MAX) {
				/*
				 * More bits than the working form holds. What falls off
				 * the bottom still matters -- it is the difference between
				 * a tie and a value just above one -- so it is collapsed
				 * into a single sticky bit, by moving exactly those bits to
				 * the top of a word and asking whether any survived.
				 */
				ur = (ur >> (exp - SF_EXP_SHIFT_UP_MAX))
				     | ((ur << (32 - (exp - SF_EXP_SHIFT_UP_MAX))) != 0);
			}

			frac = ur;

			SF_ROUND_PACK_SEMIRAW(frac, exp);
		} else {
			/*
			 * Twenty-four bits or fewer: the integer is the mantissa,
			 * shifted up until its leading one reaches bit 23. Nothing is
			 * discarded, so there is nothing to round.
			 */
			frac = value << (SF_EXP_EXACT_MAX - exp);
		}
	} else {
		sign = 0;
		exp  = 0;
		frac = 0;
	}

	r.bits.frac = frac;
	r.bits.exp  = exp;
	r.bits.sign = sign;

	return r.f;
}
