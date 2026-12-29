# Platform checks and evidence

Read when compiler-family-specific inspection, SDK diagnosis, or staged acceptance is needed. Commands below are examples, not executed or permission to run tools. Check local command syntax for the installed version and use individually validated arguments.

## Identify the compiler and its target

| Family | Inspect, then verify |
|---|---|
| MSVC (Windows) | Discover an existing Visual Studio/Build Tools installation. Select the vendor-provided developer shell or command file for the requested host and target, SDK and toolset. Inspect resolved `cl.exe`, linker, SDK/library selection and compiler version; compare the effective target configuration with the requested architecture. `cl` banner/version is useful but not sufficient; inspect the resulting COFF/PE artifact with a trusted installed tool such as `dumpbin /headers` when applicable. |
| GCC | Resolve exact C/C++ driver, e.g. `gcc` and `g++`; inspect `--version` and `-dumpmachine` for its configured default target. Target flags may change the effective output (for example multilib), so check requested flags plus actual object/executable format and ABI. Match target headers, startup files, libraries and linker. |
| Clang | Resolve the intended `clang` or `clang++` driver; inspect `--version` and the selected/default target triple. When cross-compiling, specify the intended target and compatible sysroot/toolchain using locally supported options. Distinguish driver mode, linker and runtime libraries; a Clang binary alone does not establish a complete target environment. |

On Linux, target inspection may use an already-installed trusted `file` or `readelf` for applicable ELF artifacts; on macOS, applicable Mach-O binaries may be inspected using installed platform tools. An inspection tool's absence is an evidence gap, not permission to install it. An artifact format/machine header alone is not proof of every ABI property; record target environment, dependencies and runtime separately.

Do not infer C++ compatibility from successful C compilation. Match C++ standard library/ABI, runtime linkage and configuration as required by the project. For example, on MSVC, a Debug/Release mismatch or incompatible runtime choice can matter even with the same architecture. Avoid appending a developer shell from a different Visual Studio version to an already initialized shell. Prefer process-local environment selection over persistent PATH edits. For Clang on Windows, don't assume GNU-style and MSVC-compatible driver environments are interchangeable.

For CMake with a supported Visual Studio generator, an explicit fresh-tree x86 configure can use `-A Win32`; host tools may still be x64. With Ninja/single-config generators, use the reviewed process-local target environment or toolchain file, not the Visual Studio platform switch. Never reuse an x64 cache for x86. Review project/toolchain scripts and dependency acquisition before configuring.

Official references: [MSVC command-line development tools](https://learn.microsoft.com/en-us/cpp/build/building-on-the-command-line/), [GCC target-specific options](https://gcc.gnu.org/onlinedocs/gcc/Target-Specific-Options.html), [GCC developer options](https://gcc.gnu.org/onlinedocs/gcc/Developer-Options.html), [Clang cross-compilation](https://clang.llvm.org/docs/CrossCompilation.html), [Clang command guide](https://clang.llvm.org/docs/CommandGuide/clang.html), [CMake generator platform](https://cmake.org/cmake/help/latest/variable/CMAKE_GENERATOR_PLATFORM.html).

## Minimal evidence ladder

Use an original minimal fixture or a project-provided trusted probe, pinned before execution. For a C++ verification, select a C++ fixture that exercises the required runtime/standard library, not simply a C program compiled under a different extension. No unnecessary full project rebuild is required to establish a toolchain prerequisite.

1. **Discovery:** executable identities, tool versions, requested/effective host and target, language standard, SDK/sysroot and relevant environment. A version banner is only discovery.
2. **Compile:** exact source/hash, flags and object identity; expected compile outcome and actual exit status. Confirm actual object target.
3. **Link:** exact objects/libraries, linker and configuration; fresh executable identity, actual architecture and exit status. Neither a stale artifact nor a successful compile proves link.
4. **Run:** only on an authorized compatible target environment, with a bounded supervisor, fresh output and expected test identity/status. A cross-target emulator or translation layer result must identify that environment and is not native target hardware proof. For example, an x86 binary running under [WOW64 on x64 Windows](https://learn.microsoft.com/en-us/windows/win32/winprog64/running-32-bit-applications) is not a test on physical x86 hardware.

Stop at the failing stage; preserve the prior successful stage's evidence. A dependency download, configured build system, or successful tool setup is not application verification. For genuine project tests, retain native runner coverage and exact requested test identities. Report optional skips only when authorized and explicit.

## Receipt and acceptance cases

Private receipt fields: run ID; source/manifest hash; host, requested/effective target and ABI; tool paths/versions (compiler, linker, SDK/sysroot/runtime); C/C++ standard and exact configuration; compile/link/run commands, input/output artifact hashes/architecture and actual statuses; exact test IDs/outcomes; deadlines/output limits; owner PID/start and supervisor/process group identity where applicable; settlement verdict/reason and cleanup disposition. Remove personal paths and sensitive identifiers from public summaries.

Illustrative cases, not executed:

| Case | Expected decision |
|---|---|
| Requested x86, discovered target x64 | HOLD; resolve exact target before build, no silent substitution. |
| Explicit requested compiler absent, another available | Blocked prerequisite; no fallback to another compiler. |
| Compiler discovered but SDK or linker incomplete | Report discovery only; no usable compile/link/runtime claim. |
| Wrong target sysroot or incompatible cached config | HOLD; correct authorized isolated configuration before execution. |
| C compiles but C++ runtime is unavailable | C evidence only; C++ scope blocked. |
| Compile succeeds, link fails | Compile-only evidence; report actual link failure. |
| Linked cross-target artifact not runnable here | Record link/artifact scope; no runtime or native hardware claim. |
| Expected test missing, skipped without approval, or stale | Not a pass. Preserve raw reports. |
| Timeout or owned process settlement unknown | HOLD; no new probing, retry, fallback or broad termination. |
| Exact target compile/link/run checks pass, owned processes settled | Verified only for measured target, configuration and cases. |
| Authorized install requires password but terminal is hidden | Stop; verify visible private handoff or user-run alternative. |

The illustrative cases above were not executed as written; these procedures do not assert that any tool is installed.

**Limited validation evidence:** A separate local Linux WSL workflow used GCC 11.4 and CMake with C++20 Debug: synthetic C and C++ compile/link checks and six baseline plus seven candidate C++ tests (13/13) passed. This is evidence for that scoped configuration only, not an installed-skill behavioral run, Windows/x86, MSVC, Clang, cross-compilation, other targets or universal toolchain support.
