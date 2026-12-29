# Hardware-specific knowledge tracks

Programming advice depends on physical or emulated hardware, not just language. Before authoring a tutorial record **exact device/model/revision, CPU and ISA, memory map/banking, graphics/audio hardware, I/O, clock/timing, toolchain, ABI and executable format, emulator/hardware verification and limitations**.

| Planned profile | Focus |
|---|---|
| Commodore 64 / 64C, Ultimate variants | 6510-family programming, memory maps, VIC-II display, SID audio, CIA I/O, banking, raster timing, input |
| Atari 2600 | 6507-family constraints, TIA graphics/audio, RIOT, tight RAM and scanline timing, cartridge formats |
| TI calculators | TI-83 Plus/84 Plus Z80-family, CE eZ80-class, other families separately; TI-Basic, exact model and OS |
| PlayStation 1 | Architecture-specific MIPS homebrew, memory, graphics and audio; target-specific tooling |
| PlayStation 2 | Separate Emotion Engine and vector-unit capabilities, graphics/audio pipeline, resource budgets |
| PlayStation 3 | Separate Cell architecture, heterogeneous execution and permitted homebrew toolchains |
| Modern desktops/servers | x86-64/ARM64, cache and SIMD, threading and memory models, NUMA and profiling |
| Modern accelerators | GPU/device memory, synchronization, precision, kernels and truthful backend capability |

This directory is a planned knowledge map, not a claim that any listed platform has been tested. Start with common [assembly patterns](../languages/assembly/README.md), then use the exact hardware manual. Use only lawful documented homebrew tooling; never redistribute proprietary SDKs, ROMs, firmware or game assets, bypass protections, or claim emulator results establish hardware parity.

For documented emulator and toolchain choices, see the [retro hardware emulator catalog](emulator-catalog.md). This initial reference is not exhaustive; PlayStation profiles remain planned separately. No emulator execution is claimed.

References for early retrieval: [Commodore computer line and documentation](https://commodore.net/computer/), [TI-83 Plus developer guide](https://education.ti.com/html/eguides/discontinued/computer-software/EN/SDK-TI-83-Developer-Guide_EN.pdf), [CE programming hardware overview](https://ce-programming.github.io/toolchain/v13.0/static/hardware.html). Additional architecture-specific primary references and reviewed tutorials will be added incrementally.

Use the [CPU architecture index](../architectures/README.md) first for processor semantics. The [Z80 track](../architectures/z80/README.md) and [TI calculator family profiles](ti-calculators/README.md) distinguish CPU instructions from each machine's actual memory and device interface.
