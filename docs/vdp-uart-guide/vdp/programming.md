# The VDP: programming

The CPU's view of the TMS9118: two ports, write-only registers, VRAM through an auto-incrementing address, the status register and its interrupt, the four modes and their tables, how far apart accesses must be, and which colours composite video shows legibly.
The VDP has no wait or ready output, so spacing its accesses is software's job.

## Rules

- **VDP-7.** Space VRAM accesses by the TMS9118's cycle times: 8 µs in Graphics II's active area, 2 µs while blanked or in retrace. ([Access spacing](#access-spacing))
- **VDP-8.** Read the status register only when ~INT is pending, once a frame. ([Status and ~INT](#status-and-int))
- **VDP-9.** Keep a copy of every register: they are write-only. ([Registers](#registers))

## Two ports

MODE selects the port: MODE 0 is VRAM data and MODE 1 is registers and status. ~CSW strobes a write and ~CSR a read [TI-DM p. 2-3]:

| Operation | MODE | Bytes, in order |
|---|---|---|
| Write register n | 1 | value, then 0x80 + n |
| Set a VRAM write address | 1 | address bits 7–0, then 0x40 + address bits 13–8 |
| Set a VRAM read address | 1 | address bits 7–0, then address bits 13–8 (top two bits 00) |
| Write VRAM | 0 | one byte per access |
| Read VRAM | 0 | one byte per access |
| Read status | 1 | one byte |

TI's worked examples: writing 0x00 to R7 sends 0x00 then 0x87; a write address of 0x20A0 sends 0xA0 then 0x60, and a read address of 0x20A0 sends 0xA0 then 0x20 [TI-VPG pp. 4-1 to 4-2].

The address register is 14 bits and increments after every data access, so a block needs its address set once [TI-DM p. 2-3]. Setting a read address starts a VRAM read at once, so the first data read returns that address's byte; the VDP needs about 2 µs after the address setup, and about 8 µs after each data read, to fetch the next [TI-DM p. 2-4].

Both boards' firmware touches the VDP only from the main loop, never from an interrupt handler, so no handler can land between the two bytes of a register write or an address setup [decided: design].

## Registers

The registers are write-only [TI-DM p. 2-5], so the driver keeps a copy of the last value written to each and changes a bit by rewriting the whole register from the copy [decided: design]. A reset clears R0 and R1, and leaves the others unknown [TI-DM p. 2-5].

Bits are numbered TI's way, bit 0 the MSB [TI-DM p. 2-6]:

| Register | Holds |
|---|---|
| R0 | bit 6 M3 (0x02), bit 7 external video (0x01); the rest 0 |
| R1 | bit 0 4/16K (0x80), bit 1 BLANK (0x40: 0 blanks the display), bit 2 IE (0x20), bit 3 M1 (0x10), bit 4 M2 (0x08), bit 6 SIZE (0x02), bit 7 MAG (0x01) |
| R2 | name table base ÷ 0x400 |
| R3 | colour table base ÷ 0x40 |
| R4 | pattern table base ÷ 0x800 |
| R5 | sprite attribute table base ÷ 0x80 |
| R6 | sprite pattern table base ÷ 0x800 |
| R7 | high nibble: text colour 1; low nibble: text colour 0 and the backdrop |

The base-address multipliers and R7's nibbles are given on p. 2-7 [TI-DM p. 2-7]. On the TMS9118, R1's 4/16K bit is "don't care", because the family assumes 16 KB [TI-VPG p. 5-2], and on the board it has no visible effect [measured: rev 1, 2026-11-24].

## Modes

M1, M2 and M3 select the mode [TI-DM p. 2-5]:

| Mode | Bits | Screen | Patterns | Sprites |
|---|---|---|---|---|
| Graphics I | none | 32 × 24 names | 8 × 8, one colour pair per 8 patterns | yes |
| Graphics II | M3 | 32 × 24, in thirds | 8 × 8, a colour byte per pattern row | yes |
| Multicolor | M2 | 64 × 48 blocks | 4 × 4 solid blocks | yes |
| Text | M1 | 40 × 24 names | 6 × 8, two colours for the screen | no |

The details, from the data manual and the programmer's guide [TI-DM pp. 2-17 to 2-24; TI-VPG p. 7-1]:
- **Graphics I:** colour byte n ÷ 8 gives colour 1 (high nibble) and colour 0 for pattern n.
- **Graphics II:** each third of the screen has its own 2 KB of patterns and 2 KB of colours, so the screen can be a 256 × 192 bitmap. Only the MSB of R3 and of R4 count, and their other bits must be 1s.
- **Multicolor:** name row r uses pattern bytes 2(r mod 4) and 2(r mod 4) + 1; the high nibble is the left block.
- **Text:** each pattern byte's top 6 bits show; patterns are left-justified in the cell, and the two LSBs aren't displayed.

TI's register values for each mode [TI-VPG pp. 6-2 to 6-5]:

| Mode | R0–R7 |
|---|---|
| Graphics I | 00 C0 05 80 01 20 00 01 |
| Graphics II | 02 C2 0E FF 03 76 03 0F |
| Multicolor | 00 CB 05 xx 01 20 00 04 |
| Text | 00 D0 02 xx 00 20 00 F5 (patterns at 0x0000, names at 0x0800) |

The Multicolor table's R7 is a typo in the guide: its binary says 0x01 but its hex says 0x04, dark blue; use 0x04 [TI-VPG p. 6-4].

Sprites: 32 of them, each an attribute entry of Y, X, name, then the early-clock bit and colour [TI-DM p. 2-25]. A Y of 208 (0xD0) ends the table, and only four sprites show on a line [TI-DM pp. 2-26 to 2-27].

## Status and ~INT

The status register [TI-DM p. 2-11]:

| Bit | Value | Flag |
|---|---|---|
| 0 | 0x80 | F: set at the end of the last active line |
| 1 | 0x40 | 5S: five or more sprites on a line |
| 2 | 0x20 | C: two sprites share a pixel |
| 3–7 | 0x1F | the fifth sprite's number |

Reading the status clears F, and ~INT is low while IE and F are both 1, so a status read also releases the interrupt [TI-DM p. 2-5]. TI says the status register should be read only when the interrupt is pending, and an asynchronous read can lose F [TI-DM p. 2-11].

So the driver waits for a frame by watching the ~INT line's level, never by polling the status, and reads the status once after ~INT falls [decided: design]. On the board, ~INT stays high with IE clear, goes low within a frame with IE set, and is released by one status read [measured: rev 1, 2026-11-24].

A frame is 262 lines of 342 pixel clocks: 16.688 ms, 59.92 Hz [TI-DM p. 3-8]. The interrupt starts the vertical retrace, when the CPU gets VRAM every 2 µs for the next 4.3 ms [TI-9118 p. 4-4].

See [behaviour.md](behaviour.md#5s-in-text-mode-and-while-blanked) for what the flags do in text mode and while blanked, which the manuals don't say.

## Access spacing

The VDP shares VRAM between the display and the CPU. TI gives the cycle time between the CPU's read or write windows as a minimum and a maximum; the CPU must allow the maximum between accesses [TI-9118 p. 4-4]:

| Condition | Minimum | Maximum: space accesses this far apart |
|---|---|---|
| Register accesses, tc(REG) | 2 µs | 2 µs |
| Display blanked (R1's BLANK bit 0) | 2 µs | 2 µs |
| Vertical retrace: the 4.3 ms after the interrupt | 2 µs | 2 µs |
| Text mode, active area | 2 µs | 2 µs |
| Multicolor, active area | 2 µs | 3.1 µs |
| Graphics I, active area | 2 µs | 3.5 µs |
| Graphics II, active area | 2 µs | 8 µs |

TI's note: "Maximum cycle times must be respected at all times for proper operation" [TI-9118 p. 4-4]. The VDP has no wait or ready output (its pins are in [hardware.md](hardware.md#pins)), so the CPU must space its own accesses [decided: design].

These are the TMS9118's figures. The TMS9918A's data manual gives text mode 2–3.1 µs, a different chip's figure; for the TMS9118 its own 2 µs applies [TI-DM p. 2-4; TI-9118 p. 4-4].

How the two boards' driver spaces them [decided: design]:
- **Everywhere, by default:** 8 µs between VRAM data accesses and 2 µs between register accesses, which is safe in every mode.
- **A fast path, for demos:** 2 µs while BLANK is 0, after a register or address byte, and within the retrace window. The window is timed by a hardware timer from a fall of ~INT the driver saw itself, and closes 300 µs early.
- **Timed from strobe to strobe** by a hardware timer, so an interrupt between accesses can only lengthen the gap.

See [performance.md](performance.md) for what the spacing costs.

## Colours

The sixteen colour codes, with TI's luminance, Y [TI-DM p. 2-17]:

| Code | Colour | Y | Code | Colour | Y |
|---|---|---|---|---|---|
| 0 | transparent | — | 8 | medium red | 0.53 |
| 1 | black | 0.00 | 9 | light red | 0.67 |
| 2 | medium green | 0.53 | A | dark yellow | 0.73 |
| 3 | light green | 0.67 | B | light yellow | 0.80 |
| 4 | dark blue | 0.40 | C | dark green | 0.46 |
| 5 | light blue | 0.53 | D | magenta | 0.53 |
| 6 | dark red | 0.47 | E | gray | 0.80 |
| 7 | cyan | 0.67 | F | white | 1.00 |

Composite video blurs colour, so fine detail survives only where two colours differ in brightness [measured: rev 1, 2026-11-24]:
- **1-pixel detail** in Graphics modes needs colours at least 0.40 apart in Y.
- **Text** needs 0.50 apart: light yellow on dark blue (0.40 apart) failed a cell now and then, and white on dark blue (0.60) never did.
- **Colour edges ring** in brightness: cyan beside medium red undershoots by most of a step.

The terminal's built-in screens are white on dark blue and, for its Apple II profile, light green on black, which the owner prefers for contrast [decided: owner].
