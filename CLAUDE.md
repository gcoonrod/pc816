# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## The project

PC816 is one hobby-built personal computer, roughly an IBM PC/XT in capability, built around a WDC W65C816S: "What if IBM went with the 65816 instead of the 80286?" The owner's requirements are in [PC816_Planning_Document.md](PC816_Planning_Document.md). It is the source of truth, so re-read it before any design decision. These constraints shape every choice:

- **Through-hole parts only.** Simple PLDs (GAL/22V10 class) are allowed; CPLDs are not.
- **An 8 MHz system clock, with wait states made by holding RDY low.** The owner first wanted 4 MHz or more with no wait states. Two things forced wait states: the TL16C550A's write-data hold, and the owner's choice to keep the VDP and the UART off the VIAs. The target then became 8 MHz. Every wait state must work correctly.
- **Fixed peripherals:** TMS9118 video with 16 KB VRAM; a TL16C550 UART; a PS/2 keyboard and mouse; a parallel RTC with battery backup; IDE (a CF card) in 8-bit True IDE mode on the buffered I/O bus; a PC-speaker beep; a 25-pin parallel port.
- **Memory map:** a 64 KB system ROM, 512 KB of RAM, a BASIC ROM, space for RAM expansion, and MMIO.
- **Software:** a custom DOS, EhBASIC or OSI MS BASIC, and function-test ROMs.
- **Reuse known working designs**, starting with the forums at 6502.org, rather than inventing circuits. KISS and YAGNI.
- **Get it right the first time.** JLCPCB makes the PCB and JLC3DP the enclosure, and a respin of either is expensive. The owner assembles the boards by hand.

## The repository

The repo was started from the ASID Labs design template. Most top-level folders (`architecture/`, `requirements/`, `research/`, `parts/`, `hw/`, `logic/`, `fw/`, `mech/`, `test/`, `checks/`, `reviews/`, `plan/`) are still empty placeholders, and nothing builds yet. What the template does define:

- **OpenSpec** manages changes, with the `spec-driven` schema (`openspec/config.yaml`): specs go in `openspec/specs/` and change proposals in `openspec/changes/`. The `openspec` CLI is installed.
- **`project.yaml`** holds only the name and rev. Each signed gate is recorded in `plan/gates/` and as a git tag, both written by the sign-off.
- **`/inbox/`** (gitignored) is where the owner saves files by hand when a site refuses a download, such as datasheets.

## The VDP and UART guide

@docs/vdp-uart-guide/README.md

The guide comes from an earlier project that drove a TMS9118 and a TL16C550A from an ATmega4809 over a 6502-style bus generated in software. It was written to seed this project. Treat the whole folder as read-only reference: don't edit it, build it or run its tools. Record PC816's own findings in this repo's docs.

- **Read `docs/vdp-uart-guide/rules.md` before designing or reviewing** anything on the VDP, the UART or the I/O bus.
- **`docs/vdp-uart-guide/65c816/checklist.md` is the file most specific to PC816.** All of it is unverified inference, and several of its conclusions bear on the clock and wait-state goal:
  - At 4 MHz, PHI2 is high for about 125 ns, but a VDP read through HCT glue needs about 240 ns. VDP cycles therefore need a stretched clock or wait states.
  - With RDY wait states, an I/O strobe made from PHI2 pulses on every waited clock, and each pulse is a separate VDP access. Make the strobe from the wait-state logic instead, or stretch PHI2.
  - The VDP has no ready signal, so its 2–8 µs spacing between accesses must be kept by software, at any clock speed.
  - The I/O data buffer must be off while PHI2 is low, because the bank byte is on D0–D7 then.
  - Qualify every I/O decode with VDA, and touch 8-bit I/O ports only with M = 1.
- **The datasheets are bundled** in `docs/vdp-uart-guide/datasheets/`, including the W65C816S, the HCT glue, the TMS9118/TMS9918A family, the TL16C550A, the MAX232 and IBM's PS/2 references. `sources.md` maps each citation key to its file and each printed page to its PDF page. Scanned documents with no text layer, such as `TI-9118`, must be read as page images (`pdftoppm -f N -l N -png FILE out`).
- **The reference code is C++17 written for an AVR.** A 65C816 toolchain may compile only C, so port its design rather than its code. Read its tests in `reference/test/` as a statement of the behaviour to keep.

## Working practices

The owner used these on the earlier project ([practices.md](docs/vdp-uart-guide/practices.md)), and they apply here unless the owner says otherwise:

- **Cite the datasheet page** for every register value and timing figure in code and docs. Tag every fact by its source, as the guide does: `[KEY p. N]`, `[measured: board, date]`, `[decided: owner]` or `[decided: design]`, or `[inference]`.
- **Keep logic that doesn't touch hardware in a core** with no hardware headers, and test it on the host.
- **When the board and a reference disagree,** find out which one is wrong before fixing either, and give the fix a test.
- **Keep a dated bench log, newest first.** Each entry records the firmware version, the power source, what was connected, what passed, what failed, the cause and the fix.

## Commands

PC816 has no build or tests of its own yet. The guide's README mentions its own commands, `uv run tools/check.py` and `pio test`. They only maintain the guide itself, so they don't belong to this project's workflow.
