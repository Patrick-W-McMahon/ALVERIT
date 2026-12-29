# Verify scope-bound resource lifetime with RAII

## Task

Make acquisition and release a single ownership contract, then prove that a resource is released once after normal work, early return, partial acquisition, an exception and ownership transfer. Calibrate the regression against a deliberately defective manual-cleanup path instead of assuming a passing test can detect a missed release.

## Applies to

C++17 and later. The standalone example uses a two-slot in-memory resource pool with deterministic counters instead of real files, processes, sockets or heap leases. It is a teaching fixture for ownership behavior, not evidence about any operating-system resource or production application.

## Concept and invariants

- RAII binds ownership to an object's lifetime. Prefer an existing suitable standard owner or library handle wrapper over writing another one.
- Each successful acquisition has exactly one owner and exactly one matching release. A failed acquisition must not appear as an acquired resource.
- Acquire into the owner immediately. Between raw acquisition and owner construction there must be no fallible operation that could abandon the resource. The custom deleter in this example is trivially constructed and calls a nonthrowing release function.
- The resource pool is **borrowed** by the deleter and must outlive all its leases. Neither moving the lease nor owning a slot extends the pool's lifetime. The pool in the example cannot be copied or moved.
- A `std::unique_ptr` with a matching custom deleter can own a pointer-like resource returned by an existing API, not necessarily heap memory. For integer or sentinel-based handles, prefer an appropriate library handle owner or an audited move-only wrapper; do not blindly cast handles to pointers.
- Move construction transfers ownership; move assignment first releases the destination's old resource if any. After a move or explicit reset, an empty owner has nothing to release.
- Destruction must not propagate exceptions. If closing a real resource can fail and failure needs reporting, provide an explicit checked operation and document destructor fallback behavior. Do not silently equate attempting cleanup with verified success.

## Procedure

1. List the real resource, acquisition API, matching release API, owner, borrowers, invalid value and error behavior.
2. Use the narrowest suitable scope for the owner. If acquiring multiple resources, bind each to its own owner before attempting the next acquisition.
3. Verify the actual operation with a resource observation: acquisitions, successful releases, outstanding resources, invalid releases and, when meaningful, release order.
4. Reproduce a real failing path in a bounded control before accepting a regression. Check a specific failure marker and exit status; a crash or unrelated test failure is not valid calibration.
5. Read the [original complete C++17 example](verify-scope-bound-resource-lifetime.cpp). It uses a custom deleter and the existing move-only semantics of `std::unique_ptr`. The pool models successful releases; an injected acquisition error occurs before the pool changes its state.

The key pattern in that example is immediate ownership:

```cpp
using Lease = std::unique_ptr<Pool::Slot, ReturnToPool>;

Lease acquire_lease(Pool& pool) {
    return Lease{pool.acquire(), ReturnToPool{&pool}};
}
```

`ReturnToPool` is the matching nonthrowing deleter. Ordinary scope exit and C++ exception unwinding both destroy the lease; no caller-side conditional cleanup is necessary for this defined contract.

## Verification

Save the linked source in a writable scratch directory and compile:

```sh
c++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror verify-scope-bound-resource-lifetime.cpp -o resource-lifetime
./resource-lifetime
```

Expect exit zero, empty stderr and exact output:

```text
6 RAII lifetime cases passed
```

The six cases check normal two-lease destruction in reverse acquisition order; early return; second-acquisition refusal; a two-lease work exception and reverse release order; a matched one-lease work exception; and move construction, move assignment over an occupied destination, reset and inert moved-from destruction. Compile-time checks reject copy ownership and require nonthrowing moves. Explicit runtime checks remain active with `NDEBUG`.

Run the defective manual control **separately**. On the verified Linux system:

```sh
if ./resource-lifetime --manual-negative >negative.stdout 2>negative.stderr; then
    echo 'ERROR: defective baseline unexpectedly passed' >&2
    exit 1
else
    status=$?
fi
test "$status" -eq 1 &&
test ! -s negative.stdout &&
test "$(cat negative.stderr)" = 'expected manual regression: acquired=1 released=0 live=1'
```

The manual control performs one acquisition and throws the same work error as the matched positive case, but puts the release after the throw. It measures one outstanding fixture slot, zero successful releases and a failed balance oracle. The test harness returns the slot to the pool **after** measuring the failure. This deliberately defective control is not a suggested production pattern. On other platforms adapt the numeric failure status to `EXIT_FAILURE` while retaining the exact marker and empty-output requirements; never accept arbitrary nonzero output as proof.

Where supported, repeat using `-DNDEBUG -fsanitize=undefined -fno-sanitize-recover=all` with a distinct output executable and the same controls.

## Evidence

- Exact standalone code compiled and executed on Linux x86_64 with Debian GCC 14.2.0-19, C++17, optimization and warnings-as-errors. Both ordinary and `NDEBUG` + UBSan configurations passed all six positive cases with exit zero, empty stderr, and exact expected stdout. Each separate defective control returned exit 1, empty stdout and the exact expected stderr marker; no sanitizer diagnostic. Each invocation was bounded to five seconds.
- Source SHA-256: `8ff4c5ec353d7473407e4aa16125b9196ae4a4c39a6678dbd61480be29987c3b`.
- Language reference: [WG21 C++17 final working draft N4659](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2017/n4659.pdf), sections on unique ownership pointers, destruction and exception unwinding. [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines), R.1 and E.6, describe RAII resource management.
- Related: [C++ language guide](../../docs/languages/cpp/README.md), [evidence-first review skill](../../skills/alverit-c-cpp-evidence-first-review/SKILL.md), and [ProofRunKit](../../tools/proofrunkit.md) for repeatable real-project checks.

## Limitations

For a separate verified cooperative-thread fixture with deterministic stop and join, see [joined-worker ownership](joined-worker-ownership.md).

The fixture checks deterministic ownership semantics, not actual OS close failures, stale raw pointer access, asynchronous cancellation, thread safety, abnormal process termination, heap leak detection or resource exhaustion outside this two-slot model. A sanitizer pass is complementary evidence, not a substitute for the explicit ownership oracle. Apply the same approach to the actual resource API and entry point in your project, with real failure injection and observations where appropriate.
