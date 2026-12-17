# The 65C816 checklist

Questions a W65C816S design must answer before it reuses rev 2's VDP and UART circuits, each reasoned from a datasheet figure or a rev 2 result.
Nothing here has been built or measured: every item is inference, and each says what it reasons from.

## Rules

None: a checklist of questions sets no rules. The rules that carry over are in [../rules.md](../rules.md).

## Logic levels

- **The CPU's inputs need 4.0 V.** At 5 V the W65C816S's data, PHI2, IRQB, RDY, RESB and BE inputs need 0.8 × VDD [inference; WDC-816 p. 25]. The VDP's and the UART's outputs guarantee only 2.4 V [inference; TI-9118 p. 4-1; TI-UART p. 6]. So every read path from them to the CPU goes through an HCT buffer, as rev 2's '245 already does.
- **An HCT output is enough.** A 74HCT245 at 4.5 V gives at least 4.4 V into a CMOS load, which draws microamps [inference; TI-HCT245 p. 5]. Check that the buffer and the CPU share one supply, because 0.8 × VDD rises with VDD.
- **The clock and the interrupt line too.** PHI2 and IRQB have the same 4.0 V threshold, so drive them from CMOS or HCT outputs, never from a pull-up through an open-drain chain alone [inference; WDC-816 p. 25].

## The bank byte on the data bus

- **D0–D7 carry the bank address during the first half of each cycle,** while PHI2 is low, and data during the second [inference; WDC-816 p. 13]. WDC shows a transparent latch, open while PHI2 is low, to capture it [inference; WDC-816 p. 44], and says that latch should close on PHI2's rising edge when RDY is low [inference; WDC-816 p. 51].
- **The I/O data buffer must be off while PHI2 is low.** Rev 2's '245 is enabled by the select decode alone, which is safe only because its MCU never drives a bank byte. On a 65C816, qualify the '245's enable with PHI2 as well, or the bank byte reaches the devices' bus and the devices' read data meets the CPU's bank byte [inference; WDC-816 p. 13].
- **Contention at the end of a read.** The VDP may drive the bus for 100 ns after ~CSR rises [inference; TI-9118 p. 4-9], and a '245 takes up to 50 ns to let go at 4.5 V [inference; TI-HCT245 p. 6], while the CPU puts the next bank byte out within 33 ns of PHI2 falling at 14 MHz [inference; WDC-816 p. 27]. Decide how the buffer is turned off before PHI2 falls, or how long a fight is acceptable.

## Write data hold

- **The CPU holds write data only 10 ns after PHI2 falls** at 5 V [inference; WDC-816 p. 27]. The VDP needs data held 30 ns after ~CSW rises [inference; TI-9118 p. 4-3], and the UART 15 ns after its write strobe ends [inference; TI-UART p. 7].
- **A strobe made from PHI2 through HCT gates ends too late.** Rev 2's strobes are NAND(PHI2, …) then OR with a select: two gates, 25 and 30 ns worst case [inference; TI-HCT00 p. 5; TI-HCT32 p. 5]. So ~CSW would rise after the CPU has moved on to the next bank byte. End the I/O write strobe before PHI2 falls, or latch the write data. Rev 2 never met this, because its MCU holds the data as long as it likes.

## Strobe width and the clock

- **A 14 MHz cycle is far too short for the VDP.** PHI2 is high for 35 ns at 14 MHz [inference; WDC-816 p. 27]. A VDP read needs about 240 ns from PHI2 rising through HCT glue, and ~CSW must be low for 200 ns (see [../bus/6502-bus.md](../bus/6502-bus.md#the-timing-budget)) [inference; TI-9118 p. 4-3; TI-9118 p. 4-9]. So a VDP cycle needs about seven 14 MHz cycles: stretch the clock for I/O, or add wait states.
- **The UART needs less.** Its strobe is at least 80 ns and its cycle at least 175 ns, with read data valid 60 ns after the strobe [inference; TI-UART p. 7]: about three 14 MHz cycles.
- **Decide how the CPU's own timing meets the glue's.** tADS (address setup) is up to 30 ns after PHI2 falls and tACC (access) 30 ns at 14 MHz [inference; WDC-816 p. 27]; the decode adds the '139's 43 ns [inference; TI-HCT139 p. 5]. Check the select is settled before any strobe starts.

## RDY and PHI2-made strobes

- **RDY halts the CPU, but PHI2 keeps running.** A low RDY holds the CPU in its current state until a later PHI2 falling edge [inference; WDC-816 p. 14], holds the data bus in the data-transfer state [inference; WDC-816 p. 51], and stops the 65C816 during writes too, unlike an NMOS 6502 [inference; WDC-816 p. 52].
- **So a strobe made from PHI2 would pulse once for every clock of a wait.** Each pulse is a separate VDP access: a second read advances the VDP's address [inference; TI-DM p. 2-3], and a second status read finds the flags already cleared [inference; TI-DM p. 2-11]. With RDY wait states, make the I/O strobe from the wait-state logic, held for the whole wait; or stretch PHI2 itself for I/O cycles, which keeps rev 2's gates usable.

## Stray cycles

- **Qualify every I/O decode with VDA.** WDC says VDA and VPA "should be used to qualify all memory cycles", and that with both low the address may be invalid [inference; WDC-816 p. 50; WDC-816 p. 15].
- **Read-modify-write instructions read the next address.** An absolute ASL, DEC, INC, LSR, ROL, ROR, TRB or TSB has an internal cycle that reads address+1 with VDA and VPA both low [inference; WDC-816 p. 36]. If the VDP's data port is at an even address and its register port at the next, an unqualified decode turns that cycle into a status read, which clears F and the interrupt [inference; TI-DM p. 2-11]. And an RMW on a VDP port is wrong anyway: its read and its write each move the VDP's address. Never use them on I/O ports.
- **Indexed reads can touch an invalid address** in an extra cycle when the index crosses a page, or always for stores and 16-bit index modes [inference; WDC-816 p. 43; WDC-816 p. 50]. VDA qualification makes these harmless.
- **A 16-bit accumulator moves two bytes.** With M = 0 a load or store touches address and address+1 [inference; WDC-816 p. 36]. Touch 8-bit I/O ports only with M = 1, or a store to the VDP's data port also writes its register port.

## Access spacing

- **Wait states don't satisfy the VDP's spacing.** The VDP needs 2 µs between accesses while blanked, in retrace or in text mode, and up to 8 µs in Graphics II's active area [inference; TI-9118 p. 4-4]. At 14 MHz 8 µs is 112 clock cycles. The TMS9118 has no ready signal, so software timing or a hardware gate that delays the next VDP cycle must provide it. Rev 2's driver keeps it in software (see [../vdp/programming.md](../vdp/programming.md#access-spacing)).
- **A faster CPU doesn't make VRAM faster.** On rev 2, 8 of every 12.4 µs per write are the VDP's window, so a full 40 × 24 text screen still takes about 2 ms at 2 µs a byte, and a 6 KB Graphics II rewrite about 49 ms (see [../vdp/performance.md](../vdp/performance.md#what-carries-over-to-a-real-cpu-inference)) [inference; TI-9118 p. 4-4].

## Interrupts

- **IRQB is level-sensitive:** an uncleared source interrupts again, and a source cleared before the CPU sees it doesn't interrupt at all [inference; WDC-816 p. 13]. The VDP's ~INT stays low until its status register is read [inference; TI-DM p. 2-11], and the UART's INTRPT until it is serviced [inference; TI-UART p. 4], so each handler must clear its own source.
- **The UART can be served by interrupt.** Rev 2 polled because its MCU drove the shared bus in software. With an interrupt, the deadline becomes latency: at 115,200 baud and a trigger level of 14, two characters (174 µs) remain before the FIFO is full (see [../uart/programming.md](../uart/programming.md#with-interrupts-on-a-real-cpu-inference)) [inference; TI-UART p. 21].
- **Don't split a VDP sequence.** A register write and an address setup are two bytes to the register port; a handler that touches the VDP between them corrupts both. Either the handlers leave the VDP alone, or VDP sequences run with interrupts off [inference; TI-DM p. 2-3].

## The display

- **A 286-era PC shows 80 columns; the TMS9118 shows 40.** Text mode is 40 × 24 [inference; TI-DM p. 2-16]. Graphics II could draw 64 or 80 columns only with 4- or 3-pixel glyphs, which composite video blurs, and its 8 µs windows make scrolling slow (see [../vdp/performance.md](../vdp/performance.md#why-40--24-text)) [inference; TI-9118 p. 4-4].
- **A later VDP may have 80-column text.** Yamaha's V9938, the MSX2's VDP, is said to have an 80-column text mode and a faster CPU interface; this guide hasn't checked it, and none of its documents are bundled [inference].

## The software

- **`term_core` is C++** with no heap and no Arduino or AVR headers, and has host tests (bundled as `reference/term_core`). A 65C816 toolchain may compile only C; then its design, the parser and the screen model, ports rather than its code [inference].
- **`vdp_core`** (the VRAM test, the pin-independent register model) and **`vdp_driver`** (spacing, register copies) are the same: their tests describe the behaviour to keep [inference].
