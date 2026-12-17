# The VDP: performance

What VRAM traffic cost on the two boards, why the terminal is 40 × 24 text, and the AVR costs that surprised.
Every figure here is from an MCU driving the bus in software; the last section says what carries over to a real CPU.

## Rules

- **VDP-7.** Space VRAM accesses by the TMS9118's cycle times. ([Why](programming.md#access-spacing))

## The cost of a VRAM write

Measured on rev 1 on 2026-11-24 and on rev 2 during its first terminal flood [measured: rev 1, 2026-11-24; measured: rev 2, 2026-12-15]:

| Board and path | Per VRAM write | What it is |
|---|---|---|
| Rev 1, first driver | 20.5 µs | the bus write alone: a table-driven loop mapped each bit to its pin with variable shifts |
| Rev 1, after the fix | 4.6 µs | the bus write alone, with the mapping as shifts and masks |
| Rev 1, fast path, display on | 9.3 µs | the 8 µs window plus the bus write |
| Rev 2, every write | about 12.4 µs | the driver's 8 µs spacing plus about 4.4 µs of 6502-style bus cycle and loop |

The fast mapping is proven equal to the pin-map table for every byte by a compile-time check and a host test, so the table stays the one record of the wiring [decided: design].

## Copying the screen

The terminal keeps its 40 × 24 screen in the MCU's RAM and copies to VRAM only the rows that changed, once a frame, then the cursor [decided: design]. On rev 2 [measured: rev 2, 2026-12-15]:
- **A row:** 40 characters take 0.54 ms.
- **The whole screen:** 1,008 writes (960 cells and 48 address bytes) take 12.2–12.4 ms of each 16.7 ms frame.
- **What's left:** at the serial line's full rate, about 0.9 ms of each frame is spare, so the copy, not the parsing, uses most of the time.

With the status line on, the longest copy grew to 12.9 ms [measured: rev 2, 2026-12-16]. Scrolling every 40 characters, the first, plainer stage of the terminal took a 400 KB flood at 115,200 baud with nothing lost, at 99.8% of the line's rate, parsing 17.6 µs a byte. The full emulation parses 29.4–29.7 µs a byte and shows 7,985 characters a second, so RTS holds the host for part of each frame, and still nothing is lost [measured: rev 2, 2026-12-15].

## Why 40 × 24 text

The terminal uses text mode's 40 × 24 because the alternatives cost too much [decided: design]:
- **64 or 80 columns** in Graphics II need 4- or 3-pixel glyphs, and composite video blurs 1-pixel detail except between colours far apart in brightness (see [programming.md](programming.md#colours)).
- **A scroll in Graphics II** rewrites 6 KB of patterns at 8 µs a byte: about 50 ms, three frames.
- **Text mode** needs 960 name bytes for a full screen, and its window is 2 µs on the TMS9118 [TI-9118 p. 4-4].

The driver still spaces the terminal's writes 8 µs apart, safe in every mode; text mode's 2 µs was kept as an option should the terminal fall short of its throughput requirement, and it didn't [decided: design; measured: rev 2, 2026-12-15].

A crawl demo hit the same wall in Graphics II: 3,184 bytes an update took about 42 ms on rev 1, of which the 8 µs windows alone account for about 25 ms, so 30 updates a second wasn't reachable at that size and it runs at 20 [measured: rev 1, 2026-11-24].

## Using the windows

The windows are wider when the display isn't being drawn: 2 µs while blanked and for the 4.3 ms of retrace after the interrupt [TI-9118 p. 4-4]. Rev 1's demos used them through a fast write path that times the retrace from the ~INT fall it saw and closes the window 300 µs early [decided: design]. The demos' per-frame budgets on rev 1, against 15 ms for sprite and tile scenes and 30 ms for the bitmap scenes [measured: rev 1, 2026-11-24]:

| Scene | Longest update |
|---|---|
| Sprite scenes | 0.2–2.2 ms |
| Tile scenes | up to 6.4 ms |
| Fire | 25.7 ms |
| Plasma | 21.2 ms |
| Life | 28.7 ms |

## AVR costs that surprised

The AVR has no divider and shifts one bit a cycle, which made several innocent lines expensive [measured: rev 1, 2026-11-24]:
- **A `% 3` per block** cost about 200 cycles; the fire demo took 43 ms until it became a mask.
- **Shifts by a variable count** made Life take 51 ms; walking a mask brought it to 35 ms, and column sums to 28.7.
- **The pin mapping** with variable shifts made a bus write 20.5 µs instead of 4.6.

On rev 2 the same costs broke the serial deadline, not the frame [measured: rev 2, 2026-12-15]:
- **Marking 24 rows changed** with `1ul << r` took about 100 µs on a scroll, and with the UART read only every 16 parsed bytes it left the UART unread for 1.12 ms. A walked bit fixed it.
- **Formatting numbers** divides in software: about 0.3 ms for a status line, and about 2 ms for a statistics line before it was split up.

## What carries over to a real CPU (inference)

These follow from the figures above, and haven't been measured on a CPU-driven bus [inference]:
- **The window doesn't shrink with a faster CPU.** On rev 2, 8 of every 12.4 µs per write are the VDP's window; a fast CPU removes the other 4.4 µs, not the 8. A full text screen at 2 µs a byte is about 2 ms, if every access is placed in a window.
- **Graphics II bitmaps stay expensive.** 6 KB at 8 µs is 49 ms in the active area; only the 4.3 ms of retrace, at 2 µs a byte, moves about 2 KB a frame faster.
- **A CPU with a hardware divider and a barrel shifter** removes the AVR surprises, but a 65C816 has neither, so its costs will look more like the AVR's than a PC's.
