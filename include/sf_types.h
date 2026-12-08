/*
 * sf_types.h -- the types and constants the hand-written single-precision
 * routines share.
 *
 * An IEEE-754 single as the soft-float ABI hands it over. `bits' is how the
 * value arrives: the ABI passes a `float' in an integer register, so reading
 * the bits is a union and not a cast -- a cast would be a conversion and would
 * call back into this library.
 *
 * Each .c here is its own translation unit, one function (or alias pair) per
 * file, so that a program links only what it calls. This header holds the
 * union, the field constants, and the two sequences that pairs of routines
 * repeat (SF_CMP_FIELDS, SF_ROUND_PACK_SEMIRAW at the end). Those are macros
 * because they work directly on the calling routine's local variables.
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

#ifndef SF_TYPES_H
#define SF_TYPES_H
#include "sf_int.h"

typedef union {
	float f;
	u32   bits;
} sf_t;

/*
 * soft-fp's own view of a single (FP_UNPACK_RAW_S's union), fields in
 * little-endian order. The union is explicitly word aligned, so that even
 * under -fpack-struct GCC reads the fields straight out of the register
 * (`<< 9 >> 9', `<< 1 >> 24', `>> 31'); packed, it would go through the
 * stack a byte at a time.
 */
typedef union {
	float f;
	struct {
		u32 frac : 23;
		u32 exp  : 8;
		u32 sign : 1;
	} bits;
} __attribute__((aligned(4))) sf_raw_t;

/*
 * The three fields of a single, masked out: the comparisons and
 * __fixunssfsi read them this way.
 */
#define SF_FRAC_MASK        0x7fffff
#define SF_FRAC(b)          ((b) & SF_FRAC_MASK)
#define SF_EXP(b)           (((b) >> 23) & 0xff)
#define SF_SIGN(b)          ((b) >> 31)

/*
 * The same two fields shifted out instead, `<< 9 >> 9' and `<< 1 >> 24': how
 * GCC reads soft-fp's bit-field union out of a register, and so how __divsf3
 * reads them. The value is the same as SF_FRAC/SF_EXP; the code is not.
 */
#define SF_FRAC_BITFIELD(b) (((b) << 9) >> 9)
#define SF_EXP_BITFIELD(b)  (((b) << 1) >> 24)

/*
 * The exponent of an infinity or a NaN (soft-fp's _FP_EXPMAX_S). With a zero
 * fraction it is an infinity, with any other a NaN.
 */
#define SF_EXP_MAX          255

/* Bit 22 of the stored fraction: set in a quiet NaN, clear in a signalling one. */
#define SF_QNANBIT          0x400000

/* soft-fp's _FP_NANFRAC_S: every fraction bit set, so the NaN is 0x7fffffff. */
#define SF_NANFRAC          0x7fffff

/*
 * soft-fp's working form: the 23-bit fraction shifted up past three guard bits
 * (_FP_WORKBITS), so bits 3..25, with the implicit one at bit 26
 * (_FP_IMPLBIT_SH_S) and five spare bits on top.
 */
#define SF_WORKBITS         3
#define SF_WFRACBITS        27                  /* 1 + 23 + 3 */
#define SF_WFRACXBITS       5                   /* 32 - 27: spare bits on top */
#define SF_IMPLBIT_SH       (1u << 26)

/* Rounding in that form: the guard bits, and "exactly half" of them. */
#define SF_GUARD_MASK       ((1u << SF_WORKBITS) - 1)
#define SF_ROUND_HALF       (1u << (SF_WORKBITS - 1))

/*
 * Exponent landmarks of the integer-to-float conversions, biased by 127:
 *
 *   158 - clz  is the exponent of the value, because a number whose highest
 *              set bit is `31 - clz' is 2^(31-clz) scaled by its mantissa
 *   150        the largest exponent that still fits in 24 bits, so nothing is
 *              lost and no rounding is needed
 *   153        the largest that can be shifted *up* into working position
 */
#define SF_EXP_FOR_MSB31    158
#define SF_EXP_EXACT_MAX    150
#define SF_EXP_SHIFT_UP_MAX 153

/*
 * soft-fp's _FP_CMP over unpacked fields, as __gtsf2 (gesf2.c) and __ltsf2
 * (lesf2.c) both write it: r gets -1, 0 or 1 as a < b, a == b or a > b, or
 * `unordered' when either is a NaN. The fields are the caller's locals aSign,
 * aExp, aFrac, bSign, bExp and bFrac, exponents signed.
 *
 * Zero is the one value with two spellings, so it is taken out before the
 * sign is consulted -- otherwise -0.0 would sort below +0.0. Past that, a's
 * sign read as a direction answers whenever a is the larger in magnitude,
 * and the opposite whenever b is.
 */
#define SF_CMP_FIELDS(r, unordered)	do {                                            \
		/* A NaN on either side: no ordering exists. */                             \
		if ((aExp == SF_EXP_MAX && aFrac != 0) || (bExp == SF_EXP_MAX && bFrac != 0)) { \
			(r) = (unordered);                                                      \
		} else {                                                                    \
			int aIsZero;                                                            \
			int bIsZero;                                                            \
                                                                                    \
			aIsZero = (!aExp && aFrac == 0) ? 1 : 0;                                \
			bIsZero = (!bExp && bFrac == 0) ? 1 : 0;                                \
                                                                                    \
			if (aIsZero && bIsZero) {                                               \
				(r) = 0;                                                            \
			} else if (aIsZero) {                                                   \
				(r) = bSign ? 1 : -1;                                               \
			} else if (bIsZero) {                                                   \
				(r) = aSign ? -1 : 1;                                               \
			} else if (aSign != bSign) {                                            \
				(r) = aSign ? -1 : 1;                                               \
			} else if (aExp > bExp) {                                               \
				(r) = aSign ? -1 : 1;                                               \
			} else if (aExp < bExp) {                                               \
				(r) = aSign ? 1 : -1;                                               \
			} else if (aFrac > bFrac) {                                             \
				(r) = aSign ? -1 : 1;                                               \
			} else if (bFrac > aFrac) {                                             \
				(r) = aSign ? 1 : -1;                                               \
			} else {                                                                \
				(r) = 0;                                                            \
			}                                                                       \
		}                                                                           \
	} while (0)

/*
 * The rounding half of FP_FROM_INT_S and _FP_PACK_SEMIRAW_S, as __floatsisf
 * and __floatunsisf share it. frac holds the magnitude, already shifted down
 * with a sticky bit if it had more bits than the working form, and exp its
 * (signed) exponent; both are the caller's variables. On exit frac is the
 * stored 23-bit mantissa and exp the biased exponent, an overflow giving
 * infinity.
 */
#define SF_ROUND_PACK_SEMIRAW(frac, exp)	do {                                    \
		if (SF_EXP_SHIFT_UP_MAX - (exp) > 0) {                                      \
			(frac) <<= SF_EXP_SHIFT_UP_MAX - (exp);                                 \
		}                                                                           \
                                                                                    \
		/*                                                                          \
		 * The leading one is implicit in the stored form, so it goes               \
		 * now -- which is also what makes a carry out of the mantissa              \
		 * visible as that bit coming back.                                         \
		 */                                                                         \
		(frac) &= ~SF_IMPLBIT_SH;                                                   \
                                                                                    \
		/*                                                                          \
		 * Round to nearest. The one case that does not round up is an              \
		 * exact half with an even mantissa -- guard bits `100' and a               \
		 * clear bit above them -- which is the four-bit pattern `0100'.            \
		 */                                                                         \
		if ((frac) & SF_GUARD_MASK) {                                               \
			if (((frac) & ((SF_GUARD_MASK << 1) | 1)) != SF_ROUND_HALF) {           \
				(frac) += SF_ROUND_HALF;                                            \
			}                                                                       \
		}                                                                           \
                                                                                    \
		if ((frac) & SF_IMPLBIT_SH) {                                               \
			/*                                                                      \
			 * The mantissa carried all the way out: the value is now               \
			 * the next power of two, so the exponent takes the carry.              \
			 */                                                                     \
			(frac) &= ~SF_IMPLBIT_SH;                                               \
			(exp)++;                                                                \
                                                                                    \
			if ((exp) == SF_EXP_MAX) {                                              \
				/*                                                                  \
				 * Too large: infinity, the maximum exponent with an                \
				 * empty mantissa.                                                  \
				 */                                                                 \
				(frac) = 0;                                                         \
			}                                                                       \
		}                                                                           \
                                                                                    \
		(frac) >>= SF_WORKBITS;                                                     \
                                                                                    \
		/* PACK_SEMIRAW's NaN check; unreachable from an integer. */                \
		if ((exp) == SF_EXP_MAX && (frac) != 0) {                                   \
			(frac) |= SF_QNANBIT;                                                   \
		}                                                                           \
	} while (0)

#endif
