# Accumulate shared-parent gradient edges without partial writes

Use this pattern when a differentiable operation has more than one input edge, but two or more edges can refer to the same graph node. A grouped attention operation, for example, may receive one underlying tensor through multiple roles. The graph records edges, not just unique parents; each vector-Jacobian product contributes separately.

## Invariant

Given an owned finite adjoint buffer and a sequence of valid finite contributions, preserve every edge in the specified order. If a later edge is invalid or the computed `double` intermediate is nonfinite or outside the finite binary32 range, leave the original destination unchanged. Do not overwrite a parent's accumulated value or deduplicate repeated parent IDs. A rejected update is not a successful partial gradient.

The accompanying [`shared-gradient-edges.cpp`](shared-gradient-edges.cpp) demonstrates one bounded scalar-adjoint transaction with fixed arrays (16 nodes, 64 edges). It is deliberately not a tensor engine, graph traversal implementation, allocator budget, or optimizer. The caller must provide a valid readable edge array for its admitted count, derive contribution values from its actual operation, ensure all graph parents are in bounds, and separately verify graph reachability and shape compatibility. In a tensor implementation, use an owned staged gradient buffer covering all touched tensors and account for memory before allocating it.

## Example

If parent 1 initially has adjoint 2 and independent edges add +3, +4 and -1, the new adjoint is 8. Parent 2 receives its own -2. The order of edge processing is part of this example's numerical contract: each sum uses a wider `double` intermediate, checks range, and rounds to IEEE binary32 per addition. As tested, `double` has wider precision than binary32. A wider intermediate can itself round when operand exponents differ substantially; it is not exact real arithmetic. Verify the actual floating types and compiler mode on another target. This is *not* equivalent to accumulating the entire batch in higher precision and rounding once. The two orders `[16777216, 1, -16777216]` and `[16777216, -16777216, 1]` illustrate that difference.

The example requires IEEE binary32, round-to-nearest, and strict floating-point evaluation; it will not accept a different floating-point rounding mode. Do not use fast-math flags or assume bitwise determinism across arbitrary compilers, architectures, scheduling orders, or fused operations. Choose an explicit accumulation and rounding policy for your own engine; benchmark a higher-precision accumulation strategy if accuracy and cost justify it.

## Verify before integrating

Compile the exact file in a disposable test directory, not a live build:

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -ffp-contract=off -frounding-math -O0 -g shared-gradient-edges.cpp -o shared-gradient-debug
./shared-gradient-debug
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -ffp-contract=off -frounding-math -O2 -DNDEBUG shared-gradient-edges.cpp -o shared-gradient-release
./shared-gradient-release
```

Those options are GCC-specific; choose equivalent strict options on another compiler and re-run the fixtures. Verify each reported test result and the process exit code. Success must be checked with ordinary runtime conditions, not assertions disabled by `NDEBUG`.

The synthetic fixture exercises repeat edges, independent parents, existing adjoints, exact limits, invalid IDs, count-before-read checks, missing data, zero/empty work, NaN/infinity, positive and negative overflow, deterministic ordering, rejected non-default rounding, and rollback after an earlier valid edge. For a negative control, modify a separate temporary copy to assign rather than add each contribution; it must fail the shared-edge result. A second temporary control publishes the intermediate buffer before all edges are validated; it must fail the late invalid-parent rollback. Keep the original file and the intended failing mutations separate.

## Observed evidence and limits

On December 30, 2026, the exact source (SHA-256 `99c19e37c05bb66f4b67d42e597c32662c89323f487e10736da5d5ebe6fb15c9`) compiled and ran with GCC 14.2.0 on Linux under the documented Debug and Release flags. Each returned exit 0 with `PASS 20 synthetic checks`. Both separate Debug mutant executables compiled, returned exit 1 and produced the intended diagnostics: `FAIL all edges accumulate` and `FAIL late bad node rollback`. No Windows, CMake, GPU, full graph/tensor engine, sanitizer, or performance verification is claimed. This teaches one ownership and numerical contract, not a promise of model training correctness.
