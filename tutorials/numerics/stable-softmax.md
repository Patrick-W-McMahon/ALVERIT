# Stable softmax and gradient verification

**Task:** implement a reusable row-wise softmax and its reverse-mode gradient over finite real inputs, with explicit numerical and failure contracts.

**Applies to:** CPU reference implementations with a chosen floating-point representation, particularly C and C++. This is an agent-readable mathematical tutorial with a verification recipe, not a bundled executable, a platform performance guarantee, or a reproduction of any private project implementation.

## The problem

Given nonempty logits (x), softmax returns (y_i = \exp(x_i) / \sum_j \exp(x_j)). Direct exponentiation can overflow even when the final probability is representable. Shift every value by the row's largest value (m=\max_j x_j):

```text
m = maximum(x)
w[i] = exp(x[i] - m)
s = sum(w)
y[i] = w[i] / s
```

The shift cancels from the quotient. At least one weight is one and no weight mathematically exceeds one. Compute the difference and accumulation with explicit precision and sufficiently wide intermediates; subtracting opposite-sign extremes in the original low-precision type can itself overflow. Document the output precision and permitted rounding or underflow to zero.

## Implementation procedure

1. Define the axis, nonempty shape, element type, finite-input policy, allocation limit, aliasing and output-on-failure contract. Validate dimensions and checked sizes before allocating or indexing.
2. Validate finite inputs before finding the maximum. Treat masking as a separate documented contract: do not silently treat NaN or an all-masked row as ordinary logits.
3. Compute shifted weights and a positive finite denominator. Specify accumulation order and precision; do not enable unsafe fast-math or assume all vectorized modes preserve error semantics.
4. Validate representability before narrowing into the output type. Stage fallible allocation and computation before replacing a caller-owned output. Publish only a complete valid result.
5. For a reverse-mode gradient with upstream vector (g), use the vector-Jacobian product:

```text
dot = sum(g[i] * y[i])
dx[i] = y[i] * (g[i] - dot)
```

This follows from the softmax Jacobian (\partial y_i/\partial x_j = y_i(\delta_{ij}-y_j)). It avoids explicitly allocating an (n\times n) dense Jacobian. Preflight shapes and finite inputs, use checked accumulation, and preserve graph ownership and aliasing rules.

## Verification recipe

| Case | Expected evidence |
|---|---|
| One finite element | Probability 1 and gradient 0 |
| Equal logits, e.g. three zeros | Approximately one-third each, normalized row |
| Logits [1000, 1001] | Approximately [0.2689414, 0.7310586]; direct naive exponentiation is unsuitable |
| Large finite positive/negative extremes | No invalid overflow in shifted intermediates; representable dominant probability and documented underflow |
| Add the same representable offset | Equivalent result within an explicitly justified tolerance if input distinctions are preserved |
| Invalid shape, non-finite input, allocation refusal | Explicit failure and required output preservation |
| Backward pass with distinct upstream weights | Independent scalar/reference comparison and central finite differences on moderate logits, with suitable step/tolerance |
| Shared or aliased operands | Gradients accumulate according to actual graph edges, or unsupported aliases reject before altering state |

Run these using the actual implementation and target configuration. Use a wider or independently implemented numerical reference where useful, not the same function on both sides. Compare analytic gradients against the derivative of a scalar loss; do not rely solely on expected normalization. Document absolute and relative tolerances, compiler flags and input range. A pass at one precision or platform does not establish GPU, low-precision, SIMD or cross-platform parity.

## Optimize later

Measure a correct reference against a candidate under matched row widths, batches, layout, data types and build flags. Track allocation, memory traffic, latency/throughput, correctness and tolerance. Only optimize a measured bottleneck. Approaches such as reuse of scratch storage, vectorization or kernel fusion need their own aliasing and numerical review.

## Source and testing

Reference: P. Blanchard, D. J. Higham and N. J. Higham, [Accurately Computing the Log-Sum-Exp and Softmax Functions](https://arxiv.org/abs/1909.03469). This guide is original explanatory material synthesized from the general mathematical method and reusable engineering lessons; the example checks are a proposed verification procedure, not recorded test executions of an ALVERIT implementation.

Consider [ProofRunKit](../../tools/proofrunkit.md) to orchestrate the actual C/C++ compile/link and test commands. See [C](../../docs/languages/c/README.md), [C++](../../docs/languages/cpp/README.md), and the [feedback loop](../../docs/workflow/feedback-loop.md).

## Executable two-class cross-entropy companion

The [C++17 example](tiny-cross-entropy.cpp) implements a deliberately small two-logit, one-target loss and its gradient with a transactional float output. Shift the smaller logit in double precision; write the loss as the target-to-maximum difference plus `log1p(exp(other - peak))`. When the target is the larger logit, compute its gradient directly as the negative other probability instead of subtracting one from a rounded dominant probability. Reject nonfinite inputs, invalid target labels and loss outside the float range before committing. This is not a general tensor implementation.

On Linux GCC Debug and Release, the exact example passed 140 checks in each configuration, independently repeated with the same results. The checks include finite gap 40, 80 and 100, underflow at gap 110, input/output refusal, and 128 independent target-centered long-double references. The log and gradient omission controls each failed 28 checks (112/140 passed); a missing output-range guard also produced failures in the initial run, but it can perform an out-of-range narrowing and was not independently rerun. These are numerical examples, not performance, GPU, Windows or full cross-entropy parity claims.

Compile and run in an isolated development directory using a C++17 compiler without unsafe fast-math optimizations, for example `g++ -std=c++17 -O2 tiny-cross-entropy.cpp -o tiny-cross-entropy`, then run that executable. The exit code is zero only when all 140 checks pass.
