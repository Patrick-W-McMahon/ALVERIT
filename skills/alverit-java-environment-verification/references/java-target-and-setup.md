# Java target and setup evidence

Read only the applicable section. Option names illustrate evidence choices; no commands, installers or fixtures were executed for this reference.

## Resolve the actual environment

| Layer | Evidence |
|---|---|
| Development JDK | Vendor, major/update, installed trusted JDK directory, host OS/architecture and compiler availability; a JVM runtime or stripped runtime image need not contain javac. |
| Runtime | Actual java executable and version on the selected host; the runtime used for tests/application may differ from compiler and build JVM. |
| Compiler | Actual javac executable and version, source/release target, module/class path and relevant annotation processing/plugins; no inference from java version alone. |
| Build tool JVM | Exact wrapper or installed tool version and effective JVM used by that tool; IDE/daemon/toolchains can select separate JDKs. |
| Release target | Project-required language/API/class-file target and supported runtime; native libraries and external dependencies may add further requirements. |

Resolve executables in the actual execution environment, not another host or an unrelated shell. Verify executable location and provenance before launching a version probe; inspect specific relevant option variables such as JDK_JAVA_OPTIONS, JAVA_TOOL_OPTIONS, JDK_JAVAC_OPTIONS and project launch options for unexpected injection or agents. Do not print a broad environment dump or read credential stores. Use process-local changes only when authorized, preserving other projects and shells. JAVA_HOME should indicate the chosen JDK root, not its bin folder or a runtime-only directory, when the tool expects a development JDK. A matching JAVA_HOME value does not prove PATH or IDE selection is aligned. Resolve actual executables and effective target, not only labels.

Use installed trusted tools to identify selected JDK/runtime architecture; class files are JVM artifacts, not native executables. A class or JAR built on one architecture is not proof that every native/JNI library, packaging target or other host works. If a launcher or build daemon can use a different JVM, verify that separately; do not stop shared daemons or globally alter defaults to force a match.

## Java source, class files and runtime compatibility

For a supported release, javac --release selects that release's language rules, class-file target and supported Java SE/JDK API view. The compiler supports only its own documented set of release values. It is not a request to install or run that release, and does not validate all third-party dependencies, behavior or JNI libraries. The source and target options are not the same API compatibility contract; source syntax alone does not ensure older-runtime compatibility. Do not combine --release with separate --source/--target options. Keep the project's actual compiler plugin/toolchain settings instead of silently adding replacement options.

Record the actual compiler and chosen release target. Where available, inspect fresh class metadata with an already installed trusted JDK inspection tool (for example javap) and compare the version with the intended target. A compatible class-file version alone is insufficient: actual runtime, library resolution, module requirements, preview-feature flags if applicable and target behavior still require verification. A Java 21 JDK building a supported release-17 target does not demonstrate execution on Java 17. A Java 17 runtime cannot generally run class files compiled for a newer unsupported JVM version. Do not work around an incompatible class by changing version bytes, disabling checks or forcing a newer runtime if the user requires the older one.

## Setup and private interaction

Prefer an existing admissible JDK. If a required JDK is missing, use the project-approved vendor distribution, supported OS and architecture, exact version/update, and official installation docs. Do not use an arbitrary download, unsigned substitute, or a script copied from a random page. Review provenance, applicable signature/checksum instructions and license before any authorized acquisition. Do not assume a particular vendor's binary license applies to all OpenJDK distributions.

- Windows: choose the official vendor-supported MSI/installer or archive for the required architecture. Check supported platform and existing installs; administrator/global PATH changes are separate approvals.
- Linux: choose the approved distribution package source or vendor-supported repository/archive for the actual distribution and architecture; adding repositories, installing packages or using sudo require approval.
- macOS: select the vendor-supported package/archive and architecture for the actual hardware; Intel emulation is not native ARM evidence. Keep existing JDKs and app settings; privilege and system changes require approval.
- WSL Linux and Docker environments are distinct from their Windows/macOS hosts. Select the actual target-specific environment and existing approved JDK; do not install a host JDK as a fallback for a guest or container.

Confirm the exact operation, destination, privilege, license, expected footprint and any restart requirements before installing. Use a visible usable owner-operated authentication/elevation prompt. Do not access, log or type secrets into a hidden console; stop for a user-run alternative if necessary. After a permitted install, verify actual executable identity in the intended session; do not claim install success from a downloader or package listing alone.

## Detect Gradle or Maven without launching it

Read the project's existing wrapper scripts and pinned properties as source. For Gradle, check distributionUrl, distribution checksum/integrity policy, wrapper JAR provenance, relevant Gradle settings/build and plugin metadata, and toolchain/daemon JVM criteria. For Maven, inspect the wrapper distribution and wrapper integrity metadata, pom.xml/parent/plugin and toolchain declarations, and relevant Maven configuration without reading private credential fields. Never start even a version probe through an unreviewed wrapper: it can download a distribution, load extensions, or execute code. Consult the exact pinned Gradle compatibility matrix and Maven release requirements; requirements can change with versions. Do not regenerate a wrapper, replace the project's pin, modify local credential files, enable toolchain acquisition or run a build as a shortcut.

Gradle's JVM used to launch/run the build and its selected compiler/test toolchains can differ. Maven's JVM used to run Maven and JDK selected by toolchain-aware plugins can differ. Inspect actual choices during an authorized subsequent workflow. This guide stops at environment admission and compatibility diagnosis; use dedicated build-tool verification guidance for lifecycle, dependency resolution, plugin execution, and project tests.

## Acceptance examples (conceptual, not executed)

| Case | Required decision |
|---|---|
| Runtime version present but javac absent | Runtime evidence only; diagnose missing development JDK. |
| JAVA_HOME points to JDK 17 but resolved javac is JDK 21 | HOLD target selection; reconcile actual process environment without global changes. |
| Project needs release 17; compiler is JDK 21 and supports that release | Preserve requested release and verify actual class output; Java 17 runtime execution separately. |
| Wrapper-pinned build tool cannot run on the selected JDK | Identify compatible project-approved build JVM, not an arbitrary wrapper or compiler upgrade. |
| Wrapper requires unapproved distribution/JDK download | Stop before launch or acquisition; report prerequisite. |
| Installer asks for password in hidden or invisible terminal | Stop for visible private owner interaction; never collect secrets. |
| Compile succeeds but older runtime is absent | Compile evidence only, no runtime pass. |
| Previous execution timed out, daemon/process ownership unknown | HOLD until bounded original-target settlement verified. |

Record a private evidence receipt: source/fixture identity, requested versus actual host/target architecture, JDK vendor/version/executable identity, JAVA_HOME and relevant sanitized environment resolution, compiler target and artifact identity, runtime version, actual stage statuses and exact test IDs, deadlines/output limits, process ownership and settlement. Avoid publishing paths, user settings or secrets. A synthetic fixture or supported version probe is not an application test.

## Primary documentation

- [Oracle JDK installation](https://docs.oracle.com/en/java/javase/25/install/overview-jdk-installation.html) and [Eclipse Adoptium installation](https://adoptium.net/installation/): official vendor routes, select the approved project's version rather than defaulting to Java 25.
- [Java compiler reference](https://docs.oracle.com/en/java/javase/25/docs/specs/man/javac.html), [Java launcher reference](https://docs.oracle.com/en/java/javase/25/docs/specs/man/java.html): use matching documentation for the actual JDK release.
- [Gradle compatibility matrix](https://docs.gradle.org/current/userguide/compatibility.html), [toolchains](https://docs.gradle.org/current/userguide/toolchains.html), [wrapper](https://docs.gradle.org/current/userguide/gradle_wrapper.html).
- [Apache Maven release history and Java requirements](https://maven.apache.org/docs/history.html), [toolchains](https://maven.apache.org/guides/mini/guide-using-toolchains.html), [wrapper](https://maven.apache.org/tools/wrapper/).

No installations, Java probes, wrappers, compilation, program execution, or application tests were performed for this reference.
