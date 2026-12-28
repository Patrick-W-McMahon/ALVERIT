# The agent feedback loop

1. **Inspect:** read project instructions; identify exact target, language/standard, build inputs, existing tests and expected behavior.
2. **Understand:** retrieve only relevant ALVERIT material and authoritative references. State unknowns and ownership, numerical or concurrency contracts.
3. **Implement:** make the smallest coherent change. Preserve existing behavior and primary working copy. Add targeted positive and negative checks.
4. **Check quickly:** source-level validation, changed-file compilation/type checks, applicable warnings and static analysis. Use the real compilation database or build configuration, not a guessed include path or compiler flag.
5. **Build and test:** compile and link actual native targets before running native behavior tests. Run focused tests, then required regression gates. Static/scripted checks can happen earlier; they do not replace native tests.
6. **Audit:** review ownership, bounds, exceptions/errors, dependencies, concurrency, portability, performance evidence, and generated outputs. Independently review meaningful changes where possible.
7. **Report:** exact code scope, command/tool/version/configuration, test identities and outcomes, skips/failures, limitations, and any actual publication.

Existing tools are useful before inventing new ones:
- [Clang expressive diagnostics](https://clang.llvm.org/diagnostics.html) and [Clang-Tidy](https://clang.llvm.org/extra/clang-tidy/) for concrete feedback.
- [CMake presets](https://cmake.org/cmake/help/latest/guide/user-interaction/) and [Ninja](https://cmake.org/cmake/help/latest/generator/Ninja.html) for consistent targets/configurations and scoped builds.
- [AddressSanitizer](https://clang.llvm.org/docs/AddressSanitizer.html) where supported.
- [ProofRunKit](../../tools/proofrunkit.md) for tests and machine-readable outcomes.

Proposed ALVERIT tooling will favor narrow, machine-readable diagnostics, project navigation and dependency impact, stable error IDs, auditable fix suggestions and integration with existing test runners. No compiler-speed or safety claim is asserted without reproducible evidence.
