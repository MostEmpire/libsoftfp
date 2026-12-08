/*
 * divsf3.c -- single-precision divide.
 *
 * GCC emits a call to this for every division between two floats.
 *
 * This is GCC's soft-fp FP_DIV_S, written out with soft-fp's structure:
 *
 *   FP_UNPACK_S            each operand classified -- normal, zero, infinity
 *                          or NaN -- and a subnormal normalised with __clzsi2
 *                          (one call per operand)
 *   _FP_DIV                a sixteen-way switch on (classA << 2) | classB,
 *                          which GCC emits as a 64-byte jump table in
 *                          .rodata.__divsf3
 *   _FP_DIV_MEAT_1_udiv_norm   the significand divide, through longlong.h's
 *                          portable udiv_qrnnd: two half-word steps, each a
 *                          `/' and a `%' by the divisor's high half -- two
 *                          calls each to __udivsi3 and __umodsi3
 *   _FP_PACK_CANONICAL     round to nearest even, carry, overflow to
 *                          infinity, the subnormal path, quiet a NaN
 *
 * By table entry, the special cases are:
 *
 *     infinity   finite/0, inf/finite, inf/0              (entries 1, 8, 9)
 *     zero       0/finite, finite/inf, 0/inf              (entries 2, 4, 6)
 *     invalid    0/0, inf/inf                             (entries 5, 10)
 *     propagate  b's NaN (entries 3, 7, 11), a's NaN (12, 13, 14),
 *                choose between two NaNs (entry 15)
 *
 * Three of the results are not what a direct reading of IEEE-754 would give:
 *
 *   * The invalid-operation NaN is 0x7fffffff, sign 0, not 0x7fc00000:
 *     soft-fp's _FP_NANFRAC_S for this configuration (entries 5 and 10).
 *   * NaN divided by NaN prefers that invalid NaN over either operand if
 *     either has its quiet bit set (entry 15 tests bit 22 of fracA|fracB);
 *     only two signalling NaNs keep a's payload and sign.
 *   * A lone NaN keeps its own sign and payload, quieted.
 *
 * The NORMAL/NORMAL case is also the switch's default, which no index can
 * reach.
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

/* The exponent bias of a single. */
#define SF_EXP_BIAS         127

/* The implicit leading one, in the stored (raw) fraction. */
#define SF_IMPLBIT          0x800000

/*
 * The canonical working form is soft-fp's (sf_types.h): implicit one at bit
 * 26, three guard bits below the fraction, five spare bits on top. A carry out
 * of rounding lands on bit 27 -- soft-fp's _FP_OVERFLOW_S.
 */
#define SF_FRACXBITS        8                   /* 32 - 24 */
#define SF_OVERFLOW         (1u << 27)

/*
 * The classes, soft-fp's own numbering, and the index the division switches
 * on: the sixteen entries of its jump table.
 */
#define SF_CLS_NORMAL       0
#define SF_CLS_ZERO         1
#define SF_CLS_INF          2
#define SF_CLS_NAN          3

#define SF_CLS_COMBINE(x, y)    (((x) << 2) | (y))

/*
 * longlong.h's half-word base and halves: __ll_B, __ll_lowpart and
 * __ll_highpart.
 */
#define SF_LL_B             0x10000u
#define SF_LL_LOW(t)        ((t) & 0xffff)
#define SF_LL_HIGH(t)       ((t) >> 16)

/*
 * _FP_UNPACK_CANONICAL: classify one operand. A finite non-zero operand comes
 * back with its implicit one at bit 26 and an unbiased exponent; a subnormal
 * is normalised here, with __clzsi2 finding its leading one, so that the
 * division only ever sees normalised significands. A NaN keeps its raw
 * fraction, which is all the switch needs to choose and quiet it.
 *
 * The subnormal exponent works out as -118 - clz:
 * the value is frac * 2^-149, it moves up clz - 8 places to reach bit 23, and
 * -149 - (clz - 8) + 23 = -118 - clz.
 */
static __attribute__((always_inline)) inline s32
sf_unpack_canonical(u32 *pFrac, s32 *pExp)
{
	s32 shift;

	switch (*pExp) {
	case 0:
		if (*pFrac == 0) {
			return SF_CLS_ZERO;
		}

		shift   = __clzsi2(*pFrac) - SF_FRACXBITS;
		*pFrac <<= shift + SF_WORKBITS;
		*pExp  -= SF_EXP_BIAS - 1 + shift;

		return SF_CLS_NORMAL;

	case SF_EXP_MAX:
		return (*pFrac == 0) ? SF_CLS_INF : SF_CLS_NAN;

	default:
		*pFrac  = (*pFrac | SF_IMPLBIT) << SF_WORKBITS;
		*pExp  -= SF_EXP_BIAS;

		return SF_CLS_NORMAL;
	}
}

/*
 * udiv_qrnnd, in longlong.h's portable form __udiv_qrnnd_c: divide the
 * two-word number n1:n0 by d, which must have its top bit set and exceed n1,
 * and return the one-word quotient, leaving the remainder in *pRem.
 *
 * It works in half-words, so each step is an ordinary 32-by-16 division --
 * `/' and `%' by d's high half, which this compiler turns into calls to
 * __udivsi3 and __umodsi3, two of each -- followed by at most two corrections
 * for having ignored d's low half in the estimate.
 */
static __attribute__((always_inline)) inline u32
sf_udiv_qrnnd(u32 *pRem, u32 n1, u32 n0, u32 d)
{
	u32 d1 = SF_LL_HIGH(d);
	u32 d0 = SF_LL_LOW(d);
	u32 q1, q0;
	u32 r1, r0;
	u32 m;

	r1 = n1 % d1;
	q1 = n1 / d1;
	m  = q1 * d0;
	r1 = r1 * SF_LL_B | SF_LL_HIGH(n0);

	if (r1 < m) {
		q1--;
		r1 += d;

		/* No carry out of that add means r1 may still be short. */
		if (r1 >= d) {
			if (r1 < m) {
				q1--;
				r1 += d;
			}
		}
	}

	r1 -= m;

	r0 = r1 % d1;
	q0 = r1 / d1;
	m  = q0 * d0;
	r0 = r0 * SF_LL_B | SF_LL_LOW(n0);

	if (r0 < m) {
		q0--;
		r0 += d;

		if (r0 >= d) {
			if (r0 < m) {
				q0--;
				r0 += d;
			}
		}
	}

	r0 -= m;

	*pRem = r0;

	return q1 * SF_LL_B | q0;
}

/* Return a / b in single precision, rounded to nearest. */
float __divsf3(float a, float b)
{
	sf_t ua, ub, ur;
	u32  fracA, fracB, fracR;
	s32  expA, expB, expR;
	u32  signA, signB, signR;
	s32  clsA, clsB, clsR;
	u32  nh, nl, rem;

	ua.f = a;
	ub.f = b;

	/* FP_UNPACK_S, twice: the raw fields, then the class. */
	fracA = SF_FRAC_BITFIELD(ua.bits);
	expA  = SF_EXP_BITFIELD(ua.bits);
	signA = SF_SIGN(ua.bits);
	clsA  = sf_unpack_canonical(&fracA, &expA);

	fracB = SF_FRAC_BITFIELD(ub.bits);
	expB  = SF_EXP_BITFIELD(ub.bits);
	signB = SF_SIGN(ub.bits);
	clsB  = sf_unpack_canonical(&fracB, &expB);

	/* _FP_DIV */
	signR = signA ^ signB;
	expR  = expA - expB;

	switch (SF_CLS_COMBINE(clsA, clsB)) {
	default:
	case SF_CLS_COMBINE(SF_CLS_NORMAL, SF_CLS_NORMAL):
		/*
		 * _FP_DIV_MEAT_1_udiv_norm. b's significand moves up five places
		 * so that its top bit is set, as udiv_qrnnd requires, and a's goes
		 * up "one full word" -- by 32 places if a < b, or 31 if not, which
		 * is what keeps the quotient's leading one at bit 26 either way.
		 */
		clsR = SF_CLS_NORMAL;

		if (fracA < fracB) {
			expR--;
			nl = 0;
			nh = fracA;
		} else {
			nl = fracA << 31;
			nh = fracA >> 1;
		}

		fracR  = sf_udiv_qrnnd(&rem, nh, nl, fracB << SF_WFRACXBITS);
		fracR |= (rem != 0);
		break;

	case SF_CLS_COMBINE(SF_CLS_NAN, SF_CLS_NAN):
		/*
		 * _FP_CHOOSENAN as this library's sfp-machine.h defines it: a quiet
		 * bit on either operand gives the invalid-operation NaN; only two
		 * signalling NaNs keep a's payload (quieted by the pack below).
		 */
		if ((fracA | fracB) & SF_QNANBIT) {
			signR = 0;
			fracR = SF_NANFRAC;
		} else {
			signR = signA;
			fracR = fracA;
		}

		clsR = SF_CLS_NAN;
		break;

	case SF_CLS_COMBINE(SF_CLS_NAN, SF_CLS_NORMAL):
	case SF_CLS_COMBINE(SF_CLS_NAN, SF_CLS_INF):
	case SF_CLS_COMBINE(SF_CLS_NAN, SF_CLS_ZERO):
		signR = signA;
		fracR = fracA;
		clsR  = clsA;
		break;

	case SF_CLS_COMBINE(SF_CLS_NORMAL, SF_CLS_NAN):
	case SF_CLS_COMBINE(SF_CLS_INF,    SF_CLS_NAN):
	case SF_CLS_COMBINE(SF_CLS_ZERO,   SF_CLS_NAN):
		signR = signB;
		fracR = fracB;
		clsR  = clsB;
		break;

	case SF_CLS_COMBINE(SF_CLS_NORMAL, SF_CLS_INF):
	case SF_CLS_COMBINE(SF_CLS_ZERO,   SF_CLS_INF):
	case SF_CLS_COMBINE(SF_CLS_ZERO,   SF_CLS_NORMAL):
		clsR = SF_CLS_ZERO;
		break;

	case SF_CLS_COMBINE(SF_CLS_NORMAL, SF_CLS_ZERO):
	case SF_CLS_COMBINE(SF_CLS_INF,    SF_CLS_ZERO):
	case SF_CLS_COMBINE(SF_CLS_INF,    SF_CLS_NORMAL):
		clsR = SF_CLS_INF;
		break;

	case SF_CLS_COMBINE(SF_CLS_INF,    SF_CLS_INF):
	case SF_CLS_COMBINE(SF_CLS_ZERO,   SF_CLS_ZERO):
		/* 0/0 and inf/inf: the invalid-operation NaN */
		signR = 0;
		fracR = SF_NANFRAC;
		clsR  = SF_CLS_NAN;
		break;
	}

	/* _FP_PACK_CANONICAL */
	switch (clsR) {
	case SF_CLS_NORMAL:
		expR += SF_EXP_BIAS;

		if (expR > 0) {
			/* Round to nearest, ties to even, on the guard bits. */
			if (fracR & 7) {
				if ((fracR & 15) != 4) {
					fracR += 4;
				}
			}

			if (fracR & SF_OVERFLOW) {
				fracR &= ~SF_OVERFLOW;
				expR++;
			}

			fracR >>= SF_WORKBITS;

			if (expR >= SF_EXP_MAX) {
				/* overflow, which rounds to infinity */
				expR  = SF_EXP_MAX;
				fracR = 0;
			}
		} else {
			/* The result is subnormal: shift it down to exponent one. */
			expR = -expR + 1;

			if (expR <= SF_WFRACBITS) {
				fracR = (fracR >> expR) | ((fracR << (32 - expR)) != 0);

				if (fracR & 7) {
					if ((fracR & 15) != 4) {
						fracR += 4;
					}
				}

				/*
				 * Rounding carried into bit 26: the largest subnormal
				 * became the smallest normal.
				 */
				if (fracR & SF_IMPLBIT_SH) {
					expR  = 1;
					fracR = 0;
				} else {
					expR = 0;
					fracR >>= SF_WORKBITS;
				}
			} else {
				/*
				 * Underflow to zero. soft-fp writes this as a minimum
				 * fraction of 1 rounded and shifted down, which is 0.
				 */
				expR  = 0;
				fracR = 0;
			}
		}
		break;

	case SF_CLS_ZERO:
		expR  = 0;
		fracR = 0;
		break;

	case SF_CLS_INF:
		expR  = SF_EXP_MAX;
		fracR = 0;
		break;

	case SF_CLS_NAN:
		/* A NaN keeps its payload, quieted. */
		expR   = SF_EXP_MAX;
		fracR |= SF_QNANBIT;
		break;
	}

	/* Writing the fields narrows them: 23 bits, 8 bits, 1 bit. */
	ur.bits = (signR << 31) | ((u32)(u8)expR << 23) | SF_FRAC_BITFIELD(fracR);

	return ur.f;
}
