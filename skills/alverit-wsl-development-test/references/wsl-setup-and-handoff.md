# WSL setup and interactive handoff

Read only for first-time setup or an authorized interactive privilege prompt. These procedures are illustrative, not executed.

## First-time setup

1. Apply the skill's unresolved-run/ownership HOLD before any probe. Inspect the actual Windows version/build, WSL availability, installed distro names and state. Distinguish absent WSL, an installed WSL without the requested distro, incomplete first-run account creation, and a pending restart. Preserve other distros/settings. Do not infer permission to change a host-level feature from a project test request.
2. Check [Microsoft's installation prerequisites](https://learn.microsoft.com/en-us/windows/wsl/install). The documented simple install flow requires Windows 10 version 2004 (build 19041) or later, or Windows 11; older hosts need separate guidance. Confirm required WSL/virtualization support and applicable administrator authority. If network use is authorized, `wsl.exe --list --online` enumerates available distro names. Confirm the distro with the user when unclear.
3. Explain the exact proposed host changes and possible restart before obtaining specific consent. The official administrator-terminal command `wsl.exe --install -d <DistributionName>` is an example for the approved named distro, not an automatic action. Check [supported options](https://learn.microsoft.com/en-us/windows/wsl/basic-commands); when supported, `--no-launch` separates installation from first-run interaction. Do not auto-update, change defaults/versions, enable unrelated features, unregister, or reboot. If a restart is required, report it and wait for separate consent; do not continue as if setup is complete.
4. For authorized first launch, use a visible terminal for the named distro, let the user create their own ordinary Linux username/password locally, and explain that password characters may be invisible. This Linux account is specific to the distro, distinct from Windows credentials. Do not choose or collect the password, substitute root, reset credentials, or modify another distro. After first-run completion, verify the installed distro/state, non-root effective UID and first-run readiness via the [environment notes](wsl-test-evidence.md). Setup success is not application build/test proof.

## Visible interactive handoff

- Only for an explicitly authorized operation: state its exact purpose, named distro, user context and expected prompt. An interactive administrator terminal is distinct from ordinary non-root Linux development.
- Before asking the user to type a password or approve an elevation prompt, confirm a visible, usable terminal (or system-owned elevation dialog) is actually on their screen, focused or accessible to them, displaying the intended prompt. A background process, hidden programmatic console or inaccessible remote window does not qualify. Pause any automation that can observe or interfere with entry.
- Ask the user to enter their own password privately at that prompt, not into chat. Do not watch, capture, record, echo, store, forward or automate credentials; do not request a screenshot while they enter them. Explain normal invisible password typing. Allow the user to decline.
- If visibility cannot be verified, stop and offer the exact authorized command for the user to execute in their own visible terminal; no hidden prompt, piped password, privilege bypass, or global setting changes. Noninteractive background runs should not solicit credentials; a privilege requirement blocks until a separate authorized handoff.
- After the user confirms entry or cancellation, verify actual command completion/status and scoped outcome through read-only checks, not their entry alone. Preserve process/settlement evidence, avoid retry on unknown ownership, and report cancelled, pending restart, failed or complete accurately. For example, verify package state after an authorized package operation, not just a successful password entry.

Illustrative checks:

| Case | Expected decision |
|---|---|
| WSL absent, no install consent | Provide official prerequisites and plan; no host changes. |
| WSL present, requested distro absent | Explain scoped named install; no default change or unrelated distro mutation. |
| Install requests restart | Pending restart; no automatic reboot or test claim. |
| First-run user setup needed | Visible authorized handoff; user creates non-root account privately. |
| Sudo prompt in hidden console | Do not request password; use visible handoff or user-run alternative. |
| User cancels or command outcome unknown | Report blocked/cancelled or unknown; verify settlement, no automatic retry. |

Sources: [Microsoft WSL installation](https://learn.microsoft.com/en-us/windows/wsl/install), [development environment and Linux user setup](https://learn.microsoft.com/en-us/windows/wsl/setup/environment), [WSL commands](https://learn.microsoft.com/en-us/windows/wsl/basic-commands).
