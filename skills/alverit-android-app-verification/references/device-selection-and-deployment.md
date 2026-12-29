# Device selection and deployment

## Use a dedicated emulator first

An Android Virtual Device (AVD) combines a hardware profile, Android image, architecture and persistent state. Choose an approved AVD whose API level and architecture can exercise the app; a test on one emulator is not full hardware coverage. Reuse an existing test-only AVD when appropriate. Create/download a system image or configure hardware acceleration only when authorized. Keep test AVDs separate from any personal account or other user's data; do not import real contacts, messages, images or backups.

Use the installed Android Studio Device Manager or the verified SDK emulator executable. After the emulator launch is authorized, an example command-line workflow is:

```text
emulator -list-avds
emulator -avd <approved-test-avd>
```

Select a known AVD; never wipe state, load an unknown snapshot, or modify an existing emulator configuration as a shortcut. Wait for the intended emulator to become ready, not merely a visible window or an online transport. If startup fails, preserve logs and report the actual blocker. Do not restart shared host services or disable host security controls.

## Physical test device (only with specific consent)

- USB: use the owner-approved device and data-capable connection. Developer options/USB debugging and the host trust prompt require the owner's informed action. A driver change may be required on Windows; follow supported vendor instructions only if authorized. Stop if the owner has not approved the displayed trust prompt.
- Wireless: use the supported Android 11+ wireless debugging pairing flow on the owner's trusted network. Prefer Android Studio's pairing interface so the owner can handle the pairing secret. The pairing endpoint and the actual debugging connection endpoint are different; use the exact values shown by the approved device. Do not discover devices by probing a network, expose ADB to the public internet, switch to legacy plaintext TCP debugging, retain pairing secrets, or change router/firewall settings for this workflow.
- Do not root, unlock, bypass the device lock, revoke unrelated authorizations, grant broad runtime permissions or access unrelated applications. If the physical target is blocked, run only separately authorized emulator tests.

## Identify the actual target before every device operation

Use the verified platform-tools executable; after device scope is approved, `adb devices -l` can inventory current transports. This starts an ADB server if one is not already running, so do not use it as a supposedly passive read on an unauthorized system.

Match the exact owner-approved emulator/device entry in the current inventory (state `device`). For an emulator verify the AVD identity as well as transport; for a physical device confirm with its owner and a live observation, not just a model name. Keep only the selected target's serial or endpoint in private local state; do not retain unrelated entries or raw inventory output, and redact identifiers from reports. State `unauthorized` or `offline`, missing entry, multiple plausible matches, changed transport, or a new connection after interruption is a stop. Re-establish the correct identity and authorization before proceeding. Avoid bare device-changing ADB commands, automatic choice of the first item, and generic selectors which might reach multiple devices. A connected Gradle test is admissible only when exactly one eligible authorized target is guaranteed throughout execution. If other devices could become targets or that guarantee is absent, use the exact selected-device instrumentation route. For a multi-device test matrix, obtain scope for each and run them separately.

Use explicit device selection for authorized test commands:

```text
adb -s <confirmed-test-device> get-state
adb -s <confirmed-test-device> install --user <approved-test-user-id> <reviewed-debug-app-apk>
```

These are illustrative commands, not permission to run them. A normal debuggable app APK is not automatically a test-only APK. Use the documented `-t` installation option only for a verified test-only artifact or a case where official configuration requires it, and only with applicable approval. Do not add it merely because a build is called debug.

Scope the operation to the exact owner-approved Android user/profile in addition to the selected device. Supported package installation defaults can affect all users if no user is specified. Explicit `--user` is necessary when applicable but is not proof that installed package binaries or updates are independently isolated per profile. Verify final application/test package identity, signing compatibility, pre-existing installation state and potential impact on other users/profiles before any install/update. If unrelated profile impact cannot be excluded, use a dedicated test device or disposable emulator instead. Do not enumerate or access unrelated user/profile data to justify an operation.

If installing would update a pre-existing package, first establish that the exact application ID, artifact, signing compatibility, profile and update are approved. Do not clear data, use force/downgrade or blanket permission options, uninstall a pre-existing app, or replace a production package to fix an installation failure. Use Android Studio's exact selected run configuration or an explicitly verified test launcher/instrumentation target. Never launch unrelated apps or access user data through the shell.

## Legacy Windows subsystem

Windows Subsystem for Android (WSA) and the Amazon Appstore ceased to be available through the Microsoft Store on March 5, 2025. Treat existing WSA installations as legacy; do not make them a recommended supported Android-development baseline or install unsupported replacement packages. Use the documented Android Emulator or a consented physical test device.

## Sources

- [Create and manage virtual devices](https://developer.android.com/studio/run/managing-avds)
- [Android Emulator command line](https://developer.android.com/studio/run/emulator-commandline)
- [Physical Android device development](https://developer.android.com/studio/run/device)
- [Android Debug Bridge](https://developer.android.com/tools/adb)
- [Microsoft WSA availability notice](https://support.microsoft.com/en-us/windows/apps/mobileapps/install-mobile-apps-and-the-amazon-appstore-on-windows)
