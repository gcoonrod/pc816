# Tasks

## 1. The planning document and project guidance

- [x] 1.1 Update the planning document's clock line and storage line in `PC816_Planning_Document.md`:
  - clock (line 14): 8 MHz, with RDY wait states for slow devices
  - storage (line 15): the CF card in 8-bit True IDE mode on the buffered I/O bus
  - Each change points to this change. Verify that `git diff PC816_Planning_Document.md` changes only those two lines.
- [x] 1.2 Update the matching constraint bullets in `CLAUDE.md` (the clock and wait states, and storage) to agree with the planning document. Verify by reading both side by side.

## 2. Datasheets and sources

- [x] 2.1 Create `parts/sources.md` in the format of the guide's `sources.md`: each key with its maker, file and printed-to-PDF page mapping.
  - Point to the guide's bundled keys used here (WDC-816, TI-UART, TI-9118, TI-DM, IBM-CTL, IBM-KBD) without copying their files.
  - Verify that every source key in `proposal.md`, `design.md` and `specs/` resolves to an entry here or in the guide's `sources.md`.
- [x] 2.2 Fetch these datasheets into `parts/<maker>/`: W65C22S, AS6C4008, SST39SF040, ATF22V10C, ATF16V8, 74AC573, 74ACT245, 74AC244, 74AC74, 74HCT175, DS12885 and DS12C887.
  - The owner saves any that a site refuses into `/inbox/`.
  - Verify that each PDF opens and has an entry and page mapping in `parts/sources.md`.
- [x] 2.3 Fetch three more sources and record each the same way:
  - the NW12887's README and schematic, pinned to a commit
  - the CompactFlash specification's sections on True IDE mode and PIO timing
  - the USB HID Usage Tables, for the Keyboard/Keypad page
  - Verify the same way as 2.2.
- [x] 2.4 Cite the CF specification's page that makes SET FEATURES subcommand 01h, 8-bit transfers, mandatory in True IDE mode, and add the citation to design D10. Verify that the cited page says so.
- [x] 2.5 Compare the DS12885 PDIP-24, DS12C887+ and NW12887 pinouts pin by pin, including pins 2, 3, 20 and 21 (RCLR). Record the socket's wiring in design D11 with citations. Verify that every pin has a cited row, and that the three parts agree on every pin the board connects.

## 3. Cited figures and the timing-budget script

- [x] 3.1 Write `checks/timing.py`, run with uv, and its tests.
  - It reads figures from `checks/timing-figures.toml`, each with a value and a source tag, and computes every path in design D5.
  - It fails on a negative margin, and on any figure tagged `[inference]` or unverified.
  - Verify that `uv run pytest checks/` passes, including tests where a negative margin and an untagged figure each fail the run.
- [x] 3.2 Enter every figure from the datasheets of group 2, with its tag:
  - every row of D5
  - the paths the specs add:
    - the VIA select's setup
    - the VDP's MODE setup before ~CSW
    - RDY's rise at the CPU through its buffer and series resistor (the pull-up was dropped in favour of a driven RDY)
    - the CPU '245's turn-off against tBAS
    - the clock distributor's output skew
    - the slot's ROM-read, I/O-read and I/O-write budgets
  - Verify that `uv run checks/timing.py` prints a margin for every path.
- [x] 3.3 Settle the zero-wait SRAM path and the VIA select's setup. If either fails, apply its fallback from the design's risks, and update design D5 and the `system-bus` and `memory-map` specs to match. Verify that both paths pass in the script. (Settled by the owner's choice: the VIAs' selects skip the bank byte, their register selects pass through a 16V8, the bank latch is an SN74ABT573AN, and LE opens a quarter cycle late from a 32 MHz Johnson counter. See design D1, D3, D4, D8 and D12.)
- [x] 3.4 Settle the VDP's wait states. If MODE setup fails with 2 wait states, change the VDP to 3 with its strobe starting at W1, in design D3 and D5 and the `system-bus` spec's wait-state table. Verify that the script's VDP rows pass.
- [x] 3.5 Size RDY's series resistor from RDY's total load capacitance, and record the value in design D3. Verify that the script's RDY row passes. (RDY became driven when the design was revised; it was a pull-up.)
- [x] 3.6 Set the DS12885's wait states from its datasheet. Replace "at most 2" in the `system-bus` spec with the number, and remove the question from design's Open Questions. Verify that the script's RTC rows pass.
- [x] 3.7 Hand the first board's bench checks to a later `board-bring-up` change [decided: owner, 2026-12-18]. The board is built only after the schematic and layout change, which follows this one. Verify that:
  - each figure only the board can give carries `pending = "board-bring-up"` in `checks/timing-figures.toml`: `clk_skew`, `ff_skew`, `phi2_duty_err`, `cpu_bank_drive_min` and `bus_float_hold`;
  - so do the two paths those figures decide: the CPU '245's turn-off against the bank byte, and the SRAM write's data setup;
  - the measurements and their fallbacks are in the `board-bring-up` entry of the follow-up below.
- [x] 3.8 Confirm or correct the slot's budgets in the `expansion-slot` spec:
  - a 120 ns ROM
  - I/O reads within 200 ns
  - write data valid 150 ns before the strobe ends and held 40 ns after it
  - Replace their `[inference]` tags with the script's result. Verify that the slot rows pass.
- [x] 3.9 Replace every remaining "(unverified)" figure in `design.md` with a cited figure. Verify that:
  - `grep -n "unverified" openspec/changes/define-system-architecture/design.md` finds nothing
  - `uv run checks/timing.py` exits 0, and every path it reports as pending awaits `board-bring-up`
  - `openspec validate define-system-architecture --strict` passes

## 4. Tools

- [x] 4.1 In `docs/tools.md`, record:
  - the programmer, the owner's XGecu TL866II
  - the software and version used with it: Xgpro or `minipro`
  - the device entry to choose for each part, including which of the two ATF22V10C entries matches the parts bought: with or without the power-down pin

  Verify by finding each recorded entry in the software's device selector. (Done with minipro 0.7.4. It lists more than two ATF22V10C entries. The match for galette's files is `ATF22V10C(UES)`, with power-down kept off, and the `…CEXT` entries are the ones to avoid.)
- [x] 4.2 Record pinned versions of Calypsi, cc65 (ca65), galette, PlatformIO, KiCad 10 and the Rust toolchain in `docs/tools.md`, with install commands. Verify that each tool's version command prints the pinned version.
- [x] 4.3 Smoke-test the toolchains:
  - Compile a one-equation GAL source with galette for the ATF22V10C and the ATF16V8, and load each `.jed` into the programmer's software without programming a chip.
  - Build an empty Calypsi C program for the 65816.
  - Verify that both steps succeed. (Done 2026-12-18: galette, Calypsi and minipro all passed. `docs/tools.md` records the results.)

## 5. The emulator's CPU core

- [x] 5.1 Fork `m65c816` to the owner's GitHub account, at the commit of version 0.2.4 that the spike tested. The owner approves the fork before it's made. Verify that the fork exists, and that its head is that commit.
- [x] 5.2 Create the Rust workspace in `emu/`, with a `rust-toolchain.toml`, depending on the fork as a git dependency pinned to a commit. Verify that `cargo build` succeeds in `emu/`.
- [x] 5.3 Move the spike's SingleStepTests harness into `emu/` as the regression gate.
  - A script fetches SingleStepTests/65816 at a pinned commit into an ignored directory, so the suite is never committed.
  - One command runs all 5,080,400 tests.
  - If the scratchpad copy at `/private/tmp/claude-503/s/654582239259/scratchpad/w65c816-spike/harness-m65c816/` is gone, rebuild the harness from the spike's report.
  - Verify that every final state passes, and that address, data, VDA, VPA, VPB and RWB pass on every cycle.
- [x] 5.4 Turn the spike's probes into `cargo test` tests:
  - IRQ masked by the I flag
  - D cleared on interrupt entry
  - RTI in emulation mode taking 6 cycles
  - an interruptible MVN
  - the page wrap in emulation mode with the direct page at $00
  - WAI and STP
  - Verify that `cargo test` passes in `emu/`.
- [x] 5.5 Document the gate in `emu/README.md`:
  - how to run it
  - the rule that upstream changes are merged only after it passes
  - the measured throughput
  - the suite and datasheet's disagreement on the read-modify-write internal cycle [WDC-816 pp. 36–42]
  - Verify that the documented commands run as written, and that throughput is at least 10 times real time at 8 MHz.

## 6. Integration

- [x] 6.1 Check the change as a whole. Verify that:
  - `openspec validate define-system-architecture --strict` passes
  - `uv run checks/timing.py` exits 0, and every path it reports as pending awaits `board-bring-up`
  - `cargo test` and the suite gate pass in `emu/`
  - every source key resolves (2.1)
- [x] 6.2 The owner reviews the settled design and specs, especially anything groups 3 and 4 changed. Verify that the owner's approval is recorded in the change. (Approved by the owner on 2026-12-18 [decided: owner].)

## Workflow follow-up

- Archive the change after the owner's review. That creates `openspec/specs/` for the five capabilities.
- Start the later changes, as their own proposals:
  - the GAL equations and their host models
  - the emulator's bus, devices and rule checker
  - power and reset
  - interrupt combining and the I/O page's layout
  - the audio path
  - composite video output
  - connectors
  - the schematic and layout
  - **board bring-up** (`board-bring-up`), on the first board's probe header. Record each measurement as `[measured: ...]` and remove its `pending` mark in `checks/timing-figures.toml`:
    - the CPU's earliest bank-byte drive after PHI2 falls, against the CPU '245's turn-off (`cpu_bank_drive_min`). If they overlap, add series resistors on the CPU's D0–D7.
    - how long the floating bus holds its level (`bus_float_hold`)
    - the skews `clk_skew` and `ff_skew`
    - PHI2's high and low times at the CPU's pin, whose difference from 62.5 ns is `phi2_duty_err`. If the SRAM write's data setup still fails with the measured figures, fit the 30 MHz oscillator and record PHI2 as 7.5 MHz [decided: owner].
    - LE's opening against the CPU's PHI2 fall, which should be 16–38 ns
    - the CPU's PHI2 fall against RS0–RS3, CS1 and CS2B at a VIA's pins, which should be ≥ 10 ns
    - the bank latch's high level at the SRAM's A16–A18, which should be ≥ 2.4 V
    - Verify that `uv run checks/timing.py` exits 0 with no path pending.
  - the enclosure
  - the firmware architecture
