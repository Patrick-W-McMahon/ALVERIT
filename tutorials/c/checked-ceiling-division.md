# Compute ceiling division of a size without unsigned wrap

## Task

Compute how many fixed-size blocks are needed for an admitted size: for example, how many 4-byte synthetic records cover a sequence of 13 bytes? The answer is four. Use ceiling division, not rounded floating point or an allocation attempt.

## Applies to

Portable C17 and C++17 using `size_t`; the same standalone source is compiled in both modes. Operands must already have been admitted as nonnegative, representable sizes. Validate signed values, text, narrowing conversions and policy ceilings separately. A nonnull output must identify one live, aligned, writable `size_t` object.

## Invariant

The familiar expression `(n + divisor - 1) / divisor` assumes that the addition fits. That is not true for all valid unsigned inputs. For example, with `n = SIZE_MAX` and divisor two, the mathematical numerator exceeds the range; on common same-width unsigned arithmetic it wraps. Division by zero is not permitted.

For a nonzero divisor, divide first:

```c
size_t quotient = n / divisor;
size_t remainder = n % divisor;
size_t result = quotient + (size_t)(remainder != 0);
```

The quotient is already representable. If the remainder is zero, there is no addition; if nonzero, the quotient is strictly below `n` and therefore at most `SIZE_MAX - 1`. Adding one is safe. For `n == 0`, the result is zero, not one. Refuse zero divisors and null output pointers before arithmetic; write the output only after both admission and calculation succeed. A failed call leaves a supplied output unchanged.

## Use and verify

The standalone example is [examples/c/checked-ceiling-division.c](../../examples/c/checked-ceiling-division.c). It includes a small, independent repeated-subtraction reference, an exhaustive 256-by-256 small-input grid (including zero-divisor refusal), explicit full-width examples, and a 64-by-64 grid near `SIZE_MAX` with an independently justified one-or-two-block oracle. No allocation, timing dependency or external input is needed. Checks remain active under `NDEBUG`.

Compile and run separately from the repository root, for example on a Linux system with GCC/G++:

```sh
cc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -O0 \
  examples/c/checked-ceiling-division.c -o checked-ceiling-c
./checked-ceiling-c

c++ -x c++ -std=c++17 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror -O2 -DNDEBUG \
  examples/c/checked-ceiling-division.c -o checked-ceiling-cpp
./checked-ceiling-cpp
```

For defect controls in a separate disposable test copy, replace the computation with the familiar add-before-divide expression; substitute floor division; or write zero to a nonnull output before refusing a zero divisor. The tests must reject those modified variants. Never merge intentional defects into the example. Optionally run UBSan; unsigned wrap on typical unsigned arithmetic is defined by the language and must still be detected by explicit tests.

## Limitations

This computes a count, not a validated allocation byte extent. Multiplying the count by the block size can overflow even when the count fits. Use a separately checked multiplication and a policy bound when planning actual storage. The function cannot prove input provenance, arbitrary pointer validity, alignment, allocation availability, or that the final record contains all expected data. It does not establish speed, thread safety of caller-owned output, or cross-platform execution results. See [checked allocation-size arithmetic](checked-size-arithmetic.md) and [verification workflow](../../docs/workflow/feedback-loop.md).

## Evidence

- The exact source was compiled with GCC/G++ 14.2.0 (Debian 14.2.0-19) on Linux x86_64 in C17 and C++17 separately, in Debug, Release with NDEBUG, and NDEBUG with UBSan. All six runs reported 69,647 checks and zero failures with exit status 0 and no compiler or sanitizer diagnostics.
- Each language mode independently rejected all three disposable Release defect controls with exit status 1: add-before-divide (4,100 failed checks), floor-only (67,606), and write-on-refusal (257). These are intentionally incorrect test copies, not production examples.
- Example source SHA-256: `fb9d0da4714ce1b3b88bf143da15c3667098d2b2b41d9f267529bfcfc9558c0e`.
- These results validate bounded synthetic cases on the stated Linux toolchain only; no Windows, other compiler, ABI, allocator or performance claim.
