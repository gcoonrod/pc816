# The VDP: hardware

How to wire a TMS9118: its pins, the bit order, VRAM, the clock, reset, the composite output, power and logic levels.
Two boards were built: rev 1 (an Arduino Nano Every driving the VDP's strobes directly) and rev 2 (a bare ATmega4809 driving a 6502-style bus to the VDP and a UART).
Both work: every one of the 60 picture tests passes on each. Programming is in [programming.md](programming.md), and the bus in [../bus/6502-bus.md](../bus/6502-bus.md).

## Rules

- **VDP-1.** The CPU's D0 goes to CD7, D7 to CD0. ([TI's bit order](#tis-bit-order))
- **VDP-2.** Load COMVID with at least 470 Ω to ground. ([The composite output](#the-composite-output))
- **VDP-3.** Clock it with its 10.738635 MHz crystal; an external clock must drive XTAL1, and XTAL2 with the same clock delayed 42–52 ns. ([The clock](#the-clock))
- **VDP-4.** Hold RESET at 0.8 V or less for at least 3 µs, and never above 6 V. ([Reset](#reset))
- **VDP-5.** Buffer CD0–CD7 into a TTL-threshold part before any CMOS input. ([Logic levels](#logic-levels))
- **VDP-6.** Tie both TMS4416s' ~G to ground. ([VRAM](#vram))

## The chip

The TMS9118 is the member of TI's TMS9118/9128/9129 family with an NTSC composite output; the 9128 and 9129 put out Y, R−Y and B−Y instead [TI-9118 p. 4-2]. The family drives 16 KB of DRAM directly [TI-VPG p. 5-2]. It is programmed like the TMS9918A, whose data manual and programmer's guide document the family's registers, modes and tables [TI-VPG p. 5-2]. Its electrical and timing figures are its own, in section 4 of the TMS9118/9128/9129 data manual, and they differ from the TMS9918A's in places [decided: design].

## Pins

The TMS9118's section 4 has no pin table, so this is the pinout as wired on rev 1, which passes every mode test [measured: rev 1, 2026-11-24]:

| Pin | Name | Use |
|---|---|---|
| 17–24 | CD7–CD0 | CPU data, three-state. CD0, the MSB, is pin 24. |
| 13 | MODE | 0 = VRAM data, 1 = register or status |
| 14 | ~CSW | Write strobe, active low |
| 15 | ~CSR | Read strobe, active low |
| 16 | ~INT | Frame interrupt, active low |
| 34 | ~RESET/SYNC | Reset below 0.8 V; 10–12 V is a sync input |
| 38 | CPUCLK | The crystal ÷ 3, about 3.58 MHz |
| 35 | EXTVDP | Unconnected on both boards |
| 36 | COMPVID | Composite video out |
| 39, 40 | XTAL2, XTAL1 | The crystal |
| 1, 2 | ~RAS, ~CAS | VRAM strobes |
| 11 | R/~W | VRAM write enable |
| 3–10 | AD7–AD0 | VRAM multiplexed address (AD0 is pin 10) |
| 25–32 | RD7–RD0 | VRAM data (RD0 is pin 32) |
| 33, 12 | VCC, VSS | +5 V, ground |
| 37 | NC | |

EXTVDP was left unconnected on rev 2 by the owner's choice, with a no-connect flag [decided: owner].

## TI's bit order

TI numbers bit 0 as the most significant bit: the register maps run from bit 0, the MSB, to bit 7, the LSB [TI-DM p. 2-6]. So a CPU's D0, its least significant bit, connects to the VDP's CD7, and D7 to CD0 [measured: rev 1, 2026-11-24]. This is deliberate, not a wiring error: wired this way, a byte the CPU writes arrives unchanged, and no software reverses bits [decided: design]. The VRAM side uses the same numbering: RD0 is the most significant bit of a VRAM byte [measured: rev 1, 2026-11-24].

## VRAM

Two TMS4416s (16K × 4 DRAMs) make the 16 KB [measured: rev 1, 2026-11-24]:
- One holds RD0–RD3, the high nibble, and the other RD4–RD7, each on its DQ1–DQ4.
- AD0–AD7 carry the row and column addresses to both chips' A0–A7; ~RAS, ~CAS and R/~W go to both.
- Each chip's output enable, ~G, is tied to ground: TI's note to the VRAM cycle diagrams says it is held at VSS for all operations [TI-9118 p. 4-8].

The address lines can be wired in any order, because a DRAM only needs each address to map to the same cell every time: rev 1 wires ADn to An in order, and an earlier design reversed them [decided: design]. On rev 1 the full VRAM test passes on all 16 KB, including tracks only 0.127 mm (5 mil) apart [measured: rev 1, 2026-11-24].

On rev 2 the two TMS4416s run from the main +5 V, not the video supply, so their refresh current spikes stay off the VDP's [decided: design]. No TMS4416 datasheet was found; the TMS9118 manual's VRAM cycle diagrams (pp. 4-6 to 4-8) were enough [TI-9118 p. 4-8].

## The clock

The VDP runs from a 10.738635 MHz crystal on XTAL1 and XTAL2, with a 27 pF load capacitor on each pin to ground [decided: design; measured: rev 1, 2026-11-24]. It sets every video timing: the pixel clock is the crystal ÷ 2, and a line is 342 pixel clocks [TI-DM p. 3-8].

An external clock is possible only as a pair: XTAL1 driven at 10.738098–10.739172 MHz with 42–52 ns high and low, and XTAL2 driven with a copy delayed 42–52 ns from XTAL1's falling edge, both reaching 2.75 V high [TI-9118 p. 4-5]. A single oscillator can on XTAL1 doesn't meet that, and no 5 V can of a suitable frequency was in stock, so rev 2 kept the crystal [decided: design].

CPUCLK puts out the crystal ÷ 3, about 3.58 MHz with a 40–50% duty cycle [TI-9118 p. 4-9].

Don't probe the crystal pins while the VDP should be running: a probe there can stop the oscillator. Probe CPUCLK instead [decided: design].

## Reset

The RESET/SYNC pin resets the VDP at 0.8 V or below and releases it at 3.5–6 V [TI-9118 p. 4-1]. 10–12 V on the same pin is an external sync input, so never drive it above 6 V [TI-9118 p. 4-1].

Reset must be held low for at least 3 µs [TI-DM p. 2-5]. It clears R0 and R1, which blanks the display to the border colour, and the VDP doesn't refresh VRAM while reset is held [TI-DM p. 2-5].

On rev 1 a push-button pulled the MCU's reset low and dragged the VDP's down through a 1N4148, to about 0.6 V: in spec, with little margin [decided: design]. Rev 2 drives RESET from the bus's reset line, which a 10 kΩ pull-down holds low while the MCU's pins float [decided: design].

## The composite output

COMPVID needs an external load resistor of at least 470 Ω to ground [TI-9118 p. 4-5]. The manual's output figures are measured with 470 Ω ± 5% and 75 pF [TI-9118 p. 4-2]:

| Level, COMVID | Typical |
|---|---|
| White | 3.1 V |
| Black | 2.1 V |
| Sync | 1.7 V |
| White − black | 1 V (0.8 V min) |
| Black − sync | 400 mV (320 mV min) |

So the signal sits on a DC level of about 2 V, and both boards buffer it rather than load it with a TV's 75 Ω directly [TI-9118 p. 4-2; decided: design].

Rev 1 was built without the 470 Ω, and the TV showed no picture [measured: rev 1, 2026-11-23]. With 470 Ω fitted across the composite test point the picture was good [measured: rev 1, 2026-11-24]. New firmware arrived at the same time, so the bring-up didn't prove which of the two fixed it; rev 2 fits the resistor (R402) because the manual requires it [decided: design].

Both boards buffer the output the same way, and both pass every picture test [measured: rev 2, 2026-12-12]:
1. COMPVID to a 2N4401's base, with the 470 Ω to ground.
2. The 2N4401 as an emitter follower, its collector on a ferrite-filtered +5 V (on rev 1, a bead with 100 nF and 10 µF).
3. 33 Ω in series to the RCA jack, with 470 pF to ground at the jack.

A test point on COMPVID and ground lets a scope trigger on the video, with a sync pulse every line, 342 pixel clocks or about 63.7 µs [TI-DM p. 3-8; decided: design].

## Power

VCC is 4.75–5.25 V, and TI suggests a 10–50 µF decoupling capacitor between VCC and VSS [TI-9118 p. 4-1]. Rev 2 feeds the VDP's VCC and the video transistor from a ferrite-filtered branch of +5 V, with the DRAMs on the main rail [decided: design]. Rev 1 had no filtering on the VDP's supply and its picture still passes every test [measured: rev 1, 2026-11-24].

## Logic levels

The VDP's CPU-side inputs (CD0–CD7, MODE, ~CSW, ~CSR) are TTL-level: high is 2.2 V or more and low 0.8 V or less [TI-9118 p. 4-1]. Its outputs guarantee only 2.4 V high (3.2 V typical) at 400 µA, and 0.6 V low at 1.2 mA on the CPU data lines [TI-9118 p. 4-1].

A CMOS input that needs 0.7 × VDD, 3.5 V, isn't guaranteed to see the VDP's high, so rev 2 puts a 74HCT245 between the VDP and the MCU [decided: design]. HCT inputs switch at 2.0 V [TI-HCT245 p. 4], and their outputs swing to the rail, so the HCT part bridges the gap both ways [TI-HCT245 p. 5]. The same applies to any 5 V CMOS CPU: the W65C816S's data inputs need 0.8 × VDD, 4.0 V [WDC-816 p. 26].

~INT has a pull-up on both boards (3.3 kΩ on rev 1, 4.7 kΩ on rev 2) [decided: design]. Rev 2 combines it with the UART's and the clock chip's interrupts through AND gates into one active-low IRQ line, rather than wiring them together [decided: design].
