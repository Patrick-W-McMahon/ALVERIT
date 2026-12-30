# Validate a bounded record layout before accepting it

Use this technique when caller-provided metadata describes where records reside inside a known-sized storage region. The example is an intentionally synthetic format, not a production file parser, authorization system, or model loader. It extends [checked allocation-size arithmetic](../c/checked-size-arithmetic.md) from an individual calculation to an entire layout.

## Preserve the contract

1. Admit the count before touching the fixed-sized input storage. Check nonzero unique record identities and the format-specific alignment and element-size rules.
2. Recompute `count * element_bytes` with checked multiplication. Establish `start <= limit` and `length <= limit - start` before any `start + length` calculation. An empty range at the exact end is allowed by this toy format.
3. Sort the accepted draft by start offset and ID, then walk its nonempty half-open ranges. Adjacent ranges touch but do not overlap. Reject partial and nested overlaps. Require full contiguous coverage only when the actual format requires it; sparse layouts may have gaps. Zero-length ranges do not occupy bytes.
4. Do not change the destination until the entire candidate is valid. Return an explicit result code and keep the last valid layout unchanged on failure. The bounded insertion sort handles at most eight trivial records without dynamic allocation.

A diagnostic parser might display a partially understood record. That does not make the record suitable for an operation that assumes a valid layout. Separate diagnostic display from strict admission. A valid shape, identifier, or digest claimed by input is not proof of authenticated identity or permission to operate.

## Runnable verification

The independent [C++17 example](validate-disjoint-record-layout.cpp) exercises unsorted input, exact boundary adjacency, overlap, gaps, sparse layouts, empty ranges, duplicate identities, alignment, multiplication overflow, addition overflow avoidance, maximum representable coverage, fixed capacity and failure preserving output.

```sh
c++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O0 -g validate-disjoint-record-layout.cpp -o layout-debug
./layout-debug
c++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O3 -DNDEBUG validate-disjoint-record-layout.cpp -o layout-release
./layout-release
```

Verified on Linux x86-64 with GCC 14.2: both independent direct builds reported `TOTAL 28/28` and exited zero; output logs were byte-identical. Three separate, compiled private negative controls removed only overlap, containment, and duplicate-ID checks; each returned exit 1 and reported its intended test failure. No production parser, network, actual file contents, Windows, sanitizer or CMake verification is claimed.

**When not to apply it:** The example's alignment, unique identifiers, empty-range policy and contiguity rule are part of its toy format. Derive each from your actual documented format. For larger bounded collections use a suitable verified sorting strategy and explicit memory/work budgets. Validate ownership and authorization independently of structure. The example uses no file access and does not implement a production credential or security boundary.
