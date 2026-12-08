/*
 * fixunssfsi.c -- float to unsigned int, truncating.
 *
 * GCC emits a call to this for a cast from `float' to `unsigned int'.
 *
 * Two of its answers are worth reading before trusting them, because C
 * leaves both cases undefined and this implementation picks unobvious values:
 *
 *   a negative value whose magnitude is at least one  ->  0xffffffff
 *   a positive value too large to represent           ->  0
 *
 * The second is the surprising one -- a caller might reasonably expect
 * saturation to 0xffffffff -- but both are computed from the sign alone,
 * negating it into the result, so the positive overflow path can only
 * produce zero. Anything whose magnitude is below one, of either sign, gives
 * 0 the ordinary way.
 *
 * This is soft-fp's FP_TO_INT. The exponent is a signed int, and the range
 * test is FP_TO_INT's own: one `||' condition -- too big, or negative --
 * whose limit is `159 - (0 || sign)', with the answer formed as soft-fp does
 * (zero, complemented if negative). The fields are read through soft-fp's
 * bit-field union (sf_raw_t).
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

/* The implicit leading one, at the top of the stored mantissa. */
#define SF_IMPLICIT_BIT     0x800000

/*
 * Exponent landmarks, all biased by 127:
 *
 *   126  the largest exponent whose value is still below one
 *   150  the exponent at which the stored mantissa is already the integer --
 *        2^23 scaled by 2^23 -- so neither shift is needed
 *   158  2^31, and 159 is 2^32: the first magnitude that will not fit
 */
#define SF_EXP_BELOW_ONE    126
#define SF_EXP_UNSHIFTED    150
#define SF_EXP_TOO_BIG      159

/*
 * Convert a to unsigned int, truncating toward zero; out of range a positive
 * a gives 0 and a negative one of magnitude 1 or more all ones.
 */
unsigned int __fixunssfsi(float fa)
{
	sf_raw_t a;
	u32  frac;
	s32  exp;
	s32  sign;
	u32  r;

	a.f = fa;
	frac = a.bits.frac;
	exp  = a.bits.exp;
	sign = a.bits.sign;

	if (exp <= SF_EXP_BELOW_ONE) {
		/* Below one in magnitude, either sign: the integer part is zero. */
		r = 0;
	} else if (exp >= SF_EXP_TOO_BIG - (0 || sign) || sign) {
		/*
		 * Out of range, or negative and therefore unrepresentable. The limit
		 * is FP_TO_INT's `rsize - (rsigned > 0 || X_s)' with rsigned = 0: one
		 * lower for a negative value, which costs nothing because every
		 * negative value that gets here is out of range anyway. The answer is
		 * soft-fp's unsigned overflow value: zero, all ones if negative.
		 */
		r = 0;
		if (sign) {
			r = ~r;
		}
	} else {
		frac |= SF_IMPLICIT_BIT;

		/*
		 * The mantissa is the value scaled by 2^23, so the exponent says which
		 * way to move it. Truncation toward zero is the whole rounding policy
		 * -- bits shifted off the bottom are discarded and never looked at.
		 */
		if (exp >= SF_EXP_UNSHIFTED) {
			r = frac << (exp - SF_EXP_UNSHIFTED);
		} else {
			r = frac >> (SF_EXP_UNSHIFTED - exp);
		}
	}
	return r;
}
