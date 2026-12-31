# Agent-first tutorials

This directory is intended for concise task-oriented tutorials, not a gallery of demonstrations. Each tutorial must explain when to use a technique, what invariant it preserves, how to verify it, and when it does not apply.

## Available tutorials

- [Compute ceiling division of a size without unsigned wrap](c/checked-ceiling-division.md) — portable C17/C++17 checked size arithmetic, transactional output, 69,647 verified checks in six modes and three defect controls per language.

- [Convert validated UTF-8 path text in C++20](cpp/validated-utf8-filesystem-path.md) — bounded byte admission and explicit encoding conversion; 24 Linux Debug/Release/UBSan checks each and three defect controls; no filesystem access or Windows claim.

- [Preflight script-facing runtime capabilities](cpp/runtime-capability-preflight.md) - C++20 bounded compatibility admission, 1,054 verified synthetic checks per Debug/Release and an older-minor defect control; no actual runtime or authorization claim.
- [Preserve small differences between large rounded products](numerics/compensated-product-difference.md) - C++17 compensated FMA example, 8,217 independently verified checks each Debug/Release.
- [Stable softmax and gradient verification](numerics/stable-softmax.md) — numerical reasoning and a two-class C++17 cross-entropy companion (140 Linux checks each Debug and Release); no performance claim.
- [Revision-bound detached UI drafts](architecture/revision-bound-detached-ui-drafts.md) — one owner, coherent snapshots and transactional commit; C++17 session/revision example: 29 Linux Debug/Release checks each, three defect controls.
- [Skip idle callback snapshots without changing dispatch semantics](cpp/allocation-free-idle-dispatch.md) — C++17 scoped allocation counters with calibrated reference and verified active/exception controls.
- [Check allocation-size arithmetic before committing an output](c/checked-size-arithmetic.md) — C17 checked multiplication/addition and transactional output, with 32 verified boundary checks.
- [Validate a bounded disjoint record layout](cpp/validate-disjoint-record-layout.md) — C++17 checked ranges, exact coverage and transactional output; 28 Linux Debug/Release checks each and three deliberate defect controls.
- [Keep editor drag, zoom and list selection arithmetic bounded](cpp/editor-navigation-controls.md) - C++17 numeric helpers, 876,115 independently replicated reference checks each Debug/Release.
- [Choose a deterministic minimum from a bounded list](cpp/deterministic-candidate-tie.md) - C++17 validated tie selection, 1,310,720 independently replicated reference evaluations per mode.
- [Verify small bounded editor data contracts](cpp/bounded-editor-contracts.md) - C++17 grid indexing, RGBA offset and immutable record transitions; independently verified synthetic reference checks.
- [Bound small UI ranges, clipping and machine labels](cpp/bounded-ui-admission.md) - C++17 allocation-free helpers, 30,460 synthetic boundary/reference scenarios each Debug and Release plus original regressions.
- [Sort 2D sprites using finite foot-depth keys](cpp/finite-foot-depth-order.md) - C++17 bounded deterministic ordering; 37 verified Linux Debug/Release checks each and three deliberate defect controls.
- [Select an exact pixel palette](cpp/exact-palette-selection.md) — C++17 immutable source, exact keys, alpha preservation and transactional output; 20 verified Linux Debug/Release checks each and three defect controls.
- [Verify visible UI outcomes, not only hit targets](cpp/ui-visible-evidence.md) — C++17 synthetic pixel and hit evidence with 36 checks per mode and three calibrated defect controls.
- [Verify scope-bound resource lifetime with RAII](cpp/verify-scope-bound-resource-lifetime.md) — C++17 move-only resource ownership, six verified positive cases and a calibrated exception-path regression.
- [Join an owned worker before releasing its borrowed state](cpp/joined-worker-ownership.md) — C++17 deterministic join and partial construction; ten case executions across ordinary and ASan/UBSan WSL configurations.

- [Validate provider identity before committing state](architecture/validate-provider-identity.md) — distinct provider intent, transactional admission and once-only activation; illustrative verification cases only.

- [Compose object hierarchies with typed, instance-local references](architecture/compose-typed-object-hierarchies.md) — separate instance maps, incarnation-qualified handles, and transactional hierarchy construction; illustrative verification cases only.

- [Bound numerical work before committing a result](numerics/bounded-numerical-work.md) — checked work and payload admission, finite narrowing and transactional numerical output; hand-checked illustrative cases only.

- [Accumulate shared-parent gradient edges without partial writes](numerics/accumulate-shared-gradient-edges.md) — C++17 bounded scalar adjoint transaction; 20 verified Linux Debug and Release checks each, two calibrated negative controls.

- [Diagnose security-product interruptions during builds and tests](workflow/diagnose-security-product-build-interruptions.md) — separate startup and test timing, correlate security events, preserve safeguards; illustrative cases only.

- [Own allocations and resources through failure and shutdown](memory/ownership-failure-shutdown.md) — paired ownership, partial failure, orderly worker teardown and leak evidence; illustrative cases only.
- [Interpret Windows Job Object accounting correctly](workflow/windows-job-accounting.md) — scoped Windows synthetic controls and Linux C++17 policy model (40 named checks plus 230,400 synthetic observations); no nested build or product claim.

- [Verify typed toolchain-cache metadata](workflow/verify-toolchain-cache-metadata.md) — C++17 exact synthetic key, type and value checks; 33 verified GCC/Linux Debug and 33 Release outcomes.

Planned initial sequences:

- C: safe bounded buffer ownership and allocation; overflow-aware arithmetic; errors and cleanup; actual CLI/library verification.
- C++: RAII resource ownership; non-owning views and lifetimes; robust value types; concurrency and measured data-layout choices.
- Assembly and hardware: multi-byte mathematics; register and memory constraints; screen access; chip I/O; timing-aware validation.
- Lua, JavaScript, C#, Java and TI-Basic: runtime- or model-specific fundamentals.
- Cross-language tooling: compiler diagnostics, ProofRunKit, source audit, reproducible configuration, and evidence-based optimization.

Start with [the language index](../docs/languages/README.md) and [the tutorial standard](../docs/workflow/contribution-standard.md). Planned items are not completed or tested tutorials; contributions should turn them into actual concise, reviewed and evidence-backed lessons.
