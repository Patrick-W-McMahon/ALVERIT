# Retro hardware emulator catalog

This reference helps select an emulator and development toolchain for original software targeting vintage hardware. It records documented options, not executed validation. Start with the [hardware index](README.md) and [CPU architecture index](../architectures/README.md); processor compatibility alone does not establish machine compatibility.

| Target and processor | Emulator and documented developer features | Toolchain route |
|---|---|---|
| Atari 2600 VCS — MOS 6507, a 6502-compatible processor with fewer external address lines | [Stella](https://stella-emu.github.io/docs/) and its [debugger](https://stella-emu.github.io/docs/debugger.html): disassembly, stepping, breakpoints, CPU and TIA state. Distinguish PAL/NTSC, cartridge banking and scanline timing. | [DASM](https://dasm-assembler.github.io/) supports 6502/6507 assembly; [cc65 Atari 2600 target](https://cc65.github.io/doc/atari2600.html) documents C runtime constraints. |
| Commodore 64 — MOS 6510 family; Commodore 128 — MOS 8502 family plus Z80 | [VICE overview](https://vice-emu.sourceforge.io/vice_1.html), [monitor](https://vice-emu.sourceforge.io/vice_12.html), and [C128 CPU configuration reference](https://github.com/mamedev/mame/blob/master/src/mame/commodore/c128.cpp). VICE includes a monitor with assembly/disassembly and breakpoints; C128 mode adds Z80 and VDC support. Select exact machine, active CPU, mode, memory banking and video standard. | [cc65](https://cc65.github.io/doc/) C/assembly targets C64/C128 on the 6502-family side; [z88dk C128](https://www.z88dk.org/wiki/doku.php?id=platform%3Ac128) documents separate Z80 native/CP/M routes. |
| Classic TI-83, TI-83 Plus and TI-84 Plus — Z80 | [TilEm project](https://sourceforge.net/projects/tilem/) documents those calculator models and an assembly debugger. Select exact model and OS; do not use this route for CE. | Model-specific Z80 assembly and OS/program formats; consult [TI calculator profiles](ti-calculators/README.md) and [z88dk calculator documentation](https://www.z88dk.org/wiki/doku.php?id=platform%3Aticalc) for supported targets. Verify exact loader/OS support; no firmware restrictions bypass. |
| TI-84 Plus CE and TI-83 Premium CE — eZ80 | [CEmu](https://ce-programming.github.io/CEmu/) documents eZ80 disassembly, code stepping, CPU/memory/port views, and cycle counter. Confirm exact hardware/OS revision. | [CE C/C++ Toolchain](https://ce-programming.github.io/) and [hardware overview](https://ce-programming.github.io/toolchain/static/hardware.html); use exact model/OS and address mode. Do not assume classic Z80 binary compatibility. |
| Other vintage computers, consoles, arcade systems, and calculators — architecture varies | [MAME](https://docs.mamedev.org/initialsetup/mameintro.html) and [debugger](https://docs.mamedev.org/debugger/index.html): per-system CPU/register/disassembly and memory inspection. Check the particular system's support and known limitations, not just MAME's broad coverage. | Choose the system-specific assembler/compiler, runtime and ABI; a machine entry does not guarantee complete peripheral or timing emulation. |

## Authorization and inputs

Emulator availability and software/firmware rights are separate. Use self-authored programs and only firmware, ROM, BIOS, disk and other images that the user is authorized to use, with applicable license terms checked. Do not fetch, distribute, bundle or publish proprietary ROMs/firmware here, link to unauthorized downloads, bypass device restrictions or assume ownership automatically permits copying. Missing authorized input blocks runtime validation. See [MAME's media and licensing guidance](https://docs.mamedev.org/whatis.html).

## Evidence checklist for future experiments

- Record source/fixture identity and expected outcomes; original minimal arithmetic, display or I/O examples should follow the exact device manual.
- Pin emulator/version, toolchain/version, model/revision, CPU/address mode, firmware identity and authorized provenance, memory/cartridge configuration, video region and initial state.
- Distinguish compile/assembly, linking/image generation, emulator execution and physical hardware tests. Record artifact hash, test inputs, expected registers/memory/display outcome, observed results, bounded run and settled execution.
- Record emulated instruction/cycle count or simulated time separately from host CPU/wall time and throttling. An emulator pass is evidence only for the tested configuration; real hardware compatibility, peripheral behavior and timing require independent physical validation.

No emulator, ROM, firmware, VM, toolchain or example was downloaded, installed or run for this catalog. Future examples and measurements remain planned.
