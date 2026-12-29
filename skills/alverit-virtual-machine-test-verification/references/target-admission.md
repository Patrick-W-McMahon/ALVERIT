# VM target admission and lifecycle

This reference supplements the skill; use only the relevant tool section. The following are documentation-backed inspection examples, not a script to execute wholesale or proof of a live test.

## Select the actual host and guest

| Host and installed tooling | What to establish | Official documentation |
|---|---|---|
| Supported Windows host, Hyper-V | Host edition and hardware support; installed Hyper-V tools; one local VM ID and state. A supported local Hyper-V PowerShell query is `Get-VM -Id <approved-VM-GUID>` once admitted. No assumptions about Windows Home or nested virtualization. | [Requirements](https://learn.microsoft.com/en-us/windows-server/virtualization/hyper-v/host-hardware-requirements), [PowerShell](https://learn.microsoft.com/en-us/windows-server/virtualization/hyper-v/powershell) |
| Linux host, QEMU/KVM with libvirt | Exact local connection URI and manager scope; session and system connections are different. After admitting precisely that URI and UUID, a narrow query can use `virsh --readonly -c <approved-local-URI> dominfo <approved-UUID>`. A read-only connection may still activate a service; don't connect until admitted. Check guest architecture and actual accelerator rather than inferring KVM from installed QEMU. | [Connection URIs](https://www.libvirt.org/uri.html), [virsh](https://www.libvirt.org/manpages/virsh.html), [QEMU system emulation](https://www.qemu.org/docs/master/system/introduction.html) |
| macOS host, Apple Virtualization framework or an existing supported manager | Verify host architecture, host OS and tool compatibility, configured guest CPU/RAM, image architecture, guest type, and stable manager VM identifier. This framework is an API, not a universal CLI or VM inventory. macOS guests require supported Apple hardware and approved Apple media; review the applicable software license. Linux images normally match host architecture. If translated binaries are in use, report translation separately from the guest architecture; it is not an x86 guest. | [Virtualization framework](https://developer.apple.com/documentation/virtualization), [Linux guest](https://developer.apple.com/documentation/virtualization/running-linux-in-a-virtual-machine), [macOS guest installation](https://developer.apple.com/documentation/virtualization/installing-macos-on-a-virtual-machine) |
| Existing Oracle VirtualBox on a supported host | Verify installed version and host/guest CPU support in matching documentation. After admission, `VBoxManage showvminfo <approved-UUID>` reads the selected VM configuration. Redact private paths and device details in logs. | [VBoxManage](https://docs.oracle.com/en/virtualization/virtualbox/7.2/user/vboxmanage.html) |

Other already installed VM managers may be appropriate: use their official version-matched local inspection and lifecycle documentation, with an explicit manager endpoint and VM identifier. Do not silently substitute another backend or migrate a VM. A local client may target a remote manager, and separate accounts can see different VMs.

## Admission record, before starting or staging

- Target: intended local host and manager/version/endpoint; exact VM ID, owner, original state, guest image or approved baseline/snapshot ID, architecture, virtualization vs emulation. Do not enumerate unrelated disks, domains or secrets.
- Approval: any new guest/clone, image download, elevated setup, boot/shutdown, source ingress/egress, resource allocation, configuration modification, or deletion needs authorized scope. Show owner-only prompts; don't put secrets into command flags, logs, or receipts.
- Provenance: prefer official vendor/distro media and installed pinned tools; record image hash and applicable verified signature when available, dependency manifest, source hash, project-approved test scripts/expected IDs. Booting is not validation of image integrity. If a required image/tool is absent, report the proposed source, size, license and impact before obtaining it.
- Isolation: use a unique test-owned folder/disk with restrictive access, minimal fresh input and output. Disable unneeded integration and networking in the *approved test VM* only when authorized; if a project genuinely needs a service, establish separately approved bounded access. No host drive passthrough, shared credentials, automatic clipboard, or public source upload. Record the actual configuration, not desired settings alone.
- Budget: explicitly reserve host memory/CPU/disk for the owner and current workloads; account for dynamic disk and checkpoint growth, and use a fixed test deadline and report/log cap. A VM's allocated RAM or virtual disk maximum is not a bound on all host-side manager memory or backing-store use. Do not auto-expand, overcommit, or adjust BIOS/security settings.

## Evidence and settlement

Minimum evidence per run:

| Field | Required value |
|---|---|
| Identity | Stable guest and host/manager identifiers (sanitized), actual guest version/architecture, virtualization or emulation/translation, original and final VM state |
| Inputs | Exact source and dependency hashes/version; compiler/runtime version and actual target; image/baseline pin; configuration and command arguments without credentials |
| Results | Fresh output location; expected vs actual test IDs, pass/fail/skip counts; per-test evidence, build/test/host command exits, artifacts and hashes; no unexpected tests or silently skipped cases |
| Lifecycle | Launch and completion/deadline; guest process identity/settlement; host invocation state; VM state query; cleanup authorized and verified or retained artifacts |
| Status | PASS only for the exact verified scope; FAIL for a proven test failure; HOLD for unavailable prerequisites, timeout, ambiguous ownership/state, missing/zero/stale result or mismatch |

A host timeout or lost guest connection does not establish that guest descendants, an installer or manager jobs stopped. Use an existing reviewed guest supervisor and the manager's exact-ID state/lifecycle interface to establish completion. Do not use broad process-name kills, forced host power-down, global manager reset or unrelated VM stop. For a failed or timed-out guest operation, preserve partial evidence; if scoped settlement remains unverified, HOLD rather than restart or retry.

A VM checkpoint is not an independent backup. For example, [Hyper-V checkpoints](https://learn.microsoft.com/en-us/virtualization/hyper-v-on-windows/user-guide/checkpoints) distinguish saved-state and data-consistent modes. Treat a clone/checkpoint, chain of backing disks, restore or removal as a separate authorized operation; verify ownership, dependencies and tested guest state. Prefer graceful guest shutdown of an approved newly started disposable guest after settlement. Do not stop a pre-existing running VM, revert a shared disk, or erase old snapshots to save space. Report unremoved test-owned artifacts instead of broad cleanup.

## Evidence examples (illustrative only)

- An x86-64 Linux guest on a Windows host passes six selected CTest cases: label it Linux guest x86-64, not Windows-native.
- A Linux ARM64 guest runs a translated x86-64 executable: record guest ARM64 and executable x86-64 translation; do not claim hardware-native x86 execution.
- A macOS guest builds but results are missing after disconnect: HOLD, retain private partial evidence and no automatic retry.
- No GPU feature or physical peripheral test was performed: explicitly list those as unverified rather than imply support.

Maturity: documentation/source-only draft, no Hyper-V, libvirt, VirtualBox or macOS guest test executed by this contribution.
