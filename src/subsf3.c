/*
 * subsf3.c -- single-precision subtract.
 *
 * GCC emits a call to this for every subtraction between two floats.
 *
 * This is GCC's soft-fp FP_SUB_S, written out with soft-fp's own structure
 * and label names:
 *
 *   FP_UNPACK_SEMIRAW_S    fields taken raw, the fraction shifted up past
 *                          three guard bits, no implicit one inserted
 *   _FP_SUB                b's sign flipped unless b is a NaN
 *   _FP_ADD_INTERNAL       same effective sign adds, otherwise subtracts; each
 *                          splits on the exponent difference (> 0, < 0, == 0),
 *                          with zero, subnormal, infinity and NaN handled
 *                          inside the arm that meets them rather than up
 *                          front. add1/add2/sub1/sub2 align the smaller
 *                          operand, add3 handles a carry and sub3/norm a
 *                          borrow -- renormalised with one call to __clzsi2
 *   _FP_CHOOSENAN_SEMIRAW  two NaNs meeting
 *   _FP_PACK_SEMIRAW       round to nearest even, carry, quiet a NaN, pack
 *
 * Three of the NaN conventions differ from what a reading of IEEE-754 alone
 * would suggest:
 *
 *   * The invalid-operation NaN is 0x7fffffff, sign 0: inf - inf gives the
 *     all-ones fraction. Same constant and convention as __divsf3.
 *   * NaN minus NaN prefers that invalid NaN over either payload if a quiet
 *     bit is set on either operand (bit 22 of fracA|fracB); only two
 *     signalling NaNs keep a's payload and sign.
 *   * A NaN b keeps its own sign: _FP_SUB does not flip a NaN's sign, so
 *     1 - (-sNaN) is negative. Any lone NaN comes back with its payload and
 *     its quiet bit set.
 *
 * Fields are unpacked and packed through soft-fp's bit-field union, sf_raw_t
 * (sf_types.h), so writing each field narrows it to its width.
 * _FP_CHOOSENAN_SEMIRAW shifts both fractions down by three, chooses, and
 * shifts the result back up, as soft-fp does. The NaN test in the pack is
 * `exp == 255', where soft-fp's older form tests !_FP_EXP_NORMAL; the
 * exponent is always 0..255 there, so the two agree.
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
 * The semi-raw working form (constants in sf_types.h): the 23-bit stored
 * fraction shifted up past three guard bits, so bits 3..25, with no implicit
 * one. The implicit one belongs at bit 26, and it is inserted only into the
 * operand being shifted to align -- the larger operand's is "accounted for
 * later", by testing bit 26 of the result: a carry into it means the
 * exponent goes up, a borrow out of it means the result needs renormalising.
 *
 * soft-fp's _FP_NANFRAC_S, every fraction bit set, already in working
 * position: 0x03fffff8. It packs to 0x7fffffff.
 */
#define SF_NANFRAC_SH       (SF_NANFRAC << SF_WORKBITS)

/* _FP_EXP_NORMAL: neither zero/subnormal (0) nor infinity/NaN (255). */
#define SF_EXP_NORMAL(e)    ((((e) + 1) & SF_EXP_MAX) > 1)

/*
 * _FP_FRAC_SRS_1: shift right by `n', ORing everything shifted out into bit 0
 * so that rounding can still tell "exactly half" from "just over". Valid for
 * 1 <= n <= 31; every caller has checked n against SF_WFRACBITS first.
 */
#define SF_FRAC_SRS(f, n)   ((((f) << (32 - (n))) != 0) | ((f) >> (n)))

/* The same for a shift of one, which soft-fp spells without the compare. */
#define SF_FRAC_SRS1(f)     (((f) >> 1) | ((f) & 1))

/* Return a - b in single precision, rounded to nearest. */
float __subsf3(float a, float b)
{
	sf_raw_t ua, ub, ur;
	u32  fracA, fracB, fracR;
	s32  expA, expB, expR;
	u32  signA, signB, signR;
	s32  ediff;
	s32  diff;

	ua.f = a;
	ub.f = b;

	/* FP_UNPACK_SEMIRAW_S, twice. */
	fracB = ub.bits.frac << SF_WORKBITS;
	fracA = ua.bits.frac << SF_WORKBITS;
	expB  = ub.bits.exp;
	signB = ub.bits.sign;
	expA  = ua.bits.exp;
	signA = ua.bits.sign;

	/*
	 * _FP_SUB: a - b is a + (-b), so flip b's sign -- unless b is a NaN, whose
	 * sign is part of the payload and passes through untouched. That is why
	 * 1 - (-sNaN) comes back negative.
	 */
	if (!(expB == SF_EXP_MAX && fracB != 0)) {
		signB ^= 1;
	}

	/* _FP_ADD_INTERNAL from here on. */
	if (signA == signB) {
		/* ======== the magnitudes add ======== */
		signR = signA;
		ediff = expA - expB;

		if (ediff > 0) {
			expR = expA;

			if (expB == 0) {
				/* b is zero or subnormal */
				if (fracB == 0) {
					fracR = fracA;
					goto done;
				}

				/* A subnormal's exponent is really one, not zero. */
				ediff--;

				if (ediff == 0) {
					fracR = fracA + fracB;
					goto add3;
				}

				if (expA == SF_EXP_MAX) {
					fracR = fracA;
					goto done;
				}

				goto add1;
			} else if (expA == SF_EXP_MAX) {
				/* a is infinity or NaN, b is finite */
				fracR = fracA;
				goto done;
			}

			fracB |= SF_IMPLBIT_SH;
add1:
			/* Too far down to reach even the sticky bit: b is just sticky. */
			if (ediff <= SF_WFRACBITS) {
				fracB = SF_FRAC_SRS(fracB, ediff);
			} else if (fracB != 0) {
				fracB = 1;
			}

			fracR = fracA + fracB;
		} else if (ediff < 0) {
			ediff = -ediff;
			expR  = expB;

			if (expA == 0) {
				/* a is zero or subnormal */
				if (fracA == 0) {
					fracR = fracB;
					goto done;
				}

				ediff--;

				if (ediff == 0) {
					fracR = fracB + fracA;
					goto add3;
				}

				if (expB == SF_EXP_MAX) {
					fracR = fracB;
					goto done;
				}

				goto add2;
			} else if (expB == SF_EXP_MAX) {
				/* b is infinity or NaN, a is finite */
				fracR = fracB;
				goto done;
			}

			fracA |= SF_IMPLBIT_SH;
add2:
			if (ediff <= SF_WFRACBITS) {
				fracA = SF_FRAC_SRS(fracA, ediff);
			} else if (fracA != 0) {
				fracA = 1;
			}

			fracR = fracB + fracA;
		} else {
			/* ediff == 0 */
			if (!SF_EXP_NORMAL(expA)) {
				if (expA == 0) {
					/* both zero or subnormal: the sum is exact */
					expR = 0;

					if (fracA == 0) {
						fracR = fracB;
						goto done;
					}

					if (fracB == 0) {
						fracR = fracA;
						goto done;
					}

					fracR = fracA + fracB;

					/* Two subnormals can add up to the smallest normal. */
					if (fracR & SF_IMPLBIT_SH) {
						fracR &= ~SF_IMPLBIT_SH;
						expR = 1;
					}

					goto done;
				}

				/* both infinity or NaN */
				expR = SF_EXP_MAX;

				if (fracA == 0) {
					fracR = fracB;
				} else if (fracB == 0) {
					fracR = fracA;
				} else {
					goto choose_nan;
				}

				goto done;
			}

			/*
			 * Both normal with the same exponent: the two implicit ones add
			 * to a carry, so the exponent goes up by one unconditionally and
			 * the fraction cannot overflow after the shift.
			 */
			fracR = fracA + fracB;
			expR  = expA + 1;

			if (expR == SF_EXP_MAX) {
				/* _FP_OVERFLOW_SEMIRAW, rounding to nearest: infinity */
				fracR = 0;
				goto done;
			}

			fracR = SF_FRAC_SRS1(fracR);
			goto done;
		}
add3:
		/* A carry into the implicit position: renormalise one place. */
		if (fracR & SF_IMPLBIT_SH) {
			fracR &= ~SF_IMPLBIT_SH;
			expR++;
			fracR = SF_FRAC_SRS1(fracR);

			if (expR == SF_EXP_MAX) {
				fracR = 0;
			}
		}

		goto done;
	}

	/* ======== the magnitudes subtract ======== */
	ediff = expA - expB;

	if (ediff > 0) {
		expR  = expA;
		signR = signA;

		if (expB == 0) {
			if (fracB == 0) {
				fracR = fracA;
				goto done;
			}

			ediff--;

			if (ediff == 0) {
				fracR = fracA - fracB;
				goto sub3;
			}

			if (expA == SF_EXP_MAX) {
				fracR = fracA;
				goto done;
			}

			goto sub1;
		} else if (expA == SF_EXP_MAX) {
			fracR = fracA;
			goto done;
		}

		fracB |= SF_IMPLBIT_SH;
sub1:
		if (ediff <= SF_WFRACBITS) {
			fracB = SF_FRAC_SRS(fracB, ediff);
		} else if (fracB != 0) {
			fracB = 1;
		}

		fracR = fracA - fracB;
	} else if (ediff < 0) {
		ediff = -ediff;
		expR  = expB;
		signR = signB;

		if (expA == 0) {
			if (fracA == 0) {
				fracR = fracB;
				goto done;
			}

			ediff--;

			if (ediff == 0) {
				fracR = fracB - fracA;
				goto sub3;
			}

			if (expB == SF_EXP_MAX) {
				fracR = fracB;
				goto done;
			}

			goto sub2;
		} else if (expB == SF_EXP_MAX) {
			fracR = fracB;
			goto done;
		}

		fracA |= SF_IMPLBIT_SH;
sub2:
		if (ediff <= SF_WFRACBITS) {
			fracA = SF_FRAC_SRS(fracA, ediff);
		} else if (fracA != 0) {
			fracA = 1;
		}

		fracR = fracB - fracA;
	} else {
		/* ediff == 0 */
		if (!SF_EXP_NORMAL(expA)) {
			if (expA == 0) {
				/* both zero or subnormal: the difference is exact */
				expR = 0;

				if (fracA == 0) {
					fracR = fracB;

					/* 0 - 0 is +0 when rounding to nearest. */
					signR = (fracB == 0) ? 0 : signB;
					goto done;
				}

				if (fracB == 0) {
					fracR = fracA;
					signR = signA;
					goto done;
				}

				fracR = fracA - fracB;
				signR = signA;

				/* A borrow out of the top: b was the larger, so negate. */
				if (fracR & SF_IMPLBIT_SH) {
					fracR = fracB - fracA;
					signR = signB;
				} else if (fracR == 0) {
					signR = 0;
				}

				goto done;
			}

			/* both infinity or NaN, of opposite effective sign */
			expR = SF_EXP_MAX;

			if (fracA == 0) {
				if (fracB == 0) {
					/* inf - inf has no answer: the invalid-operation NaN */
					signR = 0;
					fracR = SF_NANFRAC_SH;
				} else {
					signR = signB;
					fracR = fracB;
				}
			} else {
				if (fracB == 0) {
					signR = signA;
					fracR = fracA;
				} else {
					goto choose_nan;
				}
			}

			goto done;
		}

		/* Both normal, same exponent: the implicit ones cancel exactly. */
		expR  = expA;
		fracR = fracA - fracB;
		signR = signA;

		if (fracR & SF_IMPLBIT_SH) {
			fracR = fracB - fracA;
			signR = signB;
		} else if (fracR == 0) {
			/* exact cancellation, which is +0 when rounding to nearest */
			expR  = 0;
			signR = 0;
			goto done;
		}

		goto norm;
	}
sub3:
	/*
	 * A borrow out of the implicit position: the larger operand's leading one
	 * was cancelled, so find the new leading one and move it up there.
	 */
	if (!(fracR & SF_IMPLBIT_SH)) {
		goto done;
	}

	fracR &= SF_IMPLBIT_SH - 1;
norm:
	diff   = __clzsi2(fracR) - SF_WFRACXBITS;
	fracR <<= diff;

	if (expR <= diff) {
		/* Not enough exponent to normalise into: the result is subnormal. */
		diff  = diff - expR + 1;
		fracR = SF_FRAC_SRS(fracR, diff);
		expR  = 0;
	} else {
		expR  -= diff;
		fracR &= ~SF_IMPLBIT_SH;
	}

	goto done;

choose_nan:
	/*
	 * _FP_CHOOSENAN for two NaNs, as this library's sfp-machine.h defines it:
	 * a quiet bit on either operand gives the invalid-operation NaN; only two
	 * signalling NaNs keep a's payload.
	 */
	fracA >>= SF_WORKBITS;
	fracB >>= SF_WORKBITS;

	if ((fracA | fracB) & SF_QNANBIT) {
		signR = 0;
		fracR = SF_NANFRAC;
	} else {
		signR = signA;
		fracR = fracA;
	}

	fracR <<= SF_WORKBITS;

done:
	/* _FP_PACK_SEMIRAW: round to nearest, ties to even, on the guard bits. */
	if (fracR & 7) {
		if ((fracR & 15) != 4) {
			fracR += 4;
		}
	}

	/* Rounding carried into the implicit position. */
	if (fracR & SF_IMPLBIT_SH) {
		fracR &= ~SF_IMPLBIT_SH;
		expR++;

		if (expR == SF_EXP_MAX) {
			fracR = 0;
		}
	}

	fracR >>= SF_WORKBITS;

	/*
	 * A NaN keeps its payload, quieted. soft-fp's older spelling tests
	 * !_FP_EXP_NORMAL and then excludes exponent zero; the exponent is always
	 * 0..255 here, so that is this test.
	 */
	if (expR == SF_EXP_MAX && fracR != 0) {
		fracR |= SF_QNANBIT;
	}

	/*
	 * Writing the fields narrows them: 23 bits of fraction, 8 of exponent,
	 * 1 of sign.
	 */
	ur.bits.frac = fracR;
	ur.bits.exp  = expR;
	ur.bits.sign = signR;

	return ur.f;
}
