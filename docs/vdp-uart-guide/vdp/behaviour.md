# The VDP: behaviour beyond the manuals

What the TMS9118 did on the bench where its manuals are silent, or where a reading of them needed confirming.
Every entry was measured on a board; where the manuals say nothing, tests mustn't depend on the behaviour.

## Rules

- **VDP-10.** Don't judge the sprite flags in text mode or while the display is blanked. ([5S in text mode and while blanked](#5s-in-text-mode-and-while-blanked))

## 5S in text mode and while blanked

Text mode shows no sprites [TI-DM p. 2-23], yet the status register reports the fifth-sprite flag there [measured: rev 1, 2026-11-24]:
- In text mode the status reads 0xC1 (5S, fifth-sprite number 1) every frame, whatever the sprite table holds: terminated at entry 0, all 32 sprites off the screen, or R5 moved.
- Blanked, it reads 5S with number 17 (0xD1) in Graphics I, and 25 (0xD9) in text mode.
- Graphics I with a terminated sprite table reads a clean 0x80.

The manuals don't define the flags in these states, so the mode tests predict nothing for them and don't judge them [decided: design].

## Sprite flags where the manual does speak

Read over four frame-synchronised status reads, the flags match the data manual exactly [measured: rev 1, 2026-11-24; TI-DM p. 2-11]:
- Sprites 0–3 and 9 on one line give 5S with fifth-sprite number 9 (0xC9); four on a line give no 5S.
- Overlapping opaque sprites set C, and so do overlapping sprites of colour 0, which are transparent.
- Separate sprites, and sprites after the 0xD0 terminator, don't set C.
- The same holds over Graphics II and Multicolor pictures.

## The 4/16K bit

R1's 4/16K bit has no visible effect on the TMS9118, at 0 or 1 [measured: rev 1, 2026-11-24], as the programmer's guide says ("Don't Care") [TI-VPG p. 5-2].

## The frame period

The data manual's frame is 262 lines of 342 pixel clocks, 16.688 ms [TI-DM p. 3-8]. Measured by timing ~INT [measured: rev 1, 2026-11-24; measured: rev 2, 2026-12-12]:

| Board | MCU clock | Frame period |
|---|---|---|
| Rev 1 | the Nano Every's internal 16 MHz oscillator | 16,715 µs average of 60 (16,708–16,724), +0.16% |
| Rev 2 | a 20 MHz crystal oscillator | 16,686 µs, −0.01% |

Rev 1 timed the frame against its MCU's internal RC oscillator and rev 2 against a crystal, and rev 2's figure matches the manual's [measured: rev 2, 2026-12-12].

## Power-up state

At power-up VRAM holds whatever the DRAMs came up with, so the first status reads can show 5S from that garbage while the display is blanked: on rev 1 they read 0xD1 then 0x8F 20 ms later, and on another power-up 0x51 then 0x80 [measured: rev 1, 2026-11-24].

F is set every frame and cleared by a read, which makes two status reads 20 ms apart a quick test that the VDP is scanning: the second read shows F again [measured: rev 1, 2026-11-24].

## Where text mode starts

Text mode's left border is 19 pixel clocks, 6 more than the graphics modes' 13 [TI-DM p. 3-8]. Calibrated from a capture, the text area starts at 18.95 pixel clocks, where the manual says 19 [measured: rev 1, 2026-11-24].

## Composite colour edges

Through composite video and a USB capture device, a sharp colour edge rings in brightness: a cyan-to-medium-red edge undershoots by about 29 of a 31-level step [measured: rev 1, 2026-11-24]. A comparison of a captured picture against an expected one must judge a solid cell beside a different colour by its interior, not by correlation at its edges [decided: design]. More in [testing.md](testing.md#the-capture-comparator).

## A missed interrupt is a slow frame

A demo once ran three times too slowly because its register table left IE clear: ~INT never came, and every wait for a frame ran out its 50 ms timeout [measured: rev 1, 2026-11-24]. The host model of the firmware now fails if code waits for a frame with IE clear [decided: design].
