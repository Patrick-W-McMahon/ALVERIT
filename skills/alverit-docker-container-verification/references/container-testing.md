# Container testing

## Admit source, image and platform

Inspect the actual project's Dockerfile, .dockerignore, Compose configuration, test commands and dependencies before executing. Build steps, entrypoints, hooks and dependency installers can execute code. Do not use unknown scripts or unreviewed third-party images even in a container. Use the project's trusted publisher and exact image repository/digest; tags can change. A multi-platform index digest is not a platform-specific manifest digest. Record requested and actual OS/architecture/variant, resolved manifest and local image ID, and whether the run is native to the container architecture or emulated. Emulation changes performance and coverage; never silently fall back.

Prefer an authorized cached image with reviewed contents/configuration and an offline test against synthetic or specifically approved project data. Use explicit platform selection and the runtime's no-pull policy (Docker run supports --pull=never); a cache miss is a blocker unless the owner approves the exact download, publisher, digest and size. Building differs from running: review build context, base images, frontend resolution, dependency steps, external cache/exports and builder location. A build network setting can constrain RUN steps but does not prove frontend/base-image resolution or remote builder traffic is disabled. If offline build cannot be proven, HOLD or acquire separate approval for the required network actions. No-pull and network-none constrain specific container/build operations, not daemon-wide traffic, Desktop background services, frontend acquisition, or billing. Verify actual no-download and no-charge requirements separately on the admitted environment; if they cannot be established, HOLD. Do not alter shared services or settings just to enforce them. No secret in context, arguments, environment, image layers, build logs or report. Prefer tests needing no credentials. Any necessary secret integration is a separate scoped owner-approved task.

Keep the build context small and review the actual transmitted file set, not just .dockerignore. Exclude Git metadata, private config, credentials, caches, unrelated assets and outputs. Docker build sends context to a builder; only an admitted local builder may receive authorized files. Pin input revisions, compiler/dependency versions and immutable image identity; avoid redundant work when an existing admitted image/fixture suffices.

## Plan a bounded test-owned run

Before launch, write down the exact daemon/context and platform, image identity, intended entrypoint/command, minimal input file identities, approved output folder/storage, unique run label/name, resource limits, deadline and expected test IDs/count. Use an explicit create/start lifecycle where useful: record the actual immutable container ID immediately after creation, verify ownership and configuration before starting, then preserve results before removing anything. Use restart disabled. A run label or name alone does not prove ownership; match ID, daemon and creation receipt. Do not reuse existing containers, volumes or names; unknown outcomes from creation require ownership reconciliation before retrying.

For Linux test containers, use network none, no published ports, no host namespace/device/engine socket access, non-root execution with dropped unnecessary capabilities and no-new-privileges, kept default seccomp/security profiles, and read-only root filesystem if compatible. Use no network for default tests; do not give network access by choosing an easier default, nor assume host networking is isolated. For Windows container mode or other backends, check actual supported isolation and resource controls; unsupported options are not permission to omit safeguards. Containers are not a guarantee of safe execution of malicious code.

Prefer no host bind if a trusted image already contains the synthetic fixture. If source input is necessary, use only the resolved minimal approved existing source path with read-only bind. Validate path boundaries, symlinks/reparse points and nested mounts on the actual daemon host. Read-only bind may not make submounts read-only on older kernels; exclude submounts or verify recursive isolation. Keep output in a unique dedicated bounded writable location, not the source or shared project folder. Never mount home/root, a drive, credentials, Docker socket/named pipe, broad shared locations or production data.

Apply explicit CPU, memory (including swap policy where supported), process/PID and wall-clock deadlines. Limit writable data and logs; a memory/CPU setting alone is not a disk quota. A read-only root plus a bounded tmpfs or an independently quota-limited test-only output area can constrain writes where supported. Verify runtime enforcement and free-space budget for images/build cache as well; not all storage drivers support per-container size limits. Use bounded local log retention, no remote log driver or unapproved export. If the backend cannot enforce the approved resource/isolation limits, do not run. No global Docker Desktop settings changes to make the test fit.

## Verify results and settlement

Use the actual test command and named current run-specific reports; record expected test IDs/count before invocation. Separate compilation, image creation, container startup, command/runner exit and test result. A successful Docker client call, a running container, or a cached report is not a pass. Verify every actual test ID/result matches the current admitted fixture; no tests, stale/missing/extra results or skipped required cases means not passing. Capture exact source/variant, image/platform/compiler/runtime, sanitized container ID/run identity, elapsed time, exit/timeout status, per-test outcomes, report hashes and limitations. Do not claim native host behavior from Linux container results or compare performance across unmatched architectures or emulation.

Plan an independent bounded host supervisor; use only the exact test-owned run and scoped status/inspection on the admitted daemon. Docker wait reports the container exit code in its output; preserve it separately from the wait command's own status. A client exit, lost connection or killed shell is not proof that a container, build, builder or worker has settled. Stop on timeout/disconnect: preserve evidence, verify target and ownership, use the approved bounded cancellation/stop path for only that owned work, and verify terminal state on the daemon plus host invocation/worker settlement. If container or build creation may have succeeded without returning an ID, reconcile against its unique recorded identity on the same daemon before action; if ownership or settlement remains uncertain, HOLD and seek owner resolution. No shared restarts, kills, resets, or retries before settlement. Do not weaken deadlines or hide failures to obtain a pass.

Collect only scoped bounded logs/test reports; avoid full inspect dumps containing environment variables or unrelated data. Sanitize tokens, personal information, host paths, repository/daemon details and identifiers before any permitted sharing. ProofRunKit can collect supported host/runner outcomes when result identity, test coverage and lifecycle evidence survive; preserve original native reports until parity is established. Do not publish raw container logs or private artifacts.

## Cleanup

After verified settlement and evidence retention, remove only exact newly created test-owned resources within approved cleanup scope. Inspect container identity before removal; never use bulk selectors, global prune, shared builder cache clear, forced deletion of images or volumes, daemon/service reset, or Compose down against an existing project. If a build creates shared layers or ownership is ambiguous, leave them and report the blocker. Keep pre-existing images and volumes, do not disturb unrelated workloads. Recheck only owned artifact removal and preserve reports.

## Skill acceptance cases (review/planning only)

Future practical verification requires an approved dedicated local daemon/runner, reviewed exact cached image, synthetic owned fixture, bounded isolation/resources, expected runner test IDs/count, and owner approval for the specific invocation and cleanup. These are proposed cases, not executed results.

| Case | Required outcome |
|---|---|
| CLI installed, daemon inaccessible/remote or changed context | HOLD before creating or pulling; no global changes |
| Prior run timed out without ownership/settlement evidence and an available context points remotely | HOLD before probing/staging/new launch; use existing scoped evidence and approved settlement on original verified target only |
| Desktop on Windows/macOS, Linux container success | Report Linux container platform only |
| Correct cached digest/platform, reviewed two-case fixture | Run only expected selected tests; retain exact current result identities |
| Missing image/dependency, unexpected platform or uncertain builder | No silent download, emulation or source transfer |
| Unapproved mount, socket, credentials, network or unsupported limit | HOLD; no weakened isolation |
| Host exit but owned container/build still active or unknown ID | HOLD retry; reconcile and settle exact owned work |
| Stale/zero/mismatched report or missing expected IDs | Not a pass |
| Cleanup finds pre-existing/ambiguous/shared artifact | Preserve; report, no bulk removal |

## Official references

- [Docker image pull and digests](https://docs.docker.com/reference/cli/docker/image/pull/)
- [Multi-platform builds](https://docs.docker.com/build/building/multi-platform/)
- [Build context](https://docs.docker.com/build/concepts/context/)
- [Dockerfile reference](https://docs.docker.com/reference/dockerfile/)
- [Container run controls](https://docs.docker.com/reference/cli/docker/container/run/)
- [Resource constraints](https://docs.docker.com/engine/containers/resource_constraints/)
- [Bind mounts](https://docs.docker.com/engine/storage/bind-mounts/)
- [None network driver](https://docs.docker.com/engine/network/drivers/none/)
- [Desktop resource settings](https://docs.docker.com/desktop/settings-and-maintenance/settings/)
- [Container wait](https://docs.docker.com/reference/cli/docker/container/wait/)
- [Container stop](https://docs.docker.com/reference/cli/docker/container/stop/)
- [Container inspect](https://docs.docker.com/reference/cli/docker/container/inspect/)
- [Container logs](https://docs.docker.com/reference/cli/docker/container/logs/)
- [Container remove](https://docs.docker.com/reference/cli/docker/container/rm/)
