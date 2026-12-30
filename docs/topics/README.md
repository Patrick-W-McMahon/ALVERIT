# Cross-language engineering topics

Use these topic routes with the relevant language and hardware guide. Future entries will capture transferable lessons from reviewed engineering work, not publish private project code.

| Topic | Questions to answer |
|---|---|
| Mathematics and numerics | Algorithm, units, precision, stability, overflow, edge values, numerical reference and tolerance |
| Memory and ownership | Owner, borrower, allocation budget, aliasing, alignment, lifetime, cancellation, cleanup and failure recovery |
| Data structures and algorithms | Invariants, complexity, bounded inputs, ordering and locality |
| Concurrency | Sharing, synchronization, ownership, cancellation, deterministic outcome and race tests |
| Performance | Baseline, workload, compiler and flags, profiling, resource measurements, correctness comparison |
| Portability | Language version, ABI, endianness, fixed-width values, feature detection, platform and hardware requirements |

Prefer a proven stable formulation, explicit bounds and verification before tuning. Include counterexamples and failure paths; do not equate a mathematical proof, a passing test, and measured speed. Use [the contribution standard](../workflow/contribution-standard.md) for new entries.

## Initial numerical tutorials

- [Stable softmax and gradient verification](../../tutorials/numerics/stable-softmax.md): max-shifted exponentiation, finite input policy, explicitly bounded arithmetic, and independent gradient checks.

- [Bound numerical work before committing a result](../../tutorials/numerics/bounded-numerical-work.md): logical work and payload budgets, finite arithmetic, cooperative cancellation and unchanged output on refusal.

- [Accumulate shared-parent gradient edges without partial writes](../../tutorials/numerics/accumulate-shared-gradient-edges.md): preserve repeated parent edges, finite computed intermediates, explicit rounding and transaction rollback; scoped synthetic native checks.

## Allocation and performance

- [Check allocation-size arithmetic before committing an output](../../tutorials/c/checked-size-arithmetic.md): checked count and byte extent arithmetic with unchanged failure output.
- [Validate a bounded disjoint record layout](../../tutorials/cpp/validate-disjoint-record-layout.md): checked products and containment, overlap, optional coverage, and unchanged failure output; scoped synthetic native verification.
- [Select an exact pixel palette](../../tutorials/cpp/exact-palette-selection.md): exact key matching, untouched transparent pixels, independent variants and duplicate-map rejection; scoped synthetic native checks.

- [Skip idle callback snapshots without changing dispatch semantics](../../tutorials/cpp/allocation-free-idle-dispatch.md): prove the baseline actually allocates, measure scoped deltas, preserve active and exceptional behavior.

## Resource lifetime

- [Verify scope-bound resource lifetime with RAII](../../tutorials/cpp/verify-scope-bound-resource-lifetime.md): deterministic acquire/release observations and exception-safe ownership transfer.

- [Own allocations and resources through failure and shutdown](../../tutorials/memory/ownership-failure-shutdown.md): matching ownership/release contracts, deterministic cleanup and sanitizer limitations; proposed verification procedure.

## State ownership and transactions

- [Revision-bound detached UI drafts](../../tutorials/architecture/revision-bound-detached-ui-drafts.md): one canonical owner, coherent revision snapshots, validated preparation and serialized commit; persistence remains a separate contract.

- [Validate provider identity before committing state](../../tutorials/architecture/validate-provider-identity.md): stable identifiers, explicit None, provider admission, and separate activation; proposed verification procedure.

- [Compose object hierarchies with typed, instance-local references](../../tutorials/architecture/compose-typed-object-hierarchies.md): distinct identity domains, typed reference remapping, and atomic instance admission; proposed verification procedure.

## Build and test environments

- [Diagnose security-product interruptions during builds and tests](../../tutorials/workflow/diagnose-security-product-build-interruptions.md): bounded startup, evidence-based diagnosis, safe process settlement, and no bypass of protections; illustrative cases only.

- [Verify typed toolchain-cache metadata](../../tutorials/workflow/verify-toolchain-cache-metadata.md): exact key/type/value evidence, bounded input and restricted lexical path comparison; synthetic C++17 GCC/Linux checks only.
