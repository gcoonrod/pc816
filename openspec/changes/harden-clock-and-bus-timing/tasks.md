# Tasks

## 1. Datasheets and sources

- [x] 1.1 Fetch the SN74ACT74, SN74ACT244 and SN74ACT573 datasheets into `parts/ti/`.
  - Key them TI-ACT74, TI-ACT244 and TI-ACT573, with page mappings in `parts/sources.md`.
  - For each, record TI's through-hole DIP orderable part and its status.
  - Verify that each PDF opens and has an entry, and that its VIH, VIL, delays and DIP status are on the pages its entry maps.
- [x] 1.2 Fetch the datasheets of the oscillator cans that design D8 names into `parts/<maker>/`, keyed in `parts/sources.md`: the ECS-2100, the CTS MXO45 and MXO45HS, and the Abracon ACH and ACO.
  - The owner saves any that a site refuses in `/inbox/`.
  - Verify that each can's output levels, edge times and pinout are cited, and replace D3's `[inference]` pinout tag with the citations.
- [x] 1.3 Read the W65C22N's columns in WDC-VIA: DC levels, supply range, AC timing, IRQB and port drive.
  - Check whether it is available in DIP.
  - Record the findings in design D7, with page citations.
  - Verify that every W65C22N claim in D7 cites a page, and that its AC timing has been checked against each VIA path in the budget.
- [x] 1.4 Try again to read the 6502.org threads on two subjects: the '245 fighting the 65C816's bank byte, and series resistors in the data bus. Include forum.6502.org topic t=2438.
  - Record what they say, with links, in the design's risk entry. If the site can't be reached, record that.
  - Verify that the risk entry no longer says "unconfirmed" without a dated note.

## 2. Logic levels and the owner's remaining decisions

- [x] 2.1 Complete design D7's level table. It covers:
  - every net in the architecture where a TTL-level output drives a CMOS-level input. The TTL-level outputs are the GALs and the ABT573. The CMOS-level inputs are on the W65C816S, the W65C22S and 74AC parts.
  - the transition-rate limit of every clock input: the clock buffer's input from the can, and the '74s' clock pins

  Verify that each row cites both ends at the supply's limits, and that every net in arch D1, D3, D6, D12 and D14 that crosses families is in it.
- [x] 2.2 The owner decides a fix for each short crossing in D7.
  - The recommendation is ACT74s, an ACT244 for '244 #2 and ACT573s. For the VIAs, it is the W65C22N or an ACT buffer.
  - Record each decision in D7, tagged `[decided: owner, <date>]`.
  - Re-audit the changed rows, and update the proposal's parts impact.
  - Verify that every row of D7's table passes with its fix.
- [x] 2.3 The owner confirms or changes design D2 (DIR from RWB) and D8 (the oscillator stock).
  - Record each decision in its section, tagged `[decided: owner, <date>]`, and take "recommended; the owner confirms" out of both headings.
  - Verify that neither heading still awaits the owner.

## 3. The timing budget

- [x] 3.1 Add `--osc MHZ` and `--set NAME=VALUE` to `checks/timing.py`, and tag each path's output line as scaling or fixed (design D6).
  - Add these tests to `checks/test_timing.py`:
    - at 32, 30, 28, 24, 20 and 16 MHz, no path's margin shrinks as the clock slows
    - every fixed path passes at 32 MHz or is pending
    - `--set` rejects a name that isn't a figure
  - Document both options in `checks/README.md`.
  - Verify that `uv run pytest checks/` passes, and that `uv run checks/timing.py --osc 28` matches the spike's 28 MHz column for every budget path.
- [x] 3.2 Enter the new figures with their tags:
  - `act245_ten_min`, `act245_tpd_min` and `cpu_t_dhw`
  - `d0_series`
  - the '74s' VIH and VIL
  - `clk_edge` and `gal_tmin_light`, both pending `board-bring-up`

  Verify that the script loads the file, and that each figure's citation is on the page its key maps.
- [x] 3.3 Apply design D1:
  - Update the clock comment at the top of `checks/timing-figures.toml`.
  - Move the AND terms' figures from the I/O GAL to the clock-term 16V8 [MC-16V8C p. 5].
  - Add N1: the '245 drives D0–D7 only after the bank latch's hold.
  - Redefine "CPU '245 on before read data are due", and the VIA read, with the one-period delay.
  - Add RWB set up at the clock-term GAL before the edge at PHI2's rise, with RWB's valid time cited from WDC-816.

  Verify that N1 is at least +23 ns at 32 MHz before `pkg_skew`, that the two read paths are about 5.2 ns, and that the run has no failing path.
- [x] 3.4 Apply N2:
  - Replace the floating-bus form in "VIA write: data hold" and "SRAM write: data hold" with the case of the '245 still on.
  - Mark the VIA path pending `board-bring-up`, naming P4 as its rescue.
  - Verify margins of about −0.5 ns (pending) and +2.0 ns.
- [x] 3.5 Apply N3:
  - Derive `pkg_skew` from `clk_edge` and the '74s' thresholds.
  - Charge it on every path that relates flip-flops in different packages (design D3).
  - Verify that each of these includes it: the Johnson counter's D hold, the bank latch's hold, the LE and '245-enable flip-flops' D hold, and N1. Also verify that no path uses a figure for the can's own edge.
- [x] 3.6 Add two paths, and the series delay:
  - the DIR path from design D2, as decided in 2.3, pending `board-bring-up` with P3 as its rescue
  - the slot ROM-window write path that the `expansion-slot` spec promises
  - `d0_series` in every path between the CPU's pins and the CPU '245

  Verify that the DIR path is PENDING, the slot path passes, and the margins don't change with `d0_series` = 0.
- [x] 3.7 Use `gal_tmin_light` in the VIA select and RWB holds, pending `board-bring-up`, with P4 and P5 as their rescues. Verify that both paths report PENDING with about 0.5 ns.
- [x] 3.8 Re-enter the figures of every part changed in 2.2, and rerun. Verify that `uv run checks/timing.py` reports 0 failing and 0 unverified, and that every fixed path passes at 32 MHz or is pending with a rescue in design D6's table.
- [x] 3.9 Record two results in `checks/README.md`: the margins with P3's 100 Ω fitted (`--set d0_series=1.7`), and the highest oscillator frequency at which every path then passes.
  - Update design D6's table with the script's final margins.
  - Verify that README's commands run as written, and that its numbers and pending counts match a run.

## 4. Design write-up

- [x] 4.1 Check design D9 against the final figures file: every pending figure and path appears with a probe point that the `system-bus` spec's probe header or test points provide. Verify by listing the pending items from a run of the script and matching each to a D9 row.
- [x] 4.2 Record design D3's socket wiring and buffered-clock links with the pinouts cited in 1.2, and D4's resistor positions with their default parts. Verify that every pin and position named in D3 and D4 has a citation or a `[decided: ...]` tag.

## 5. Whole-change check and owner review

- [x] 5.1 Check the change as a whole. Verify that:
  - `openspec validate harden-clock-and-bus-timing --strict` passes
  - every source key in the proposal, the design and the spec delta resolves in `parts/sources.md` or in the guide's `sources.md`
  - `uv run pytest checks/` passes, and `uv run checks/timing.py` reports 0 failing and 0 unverified
  - every scenario in the spec delta is verified by a task here or by a measurement in design D9
- [x] 5.2 The owner reviews the settled design, the budget and the spec delta. Record the approval in the design's status line, tagged `[decided: owner, <date>]`. Verify that the status line carries it.

## Workflow follow-up

- Archive the change, syncing the `system-bus` delta into its main spec.
- Start the schematic change, carrying the tables of design D3, D4, D5 and D7 into it.
- The `board-bring-up` change measures everything in design D9.
