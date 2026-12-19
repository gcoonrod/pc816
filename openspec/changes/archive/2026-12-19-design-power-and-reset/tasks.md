# Tasks

The parts spike runs first, and its decision gates everything after it (design D11). The durable record of this change is a new document, `hw/power-and-reset.md`, which the schematic change draws from, as it draws the GALs from `logic/README.md`. Each part a task chooses is recorded with its manufacturer's part number, its distributor and stock on the day checked, and the datasheet figure that qualifies it, cited.

## 1. The parts spike

Write the findings to `research/<date>-power-parts-spike.md`, in the form of the earlier spikes in `research/`. Put each downloaded datasheet in its own new directory in the scratchpad until task 2 files it.

- [x] 1.1 Find the LM2676T-5.0's support parts, in production and through-hole (design D2, D11):
  - the inductor, from or equivalent to the tables [TI-LM2676 pp. 17–19]
  - the output capacitor, matching a table entry's capacitance and ESR, with its ripple-current rating
  - the input capacitor, rated for ≥ 1.5 A RMS and ≥ 1.3 × the highest input voltage [TI-LM2676 p. 13]
  - the 3 A catch Schottky
  - the IC's own stock

  Verify: the spike's table gives each part's figures beside the datasheet's requirement, and each row passes or is marked as failing.
- [x] 1.2 Check the DS1813-5's lifecycle and stock. If it is at end of life or unstocked, choose the TL7705ACP's CT for a hold of ≥ 100 ms from the 0.65–2.6 ms per 0.1 µF range [TI-TL7705A p. 5], with its pull-ups. Verify: the spike records the status, the date checked and, for the fallback, the hold-time calculation.
- [x] 1.3 Download the MAX232E's datasheet and confirm three things: its pin-for-pin match with the MAX232, its charge-pump capacitor values, and its ±15 kV IEC rating. Check the MAX232ECN's stock. (It is obsolete, so the MAX232EIN is ordered; the rating is ±15 kV air-gap and ±8 kV contact.) Verify: a pin-by-pin table against the MAX232 [TI-MAX232], and the capacitor values and ESD rating cited by page.
- [x] 1.4 Choose the three polyfuses (design D4):
  - **Input:** holds about 2 A at 25 °C, with a derated hold of ≥ 1.4 A at the case's internal temperature.
  - **PS/2:** holds 0.5 A, with a resistance one hour after a trip that leaves each port ≥ 4.5 V at 375 mA from a 4.85 V rail [IBM-KBD p. 50].
  - **Slot:** resistance one hour after a trip ≤ 0.17 Ω.

  If no 0.5 A part meets the PS/2 criterion, list the next hold ratings that do, for the owner to choose. Verify: a drop calculation for each fuse, from its datasheet's resistance figures.
- [x] 1.5 Choose the barrel jack, the power switch, the series input Schottky, the VDP branch's ferrite and the power LED's resistor:
  - **Jack:** 5.5 × 2.1 mm, through-hole, ≥ 2 A.
  - **Switch:** ≥ 3 A at 12 V DC.
  - **Schottky:** ≥ 3 A.
  - **Ferrite:** DC resistance ≤ about 0.1 Ω, rated for ≥ 275 mA.

  Verify: each part's rating, cited, against its criterion.
- [x] 1.6 Compute the LM2676's dissipation and junction temperature at 2.7 A out and 12 V in, with the chosen parts, by the datasheet's method [TI-LM2676]. Do it for 4 in² of copper [TI-LM2676 p. 4] and for a clip-on heatsink. Verify: the junction stays under 125 °C [TI-LM2676 p. 4] at 50 °C ambient, with the margin stated. Record which cooling the layout needs.
- [x] 1.7 Write the spike's recommendation: the LM2676T-5.0 path, or the TSR 3-2450 if any support part failed 1.1. Present it to the owner and record the decision as `[decided: owner, <date>]` in design D2 and D11. If the TSR 3-2450 is chosen, these change:
  - D2
  - the regulator requirement in the `power-and-reset` delta, to the module's band (design, risks)
  - the budget's distribution allowance

  Verify: `openspec validate design-power-and-reset --strict` passes after any edit.

## 2. Datasheets and sources

- [x] 2.1 File the datasheets, each under `parts/<maker>/<part>/`:
  - `inbox/DS1813.pdf` and `inbox/lm2676.pdf`. Check that the latter's SHA-256 still matches the scratchpad copy, 2f3085e42097cc93….
  - The TSR 3, TL7705A, MCP130 and MAX232E datasheets.
  - The datasheet of each part task 1 chose.

  Add each to `parts/sources.md` in its existing form (document, revision, stored at, retrieved from, pages), under the keys `TI-LM2676`, `TI-LM2678`, `TR-TSR3`, `MX-DS1813`, `TI-TL7705A`, `MC-MCP130`, `TI-MAX232E`, and a key for each part the spike chose or cites. Verify: every file named in `parts/sources.md` exists, and every key cited in this change's artifacts has an entry here or in the guide's `sources.md`.
- [x] 2.2 Open every page this change cites under a new key, and confirm the figure. Correct any citation that is wrong, in every artifact that carries it. Verify: the spike lists each citation checked, with its result.

## 3. The supply's budgets

Start this group only after task 1.7's decision.

- [x] 3.1 Create `hw/power-and-reset.md`. Give it the power chain (design D1) with every chosen part. Give it the current budget (design D3), with the "everything else" row replaced by each part's maximum supply current from its datasheet, cited. Verify: the board's total and the grand total are recomputed, and the grand total is ≤ 3.5 A, the plan (design D3).

- [x] 3.2 Add the voltage budget to `hw/power-and-reset.md`:
  - the regulator's floor
  - the ripple's low excursion, from the chosen output capacitor's ESR and the inductor's ripple current
  - the ferrite's drop at 275 mA
  - the PS/2 and slot fuses' drops

  Verify: by the calculation, every IC sees ≥ 4.75 V, each PS/2 port ≥ 4.5 V and the slot's contacts ≥ 4.75 V.
- [x] 3.3 Add the input side to `hw/power-and-reset.md`: the input current at full load, the input fuse's derated hold, the input capacitors' ripple current, and the series Schottky's dissipation. Also add the regulator's cooling from 1.6. Verify: each figure is cited or marked `[inference]`, and each is within its part's rating.

## 4. The reset tree and the straps

- [x] 4.1 Update `logic/README.md`'s 74HCT14 section:
  - Gates 4–6 get their nets (design D6), and the note that ties their inputs to ground is removed.
  - The boot GAL's pin 1 connects to gate 5's /RESET.

  Update the pin comment in `logic/boot.pld` to match. Verify: `logic/build.sh --check` passes, so the JEDEC file is unchanged, and `cargo test -p pc816-gal` passes from `emu/`, including the pin-list check.
- [x] 4.2 Add a reset section to `hw/power-and-reset.md`:
  - the tree's diagram and gate assignment
  - the supervisor, or the fallback task 1.7 chose
  - the button and the keyboard controller's input, the 10 µs pulse, and the rule that its output is never driven high
  - BE's and ABORTB's 10 kΩ pull-ups
  - the CF socket's grounded -OE, with the rule that a card changed with the power on needs a power cycle [CF-20 p. 56]

  Verify: each `power-and-reset` requirement on reset, the straps or the CF mode is named beside the paragraph that meets it.
- [x] 4.3 Add rows to `logic/README.md`'s logic-level audit, after L25, in its existing columns:
  - the DS1813's RST into gate 4, both levels against VT+ and VT− [MX-DS1813 p. 4; TI-HCT14 p. 5]
  - gate 4 into the UART's MR
  - gate 5 into RESB, both VIAs' RESB, the VDP's RESET (released at ≥ 3.5 V [TI-9118 p. 4-1]) and the boot GAL's pin 1
  - gate 6, through 33 Ω, into the CF's -RESET and the slot's /RESET
  - the BE and ABORTB pull-ups into the CPU

  Verify: every row gives the driver's guaranteed level and the receiver's threshold, each cited by page, and passes at 4.75 V.
- [x] 4.4 Add the CF series resistors to `checks/timing-figures.toml` as a figure with its source and note. Charge it against every CF setup and access path. On every hold path, charge it to the strobe and give the data no credit. Rerun `python3 checks/timing.py` and the tests in `checks/test_timing.py`. Verify: every CF path passes, the new write-data-hold margin is recorded in `checks/README.md` if it lists margins, and the tests pass.

## 5. Connector protection, sockets and decoupling

- [x] 5.1 Add a connector-protection section to `hw/power-and-reset.md`:
  - the two 33 Ω DIP-16 networks, with each CF line assigned to a resistor
  - the MAX232E and its capacitors from 1.3
  - the rule that each connector's metal shell is tied to the ground plane at the connector

  Verify: all 16 lines in the `power-and-reset` spec are assigned, each to one resistor.
- [x] 5.2 Add a sockets and decoupling section to `hw/power-and-reset.md`:
  - **Sockets:** the machine-pin sockets, with each part's pin count.
  - **Decoupling:** 0.1 µF at every IC, and the VDP branch with its ferrite and 10–50 µF [TI-9118 p. 4-1].
  - **Power LED:** with its resistor.
  - **Placement rules for the layout change:** design D10, and the regulator's layout guidance [TI-LM2678 pp. 11, 26].

  Verify: every IC in the current budget's rows has its decoupling counted.
- [x] 5.3 Add a power-and-reset bring-up procedure to `hw/power-and-reset.md`, for the `board-bring-up` change to adopt:
  - empty sockets
  - +5 V at the regulator and at the far end of the rail
  - reset on a scope, from the button and from a manual pull of the keyboard controller's line
  - the obsolete parts fitted last
  - the solid-screen picture check

  Verify: each `power-and-reset` scenario that can only be checked on the board maps to a step.

## 6. Integration checks

- [x] 6.1 Check that every requirement in this change's three delta specs is met by a section of `hw/power-and-reset.md`, a row of the logic-level audit, a timing path, or a bring-up step. Write the mapping as a table at the end of `hw/power-and-reset.md`. Verify: no requirement is unmapped, and `openspec validate design-power-and-reset --strict` passes.
- [x] 6.2 Check every source tag and relative link in this change's artifacts, `hw/power-and-reset.md` and the edited part of `logic/README.md`. Verify: each `[KEY p. N]` resolves to `parts/sources.md` or the guide's `sources.md`, and each relative link opens a file that exists.

## Workflow follow-up

- Review the applied change with the owner, and commit only when asked.
- Archive the change with a spec sync. Then repoint its relative links, which move one level deeper.
- The follow-ups for other changes are listed in `proposal.md` under "Out of scope".
