# Toolchain and build

## 1. Inspect the project, not a generic template

Locate the Android project root containing its Gradle wrapper, settings file, and build configuration. Read the relevant files before executing the wrapper; Gradle settings, plugins, and build scripts can execute code. Treat unreviewed third-party scripts as untrusted.

- `gradle/wrapper/gradle-wrapper.properties`: configured Gradle distribution and any integrity pin.
- Root and module `build.gradle(.kts)`, `settings.gradle(.kts)` and version catalog: modules, plugin versions, dependency locations, build types/flavors, test dependencies.
- Module Android build configuration: compile SDK (API and any minor version), minimum supported API, target API, Java/Kotlin compatibility, and test runner. These are distinct from the host JDK used to run Gradle.
- The effective SDK path determined by project configuration or supported environment settings; do not copy machine-specific paths into version control.
- Installed SDK platform, build tools, platform-tools, Android Emulator, and system image metadata. An installed package is evidence of availability, not that its executable works or its device is running.
- `src/test` and `src/androidTest` (plus variant-specific source sets); inspect actual test configuration rather than assume a template exists.

Check the selected AGP release's compatibility table for Gradle and required JDK, and the Android Java-version guidance for the distinct Gradle runtime and source/toolchain targets. Do not change versions merely to fit an already installed JDK. The Gradle wrapper may download its distribution and dependencies or execute project code; ask before downloads/installations when not already authorized. Use the existing local cache and approved offline mode if appropriate; an offline miss is a blocker, not permission to fetch or change dependencies.

## 2. Build the exact variant

Examples for an authorized project with an `app` module and `debug` variant; discover actual task names first. The wrapper lives in the Android project root, which may be a subdirectory of the repository.

```text
# Windows PowerShell
.\gradlew.bat :app:assembleDebug
.\gradlew.bat :app:testDebugUnitTest

# POSIX terminal
./gradlew :app:assembleDebug
./gradlew :app:testDebugUnitTest
```

A local-only attempt can add `--offline` when the configured wrapper distribution and dependencies are already cached. The wrapper itself might need to retrieve its distribution before Gradle can process that argument; confirm cache/admission first. Use `--version` and task listing only after the wrapper is reviewed and execution is authorized. Inspect module/task failures directly rather than globally changing the SDK, adding a new repository, or weakening test checks.

Identify the exact generated debug APK and its final application ID from the selected variant/output metadata; a namespace or source manifest alone may not reflect a flavored build's installed ID. Record checksum and build task result before deployment. A release build, keystore/signing configuration, publishing, or production app replacement is a separate task.

## Sources

- [Configure an Android build](https://developer.android.com/build)
- [Java versions in Android builds](https://developer.android.com/build/jdks)
- [Android Gradle Plugin release notes and compatibility](https://developer.android.com/build/releases/gradle-plugin)
- [Build from the command line](https://developer.android.com/build/building-cmdline)
- [Android SDK Manager and tools](https://developer.android.com/studio/intro/update)
- [Command-line testing](https://developer.android.com/studio/test/command-line)
