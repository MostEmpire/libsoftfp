/*
 * sfp-machine.h -- the TC32 machine description the soft-fp templates in this
 * directory are instantiated with.
 *
 * The templates are glibc 2.17's soft-fp (soft-fp.h, op-*.h, single.h,
 * double.h, quad.h; the same code GCC 4.8 ships in libgcc/soft-fp). In that
 * version __negsf2 and __negdf2 go through the canonical unpack and pack, so
 * a NaN comes back quieted and a subnormal is normalised on the way, and
 * those two routines call __clzsi2.
 *
 * The settings:
 *
 *   * 32-bit words: a double is two words (op-2.h), a single one (op-1.h).
 *   * No widening multiply or divide in the ISA. umul_ppmm and udiv_qrnnd are
 *     longlong.h's portable C (sfp/longlong.h): the significand multiply is
 *     four 16x16 products, the divide two half-word steps through
 *     __udivsi3 / __umodsi3. A single divides through udiv_norm.
 *   * Leading zeros are counted with __builtin_clz, a call to tc32.c's
 *     __clzsi2 (op-common.h's default __FP_CLZ).
 *   * Round to nearest, no exception flags: soft-fp's defaults.
 *   * The invalid-operation NaN is all fraction bits set, sign 0
 *     (0x7fffffff / 0x7fffffffffffffff), and two NaNs meeting give that NaN
 *     if either is quiet, otherwise X's payload and sign (the same
 *     convention as subsf3.c and divsf3.c).
 *
 * Every routine built on these templates is compiled at -O3, with
 * `#pragma GCC optimize ("O3", "no-schedule-insns", "no-schedule-insns2")'
 * in its file. The two no-schedule options keep the TC32 back end's default:
 * an optimize pragma would otherwise reset both instruction schedulers to
 * the -O level's default and turn them on.
 */

/*
 * Parts adapted from GCC 4.5.1, gcc/config/rs6000/sfp-machine.h:
 *   Copyright (C) 1997, 1998, 1999, 2006, 2007 Free Software Foundation, Inc.
 *   Distributed under the GNU Lesser General Public License, version 2.1 or
 *   later, with the linking exception stated in soft-fp.h.
 *
 * The TC32 settings:
 *   Copyright (C) 2026 The libsoftfp authors.
 *   Distributed under the same terms.
 */
#ifndef SFP_MACHINE_H
#define SFP_MACHINE_H

#define _FP_W_TYPE_SIZE		32
#define _FP_W_TYPE		unsigned long
#define _FP_WS_TYPE		signed long
#define _FP_I_TYPE		long

#define _FP_MUL_MEAT_S(R,X,Y)				\
  _FP_MUL_MEAT_1_wide(_FP_WFRACBITS_S,R,X,Y,umul_ppmm)
#define _FP_MUL_MEAT_D(R,X,Y)				\
  _FP_MUL_MEAT_2_wide(_FP_WFRACBITS_D,R,X,Y,umul_ppmm)
#define _FP_MUL_MEAT_Q(R,X,Y)				\
  _FP_MUL_MEAT_4_wide(_FP_WFRACBITS_Q,R,X,Y,umul_ppmm)

#define _FP_DIV_MEAT_S(R,X,Y)	_FP_DIV_MEAT_1_udiv_norm(S,R,X,Y)
#define _FP_DIV_MEAT_D(R,X,Y)	_FP_DIV_MEAT_2_udiv(D,R,X,Y)
#define _FP_DIV_MEAT_Q(R,X,Y)	_FP_DIV_MEAT_4_udiv(Q,R,X,Y)

#define _FP_NANFRAC_S		((_FP_QNANBIT_S << 1) - 1)
#define _FP_NANFRAC_D		((_FP_QNANBIT_D << 1) - 1), -1
#define _FP_NANFRAC_Q		((_FP_QNANBIT_Q << 1) - 1), -1, -1, -1
#define _FP_NANSIGN_S		0
#define _FP_NANSIGN_D		0
#define _FP_NANSIGN_Q		0

#define _FP_KEEPNANFRACP 1

#define _FP_CHOOSENAN(fs, wc, R, X, Y, OP)			\
  do {								\
    if ((_FP_FRAC_HIGH_RAW_##fs(X) |				\
	 _FP_FRAC_HIGH_RAW_##fs(Y)) & _FP_QNANBIT_##fs)		\
      {								\
	R##_s = _FP_NANSIGN_##fs;				\
	_FP_FRAC_SET_##wc(R,_FP_NANFRAC_##fs);			\
      }								\
    else							\
      {								\
	R##_s = X##_s;						\
	_FP_FRAC_COPY_##wc(R,X);				\
      }								\
    R##_c = FP_CLS_NAN;						\
  } while (0)

#define	__LITTLE_ENDIAN	1234
#define	__BIG_ENDIAN	4321
#define __BYTE_ORDER	__LITTLE_ENDIAN

/* Define ALIASNAME as a strong alias for NAME.  */
#define strong_alias(name, aliasname) _strong_alias(name, aliasname)
#define _strong_alias(name, aliasname) \
  extern __typeof (name) aliasname __attribute__ ((alias (#name)));

#endif
