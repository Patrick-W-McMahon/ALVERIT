# Preflight script-facing runtime capabilities before starting a project

## Task

Detect a host/runtime compatibility gap before loading a scripted project. A menu may parse successfully but show blank assets because a script calls an optional host function from a different runtime build. File existence, source compatibility, a green build, and a successful scene parse are distinct from a working script API.

## Applies to

C++20 host applications that expose versioned native functions to scripts or plugins. This standalone example accepts only an already trusted, in-memory inventory. It does not discover plugins, load DLLs, resolve files, grant authority, or execute script callbacks.

## Concept

Treat required script hooks as explicit contracts: a stable capability name, major version, and minimum minor version. Before exposing the project to a player, compare those capabilities against the host's **actual registered** functions. A host can advertise a capability only after its documented implementation is registered; the comparison must not confuse authored scene metadata with an implemented host function.

- Limit names, number of entries, and allowed characters; reject duplicate and malformed inventory rows before matching.
- For this example only, equal major and at least the requested minor are compatible. Adopt a project's actual ABI and compatibility policy instead of assuming this rule universally.
- A failure identifies the first required capability that is missing or incompatible. The result identifies both table and index; if both are malformed, the required table is reported first. Never mutate state after a failed preflight.
- Optional functionality is not a required capability. Separate its feature detection and explicitly tested fallback rather than silently hiding broken controls.
- This comparison is **not authorization**. Native asset resolution, ownership, allowed roots and permissions must be independently enforced when a capability is invoked.

## Procedure

1. Record the project checkout identity, the actual runtime binary identity, and the authored required capability list. Avoid confusing an archived project folder with the current repository.
2. Build the runtime's capability inventory from its real script registration table. Validate it before comparing; do not advertise stub APIs.
3. Use the original standalone example in `examples/cpp/runtime-capability-preflight.cpp` as a teaching fixture. Its `preflight` compares caller-owned spans without allocations, filesystem reads or callback invocation.
4. Stop incompatible startup or display an actionable diagnostic. For a truly optional capability, exercise the fallback and then verify actual runtime rendering or behavior in a representative scene.

## Verification

On Linux, using GCC 14.2.0 and ordinary C++20 options, the following commands compile and execute the exact standalone teaching example:

```sh
g++ -std=c++20 -Wall -Wextra -Wpedantic -Werror -O0 -g examples/cpp/runtime-capability-preflight.cpp -o /tmp/capability-debug
/tmp/capability-debug
g++ -std=c++20 -Wall -Wextra -Wpedantic -Werror -O2 -DNDEBUG examples/cpp/runtime-capability-preflight.cpp -o /tmp/capability-release
/tmp/capability-release
```

Each configuration passed 1,054 checks: every required/available subset of four capabilities with each side independently reordered, compatible and incompatible versions, duplicates, malformed identifiers (including embedded NUL and non-ASCII), exact name/count limits, and validation table precedence. A separately compiled negative control deliberately removed the older-minor rejection; three checks failed and the executable returned nonzero. The checks use explicit failure reporting, not `assert`, so release testing remains meaningful.

## Evidence

Observed in a real scripted 2D project: a current project loaded successfully and base art existed, yet an asset-binding hook from a different runtime was absent. The resulting cards stayed blank. This is why the preflight should be followed by entry-point rendering tests rather than treated as proof of working graphics. No private project code or assets are reproduced here.

See the language and verification references in [the C++ track](../../docs/languages/cpp/README.md) and [the feedback loop](../../docs/workflow/feedback-loop.md).

## Limitations

This synthetic example does not verify a host's ABI, its claimed inventory, script registration, image render behavior, permissions, or any Windows executable. Integration requires real script invocation, rejection cases, resource lifetime checks, and user-facing smoke tests against the actual built engine. Inventory size is deliberately small; the pairwise duplicate check is bounded, not a claim of general-purpose performance.
