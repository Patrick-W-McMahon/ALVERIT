# Own allocations and resources through failure and shutdown

**Task:** prevent lost allocations, double release and dangling access across partial initialization, ownership transfer, repeated use and orderly shutdown. Make resource ownership and real verification explicit, rather than assuming a successful process exit proves cleanup.

**Applies to:** C17 and C++17 or later with the project's actual allocator, ABI and resource APIs. The examples are language-neutral pseudocode and synthetic accounting, not a runnable library or a claim about all operating systems.

## Write the ownership contract first

For each resource, identify the acquiring API, the exact matching release API, its owner, what counts as empty/invalid, the borrowers and when they become invalid. Track ownership separately from an address: copying an address does not transfer ownership.

| Acquisition family | Release obligation | Example ownership rule |
|---|---|---|
| C allocation via malloc/calloc/realloc | Matching free from the applicable allocator/runtime | A single owner retains the allocated pointer; aliases are non-owning |
| C++ new or new[] | Corresponding delete or delete[], preferably managed by a suitable existing owner | Prefer value types, containers and unique ownership |
| Library allocation or opaque handle | That library's documented release/destroy function | Keep the allocator/deleter context alive; do not substitute free/delete |
| File, stream, socket or other OS resource | Matching close operation for that API | Closing the OS handle and freeing an unrelated wrapper are separate obligations |
| Worker/callback registration | Documented unregister, stop and join/settlement | Borrowed state remains alive until access is confirmed stopped |

Do not mix allocation families or incompatible allocator contexts merely because their pointer representations look alike. At a library or language boundary, use the release function specified by the allocating component, especially across incompatible runtime/allocator boundaries. In C++, prefer a standard owner or audited library wrapper with the correct deleter; use exclusive ownership unless shared ownership is genuinely needed. If shared ownership is necessary, draw the ownership graph and avoid strong-reference cycles; a weak observer does not extend lifetime.

For every borrowed pointer, reference, span or view, document its owner, extent and invalidation conditions. After owner destruction, successful buffer relocation or any documented invalidating mutation, discard affected aliases. Setting one pointer to null does not invalidate or fix other aliases. A runtime reference must not be used simply because its numeric address or ID still matches.

## Partial initialization and transfer

In C, start with explicitly empty owner handles and check every acquisition before use. Use a single cleanup path that releases only what was successfully acquired, in reverse dependency order. Check size arithmetic before allocation; see [checked allocation-size arithmetic](../c/checked-size-arithmetic.md).

For a positive-size C reallocation, keep the sole owner unchanged until the result is known. If allocation fails, the original allocation remains owned and must still be released later. If it succeeds, replace the owner with the returned pointer and reacquire any needed borrows; do not use pointers into the previous allocation even if its address appears unchanged. Define zero-size behavior separately rather than depending on a platform-specific realloc-to-zero convention.

In C++, acquire directly into an existing suitable RAII owner before any further fallible work. Construct dependent members after the resources they borrow, because members are destroyed in reverse declaration order. Respect move-only or explicitly defined copy semantics; do not copy an owning raw handle. Destructors must not propagate exceptions. When release can fail and the caller needs to know, provide a checked close/shutdown operation and a documented nonthrowing fallback. Do not treat an attempted close as confirmed success. See [the scope-bound RAII tutorial](../cpp/verify-scope-bound-resource-lifetime.md) for an existing verified resource-pool fixture.

Consider an operation preparing a replacement for a caller-owned object. Its two private allocations request 64 and 32 bytes.

- If the first allocation fails, there are zero newly acquired allocations to release.
- If the first succeeds and the second fails, release the first exactly once: 64 bytes of requested outstanding payload returns to zero.
- If both succeed, the temporary owns 96 requested bytes. A later validation failure releases both exactly once, in reverse acquisition/dependency order; outstanding requested payload returns to zero.
- On successful commit, ownership of the 96 bytes transfers to the new object; temporary cleanup must not release it. The new owner has the release obligation. Dispose of the old object once according to its own dependency/lifetime contract, without invalidating an active borrower. If the old object's retirement can fail, design that failure protocol before publishing a replacement.

These are hand-checked fixture counts, not allocator totals or RSS measurements. All refusal paths leave the caller's prior state unchanged where that is the API contract.

## Orderly shutdown is part of ownership

A process-wide exit is not an adequate cleanup strategy for a reusable module, editor session, repeated test or external resource. Design shutdown before starting any asynchronous work:

1. Stop admitting new work and unregister or prevent new callbacks under the appropriate synchronization contract. Unregistering may prevent future calls without draining callbacks already in flight.
2. Request cooperative worker cancellation. Join workers and confirm in-flight callbacks or other users have settled before releasing state they can access. Do not hold a mutex needed by the worker while waiting for its join. A stop request alone is not a join. If settlement is uncertain, report a blocked shutdown and preserve dependent state; do not free it, detach the worker as a shortcut, or broadly terminate unrelated work.
3. Flush or complete required output and check the reported result; close owned files/streams/handles through their matching APIs. Flush is not necessarily durable storage, and successful close alone does not prove persistence.
4. Release owned allocations and remaining resources in reverse dependency order. Mark ownership empty only when the release/transfer contract permits it; some close APIs can report failure without retaining a valid handle, so follow the exact API rather than retrying blindly. Make repeated shutdown either an explicitly safe no-op on empty state or a documented error.

Illustrative dependency order: acquire buffer, then state containing a borrow of that buffer, then a worker that borrows state. At shutdown the worker is stopped and joined, state is destroyed, and finally the buffer is freed. If the worker does not settle, state and buffer must remain live. In C use explicit ownership records and one cleanup path; in C++ use correctly ordered RAII members plus a checked shutdown boundary. A destructor is not a hard deadline or proof that an arbitrary worker can stop.

For a standalone C++17 cooperative worker fixture with explicit join and construction-failure checks, see [joined-worker ownership](../cpp/joined-worker-ownership.md).

The OS normally reclaims the terminated process's address space. That does not replace orderly release of external resources, output flushing, callback settlement or in-process ownership cleanup. Free/delete return allocations to the relevant allocator; the allocator may keep memory for later requests, so RSS need not immediately fall. Distinguish a growing set of live owned allocations from intentional, bounded allocator caches, pools or reusable capacity. A flat RSS curve alone does not prove no leaks; increased RSS alone does not prove a leak.

## Verify failure and teardown deliberately

Use a deterministic, scoped test seam at the actual allocation/acquisition boundary, such as an injected allocator interface or a fixture-owned acquisition adapter. Make the Nth acquisition return its documented failure before taking ownership, one failure position per run. Do not induce system-wide exhaustion or rely on a huge allocation succeeding/failing. The test harness must itself release what it owns, and report any test seam that is not exercised.

| Case | Expected observations |
|---|---|
| Fail acquisition 1, then 2, then validation after both | Check successful acquisitions, matching releases, live allocations, invalid/double releases, and unchanged previous output |
| Transfer/move into a successful owner | One owner remains; source becomes safely empty under its documented contract; exactly one eventual release |
| Borrow across intended valid scope and attempted invalidation | Verify a checked handle API refuses stale operations without dereferencing freed memory; a raw pointer alone cannot establish validity |
| Worker shutdown, callback arrives during shutdown, teardown twice | No new work after closure; no release before settlement; repeat behavior matches contract |
| Repeat create/use/destroy over a bounded number of cycles | After each settled cycle, live owned outstanding counts/bytes and external handles return to the defined baseline; intentional caches have separately measured bounds |
| Checked close/flush fails or cancellation cannot settle | Report exact failure/HOLD; no false success, no premature release of borrowed state |

Use exact test identities and observations tied to the real entry point. Calibrate an oracle with a safe synthetic accounting control: for example, a deliberately missing release can leave a fixture counter nonzero, then the harness releases the fixture-owned resource after recording the expected failure. Do not leave real memory or workers unowned to manufacture a negative result.

Complement the ownership tests with supported diagnostic builds:

- [AddressSanitizer (ASan)](https://clang.llvm.org/docs/AddressSanitizer.html) detects many executed memory access errors, including out-of-bounds and use-after-free, and may integrate leak detection on supported targets.
- [LeakSanitizer (LSan)](https://clang.llvm.org/docs/LeakSanitizer.html) detects many unreachable allocations during an end-of-process leak-check phase on supported targets. A still-reachable allocation, a long-running ownership accumulation or an unsupported/disabled detector may not be reported; external handles are not heap leaks.
- [UndefinedBehaviorSanitizer (UBSan)](https://clang.llvm.org/docs/UndefinedBehaviorSanitizer.html) checks selected executed undefined-behavior classes. It is not a heap leak detector or general lifetime proof.

Check actual compiler/platform support and instrumentation of relevant code, keep warnings/static analysis and native tests, record exact build flags, runtime options, expected cases and diagnostics. Do not disable checks or hide findings to obtain a pass. A killed/timed-out process may not reach leak checking. Preserve unresolved cleanup as HOLD. Use [ProofRunKit](../../tools/proofrunkit.md) for repeatable real-project tests where appropriate.

## Evidence and limitations

This original tutorial is a generalized source-review lesson. The example and table are proposed verification procedures and hand-calculated counts, not executed tests or a claim that a project has no memory leaks. No actual allocation-failure or worker lifecycle program was run for this tutorial.

Language background: [WG14 C11 committee draft N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf), section 7.22.3 for allocation functions (consult the project's actual C edition), and [WG21 C++17 working draft N4659](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2017/n4659.pdf) for ownership, object lifetime and destruction. Use the actual resource API documentation for close, thread and allocator guarantees.

No clean sanitizer run, single shutdown, counter result or memory graph proves whole-program memory safety. Verify supported configurations, actual lifecycle paths and explicit ownership contracts independently.
