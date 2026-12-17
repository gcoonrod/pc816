# The VDP: testing

How the project proved its VDP boards: a VRAM test that names the failing line, a one-pattern check fast enough for power-up, a reference renderer written from TI's rules, and a comparator that judges a captured composite picture against it.
All 60 mode tests pass on both boards; the renderer is bundled as `reference/render.py`.

## Rules

- **VDP-10.** Don't judge the sprite flags in text mode or while the display is blanked. ([Why](behaviour.md#5s-in-text-mode-and-while-blanked))

## The VRAM test

A write-and-read-back test of all 16 KB with 22 patterns [decided: design]:
- the constants 0x00, 0xFF, 0x55 and 0xAA
- a walking 1 through bits 0–7, and a walking 0 through bits 0–7
- each address's low byte, and its high bits, which expose address lines that have no effect

It runs 360,448 reads in about 8 s on rev 1, and passes on both boards [measured: rev 1, 2026-11-24; measured: rev 2, 2026-12-12].

It keeps statistics rather than a log of failing addresses, which wouldn't fit in the MCU's 6 KB of RAM [decided: design]:
- **Per data bit,** over the constant and walking patterns: how often a bit written 1 read 0, and a bit written 0 read 1. That names a stuck line.
- **Per pair of data bits** (28 pairs): how often two bits written different read back equal. That names a bridged or coupled pair.
- **Per address bit** (14): how often a failing read holds exactly what was written at the address with that bit flipped. That names an address line that has no effect.

The report names each failing line as RDn with its byte bit, its DRAM and its DQ pin, and flags any coupled pair that the board's layout puts close together, such as rev 1's two pairs of tracks 0.127 mm apart [decided: design]. The board-independent code is in `reference/vdp_core/src`, with the test's host tests in `reference/test`.

## The power-up check

At power-up the terminal can't spend 8 s, so it writes one pattern through all 16 KB and reads it back: `low8(a) XOR high6(a)`, the address's low byte XOR its six high bits [decided: design]. It finds a fault without naming it [decided: design]:
- Two addresses that differ in one address bit hold different bytes, so a dead address line shows.
- Every data bit is 0 and 1 beside every other bit, so a stuck or bridged data line shows.
- It can't say which line: address bits n and n + 8 change the same data bit. On a failure the full test runs and its report goes to the log.

With it, the self-test still has the cursor up in under 1 s: on rev 2 the whole self-test took 0.40 s [measured: rev 2, 2026-12-16].

## The reference renderer

A host program renders what the VDP should show from its 8 registers and a 16 KB VRAM image, written only from TI's rules [decided: design]:
- an indexed-colour image of 284 × 243: a 13-pixel left border, 256 active pixels and a 15-pixel right border across; 27 top border lines, 192 active and 24 bottom down [TI-DM p. 3-8]
- the status flags the frame should produce: 5S with its number, and C
- all four modes and sprites, with the sprite rules: the 0xD0 terminator, four sprites a line, lower numbers in front, colour 0 transparent [TI-DM pp. 2-17 to 2-28]

Where TI's documents are silent it raises an error or predicts nothing, and no test may depend on that behaviour [decided: design]. It has host tests of its own, and is `reference/render.py` in the bundle [decided: design].

## The capture comparator

The board's composite output goes to a USB capture device, read by ffmpeg at 720 × 480 [measured: rev 1, 2026-11-24]:
- about 2.56 capture pixels to a VDP pixel across, and 2.1 lines to a VDP line down: the device doubles each line, so moving sprites show no combing
- the capture shows the board's screen about 0.3 s late
- calibration found x = 2.635·f − 16.6 and y = 2.100·f − 17.8, with blur σ 1.05 pixels across and 0.64 down

Each run calibrates, tests the comparator, then judges [decided: design]:
1. **Colours:** blanked, the whole screen is the backdrop, so one capture per colour code learns how each looks. Colours too close to tell apart become one class; black and transparent always do.
2. **Geometry:** coded colour bars map the frame to the capture on each axis, and still calibrate a cropped picture.
3. **Self-test:** the comparator must pass the calibration screen and fail a copy with one cell changed, at that cell only. If not, the run stops.
4. **Colour probes:** 4 × 4 blocks where the expected picture is one colour, classified to the nearest learned colour.
5. **Detail,** per character cell: the expected picture is turned into brightness, blurred like the capture, and correlated with it. A normalised correlation of 0.6 passes; 0.45–0.6 passes if the cell matches its own content better than any other on the screen.
6. **Not judged:** cells whose colours are less than 40 brightness levels apart, and anything outside the visible frame, which is reported, never passed.

Solid cells beside a different colour are judged by their interior colour, because colour edges ring in brightness [decided: design; measured: rev 1, 2026-11-24].

Screens for detail tests use colour pairs at least 0.40 apart in TI's luminance, and text at least 0.50 [decided: design]. The first runs failed tests whose pairs were closer, with every colour probe passing: the fault was the test, not the board [measured: rev 1, 2026-11-24].

## Electronic checks

Some checks need no camera [measured: rev 1, 2026-11-24]:
- **~INT:** high for 100 ms with IE clear; low within a frame with IE set; released by one status read.
- **The frame period,** against 16.688 ms ± 1%.
- **The sprite flags,** over four frame-synchronised status reads, against the renderer's prediction.
- **Uploads:** each screen's 16 KB VRAM CRC must match. A full upload took about 4 s over the MCU's serial link, a small change about 0.7 s.

## The mode tests

60 tests cover every mode, every backdrop colour, blanking, every base register's bits at 0 and 1, all four sprite sizes, sprite priority, transparency, the early clock and the screen edges, the flags and ~INT [measured: rev 1, 2026-11-24]. They take about 2½ minutes with the capture [measured: rev 2, 2026-12-12].

When a test fails, what it points at [decided: design]:

| Failure | Look at |
|---|---|
| ~INT tests | the interrupt path and its pull-up; the flag tests can't run until it passes |
| A mode wrong, its relocation pair partly right | the base-register bit that differs between the pair: usually a VDP address line |
| Colour probes fail, detail passes | the composite path: the 470 Ω load, the buffer, the capture's colour settings |
| Detail fails in a pattern of cells | an offset means name-table addressing; a garbled glyph, pattern data |
| Calibration or self-test fails | the capture, not the board |

When the board and the renderer disagree, the evidence decides which is wrong, and a fix to the renderer or the tests gets a host test of its own [decided: design].
