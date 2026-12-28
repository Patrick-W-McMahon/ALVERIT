---
name: alverit-c-cpp-evidence-first-review
description: Review C and C++ changes for ownership, memory safety, numerical correctness, resource efficiency, and reproducible test evidence. Use before accepting or merging native code changes.
---

# Evidence-first C and C++ review

Produce a scoped review grounded in actual source and test evidence. Follow the target project's instructions and permissions.

## 1. Establish the review scope

- Identify the exact base commit, candidate commit or patch, changed files, target platforms, language standard, dependencies, and acceptance criteria.
- Resolve release tags to commit IDs when pinning evidence.
- Inspect the relevant build configuration and existing tests.
- Distinguish inspected source from executed tests.

## 2. Review the appropriate language

For **C**, inspect explicit ownership, borrowing, allocation and release pairs, partial initialization, cleanup paths, and error propagation. For complex interfaces, construct a short ownership table covering each transferred or borrowed resource.

For **C++**, inspect RAII, value semantics, object lifetimes, copy and move behavior, invalidated references, exception safety, and cleanup. Destructors should not allow exceptions to escape.

Do not assume C and C++ have interchangeable ownership or initialization rules.

## 3. Review correctness and efficiency

- Validate dimensions, bounds, conversions, allocation sizes, and arithmetic before performing potentially overflowing operations.
- Check compiler-specific arithmetic intrinsics for target support; otherwise use appropriate portable checked arithmetic.
- Review aliasing, concurrency, failure paths, and resource limits.
- Prefer simple, reusable interfaces and avoid unnecessary copies or allocations.
- Require relevant measurements before claiming improved performance.

## 4. Establish meaningful verification

- Check positive, negative, boundary, and regression cases against actual code paths.
- Build and link the intended native targets before executing behavior tests.
- Where practical, show that a regression fixture fails against the defective baseline and passes against the corrected candidate.
- Use applicable static analysis and sanitizers. Clearly identify unavailable configurations.
- Consider [ProofRunKit](../../tools/proofrunkit.md) for repeatable tests and machine-readable evidence. Read its upstream documentation and preserve meaningful existing native coverage.
- Equivalent, authentic native test evidence is acceptable.

Verify the actual test identities, exit status, individual outcomes, failures, skips, and expected assertions. A success message or exit status alone is insufficient.

## 5. Report the decision

State one scoped decision:

- **Source GO:** inspected source meets the stated requirements; identify outstanding native gates.
- **Native GO:** required native evidence has been independently verified for the exact candidate and configuration.
- **HOLD:** identify the concrete defect, missing evidence, or unresolved prerequisite.

Record the candidate identity, relevant evidence, toolchain and configuration, test outcomes, and limitations. Never invent test runs, report IDs, or performance measurements.

Keep publication separate from review approval. Never disclose private project source, credentials, or sensitive artifacts in public documentation.

## References

- [C guide](../../docs/languages/c/README.md)
- [C++ guide](../../docs/languages/cpp/README.md)
- [Verification workflow](../../docs/workflow/feedback-loop.md)
- [ProofRunKit](../../tools/proofrunkit.md)
- [Contribution standard](../../docs/workflow/contribution-standard.md)
