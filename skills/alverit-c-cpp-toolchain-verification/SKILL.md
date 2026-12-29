---
name: alverit-c-cpp-toolchain-verification
description: "Identify, prepare, and verify a C or C++ compiler toolchain for an exact host and target. Use for MSVC, GCC, or Clang setup, architecture selection, SDK/linker diagnosis, and compile-link-run evidence; not general build-system or code review work."
---

# Verify a C/C++ toolchain

**Stop first:** If prior execution timed out or process ownership/settlement is unresolved, HOLD before probing, staging, or starting new work. Resume only after an approved supervisor establishes scoped settlement.

## 1. Establish the requested target

- Identify host OS/architecture, desired target OS/architecture/ABI, C or C++ language standard, compiler family/version, configuration, and project requirements. Host architecture is not target architecture. Preserve the project's pins and requested compiler; never silently substitute another compiler, architecture, SDK or runtime.
- For WSL, use the WSL-specific workflow when available; Linux binaries there are not Windows binaries. For CMake or other build systems, keep their configured generator/toolset and target settings rather than treating a compiler found on PATH as the project's selection. Review actual configure/build scripts and dependency acquisition before invoking CMake: configuration executes project code, not harmless discovery.

## 2. Detect before changing

- Inspect the existing compiler executable, version and actual target, linker, SDK/sysroot, target headers/libraries and runtime configuration. Distinguish an absent tool, incomplete SDK/linker, unsupported target, and conflicting environment.
- On Windows MSVC, use the installed vendor developer environment matching host and target. Verify the discovered target, not merely the shell name. For GCC/Clang, verify the configured target and matching toolchain/sysroot; cross compiler availability does not prove target libraries exist.
- Read [platform checks and evidence](references/toolchain-evidence.md) only for family-specific commands or diagnosis. If requirements are missing, report the exact gap and smallest remedy. Installation, network acquisition, elevated privileges, global environment or system changes need separate authorization. For credentials or elevation, verify a visible usable prompt for the exact authorized operation; let the user act privately. Never solicit input into hidden consoles, collect passwords, or bypass protections.

## 3. Verify incrementally

- With execution authorized, use a minimal known source fixture or existing trusted project probe. Compile, link and inspect the resulting target artifact separately; run only an approved runnable artifact on a compatible authorized target. Compile-only, linked-only and executed results are distinct.
- Isolate build directories/configurations by compiler, target and ABI; don't reuse conflicting caches or silently relax language flags. Check actual artifact architecture and exact compiler/linker/runtime inputs.
- Before launch, establish bounded deadlines, output limits and owned process identities. Use an approved supervisor and verify settlement of owned descendants/output readers. Failure, timeout or missing evidence is not grounds for automatic fallback, retry or broad cleanup.

## 4. Retain precise evidence

Record source identity, host/target, compiler/linker/SDK/runtime pins, language/configuration, exact commands, stage-specific exit statuses, artifact identity/architecture, expected test IDs and outcomes, settlement and authorized cleanup. A cross-built binary is not host-native runtime proof. Report unsupported or untested combinations explicitly.

Use [ProofRunKit](../../tools/proofrunkit.md) where approved and appropriate; keep native coverage until parity is verified. For code correctness, see [C/C++ evidence-first review](../alverit-c-cpp-evidence-first-review/SKILL.md). The examples are illustrative, not executed tests.
