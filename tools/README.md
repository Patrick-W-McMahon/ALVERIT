# Tool guide

Select tools based on the existing project's language, environment and verification needs. ALVERIT documents external tools; their implementation and releases remain in their own upstream repositories.

| Tool | Use |
|---|---|
| [ProofRunKit](proofrunkit.md) | Agent-readable scripted, native and existing-suite test orchestration |
| [Clang diagnostics](https://clang.llvm.org/diagnostics.html) | Source locations and actionable compiler feedback |
| [Clang-Tidy](https://clang.llvm.org/extra/clang-tidy/) | Scoped static analysis and coding checks |
| [CMake](https://cmake.org/cmake/help/latest/guide/user-interaction/) | Reproducible configure/build/test settings |
| [AddressSanitizer](https://clang.llvm.org/docs/AddressSanitizer.html) | Dynamic detection of memory errors on supported hosts |

ALVERIT-native tools can be added here when a concrete gap is established and verified. Do not duplicate an existing tool merely because it lacks a custom wrapper. Prefer structured results, explicit toolchain selection, bounded execution and reproducible commands. Never install or execute an unapproved tool merely because this guide mentions it.
