# Join an owned worker before releasing its borrowed state

**Applies to:** C++17 cooperative worker lifetimes, not asynchronous cancellation or arbitrary thread termination. Read [ownership through failure and shutdown](../memory/ownership-failure-shutdown.md) for the general resource contract and [scope-bound RAII](verify-scope-bound-resource-lifetime.md) for move-only resource ownership.

## The contract

A worker can borrow an object's buffer and synchronization state even though it has no ownership of either. A stop flag requests cooperation; only successful join establishes that the worker has finished. A borrowed metrics sink must separately outlive the owner and worker.

The [complete standalone example](joined-worker-ownership.cpp) owns a heap buffer with `std::unique_ptr` and a `std::thread`. Its metrics sink is supplied by reference and must outlive construction, worker use and shutdown. This fixture uses a fresh, dedicated `MetricsSink` for each `SessionRunner`; its balance oracle does not combine concurrent owners. It follows four rules:

1. Construct each dependency before thread start. Acquire the heap buffer directly into its owner. If construction fails after allocation but before launch, member unwinding releases the buffer even though the object's destructor does not run.
2. Start work only after the members it uses exist; do no fallible initialization after thread launch. The owner cannot be copied or moved because the worker captures its address.
3. Request stop under the same mutex used by a condition-variable predicate, and notify the worker. Release that mutex **before** joining. The predicate handles a stop request that arrives before the worker begins waiting.
4. Join once, then release borrowed state. Repeated owner-thread shutdown is an explicitly safe no-op on the already joined thread. The example retains the heap buffer until owner destruction.

The central operations are intentionally small:

```cpp
{
    std::lock_guard<std::mutex> lock(mutex_);
    stop_ = true;
}
cv_.notify_all();
if (worker_.joinable()) {
    worker_.join();
    ++metrics_.joined;
}
```

The destructor must not silently continue freeing state after a failed join. This small teaching fixture uses a terminating fallback if shutdown unexpectedly throws. A real reusable API must design its checked shutdown boundary and retain state while ownership or settlement is unresolved. It must not detach a worker as a shortcut. Owner-thread calls are serialized; self-join and concurrent shutdown are outside this fixture's contract.

## Verification

The example uses predicates and join, not sleeps or timing-based assertions. Atomic fixture counters remain active with `NDEBUG`; callers inspect them only after synchronization.

| Case | Expected outcome |
|---|---|
| Normal scope | One allocation, one worker start/exit/join, one release |
| Explicit shutdown twice | One join; buffer stays owned until destruction |
| Injected failure after allocation, before launch | One acquisition/release, zero workers |
| Caller throws after worker enters | Same settled cleanup as normal scope |
| Immediate destruction after launch | Predicate accepts either entry/stop ordering; balanced ownership (actual schedule not forced) |

A separate negative mode samples a deliberately still-live owner and requires the balance oracle to reject it. It then joins and frees the real fixture normally and requires the balance oracle to pass. This calibrates the observation without executing a real use-after-free or leaking a worker.

Reproduce the ordinary native verification in a fresh writable scratch directory, under a reviewed process supervisor with a fixed deadline:

```sh
c++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -pthread joined-worker-ownership.cpp -o joined-worker-ownership
./joined-worker-ownership
./joined-worker-ownership --negative
```

Expect ordinary exit 0, empty stderr, exact stdout `5 joined-worker ownership cases passed`. Run the negative separately and require exact exit 1, empty stdout, stderr `expected live-state regression: live=1 joined=0`. Never accept an arbitrary nonzero result. The separately verified sanitizer binary used `-O1 -g -DNDEBUG -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -fno-lto` instead of `-O2`, with the same C++17, warning and `-pthread` flags. Use these flags only where the installed compiler and runtime support both sanitizers; verify actual configuration, result and diagnostics. Do not hide sanitizer failures. Leak checking and race detection are separate capabilities; counters and a sanitizer run do not prove general concurrency safety.

## Evidence and limits

The exact source (SHA-256 `e4a00d895e90ae309655550af9786abac9cd3993b5859b9d04d88d9563362836`) was compiled and executed with GCC 11.4 on x86-64 Linux under WSL2. Both the ordinary optimized configuration and the `NDEBUG` ASan/UBSan configuration passed all five cases (ten case executions total). Both separate negative invocations returned the intended exit 1 and exact marker, followed by verified process settlement. The sanitizer binary had the expected dynamic ASan/UBSan dependencies, leak detection was enabled with the previously calibrated runtime and options, and neither invocation emitted sanitizer diagnostics. Seven bounded phases settled independently; this is not a general leak-free, race-free, TSan or Windows-native claim.

The fixture's cooperative worker has no arbitrary blocking operation; an external bounded supervisor still protects the test run. It does not establish production deadline cancellation, allocation-exhaustion behavior, arbitrary callback safety, detach semantics, or other platforms.

Language background: [C++17 working draft N4659](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2017/n4659.pdf), `thread`, condition-variable synchronization and object construction/destruction. See also [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines), ownership and joining-thread guidance.
