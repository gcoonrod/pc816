# The UART: hardware

How rev 2 wires a TL16C550A on a 6502-style bus: its strapping and the datasheet's polarity trap, the clock, reset, the interrupt, the RS-232 drivers, the DE-9 and its cables, and the activity LEDs.
Rev 2 is the project's second board, where an ATmega4809 drives the bus in software; its port works both ways at 115,200 and 9600 baud with every handshake line but DCD tested.

## Rules

- **UART-1.** Strap the strobes by the pinout drawing: ~RD1 and ~WR1 are active low, so tie RD2 and WR2 low. ([The polarity trap](#the-polarity-trap))
- **UART-2.** INTRPT is active high: invert it before an active-low IRQ line. ([The interrupt](#the-interrupt))
- **UART-3.** The MAX232 needs 1 µF charge-pump capacitors, not 0.1 µF. ([RS-232](#rs-232))
- **UART-4.** Buffer the UART's data outputs, which guarantee only 2.4 V high, before a CMOS input. ([Logic levels](#logic-levels))

## Strapping

Rev 2's TL16C550AN, the 40-pin DIP, follows TI's pinout drawing [TI-UART p. 2; decided: design]:

| Pin | Name | Connected to | Why |
|---|---|---|---|
| 12, 13 | CS0, CS1 | +5 V | active high: always on |
| 14 | ~CS2 | the decoded chip select | active low: the one select used |
| 25 | ~ADS | ground | addresses and selects pass straight through, unlatched |
| 18 | ~WR1 | the bus's write strobe, active low | |
| 19 | WR2 | ground | its inactive level |
| 21 | ~RD1 | the bus's read strobe, active low | |
| 22 | RD2 | ground | its inactive level |
| 26–28 | A2–A0 | bus address lines A2–A0 | the register select |
| 35 | MR | the bus's reset, BUS_RESET_N, through a 74HCT14 inverter | the bus reset is active low; MR is active high |
| 30 | INTRPT | an inverter, then the IRQ line | see below |
| 15 → 9 | ~BAUDOUT → RCLK | linked | the receiver runs at the transmitter's rate |
| 39 | ~RI | +5 V | RI isn't wired on the DE-9 |
| 34, 31 | ~OUT1, ~OUT2 | the expansion header | spare outputs |
| 23, 24, 29 | DDIS, ~TXRDY, ~RXRDY | unconnected | no bus-transceiver control or DMA |

The chip is socketed, so a grabber still reaches the unconnected pins [decided: design]. With ~ADS low, the register selects and chip selects drive the internal select logic directly instead of being latched, which suits a bus that holds its address through the whole cycle [TI-UART p. 4].

## The polarity trap

TI's datasheet contradicts itself about the read and write strobes [TI-UART p. 2; TI-UART pp. 4–5]:
- **The pinout drawing** shows pin 18 as ~WR1 and pin 21 as ~RD1, active low, and pins 19 (WR2) and 22 (RD2) active high.
- **The terminal-function text** says "RD1 or RD2 are active (high or low respectively)", and the same of WR1 and WR2: the opposite.
- **The same text** then says to tie the unused input inactive, "i.e., RD2 tied low or RD1 tied high", which only makes sense with the drawing's polarity.

The drawing governs: KiCad's stock 16550 symbol agrees with it, and rev 2's UART, strapped by it, works [measured: rev 2, 2026-12-12]. Rev 2's schematic check enforces the drawing's polarity [decided: design].

## The clock

A 5 V, 1.8432 MHz oscillator can drives XIN through 33 Ω, with XOUT open: the datasheet's external-clock circuit [TI-UART p. 29; decided: design]. The divisor is the clock ÷ (16 × baud) [TI-UART p. 28], so at 1.8432 MHz:

| Baud | Divisor |
|---|---|
| 115,200 | 1 |
| 57,600 | 2 |
| 38,400 | 3 |
| 19,200 | 6 |
| 9600 | 12 |
| 300 | 384 |

The terminal offers 300 to 115,200 baud from this one clock [decided: design].

## Reset

MR is active high and needs a pulse of at least 1 µs [TI-UART p. 7]. It clears most registers [TI-UART p. 4]. Rev 2 drives MR from the bus's active-low reset line, BUS_RESET_N, through a 74HCT14 inverter, so one MCU pin resets the VDP and the UART together, and the line's 10 kΩ pull-down holds both in reset while the MCU itself is in reset [decided: design]. Resetting the UART therefore resets the VDP as well, and the VDP must be set up again afterwards [decided: design].

## The interrupt

INTRPT is active high: it goes high for a receiver error, received data or a FIFO timeout, an empty transmit holding register, or a modem-status change, and falls when the interrupt is serviced or on reset [TI-UART p. 4]. Rev 2 inverts it with a 74HCT14 Schmitt inverter and ANDs the result with the VDP's ~INT and the clock chip's interrupt into one active-low IRQ line [decided: design; TI-HCT14 p. 1]. Each source also reaches a probe header, so a scope can tell them apart [decided: design].

## Logic levels

The UART's inputs switch at 2.0 V high and 0.8 V low, and its outputs guarantee 2.4 V high at 1 mA [TI-UART p. 6]. Like the VDP's, those outputs aren't guaranteed to reach a 5 V CMOS input's threshold, so on rev 2 the data bus passes through a 74HCT245 [decided: design; TI-HCT245 p. 4].

## Bus timing

The figures the bus must meet [TI-UART p. 7]:

| Requirement | Value | Datasheet name |
|---|---|---|
| Read and write strobe width | ≥ 80 ns | tw6, tw7 |
| Read and write cycle | ≥ 175 ns | tcR, tcW |
| Read data valid after the strobe | ≤ 60 ns, at 100 pF | td10 |
| Write data setup before the strobe ends; hold after | ≥ 15 ns; ≥ 15 ns | tsu3, th5 |
| Select and address hold after the strobe | ≥ 20 ns | th3, th4 |
| MR pulse | ≥ 1 µs | tw8 |

The UART alone would let a symmetric 6502 clock reach about 5 MHz; the VDP limits the shared bus to about 2 MHz (see [../bus/6502-bus.md](../bus/6502-bus.md#the-timing-budget)) [decided: design].

## RS-232

Two MAX232s turn the UART's 5 V signals into RS-232 levels [decided: design]:
- **The first** carries TXD and RTS out, and RXD and CTS in.
- **The second** carries DTR out, and DSR and DCD in; its second driver is spare, with its input tied low.

The MAX232 runs from one 5 V supply "with 1µF charge-pump capacitors"; a 0.1 µF version of the part is the MAX202 [TI-MAX232 p. 1]. Its drivers and receivers invert, which gives RS-232 polarity for the data and the control lines alike [decided: design].

The modem-control outputs are active low at the UART: setting MCR bit 0 forces ~DTR low, and bit 1 does the same for ~RTS [TI-UART p. 26].

## The DE-9

Rev 2's serial port is a male DE-9 wired as DTE, like a PC's, so it meets a host through a null-modem cable [decided: design]:

| Pin | Signal | Direction |
|---|---|---|
| 1 | DCD | in |
| 2 | RXD | in |
| 3 | TXD | out |
| 4 | DTR | out |
| 5 | ground | |
| 6 | DSR | in |
| 7 | RTS | out |
| 8 | CTS | in |
| 9 | RI | unused |

Through a USB adapter and a null-modem cable, data worked both ways at 115,200 and 9600 baud, and RTS, CTS, DTR and DSR followed each other across the cable at every step [measured: rev 2, 2026-12-15]. DCD never came on at either end: the cable most likely crosses DTR to DSR only and leaves DCD unconnected, so the board's DCD receiver is still untested [measured: rev 2, 2026-12-15]. An emulated Apple IIe's serial card needed its "force DCD" option on for the same reason [measured: rev 2, 2026-12-16].

## Activity LEDs

The TX and RX LEDs are each driven by a 74HCT123 one-shot, retriggered by a falling edge (a start bit) on the UART's serial output or input [decided: design]. With 100 kΩ and 1 µF a pulse is about 45 ms, from tW = 0.45 RX CX [TI-HCT123 p. 1]. Because they watch the wire, they still show traffic when the firmware has hung [decided: design].
