# Diagnose security-product interruptions during builds and tests

Applies to authorized developer build and test workflows on hosts, guests, and containers.

A successful compile does not prove that its executable started. Endpoint protection, ordinary OS delays, missing dependencies and process-launch failures may all affect developer workflows. Security-product involvement must be established from evidence; a detection alone proves neither malware nor a false positive.

## Preflight before launching

- For vetted, authorized source, establish the host/guest environment, expected test, artifact identity and approved process supervisor. If a previous timeout or process ownership/settlement remains unresolved, HOLD before any new launch.
- Check only necessary, authorized read-only security-product presence, health and relevant history; do not inventory unrelated applications or inspect sensitive logs. Identify which protections apply to the host, guest or container. Record unavailable evidence explicitly.
- Set a bounded startup allowance separately from test runtime, within one total supervision deadline and resource budget, including bounded cleanup. Base the allowance on legitimate measured environment behavior, not on guessing when a security product will approve a file. An anecdotal Windows development observation was a roughly 50–60-second delay before a newly built vetted executable became available; this is not a universal Norton behavior or a recommended default. Do not assume scans caused an observed delay without corroboration.
- Define how the supervisor records launch request, process creation/start identity, actual startup, test runtime and final exit/settlement. Do not duplicate launch requests, extend deadlines automatically after failure or wait in an attempt to defeat an alert. A policy alert or quarantine stops affected execution.

## Classify observed outcomes

| Observation | Decision |
|---|---|
| Compiler or linker error with no correlated alert | Diagnose the build error; record the actual stage and output. |
| Launch delayed, eventually starts within the approved allowance | Record exact timestamps and test result; no security-product attribution without corroboration. |
| Launch/start timeout or unknown owned process settlement | HOLD; preserve evidence and establish scope/settlement before further launch. |
| Signature, notarization or reputation warning | Keep blocked; verify provenance and signing status, distinct from malware detection. |
| Security product reports detection or quarantine | Stop affected execution, preserve alert, leave isolated material intact and refer to security owner. |
| Firewall event or denied connection | Check authorized intended target and relevant evidence; no rule changes or alternative bypass paths. |

### Illustrative timelines (not executed)

- **Delayed but successful launch:** request at 0 s; process begins at 55 s inside a preapproved environment-specific bound; test finishes at 58 s with expected test identity/status and confirmed owned process/output-reader settlement. Record startup latency separately. Unless a matching product event establishes cause, the delay is unexplained.
- **Detection:** the product reports quarantine at 20 s. Stop affected execution; await authorized resolution even if time remains in the startup allowance.
- **Unknown timeout:** the startup bound expires without confirmed start/ownership. Do not infer the executable is being scanned or will be approved. Preserve logs and HOLD until settlement is established; no automatic retry or revised deadline.

Times above illustrate phase separation; they are not recommended thresholds.

## Preserve a bounded private receipt

Record run ID, exact source hash/manifest, artifact hash if already available outside quarantine, expected test identity, build stage, commands, timestamp/time zone, host/guest and toolchain configuration, launch request and process creation/start identity, test duration, actual exit/output, supervisor/owned process identity, deadlines and settlement evidence. Record relevant security-product event category, action, timestamp and correlation status only from authorized read-only evidence. For a network test, record the intended approved endpoint, direction, protocol and environment, not unrelated traffic. Do not read quarantined bytes to hash them, collect credentials, or copy private logs unnecessarily.

## Consult official product evidence

- Windows: [Norton Security History](https://support.norton.com/sp/en/ca/home/current/solutions/v20240108181911461) and [Microsoft Protection History](https://support.microsoft.com/en-us/windows/security/windows-security/protection-history-in-the-windows-security-app) show recorded security events/actions; [Windows firewall guidance](https://support.microsoft.com/en-gb/windows/security/windows-security/firewall-and-network-protection-in-the-windows-security-app?nochrome=true) describes firewall monitoring separately. Norton documents that its current Security History does not support export; do not circumvent this.
- macOS: [Apple app security](https://support.apple.com/en-us/102445) describes signature/notarization and harmful-content warnings; keep blocked files blocked.
- Linux: use the actual configured vendor's official status/history guidance when authorized. [Ubuntu firewall overview](https://documentation.ubuntu.com/security/security-features/network/firewall/) describes its platform's Netfilter/UFW context, not every Linux distribution.

Distinguish host and VM/WSL/container controls. An alternate execution environment is not a way around a host restriction.

## Resolve without weakening protections

Independently review pinned source, dependencies/build inputs and authorized previously verified benign artifacts or trusted published digests. Compare digests only when outputs are expected to be byte-identical; identity alone is not safety proof. Do not restore or execute quarantined files, rename/repackage/rebuild to evade detection, disable protection, change exclusions, alter firewall/permissions/network settings, or automate credentials or uploads.

If a false-positive hypothesis remains, route minimal evidence to the user or authorized IT/security vendor separately; don't submit files or contact external services automatically. Preserve default protection and quarantine. After authorized resolution, fresh ordinary tests under intact safeguards and confirmed settlement are required. Never recast a prior blocked or failed run as a pass.

These examples are illustrative, not native tests or product-performance measurements.
