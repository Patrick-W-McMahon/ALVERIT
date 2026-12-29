# Setup and target admission

## Choose the supported runtime

| Actual host | Suitable documented local runtime | Evidence boundary |
|---|---|---|
| Windows | Docker Desktop, supported Windows edition/architecture; approved WSL 2 or Hyper-V backend as applicable | Linux containers use a Linux kernel in a VM. Windows container mode is separate, subject to version and edition compatibility. |
| Linux | Docker Engine for supported distribution/architecture, including headless servers; Docker Desktop only for supported desktop hosts with virtualization/KVM | Engine Linux containers share the host kernel; Desktop uses a VM and separate context. |
| macOS | Docker Desktop installer matching Apple silicon or Intel and supported macOS version | Linux containers use a Linux VM. A Linux ARM64 image is not native macOS ARM64 software. |

Check the official installation page for the actual platform/version rather than hardcode version or hardware requirements. Prefer an existing approved install. Installed executable metadata is not proof of a running daemon or successful test. Docker Desktop and Engine can coexist on Linux, with distinct images/containers and potential port conflicts; do not stop one or switch global context to make another work. Use a local test environment with sufficient approved resources; do not enable nested virtualization or unsupported emulation as a workaround.

Confirm whether the requested commercial/organizational use fits current Docker Desktop license terms; the owner accepts them, including any subscription or fee. Docker Engine has its own open-source license and supported package installation routes. Check official distribution repository/installer authenticity and instructions. Do not run an unsolicited install script, download a convenience script into a shell, alter repositories, remove conflicting packages or install dependencies without specific authorization.

For Windows verify supported virtualization and WSL/backend prerequisites; macOS verify architecture and documented installer permissions; Linux verify distribution/packages, KVM/Desktop prerequisites or Engine rootless suitability. Docker group membership can grant host-root-equivalent access: do not add users/groups, change the socket owner/mode, expose the daemon endpoint, or elevate to bypass access failures. An approved administrator may choose documented setup separately. Prefer an already configured, supported least-privilege or rootless environment when appropriate; verify actual restrictions, since rootless resource limits depend on host configuration. Do not start services, change system startup, upgrade Docker, or reboot without approval.

## Usable owner interaction

When installation, terms, UAC/sudo, license or registry authentication is required, stop before the step unless approved. Use official visible installer/desktop/browser or a documented interactive terminal that the owner can actually access, allowing them to enter credentials privately. Do not turn a hidden/non-interactive prompt into an unattended password request, capture screenshots of secrets, ask for passwords/device codes in chat, scrape credential stores, pass secrets via arguments or environment, or log authentication details. Docker Hub's default interactive CLI flow can open a browser; use the approved provider's supported flow. Verify only the resulting status, not stored secret values. If the owner cannot interact, report the blocker.

## Bind every operation to the exact target

Before staging or contacting a daemon, check existing scoped evidence for unresolved previous timeout, ownership or host/daemon settlement. If unresolved, HOLD; only an explicitly approved settlement action on the original verified target may proceed.

Identify the actual attached computer, shell OS and CPU architecture. Inspect only relevant installation and local context metadata without contacting the daemon. Determine locality and the intended effective context/endpoint and builder from approved non-contact metadata first: the selected context can differ from the default and environment/command options can override it (including DOCKER_HOST, DOCKER_CONTEXT, DOCKER_CONFIG and buildx builder selection). Never dump configuration files, environment variables, credentials or full context inventory into evidence. Check only necessary nonsecret metadata through scoped tools. Do not change persistent context or globals.

Do not contact an unknown target to determine whether it is safe: Docker version (server portion), info and builder inspection can contact a daemon or builder. Never bootstrap a builder during preflight. Only after locality, effective selection and explicit approval for that exact target are established, use explicit context selection and verify actual client/server versions, container OS/architecture and builder identity. Treat a remote endpoint, changed context or ambiguous daemon identity as HOLD unless separately authorized. A remote builder may receive local build context; a bind mount refers to the daemon host, not necessarily the CLI host. Docker Desktop provides its own host-file sharing behavior. Never use a remote context/build cache or send private source outside the approved local environment without explicit authorization.

Keep the same admitted endpoint and explicit selection for every create, inspect, wait and cleanup operation; revalidate after reconnect or failure before any mutation. No broad container/image/network inventory is required for ordinary scoped test work. Report environment type and platform, not private hostnames/endpoints.

## Official references

- [Docker Desktop on Windows](https://docs.docker.com/desktop/setup/install/windows-install/)
- [Docker Desktop on macOS](https://docs.docker.com/desktop/setup/install/mac-install/)
- [Docker Desktop on Linux](https://docs.docker.com/desktop/setup/install/linux/)
- [Docker Engine supported installation](https://docs.docker.com/engine/install/)
- [Docker Desktop license](https://docs.docker.com/subscription-billing/desktop-license/)
- [Engine Linux post-installation and group warning](https://docs.docker.com/engine/install/linux-postinstall/)
- [Rootless mode](https://docs.docker.com/engine/security/rootless/)
- [Docker login](https://docs.docker.com/reference/cli/docker/login/)
- [Docker contexts](https://docs.docker.com/engine/manage-resources/contexts/)
- [Docker version](https://docs.docker.com/reference/cli/docker/version/)
- [Docker CLI configuration/overrides](https://docs.docker.com/reference/cli/docker/)
