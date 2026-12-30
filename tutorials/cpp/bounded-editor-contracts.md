# Verify small bounded editor data contracts

These standalone C++17 examples isolate common data operations behind a simple contract: validate inputs and arithmetic, compute a draft, then expose the result only on success. They use fabricated numbers, not an actual UI, application workflow, texture, or file. Keep these examples separate from production engine implementations.

| Example | Contract |
| --- | --- |
| [Grid cell](bounded-grid-cell.cpp) | Convert a linear item index into row/column for 1–64 columns and at most 4096 items. A failed query leaves the caller's initialized `GridCell` unchanged; a zero-size grid has no valid index. |
| [Pixel byte offset](checked-pixel-offset.cpp) | Calculate an RGBA offset for a declared row stride and capacity; check dimension bounds, row size, full-buffer extent, overflow and selected pixel extent before returning a byte offset. No pixel pointer is dereferenced. |
| [Record-state transition](bounded-record-state.cpp) | Validate both typed enum values, allow only explicit transitions, preserve terminal states, treat an exact repeat as an idempotent no-op, and refuse a real increment when the count is at its maximum. Return a new record rather than changing the input. |

The grid computes into an initialized local draft, without reading the output on success, and preserves the output on failure. A byte-count claim does not prove that storage exists; production memory access must also validate actual ownership, extent, lifetime and format. The pixel example deliberately refuses `SIZE_MAX` stride and requires capacity for the entire stride of the final row, including its padding; don't silently change these admission rules when adapting it to another layout. Validate untrusted raw enum integers against the original full-width bounds *before* narrowing or casting to the illustrative 8-bit enum. These are pure data-state examples, not authority checks or live workflow logic.

## Reproduce the tests

The companion probes compile the delivered examples with their original `main` renamed, call that original fixture, and then compare all generated observations with independently written expectations.

| Probe | Independent checks per configuration |
| --- | ---: |
| [Grid](bounded-grid-cell-probe.cpp) | 786,649 |
| [Pixel](pixel-probe.cpp) | 1,067,400 |
| [Record](record-probe.cpp) | 327,680 |

The verified toolchain was GCC on Linux, both `-O0 -g` and `-O2 -DNDEBUG`, with C++17 and strict warnings. From the directory containing the examples, compile and run each probe separately, for example:

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O2 -DNDEBUG bounded-grid-cell-probe.cpp -o grid-probe
./grid-probe
```

Repeat for `pixel-probe.cpp` and `record-probe.cpp`, and substitute `-O0 -g` for Debug. The pixel reference uses a GCC-supported unsigned 128-bit integer solely to compute the expected result independently of `size_t` overflow; the delivered pixel example itself does not require it. Success on this target does not establish behavior on every architecture or toolchain.

Each delivered example was also exercised by its respective probe. The grid example was corrected during independent review to avoid an unnecessary read of the caller output, and its new probe exercises an uninitialized output on the successful path. Nine deliberate, separately compiled defect controls were rejected by the expected reference checks: wrong grid row, expanded item limit, changed failure output; too-narrow pixel stride, partial capacity, changed failure output; prohibited terminal transition, wrapped counter, lost idempotence. These controls are not shipped as alternative implementations and are not evidence of whole-engine reliability.

The practical lesson is to write the invariant before placing the helper inside an editor or runtime. Keep reference checks independent, test maximum and rejected values, and do not read/write actual memory based solely on a calculated offset. Profile production callers independently before optimizing.
