# Keep editor drag, zoom and list selection arithmetic bounded

These three C++17 examples are pure data helpers for teaching editor invariants. They do not read a device, change a viewport, select a GameObject, or implement an actual editor. A successful call writes the complete result; a rejected call preserves an existing output. Each example's original `main` uses explicit return checks, not assertions that disappear in Release.

- [Drag delta](editor-drag-delta-v2.cpp): widen both signed 32-bit endpoints to 64 bits *before* subtracting. Clamp the result to an explicitly nonnegative maximum magnitude and narrow only after clamping. The most extreme endpoints differ by more than a signed 32-bit value can represent.
- [Discrete zoom](editor-zoom-index-v2.cpp): accept only an established index 0–15, widen the requested signed step and clamp to that range. A valid zero or clamped-to-same step succeeds and writes the existing index; invalid input fails. If a caller needs a separate change flag, derive it from the successful result rather than conflating no change with error.
- [List selection](editor-selection-index-v2.cpp): accept counts 0–4096 and the explicit `-1` None sentinel. Retain a prior positional index only if it was valid in the old collection and remains valid in the new one. Otherwise return None, not an arbitrary replacement index. This policy is **only** for unchanged relative order and identity of the retained positions; it must not be used to preserve an object's identity across reorder, deletion from the middle, or refresh. Use a persistent, validated object ID for those cases.

All three require an actual writable output object when a non-null pointer is supplied. Neither a null check nor a numeric range check proves arbitrary pointer validity.

## Recorded Linux verification

The [combined probe](editor-probe.cpp) exercises each original test fixture and uses independent reference comparisons for 396,588 drag cases, 180,295 zoom cases, and 299,232 list-selection cases in each GCC Debug and Release configuration. Six deliberate defect controls were then rejected: reversed drag sign, failure-side write, zoom no-op rejection, expanded zoom limit, retaining a stale prior selection, and accepting an invalid sentinel. These are numeric reference cases, not native editor GUI or input tests.

From this directory, compile the combined fixture with the same warnings as the delivered examples:

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O2 -DNDEBUG editor-probe.cpp -o editor-probe
./editor-probe
```

Repeat with `-O0 -g` for Debug. Both configurations must explicitly run the checks and return nonzero on failure. This is a useful example of why tests should not rely on `assert` for pass/fail behavior when building with `NDEBUG`. No Windows, physical UI, or performance claim is made. See [bounded editor data contracts](bounded-editor-contracts.md) for related grid indexing and byte-layout examples.
