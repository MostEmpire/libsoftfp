/*
 * testfp.c -- a soft-float smoke test.
 *
 * Telink's addition to the soft-float library. It adds, doubles and halves a
 * float and prints each step through my_printf(), formatting the value with
 * fp2stri() from sf_printf.c.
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

#include "testfp.h"
#include "sf_printf.h"

float float_num;

/*
 * Print pi, pi + 2, twice that and half of that, each to a few decimals.
 */
int float_test_1(void)
{
	char buf[80];

	my_printf("--softfp test1 start--------------------\n");

	float_num = 3.1415;
	fp2stri(buf, float_num, 4);
	my_printf("PI 3.1415 = %s\n", buf);

	float_num = float_num + 2;
	fp2stri(buf, float_num, 2);
	my_printf("PI + 2  = %s\n", buf);

	float_num = float_num + float_num;
	fp2stri(buf, float_num, 4);
	my_printf(" 2x   = %s\n", buf);

	float_num = float_num * 0.5;
	fp2stri(buf, float_num, 2);
	my_printf(" div 2   = %s\n", buf);

	return 0;
}
