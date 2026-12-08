# libsoftfp — soft-float runtime for the Telink TC32

This is an open-source identical reconstruction of Telink's closed-source
`libsoft-fp.a` variant.
Since the TC32 core in Telink's TLSR825x parts has no floating-point unit, no
count-leading-zeros instruction and no 64-bit arithmetic, GCC handles every
`float` and `double` operation, and every count of leading or trailing zeros,
by calling a runtime routine in this library.

There is one function (or one alias pair) per file, so a program links only
what it calls.

## Contents

- **Single and double precision.** `__addsf3`, `__subsf3`, `__mulsf3`,
  `__divsf3`, `__negsf2`, `__sqrtsf2`, the comparisons
  (`__eqsf2`/`__nesf2`, `__gesf2`/`__gtsf2`, `__lesf2`/`__ltsf2`,
  `__unordsf2`), the conversions to and from `int`, `unsigned`, `long long`
  and `unsigned long long`, and the matching `df` set, plus
  `__extendsfdf2` and `__truncdfsf2`. Most are glibc 2.17's soft-fp
  routines with their bodies unchanged, built through the templates in
  `include/sfp/`. Eight single-precision routines are written for this
  library in soft-fp's structure: `subsf3.c`, `divsf3.c`, `eqsf2.c`,
  `gesf2.c`, `lesf2.c`, `fixunssfsi.c`, `floatsisf.c` and `floatunsisf.c`,
  sharing `sf_types.h`.
- **Quad precision** (`addtf3.c` … `unordtf2.c`), also glibc 2.17 soft-fp.
  This compiler has no TFmode, so TFtype is a 32-bit `float` here and these
  routines are never called by GCC; `include/sfp/quad.h` explains.
- **Integer helpers** in `tc32.c`: `__clzsi2`, `__ctzsi2`, `__ffsdi2` and
  `abort`.
- **Telink's additions:** `sf_printf.c` (FreeBSD's `kvprintf` and Derell
  Licht's float and double formatting), `list.c` (a Contiki-style linked
  list) and `testfp.c` (a soft-float smoke test).

## Layout and building

```
src/              one .c per routine (or alias pair)
include/          sf_types.h, sf_int.h, sf_tc32.h: internal to the library
                  sf_printf.h, list.h, testfp.h: the public declarations
include/sfp/      the soft-fp templates and the TC32 machine description
```

The library needs only its own `include/` directory and the TC32 compiler.
`include/sfp/sfp-machine.h` holds the TC32 settings and explains each one.
The soft-fp routines are built at `-O3`, which every file sets with
`#pragma GCC optimize`; the pragma also keeps both instruction schedulers
off, the TC32 back end's default.

On its own: clone with `--recurse-submodules` (or run
`git submodule update --init`) to get the submodule in `deps/`
(`tc32-common`), copy `deps/tc32-common/environment.example.txt` to
`environment.txt` and set the paths, then
`cmake -G Ninja -S . -B build/cmake` and `cmake --build build/cmake`, or
`python build.py`. The firmware builds it from its `external/libsoftfp`
submodule instead.

The application supplies `putchar()` (for `sf_printf()`) and `my_printf()`
(for `float_test_1()`) if it uses them; nothing else is imported, apart from
the compiler's `__udivsi3` and `__umodsi3`.

## Behaviour that is not what you might expect

Each of these is a case the C standard leaves undefined, or a convention
that differs from other runtimes.

- **`__fixunssfsi` returns 0 for a value too large**, not `0xffffffff`. Both
  out-of-range answers come from negating the sign bit, so the positive
  overflow path can only produce zero. A negative value of magnitude one or
  more returns `0xffffffff`. The `df` and `di` variants behave the same way
  (soft-fp's `FP_TO_INT`).
- **`__clzsi2(0)` is 32 and `__ctzsi2(0)` is 31.** The difference comes from
  the last step of the trailing-zero count, which subtracts the low bit
  instead of testing it. GCC only calls these for operands it has proved
  non-zero, so compiled code never reaches either answer, but a direct call
  can.
- **`__ffsdi2` ignores the high half of its 64-bit argument**, as Telink's
  library does. The declaration keeps the 64-bit parameter so that the
  omission shows in the body.
- **The invalid-operation NaN is `0x7fffffff`** (all fraction bits set,
  sign 0), not `0x7fc00000`. When two NaNs meet, the result is that NaN if
  either is quiet. Otherwise it is the first operand's payload and sign.
  `__subsf3` and `__divsf3` document the exact rules.
- **`list_pop()` returns the new head**, not the item it removed, and
  `list_add()` does not first take the item off the list, unlike later
  Contiki releases.

`dbl2stri()` differs from the one in Telink's `libsoft-fp.a`. Telink's
version stores its rounding constants with the high word first but adds
them low word first, so it does not round and prints wrong digits at small
precisions. The version here rounds correctly. Every other routine returns
the same results as Telink's.

## Conventions

Every file starts with a header comment, `<file> -- <what it is>.`, followed
by a description and, for code taken from elsewhere, where it comes from and
what was changed. The copyright and licence notices follow, one comment
block per origin. Then, in order: `#pragma` (soft-fp files), `#include`s,
macros, types, data, static functions, and the exported functions. Every
function definition has a comment saying what it does. A macro used by a
single function may be defined and `#undef`'d around it, as FreeBSD's
`PCHAR` is in `sf_printf.c`.

Code taken from elsewhere keeps its upstream formatting, so it can still be
compared with its source: GNU style for soft-fp, BSD style for the FreeBSD
and Contiki code. Code written for this library uses tabs, `if (x) {`,
`} else {`, and block comments (`/*`, ` * ...`, ` */`) for anything longer
than one line. Changes to upstream soft-fp headers are marked `TC32:`.

## Licences

| Files | Copyright | Licence |
|---|---|---|
| soft-fp wrappers (`src/*sf*.c`, `*df*.c`, `*tf*.c` other than the eight below), `include/sfp/` except the two below | Free Software Foundation | LGPL 2.1 or later, with the linking exception stated in each file |
| `include/sfp/longlong.h` | Free Software Foundation (from GCC 4.5.1) | LGPL 2.1 or later, with the linking exception stated in the file |
| `include/sfp/sfp-machine.h` | Free Software Foundation (from GCC 4.5.1), libsoftfp authors | LGPL 2.1 or later, with the linking exception |
| `subsf3.c`, `divsf3.c`, `eqsf2.c`, `gesf2.c`, `lesf2.c`, `fixunssfsi.c`, `floatsisf.c`, `floatunsisf.c`, `include/sf_types.h` | Free Software Foundation (soft-fp, whose structure they follow), libsoftfp authors | LGPL 2.1 or later, with the linking exception |
| `tc32.c`, `testfp.c`, `include/sf_int.h`, `sf_tc32.h`, `sf_printf.h`, `testfp.h` | libsoftfp authors | LGPL 2.1 or later, with the linking exception |
| `sf_printf.c`: `kvprintf()`, `sf_printf()` | The Regents of the University of California | BSD (3 clauses) |
| `sf_printf.c`: `fp2stri()`, `dbl2stri()` | Georges Menie, Daniel D Miller | LGPL 2 or later |
| `list.c`, `include/list.h` | Swedish Institute of Computer Science | BSD (3 clauses) |

The linking exception lets a program that links these routines be
distributed under any terms, as with GCC's own runtime.

## Branches

- `factory-original` — the code as the outlet firmware's factory-original
  build uses it (tag `exact-1.0`). It is not changed in ways that change the
  generated code.
- `master` — the maintained version, where the issues in `ISSUES.md`
  get fixed. At present it is the same code.
