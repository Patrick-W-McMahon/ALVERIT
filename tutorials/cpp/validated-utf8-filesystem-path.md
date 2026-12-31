# Convert validated UTF-8 path text in C++20

A file dialog, save path field or scripting API may supply UTF-8 bytes even on a platform using a different native filesystem encoding. Converting those bytes through the narrow locale constructor can change their interpretation. If a compiler warns about the older `std::filesystem::u8path` factory, fix the conversion instead of suppressing the warning or replacing it with an unqualified narrow-string constructor.

## Applies to

C++20 and a conforming standard library with filesystem support, on either native narrow- or wide-path platforms. No external library is required. Test each target compiler and OS separately; the sample is not intended to change file-system policy.

## Invariant and implementation

Choose the input encoding and boundary explicitly. In this example a path text field accepts up to 256 **bytes**, must be nonempty, and may not contain NUL. Validate strict UTF-8 scalar encoding before constructing a path: check complete continuation sequences, overlong encodings, surrogate values, and the Unicode maximum (U+10FFFF). This is an example-specific text-input policy, not a filesystem rule.

C++20 `std::filesystem::path` recognizes `char8_t` input as UTF-8. Once the original byte sequence passes admission:

```cpp
return std::filesystem::path(std::u8string(input.begin(), input.end()));
```

Here the input is a validated `std::string_view` of UTF-8 code units. The conversion does not translate characters through the host narrow locale. The path object owns its representation. To inspect UTF-8 output use `path.u8string()`, which returns `std::u8string` in C++20, not a `std::string`. If the surrounding interface takes UTF-8 as `char` bytes, preserve the byte sequence explicitly; do not treat it as a code-page conversion. See the companion example's `utf8_bytes`.

The example returns `nullopt` for refused input. Allocation or platform-specific conversion errors remain exceptions, not a claim that the original encoding was malformed. A real application should distinguish malformed input, conversion failure and actual file-operation failure, and leave the previous model/path unchanged on refusal. Empty-path behavior is an explicit policy here; another API may deliberately use an empty path as a sentinel.

## Standalone verification

`examples/cpp/validated-utf8-filesystem-path.cpp` performs only in-memory `std::filesystem::path` construction and UTF-8 extraction. Its original synthetic inputs include Latin, CJK, Greek, supplementary-plane characters, ASCII spaces, malformed code units, embedded NUL and exact byte-limit boundaries. No files are created, opened, modified or enumerated. Run from the repository into a scratch output location:

```sh
g++ -std=c++20 -Wall -Wextra -Wpedantic -Werror -O0 -g examples/cpp/validated-utf8-filesystem-path.cpp -o /tmp/utf8-path-debug
/tmp/utf8-path-debug
g++ -std=c++20 -Wall -Wextra -Wpedantic -Werror -O2 -DNDEBUG examples/cpp/validated-utf8-filesystem-path.cpp -o /tmp/utf8-path-release
/tmp/utf8-path-release
```

The expected outcome is 24 checks and zero failures in each configuration; checks do not depend on `assert`. A nonzero exit indicates a failed invariant. With GCC 14.2.0 and libstdc++ 14 on Linux (`LC_ALL=C`), strict Debug, Release and scoped UBSan builds each passed all 24 checks. UBSan used `-O1 -g -fsanitize=undefined -fno-sanitize-recover=all` with the same warning flags.

Three deliberately changed **scratch copies** were separately compiled in Release and each exited 1: bypassing the admission guard failed 17 checks; replacing high UTF-8 bytes with ASCII underscores failed four roundtrip checks; dropping the scalar-range check failed five malformed-encoding checks. The unchanged example passed. Do not edit expected outcomes to make mutants pass.

The warning comparison used two tiny C++20 syntax-only translation units, with identical `-Werror=deprecated-declarations` flags. The former `u8path` call was rejected at the deprecated declaration, and the equivalent char8_t constructor compiled with exit 0 and no diagnostics. This is evidence for the tested toolchain, not a claim that all compiler or library versions report the same warning.

## Evidence and further reading

A related editor build on GCC 14.2 emitted a deprecation diagnostic at its UTF-8 path conversion. Under otherwise identical strict compiler flags, the old call was rejected and the C++20 constructor compiled cleanly. An owned Linux editor fixture also preserved Unicode Open and Save As paths and rejected a deliberately lossy conversion. This teaching sample is separate and was verified on the Linux toolchain above. No Windows qualification has been claimed.

- [WG21 P0482R6 (2018)](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2018/p0482r6.html) describes the distinct UTF-8 code-unit type, path conversion and legacy factory deprecation incorporated in C++20.
- [IETF RFC 3629 (2003)](https://www.rfc-editor.org/rfc/rfc3629) specifies UTF-8 encoding and the scalar/sequence constraints the synthetic validator checks.

## Limits and portability

- The older `u8path` factory was deprecated in C++20; earlier language standards have different APIs and UTF-8 string types. Diagnostics vary with compiler, standard library, language mode, and warning policy.
- The standard library converts to the operating system's native path representation. Valid UTF-8 input is not a promise that an arbitrary OS or filesystem can represent or open the result. Native separators, normalization, case behavior and filename restrictions differ. Test the real target platform, including Windows; Linux success alone is not Windows proof.
- UTF-8 validation does not validate path syntax, trusted roots, containment, links, authorization, file identity, existence or Unicode normalization. Establish those separately before opening data. Do not make this helper an authorization boundary.
- The synthetic byte limit is not an OS maximum; a successfully constructed path could still be rejected by a real filesystem. Likewise, the test compares single-component lexical paths, not normalized or canonical filesystem identity.
- The example does not change process locale, perform file I/O or claim a performance benefit. The real editor test should exercise Unicode Open and Save As on an owned fixture, preserve source contents, and prove that invalid input leaves state unchanged.
