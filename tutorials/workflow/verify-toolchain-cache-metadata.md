# Verify typed toolchain-cache metadata before trusting it

## Scope

A successful configure operation does not prove that the requested cache settings were actually selected. Cache metadata is a separate claim. Compare **complete key, type and value** against a previous, independently chosen expectation before consuming the cache as evidence. Do not search for a substring such as a generator name inside the whole file.

This complements ALVERIT's C/C++ toolchain-verification guidance (discovery, compile, link, run); it covers only one metadata-inspection step. The example uses entirely fictional generator, SDK, toolset, version and Windows path strings. It neither discovers a toolchain nor consumes a real cache file. It cannot establish that a compiler ran, that paths identify actual filesystem objects, or that a target binary passed a test.

## Example contract

The companion C++17 fixture, `toolchain-cache-evidence.cpp`, parses a deliberately narrow cache-like text grammar:

- Up to 4,096 input bytes and 512 bytes per physical row, including any trailing carriage return. LF, CRLF or a last row without LF are accepted; other control bytes and non-ASCII rows are rejected.
- Blank rows and comments beginning with `#` or `//` do not establish evidence. All accepted data rows follow `key:TYPE=value`; split at the first colon and first equals, retaining the entire value. Keys use only ASCII letters/digits, underscore, dot and hyphen; types use uppercase ASCII letters.
- Seven exact required keys identify generator, platform/SDK selection, toolset selection, selected instance, and the three generating-cache version fields. The configuration rows and version rows must be `INTERNAL`; only the instance admits an additional, explicitly known `UNINITIALIZED` representation. Every required key must occur exactly once. Unrelated syntactically supported rows are ignored; the parser makes no claims about their semantics or uniqueness.
- Compare nonpath values exactly, including case and punctuation. For the one expected, already-chosen instance path, compare full length and characters after mapping ASCII letters to lowercase and backslashes to forward slashes. This intentionally does not collapse dot segments, trim whitespace, resolve aliases, interpret environment variables, accept appended metadata, or access the filesystem. An exact lexical match is not admission for real filesystem operations. Actual path ownership, canonicalization and tool identity require separate evidence.

For example, a required generator row embedded in another row's value does not satisfy the generator-key requirement. A generator version suffix cannot pass because a substring matched. A duplicate required key is rejected even if both entries agree. Wrong field type, wrong version, extra directory components, or missing evidence are nonmatches. Unknown or unsupported syntax fails closed; do not silently reinterpret an ambiguous real cache.

This is not a general-purpose CMake cache parser. Real projects may employ escaped or quoted keys, multiline representations, non-ASCII text, multiple instance metadata layouts, or a larger cache. Use a separately reviewed grammar and appropriately bounded reader if such inputs are required. Confirm the expected field names and types for the installed tool/version before adapting the example. Do not change the required values in response to a failing input merely to obtain a match.

## Synthetic expected outcomes

The first seven fixtures accept exact rows, CRLF, a missing final LF, and the two known instance types with separator/ASCII-case differences, plus exact 512-byte physical-row and 4,096-byte input limits. Expected rejects (25 negative fixture cases total):

| Cases | Expected result |
|---|---|
| Generator type STRING or UNINITIALIZED; instance type PATH | wrong_type |
| Generator suffix, SDK revision, toolset revision, cache patch change, path prefix/suffix, dot segment, trailing space | wrong_value |
| Required row missing, buried in unrelated value, or commented out | missing |
| Duplicate required row, identical or conflicting | duplicate |
| Data row missing colon; empty or lowercase type; embedded NUL, non-ASCII byte in comment, bare CR in final comment | malformed |
| Oversized row, oversized physical CRLF row, or oversized total input made from otherwise valid bounded rows | too_large |

The oversized total-input fixture preserves the valid required rows and appends only comment rows of at most 512 physical bytes. Thus removing the total-input guard cannot be masked by the row-length guard. The exact and one-over CRLF row fixtures independently discriminate the documented physical-row bound before CR removal.

After the 32 named cases (seven positive and 25 negative), an additional exact positive check verifies that a prior result does not persist across calls. The fixture's expected summary is `PASS 33 synthetic cache verification checks`, exit 0. Assertion mismatches print a failing case name and return 1; invalid fixture construction returns 2. Tests use explicit comparisons rather than assertions that disappear under NDEBUG.

## Verification and reuse

The parser works on an already supplied bounded string view. Before production use, separately bound file reading and establish a trusted cache's provenance, freshness and owner; then correlate exact requested arguments and independently verified tool/SDK/environment identities. Even passing this metadata check does not establish actual compile/link, architecture, ABI, test results, or settled processes. Preserve the original failed evidence and stop the test gate on mismatch. A new authorized, isolated configure must produce its own metadata; do not rewrite an old cache to match the expectation.

## Observed verification

The exact standalone C++17 source (SHA-256 `F8444F1CBEC8952C8CE5C9E3702F75BA3F59AE8D095F893C3082F96BF9FECFC6`) was compiled directly using GCC 14.2 in a Linux cloud environment on 2026-12-30. Both configurations compiled with `-std=c++17 -Wall -Wextra -Wpedantic -Werror`, using `-O0 -g` for Debug and `-O2 -DNDEBUG` for Release. Each bounded execution exited 0 with the expected `PASS 33 synthetic cache verification checks` summary (33/33 in each configuration).

To reproduce only this fixture on an approved compiler and fresh writable scratch directory, use the equivalent arguments from that directory with an explicit source path and distinct output names. Keep the original deadline and owned-process supervision; do not infer verification from the compiler exit alone.

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O0 -g toolchain-cache-evidence.cpp -o cache-evidence-debug
./cache-evidence-debug
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -O2 -DNDEBUG toolchain-cache-evidence.cpp -o cache-evidence-release
./cache-evidence-release
```

Windows, actual CMake generation or production cache files, and a separate sanitizer configuration were not tested. This example establishes only the behavior of the deliberately narrow synthetic grammar.

For real CMake version-specific semantics, consult the official documentation for [generator instance](https://cmake.org/cmake/help/latest/variable/CMAKE_GENERATOR_INSTANCE.html), [generator platform](https://cmake.org/cmake/help/latest/variable/CMAKE_GENERATOR_PLATFORM.html), and [generator toolset](https://cmake.org/cmake/help/latest/variable/CMAKE_GENERATOR_TOOLSET.html). Their supported forms depend on the generator and version; consult the documentation matching the installed CMake release.
