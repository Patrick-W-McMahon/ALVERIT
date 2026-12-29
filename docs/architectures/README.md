# Processor architectures

Use this index for processor-level behavior independent of a machine's device layout, operating system and toolchain. A CPU family is not a complete hardware platform; the same instruction set can appear in very different systems.

| Architecture | State | Scope |
|---|---|---|
| [Z80](z80/README.md) | Initial guidance | Register and flag semantics, 16-bit addressing, arithmetic, stack, separate I/O, interrupts and timing |
| [6502 family (6510 and 6507 variants)](6502/README.md) | Initial guidance | CPU instruction semantics and variant-specific differences; bounded arithmetic, stack and timing |
| eZ80 | Planned separately | Z80-family extended operation and address modes; do not assume classic Z80 limits or opcodes in every mode |
| x86 / x86-64, ARM | Planned | ISA, ABI, memory ordering, SIMD, alignment, profiling |
| MIPS-related console processors and Cell | Planned | Distinct processor variants and toolchains; device-specific graphics and I/O live in hardware profiles |

For assembly syntax/tooling start with [assembly](../languages/assembly/README.md). For actual computer/device constraints select the [hardware profile](../hardware/README.md). Each tutorial must name processor variant, assembler/dialect, operating mode, target clock and timing assumptions, and verification method.
