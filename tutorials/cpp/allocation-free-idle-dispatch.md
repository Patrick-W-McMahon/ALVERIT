# Skip idle callback snapshots without changing dispatch semantics

## Task

Remove unnecessary temporary snapshot allocations from a frequently called C++ dispatcher when it has no queued events. Keep callback ordering, the meaning of dispatch counters, exceptions, reentrancy, and retained queue storage unchanged. First prove the reference implementation actually allocates; then measure the candidate using precisely the same workload.

## Applies to

C++17 and later, single-threaded dispatch, ordinary function-pointer callbacks, and a clear policy for batching and callback mutation. This tutorial uses an original standalone example with `std::pmr::memory_resource`. It does not assume the behavior or performance of any existing application.

## Concept and invariants

- A drain accepts one batch attempt. Reentrant drain calls are rejected and do not increment the counter. Every accepted attempt increments it, including idle attempts and attempts that throw.
- With zero queued events, no callbacks run. If no other required empty-batch work depends on a snapshot, the candidate can return before constructing one.
- For a nonempty batch, copy the registered callbacks into a snapshot. A subscription added by a callback affects subsequent batches, not an in-progress batch. Enqueue during a drain is rejected in this example. There is no cross-thread access.
- Use a scope guard to reset the dispatch flag on **every** exit, including a callback or allocation exception. The batch is consumed when callback processing starts: a callback exception propagates and discards the remaining batch. If snapshot preparation itself fails, no batch was consumed and the queued events remain.
- Clearing a queue removes its elements and **retains** its vector capacity. An idle drain leaves that capacity unchanged; an empty logical queue is not evidence of reclaimed memory. If a real application needs trimming or release, explicitly specify and test that policy separately.
- A counting memory resource must outlive every container that uses it; allocation and deallocation are counted only when that resource is called. Do not interpret these counters as all calls to `new` or `delete`, total bytes, peak memory, or elapsed time.

## Procedure

1. Identify the actual entry point and establish exactly what idle, active, nested and exceptional dispatch must do. Preserve any idle-side accounting, notifications or release policy. Do not move an early return above required operations.
2. Compare an otherwise identical baseline (snapshot before checking the empty queue) and candidate (empty check before snapshot). Populate the callback list: copying an empty vector may allocate nothing and cannot calibrate this baseline.
3. Keep the snapshot allocator explicit and scoped. Measure deltas around only the drain calls, after queue and observer setup. Do not infer allocator activity from logical vector size.
4. Use the complete [original C++17 example](allocation-free-idle-dispatch.cpp). Its `Dispatcher::drain` contains a scope guard, the shared counter, the narrow conditional early return, and the unchanged nonidle path.
5. Run both versions with identical inputs and require all controls to pass before accepting the allocation result.

## Verification

Save the linked example as `allocation-free-idle-dispatch.cpp` and run from a writable scratch directory:

```sh
c++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror allocation-free-idle-dispatch.cpp -o idle-dispatch
./idle-dispatch
```

The program exits nonzero on any failed control; checks are not disabled by release-mode assertion macros. It performs 100 idle attempts after warming the queue and registering callbacks. The baseline **must** measure positive, balanced allocation/deallocation counts; otherwise the experiment is not calibrated. The candidate must measure zero in both counters. Both versions must preserve active callback order, snapshot membership when adding a subscriber, rejected nested drains and enqueue, accepted drain counts, retained capacity, callback exception propagation, abandoned-batch policy, and a subsequent successful recovery.

On the verified toolchain the output was:

```text
baseline idle: 100 allocations, 100 deallocations
candidate idle: 0 allocations, 0 deallocations
matching active, throwing and recovery controls
```

The exact positive baseline count is an observed implementation result, not a portable standard guarantee. The example itself requires positive balanced baseline deltas, zero candidate deltas and matching positive active/throw/recovery controls.

## Evidence

- Original public example compiled and executed on Linux x86_64 with Debian GCC 14.2.0-19 (`c++ 14.2.0`), using the C++17 optimization and warning flags above; exit status 0. The source was compiled under the scratch filename `idle.cpp` (same bytes). This evidence concerns the standalone example only.
- Example SHA-256: `8450decbbfd66ddb57e60957513ccdb98266b7b013b7cb4132d2cd96f1e3a6fd`.
- Language reference: [WG21 C++17 final working draft N4659](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2017/n4659.pdf), sections on polymorphic memory resources, vector modifiers/capacity and object destruction.
- Related guidance: [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines), R.1 (RAII), and the [ALVERIT feedback loop](../../docs/workflow/feedback-loop.md). For repeatable real-project regressions consider [ProofRunKit](../../tools/proofrunkit.md).

## Limitations

This is a controlled allocation-count tutorial, not a benchmark of elapsed time, a claim of faster whole-engine behavior, or a guarantee that every callback/allocator in another design is allocation-free. Callback registration and queue storage in this example use ordinary unmeasured vectors. The snapshot allocation-failure behavior follows construction order and scope guards; the example does not inject allocator failure. No multithreading, deregistration, concurrent mutation, cross-platform performance or allocator replacement is verified. If your production idle path must perform housekeeping, notifications or storage release, preserve those operations and test them independently. Compare wall-clock performance separately under a representative workload after establishing semantic parity.
