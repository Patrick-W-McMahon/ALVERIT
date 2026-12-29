# 6502 family: agent development reference

**Scope:** documented NMOS 6502 instruction semantics, with explicit device and CMOS boundaries. Start here for CPU behavior; select the actual [hardware profile](../../hardware/README.md) and [emulator/toolchain catalog](../../hardware/emulator-catalog.md) for machine-specific work. Initial guidance, not a tested hardware program.

## Select the processor first

| Processor | What matters for code |
|---|---|
| NMOS 6502 | 8-bit data and registers, 16-bit logical address space, documented original instruction set. |
| NMOS 6507 | Related CPU used in Atari 2600; 13 external address lines (8 KiB directly addressable), no exposed IRQ/NMI pins. Logical CPU addresses may alias through machine decoding; do not assume 64 KiB of RAM or general interrupt availability. |
| NMOS 6510 | Related CPU used in Commodore 64; includes an on-chip I/O port that affects the machine's address map. Low addresses and bank switching have device-specific obligations. |
| CMOS W65C02S | Similar core model, but adds instructions/addressing modes and changes some decimal, interrupt, bus and timing behavior. Other 65C02 implementations can differ. |
| CMOS W65C816S (65816) | Distinct mode-dependent register widths, direct-page/stack behavior and bank registers; supports 24-bit addressing. Even emulation mode is not a blanket guarantee of identical NMOS hardware behavior. |

Do not emit CMOS-only instructions or undocumented NMOS opcodes for a baseline 6502 target. Identify the exact processor, memory map, available working RAM, clock/video standard, assembler, linker layout and ABI before writing a program. A CPU architecture does not tell you which address controls a display or sound chip. Only a machine's documented register map and authorized test target establish that.

## State and addressing

- A is the 8-bit accumulator; X and Y are 8-bit index registers. PC is the 16-bit program counter. S is the 8-bit stack pointer on this baseline; the CPU addresses the hardware stack in logical page `$0100-$01FF`. Pushes decrement S; pulls increment it. The 256-byte logical window can have less usable storage on actual hardware; wrap can overwrite live data. Establish stack ownership, maximum call depth and interrupt headroom.
- P is the processor-status representation: N (normally bit 7 of the result; BIT copies bit 7 of the operand), V (signed overflow), D (decimal arithmetic), I (IRQ mask), Z (zero) and C (carry). In a pushed status byte, B is set for BRK/PHP and clear for hardware interrupt entry; bit 5 is conventionally set. B is not an independently persistent CPU flag. Instructions modify different subsets of flags, so record clobbers.
- The baseline 16-bit address range is `$0000-$FFFF` (64 KiB logical space). Zero page is `$0000-$00FF`; shorter operand encodings and many fast access modes make it valuable. Allocate symbolic zero-page storage according to the actual ABI, not by picking “free-looking” addresses. Not all addresses are RAM; banking, mirrors, ROM and I/O belong to hardware profiles. Multi-byte address/result representations commonly use little-endian order, low byte first.
- Use the intended addressing mode: immediate `#value`; direct zero page or absolute; legal indexed zero page/absolute modes; accumulator/implied; `(zp,X)` pre-indexed pointer and `(zp),Y` post-indexed pointer; `JMP (address)` indirect; relative branch. Not every instruction supports every mode. Zero-page index and zero-page pointer-byte access wrap within zero page; absolute indexed addresses wrap at the 16-bit boundary. Validate base + offset without unintended wrap. On NMOS `JMP (address)` with pointer ending in `$FF` fetches the high byte within the same page; W65C02S corrects this behavior.

## Arithmetic, calls and interrupt boundaries

For binary addition, clear D with CLD and initialize C with CLC for a fresh sum. ADC computes A + operand + C; carry indicates unsigned overflow out of the byte. Chain the low-byte carry into the next byte for multi-byte addition. SBC uses A - operand - (1 - C); SEC starts an ordinary subtraction, and C set after subtraction means no unsigned borrow. V indicates signed overflow, distinct from C; N is not sufficient by itself for signed ordering. CMP/CPX/CPY set unsigned comparison flags without changing the compared register. A checked size/address operation must reject overflow before use, not merely discard the carry.

Decimal-mode ADC/SBC and flag behavior differ: on NMOS 6502 the resulting N/V/Z cannot be treated as valid decimal-result flags; W65C02S documents valid flags and a different cycle cost. NMOS D is indeterminate after reset and is not automatically cleared on IRQ/NMI as on W65C02S. Initialize arithmetic mode explicitly. Do not infer decimal availability on other derivatives; consult their exact manuals.

JSR pushes a return address corresponding to the last byte of the call instruction (two stack bytes); RTS pulls it and resumes at the next byte. Match every call/return and document register/flag preservation. Where the CPU exposes interrupt inputs, IRQ is maskable via I; NMI is not. Interrupt entry saves PC and a status representation, not A/X/Y; a handler that uses them must preserve them per the system contract. RTI restores saved status and PC, not the RTS-adjusted address. BRK has a two-byte instruction/signature convention. Ensure handler arithmetic mode, shared-state ownership and stack bounds; do not assume an interrupt-disabled region makes every device access atomic.

## Original bounded example: sum four unsigned bytes

Dialect: ca65, documented NMOS 6502 instructions. This is an assembly module for a **synthetic RAM-only fixture**, not a machine-specific bootable image. The caller's linker must place DATA and BSS in distinct ordinary writable RAM and CODE in an executable range; no overlap with code, stack, reserved space or I/O. The caller or loader initializes DATA to the selected fixture bytes. Place four input bytes contiguously without address wrap; keep them within one page for this fixture. The harness calls sum4 using JSR with a valid stack (at least two safe bytes for the call), no concurrent invocation, and no interrupts during the call. No self-modifying code or hardware access is needed.

```asm
.setcpu "6502"
.export sum4, values, result_lo, result_hi

.segment "CODE"
sum4:
    cld
    ldx #0
    ldy #0
    lda #0
@next:
    clc
    adc values,x
    bcc @no_carry
    iny
@no_carry:
    inx
    cpx #4
    bne @next
    sta result_lo
    sty result_hi
    rts

.segment "DATA"
values:
    .byte $FF, $01, $80, $80

.segment "BSS"
result_lo: .res 1
result_hi: .res 1
```

A is the low sum byte, Y counts byte carries, and X visits exactly offsets 0, 1, 2, 3. CLC on each iteration is deliberate because Y already records the previous carry. Four unsigned bytes sum to at most 4 x 255 = 1020 (`$03FC`), so Y cannot overflow. Writes only the two distinct result bytes (besides normal call-stack activity), no input mutation. Result is available after return, not an atomic concurrent publication. Clobbers A/X/Y and arithmetic flags; D is clear and I unchanged. Stack pointer returns to its pre-JSR value.

Hand-checked expected states (high:low):
- Initial `00:00`; add FF -> `00:FF`; add 01 -> `01:00`; add 80 -> `01:80`; add 80 -> `02:00`.
- Thus result_lo = `$00`, result_hi = `$02` (512), A = `$00`, Y = `$02`, X = 4.
- Additional fixture inputs `00 00 00 00` -> `$0000`; `FF FF FF FF` -> `$03FC`. Keep these as exact expected results, not executed evidence.

## Timing and future verification

A taken baseline conditional branch adds a cycle, and crossing a page relative to the PC following the branch operand adds another on a taken branch. Some absolute-indexed and post-indexed reads, including ADC, add a cycle on page crossing; stores and read-modify-write instructions have different rules. Read/modify/write bus sequences and dummy accesses can have side effects on device registers; validate them for that exact CPU and device. Do not calculate cycles from opcode count alone. Interrupts, wait states, video bus contention and actual clock affect machine timing. No cycle count or speed gain is claimed for this unassembled routine.

For a later authorized test, pin assembler/CPU and target linker layout; inspect generated bytes/disassembly, addressing modes and branch placement. Check all three fixtures plus actual changed memory, preservation of input, stack pointer and status contract at the real return boundary. Guard synthetic memory around the two result bytes; verify no outside writes except call-stack bytes. Distinguish source review, assembly/link, emulated execution and hardware measurement. Record exact build/version, artifact hash, device/emulator configuration, expected versus observed register/memory outcomes, bounded deadline and settled execution. Use [ProofRunKit](../../../tools/proofrunkit.md) with the existing authorized runner if it can preserve actual outcomes. Do not fetch or provide proprietary ROM/firmware or bypass device restrictions. No assembler, emulator, hardware or example has been run for this reference.

## Primary references

- [MOS Technology MCS6500 programming manual, January 1976](https://www.bitsavers.org/components/mosTechnology/6500-50A_MCS6500pgmManJan76.pdf), archived manufacturer's manual.
- [MOS Technology 1982 data catalog](https://bitsavers.trailing-edge.com/components/mosTechnology/_dataBooks/1982_MOS_Technology_Data_Catalog.pdf), original 6500-series/6507/6510 device data.
- [WDC W65C02S datasheet](https://www.westerndesigncenter.com/documentation/w65c02s.pdf), including Table 7-1 NMOS/CMOS operational differences.
- [WDC W65C816S datasheet](https://www.westerndesigncenter.com/wdc/documentation/w65c816s.pdf), register modes and banked addressing.
- [ca65 assembler guide](https://cc65.github.io/doc/ca65.html) and [supported CPU variants](https://cc65.github.io/doc/cpus.html).
