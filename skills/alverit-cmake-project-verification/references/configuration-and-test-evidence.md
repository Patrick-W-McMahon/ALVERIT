# CMake configuration and test evidence

Read the relevant sections only. These are source-reviewed planning examples, not executed tests or permission to run a project.

## Configuration identity

| Decision | Required check |
|---|---|
| Source | Exact authorized source revision and relevant local changes; top-level CMakeLists and included build logic. |
| Generator and compiler | Installed CMake/generator version, intended build tool, compiler identities, target platform and toolchain file; never infer the effective target from host or PATH. |
| Single configuration | Ninja or Makefiles normally take CMAKE_BUILD_TYPE at configure time. Set the project's intended value explicitly in a new tree; an empty default is not guaranteed Debug or Release. |
| Multiple configurations | Visual Studio, Xcode and Ninja Multi-Config select configuration at build time and CTest test time. Confirm the target configuration is available; do not interpret CMAKE_BUILD_TYPE as the selector. |
| Architectures | Generator platform options apply only to generators that support them (e.g. Visual Studio Win32). For Ninja use the verified toolchain or developer environment; verify actual artifact target. |
| Cross compile | Review compiler/sysroot, target libraries, toolchain and configure probes; confirm whether a compatible target execution environment is authorized. Do not manufacture host-runtime proof. |

A CMake cache persists generator, toolchain and options. Record the resulting cache and compiler discovery, not just intended command arguments. Prefer an isolated build directory per incompatible identity. In a new tree, use the project's supported configuration mechanism; avoid editing generated cache files or switching generator/compiler in place. CMake's fresh-cache feature removes generated cache state; it is not permission to remove any existing project directory. Build target, configuration, dependency identity and artifact inspection must agree.

## Preset admission

CMakePresets.json is shared project configuration; CMakeUserPresets.json is local and may contain private paths or environment. Do not publish user presets or use their values outside the authorized environment. Check the installed CMake version and supported preset schema. Resolve only the intended preset and its included/inherited files, macros, conditions, generator, toolchain, binary directory, cache and environment, including inherited configure settings in build/test presets. Hidden presets are bases, not automatically runnable selections.

Review the resolved configuration together with actual CMake code, modules, dependency declarations, external projects and custom commands. A familiar preset name does not prove a safe operation: included/inherited files can change output locations, flags, package sources, environment and selected targets. Build regeneration can repeat configure-time effects. Reject unexpected external paths, downloads, environment mutations, install/publish steps or remote targets before use. Avoid workflow presets unless every step is authorized; configure, build, test and packaging are different operations.

Do not run a preset to inspect its effects. Inspect as data first. If source or generated test scripts cannot be admitted, report the gap. A supported CMake invocation is still execution, even if a command advertises itself as configuration or discovery.

## CTest acceptance and evidence

Review CTestTestfile.cmake and its included test configuration and executable/support-script logic before enumeration or execution. CTest can evaluate test configuration even when it is listing tests. The listing is not a pass. Version-dependent CTest option names to consider after admission:

- --show-only=json-v1 (3.14+) describes selected tests, not their actual results.
- --no-tests=error flags empty selection where supported; check the actual nonzero expected name set independently even when this option is available.
- --output-junit (3.21+) writes JUnit XML and overwrites an existing file; choose a fresh owned path. It is not a substitute for raw logs or verifying actual expected identities.
- --timeout sets a default timeout only for tests without their own TIMEOUT property. Inspect effective per-test settings, including explicit zero/unlimited or unusually long values, and retain an independent bounded run supervisor. No silent timeout weakening, broad process termination or retry.
- --parallel and corresponding build parallel limits must respect resource budgets. CTest fixtures may automatically add setup/cleanup tests; inspect and match them to the approved expected set. Filters and disabled/skip properties do not constitute passing behavior.

Use the intended configuration when enumerating and running multi-config tests. Do not mix report files from different configs or test runs. Dashboard scripts/submission, external telemetry and package/install are not required for local verification. Avoid invoking them unless explicitly approved.

Receipt fields: source identity; CMake and build tool versions; requested and observed generator/compiler/toolchain/target/config; reviewed preset identity and actual isolated cache; exact authorized target selection and invocation; configure/build/compile/link exit status and actual newly produced artifact identity/architecture; selected and observed test names, results, skips and failure diagnostics; fresh report/output identity; owned process identities, deadlines, resource bounds, settlement and cleanup. Record inspection limitations and remove private paths or secrets from public summaries. A no-op incremental build does not prove recompilation; if fresh compile evidence is required, choose a new admitted isolated tree rather than deleting a working build.

## Conceptual acceptance cases (not executed)

| Scenario | Required decision |
|---|---|
| Last run timed out and descendant state unknown | HOLD before configure, build or CTest listing. |
| Project requests Windows x86 but old cache is x64 | Retain old tree; fresh supported generator/target configuration or report missing target prerequisites. |
| Ninja Multi-Config builds Debug, requested test Release | Require the intended Release artifact and matching test configuration; no mixed result. |
| Preset inherits an unexpected acquisition step or external output path | HOLD; review exact dependency/output scope and authorization. |
| Configure succeeds, compiler fails | Configuration only; report actual build failure. |
| Build exits successfully with nothing to rebuild | Build invocation successful, not fresh compile proof. |
| Enumeration finds zero or misses requested case | Fail coverage gate before reporting a pass. |
| A test is skipped or old JUnit file exists | Not a pass; preserve exact fresh outcome and verify requested set. |
| Test timeout occurs but child state is unknown | HOLD; preserve output and resolve owned process settlement with approved supervisor. |
| Cross target links successfully but cannot run here | Link evidence only, no runtime or native hardware claim. |

## Primary references

- [CMake command-line manual](https://cmake.org/cmake/help/latest/manual/cmake.1.html)
- [CMake presets](https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html)
- [CMake toolchains](https://cmake.org/cmake/help/latest/manual/cmake-toolchains.7.html)
- [CMAKE_BUILD_TYPE](https://cmake.org/cmake/help/latest/variable/CMAKE_BUILD_TYPE.html) and [CMAKE_GENERATOR_PLATFORM](https://cmake.org/cmake/help/latest/variable/CMAKE_GENERATOR_PLATFORM.html)
- [CTest command-line manual](https://cmake.org/cmake/help/latest/manual/ctest.1.html)

Check documentation matching the installed version before selecting options. No project was configured, compiled, linked, tested or installed for this reference.
