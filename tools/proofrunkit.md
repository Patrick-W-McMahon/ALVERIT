# ProofRunKit: external test runner for agents

**Upstream:** [Patrick-W-McMahon/ProofRunKit](https://github.com/Patrick-W-McMahon/ProofRunKit).

Use ProofRunKit when a project needs repeatable tests and results that both agents and humans can inspect. It loads Lua and JavaScript tests at runtime and can orchestrate actual compilers, native binaries and existing external test suites. It is not a replacement compiler or a substitute for meaningful test assertions.

## Agent procedure

1. Inspect the project's existing tests and the available ProofRunKit version. Preserve existing test identities and frameworks unless equivalent behavior is proven.
2. Read the upstream [test configuration](https://github.com/Patrick-W-McMahon/ProofRunKit/blob/main/docs/test-config.md) and language-specific driver documentation. A checked-in `prk.tests.json` can define repeatable checks.
3. Run `prk test --json` from the correct project root for a configured suite, or `prk run --json <script>` for a trusted script as documented upstream. Native C/C++/assembly tests must compile/link the actual applicable source and run the real resulting target.
4. Inspect the exit status, report summary, individual test names, outcomes and messages. Zero exit status alone is not proof that intended tests ran: check for skips, missing identities, and expected case counts.
5. Preserve useful failure evidence, reproduce the defect with a bounded test, correct the root cause, and rerun the relevant/full verified gate.

## Read upstream before using

- [Install and platform support](https://github.com/Patrick-W-McMahon/ProofRunKit/blob/main/INSTALL.md)
- [C/C++ driver](https://github.com/Patrick-W-McMahon/ProofRunKit/blob/main/docs/c-cpp-driver.md)
- [Assembly driver](https://github.com/Patrick-W-McMahon/ProofRunKit/blob/main/docs/asm-driver.md)
- [Lua tests](https://github.com/Patrick-W-McMahon/ProofRunKit/blob/main/docs/lua-tests.md)
- [JavaScript tests](https://github.com/Patrick-W-McMahon/ProofRunKit/blob/main/docs/js-tests.md)
- [Report formats](https://github.com/Patrick-W-McMahon/ProofRunKit/blob/main/docs/report-formats.md)
- [Exit codes](https://github.com/Patrick-W-McMahon/ProofRunKit/blob/main/docs/exit-codes.md)

ProofRunKit is independently maintained and uses its own license and platform support policy. Pin the version used for empirical claims, do not assume every external compiler is bundled, and use only authorized project scripts and binaries. ALVERIT does not vendor ProofRunKit or claim tests have been executed merely because this guide links to it.
