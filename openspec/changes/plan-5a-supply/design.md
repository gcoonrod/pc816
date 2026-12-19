# Design: raise the +5 V plan from 3.5 A to 5 A

Source tags follow `docs/vdp-uart-guide/README.md`; keys are in `parts/sources.md`. "Power D*n*" means a decision of the archived [design-power-and-reset](../archive/2026-12-19-design-power-and-reset/design.md). The figures below come from `/private/tmp/claude-503/s/870766957060/scratchpad/p5a/scripts/plan5a.py`, run with `python3 -I`. It follows the power spike's method (`research/2026-12-19-power-parts-spike.md`, section 1.6 and "Option 1"), with one correction (D9). Every figure from it is `[inference]` unless a datasheet is cited beside it.

## Context

See proposal.md, "Why". The power chain is recorded in `hw/power-and-reset.md`. In short:
- **The input:** a 12 V adapter, then the PJ-002AH jack, F1, the switch, and D1, an SB540 in series.
- **C1:** one UPM1V102MHD, with a second position, C1A, left empty.
- **U1:** an LM2678T-5.0 with the clip-on 576802B00000G heatsink.
- **The rest of the buck:** L1 (22 µH, a Bourns 2100LL-220 or a Murata 1422311C), D2 (an SB540 catch diode) and C3 (a UPM1A222MHD).

The parts were sized for 3.5 A out, and the budget is 3.27 A.

What the LM2678 already allows at 5 A:
- **Output:** 4.85–5.15 V from 0.1 A to 5 A, 8–40 V in, at any junction temperature [TI-LM2678 p. 5].
- **Current limit:** 5.75–8.75 A [TI-LM2678 p. 6].
- **Switch resistance:** at most 0.225 Ω at 5 A [TI-LM2678 p. 6].
- **Junction:** the top of the recommended range is 125 °C [TI-LM2678 p. 4].

The case's internal air is taken as 50 °C (power D3), and the lowest adapter voltage as 11.3 V (power D1).

## Goals / Non-Goals

**Goals:**
- Every part in the power chain is rated for continuous 5 A out, at 50 °C, with its margin stated.
- U1's junction stays at or below about 105 °C at 5 A, leaving 20 °C of margin to the 125 °C limit.
- One consistent calculation gives the input side and the cooling, at the budget's load and at 5 A (D9).

**Non-Goals:**
- **The board's loads.** No load changes, and the budget's rows stay as they are.
- **The voltage budget,** still worked at the budget's load. Its 71 mV copper allowance covers 2.59 A on the main rail. A later change that uses the spare must redo it.
- **The connector allowances and their fuses:** PS/2 375 mA (F2), the slot's 300 mA (F3) and the CF adapter (F4).
- **Forced-air cooling.**

## Decisions

### D1. The plan: 5 A, with the headroom spare

+5 V delivers 5 A continuously in the closed case [decided: owner, 2026-12-19].
- **The loads stay as they are.** The cartridge keeps 300 mA and the PS/2 devices 375 mA [decided: owner, 2026-12-19].
- **The spare:**
  - The budget's 3,265.8 mA leaves 1,734 mA spare.
  - The bound case, about 3.55 A with every uncertainty at its worst, leaves about 1.45 A.
- **Alternative considered:** raising the cartridge allowance to 1 A. That needs a larger F3, a new slot voltage budget (its copper margin is 29 mV at 300 mA), and a change to `expansion-slot`. The owner kept the allowance.

### D2. Keep the LM2678T-5.0 and its inductor

5 A is the LM2678's own rating (Context), so it stays, along with its footprint and support parts.

**Peak switch current at 5 A.** The 2100LL is powdered iron: 22 µH with no current, 11.8 µH at 7.5 A [BO-2100LL p. 23.3]. Interpolated:

| Input | L1, sagged | Ripple, p-p | Peak | Against ICL ≥ 5.75 A |
|---|---|---|---|---|
| 15 V (the highest taken, power D1) | 14.5 µH | 1.04 A | 5.52 A | 0.23 A of margin |
| 12 V | 14.6 µH | 0.90 A | 5.45 A | 0.30 A of margin |

[TI-LM2678 p. 6; BO-2100LL p. 23.3; inference]

- **This is TI's own design point.** At 5 A and 15 V, TI's nomograph picks L46, 15 µH [TI-LM2678 pp. 17–18], which gives the same ripple, about 1.0 A [inference].
- **The ripple is 21% of 5 A,** under the 30% the selection assumes [TI-LM2678 p. 13].
- **The Murata 1422311C** sags less: it is rated 11 A to the point where L falls to 60% [MU-1400 p. 1]. Its peak is therefore lower [inference].
- **L1's heating** at 5 A is about 13 °C, scaling the 2100LL's 30 °C rise at 7.5 A by (5 / 7.5)² [BO-2100LL p. 23.3; inference]. Its loss is 0.30 W.

**Alternatives considered:**
- **A 5 A module.** The power spike's fallback, the Traco TSR 3, is a 3 A part [TR-TSR3 p. 1].
- **Two regulators sharing the load.** That adds parts and a load split for no gain over a 5 A IC already on the board (KISS).

### D3. Parts kept, checked at 5 A

| Part | At 5 A out, 11.3 V in, worst | Rating | Source |
|---|---|---|---|
| Jack J1, PJ-002AH | 2.96 A | 5.0 A | [SS-PJ002AH p. 1] |
| Switch SW1, 100SP1T1B1M2QEH | 2.96 A | 5 A at 28 V DC | [ES-100 p. 1] |
| Series diode D1, SB540 | 2.96 A; 1.42 W at the 0.48 V bound; junction 86 °C at 25 °C/W | 5.0 A; TJ 150 °C | [VS-SB5xx pp. 1–2; inference] |
| Output capacitor C3, UPM1A222MHD | ripple 1.04 A p-p, about 0.30 A RMS | 1.71 A RMS | [NI-UPM p. 3; inference] |
| C3's low excursion | 35 mV at −10 °C (30 mV at the budget's load) | inside the voltage budget's ripple term at the budget's load | [NI-UPM p. 3; inference] |
| VDP ferrite FB1 | 275 mA, unchanged | 6 A | [WE-74276032 p. 1] |

- **C3 stays TI's table entry.** One Nichicon PL C5 is listed for both 15 µH and 22 µH at 5 V [TI-LM2678 p. 20], so the sagged inductor stays inside a tested combination.
- **D1 stays an SB540.** Its 2.96 A is below its 5.0 A rating. The catch diode leaves the SB540 (D5), so D1 no longer shares a part number with it.

### D4. The heatsink: about 10 °C/W or less, bolted

**U1's dissipation, worst case:**

| Load | Input | U1's dissipation |
|---|---|---|
| 5 A | 11.3 V | 4.06 W |
| 5 A | 12 V | 3.87 W |
| 3.27 A, the budget | 11.3 V | 1.85 W |

[TI-LM2678 p. 6; inference]

**The junction at 5 A and 11.3 V,** at 50 °C ambient. The total resistance is the heatsink's, plus RθJC 2 °C/W [TI-LM2678 p. 4], plus 1 °C/W assumed for the compound [inference].

| Heatsink | Junction |
|---|---|
| 576802B00000G, 27.3 °C/W | 173 °C, fails |
| 15 °C/W | 123 °C, 2 °C of margin |
| 12 °C/W | 111 °C |
| 10 °C/W | 103 °C, 22 °C of margin |
| 8 °C/W | 95 °C |

[AA-576802 p. 1; TI-LM2678 p. 4; inference]

**The choice.** A TO-220 heatsink with PCB solder pins, at most 10.5 °C/W in natural convection at about 4 W:
- **Mounting:** bolted to U1's tab with an M3 screw and thermal compound, with U1 standing vertically.
- **No insulator.** The tab is at ground [TI-LM2678 p. 3].
- **Copper:** the 4 in² of ground copper around the leads stays [TI-LM2678 p. 5]. It isn't credited.
- **The datasheet figure:** a heatsink's natural-convection resistance depends on its dissipation. The spike reads each candidate's curve at 4 W, not its nominal figure [inference].
- **At the budget's load,** the same heatsink puts U1 at about 70–74 °C [inference].

**Chosen: the Boyd 529702B02500G** [decided: owner, 2026-12-19]. The spike's section 1.1 has the full comparison.
- **Thermal:** 7.5 °C/W at 4 W, read from Boyd's curve. U1's junction is 92 °C at 5 A [BY-BLC p. 56; inference].
- **Size:** 25.4 mm tall, with a 41.91 × 25.40 mm footprint and two solder pins on 25.40 mm centres [BY-BLC p. 56].
- **The alternate** is the Wakefield-Vette 647-10ABEP, at 8.2 °C/W and the same height [WV-647 p. 72].
- **The lead fit.** The LM2678's NDZ leads are formed, and end 21.59 mm from the tab's hole [TI-LM2678 PDF p. 38]. So the heatsink's hole must sit about 18.3 mm above the board for the leads to pass through it. The chosen part's hole is 18.29 mm up [BY-BLC p. 56; inference].

**Alternatives considered:**
- **The clip-on 576802B00000G:** fails at 5 A.
- **4 in² of copper alone,** 45 °C/W [TI-LM2678 p. 5]: fails by a wider margin.
- **A fan:** another part, more noise, and another load on +5 V. Rejected.
- **Laying the tab on a copper pour:** the datasheet's figures are for a vertical TO-220 [TI-LM2678 p. 5], so a pour would need its own thermal model. Rejected.

### D5. The catch diode: a through-hole Schottky rated above 5 A

**The criteria** [TI-LM2678 pp. 13, 15]:
- An average forward current rating above 5 A.
- A reverse rating of at least 1.3 × 15 V = 19.5 V. 40–45 V is preferred.
- Through-hole, and in production.

**TI's list.** Its through-hole "5 A or more" parts at 40 V are the 1N5825, MBR745, 80SQ045 and 6TQ045 [TI-LM2678 p. 18]. The 1N5825 is a 5 A part, so it doesn't meet "greater than ILOAD max". The spike may also take another maker's part if it meets the criteria.

**Its dissipation.** The average current is (1 − D) × 5 A, about 2.0–2.2 A. At an assumed 0.50 V that is about 1.0–1.1 W [TI-LM2678 p. 13; inference]. The spike recomputes it from the chosen part's forward curve. The diode's junction at 50 °C ambient must stay at least 25 °C below its rated maximum.

**Axial leads are preferred.**
- An axial part cools through its leads and copper, as the SB540 does.
- A TO-220 Schottky's tab is its cathode, which here is the switch node [inference]. That puts a large copper area on the fastest-switching net, near the regulator corner the VDP is kept away from (power D10).
- A TO-220 part is taken only if no axial part qualifies. It then gets copper of its own, not U1's heatsink.

**Chosen: the Panjit SBM1045VSS,** axial DO-201AD, 10 A and 45 V [PJ-SBM1045 p. 1; decided: owner, 2026-12-19]. The spike's section 1.2 has the comparison.
- **Its loss** at 5 A is at most 1.04 W, at 0.47 V.
- **Its junction** is 89.6 °C at its 38 °C/W, against 150 °C [PJ-SBM1045 p. 1; inference].
- **The alternate** is the Panjit SBM845LSS, 8 A, on the same footprint [PJ-SBM845 p. 1].

### D6. The input fuse: the RUEF500

**The criterion:** it holds the full-plan input current at 50 °C with at least 10% to spare.

| Part | Hold at 50 °C | Against the 2.96 A bound | Trip | R1max |
|---|---|---|---|---|
| RUEF250 (today) | 1.93 A | fails | 5.00 A | 0.07 Ω |
| RUEF400 | 3.08 A | 4%, below the criterion | 8.00 A | 0.05 Ω |
| **RUEF500** | **3.85 A** | **30%** | 10.00 A | 0.05 Ω |

[LF-RUEF pp. 1–2; inference]

- **Its drop and loss at 2.96 A:** 0.05 Ω × 2.96 A = 148 mV and 0.44 W, at its highest resistance [LF-RUEF p. 1; inference].
- **Leads:** 20 AWG tinned copper, 0.81 mm [LF-RUEF p. 3].
- **A short behind it.** With the 4 A adapter, the adapter's own limit stops a short before the fuse's 10 A trip, as the spec allows. The fuse guards against a larger adapter, as before [decided: owner, 2026-12-19].

### D7. The input capacitor: fit C1A

- **The ripple current** is I × √(D(1 − D)): 2.45 A at 5 A. TI's rule gives 2.5 A, half the load [TI-LM2678 p. 13; inference].
- **One UPM1V102MHD** is rated 1.98 A [NI-UPM p. 6]. Two in parallel carry 3.96 A.
- **Two match TI's own table,** whose input entries carry about 2.5 A [TI-LM2678 pp. 17, 21].
- **The shorter UPM1V102MHD6** (1.77 A [NI-UPM p. 6]) stays an alternate. Two carry 3.54 A.

### D8. The adapter: 12 V, 4 A, 5.5 × 2.1 mm, centre positive

The owner chose it [decided: owner, 2026-12-19].

| Figure | At 5 A out, worst | Against the adapter's 48 W |
|---|---|---|
| Input power | 33.4 W | 70% of its rating |
| Input current | 2.96 A from 11.3 V | |

At TI's typical 84% efficiency the input is 30.7 W, or 2.71 A [TI-LM2678 p. 5; inference].

**The plug's pin size.** Many 12 V 4 A adapters have a 5.5 × 2.5 mm plug. That fits loosely on the PJ-002AH's 2.0 mm pin [SS-PJ002AH p. 1] and could make intermittent contact [inference]. So the user manual and the bring-up both name the 2.1 mm plug.

### D9. One script, with the duty cycle corrected

**The correction.** The power change took D ≈ 0.49, about Vout ÷ VIN. The corrected D is (Vout + VF) ÷ (VIN at U1 − I × RDS), with VIN at U1 taken after the drops in F1, the jack, the switch and D1. That gives D = 0.57 at 3.27 A and 0.60 at 5 A [inference].

**Its effect:**
- U1 at 3.27 A comes to 1.85 W, against about 1.70 W interpolated before.
- The input at 3.27 A comes to 1.84 A, against 1.75 A.

**What `hw/power-and-reset.md` shows.** Its input-side and cooling tables give two columns, the budget's load and 5 A, both from this script. Each row's inputs are beside it, as now, so the script isn't needed to recheck them.

**Heat into the case:**

| Load | Heat |
|---|---|
| 5 A | about 7.7 W: U1 4.06 W, D1 1.42 W, D2 1.00 W, F1 with the jack and the switch 0.79 W, L1 0.30 W, C1 0.09 W |
| 3.27 A, the budget | about 3.9 W |

The enclosure change vents for the 5 A figure.

### D10. A parts spike first, and the bring-up's new steps

**The spike runs before any document edit,** as in the power change (power D11). It:
- chooses the heatsink (D4) and the catch diode (D5)
- checks the RUEF500's stock and a second UPM1V102MHD's
- files their datasheets

**If no through-hole heatsink of 10.5 °C/W or less is stocked,** the spike lists the best ones with their junction temperatures at 5 A. The owner then chooses between:
- a lower plan, or
- a heatsink between 10.5 and 15.5 °C/W, with less margin.

**The bring-up gains a 5 A soak:** a bench electronic load raises the regulator's output to 5 A for an hour in the closed case. Then:
- +5 V reads 4.85–5.15 V.
- F1 doesn't trip.
- U1's tab temperature is recorded. Corrected to 50 °C of case air, the tab plus the dissipation × RθJC gives a junction at or below 125 °C.

**Other bring-up changes:**
- The full-load steps run from the 12 V 4 A adapter.
- The heat step's tab-rise figure changes to the new heatsink's.

## Risks / Trade-offs

- **[Risk] The peak switch current at 5 A and 15 V is 5.52 A, 0.23 A under the LM2678's minimum current limit.** → This is TI's own design point at that load (D2). The plan's adapter is a regulated 12 V, where the margin is 0.30 A. The budget's real load is 3.27 A, with a peak of about 3.7 A.
- **[Risk] 7.7 W in a printed case at the full plan.** → The enclosure change vents for it. At the budget's load it is about 3.9 W.
- **[Risk] A taller heatsink.** A 10 °C/W TO-220 heatsink is likely 25–50 mm tall, against today's 19.05 mm [AA-576802 p. 1; inference]. → The spike records each candidate's height, and the placement rules pass it to the enclosure change.
- **[Risk] The fuse trips at twice the jack's and the switch's 5 A rating.** A fault fed by an adapter larger than 4 A could hold 5–10 A through them until F1 trips. → The design requires a 4 A adapter, whose own limit stops a short first. The RUEF400 would trip at 8 A, still above 5 A, and fails the hold margin (D6). The jack and the switch were already at the RUEF250's 5 A trip.
- **[Risk] The worst-case sum overstates the losses.** TI's typical 84% gives 2.71 A in, against the 2.96 A bound (D8). → Sizing to the bound costs only a larger fuse and heatsink.
- **[Trade-off] The 2100LL sags further at 5 A** (14.5 µH). The Murata 1422311C sags less but is unshielded (power D10). The owner's earlier rule stands: the Bourns if DigiKey or Mouser stocks it, otherwise the Murata [decided: owner, 2026-12-19].

## Migration Plan

This change edits documents only.
- The archived designs and the earlier spike are history and stay as they are.
- `hw/power-and-reset.md` and `hw/board-periphery.md` are edited in place, and `hw/power-and-reset.md`'s status line names this change.
- To roll back, revert the commit. The 3.5 A plan's documents come back unchanged.

**For the owner's own stock list** (not edited by this change), the parts to buy:
- the 12 V 4 A adapter
- the heatsink
- the catch diode
- the RUEF500
- a second UPM1V102MHD
- an M3 screw, nut and thermal compound
