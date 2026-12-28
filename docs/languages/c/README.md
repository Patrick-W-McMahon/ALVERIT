# C: explicit systems programming

**Scope:** start from C17 portable semantics unless the target or existing project requires another standard or implementation. Keep public C headers usable by C callers. This initial guide is a review reference, not a tested example suite.

## Before writing code

- Inspect the actual compiler, target architecture, type sizes, language mode, exported ABI and allocation policy. C and C++ are not interchangeable.
- Define ownership explicitly: the creator of a resource, borrowed views, transfer points, valid length/capacity, and the matching destroy function.
- Specify error results and output behavior. Prefer a validated temporary followed by a commit: on failure, leave the caller's previous valid output intact unless the documented API promises otherwise.
- Prove size arithmetic before allocating or indexing. Use `size_t` for object extents, check multiplication/addition against the actual limit, and validate signed inputs before conversion.
- Avoid unchecked pointer arithmetic, use-after-free, uninitialized reads, signed overflow and incorrect format specifiers. Treat raw byte layout, endian order and alignment as explicit serialization decisions.

- [Check allocation-size arithmetic before committing an output](../../../tutorials/c/checked-size-arithmetic.md): portable C17 checked multiplication and addition with verified boundary cases.

## Resource management patterns

Allocate only what is required and bound externally controlled sizes. Pair every successful allocation or acquisition with exactly one release, even on partial failure. A common C solution is one cleanup path with initially empty resource handles; track which acquisitions succeeded. For `realloc`, do not overwrite the sole owning pointer before checking the return value. Do not pretend a borrow extends the owner's lifetime.

For reusable APIs, document whether a buffer is borrowed, written into, returned, or transferred. Define thread-safety, aliasing and zero-length behavior. Use dedicated creation/destruction functions for opaque handles when ownership matters.

## Performance and verification

Prefer clear data layout, bounded work and contiguous storage where appropriate. Measure before introducing SIMD, manual unrolling, pooling or specialized allocation. Validate both correct results and failure paths: zero, maximum, overflow, malformed input, aliasing, partial acquisition and allocation refusal. Use compiler warnings, static analysis, ordinary native tests and sanitizers where supported.

Read [the verification loop](../../workflow/feedback-loop.md) and [ProofRunKit](../../../tools/proofrunkit.md). Test C under the actual C compiler and ABI—success under a C++ compiler does not establish C conformance.

Reference: [ISO C working group WG14](https://www.open-std.org/jtc1/sc22/wg14/), [SEI CERT C Coding Standard](https://wiki.sei.cmu.edu/confluence/display/c/SEI+CERT+C+Coding+Standard).
