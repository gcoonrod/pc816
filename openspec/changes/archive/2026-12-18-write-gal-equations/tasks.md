# Tasks

## 1. Setup

- [x] 1.1 Add the library crate `emu/gal` (package `pc816-gal`) to the emulator's workspace, with `edition.workspace` and `publish.workspace` as `pc816-cpu-gate` has them. Verify that `cargo test -p pc816-gal` runs from `emu/` with no tests and no warnings.
- [x] 1.2 Create `logic/build.sh`.
  - It checks that `galette --version` is the version pinned in `docs/tools.md`, and stops if it isn't.
  - It builds every `logic/*.pld` into its `.jed`.
  - With `--check`, it builds into a scratch directory and fails, naming the GAL, on any difference from a committed `.jed`.
  - `.gitignore` excludes the `.fus`, `.pin` and `.chp` files.

  Verify with one throwaway source: a build, then `--check` passing, then failing after an edit, then the source removed.
- [x] 1.3 Add `logic/README.md`'s skeleton: how to build, check, test and program, and an empty section per GAL. Add the build and check commands to `docs/tools.md` under galette. Verify that every command the README gives runs as written.

## 2. The fuse-map evaluator

- [x] 2.1 Write the `jedec` module (design D8).
  - It reads the fuse list, the fuse checksum and the transmission checksum.
  - It rejects a file whose checksums are wrong, or whose fuse count isn't 5,892 or 2,194.

  Verify with tests on fixtures built by galette, and on copies with a flipped fuse, a wrong checksum and a truncated list.
- [x] 2.2 Write the 22V10 fuse map: the rows of each macrocell, its S0 and S1 bits, AR, SP, and the pins' feedback. Follow galette 0.3.0's `src/chips.rs` and `src/writer.rs`, and credit them in the module's header (MIT).
  - Two-valued evaluation, with combinational feedback iterated to a fixed point, and registers stepped on their clock.
  - Fixture sources in `emu/gal/tests/fixtures/`: AND, OR, XOR, an active-high and an active-low output, a registered toggle, a product-term output enable, AR and SP.

  Verify that every fixture's truth table matches its known table, and that the evaluator's reading of each fuse row matches galette's `.fus` listing.
- [x] 2.3 Write the 16V8 fuse map in its simple, complex and registered modes. Find the mode from the SYN and AC0 bits, and each macrocell's from AC1 and XOR. Verify as in 2.2, with fixtures for each mode, including pins 1 and 11 as the clock and the output enable in registered mode [MC-16V8C p. 11].
- [x] 2.4 Add three-valued evaluation (0, 1, X) and the `hazard` module (design D8).
  - At each event, every input that may change within the event's window is set to X. The GAL is evaluated to a fixed point, then to the settled values.
  - An output that passes through X between two equal values is a hazard. A register that samples an X is a setup violation, except on IORDY and /WAIT, whose two outcomes are both followed.

  Verify with a fixture `Y = A·B + /A·C`: with B = C = 1, a change of A reports a hazard; with the consensus term `B·C` added, it doesn't.
- [x] 2.5 Write the pin-list check (the `programmable-logic` spec's pinout requirement). It parses each `.pld`'s pin list and each pin table in `logic/README.md`, and fails if they differ. Verify with the fixture of 1.2: renaming one pin in the source fails the check and names the GAL and the pin.

## 3. The combinational GALs

Each task writes a GAL's `.pld` and its reference model from the specs and the design, builds its `.jed`, and fills its pin table in `logic/README.md`. Each is verified by the model matching the fuse map on every input combination, `logic/build.sh --check`, and the pin-list check. Each spec scenario that the GAL decides alone gets a test named after it.

- [x] 3.1 The clock-term GAL, from harden D1's equations: 16 combinations.
- [x] 3.2 The address GAL: the region code, the device code and CS2B (design D2). 13 inputs, 8,192 combinations. Its tests include:
  - every page's device code, the VIA range and `$DFE0–$DFFF`
  - VPA-only fetches in the VIA range, which give region 10 and no CS2B
- [x] 3.3 The memory GAL (design D2): 12 inputs, 4,096 combinations. Its tests include:
  - every bank class: RAM 0, RAM 1, the ROM window, the flash and the unmapped banks
  - boot-window reads in bank `$00`, and boot-window writes selecting nothing (`boot-rom` spec)
  - the memory-map scenarios "The VIAs repeat in every bank" and "The rest of the I/O page doesn't repeat", as far as the memory GAL decides them
- [x] 3.4 The VIA GAL: 6 inputs, 64 combinations. Check that every output is one product term, so it adds one `gal_tpd` and no more, as the budget assumes.
- [x] 3.5 The boot GAL, in registered mode (design D1). Its tests cover:
  - every switch setting latched on a rising clock, and held while the switches change
  - the mux in and out of the boot window
  - the power-up state [MC-16V8C p. 6]
  - the `boot-rom` scenarios that it decides
- [x] 3.6 The I/O select GAL (design D7): 8 inputs, 256 combinations. Also check that each strobe output is one product term in which only the strobe input changes, by a three-valued test of every strobe edge.
- [x] 3.7 The interrupt GAL (design D4): 12 inputs, 4,096 combinations. It covers each source's polarity, the status byte, D7, and the output enable only on a held status read. Tests for the `interrupts` spec's register scenarios: `$88`, `$00` and `$92`.

## 4. The wait-state GAL and the bus simulation

- [x] 4.1 Write the `sim` module (design D8).
  - It models the 32 MHz edges E0–E3, FF_A to FF_D, the clock-term GAL's fuse map and PHI2.
  - It models the bank latch, the I/O latch, and device stubs that drive IORDY, /WAIT and the interrupt sources.
  - Its input is a list of bus cycles. It can write any run as a VCD file.

  Verify that a run of SRAM reads and writes shows LE and the CPU '245's /OE at harden D1's edges, and that a test reading the VCD back finds every signal and edge.
- [x] 4.2 Add the `programmable-logic` spec's checks to the simulator: wait counts, one strobe per access, strobe edges, RDY changing only after a rise, LE and the '245 enable, /HOLD's span, buffer windows, and bank qualification. Run the hazard check at every event. Verify that each check fails on a deliberately broken fixture trace, and names the check, the cycle and the signal.
- [x] 4.3 Write the wait-state GAL's reference model from design D6's table: every class, RWB, and IORDY and /WAIT patterns up to three extra waits. Verify with tests of its own: each class's cycle count, and each strobe's start and end edge.
- [x] 4.4 Write the wait-state GAL's equations: RDY, K1, K0, /HOLD, L and the strobes, with the holding terms D6 requires. Build it, and fill its pin table. Verify:
  - The fuse map matches the model from every reachable state, for every class, RWB, and IORDY and /WAIT pattern up to three extra waits.
  - The simulator's checks and the hazard check pass on every device's reads and writes, waited or not.
- [x] 4.5 Settle the fit. If 4.4 can't fit one 22V10, with every product term within its macrocell's limit and no hazard, draw up design D6's split into a sequencer 22V10 and a strobe 22V10, with its pin tables and its effect on the budget, and put it to the owner. Record the outcome in design D6, tagged `[decided: owner, <date>]` if the owner decides. Verify that the outcome is in D6 and that 4.4's checks pass on the GALs chosen.
- [x] 4.6 Write a test for each `system-bus` scenario that the simulation decides, named after it:
  - the wait counts, including the interrupt status register
  - one strobe per access
  - selects held after an access, including the CF write's setup and hold [CF-20 p. 41]
  - access qualification: `$F9:DF20` and `$05:DF60`
  - the I/O bus's buffer window: the VDP read then a fetch, and the UART write's data hold [TI-UART p. 7]
  - the bank address outlasting its selects
  - the RTC: a UART access between the index and the data

  Verify that each test passes and fails when its GAL's equation is broken.
- [x] 4.7 Write VCD files of a read and a write of every I/O-bus device, the flash and the cartridge's I/O into `logic/sim/`, as references for the bench (design D8). Describe in `logic/README.md` how to regenerate them. Verify that regenerating them reproduces the committed files.

## 5. Interrupts, levels and buffers

- [x] 5.1 Write a test for each `interrupts` scenario that the simulation decides: the UART's active-high request, clearing the last request, an empty CF socket with INTRQ pulled down, and an empty slot with /IRQ pulled up. Verify that each passes, and fails if its source's polarity is inverted in the interrupt GAL.
- [x] 5.2 Write the interrupt section of `logic/README.md`.
  - The pulls on each source, from design D4's table.
  - The HCT14's wiring for IRQB and /NMI, and its three spare inverters, left for the power-and-reset change.
  - Why NMIB falls once per pulse: the line's pull-up rise is crossed once, given 0.4 V of hysteresis or more [TI-HCT14 p. 5] and an edge-sensitive NMIB [WDC-816 p. 14].

  Verify that each figure cites its page.
- [x] 5.3 Add design D10's level-audit rows L16–L23 to `logic/README.md`, each citing the driver's and the receiver's datasheet pages. Verify the cited figures on their pages, and that every net that leaves a new or changed GAL appears in a row of the harden audit or the new rows.
- [x] 5.4 Write the clock and RDY buffer's channel table (design D7) into `logic/README.md`. Verify that it matches harden D3 and D7 for channels 1–5.

## 6. The timing budget

- [x] 6.1 Update `checks/timing-figures.toml` as design D10 lists: `dec_in_q`, `io_sel_q`, the CF selects through the buffer, `iobuf_on`, the VDP's and the RTC's strobe edges, write ends and rise-started strobes at `gal_tcf + gal_tpd`, the I/O latch's setup and the RTC's select. Add `gal_tcf` with its citation [MC-22V10 p. 5]. Verify with `uv run checks/timing.py`.
- [x] 6.2 Add the new paths: the interrupt status read, the I/O buffer turning off before the next cycle drives the system bus, and the CF's IORDY rise through its 1 kΩ pull-up. Verify that each cites every figure it uses.
- [x] 6.3 If any path fails, including the slot I/O write's data hold, fix it in the equations as design D10 says, and rerun group 4's checks. Verify that `uv run checks/timing.py` shows 0 failing and 0 unverified, and `uv run pytest checks` passes. Record the new margins in `checks/README.md`.
  - Two paths failed. The owner chose fixes for both [decided: owner, 2026-12-18]: PHI2 on the memory GAL's /OE terms, with the flash held through its wait by L (design D11), and the CF read's data counted from -IORD's fall (D10). Group 4's checks gained a bus hand-off check and two scenarios.

## 7. Integration

- [x] 7.1 Run the whole change's checks:
  - `openspec validate write-gal-equations --strict`
  - `cargo test` in `emu/`
  - `uv run pytest checks`
  - `uv run checks/timing.py`, with 0 failing and 0 unverified
  - `logic/build.sh --check`, with every committed JEDEC file reproduced

  Verify that all of them pass on a clean checkout.
- [x] 7.2 Present the owner with the review points: the eight GALs, the boot GAL replacing the 74HCT175, the interrupt status register's cost, the I/O page's repeats, the RTC firmware rule, the fit outcome of 4.5, and the budget's new margins. Verify that the owner approves, and record it in the design's Status line.

## Workflow follow-up

- The emulator change tests the two new rule-checker scenarios: a repeat address in the I/O page, and a second RTC data access after one index write.
- The schematic change takes its parts, pinouts, level-audit rows and buffer channels from `logic/README.md`.
- The power-and-reset change takes the HCT14's three spare inverters and gives the boot GAL a clean clock edge.
- Commit and archive this change when the owner asks.
