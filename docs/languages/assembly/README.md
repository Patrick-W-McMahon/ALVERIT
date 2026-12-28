# Assembly by architecture

Assembly is not one portable language. Start with the actual processor, instruction-set revision, assembler syntax, ABI, memory layout, timing and target platform. Keep 6502/6510, 6507, Z80/eZ80, x86/x86-64, ARM and console-specific CPUs separate.

Planned tutorials: integer and fixed-point arithmetic, multi-byte operations and flags, addressing and registers, calling conventions and stack discipline, loops and cycle accounting, memory and I/O, graphics/audio registers, interrupts, data layout and verification on an appropriate emulator and documented hardware.

Do not guess register addresses, instruction timing, banking, stack layout or toolchain flags. Retrieve the applicable [hardware profile](../../hardware/README.md) and processor documentation. Test expected memory/register state, binary format, exact timing where required, and behavior on the declared target. [ProofRunKit](../../../tools/proofrunkit.md) can orchestrate an existing assembler, linker and test harness when available.

Start with the [CPU architecture index](../../architectures/README.md), including the [Z80 reference track](../../architectures/z80/README.md). Machine-specific I/O, memory banking, ROM calls, and video hardware belong in linked hardware profiles, not the general CPU guide.
