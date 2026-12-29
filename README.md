<p align="center"><img src="docs/assets/banner.svg" alt="ALVERIT — Agent Language Verification, Education, Reference, Instruction, and Tooling" width="100%"></p>

<p align="center">
  <a href="AGENTS.md"><img alt="Agent-first guidance" src="https://img.shields.io/badge/audience-AI%20agents-00a896"></a>
  <a href="docs/languages/README.md"><img alt="Language tracks" src="https://img.shields.io/badge/tracks-C%20%7C%20C%2B%2B%20%7C%20more-2878bf"></a>
  <a href="docs/hardware/README.md"><img alt="Hardware tracks" src="https://img.shields.io/badge/hardware-retro%20%26%20modern-7755b8"></a>
  <a href="https://github.com/Patrick-W-McMahon/ProofRunKit"><img alt="External verification tool: ProofRunKit" src="https://img.shields.io/badge/verification-ProofRunKit-176c4d"></a>
  <a href="CONTRIBUTING.md"><img alt="Living reference" src="https://img.shields.io/badge/status-living%20reference-555555"></a>
</p>

# ALVERIT

**Agent Language Verification, Education, Reference, Instruction, and Tooling.**

ALVERIT is an agent-first programming knowledge base: a structured, continually refined source of reference material, task-oriented tutorials, language-specific engineering practices, and tooling recommendations. Its primary reader is an AI coding agent. Humans are welcome to read and contribute.

The purpose is to help an agent retrieve the right knowledge at the right moment, produce correct and efficient code, manage resources deliberately, and verify the result through real tools. It is not a new programming language, model, compiler, or guarantee of memory safety. It does not require an agent to abandon a project's existing language or workflow.

## Start here

- **Agents:** read [AGENTS.md](AGENTS.md), then select a relevant [language](docs/languages/README.md), [hardware target](docs/hardware/README.md), or [tool reference](tools/README.md).
- **Automated retrieval:** use [llms.txt](llms.txt) or the [machine-readable navigation index](alverit.index.json). Resolve only the relevant sections; the whole repository need not be injected into a prompt.
- **Agent skills:** use [C and C++ evidence-first review](skills/alverit-c-cpp-evidence-first-review/SKILL.md) for scoped native code review, or [WSL development and testing](skills/alverit-wsl-development-test/SKILL.md) for Windows-host WSL setup and Linux-native verification (initial guidance; limited synthetic-workflow validation).
- **C/C++ toolchain:** use [C/C++ toolchain verification](skills/alverit-c-cpp-toolchain-verification/SKILL.md) for exact compiler, target, SDK and compile-link-run evidence (initial guidance; limited GCC/Linux WSL validation).
- **CMake projects:** use [CMake project verification](skills/alverit-cmake-project-verification/SKILL.md) for exact generator, presets, isolated build configuration and CTest evidence (initial guidance; source and simulated workflow review only).
- **Container development:** use [Docker setup and container verification](skills/alverit-docker-container-verification/SKILL.md) for an approved local Docker target (initial guidance; source review only, no live daemon or container testing).
- **Java environment:** use [Java environment verification](skills/alverit-java-environment-verification/SKILL.md) for the exact JDK, runtime and target release (initial guidance; source and simulated workflow review only).
- **Gradle/Maven projects:** use [Gradle/Maven project verification](skills/alverit-gradle-maven-project-verification/SKILL.md) for pinned wrappers, cached inputs, actual tasks and test evidence (initial guidance; source and simulated workflow review only).
- **Android development:** use [Android app setup and verification](skills/alverit-android-app-verification/SKILL.md) for the existing Android SDK, Gradle, and approved emulator or device (initial guidance; source and synthetic-workflow review only, not device-tested).
- **Virtual machine testing:** use [Virtual machine test verification](skills/alverit-virtual-machine-test-verification/SKILL.md) for an approved local guest and isolated cross-platform verification (initial guidance; source review only, no live VM testing).
- **Verification:** read the [feedback loop](docs/workflow/feedback-loop.md) and [ProofRunKit guide](tools/proofrunkit.md).
- **Contributors:** read [CONTRIBUTING.md](CONTRIBUTING.md) and the [evidence and tutorial standard](docs/workflow/contribution-standard.md).

## Knowledge tracks

| Track | Initial scope |
|---|---|
| [C](docs/languages/c/README.md) | Explicit memory management, ownership contracts, errors, numeric correctness, portable APIs |
| [C++](docs/languages/cpp/README.md) | RAII, value semantics, lifetimes, generic programming, concurrency, performance |
| [Lua, JavaScript, C#, Java](docs/languages/README.md) | Separate runtime-specific practices and tutorials |
| [Assembly and TI-Basic](docs/languages/README.md) | ISA-specific learning and calculator programming; foundational topics planned |
| [CPU architectures](docs/architectures/README.md) | Reusable processor and ISA guidance, separate from device-specific memory and I/O maps |
| [Hardware targets](docs/hardware/README.md) | 8-bit computing, Commodore, Atari, calculators, PlayStation homebrew, modern CPU/GPU architectures |
| [Numerics, memory and performance](docs/topics/README.md) | Reusable mathematical techniques, resource management, profiling and safety |
| [Tools](tools/README.md) | Existing tools, including ProofRunKit, and future ALVERIT-native tooling |

C and C++ are separate languages. Lua, JavaScript, C#, Java, and assembly are separate tracks for a reason. Select a documented standard, runtime, ABI, and target; do not move idioms between languages without checking its rules. The initial language focus is intentional; Python and Rust tracks are outside the present scope.

## How ALVERIT learns

1. Use the guidance during real development.
2. Record a transferable lesson when a code review, measurement, or failure exposes a better practice.
3. Generalize the lesson into original, concise reference material or an agent-readable tutorial.
4. Link to authoritative evidence; distinguish verified from proposed or untested guidance.
5. Review corrections and update the guidance when better evidence becomes available.

Performance means **measured performance**. Safety means explicit resource, bounds, lifetime, and failure contracts plus appropriate verification, not a blanket guarantee.

ProofRunKit is an existing independent public project, not bundled here: [Patrick-W-McMahon/ProofRunKit](https://github.com/Patrick-W-McMahon/ProofRunKit). ALVERIT documents when and how to use it without duplicating its implementation.

## Status

This is the initial, living foundation. The C and C++ tracks start with practical guidance; additional languages, architectures, tutorials, and tooling will be expanded and verified incrementally. Index entries identify their maturity. Do not mistake a roadmap for implemented capability or a written tutorial for a tested executable.

[Issues](https://github.com/Patrick-W-McMahon/ALVERIT/issues) · [Pull requests](https://github.com/Patrick-W-McMahon/ALVERIT/pulls) · [Discussions](https://github.com/Patrick-W-McMahon/ALVERIT/discussions)
