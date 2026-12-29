---
name: alverit-wsl-development-test
description: 'Windows hosts only: guide first-time Windows Subsystem for Linux (WSL) setup and verify software builds/tests in a selected WSL distribution. Do not use for native Linux/macOS testing or unrelated administration.'
---

# Develop and verify software in WSL

**Host gate:** Confirm the host is Windows; if unknown, inspect or ask. For native Linux/macOS, use native project tools; do not apply this skill or install WSL.

Respect project language, build system, dependency pins and acceptance criteria. This skill grants no installation, elevation, security/system changes, transfer, untrusted execution or publication permission.

**Stop first:** If an earlier timeout, process ownership or settlement is unresolved, hold before probing or starting a distribution, staging, or launching more work. Resume only after an approved supervisor establishes scoped ownership and settlement.

## 1. Identify the execution environment

- Inspect installed distro names, state and WSL version. Select the requested distro explicitly; clarify ambiguity. If absent or unconfigured, read [setup and handoff](references/wsl-setup-and-handoff.md); do not install or start without authorization.
- Confirm Linux user (non-root), distro release, architecture, working directory, and Linux tool paths/versions; inherited Windows executables are not Linux tools.
- Read [environment and evidence notes](references/wsl-test-evidence.md) only when command syntax, dependency permissions, staging or receipt details are needed.

## 2. Establish an authorized, reproducible test scope

- Identify the exact source commit or patch, changed files, toolchain, build flags, expected test identities and acceptance criteria. Inspect build scripts and dependency acquisition behavior before execution.
- Check dependencies without installing. Missing/incompatible requirements block; report the smallest remedy, and explain optional skips. Privileged changes require separate authorization. Before requesting password entry, follow [visible terminal handoff](references/wsl-setup-and-handoff.md#visible-interactive-handoff); never request input into a hidden console.
- Prefer an approved Linux-native workspace. For mounted Windows source, preserve the original; stage minimally only when authorized. Verify source identity, allowed files, free space, case, permissions and line endings. Exclude secrets, profiles and unrelated data; never bypass protections.

## 3. Build, test and settle

- Use configured targets/tests and separate fresh build/results by OS, architecture and configuration. Record exact commands, working directory and relevant non-secret environment.
- Use an approved, bounded process supervisor; define deadlines, output limits and ownership before launching. Require confirmed settlement of the started process and its owned descendants, including output readers. Host-side `wsl.exe` exit/timeout does not prove Linux settlement. No broad termination, global WSL changes or unrelated process cleanup; HOLD if scope or settlement is uncertain.
- Retain existing test coverage. Consider [ProofRunKit](../../tools/proofrunkit.md) if already available and approved, with its version and actual supported report mode pinned. Otherwise use the project's trusted native runner. Do not replace a failed or timed-out test with a fallback merely to obtain success.

## 4. Verify and report

- Require a fresh private receipt with run ID, exact distro/scope, source hash/manifest, exact test IDs/status, actual exit status, optional skip reasons, supervisor and owner identities, and settlement verdict/reason. Missing, stale, duplicate or incomplete evidence is not a pass.
- Preserve failure output and artifact identities. Distinguish source-only review, executed WSL results, blocked prerequisites and unresolved settlement. Report the actual distro/WSL version, architecture, toolchain and configuration; a WSL run is not native Windows or universal Linux proof. Successful package maintenance is not application verification.
- Remove only authorized temporary data after preserving evidence and confirming the run is settled. Do not overwrite a live checkout, uninstall shared tools, or discard failed reports to save space.

See [the contribution standard](../../docs/workflow/contribution-standard.md) for evidence quality and [C/C++ evidence-first review](../alverit-c-cpp-evidence-first-review/SKILL.md) for native code review. Examples are illustrative, not executed verification.
