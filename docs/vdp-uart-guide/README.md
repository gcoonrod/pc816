# TMS9118 VDP and TL16C550A UART: a development guide

What one project learned about driving a TMS9118 video display processor and a TL16C550A UART from a 6502-style bus, in hardware and software, written to seed a new project: a 286-class, PC-like computer built around a WDC W65C816S. Each fact is tagged with its source, and every hard rule is in [rules.md](rules.md).

## How to use it

Import this file from the new project's `CLAUDE.md`, and read a topic file only when a question needs it:

```
@docs/vdp-uart-guide/README.md
```

The line assumes the bundle was unpacked at `docs/vdp-uart-guide/`; change the path if it went elsewhere. Then:
- **Before designing or reviewing** anything that touches the VDP, the UART or their bus, read [rules.md](rules.md). It is short, and each rule links to its reason.
- **For a figure,** go to the topic file below, then to the cited page in `datasheets/`; [sources.md](sources.md) maps each key to its file and its page numbering.
- **For behaviour on a 65C816,** start with [65c816/checklist.md](65c816/checklist.md). Everything there is unverified reasoning.

## What it covers, and what it doesn't

**Covers:** the TMS9118 with 16 KB of DRAM and composite video; the TL16C550A with RS-232 drivers; a buffered 6502-style bus joining them; a PS/2 keyboard; a 40 × 24 text terminal built on them; and how each was tested.

**Doesn't cover:** the 65C816 itself beyond its bus (memory, decoding, firmware); the TMS9918A's successors; 80-column video; DEC's VT220 manuals (left out of the bundle); the boards' layout, power supplies and case; anything not built or measured, except where marked inference.

## The two boards

Facts tagged `measured` come from one of the project's two boards:
- **Rev 1** (2025): a TMS9118 with two TMS4416 DRAMs, an NTSC composite output, and an Arduino Nano Every (an ATmega4809) wired straight to the VDP's pins. It passed all 60 of the project's picture tests.
- **Rev 2** (2026): a bare ATmega4809 driving a buffered 6502-style bus in software, at about 1 MHz, to a TMS9118 and a TL16C550A, with RS-232 on a DE-9, a PS/2 keyboard, a battery-backed clock and a logic-probe header. Its firmware is a VT220-style serial terminal at 40 × 24.

Neither has a real CPU on its bus. Where a lesson depends on the MCU driving the bus, the file says so.

## Read this when…

| Question | File |
|---|---|
| How do I wire the VDP: pins, bit order, clock, reset, VRAM, video, power, logic levels? | [vdp/hardware.md](vdp/hardware.md) |
| What do the VDP's ports, registers, modes, status flags and colours do? How far apart must accesses be? | [vdp/programming.md](vdp/programming.md) |
| What does the chip do that the manuals don't say: 5S in text mode, the frame period, power-up state? | [vdp/behaviour.md](vdp/behaviour.md) |
| How do I test VRAM, or judge the composite picture automatically? | [vdp/testing.md](vdp/testing.md) |
| What does a VRAM write, a screen copy or a scroll cost? Why 40 columns? | [vdp/performance.md](vdp/performance.md) |
| How do I strap and clock the UART, wire RS-232 and the DE-9? What are its bus timings? | [uart/hardware.md](uart/hardware.md) |
| How do I set up the UART, handle errors, flow control, and keep up at 115,200 baud? | [uart/programming.md](uart/programming.md) |
| How do I test the UART, the port and its handshakes, and the whole terminal from a host? | [uart/testing.md](uart/testing.md) |
| How are the strobes, selects, idle state and interrupts made, and how fast can the bus go? | [bus/6502-bus.md](bus/6502-bus.md) |
| What must change for a W65C816S: levels, the bank byte, hold times, RDY, stray cycles? | [65c816/checklist.md](65c816/checklist.md) |
| How is a text terminal built on the VDP: glyphs, reverse video, parser, UTF-8, replies? | [terminal/emulation.md](terminal/emulation.md) |
| How do I read a PS/2 keyboard, send it commands and handle repeats? | [terminal/keyboard.md](terminal/keyboard.md) |
| How are settings stored, and how do the status line, self-test and fault codes work? What did an Apple II host teach? | [terminal/setup.md](terminal/setup.md) |
| How did the project work: tests, models, logs, citations, tools? | [practices.md](practices.md) |
| Which document is a key, where is it, and how do its pages map? | [sources.md](sources.md) |

## Source tags

Every fact in a topic file carries one of these tags:

| Tag | Means |
|---|---|
| `[TI-DM p. 2-4]`, `[TI-DM Table 2-2]` | A document and where in it. The key is defined in [sources.md](sources.md), which says which file in `datasheets/` it is and how printed pages map to PDF pages. Separate several with `;`. |
| `[measured: rev 2, 2026-12-15]` | Measured on the bench: which board, and the date. |
| `[decided: owner]`, `[decided: design]` | A choice, by the project's owner or in a design. |
| `[inference]` | Reasoning that no document or measurement confirms. It appears only in sections whose heading ends "(inference)", and in the 65C816 checklist. |

A cited page is the document's printed page; a measured figure holds for that board on that date.

## In the bundle

- **This guide:** the files above.
- **`datasheets/`:** every document a tag cites, under its maker's name. Nothing else is bundled.
- **`reference/`:** the project's board-independent code, with its tests: `vdp_core` (the VRAM test and its diagnosis, the font), `vdp_driver` (spacing and register copies), `term_core` (the terminal), `render.py` (the reference renderer) and `test`.
- **`STAMP`:** the commit and date the bundle was packed from. The guide is a snapshot: record new findings in the new project's own docs.
- **`tools/check.py`:** checks the guide's links, tags, sizes and sources. Run `uv run tools/check.py` in the bundle after editing it.
