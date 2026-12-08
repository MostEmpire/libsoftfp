/*
 * sf_printf.c -- a printf and two float formatters.
 *
 * Telink's addition to the soft-float library. Three pieces of borrowed code:
 *
 *   kvprintf()   FreeBSD's kernel printf engine (sys/kern/subr_prf.c, the
 *                FreeBSD 6 revision), with its integers narrowed to 32 bits:
 *                uintmax_t and intmax_t are one word here, quad_t two.
 *   sf_printf()  the same engine with the character sink fixed to
 *                sf_putchar(), i.e. putchar(). It does not call kvprintf():
 *                both expand the always-inline body kvprintf_body().
 *   fp2stri(),   Derell Licht's float and double to string conversions from
 *   dbl2stri()   printf2.c, his extension of Georges Menie's printf.
 *
 * The whole unit is built at -O3.
 */

/*
 * kvprintf() and sf_printf():
 *
 * Copyright (c) 1986, 1988, 1991, 1993
 *	The Regents of the University of California.  All rights reserved.
 * (c) UNIX System Laboratories, Inc.
 * All or some portions of this file are derived from material licensed
 * to the University of California by American Telephone and Telegraph
 * Co. or Unix System Laboratories, Inc. and are reproduced herein with
 * the permission of UNIX System Laboratories, Inc.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 4. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 *	@(#)subr_prf.c	8.3 (Berkeley) 1/21/94
 */

/*
 * fp2stri() and dbl2stri():
 *
 * Copyright 2001, 2002 Georges Menie
 * Changes to the original Menie code are Copyright 2009-2013 Daniel D Miller
 * (Derell Licht). Distributed under the GNU Lesser General Public License,
 * version 2 or (at your option) any later version.
 */

/*
 * The changes for libsoftfp (32-bit integers, the shared bodies):
 *   Copyright (C) 2026 The libsoftfp authors.
 *   Distributed under the same terms as the code they change.
 */

#pragma GCC optimize ("O3")
#include <stddef.h>
#include "sf_int.h"
#include "sf_printf.h"

/* A number in base 2, the longest kvprintf writes, plus the NUL. */
#define MAXNBUF		(sizeof(u32) * 8 + 1)

/*
 * The digit for `d' in a number: FreeBSD's hex2ascii(). Here it indexes a
 * string literal rather than hex2ascii_data, which only kvprintf's %D reads
 * (sf_printf's %D reads the literal too).
 */
#define HEX2ASCII_STR	"0123456789abcdefghijklmnopqrstuvwxyz"
#define hex2ascii(d)	(HEX2ASCII_STR[d])

/* FreeBSD's libkern toupper(), for ASCII. */
#define toupper(c)	((c) >= 'a' && (c) <= 'z' ? (c) - ('a' - 'A') : (c))

/*
 * 10 to the power n into mult, the fixed-point multiplier for n decimals,
 * counting in the caller's idx.
 */
#define SF_POW10(mult, idx, n)	do {                                                \
		(mult) = 1;                                                                 \
		for ((idx) = 0; (idx) < (n); (idx)++) {                                     \
			(mult) *= 10;                                                           \
		}                                                                           \
	} while (0)

/*
 * The digits fp2stri and dbl2stri share: write wholeNum to output, then,
 * when dec_digits is non-zero, a point and decimalNum zero-padded on the left
 * to dec_digits digits, and a NUL, each number built in reverse in tbfr with
 * idx as the index. All six are the caller's variables; output is left at the
 * NUL.
 */
#define SF_PUT_FIXED(output, tbfr, idx, wholeNum, decimalNum, dec_digits)	do {    \
		/* convert integer portion */                                               \
		(idx) = 0;                                                                  \
		while ((wholeNum) != 0) {                                                   \
			(tbfr)[(idx)++] = '0' + ((wholeNum) % 10);                              \
			(wholeNum) /= 10;                                                       \
		}                                                                           \
		if ((idx) == 0) {                                                           \
			*(output)++ = '0';                                                      \
		} else {                                                                    \
			while ((idx) > 0) {                                                     \
				*(output)++ = (tbfr)[(idx) - 1];                                    \
				(idx)--;                                                            \
			}                                                                       \
		}                                                                           \
		if ((dec_digits) > 0) {                                                     \
			*(output)++ = '.';                                                      \
                                                                                    \
			/* convert fractional portion */                                        \
			(idx) = 0;                                                              \
			while ((decimalNum) != 0) {                                             \
				(tbfr)[(idx)++] = '0' + ((decimalNum) % 10);                        \
				(decimalNum) /= 10;                                                 \
			}                                                                       \
			/* pad the decimal portion with 0s as necessary */                      \
			while ((idx) < (dec_digits)) {                                          \
				(tbfr)[(idx)++] = '0';                                              \
			}                                                                       \
			if ((idx) == 0) {                                                       \
				*(output)++ = '0';                                                  \
			} else {                                                                \
				while ((idx) > 0) {                                                 \
					*(output)++ = (tbfr)[(idx) - 1];                                \
					(idx)--;                                                        \
				}                                                                   \
			}                                                                       \
		}                                                                           \
		*(output) = 0;                                                              \
	} while (0)

/* FreeBSD's digit table, which kvprintf's %D reads. */
const char hex2ascii_data[] = "0123456789abcdefghijklmnopqrstuvwxyz";

/* Non-zero: fp2stri() and dbl2stri() put a '+' in front of a positive value. */
u32 use_leading_plus;

/* Half a unit in the last place, for 0 to 7 decimals. */
static const float float_rnd_nums[8] = {
	0.5, 0.05, 0.005, 0.0005, 0.00005, 0.000005, 0.0000005, 0.00000005
};

/* The same, for dbl2stri(). */
static const double double_rnd_nums[8] = {
	0.5, 0.05, 0.005, 0.0005, 0.00005, 0.000005, 0.0000005, 0.00000005
};

/* sf_printf's character sink: kvprintf's callback shape, ending in putchar. */
static void sf_putchar(int c, void *arg)
{
	putchar(c);
}

/* The length of `s'. The library has no strlen to call. */
static inline int sf_strlen(const char *s)
{
	int n = 0;

	while (*s++ != '\0') {
		n++;
	}
	return n;
}

/*
 * Write `flt' to `outbfr' (to a static buffer when that is NULL) with
 * `dec_digits' decimals, rounded half up, and return the length written.
 * Only values below 2^32 come out right: the whole part goes through a u32.
 */
u32 fp2stri(char *outbfr, float flt, u32 dec_digits)
{
	static char local_bfr[128];
	char *output = (outbfr == 0) ? local_bfr : outbfr;
	char tbfr[40];
	u32 mult, idx, wholeNum, decimalNum;

	/* extract negative info */
	if (flt < 0.0) {
		*output++ = '-';
		flt *= -1.0;
	} else {
		if (use_leading_plus) {
			*output++ = '+';
		}
	}

	/* handle rounding by adding .5LSB to the floating-point data */
	if (dec_digits < 8) {
		flt += float_rnd_nums[dec_digits];
	}

	/* construct fractional multiplier for specified number of digits */
	SF_POW10(mult, idx, dec_digits);

	wholeNum = (u32)flt;
	decimalNum = (u32)((flt - wholeNum) * mult);

	SF_PUT_FIXED(output, tbfr, idx, wholeNum, decimalNum, dec_digits);

	/* prepare output */
	output = (outbfr == 0) ? local_bfr : outbfr;

	return sf_strlen(output);
}

/*
 * fp2stri() for a double: the same steps in double arithmetic.
 */
u32 dbl2stri(char *outbfr, double dbl, u32 dec_digits)
{
	static char local_bfr[128];
	char *output = (outbfr == 0) ? local_bfr : outbfr;
	char tbfr[40];
	u32 mult, idx, wholeNum, decimalNum;

	/* extract negative info */
	if (dbl < 0.0) {
		*output++ = '-';
		dbl *= -1.0;
	} else {
		if (use_leading_plus) {
			*output++ = '+';
		}
	}

	/* handle rounding by adding .5LSB to the floating-point data */
	if (dec_digits < 8) {
		dbl += double_rnd_nums[dec_digits];
	}

	/* construct fractional multiplier for specified number of digits */
	SF_POW10(mult, idx, dec_digits);

	wholeNum = (u32)dbl;
	decimalNum = (u32)((dbl - wholeNum) * mult);

	SF_PUT_FIXED(output, tbfr, idx, wholeNum, decimalNum, dec_digits);

	/* prepare output */
	output = (outbfr == 0) ? local_bfr : outbfr;

	return sf_strlen(output);
}

/*
 * Put a NUL-terminated ASCII number (base <= 36) in a buffer in reverse
 * order; return an optional length and a pointer to the last character
 * written in the buffer (i.e., the first character of the string).
 * The buffer pointed to by `nbuf' must have length >= MAXNBUF.
 */
static inline char *ksprintn(char *nbuf, u32 num, int base, int *lenp, int upper)
{
	char *p, c;

	p = nbuf;
	*p = '\0';
	do {
		c = hex2ascii(num % base);
		*++p = upper ? toupper(c) : c;
	} while (num /= base);
	if (lenp)
		*lenp = p - nbuf;
	return (p);
}

/*
 * Scaled down version of printf(3).
 *
 * Two additional formats:
 *
 * The format %b is supported to decode error registers.
 * Its usage is:
 *
 *	printf("reg=%b\n", regval, "<base><arg>*");
 *
 * where <base> is the output base expressed as a control character, e.g.
 * \10 gives octal; \20 gives hex.  Each arg is a sequence of characters,
 * the first of which gives the bit number to be inspected (origin 1), and
 * the next characters (up to a control character, i.e. a character <= 32),
 * give the name of the register.  Thus:
 *
 *	kvprintf("reg=%b\n", 3, "\10\2BITTWO\1BITONE\n");
 *
 * would produce output:
 *
 *	reg=3<BITTWO,BITONE>
 *
 * XXX:  %D  -- Hexdump, takes pointer and separator string:
 *		("%6D", ptr, ":")   -> XX:XX:XX:XX:XX:XX
 *		("%*D", len, ptr, " " -> XX XX XX XX ...
 *
 * Output goes to `func' one character at a time, or, when `func' is NULL,
 * into the buffer `arg' (not terminated). Returns the number of characters.
 * `hexdigits' is the table %D reads.
 */
static inline __attribute__((always_inline)) int
kvprintf_body(char const *fmt, void (*func)(int, void *), void *arg, int radix,
	      va_list ap, const char *hexdigits)
{
#define PCHAR(c) {int cc=(c); if (func) (*func)(cc,arg); else *d++ = cc; retval++; }
	char nbuf[MAXNBUF];
	char *d;
	const char *p, *percent, *q;
	u8 *up;
	int ch, n;
	u32 num;
	int base, lflag, qflag, tmp, width, ladjust, sharpflag, neg, sign, dot;
	int cflag, hflag, jflag, tflag, zflag;
	int dwidth, upper;
	char padc;
	int stop = 0, retval = 0;

	num = 0;
	if (!func)
		d = (char *) arg;
	else
		d = NULL;

	if (fmt == NULL)
		fmt = "(fmt null)\n";

	if (radix < 2 || radix > 36)
		radix = 10;

	for (;;) {
		padc = ' ';
		width = 0;
		while ((ch = (u8)*fmt++) != '%' || stop) {
			if (ch == '\0')
				return (retval);
			PCHAR(ch);
		}
		percent = fmt - 1;
		qflag = 0; lflag = 0; ladjust = 0; sharpflag = 0; neg = 0;
		sign = 0; dot = 0; dwidth = 0; upper = 0;
		cflag = 0; hflag = 0; jflag = 0; tflag = 0; zflag = 0;
reswitch:	switch (ch = (u8)*fmt++) {
		case '.':
			dot = 1;
			goto reswitch;
		case '#':
			sharpflag = 1;
			goto reswitch;
		case '+':
			sign = 1;
			goto reswitch;
		case '-':
			ladjust = 1;
			goto reswitch;
		case '%':
			PCHAR(ch);
			break;
		case '*':
			if (!dot) {
				width = va_arg(ap, int);
				if (width < 0) {
					ladjust = !ladjust;
					width = -width;
				}
			} else {
				dwidth = va_arg(ap, int);
			}
			goto reswitch;
		case '0':
			if (!dot) {
				padc = '0';
				goto reswitch;
			}
		case '1': case '2': case '3': case '4':
		case '5': case '6': case '7': case '8': case '9':
				for (n = 0;; ++fmt) {
					n = n * 10 + ch - '0';
					ch = *fmt;
					if (ch < '0' || ch > '9')
						break;
				}
			if (dot)
				dwidth = n;
			else
				width = n;
			goto reswitch;
		case 'b':
			num = (u32)va_arg(ap, int);
			p = va_arg(ap, char *);
			for (q = ksprintn(nbuf, num, *p++, NULL, 0); *q;)
				PCHAR(*q--);

			if (num == 0)
				break;

			for (tmp = 0; *p;) {
				n = *p++;
				if (num & (1 << (n - 1))) {
					PCHAR(tmp ? ',' : '<');
					for (; (n = *p) > ' '; ++p)
						PCHAR(n);
					tmp = 1;
				} else
					for (; *p > ' '; ++p)
						continue;
			}
			if (tmp)
				PCHAR('>');
			break;
		case 'c':
			PCHAR(va_arg(ap, int));
			break;
		case 'D':
			up = va_arg(ap, u8 *);
			p = va_arg(ap, char *);
			if (!width)
				width = 16;
			while (width--) {
				PCHAR(hexdigits[*up >> 4]);
				PCHAR(hexdigits[*up & 0x0f]);
				up++;
				if (width)
					for (q=p;*q;q++)
						PCHAR(*q);
			}
			break;
		case 'd':
		case 'i':
			base = 10;
			sign = 1;
			goto handle_sign;
		case 'h':
			if (hflag) {
				hflag = 0;
				cflag = 1;
			} else
				hflag = 1;
			goto reswitch;
		case 'j':
			jflag = 1;
			goto reswitch;
		case 'l':
			if (lflag) {
				lflag = 0;
				qflag = 1;
			} else
				lflag = 1;
			goto reswitch;
		case 'n':
			if (jflag)
				*(va_arg(ap, s32 *)) = retval;
			else if (qflag)
				*(va_arg(ap, long long *)) = retval;
			else if (lflag)
				*(va_arg(ap, long *)) = retval;
			else if (zflag)
				*(va_arg(ap, u32 *)) = retval;
			else if (hflag)
				*(va_arg(ap, short *)) = retval;
			else if (cflag)
				*(va_arg(ap, char *)) = retval;
			else
				*(va_arg(ap, int *)) = retval;
			break;
		case 'o':
			base = 8;
			goto handle_nosign;
		case 'p':
			base = 16;
			sharpflag = (width == 0);
			sign = 0;
			num = (u32)va_arg(ap, void *);
			goto number;
		case 'q':
			qflag = 1;
			goto reswitch;
		case 'r':
			base = radix;
			if (sign)
				goto handle_sign;
			goto handle_nosign;
		case 's':
			p = va_arg(ap, char *);
			if (p == NULL)
				p = "(null)";
			if (!dot)
				n = sf_strlen (p);
			else
				for (n = 0; n < dwidth && p[n]; n++)
					continue;

			width -= n;

			if (!ladjust && width > 0)
				while (width--)
					PCHAR(padc);
			while (n--)
				PCHAR(*p++);
			if (ladjust && width > 0)
				while (width--)
					PCHAR(padc);
			break;
		case 't':
			tflag = 1;
			goto reswitch;
		case 'u':
			base = 10;
			goto handle_nosign;
		case 'X':
			upper = 1;
		case 'x':
			base = 16;
			goto handle_nosign;
		case 'y':
			base = 16;
			sign = 1;
			goto handle_sign;
		case 'z':
			zflag = 1;
			goto reswitch;
handle_nosign:
			sign = 0;
			if (jflag)
				num = va_arg(ap, u32);
			else if (qflag)
				num = va_arg(ap, unsigned long long);
			else if (tflag)
				num = va_arg(ap, int);
			else if (lflag)
				num = va_arg(ap, unsigned long);
			else if (zflag)
				num = va_arg(ap, u32);
			else if (hflag)
				num = (u16)va_arg(ap, int);
			else if (cflag)
				num = (u8)va_arg(ap, int);
			else
				num = va_arg(ap, unsigned int);
			goto number;
handle_sign:
			if (jflag)
				num = va_arg(ap, s32);
			else if (qflag)
				num = va_arg(ap, long long);
			else if (tflag)
				num = va_arg(ap, int);
			else if (lflag)
				num = va_arg(ap, long);
			else if (zflag)
				num = va_arg(ap, u32);
			else if (hflag)
				num = (short)va_arg(ap, int);
			else if (cflag)
				num = (char)va_arg(ap, int);
			else
				num = va_arg(ap, int);
number:
			if (sign && (s32)num < 0) {
				neg = 1;
				num = -(s32)num;
			}
			p = ksprintn(nbuf, num, base, &tmp, upper);
			if (sharpflag && num != 0) {
				if (base == 8)
					tmp++;
				else if (base == 16)
					tmp += 2;
			}
			if (neg)
				tmp++;

			if (!ladjust && padc != '0' && width
			    && (width -= tmp) > 0)
				while (width--)
					PCHAR(padc);
			if (neg)
				PCHAR('-');
			if (sharpflag && num != 0) {
				if (base == 8) {
					PCHAR('0');
				} else if (base == 16) {
					PCHAR('0');
					PCHAR('x');
				}
			}
			if (!ladjust && width && (width -= tmp) > 0)
				while (width--)
					PCHAR(padc);

			while (*p)
				PCHAR(*p--);

			if (ladjust && width && (width -= tmp) > 0)
				while (width--)
					PCHAR(padc);

			break;
		default:
			while (percent < fmt)
				PCHAR(*percent++);
			/*
			 * Since we ignore an formatting argument it is no
			 * longer safe to obey the remaining formatting
			 * arguments as the arguments will no longer match
			 * the format specs.
			 */
			stop = 1;
			break;
		}
	}
#undef PCHAR
}

/*
 * FreeBSD's kvprintf: the engine above with %D reading hex2ascii_data.
 */
int kvprintf(char const *fmt, void (*func)(int, void *), void *arg, int radix, va_list ap)
{
	return kvprintf_body(fmt, func, arg, radix, ap, hex2ascii_data);
}

/*
 * printf() to putchar(): kvprintf's engine in radix 10, its count discarded.
 */
void sf_printf(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	kvprintf_body(fmt, sf_putchar, NULL, 10, ap, HEX2ASCII_STR);
	va_end(ap);
}
