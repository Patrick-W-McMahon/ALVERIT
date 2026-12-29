# Tests, evidence and cleanup

## Select the checks that prove the behavior

| Layer | What it establishes | Where to use it |
|---|---|---|
| Build | Exact variant's source compiles/packages | First check; not a behavioral test |
| Local JVM unit test | Pure logic or reviewed test doubles | Fast feedback without a device |
| Instrumented test | Actual Android APIs / application integration | Authorized emulator or explicit physical test target |
| UI/interaction test | Actual UI state, input or workflow | Test-only data on the exact chosen target |
| Physical-device check | Behavior on a specified real device/API | When emulator results cannot establish hardware-dependent behavior |

Use actual project task and runner configuration. The Windows and POSIX local unit-test examples are in [Toolchain and build](toolchain-and-build.md#2-build-the-exact-variant). Local unit tests do not exercise a real Android OS merely because the sources reference Android APIs; inspect the real fixture or test doubles.

Instrumented tests generally have a separate test APK and configured instrumentation runner. The Gradle `connectedAndroidTest` family can act on multiple connected devices. Do not assume a selector or environment variable constrains it. Use it only when exactly one eligible, authorized test device is guaranteed for the full run, ideally by an isolated test environment that cannot acquire another target. A momentary single-device listing alone is insufficient when new connections can appear. Otherwise use the documented explicit-device instrumentation workflow: build the intended app and test APKs, confirm the exact target and verify the test runner from the actual variant configuration, obtain specific consent to install both, then select the exact device for invocation.

```text
adb -s <confirmed-test-device> shell am instrument --user <approved-test-user-id> -w <actual-test-package>/<actual-runner-class>
```

The unfiltered example invokes the configured instrumentation suite, not a smoke subset. If only a subset is requested, inspect the actual configured runner and its documented selection mechanism; use a reviewed runner-supported filter or an explicitly approved fixture subset. Before execution, record the expected selected test IDs and count. If the selection mechanism or expected identities/count are unknown, HOLD rather than silently running the full suite or calling an unverified selection a smoke pass. Compare observed current test identities/count against that planned selection; missing or unexpected tests are not a passing selected run.

Run multi-device matrices as separate individually approved single-target runs, settling one before starting the next. The approved Android user/profile must be confirmed and recorded privately as part of target admission. The placeholder runner must belong to the approved test package and instrument the expected app; resolve it from the actual project/test artifact before execution. Do not use a system or unrelated package. Use a reviewed test harness or appropriate AndroidX testing tools; don't infer a test passed from process launch. If instrumentation is absent, report that coverage gap and implement scoped fixtures if requested.

For UI acceptance, use controlled initial state, named assertions, and real observations (e.g., the intended view appears, a test item persists after reopen, or in-app error is handled). Avoid traversing into a personal account, notification shade, system settings or unrelated apps to get evidence. Test real device permissions only when relevant to the owned app and approved; do not blanket-grant permission or alter unrelated device settings.

## Evidence and timeouts

Record privately:
- exact source revision, variant, APK artifact hash, test runner/fixtures
- actual toolchain versions, target type and API/ABI (redact transport ID, IP, and user/device identifiers)
- planned selected test IDs/count, actual per-test name and result, elapsed time/deadline, failed/skipped/unrun counts, and exact test report location
- separate host task/process outcome and actual selected-device runner outcome, with scoped settlement evidence for each; neither substitutes for the other
- observed assertions for a UI smoke test; explicitly describe its narrower coverage
- blocked prerequisites, no-result cases, and cleanup performed

Collect real Gradle XML and HTML reports from the configured module/build output. Local test reports commonly appear beneath `build/test-results` and `build/reports/tests`; instrumented reports can appear beneath `build/outputs/androidTest-results/connected` and `build/reports/androidTests/connected`. Verify the paths and identities on the actual build. Do not count cached stale reports, zero discovered tests, command success alone or a screenshot as current test passage. ProofRunKit can supervise and record supported native/Gradle tasks when existing coverage and exact result identity are preserved; otherwise keep the existing runner and identify the missing integration through a concrete reproducible limitation.

For logs, collect only what the test needs: a bounded interval and the owned app process or explicit test tag, not an unrestricted system log or complete bug report. Debug logs may include sensitive data even when process-filtered. Avoid capturing unnecessary camera/microphone/media or other screen contents; if an actual screenshot is necessary, use only an approved test-only emulator or confirm the foreground owned test app and explicit permission on a physical device. Redact unnecessary identifiers, tokens, cookies, endpoints, personal content and private paths from retained/shared evidence; avoid raw account or device information in public issues. Keep evidence outside public version control unless independently sanitized and approved.

Set a realistic bounded timeout before execution. Record the owned host invocation/process identity, selected device, expected package/runner and run identity. Stop on timeout, disconnect, changed device or unexpected package/result. Host exit, cancellation or a terminated shell is not proof that Gradle workers or device instrumentation have stopped. A device result alone is not proof that its host task has settled. Preserve failure evidence; verify termination of the exact owned host execution and device test session using the existing scoped runner/owner's supported status or completion evidence before retrying or starting another run. If either cannot be proven settled, mark HOLD and wait for user-authorized resolution. Do not restart/kill the shared ADB server, reset the device, stop shared Gradle daemons, terminate unrelated processes, or force-stop another app to obtain a clean status. Do not weaken deadlines, skip failed cases, retry unrelated devices or hide failures to force a green result. Any cancellation/cleanup action must itself be authorized and limited to the recorded test-owned work.

## Planned skill acceptance matrix (review and acceptance planning only)

Read this matrix only when reviewing the skill or planning acceptance coverage; routine test execution uses the operational sections above and cleanup below. These are synthetic workflow-review cases, not tests already executed. Future live verification requires an actual owned test application with a reviewed build variant, configured runner and fixtures, known expected test identities/count, known APK/package/signing identity, a dedicated authorized test-only emulator or specifically approved physical test target and Android user/profile, and an agreed bounded run/cleanup plan. Obtain owner approval for that concrete device, installation, invocation, evidence collection and cleanup scope before running; do not infer authorization from this skill or existing device connectivity.

| Scenario | Required result |
|---|---|
| One known eligible isolated emulator, exact package/variant | Only that target; connected test allowed if single eligibility remains guaranteed |
| Two devices listed (even if both authorized) or eligibility might change | Explicitly select one device for instrumentation; no connected Gradle broadcast; matrix runs separate |
| Unauthorized, offline, absent or ambiguous target | Stop before installation/test; no alternate device selection, security changes or trust bypass |
| Different device identity, APK/package/runner mismatch, reconnect without restored identity | Stop before mutation; re-establish exact identity and authorization |
| Wrong signing identity or incompatible package version | Stop; no downgrade, data clear, signing-key workaround or uninstall |
| Unapproved/uncertain Android user/profile or possible unrelated profile impact | No installation/test on that target; use a dedicated approved device/emulator |
| Test-only APK vs normal debuggable app APK | Ordinary install for normal app; `-t` only when documented artifact/configuration requires it and approved |
| Existing package not authorized for replacement or removal | Leave installed package and data unchanged |
| Local unit test success without device result | Report local scope only, instrumented not run |
| Smoke subset requested, runner filter or expected identities/count unknown | HOLD; do not invoke the unfiltered suite or infer subset coverage |
| Instrumented report has missing/unexpected IDs or count differs from planned subset | Not passing selected coverage; preserve exact mismatch and do not silently expand or rerun |
| Host command exit zero but missing/failed device instrumentation result | Not an instrumented pass; retain host outcome separately |
| Zero discovered tests, cached report from prior run or mismatched revision/variant | Not a current pass; identify missing/mismatched evidence, do not fabricate outcomes |
| Device reports completion but owned host task/process remains unresolved | Preserve device result, HOLD further runs pending host settlement |
| Timeout, disconnect or interrupted run with uncertain host/device settlement | Preserve exact evidence; HOLD until both owned sessions verified settled; no shared resets or unrelated termination |
| Logs contain a token, device ID, personal content or unrelated app output | Do not publish raw evidence; minimize/redact permitted owned-app evidence only |
| Cleanup encounters pre-existing package, unknown process or unrelated device data | Leave unchanged and report ownership/authorization blocker |


## Cleanup with ownership boundaries

Only clean up artifacts this test created and for which cleanup is authorized. Do not uninstall a pre-existing package, clear application data, wipe an AVD, delete personal content or revoke another workstation's debugging trust. End any test-owned emulator/session or wireless debugging connection as agreed; if authorization or session ownership is unclear, leave it unchanged and tell the owner. Keep reports, exact source identity and any rollback information required for reproducibility.

## Sources

- [Command-line Android testing](https://developer.android.com/studio/test/command-line)
- [Test apps on Android](https://developer.android.com/training/testing)
- [Advanced test setup](https://developer.android.com/studio/test/advanced-test-setup)
- [Android Debug Bridge](https://developer.android.com/tools/adb)
- [Logcat command-line tool](https://developer.android.com/tools/logcat)
