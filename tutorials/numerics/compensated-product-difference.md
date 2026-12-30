# Preserve small differences between large rounded products

A floating-point expression can return zero even when its mathematical result is nonzero. This becomes important in numerical kernels that subtract a projection or compare nearly equal products. More precision in the accumulator does not automatically fix cancellation that has already happened in the individual products.

For the deliberately constructed integer family

```
a = (n + 1)^2, b = n + 4, c = n, d = (n + 3)^2
a*b - c*d = 4
```

at `n = 2^23`, both products round to the same binary64 number in the tested floating-point mode. Computing the two rounded products and subtracting returns zero.

A compensated difference-of-products calculation can recover the small residual using fused multiply-add (FMA):

```cpp
double p = c * d;
double residual = std::fma(a, b, -p);
double correction = std::fma(-c, d, p);
double result = residual + correction;
```

The first FMA subtracts the rounded value `p` from the unrounded product `a*b` before rounding its result. The second accounts for rounding in `c*d`. This calculation is not a guarantee of correct rounding for every input. The [executable companion](compensated-product-difference.cpp) deliberately accepts only finite, exactly represented integer factors with magnitude at most `2^52`, preserves the output on refusal, and tests under normal round-to-nearest binary64 arithmetic. This keeps intermediate products within range. It is an educational helper, not an arbitrary-domain tensor routine. The exact integer reference uses a compiler-extension 128-bit integer for the fixture rather than a second copy of the floating-point formula.

## Recorded verification

On Linux GCC, the exact example independently passed 8,217 checks in each of Debug and Release. The fixture compares 4,096 exact cancellation-family cases, the single naive-versus-compensated discriminator, 4,096 deterministic broad cases against the exact integer reference within one adjacent binary64 value, and 24 domain refusals. Removing the rounding correction, replacing the first FMA with separate products, or accepting fractional inputs failed at least one corresponding reference check (3,943, 3,919, and 8,213 passes, respectively). Those deliberate failure controls are not alternative implementations.

Reproduce on the tested compiler from the example directory; don't enable unsafe fast-math or contraction in the separate-products control:

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -ffp-contract=off -O2 -DNDEBUG compensated-product-difference.cpp -o diff-example
./diff-example
```

Repeat using `-O0 -g` for Debug. The executable returns zero only if all 8,217 checks pass. There is no performance, Windows, GPU, alternative rounding-mode, or full-domain correctness claim. In a production backward projection, choose the algorithm based on the numerical problem, verify both aligned and nonaligned cases, and preserve independent old-case discriminators instead of blindly replacing one formula with another. See the [stable softmax guide](stable-softmax.md) for a separate cancellation example.
