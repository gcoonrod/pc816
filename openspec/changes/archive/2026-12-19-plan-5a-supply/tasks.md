# Tasks

The parts spike runs first, and its choices gate every document edit after it (design D10). This change edits documents only. Each part a task chooses is recorded with its manufacturer's part number, its distributor and stock on the day checked, and the datasheet figure that qualifies it, cited. Each figure from the script gives its inputs beside it, so it can be rechecked by hand.

## 1. The parts spike

Write the findings to `research/2026-12-19-5a-supply-parts-spike.md`, in the form of the earlier spikes in `research/`. Put each downloaded datasheet in its own new directory in the scratchpad until task 2 files it.

- [x] 1.1 Choose the heatsink (design D4):
  - TO-220, through-hole with PCB solder pins, bolted to the tab with an M3 screw.
  - At most 10.5 °C/W in natural convection at about 4 W, read from the maker's curve, not the nominal figure.
  - In production and stocked.

  Record each candidate's height. Verify: a table with each candidate's resistance at 4 W (cited), height, stock and the junction it gives at 5 A, 11.3 V and 50 °C; the chosen part passes, or the table shows why none does.
- [x] 1.2 Choose the catch diode (design D5):
  - A through-hole Schottky with an average forward current rating above 5 A [TI-LM2678 p. 15].
  - A reverse rating of at least 19.5 V, preferably 40–45 V [TI-LM2678 p. 13].
  - In production and stocked. Axial leads are preferred over TO-220.

  Start from TI's list [TI-LM2678 p. 18]. Verify: a table of candidates with their ratings cited. For the chosen part, its dissipation at 5 A from its own forward curve, and its junction at 50 °C at least 25 °C below its rated maximum.
- [x] 1.3 Check the stock of the RUEF500 and of a second UPM1V102MHD (design D6, D7). Verify: the spike records each one's distributors, stock and the date checked.
- [x] 1.4 Rerun `plan5a.py` with the chosen heatsink's and diode's figures, at the budget's 3.27 A and at 5 A, from 11.3 V and 12 V. Copy the script into the spike's scratchpad folder beside the others. Verify:
  - U1's junction is at or below 105 °C at 5 A and 11.3 V.
  - The full-plan input current is at least 10% below the RUEF500's 3.85 A hold at 50 °C.
  - The peak switch current is below 5.75 A at 15 V.
  - The spike records each result with its inputs.
- [x] 1.5 Write the spike's recommendation and present it to the owner. Record the decisions as `[decided: owner, <date>]` in design D4 and D5. If no heatsink passed 1.1, the owner chooses between a lower plan and a heatsink of 10.5–15.5 °C/W (design D10), and the design, the proposal and the `power-and-reset` delta are edited to match. Verify: `openspec validate plan-5a-supply --strict` passes after any edit.

## 2. Datasheets and sources

- [x] 2.1 File each new datasheet under `parts/<maker>/<series>/`, and add its key to `parts/sources.md` in the existing entries' form: document, revision, where it's stored, page numbering, and its source URL and hash. Verify: every key the spike and the edited documents cite resolves to a `parts/sources.md` entry, and each stored file opens and matches its recorded hash.

## 3. The power document

All of these edits are in `hw/power-and-reset.md`.

- [x] 3.1 Update the status line to name this change beside `design-power-and-reset`. In "The power chain":
  - **The diagram:** the 12 V 4 A adapter, F1 as the RUEF500, C1A fitted, the new heatsink and the new catch diode.
  - **The parts table:**
    - the adapter's row, with D8's 5.5 × 2.1 mm plug check
    - F1, C1/C1A, the heatsink and D2
    - D1's row stands on its own, no longer "as D1"
  - **Its "Meets" line** names "+5 V supplies 5 A".
  - **Its notes:**
    - Remove the LM2676 fallback note, which a 5 A plan rules out.
    - Reword the plug check for the 4 A adapter.

  Verify: every row cites its datasheet page, and `grep -n '3\.5 A\|2 A adapter\|RUEF250\|576802' hw/power-and-reset.md` finds no line that still describes the current design.
- [x] 3.2 In "The total" and its bullets:
  - The plan becomes 5 A [decided: owner, 2026-12-19], with 1,734 mA spare.
  - The bound case of about 3.55 A leaves about 1.45 A.
  - "Within the plan" names the renamed requirement.

  Verify: the arithmetic matches 5,000 − 3,265.8 mA, and the board's rows are unchanged.
- [x] 3.3 Replace "The input side" table with two columns, the budget's 3.27 A and the plan's 5 A, from task 1.4's run with design D9's duty cycle. Rows:
  - the input power and current
  - F1's hold at 50 °C and its drop
  - C1 and C1A's ripple current
  - D1's and D2's dissipation and junctions
  - L1's peak current
  - U1's peak switch current
  - J1 and SW1

  Rewrite the notes below the table: the adapter's margin, the adapter stopping a short, and C1A fitted. Verify: each row's inputs are beside it, and each part's figure is inside its cited rating.
- [x] 3.4 Replace "The regulator's cooling" table with the budget's load and 5 A, at 11.3 V, for:
  - the new heatsink with compound
  - 4 in² of copper alone
  - bare

  Update the heatsink bullets: bolted, M3, compound, no insulator. Give the heat into the case at both loads, with its parts. Verify: the junction at 5 A is at or below 105 °C with the chosen heatsink, and the heat figures sum from their parts.
- [x] 3.5 Update "Placement rules for the layout change":
  - the new heatsink's height and footprint
  - the catch diode's mounting and copper, from task 1.2
  - a note that the voltage budget is still worked at the budget's load, so a change that uses the spare redoes it (design, Non-Goals)

  Verify: the rules name the chosen parts by part number.
- [x] 3.6 Update the bring-up:
  - **Step 13** runs from the 12 V 4 A adapter with a 5.5 × 2.1 mm plug.
  - **Step 14** takes the regulator to 5 A with a bench load.
  - **A new step** after 17: the 5 A soak from design D10. An hour in the closed case: +5 V within 4.85–5.15 V, F1 holds, and U1's tab temperature corrected to a junction at or below 125 °C.
  - **Step 17's** tab-rise figure comes from the new heatsink at the board's load.

  Renumber the later steps and every reference to them. Update the traceability table and its closing paragraph for "+5 V supplies 5 A", "The input current is limited by a resettable fuse" and "The regulator's output is 4.85–5.15 V". Verify: every scenario in this change's `power-and-reset` delta names a bring-up step, and every step reference in the document points to the right step.

## 4. The periphery document

- [x] 4.1 In `hw/board-periphery.md`, update the lines that quote the 3.5 A plan: the "Meets" line of "The current budget's new rows", the total's bullet, and the uncertainties bullet (50 mA over becomes about 1.45 A spare). Keep the LM386's 16 Ω note only as an option, since the margin is no longer needed. Verify: `grep -n '3\.5 A' hw/board-periphery.md` finds nothing, and the totals match task 3.2's.

## 5. Integration checks

- [x] 5.1 Run the change's checks:
  - `openspec validate plan-5a-supply --strict`
  - the link check and the citation-tag check over `hw/`, the spike, `parts/sources.md` and this change

  Verify:
  - `openspec validate` passes.
  - Every link resolves and every tag's key is defined.
  - `grep -rn '3\.5 A' hw/` finds nothing that describes the current design.

## Workflow follow-up

- Commit the change when the owner asks. Ask the owner first whether it goes on the `define-system-architecture` branch, which is open as pull request 1, or on a new branch.
- Archive the change with a spec sync, after the owner's review. Then repoint the change's relative links, one directory deeper, and any links into it from `hw/`.
