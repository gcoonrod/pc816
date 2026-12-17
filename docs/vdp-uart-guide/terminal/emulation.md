# The terminal: emulation

How rev 2's serial terminal turns a host's bytes into a 40 × 24 text screen on the TMS9118: the glyph plan with reverse video, the screen kept in RAM, the parser, UTF-8 and character widths, the replies, and a board-independent core that is tested on the host.
The terminal is VT220-style; this file keeps what carries over to any text console on this VDP, not the VT220's codes.

## Rules

- **TERM-1.** Keep the screen in RAM as name-table bytes, and copy only the changed rows to VRAM once a frame. ([The screen](#the-screen))
- **TERM-2.** Log every control sequence you don't act on. ([What it leaves out](#what-it-leaves-out))

## The glyph plan

Text mode shows 40 × 24 cells of 6 × 8 pixels, from 256 patterns of 8 bytes, using each byte's top 6 bits, in one foreground and one backdrop colour for the whole screen [TI-DM p. 2-16]. The terminal's 2 KB pattern table [decided: design]:

| Patterns | What they are |
|---|---|
| 0x00–0x1F | the 32 line-drawing and symbol glyphs of DEC's special graphics set |
| 0x20–0x7E | ASCII, from a public 6 × 8 font |
| 0x7F | the error glyph: a reversed question mark |
| 0x80–0xFF | each of the above XOR 0xFC: the same glyph in reverse video |

The chip has no attributes, so the upper 128 patterns are the only way to show reverse video, which menus, status lines and the cursor all need; they cost the chance of a second character set [decided: owner]. A cell in reverse holds its glyph's code plus 0x80. A cell's screen byte *is* its name-table byte, so the copy needs no translation, and the cursor is shown by XORing 0x80 into the byte it writes for its cell, never into the copy [decided: design]. Every rendition a host asks for (bold, underline, blink, colours) is shown as reverse, the one the chip can draw [decided: design].

The new line glyphs are tested on the host: each one's strokes must reach the cell's edges on a shared row and column, so boxes join [decided: design].

## The screen

The terminal keeps its 960-byte screen in RAM, marks a row changed when anything in it changes, and once a frame copies the changed rows and then the cursor to VRAM [decided: design]. A full copy takes 12.2–12.4 ms of each 16.7 ms frame on rev 2, so a scroll (every row changed) is the worst case (see [../vdp/performance.md](../vdp/performance.md#copying-the-screen)) [measured: rev 2, 2026-12-15].

The frame tick comes from the VDP's interrupt: the loop sees the IRQ line low, then reads the status register, which clears F and releases ~INT [TI-DM p. 2-11]. Reading the status only while the line is low avoids losing F to a read on its edge [decided: design]. If the line stays low with F clear, something else holds it; the log says so once and the loop times frames itself [decided: design].

The colours are one setting: white on dark blue, as TI's own text screen uses, or light green on black, chosen for the Apple II profile [decided: owner]. Reverse screen mode swaps them, and the bell swaps them for 100 ms [decided: design].

## The parser

The parser follows Paul Williams' state machine for DEC-compatible terminals (<https://vt100.net/emu/dec_ansi_parser>): ground, escape, escape intermediate, CSI entry, parameter, intermediate and ignore, a swallowed DCS, and the OSC and SOS/PM/APC strings [decided: design]. Its changes [decided: design]:
- OSC also ends on BEL, as xterm's does, because modern hosts send it that way.
- C1 bytes aren't recognised: decoding happens first, and UTF-8 has no C1 bytes.
- At most 16 parameters, each capped at 9999, and one intermediate byte; more, or a colon (sub-parameters), sends the sequence to ignore.
- A character above U+007F inside a sequence spoils it, as an unexpected byte would.
- SGR skips the values after 38, 48 and 58 (`38;5;n`, `38;2;r;g;b`), so a 256-colour 5 isn't read as blink.

A control sequence is CSI, parameters, intermediates and a final byte [ECMA-48 p. 10; ECMA-48 p. 12]. Parsing printable text cost 17.6 µs a byte at first, and 29.4–29.7 µs once character sets, widths and the status line were in [measured: rev 2, 2026-12-15].

## UTF-8 and widths

The decoder is strict, after Unicode's table of well-formed byte sequences, with one error glyph for each maximal subpart of an ill-formed sequence [UNICODE-3 p. 125; UNICODE-3 p. 127]. Unicode's Tables 3-8 to 3-11 are its test vectors [UNICODE-3 p. 128]. A 7-bit setting strips the top bit instead, for hosts like the Apple II whose characters arrive with it set [decided: design].

Characters above U+007E go through a sorted table in flash [decided: design]:
- box drawing (U+2500–U+257F) onto the 11 DEC line glyphs by shape, with heavy, double and rounded lines taking the light glyph
- the symbols the DEC set has (°, ±, £, ·, π, ≤, ≥, ≠, ◆, ▒) and the scan lines and control pictures that ncurses sends for its line drawing in a UTF-8 locale
- curly quotes onto straight ones, dashes onto "-", and the ellipsis onto "."
- anything else onto the error glyph

Widths come from Unicode 15.0's data by Markus Kuhn's wcwidth rules: zero for nonspacing, enclosing and format characters, two for East Asian Wide and Fullwidth, which includes the emoji [decided: design]. The tables take about 1.9 KB of flash. A host whose width table differs misplaces the cursor on that line, so the host tests pin the table and any change is deliberate [decided: design].

## Replies

The terminal answers the identity and status queries with fixed strings [decided: design]:
- **DA** (Device Attributes, `CSI c` or `CSI 0 c`) [ECMA-48 p. 37], and DEC's `ESC Z`: `CSI ? 62 c`, a VT220-class terminal claiming none of the optional features it lacks.
- **The secondary DA:** `CSI > 1 ; version ; 0 c`, which gives the firmware version.
- **DSR** (Device Status Report) [ECMA-48 p. 40]: `CSI 0 n` to `CSI 5 n`, and the cursor position report, CPR, as `CSI row ; column R` to `CSI 6 n` [ECMA-48 p. 35]. DEC's private reports say there's no printer, no user-defined keys and a North American keyboard.

Each reply goes to the host whole, or not at all if the 64-byte transmit queue can't hold it, because half a reply is worse than none [decided: design].

## The host's size

A serial line can't tell the host the screen's size. The host asks with a cursor-position query after moving to row 999, column 999, which the terminal clamps to its last cell; a shell then sets `stty` from the answer, as xterm's `resize` does [decided: design]. With the status line on, text mode's 24 rows leave the host 23, and the answer says so (see [setup.md](setup.md#the-status-line)) [decided: design].

## What it leaves out

The terminal implements the VT220's cursor movement, margins, origin mode, editing, erasing, tabs, character sets and their shifts, saved cursor, the alignment pattern, soft and hard reset, and ten modes [decided: design]. It leaves out [decided: design]:
- 80 and 132 columns, an 80-column window that pans, smooth scrolling, double-size lines and scrollback
- soft fonts, user-defined keys, selective erase, the printer port, and graphics
- colour, national and 8-bit character sets (the upper patterns hold reverse video), 8-bit C1 controls, and VT52 mode

Every control function or string it doesn't act on goes to the debug log as its characters, such as `ignored: ESC [?1049h` [decided: design]. That log is how the gaps that matter show up: on the board, a shell session's logs showed which sequences real programs sent [measured: rev 2, 2026-12-15].

## A board-independent core

`term_core` holds the decoder, the glyph map, the parser, the screen and cursor model, modes, character sets, tab stops, replies, the keyboard's scan-code decoder and key maps, the settings, and Set-Up [decided: design]. It has no Arduino or AVR headers: a host-only header makes any attempt to include them a compile error, so it builds and runs its tests on a PC [decided: design]. It talks to the board only through an output interface (bytes for the host, the bell, Break, log notes), and the board reads its state: the changed-row mask, the cursor, the modes and the LEDs [decided: design].

The board glue is written only against the board's hardware interface, so the same tests run it whole against a model of the board: a test feeds bytes into the model's UART and reads back the model's name table and RTS line [decided: design]. The core is bundled as `reference/term_core`, with its tests.
