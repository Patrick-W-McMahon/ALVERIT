# C++: ownership, abstractions and native performance

**Scope:** C++20 is the initial baseline; use the actual project standard and toolchain. This initial guide is a review reference, not a tested example suite.

## Before writing code

- Establish the relevant value, ownership and lifetime semantics. Prefer value types and RAII; resource acquisition belongs in an object whose destructor releases it. Follow the Rule of Zero where practical.
- Use `std::unique_ptr` for exclusive dynamic ownership when necessary; introduce `std::shared_ptr` only when the design truly requires shared ownership. Raw pointers, references, `std::span` and `std::string_view` do not own their referents; do not retain a view beyond the owner's lifetime or across invalidating mutations.
- Specify exception/error guarantees. Stage fallible work before committing shared state; do not mark fallible functions `noexcept` casually or let exceptions escape a C ABI.
- Validate size calculations, narrowing, iterator ranges, alignment, moved-from invariants and threaded access. Keep externally controlled allocation and recursion bounded.
- Prefer expressive standard library algorithms and types. Avoid a custom container, allocator, concurrency abstraction or library when an existing verified abstraction is sufficient.

- [Verify scope-bound resource lifetime with RAII](../../../tutorials/cpp/verify-scope-bound-resource-lifetime.md): move-only ownership, partial acquisition, exception cleanup and a calibrated regression.

## Performance

Start with correctness and clear ownership. Inspect allocation frequency, data locality, copying, dispatch, synchronization and the actual workload. Prefer measured changes over micro-optimizations by intuition. Measure a matched baseline and candidate under equivalent builds and inputs; report platform, compiler, flags, warmup, variability and correctness checks. Do not claim an improvement from a single anecdotal timing.

- [Skip idle callback snapshots without changing dispatch semantics](../../../tutorials/cpp/allocation-free-idle-dispatch.md): a verified C++17 example of scoped allocation measurements and behavioral controls.

## Verify

Compile and link the real target. Check compiler warnings, static analysis where available, and actual boundary, lifetime, allocation-failure, error and concurrency cases. Use sanitizers on supported configurations; a sanitizer pass is not proof of all memory safety. Preserve old regression cases while introducing new ones. Test the entry point the user actually uses.

Read [the feedback loop](../../workflow/feedback-loop.md), [ProofRunKit](../../../tools/proofrunkit.md), and the [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines). For compiler guidance, see [Clang diagnostics](https://clang.llvm.org/diagnostics.html) and [Clang-Tidy](https://clang.llvm.org/extra/clang-tidy/).
