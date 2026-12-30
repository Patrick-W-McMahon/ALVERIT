# Sort 2D sprites using finite foot-depth keys

Use a character's ground contact point rather than the top of the sprite when ordering ordinary world sprites from back to front. In screen coordinates with Y increasing toward the viewer, larger foot Y draws later. An anchor plus an authored nonnegative offset can be a useful first approximation; projected feet or a transformed rig may need a different calculation. A true walk-behind mask also needs an occlusion and depth-baseline rule; sorting whole sprites is not a substitute for that.

The [standalone C++17 example](depth-baseline-v3.cpp) validates a bounded input count (4,096) and opaque ID byte length (96), requires unique IDs, and checks both the numeric inputs and the computed sum for finiteness. Only after admission does it sort a detached copy. Compare the rounded finite double foot-depth key, then X, then ID for a strict deterministic total order. Do not use an epsilon comparison in a sorting comparator; it can violate transitivity. Equal numeric keys are a semantic tie in the pairwise query, while a final exact ID key gives repeatable list ordering. No identifier contents are included in validation errors.

The input/output vectors and optional error storage are ordinary caller-owned objects. The error string must be valid and independent of the input/output storage, including every embedded ID string. Input and output vectors can be the same object because the sort is staged before assignment. Validation refusal preserves the output; the example can allocate and allocation failures can throw. It is not a fixed-capacity allocator, a no-throw guarantee, text sanitization, authentication, a performance benchmark, or a renderer. Use the normal floating-point contract, not fast-math assumptions.

```sh
c++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O0 -g depth-baseline-v3.cpp -o depth-debug
./depth-debug
c++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O3 -DNDEBUG depth-baseline-v3.cpp -o depth-release
./depth-release
c++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O3 -DNDEBUG depth-probe.cpp -o probe-release
./probe-release
```

On Linux x86-64 GCC 14.2, both Debug and Release ran 8/8 original checks and 29/29 [additional checks](depth-probe.cpp), including all 24 input permutations and exact capacity/ID bounds, same-vector staging, signed zero ties and an empty list. Independent review and reruns passed. Three separately compiled deliberate guard omissions (finite sum, bounded ID, deterministic tie-break) each exited 1 with their intended failure. This is synthetic data and direct native verification of an educational helper, not SDL, Windows, or a full scene ordering or walk-behind implementation.
