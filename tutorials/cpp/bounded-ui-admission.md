# Bound small UI ranges, clipping rectangles, and machine labels

A catalog or inspector should validate dimensions and identifiers before indexing or drawing. These three separate small C++17 helpers are educational data admission routines, not an actual renderer, editor widget, security policy or user-name validator. They avoid allocation and mutation on refusal. Their fixed caps illustrate one explicit product policy, not a universal engine limit.

- [Visible list window](bounded-list-window.cpp): admit total and first row, subtract to get the remaining rows, then clamp the visible count before adding it. The output is a half-open range; an empty list or viewport is valid. An excessively large requested count can safely clamp; a starting row beyond the total or a total-item count above the cap refuses without writes.
- [Half-open rectangle clipping](checked-rectangle-clip.cpp): admit both integer endpoint ranges and ordering; use max of lower endpoints and min of upper endpoints. Touching edges and empty inputs produce the same canonical empty rectangle. Passing input rectangles by value permits output to alias one of the original rectangles.
- [Bounded machine label](bounded-id-label.cpp): admit a valid borrowed byte span with 1-64 bytes in a specified budget, exact letters, digits, hyphen, underscore (normal ASCII execution charset on tested targets). Reject rather than truncate and leave destination/length unchanged; on success write a terminator and zero unused bytes. The output uses a detached array before commit, so an admitted input span can refer to the old output bytes. The output length object and array must be valid independent storage. This helper is for opaque machine identifiers, not human names, multilingual text, identity or authorization, and it makes no claim to sanitize general text.

Run the combined [independent probe](ui-admission-probe.cpp), which includes the exact three examples, executes their original checks, and cross-checks bounded small domains against simple references:

```sh
c++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O0 -g ui-admission-probe.cpp -o ui-debug
./ui-debug
c++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O3 -DNDEBUG ui-admission-probe.cpp -o ui-release
./ui-release
```

Actual Linux x86-64 GCC 14.2 Debug and Release runs each passed all three original routines, 20,196 range scenarios, 10,000 rectangle pairs, 256 single-byte label cases, and eight additional bounds/alias checks. A simple cell-membership oracle checks clipping. Independent review and repeat runs passed. Three compiled intentional omissions (total cap, canonical touch handling, ID byte admission) exited nonzero at their intended tests. No native UI, SDL, Windows, sanitizer or allocation-performance claim is made.
