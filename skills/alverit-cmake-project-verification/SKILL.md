---
name: alverit-cmake-project-verification
description: "Configure, build, and test an existing CMake project for an exact generator, target, and configuration. Use for CMake cache/preset diagnosis, isolated build trees, and CTest evidence; not compiler installation or deployment."
---

# Verify a CMake project

**HOLD first:** If an earlier run timed out or its owned descendants have not settled, resolve that bounded lifecycle on the original authorized target before new configure, build, enumeration, or tests.

1. **Identify the intended build.** Use the project's source identity, CMake version, generator, compiler/toolchain, host and target architecture, dependencies, language standard, configuration, and test requirements. Preserve the project's prescribed options. For compiler/SDK admission use [C/C++ toolchain verification](../alverit-c-cpp-toolchain-verification/SKILL.md). For WSL or containers use their own target-specific guidance only when applicable.
2. **Review before invocation.** CMake configuration evaluates project and toolchain code; a build may regenerate configuration or run custom commands. Read the relevant CMakeLists, included modules, preset inheritance and environment, dependency paths and custom targets first. Treat any acquisition, install, publish, remote execution or wider access as a separate authorization decision. Do not execute unreviewed build/test logic, copy secrets, or silently change flags/dependencies to obtain a pass.
3. **Choose an isolated build directory.** Use a fresh, uniquely owned out-of-source tree for incompatible compiler, generator, toolchain, target or configuration changes. Keep the existing checkout, build tree and outputs intact; never clear an existing cache to force a different target. Distinguish a single-configuration generator's configure-time build type from a multi-configuration generator's build/test configuration. Confirm the actual cache and artifact architecture against the request.
4. **Use staged acceptance.** Configure, check effective settings, build the exact intended targets, inspect fresh artifacts, enumerate the reviewed test set, then run only the approved tests. A configure success is not compilation; build success may mean nothing needed rebuilding. Never infer a fresh compile from a stale executable or successful generation. A cross-built artifact is not runtime evidence.
5. **Bound and verify.** Set owned-process supervision, separate startup and operation deadlines, parallelism, output and resource limits before launch. CTest's per-test/default timeout is not an outer deadline or a descendant-settlement proof. Require exact fresh expected test names and results; zero tests, unauthorized skips, missing or stale reports are not passes. Retain raw outputs and distinguish actual stage exit codes from test outcomes. Use [ProofRunKit](../../tools/proofrunkit.md) when it preserves the same real coverage.

Read [CMake configuration and test evidence](references/configuration-and-test-evidence.md) for preset resolution, generator choices, CTest limitations and acceptance cases. Stop on changed identity, missing prerequisites, unauthorized effects, unknown scope, timeout or failed settlement. Preserve evidence; cleanup only newly created, verified owned outputs with approval. Do not install, change security settings, bypass restrictions or retry blindly.

Initial guidance. No CMake project, toolchain or tests were executed to produce this skill.
