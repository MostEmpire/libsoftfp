/*
 * tc32.c -- the four integer helpers GCC's runtime keeps for this core.
 *
 * The TC32 has no count-leading-zeros instruction and no 64-bit arithmetic,
 * so the compiler calls out to these whenever it needs either; `__clzsi2' in
 * particular is on the hot path of every integer-to-float conversion, because
 * that is how those find the exponent.
 *
 * These are not the generic libgcc versions, which count with a 256-entry
 * `__clz_tab' lookup table: the counts here are a shift-and-test binary
 * search, which needs no table.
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

#include "sf_tc32.h"

/*
 * Count the leading zero bits of `x'.
 *
 * A four-step binary search, narrowing by 16, then 8, then 4, then 2, and
 * finishing on the last two bits. `n' tracks what the answer would be if the
 * remaining value were zero, and each step that finds work to do either shrinks
 * `x' or grows `n', never both.
 *
 * The first step sets two candidate counts in each arm -- 24 and 32 when the
 * high half is zero, 8 and 16 when it is not -- and the second step, finding
 * the next byte empty as well, takes the second one, `nByte'. The whole
 * function is close to Hacker's Delight's nlz.
 *
 * Zero returns 32. GCC only emits a call to this for a value it has already
 * proved non-zero, so compiled code never relies on that answer.
 */
int __clzsi2(unsigned int x)
{
	unsigned int y;
	int n;
	int nByte;

	y = x >> 16;
	if (y == 0) {
		n = 24;
		nByte = 32;
	} else {
		x = y;
		n = 8;
		nByte = 16;
	}

	y = x >> 8;
	if (y == 0) {
		n = nByte;
	} else {
		x = y;
	}

	if (x >> 4) {
		n -= 4;
		x >>= 4;
	}

	if (x >> 2) {
		n -= 2;
		x >>= 2;
	}

	/*
	 * Two bits left. One more shift would cost a branch, so the last step is
	 * arithmetic: `x' is 0, 1, 2 or 3, and the answer is n, n-1, n-2, n-2:
	 * `n - x', or `n - 2' when the top of the pair is set.
	 */
	return (x >> 1) ? n - 2 : n - x;
}

/*
 * Count the trailing zero bits of `x'.
 *
 * The mirror of the above and the same shape, except that each step tests the
 * bits at the bottom of `x'.
 *
 * Zero returns 31, not 32: the final step subtracts the low bit rather than
 * testing it, so a value that is zero all the way down misses the last
 * increment. Like the above, GCC only calls this for a value it has proved
 * non-zero.
 */
int __ctzsi2(unsigned int x)
{
	int n;
	int nByte;

	if (x & 0xffff) {
		n = 1;
		nByte = 9;
	} else {
		x >>= 16;
		n = 17;
		nByte = 25;
	}

	if ((x & 0xff) == 0) {
		x >>= 8;
		n = nByte;
	}

	if ((x & 0x0f) == 0) {
		n += 4;
		x >>= 4;
	}

	if ((x & 0x03) == 0) {
		n += 2;
		x >>= 2;
	}

	/*
	 * `n' is one too high by construction, so the last bit pays for itself:
	 * an odd value stops here, an even one has one more zero below it.
	 */
	return n - (x & 1);
}

/*
 * Find the position of the least significant set bit, counting from one, or
 * zero if there is none.
 *
 * The high half of the argument is never looked at, although `__ffsdi2'
 * takes a 64-bit value: only the low word is read. A value whose low 32 bits
 * are clear and whose high bits are set is reported as having no set bit.
 * Telink's library behaves the same way. The declaration keeps the 64-bit
 * parameter so the ABI is right and the omission is visible in the body.
 */
int __ffsdi2(long long x)
{
	unsigned int lo = (unsigned int)x;

	if (lo == 0) {
		return 0;
	}

	return __ctzsi2(lo) + 1;
}

/*
 * Give up: restart the chip.
 *
 * There is no operating system here to abort to, so this calls through a null
 * function pointer -- which on this part is not a fault but a jump to the
 * reset vector, the first entry of the flash image.
 */
void abort(void)
{
	void (*resetVector)(void) = 0;

	resetVector();
}
