# Known issues

Defects and questionable behaviour found by code review of libsoftfp, to fix
on the `master` branch.

**None of these is fixed on `factory-original`, on purpose.** That branch
keeps the factory firmware's behaviour, defects included, and its build
is checked against a fixed reference image, so fixing any item changes it. After a fix, the firmware needs a hardware test on the
outlet.

Each item is also described in a comment at the code it concerns. "Telink"
means the behaviour matches Telink's own library or SDK code, so the outlet's
factory firmware has it too.

Status of every item: **found by code review, not yet confirmed by a test.**
Severity is a first estimate: **high** (security, memory corruption, hangs),
**medium** (wrong protocol behaviour), **low** (cosmetic, unreachable,
misleading names).

---

## libsoftfp

### SF-1 `__ffsdi2` ignores the high 32 bits of its argument — medium
`src/tc32.c`, `__ffsdi2(long long x)`. Only the low word is read, so a value
whose low 32 bits are zero is reported as having no set bit (returns 0).
GCC's contract: index of the least significant 1-bit of the full 64-bit
value, counting from 1, or 0 if the value is 0. Telink's library has the same
bug; nothing in the firmware calls this function today.
**Fix:** if the low word is zero, return `__ctzsi2(high) + 33` when the high
word is non-zero; keep `__ctzsi2(low) + 1` otherwise. Update the README's
"Behaviour" section and the emulator test's expectation.

### SF-2 `__ctzsi2(0)` returns 31 and `__clzsi2(0)` 32 — low
`src/tc32.c`. GCC never calls these with zero, so compiled code cannot reach
it, but a direct call gets inconsistent answers. Consider returning 32 from
both, or documenting zero as undefined.

---

## Not a bug here

`dbl2stri()` in Telink's own `libsoft-fp.a` stores its rounding constants high
word first but adds them low word first, so it skips rounding and prints wrong
digits at small precisions. libsoftfp's version is correct; nothing to fix,
but code that was tested against Telink's library may see different output.
