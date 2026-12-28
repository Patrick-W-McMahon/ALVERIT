# Check allocation-size arithmetic before committing an output

## Task

Compute a byte extent such as `count * element_bytes + header_bytes` in portable C without letting the arithmetic wrap or partially replace the caller's previous valid output. A representable result is only the first prerequisite for using the extent as an allocation or indexing bound.

## Applies to

C17 with `size_t` and `SIZE_MAX` from the standard headers. The operands are already valid nonnegative `size_t` values. If the inputs originated as signed integers, text, or another width, validate their range and conversion **before** calling these functions. A nonnull output pointer must point to a writable, live, suitably aligned `size_t` object; the functions can reject NULL, not arbitrary invalid pointers.

## Concept and invariants

- For unsigned size arithmetic, `SIZE_MAX` is the greatest representable `size_t` value. A wrapped, too-small size is not a usable representation of the intended mathematical extent.
- For multiplication, `a == 0` is safe without division. Otherwise, the mathematical product fits exactly when `b <= SIZE_MAX / a`. Test that inequality before multiplying.
- For addition, the sum fits exactly when `b <= SIZE_MAX - a`. Test before adding.
- Compare against the limit using unsigned size operands. Do not compute an overflowing operation first and then try to decide from its wrapped result. The checks also ensure the resulting arithmetic is representable where integer promotions apply.
- Return `false` on invalid NULL output or unrepresentable result. On failure, leave the caller's output untouched; publish a new value only after every prerequisite check succeeds.
- Zero operands and a result of zero are mathematically valid. Whether a particular API permits a zero-byte request is a separate caller policy.

## Procedure

1. Establish the input units, validated conversion, byte layout, and maximum accepted resource budget.
2. Use checked multiplication to calculate the payload, then checked addition to calculate the total with the header. Store both in local temporaries; do not modify the external output after only the first step.
3. Handle failure explicitly: stop, return an error, or take an appropriate documented recovery path. Never read a temporary that a failed operation did not initialize.
4. After arithmetic succeeds, apply the application's separate limits: zero-length policy, allowed object count, maximum request, alignment, allocator and platform rules. Check actual allocation success separately before accessing memory.
5. Use the [complete original C17 example](checked-size-arithmetic.c) as a reference. It exposes three small Boolean-result functions and uses no allocations.

A caller must gate every later use of the result. For example, a function returning `bool` can do:

```c
size_t bytes;
if (!checked_total_size(count, element_bytes, header_bytes, &bytes))
    return false;
if (bytes == 0 || bytes > configured_byte_budget)
    return false;
/* Arithmetic and this caller's chosen nonzero/budget policy passed.
   Request storage separately, check the allocation result, and preserve
   the documented ownership and bounds before writing to it. */
```

The snippet deliberately stops at the budget check; it does not claim an allocation was made or succeeded. A caller allowing an empty extent can choose a different zero policy.

## Verification

Save the linked source in a writable scratch directory. Compile it as C, not C++:

```sh
cc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror checked-size-arithmetic.c -o checked-size
./checked-size
```

Expected output and exit status:

```text
32 checked-size cases passed
```

Exit status must be zero; any failed check prints a diagnostic and exits with failure, including when compiled with `NDEBUG`. Cases verify:

- Zero operands in both orders, exact `SIZE_MAX` multiplication/addition/total boundaries, and ordinary successful results.
- A mathematically one-beyond-the-limit product, expressed safely as operands `SIZE_MAX / 2 + 1` and `2`, in both orders; the example never evaluates their overflowing product. Likewise `SIZE_MAX` and `1` are the operands of a rejected addition, not an evaluated sum.
- A fitting product followed by a failing addition, a failing product in a combined calculation, and a successful combined calculation.
- NULL output rejection, and the same sentinel retained on every failure where a valid output pointer was supplied.

No giant allocation is attempted. As an optional additional check where the compiler supports it, repeat with `-DNDEBUG -fsanitize=undefined -fno-sanitize-recover=all` and a distinct output executable. UBSan supplements the explicit unsigned wrap guards; it does not prove the absence of unsigned wrap on its own.

## Evidence

- The exact standalone source was compiled and executed on Linux x86_64 using Debian GCC 14.2.0-19 in C17 mode with the flags above. Ordinary and `NDEBUG` + UBSan runs each printed 32 passing cases, with exit status 0 and no sanitizer diagnostic. No large allocation or application-level test was performed.
- Source SHA-256: `e243923c53de047dc24428fff65d6336377aa3f7f23e317ca4ff19546352d25d`.
- Language reference: [ISO C working group WG14](https://www.open-std.org/jtc1/sc22/wg14/); consult C17 sections 6.2.5 (unsigned arithmetic), 6.3.1.1 (integer promotions), and 7.20.3 (limits of other integer types).
- Related guidance: [ALVERIT C guide](../../docs/languages/c/README.md), [verification loop](../../docs/workflow/feedback-loop.md), and [ProofRunKit](../../tools/proofrunkit.md) for repeatable project regressions.

## Limitations

Representability is not proof that memory exists, a pointer is valid, an alignment is correct, or a requested object fits an implementation's allocation limits. It also does not prove a later index lies within a buffer. Check those distinct contracts at actual entry points. The example covers this specific C17 arithmetic policy on one verified toolchain, not platform allocation failure, all compilers or target ABIs, concurrency, performance, or whole-program memory safety.
