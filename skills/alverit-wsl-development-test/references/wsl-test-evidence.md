# WSL environment and evidence notes

Read this reference when selecting the distribution, reviewing the test workspace or deciding whether native evidence is complete. Examples show syntax only; they were not executed. Replace placeholders with individually validated values, using the host shell's argument quoting. Follow applicable local authorization.

## Inspect the environment

Before probing or starting a distribution, check previous run state. If timeout, ownership or settlement is unresolved, stop before any new probe, staging or launch. Require an approved supervisor to establish scoped ownership and settlement; do not infer safety from a missing host process.

From PowerShell, `wsl.exe --list --verbose` lists installed distributions with their state and WSL 1/2 version. `wsl.exe --status` and (where supported) `wsl.exe --version` describe WSL itself. These are distinct from the Ubuntu release. An unsupported option is not permission to update WSL.

Launch only the intended, authorized distribution. Example inspection commands (each checks a distinct fact):

```text
wsl.exe -d '<registered distro>' --exec id -un
wsl.exe -d '<registered distro>' --exec id -u
wsl.exe -d '<registered distro>' --exec cat /etc/os-release
wsl.exe -d '<registered distro>' --exec uname -m
wsl.exe -d '<registered distro>' --exec pwd
```

Omit `--user` to inspect the registered default; check UID is not 0 before ordinary builds. If a requested non-root user differs, explicitly verify it exists; do not alter the default user or use root as a workaround. A stopped distribution may start when a Linux command is invoked. Capture the host exit status immediately (PowerShell `$LASTEXITCODE`); a status check is not the whole test receipt. Supported commands vary by installed WSL release; inspect local help and [Microsoft's command reference](https://learn.microsoft.com/en-us/windows/wsl/basic-commands).

## Dependencies and permissions

Inspect only project-required tools: `command -v <tool>`, trusted tool versions (for example GCC/Clang, CMake, a language runtime or a sanitizer), architecture and resolved program type. CMake is not itself a compiler. On Ubuntu, `dpkg-query` and `apt-cache policy` can inspect installed/available metadata without requesting a system upgrade.

Prefer official Ubuntu-managed packages when a separately authorized install is actually required. `apt update` refreshes package metadata and uses network and privilege; `apt upgrade` changes installed packages; `apt install` adds requested packages (and may change dependencies); a release upgrade changes the distribution; `wsl --update` updates WSL itself. None is implied by a build/test request. An authorized Ubuntu package update can be verified on its own with the actual exit status and package evidence, but does not establish application build or test capability. Review necessary package names and dependency plan first; no forced unattended flags, unknown PPA, pipe-to-shell installation, password collection, root-user substitution or insecure authentication changes. For an authorized prompt, follow [visible interactive handoff](wsl-setup-and-handoff.md#visible-interactive-handoff); no password collection or logging.

See [Microsoft's WSL development environment guide](https://learn.microsoft.com/en-us/windows/wsl/setup/environment), [Canonical's Ubuntu package management guide](https://ubuntu.com/server/docs/how-to/software/package-management/) and [Ubuntu on WSL](https://ubuntu.com/wsl/docs/latest/).

## Filesystem and staging

Linux-native builds generally benefit from source/build directories inside the distribution's Linux filesystem, not an active Windows checkout on a mounted drive. A mounted path like `/mnt/c/...` may have different case-sensitivity, permission bits, symlink and filesystem performance semantics. WSL permissions on NTFS are constrained by Windows permissions; chmod is not a means to override them. Prefer the supported `\\wsl$` interface when accessing Linux files from Windows; never edit a distro's backing storage manually. Inspect the authorized source set and exact commit/hash, preserve symlinks and executable bits where relevant, avoid CRLF/symlink/case collisions and do not mix Windows-generated CMake caches or binaries with Linux builds. Use narrowly scoped staging, preserve one authoritative checkout, and independently verify copied bytes/metadata before running tests.

See [Microsoft filesystem guidance](https://learn.microsoft.com/en-us/windows/wsl/filesystems) and [file permissions](https://learn.microsoft.com/en-us/windows/wsl/file-permissions).

## Test receipt and acceptance

Use a private receipt (omit personal paths, names and sensitive identifiers from public summaries):

- Before: unique run ID; exact registered distro, distro release/WSL version, non-root user context and authorized source/workspace scope; source SHA or manifest; architecture, toolchain/configuration, commands, intended test IDs, fresh result directory, deadline and output bounds.
- At launch: owner PID and start identity plus owned process group/supervisor identity (record actual mechanism, not guessed IDs). If identity or supervision is unavailable, launch is blocked. During: capture raw status/output and machine-readable per-test results with the existing trusted runner.
- After: exact test IDs and individual status/assertions, exit status, explicit skip reasons, fresh report/artifact hashes, settlement verdict and reason/evidence for owned processes and output readers, cleanup disposition. A missing or unknown identity/settlement is a HOLD, not a pass. A host launcher exit alone does not prove Linux settlement. Preserve evidence before removing authorized temporary files; no retry or broad shutdown when uncertain.

Illustrative acceptance scenarios, not executions:

| Case | Expected decision/evidence |
|---|---|
| Previous run timed out; owner/settlement unknown | HOLD before any distro probe/start, staging or launch; require approved supervisor settlement evidence. |
| Multiple distros or requested nondefault distro | If ambiguous, clarify; otherwise explicitly select and verify the requested distro, never assume the default. |
| Requested distro absent or first-run user/setup incomplete | Blocked; no implicit install, default change or root bypass. |
| Required Linux compiler absent or Windows-only binary found | Blocked prerequisite; no compile/test claim or substitute toolchain. |
| Optional sanitizer/tool unavailable | Explicit skip with reason; ordinary tested scope remains distinct. |
| Authorized package operation requires sudo password | Pause until usable visible terminal handoff is verified; user enters privately. No password collection or root substitution. |
| Source manifest mismatch, case collision or mixed platform cache | Refuse build; preserve source and prior evidence, correct only authorized staging. |
| Native test exits nonzero or required case fails/skips | Fail with raw status and exact case evidence; no fallback success. |
| Timeout or descendant settlement unproven | Timeout/HOLD; preserve logs, only owned scoped cleanup, no further launch until settled. |
| Required exact cases pass and owned process tree settles | Scoped WSL-native result only, not Windows/macOS or general performance claim. |
| Cleanup request targets files outside verified run root | Refuse that cleanup; retain evidence and unrelated data. |

## Limited validation evidence

A separately supervised synthetic C/C++ workflow was independently checked on Ubuntu 22.04 under WSL 2 with a non-root user, GCC/G++ 11.4 and CMake 3.22.1. Configuration/build and a positive CTest case passed; an intentional negative case returned the expected exit status 7. All four normal phases had confirmed owned-process settlement. This confirms only that scoped workflow, not installation or setup, timeout stress, project verification, native Windows compatibility, or automated skill routing. The illustrative cases above were not executed as a suite; no performance or general host capability claim.

Documentation reviewed against official Microsoft/Canonical pages.
