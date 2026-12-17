# Rules

The hard rules: breaking one damages hardware, loses data or makes the hardware misbehave. Each links to the section that explains it.

## The VDP

- **VDP-1.** Wire the CPU's D0 to the VDP's CD7 and D7 to CD0: TI numbers bit 0 as the MSB [TI-DM p. 2-6]. ([Why](vdp/hardware.md#tis-bit-order))
- **VDP-2.** Load COMVID with at least 470 Ω to ground [TI-9118 p. 4-5]. ([Why](vdp/hardware.md#the-composite-output))
- **VDP-3.** Clock the VDP with a 10.738635 MHz crystal; an external clock must drive XTAL1 and a copy delayed 42–52 ns on XTAL2 [TI-9118 p. 4-5]. ([Why](vdp/hardware.md#the-clock))
- **VDP-4.** Hold RESET at 0.8 V or less for at least 3 µs, and never drive it above 6 V, where it becomes a sync input [TI-9118 p. 4-1; TI-DM p. 2-5]. ([Why](vdp/hardware.md#reset))
- **VDP-5.** The VDP's outputs guarantee only 2.4 V high: buffer CD0–CD7 through an HCT part before any CMOS input [TI-9118 p. 4-1]. ([Why](vdp/hardware.md#logic-levels))
- **VDP-6.** Tie both TMS4416s' output enable, ~G, to ground [TI-9118 p. 4-8]. ([Why](vdp/hardware.md#vram))
- **VDP-7.** Space VRAM accesses by the TMS9118's cycle times, which "must be respected at all times": 8 µs apart in Graphics II's active area, 3.5 in Graphics I's, 3.1 in Multicolor's, and 2 µs in text mode, while blanked, in the 4.3 ms of retrace, and between register accesses [TI-9118 p. 4-4]. ([Why](vdp/programming.md#access-spacing))
- **VDP-8.** Read the status register only when ~INT is pending, once a frame: a read clears F, and an asynchronous read can lose it [TI-DM p. 2-11]. ([Why](vdp/programming.md#status-and-int))
- **VDP-9.** Keep a copy of every VDP register and rewrite a whole register to change a bit: the registers are write-only [TI-DM p. 2-5]. ([Why](vdp/programming.md#registers))
- **VDP-10.** Don't judge the sprite flags in text mode or while blanked: the manuals don't define them there, and the TMS9118 reports 5S in both [measured: rev 1, 2026-11-24]. ([Why](vdp/behaviour.md#5s-in-text-mode-and-while-blanked))

## The UART

- **UART-1.** Strap the TL16C550A's strobes by its pinout drawing, not its terminal-function text: ~RD1 (pin 21) and ~WR1 (pin 18) are active low, so tie RD2 and WR2 low, and tie CS0 and CS1 high [TI-UART p. 2; TI-UART p. 4]. ([Why](uart/hardware.md#the-polarity-trap))
- **UART-2.** INTRPT is active high: invert it before it joins an active-low IRQ line [TI-UART p. 4]. ([Why](uart/hardware.md#the-interrupt))
- **UART-3.** Give the MAX232 1 µF charge-pump capacitors; 0.1 µF suits the MAX202 [TI-MAX232 p. 1]. ([Why](uart/hardware.md#rs-232))
- **UART-4.** The UART's outputs guarantee only 2.4 V high: buffer its data bus through an HCT part before any CMOS input [TI-UART p. 6]. ([Why](uart/hardware.md#logic-levels))
- **UART-5.** At 115,200 baud the 16-byte receive FIFO fills in 1.39 ms, so read the UART at least every 1 ms, and measure the longest gap rather than adding up costs [decided: design]. ([Why](uart/programming.md#the-polling-budget))
- **UART-6.** The TL16C550A has no automatic flow control (MCR bits 5–7 read 0): firmware drives RTS and obeys CTS [TI-UART p. 20]. ([Why](uart/programming.md#flow-control))
- **UART-7.** Load the divisor latches first: they "must be loaded during initialization", and LSR's idle bits follow the baud clock [TI-UART p. 28]. ([Why](uart/programming.md#setting-it-up))
- **UART-8.** After power-up, set the divisor, wait 32 bit times, then clear the FIFO: the receiver powers up part-way through a frame that a divisor of 0 never clocks, and it delivers a stray byte once the divisor is set [measured: rev 2, 2026-12-17]. ([Why](uart/programming.md#setting-it-up))

## The bus

- **BUS-1.** Make the VDP's ~CSR and ~CSW from PHI2, R/W and its select, so each is active only during PHI2 high of its own cycles: they are the VDP's only selects [TI-DM p. 2-1]. ([Why](bus/6502-bus.md#strobes))
- **BUS-2.** Give the address decode an idle code that selects nothing and turns the data buffer off [decided: design]. ([Why](bus/6502-bus.md#select-decode))
- **BUS-3.** Pull every bus line to its idle level: PHI2 low, R/W high, the idle select code, the devices in reset [decided: design]. ([Why](bus/6502-bus.md#in-reset))
- **BUS-4.** Budget about 240 ns of PHI2 high for a VDP read through HCT glue: ta(CSR) is 150 ns [TI-9118 p. 4-9]. That is about 2 MHz with a symmetric clock. ([Why](bus/6502-bus.md#the-timing-budget))

## The terminal

- **TERM-1.** Keep the text screen in RAM as name-table bytes and copy only the changed rows to VRAM, once a frame: a full 40 × 24 copy took 12.2–12.4 ms of each 16.7 ms frame on rev 2 [measured: rev 2, 2026-12-15]. ([Why](terminal/emulation.md#the-screen))
- **TERM-2.** Log every control sequence the terminal doesn't act on, as its characters [decided: design]. ([Why](terminal/emulation.md#what-it-leaves-out))

## The keyboard

- **KBD-1.** The keyboard's pin interrupt only shifts bits into a queue; the main loop checks start, parity and stop, and drops a bad frame [decided: design]. ([Why](terminal/keyboard.md#the-receiver))
- **KBD-2.** After sending a keyboard command, wait for the keyboard to release the data line before arming the receiver: it holds data low for its acknowledgement after the 11th clock [IBM-CTL p. 15]. ([Why](terminal/keyboard.md#the-reply-glitch))
- **KBD-3.** Drop a key repeat that comes sooner than 400 ms after its key's press, or of a key other than the last pressed: IBM's delay is 500 ms ±20%, and some keyboards repeat sooner [IBM-KBD p. 19]. ([Why](terminal/keyboard.md#repeats))

## Setup and self-test

- **SET-1.** Store settings as a versioned record written field by field, never as a struct's bytes, with a magic number and a CRC for the header and each profile [decided: design]. ([Why](terminal/setup.md#profiles))
- **SET-2.** Nothing slow may stop the UART being read: EEPROM page writes and clock reads read it as they go [decided: design]. ([Why](terminal/setup.md#saving))
- **SET-3.** Give every power-up failure a report that needs no screen, such as a counted LED blink [decided: design]. ([Why](terminal/setup.md#reporting-a-failure))

## Practices

- **PRAC-1.** Keep code that doesn't touch pins in a core with no hardware headers, and test it on the host; run board code against a model with injected faults [decided: design]. ([Why](practices.md#a-host-tested-core))
- **PRAC-2.** Every register value and timing figure in code cites its datasheet page [decided: owner]. ([Why](practices.md#cite-the-page))
- **PRAC-3.** When the board and the reference disagree, find which one is wrong before fixing either, and give the fix a test [decided: owner]. ([Why](practices.md#fix-the-right-thing))
