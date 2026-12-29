# Bound numerical work before committing a result

**Task:** calculate a bounded numerical result while preventing shape/size overflow, excessive work, invalid floating-point output and partial replacement of a caller-owned result.

**Applies to:** C and C++ CPU reference kernels over finite IEEE-like binary32 input/output with binary64 intermediates, or similar explicitly specified numerical formats. The examples are mathematical and language-neutral; no executable implementation or performance claim is supplied. Check the chosen representation, rounding mode, compiler options and actual ownership contract on the target.

## Admit work and storage separately

A small result can require enormous computation. A small input may also describe a large output or many repeated operations. Before allocating or computing, define three different quantities:

- **Shape and indexing:** dimensions, element counts, strides, offsets and input storage extent. Validate signed or wider input conversions before using unsigned arithmetic, and prove every derived index fits the admitted actual storage.
- **Logical work:** count the operations used by the contract, including required validation scans, inner operations and bounded repetitions. State what one unit represents. It is not elapsed time, CPU cycles or an exact floating-point instruction count.
- **Candidate payload bytes:** checked output element count times element size, plus any explicitly counted scratch payload. Label the limit honestly: a candidate-byte cap is not a total process-memory or peak-RSS bound. Caller buffers, old output, allocator overhead, temporary workspace and overlapping lifetimes can add to the real peak.

Use checked multiplication and addition before computing a derived count or byte extent; see [Check allocation-size arithmetic before committing an output](../c/checked-size-arithmetic.md). Reject requests beyond the application limits even when every arithmetic operation is representable. Reject invalid zero dimensions or zero budgets if the API requires them; do not silently reinterpret them as unlimited. Allocate only after these checks, and handle actual allocation failure separately.

If the operation repeats a block a fixed number of times, include that count and the block's admitted work in the checked budget. If input-dependent branches or nested iteration can exceed the claimed bound, bound them independently or refuse. A repetition count alone does not prove a bound on the block's internal work.

## Small hand-checked example

Imagine a kernel that calculates one two-term dot product for each input row, using a shared two-element weight vector. This is just a numerical example, not an API or an implementation.

Input rows: [1, 2], [3, 4]. Weights: [2, -1].

- Result row 0: 1*2 + 2*(-1) = 0.
- Result row 1: 3*2 + 4*(-1) = 2.
- Finite-value admission scans 4 input elements and 2 weights: 6 scan units.
- Two outputs each require 2 multiply-accumulate terms: 4 term units.
- The example contract counts 10 logical work units (6 + 4); it counts each term as one unit, not one machine instruction.
- Two binary32 output elements require 2*4 = 8 candidate payload bytes.

If the work cap is 9 or the payload cap is 7 bytes, reject before allocation. A work cap of 10 and payload cap of 8 admit these particular logical quantities, but cannot promise allocation success or a runtime deadline. If this complete block, including each validation scan, is stated to run three times, its checked work is 3*10 = 30. If the algorithm actually reuses a validated immutable input across iterations, define and verify the different counting rule rather than assuming the earlier scans can disappear.

## Validate floating-point behavior

Choose a finite-input policy before implementation. If every supplied element must be finite, scan the whole admitted input, including elements skipped by an indexing pattern. Do not accept a NaN or infinity simply because a particular output happens not to read it. An API that intentionally accepts masks or exceptional values needs its own contract.

Accumulate products after widening each operand, not after performing a low-precision product. For binary32 inputs under the stated binary64 contract, widening gives room for individual products that would overflow binary32. It does not establish that arbitrary sums, long iterative sequences or nonlinear operations cannot overflow binary64; derive a bound on intermediates or check them appropriately. Specify accumulation order and, when useful, a compensated summation method. Compensation can reduce lost small terms but is not an exact-real guarantee or a universal algorithm for every numerical expression.

Three synthetic examples illustrate separate concerns:

- **Numerical cancellation:** in ordered summation of [F, 3, -F], where F is the maximum finite binary32 value, the exact real sum is 3. A straightforward binary64 sum can lose the small middle term. A suitable compensated method can recover 3 in this example. Verify such cases with an independent reference, not the same summation routine twice.
- **Ordinary rounding:** (1+2^-23)^2 = 1+2^-22+2^-46. Round-to-nearest binary32 gives 1+2^-22 (two representable steps above 1). A finite result need not be exactly representable to be valid output.
- **Underflow:** the smallest positive normal binary32 value is 2^-126. Squaring it in binary64 gives 2^-252, which is below 2^-150, half the smallest positive binary32 subnormal (2^-149). Conversion to nearest gives numeric zero. Document whether such underflow is permitted; this example does not establish subnormal preservation.

Before narrowing an output, require a finite intermediate and enforce the chosen output range. For a strict finite binary32 contract, reject values outside [-F, F] before the cast. This is a deliberate range rule, not an exact-representability requirement. Verify compiler options do not assume finiteness, reassociate contrary to the specified accumulation method, or discard the finite check. Confirm the agreed representation and rounding mode, and consider flush-to-zero behavior if subnormal precision matters.

## Commit whole results, not prefixes

Prepare the entire candidate in owned temporary storage. Validate every result before narrowing or publishing it. Prefer a proven no-fail replacement: a caller-owned output swap/move with a suitable ownership contract, or an equivalent transactional primitive. In C, build into separate owned storage and publish/transfer ownership only at the documented successful boundary. Do not partially overwrite the old output for a late error.

For example, change the input rows to [1, 1] and [F, 0], and weights to [2, 0]. The first result is 2; the second is 2F, which is finite in binary64 but above the binary32 range. The operation must report overflow and preserve the previous result, not return the first newly calculated value alone. The same principle applies if the output object aliases an input object: read the admitted inputs before any successful replacement. Either support the documented alias explicitly or reject it before making changes. Do not infer general overlapping-view safety from an owning-object alias test.

Cancellation is cooperative. Poll it during bounded units of validation and computation, and again before the commit boundary; distinguish cancellation from invalid shape, budget refusal, invalid data, allocation failure and numeric overflow. State the commit race policy: a stop arriving after the final cancellation check may not revoke an already committed result. A single long-running block or non-cancellable allocation can delay observation, so cancellation is not a hard deadline or substitute for a process supervisor.

Illustrative control flow, not runnable code:

```text
admit shape, storage, checked work and payload
check cancellation
validate finite input (poll cancellation)
allocate private candidate
for each output:
    accumulate in agreed precision/order (poll cancellation)
    require finite intermediate and permitted output range
    narrow the value into private candidate
check cancellation at commit boundary
publish complete candidate using documented no-fail transfer
```

Every earlier failure destroys only the private candidate and preserves the caller's existing output. The input ownership/lifetime contract must prevent concurrent mutation while the kernel reads; an alias policy is not synchronization.

## Verification recipe

| Case | Expected evidence |
|---|---|
| Small two-row example above | Independent expected output [0, 2], exact admitted work/payload |
| Work 9 vs 10; bytes 7 vs 8; oversized or overflowing derived sizes | Reject below needed limits or on overflow, admit exact valid boundary; no large allocation needed for arithmetic overflow tests |
| Nonfinite data in a used or skipped element | Reject under the whole-input finite policy; old output unchanged |
| Positive and negative overflow after a prior finite output | Refuse whole candidate, preserve original output |
| Numerical cancellation example [F, 3, -F], rounding and underflow examples | Compare with hand calculation and chosen numerical contract; distinguish numerical cancellation from stop-token cancellation |
| Real same-object aliases, including a late failure | Preserved original operand on failure; supported success matches independent result |
| Pre-requested cancellation and a deterministic mid-operation stop | Explicit cancellation and unchanged output; require a reviewed test seam for the latter, do not claim it from a pre-requested stop |
| Actual allocation/preparation failure | Correct error and ownership cleanup, unchanged output; require a real deterministic failure seam or record untested |
| Invalid backing storage if constructible through supported API | Explicit refusal without accessing the invalid extent; report unexercised conditional cases honestly |

Run the actual implementation under the exact supported target and strict numerical options. Separate source review from native results. Use [ProofRunKit](../../tools/proofrunkit.md) where it fits the reproducible executable checks. Report the measured scope only if separately measuring performance or memory.

## Evidence and limitations

This original generalized guidance combines lessons from source-level review of bounded finite numerical kernels and fixed-count repeated computation. The examples and table are hand-derived verification procedures, not recorded executions or benchmarks of an ALVERIT implementation. This is distinct from [Stable softmax and gradient verification](stable-softmax.md), which covers a specific stable probability/gradient formulation.

The pattern does not implement a tensor library, accelerator backend, automatic differentiation, parallel scheduler or complete memory budget. The stated bounds apply only to the operations and payloads counted by the contract. Real floating-point guarantees depend on the platform, compiler, numerical method, and verified inputs; legitimate external side effects require additional transactional design.
