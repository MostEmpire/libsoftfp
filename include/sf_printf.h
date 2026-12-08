/*
 * sf_printf.h -- the printf of sf_printf.c.
 *
 * Telink's addition to the soft-float library: FreeBSD's kvprintf() (from
 * sys/kern/subr_prf.c, the FreeBSD 6 revision), a copy of it bound to
 * putchar() as sf_printf(), and Derell Licht's float and double to string
 * conversions from printf2.c (via Georges Menie's printf).
 */

/*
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

#ifndef SF_PRINTF_H
#define SF_PRINTF_H
#include <stdarg.h>

/*
 * The character sink sf_printf() writes to. The library leaves it undefined,
 * for the application to supply.
 */
int putchar(int c);

/* "0123456789abcdefghijklmnopqrstuvwxyz": the digit table kvprintf's %D reads. */
extern const char hex2ascii_data[];

/* Non-zero: fp2stri() and dbl2stri() put a '+' in front of a positive value. */
extern unsigned int use_leading_plus;

/*
 * Write flt (fp2stri) or dbl (dbl2stri) to outbfr with dec_digits decimals,
 * or to a static buffer when outbfr is NULL; return the length written.
 */
unsigned int fp2stri(char *outbfr, float flt, unsigned int dec_digits);
unsigned int dbl2stri(char *outbfr, double dbl, unsigned int dec_digits);

/*
 * FreeBSD's kernel printf: format into func one character at a time, or,
 * when func is NULL, into the buffer arg (not NUL-terminated); return the
 * number of characters.
 */
int kvprintf(char const *fmt, void (*func)(int, void *), void *arg, int radix, va_list ap);

/* printf() to putchar(). */
void sf_printf(const char *fmt, ...);

#endif
