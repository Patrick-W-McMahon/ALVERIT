# Choose a deterministic minimum from a bounded list

For a small fixed collection, establish a rule for equal-cost candidates before writing the selection loop. This [C++17 example](deterministic-candidate-tie.cpp) examines only the first 1–8 entries of caller-owned initialized fixed arrays. A candidate is eligible only if its flag is set. An eligible negative cost is rejected, even if another candidate would otherwise win. If there is no eligible candidate or the count is out of range, report the explicit status and leave both outputs unchanged. On success, choose the smallest nonnegative eligible cost and, on equal cost, the lowest caller index.

The example uses distinct output objects that do not alias the input arrays. It does not allocate a result collection, access external data, predict a route or update a game object. The tie rule is deterministic for the same ordered input; it does not establish identity or history-independent order across reordered candidates. In production use stable IDs as a secondary key when the order of different objects must remain invariant across storage rearrangements.

## Reproduce the verification

The [combined reference probe](deterministic-candidate-tie-probe.cpp) exercises the delivered original explicit tests, then checks 1,310,720 deterministic synthetic combinations per configuration. A separate lexicographic pair minimum is used for the expected selection. Three separately compiled controls were rejected: preferring the last tied candidate, accepting a negative eligible cost, and mutating an output on no eligible candidate. An initial scratch probe used `std::sort` over a small array and produced a GCC optimized-build array-bounds diagnostic; the probe was changed to `std::min_element` and both final modes then qualified with strict warnings. The delivered helper was unchanged.

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O2 -DNDEBUG deterministic-candidate-tie-probe.cpp -o tie-probe
./tie-probe
```

Repeat using `-O0 -g` for Debug. These are recorded Linux numerical reference checks, not a routing-engine, performance, Windows or GUI test. Keep all refusal paths and tie rules explicit so a future integration can prove its own invariants. See also [bounded editor data contracts](bounded-editor-contracts.md).
