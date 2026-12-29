# Classic Z80 programming fundamentals

**Scope:** the original Zilog Z80 instruction model and documented instructions, using conventional Z80 assembly notation compatible with z88dk z80asm-style mnemonics and colon labels. This guide is CPU-level reference material. It does not define a calculator, computer, firmware, video chip, memory map or calling ABI. The original example below is hand-checked only; no assembler, emulator or hardware test was run.

## Register and address model

The Z80 is an 8-bit CPU with an 8-bit external data bus and a 16-bit memory address space (65,536 byte addresses). A real machine may expose less RAM, ROM, memory-mapped I/O, banked memory or a device-specific map. Never assume all addresses are ordinary writable or readable storage. A pointer must belong to an admitted range for the device and current bank.

- A is the primary accumulator; F contains condition/status flags. B, C, D, E, H and L can be used as byte registers or paired BC, DE and HL. AF is the accumulator/flags pair.
- IX and IY are 16-bit index registers; SP is the 16-bit stack pointer, PC the 16-bit program counter. I participates in vectored interrupt addressing; R is the refresh register and changes with instruction fetches.
- Alternate AF and alternate BC/DE/HL sets exist. Exchange the appropriate set only under a documented calling/interrupt convention; they are not an independent automatically saved stack frame. EX AF,AF' and EXX have different scopes. A routine that does not need them should leave them alone.

The eZ80 is not simply a faster classic Z80. Its Z80-compatible memory mode uses 16-bit multibyte registers and addressing within the page selected by MBASE; its ADL mode supports wider, 24-bit addressing and registers. Calls, stack width, pointer representation, instructions and timing depend on the mode. Do not use this classic routine's ABI or cycle counts for an eZ80 ADL target. See [the eZ80 CPU manual](https://www.zilog.com/docs/UM0077.pdf).

## Arithmetic, flags and addressing

Treat register results as fixed-width bit patterns. Decide whether the algorithm uses unsigned integers, signed two's-complement integers, or an explicitly defined fixed-point representation.

- S describes result sign, Z indicates a zero result for instructions that update it, C indicates carry for binary addition or borrow for subtraction. H tracks half carry/borrow and N distinguishes addition/subtraction in relevant operations. The P/V flag means parity in some instructions and signed overflow in others.
- After an 8-bit ADD, for example, 0xFF + 1 produces 0x00 with C set, while 0x7F + 1 produces 0x80 with signed overflow. Carry and signed overflow are not interchangeable. CP compares by subtract-like flags without changing A. For unsigned CP compare the documented carry and zero conditions, and for signed two's-complement CP comparison, less-than is indicated by S XOR P/V (where P/V is overflow for that instruction). Check Z separately for equality.
- For multi-byte arithmetic, propagate carry or borrow through ADC or SBC as appropriate. Check the flags that each specific instruction changes; INC on a 16-bit pair, 8-bit INC, 16-bit ADD HL and 8-bit ADD do not share one flag contract. Preserve a carry needed by the next limb. Do not base portable code on undocumented flag bits or opcodes.

Distinguish immediate operands, register operands, absolute memory references, register-indirect addressing, and indexed memory operands. For example, LD A,42 loads a number; LD A,(HL) reads an addressed byte; (IX+d) uses an index plus a signed displacement in the instructions that support it. Not every operand combination is valid. Check the manual for the intended instruction and assembler dialect. Multi-byte memory values use low byte first where the instruction specifies little-endian representation. Validate ranges and address arithmetic before walking a buffer; 16-bit addition and pointer increments can wrap.

Memory access and isolated I/O are different bus operations. The Z80's IN and OUT instructions select an I/O transaction rather than a memory address. In immediate-port accumulator forms, the immediate value drives the low address byte and A supplies the upper byte; C-based forms use C and B for lower and upper address bytes. A board may decode some or all of these bits. Memory-mapped device accesses can also have side effects. Do not invent ports, addresses, read/write behavior, bank-switch values or firmware calls: retrieve the exact hardware/profile documentation first.

## Calls, stack and interrupts

CALL saves the address of the next instruction on the descending stack and transfers control. RET reads the saved address and advances SP. On the classic Z80 a normal CALL uses two stack bytes: high return-address byte first at SP-1, then low at SP-2; at the new SP, the low byte is first. PUSH/POP and nested calls must respect available RAM and the surrounding ABI. Stack contents are not automatically private or bounded.

Specify register inputs, outputs, clobbers, preserved values, stack effects, and failure behavior at each routine boundary. Enter a RET-ending routine through a valid call frame, not by jumping in without a return address. A HALT instruction is not a universal process exit; host firmware and monitor conventions determine when execution stops. In a test harness, return to its known completion marker.

The Z80 supports maskable interrupt modes IM 0, IM 1 and IM 2, and a separate nonmaskable interrupt input. IM 0 uses the external interrupt-supplied instruction, IM 1 selects a fixed handler address, and IM 2 forms a vector-table pointer from I and the device-supplied vector byte. These mechanisms do not define a machine's interrupt handler, interrupt controller or operating system policy. Interrupt entry does not automatically save every general-purpose register. Interrupt handlers and foreground code must agree on register, alternate-set, stack and shared-state ownership. Do not alter interrupt modes, vectors or interrupt-enable state as a shortcut for a general subroutine; consult the target documentation and preserve the host convention. RETI/RETN have interrupt-specific semantics, not substitutes for ordinary RET.

## Hand-checked example: bounded unsigned byte sum

Task: sum up to 255 bytes into a 16-bit result, with no writes to the input. A caller or harness validates the readable range before calling.

Contract:

- HL = first admitted byte address; B = count from 0 through 255. For nonzero count, the whole interval must be readable ordinary memory, disjoint from code and the call/interrupt stack. Using wider arithmetic outside this routine, require initial HL + count <= 0xFFFF so the returned one-past pointer remains representable without wrap. No input byte is read when count is zero.
- DE returns the unsigned sum; HL advances by count, B returns zero; A and flags are clobbered. C, IX, IY and alternate registers are unchanged by the routine itself. R/PC change normally. Caller supplies a valid writable call stack and any extra stack space required by its interrupt convention. The caller's interrupt policy must preserve the routine's live registers and bounds; the routine does not change it.
- At most 255*255 = 65,025 (0xFE01), so the unsigned sum fits DE. This routine does not validate the caller's address map or detect bad pointers. If the host cannot establish the contract, do not call it.

```asm
sum_bytes:
    ld de,0
    ld a,b
    or a
    jr z,sum_done
sum_next:
    ld a,e
    add a,(hl)
    ld e,a
    jr nc,sum_no_carry
    inc d
sum_no_carry:
    inc hl
    djnz sum_next
sum_done:
    ret
```

With a synthetic fixture provisioned at HL=0x2000, containing bytes [0xF0, 0x30, 0x02], and B=3, the partial DE sums are 0x00F0, 0x0120 and 0x0122. Return DE=0x0122 (290 decimal), HL=0x2003, B=0, A=0x22. None of the three input bytes is written. The test caller's SP after normal return equals its pre-CALL SP; the CALL itself used its two designated stack bytes. Here 0x2000 is an example fixture address, not a device-specific RAM address or a suggested load origin.

The zero-count branch is essential: entering the loop with B=0 would make DJNZ decrement through 0xFF and repeat, rather than perform zero iterations. In the nonzero case it decrements the count once per byte, and INC HL advances once per byte. The flag examined by JR NC is the immediately preceding addition's carry because LD E,A does not change flags. INC D affects flags other than carry; the routine makes no result-flag promise.

## Timing is a conditional calculation

A T-state is a processor clock interval; instructions require one or more machine cycles (memory, I/O or other operations). Consult the actual variant manual for instruction timing and conditional paths. A classic Z80 count without interrupts or inserted waits is not elapsed emulator host time or whole-machine timing.

For the three-byte fixture above, hand accounting from the documented instruction timings:

- Initialization: 10 + 4 + 4 + 7 = 25 T-states (zero branch not taken).
- First iteration, no carry and loop continues: 4 + 7 + 4 + 12 + 6 + 13 = 46.
- Second iteration, carry and loop continues: 4 + 7 + 4 + 7 + 4 + 6 + 13 = 45.
- Third iteration, no carry and loop ends: 4 + 7 + 4 + 12 + 6 + 8 = 41.
- RET: 10. Total 25 + 46 + 45 + 41 + 10 = 167 T-states from routine entry through return. The caller's ordinary CALL adds 17 if included. Zero-count path is 10 + 4 + 4 + 12 + 10 = 40, excluding CALL.

These are instruction-level derived counts, not measurements. A different CPU variant, memory wait states, contention, interrupt, clock or emulator mode changes the observable result. Check the device-specific timing independently before making cycle-accurate or performance claims.

## Verification and retrieval

Prepare an original admitted synthetic fixture, with exact code/assembly/dialect, initial register/flag and stack values, readable byte range, and expected completion marker. Compare hand-derived values with actual assembled bytes and the emulator or physical target only when separately authorized.

| Case | Expected observation |
|---|---|
| B=0 | DE=0, B=0, HL unchanged; zero input reads |
| Input [0xF0,0x30,0x02], B=3 | DE=0x0122; exact three input reads, no input writes, caller stack restored |
| 255 bytes of 0xFF | DE=0xFE01; exactly 255 reads, no overflow or wrapping pointer when admitted |
| Caller range would cross 0xFFFF or is not known readable | Reject before calling; do not probe another bank or actual device |
| Wrong CPU mode, unsupported ABI, or insufficient stack | Refuse the test until the target/call contract is corrected |

If later executing an emulator, record the exact machine and CPU mode, assembler version, binary/hash, firmware rights, initial state, explicit time/deadline bounds, actual register/memory observations and settlement. Expected input/stack reads and instruction counts are not actual verification until measured. Do not boot or alter device firmware to test a standalone CPU concept.

Primary sources: [Zilog Z80 CPU User Manual UM0080](https://www.zilog.com/docs/z80/um0080.pdf), instruction descriptions and CPU architecture; [Zilog eZ80 CPU User Manual UM0077](https://www.zilog.com/docs/UM0077.pdf); [z88dk z80asm documentation](https://github.com/z88dk/z88dk/wiki/Tool---z80asm) for target selection and assembler syntax. Check the installed assembler's CPU mode, syntax, relocation and output format before any authorized build. These are authoritative instruction/tool references, not proof of a currently installed tool.

For hardware-specific memory, graphics, audio, I/O and firmware, use the [hardware index](../../hardware/README.md), [TI calculator profiles](../../hardware/ti-calculators/README.md) or [retro emulator catalog](../../hardware/emulator-catalog.md). See [ProofRunKit](../../../tools/proofrunkit.md) for existing reproducible verification workflows where appropriate. No emulator, assembler, firmware or test was downloaded, installed or executed for this guide.
