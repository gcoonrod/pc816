# Proposal: raise the +5 V plan from 3.5 A to 5 A

Source tags follow `docs/vdp-uart-guide/README.md`. Citation keys are defined in `parts/sources.md`; any keys this change adds are filed by its tasks. "Power D*n*" and "periphery D*n*" mean decisions of the archived designs [design-power-and-reset](../archive/2026-12-19-design-power-and-reset/design.md) and [design-board-periphery](../archive/2026-12-19-design-board-periphery/design.md).

## Why

The +5 V plan is 3.5 A [decided: owner, 2026-12-19], and the budget leaves little room inside it:
- **The worst case is 3.27 A,** which leaves 234 mA to spare (`hw/power-and-reset.md`, The total).
- **The bounds can exceed the plan.** If the ACT inputs' extra ΔICC and the SRAMs' minimum-cycle current both held, the total would be about 3.55 A, 50 mA over it [inference].

The owner chose a 5 A plan instead [decided: owner, 2026-12-19]. The LM2678T-5.0 is already a 5 A part: it holds 4.85–5.15 V from 0.1 A to 5 A [TI-LM2678 p. 5]. Several parts around it, though, were sized for 3.5 A, and the 12 V 2 A adapter can't supply 5 A out.

## What Changes

- **The plan:** +5 V delivers 5 A continuously inside the closed case. The loads stay as they are, including 375 mA for the PS/2 devices and 300 mA for a cartridge, and the headroom stays spare [decided: owner, 2026-12-19].
  - The budget's 3.27 A then leaves about 1.73 A spare.
  - Every bound at once, about 3.55 A, leaves about 1.45 A.
- **The adapter:** 12 V, 4 A (48 W), in place of 12 V, 2 A [decided: owner, 2026-12-19]. At 5 A out the board draws about 2.7 A from it at TI's typical 84% efficiency, and at most about 3.0 A by a worst-case sum of the losses [TI-LM2678 p. 5; inference].
- **The regulator's cooling:**
  - At 5 A the LM2678 dissipates up to about 4.1 W [TI-LM2678 p. 6; inference].
  - The clip-on 576802B00000G, 30.3 °C/W with compound and the junction-to-case resistance, would put the junction at about 173 °C at 50 °C ambient, over the 125 °C limit [AA-576802 p. 1; TI-LM2678 p. 4; inference].
  - It is replaced by a through-hole TO-220 heatsink of about 10 °C/W or less, chosen by a parts spike.
- **The catch diode:** a Schottky rated above 5 A, because TI requires one rated above the maximum load [TI-LM2678 p. 15]. TI names the MBR745, 80SQ045 and 6TQ045 for through-hole use [TI-LM2678 p. 18]. The SB540's 5.0 A [VS-SB5xx p. 1] isn't above it.
- **The input fuse:** the RUEF500, which holds 3.85 A at 50 °C [LF-RUEF p. 2]. The fuse must now hold while +5 V delivers 5 A, not only at the budget's load.
  - The RUEF250 holds 1.93 A at 50 °C [LF-RUEF p. 2], well below the full-plan input current.
  - The RUEF400's 3.08 A is only 4% above it.
- **The input capacitor:**
  - The second position, C1A, is fitted. At 5 A the input ripple current is about 2.5 A, over one UPM1V102MHD's 1.98 A [NI-UPM p. 6; TI-LM2678 p. 13; inference].
  - Two in parallel match TI's own input table, which carries about 2.5 A [TI-LM2678 pp. 17, 21].
- **Unchanged parts**, each checked at 5 A in design D3:
  - the LM2678T-5.0
  - the inductor
  - the output capacitor
  - the jack and the switch
  - the series diode
  - the PS/2, slot and CF adapter fuses
  - the reset circuit
- **Heat into the case:**
  - At the full plan it is up to about 7.7 W [inference].
  - At the budget's load it is about 3–4 W, as before.
  - The enclosure change vents for the plan.
- **A parts spike comes first.** It chooses the heatsink and the catch diode, and checks their stock and the RUEF500's.

**Out of scope:**
- The board's own load, the voltage budget at that load, and every connector's allowance. The 71 mV copper budget is still worked at the budget's 2.59 A.
- **The enclosure:** venting about 7.7 W, and room for the taller heatsink.
- **The schematic:** footprints.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `power-and-reset`:
  - "A 12 V input on a barrel jack, with a power switch": the adapter is rated for at least 4 A.
  - "The input current is limited by a resettable fuse": the fuse holds while +5 V delivers 5 A.
  - "The regulator's output is 4.85–5.15 V": from 0.1 A to 5 A.
  - "+5 V supplies 3.5 A" is renamed "+5 V supplies 5 A". It gains a scenario for an hour at 5 A in the closed case.
- `audio`: "The amplifier's draw is budgeted" checks the budget against 5 A.

## Impact

- **Parts:**
  - New: a larger TO-220 heatsink, a catch Schottky rated above 5 A, and the RUEF500.
  - Now fitted: C1A, a second UPM1V102MHD.
  - Gone: the 576802B00000G, the SB540 as the catch diode (it stays as the series diode), and the RUEF250.
  - The owner buys a 12 V 4 A adapter.
- **Datasheets:** each new part's datasheet is filed under `parts/`, with an entry in `parts/sources.md`.
- **Research:** a new `research/<date>-5a-supply-parts-spike.md`.
- **Hardware docs:**
  - `hw/power-and-reset.md`: the power chain, the parts table, the total, the input side, the regulator's cooling, the placement rules, the bring-up and the traceability.
  - `hw/board-periphery.md`: its budget lines that quote the 3.5 A plan.
- **No change** to `logic/`, `checks/` or `emu/`. No timing path depends on the supply's current.
