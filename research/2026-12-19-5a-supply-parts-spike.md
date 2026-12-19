# Spike: the parts for a 5 A supply

**Date:** 2026-12-19. **Status:** research for `plan-5a-supply`, task group 1. Every recommendation is for the owner to decide, and the decisions are recorded under "The owner's decisions" at the end.

**The question.** The +5 V plan rises from 3.5 A to 5 A (design D1). Can the parts sized for 3.5 A be replaced with in-production, through-hole parts from stock?
- **The heatsink:** a TO-220 heatsink of at most 10.5 °C/W at about 4 W (design D4).
- **The catch diode:** a Schottky rated above 5 A (design D5).
- **Stock:** the RUEF500 and a second UPM1V102MHD (design D6, D7).

And with those parts, does the supply meet design D10's gate (task 1.4)?

**Sources.** Tags follow `docs/vdp-uart-guide/README.md`, and keys are in `parts/sources.md`. Each datasheet this spike adds is listed, with its key, at the end. Other kinds of source:
- **Web sources** (distributors, maker pages) are tagged `[inference; web: …]`, with what was read and when.
- **Documents read but not filed** are named in prose, with their URLs under "Documents read but not filed". They support only rejections.
- **Stock** comes from DigiKey's Canadian site alone. findchips.com, which the power spike used, now shows a Cloudflare challenge. mouser.ca refused, newark.com and tme.eu returned 403, and arrow.com didn't answer.

**Method.**
- Two research workers searched in parallel, one for the heatsink and one for the diode and the stock. Their full notes are in the scratchpad: `/private/tmp/claude-503/s/870766957060/scratchpad/p5a/heatsink-findings.md` and `diode-findings.md`.
- The coordinator checked every figure the recommendation rests on against its page:
  - the Boyd and Wakefield curves, read as page images
  - the Panjit tables
  - TI's package drawing
- The arithmetic is in `/private/tmp/claude-503/s/870766957060/scratchpad/p5a/scripts/plan5a_tables.py`, run with `python3 -I`. It follows design D9's method. Each figure below gives its inputs, so it can be rechecked without the script.

## Verdicts first

| Task | Question | Verdict | Proposed part |
|---|---|---|---|
| 1.1 | A heatsink of at most 10.5 °C/W at 4 W | **Pass.** 7.5 °C/W at 4 W, 25.4 mm tall. The LM2678's bent leads also limit which heatsinks fit (section 1.1). | Boyd 529702B02500G. Alternate: Wakefield-Vette 647-10ABEP |
| 1.2 | A through-hole Schottky rated above 5 A | **Pass.** Axial, 10 A, 45 V. At 5 A it dissipates at most 1.04 W, with a junction 60 °C under its maximum. | Panjit SBM1045VSS. Alternate: Panjit SBM845LSS |
| 1.3 | The RUEF500's and the UPM1V102MHD's stock | **The RUEF500: pass,** 28,041. **The UPM1V102MHD: thin,** 40 at DigiKey Canada with a 23-week lead time. Buy both capacitors early. | — |
| 1.4 | Design D10's gate with these parts | **Pass.** U1's junction is 92 °C at 5 A, against the 105 °C target. The input current is 2.95 A, 31% under F1's hold, and the peak switch current is 5.52 A, under 5.75 A. | — |

## Recommendation (task 1.5)

- **The heatsink: the Boyd 529702B02500G,** bolted to U1's tab with an M3 screw and compound.
  - It is the shortest heatsink that passes on its maker's curve.
  - Its mounting hole sits where the LM2678's bent leads need it.
  - The Wakefield-Vette 647-10ABEP is the same height and footprint, from another maker.
- **The catch diode: the Panjit SBM1045VSS,** axial DO-201AD.
  - Its 10 A rating also covers the LM2678's 8.75 A maximum current limit during a short [TI-LM2678 p. 6; inference].
  - The Panjit SBM845LSS (8 A) fits the same footprint.
  - Both alternates' makers' parts are listed in case Panjit stock fails. The onsemi 80SQ045NG has deep stock, but meets the margin rule only on large copper (section 1.2).
- **Buy the two UPM1V102MHDs now.** Stock is thin (section 1.3).

## 1.1 The heatsink

### The criteria

From design D4:
- TO-220, through-hole with PCB solder pins, bolted with an M3 or #4-40 screw.
- **At most 10.5 °C/W in natural convection at about 4 W,** read from the maker's curve as the rise at 4 W ÷ 4 W. A heatsink's resistance falls as its dissipation rises, so the nominal figure, often given at a 75 °C rise, flatters it.
- In production and stocked.

The junction at 5 A is TJ = 50 + 4.06 × (θ + 3) °C: the case air, plus U1's 4.06 W through the heatsink, RθJC 2 °C/W [TI-LM2678 p. 4] and 1 °C/W for the compound [inference].

### The LM2678's leads limit the hole height

The NDZ package's leads are formed, not straight [TI-LM2678 PDF p. 38, NDZ0007B]:
- **The bend** runs 14.1–17.78 mm from the centre of the tab's hole.
- **The leads end** 21.59 mm (four leads) and 21.74 mm (three) from it.

So when U1 is bolted to a heatsink standing on the board, the hole's height above the board sets how far the leads go through it [inference, from the drawing]. On a 1.6 mm board (assumed):

| The heatsink's hole above the board | The bend | The lead through the board | Fit |
|---|---|---|---|
| 14.48 mm (Boyd 7020–7025 channel heatsinks) | 3.3 mm below the top surface, inside the board | — | **No** |
| 18.29–18.3 mm (Boyd 5297–5300, Wakefield 647, Ohmite FA) | ends 0.51 mm above the board | 3.3 mm below the top surface, 1.7 mm out of the bottom | **Yes** |
| 19.05–19.1 mm (Boyd 5326, Ohmite RA-T2X) | ends 1.3 mm above the board | 2.5 mm below the top, 0.9 mm out | Yes, short |
| 21.6 mm (Wakefield 657, Same Sky HSE-BX-04H, Boyd BW) | — | reaches only the top surface | **No** |

The board's thickness is for the layout change to confirm. A thicker board shortens the lead that comes through.

### The candidates

Resistances are read from each maker's natural-convection curve at 4 W. The pixel reads are good to about ±0.3 °C/W [inference]. Stock is from DigiKey Canada, 2026-12-19 [inference; web: digikey.ca].

| Part | θ at 4 W (rise) | Nominal | Height | Hole above board | Stock | TJ at 5 A | Result |
|---|---|---|---|---|---|---|---|
| **Boyd 529702B02500G** | **7.5 °C/W** (30 °C) [BY-BLC p. 56] | 5.5 °C/W at a 75 °C rise | 25.4 mm | 18.29 mm | 4,344, Active | **92.6 °C** | **Pass** |
| Boyd 529802B02500G | 5.8 °C/W (23.4 °C) [BY-BLC p. 56] | 3.7 | 38.1 mm | 18.29 mm | 4,971 | 85.7 °C | Pass, taller |
| Boyd 530002B02500G | 4.4 °C/W (17.6 °C) [BY-BLC p. 56] | 2.6 | 63.5 mm | 18.29 mm | 10,436 | 80.0 °C | Pass, too tall |
| **Wakefield-Vette 647-10ABEP** | **8.2 °C/W** (33 °C) [WV-647 p. 72] | — | 25.4 mm | 18.3 mm (a second hole at 13.5 mm) | 5,868; Newark 2,255 | **95.5 °C** | **Pass** |
| Ohmite FA-T220-25E | 8.2 °C/W (32.8 °C) [OH-FR p. 176] | 4.7 | 25.4 mm | 18.3 mm | 4,807 | 95.5 °C | Pass |
| Ohmite RA-T2X-25E | 8.4 °C/W (about 33.5 °C) [OH-FR p. 176] | 4.8 | 25.4 mm | 19.1 mm | 12,607 | 96.3 °C | Pass; short lead |
| Boyd 531202B02500G | 8.3 °C/W (33.1 °C) [BY-BLC p. 59] | 7.5 | 50.8 mm | 18.29 mm | 3,403 | 95.9 °C | Pass, tall |
| Boyd 531102B02500G | 10.9 °C/W (43.6 °C) [BY-BLC p. 59] | 10.4 | 38.1 mm | 18.29 mm | not read | 106.4 °C | Fail |
| Boyd 7021B-MTG, 7025B-MTG | 9.3, 9.4 °C/W [BY-BLC pp. 28, 27] | 6.8 | 36.8, 28.7 mm | 14.48 mm | 1,172; 2,832 | 99.9, 100.3 °C | Fail: the leads don't fit |
| Boyd 576802B00000G (today's) | — | 27.3 °C/W [AA-576802 p. 1] | 19.05 mm | clip | — | 173 °C | Fail |

**Rejected without a curve, or on fit** [inference; web: makers' sheets, 2026-12-19]:
- **Wakefield-Vette 657-10ABPE.** Its sheet gives only a single rise at 6 W, and its hole is 21.6 mm up, so the leads don't fit.
- **Same Sky HSE-B500-04H.** 7.27 °C/W at 4 W, but its hole is 21.6 mm up, and DigiKey doesn't stock it. The HSE-B250-04H is 10.86 °C/W.
- **Fischer SK 129 25,4 STS** (7.8 K/W) and **Assmann V8511W** (6.5 K/W). Each gives one figure with no condition, so neither can be read at 4 W.
- **Fischer SK 104:** 11–14 K/W even at face value.

### The choice

**The Boyd 529702B02500G** [BY-BLC p. 56]:
- **Shape:** an extruded aluminium heatsink with large radial fins, black anodised.
- **Size:** 25.40 mm tall ("A"), with a footprint of 41.91 × 25.40 mm.
- **Fixing:** two solderable mounting pins, Ø2.36 mm on 25.40 mm centres, in 2.67 mm plated holes. The device hole is Ø3.17 mm, 18.29 mm up ("B"), which takes an M3 screw.
- **Thermal:** 30 °C of mounting-surface rise at 4 W, so 7.5 °C/W. At 2 W the rise is about 17 °C, so about 8.7 °C/W at the budget's load [BY-BLC p. 56; inference: read from the 52970X curve].
- **No insulator.** U1's tab is at ground [TI-LM2678 p. 3]. Compound goes under the tab.
- **The Wakefield-Vette 647-10ABEP** has the same height, footprint, pin pitch and hole height [WV-647 p. 72]. Whether one PCB footprint fits both exactly is for the layout change to check against both drawings [inference].

## 1.2 The catch diode

### The criteria

From design D5:
- An average forward current rating above 5 A [TI-LM2678 p. 15].
- A reverse rating of at least 19.5 V [TI-LM2678 p. 13]. 40–45 V is preferred.
- Through-hole, in production and stocked. Axial leads are preferred.

**The pass test:**
- **Its loss:** P = (1 − D) × 5 A × VF(5 A), with D = 0.557, the lowest duty cycle at 5 A and so the worst for the diode [inference]. VF is the larger of the cold and hot figures.
- **Its junction:** TJ = 50 + P × RθJA, which must stay at least 25 °C under the part's maximum.

### The candidates

Stock is from DigiKey Canada, 2026-12-19 [inference; web: digikey.ca].

| Part | Package | IF(AV) / VRRM | VF at 5 A | RθJA | TJ max | Stock | Result |
|---|---|---|---|---|---|---|---|
| **Panjit SBM1045VSS** | DO-201AD, axial | 10 A / 45 V [PJ-SBM1045 p. 1] | 0.37 V typical at 25 °C, 0.32 V at 125 °C. The maximum is given only at 10 A, 0.47 V, which bounds it [PJ-SBM1045 p. 1] | 38 °C/W typical, "test without heatsink" [PJ-SBM1045 p. 1] | 150 °C | 3,439, Active | **Pass:** P ≤ 1.04 W, TJ ≤ 89.6 °C |
| **Panjit SBM845LSS** | DO-201AD, axial | 8 A / 45 V [PJ-SBM845 p. 1] | 0.39 V typical; the maximum, 0.50 V, is given at 8 A [PJ-SBM845 p. 1] | 40 °C/W typical, 9.5 mm leads between two 10 × 10 cm copper pads [PJ-SBM845 p. 1] | 150 °C | 1,071, Active | **Pass:** P ≤ 1.11 W, TJ ≤ 94.3 °C |
| onsemi 80SQ045NG | DO-201AD, axial | 8 A / 45 V [ON-80SQ045N p. 1] | 0.49 V maximum at 25 °C, read from the maximum curve [ON-80SQ045N p. 2] | 50 °C/W on about 0.9 in², 40 °C/W on 6.75 in², 3/8 in leads [ON-80SQ045N pp. 2–3] | **125 °C** [ON-80SQ045N p. 1] | 25,981 | **Fail at 50 °C/W:** TJ 104 °C, 21 °C of margin. It passes only on 6.75 in² of copper |
| Vishay VS-MBR745-M3, VS-6TQ045-M3 | TO-220 | 7.5 A, 6 A / 45 V | — | — | — | 4,181; 3,714 | Not needed: TO-220 fallback (design D5) |

**Rejected on lifecycle or stock** [inference; web: digikey.ca and makers' pages, 2026-12-19]:
- **Obsolete:**
  - Vishay VS-80SQ045, TI's own named part.
  - Diodes Inc. SD840: "part obsolete – no alternate part".
  - The plain MBR745 and 6TQ045, and the -N3 versions.
- **Not stocked:** Taiwan Semiconductor SR804 (reels of 15,000 only), Diotec SB840, SMC SB840, MCC SR8045.
- **Too high a drop:** Taiwan Semiconductor SR806 gives 0.70 V at 8 A, with no hot curve and no condition for its 40 °C/W.

### The calculation for the choice

**The Panjit SBM1045VSS:**
- **Bound:** P = 0.443 × 5 A × 0.47 V = 1.04 W. The 0.47 V maximum at 10 A bounds the drop at 5 A, since the drop rises with current [PJ-SBM1045 p. 1; inference].
- **Typical:** 0.82 W at 25 °C and 0.71 W at 125 °C.
- **TJ** = 50 + 1.04 × 38 = **89.6 °C,** 60 °C under its 150 °C maximum.
  - Its 38 °C/W has no stated mounting.
  - On onsemi's 50 °C/W for the same package, 0.9 in² of copper [ON-80SQ045N p. 2], it is 102 °C, still 48 °C under.
- **Reverse voltage:** its derating starts only above a 125 °C junction [PJ-SBM1045 p. 2], so 15 V across it is no concern.

**Layout:**
- Every RθJA figure assumes leads of about 9.5 mm soldered to copper [PJ-SBM845 p. 1; ON-80SQ045N p. 3].
- The three DO-201AD parts have leads of 1.2–1.3 mm, so one footprint takes all of them [inference].
- Give the diode about 1 in² of copper on each lead. Its anode copper is ground, but its cathode is the switch node, so keep the cathode's copper only as large as the junction needs [inference].

## 1.3 Stock

DigiKey Canada, 2026-12-19, CAD [inference; web: digikey.ca]:

| Part | Stock | Lifecycle | Price at 1 | Notes |
|---|---|---|---|---|
| Littelfuse RUEF500 (bag) | 28,041 | Active | $1.41 | Also RUEF500-2: 19,205 |
| Nichicon UPM1V102MHD | **40** | Active | $2.83 | **23-week lead time.** 12.5 mm diameter, 33.5 mm seated height |
| Nichicon UPM1V102MHD6 | 526 | **Not For New Designs** | $3.07 | 16 × 22 mm. The UPM1V102MHD6AA is Active, with 748. What the AA suffix means is unchecked |

- **The UPM1V102MHD is thin.** The board needs two, as C1 and C1A (design D7). Buy them now. If they sell out, the MHD6AA is the alternate to check against Nichicon's catalogue first.
- The power spike's other parts were not rechecked.

## 1.4 The figures with these parts

Design D9's method, from `plan5a_tables.py`. Inputs:
- **U1:** RDS 0.225 Ω and IQ 6 mA maximum, with switching scaled from 0.43 W at 3 A [TI-LM2678 p. 6; power spike, section 1.6].
- **F1:** 0.05 Ω, its highest after a trip [LF-RUEF p. 1].
- **J1 and SW1:** 30 mΩ [SS-PJ002AH p. 1] and 10 mΩ [ES-100 p. 1].
- **D1:** 0.48 V [VS-SB5xx p. 1].
- **D2:** 0.47 V [PJ-SBM1045 p. 1].
- **L1:** 12 mΩ [BO-2100LL p. 23.3].
- **C1 and C1A:** 29 mΩ each [NI-UPM p. 6].

The case air is 50 °C and the adapter's lowest voltage is 11.3 V. Every result is [inference].

| Figure | The budget's 3.27 A | The plan's 5 A | Rating |
|---|---|---|---|
| U1's input, after F1, J1, SW1 and D1 | 10.66 V; D = 0.567 | 10.55 V; D = 0.596 | |
| Input power and current | 20.7 W, 1.83 A | 33.3 W, 2.95 A | the adapter: 48 W, 4 A |
| F1's hold at 50 °C | 1.83 A | 2.95 A, 31% under | 3.85 A [LF-RUEF p. 2] |
| F1's drop | 92 mV | 147 mV | |
| C1 and C1A's ripple current | 1.62 A | 2.45 A | 3.96 A [NI-UPM p. 6] |
| D1's dissipation and junction | 0.88 W, 72 °C | 1.42 W, 85 °C | 150 °C [VS-SB5xx p. 1] |
| D2's dissipation and junction (38 °C/W) | 0.67 W, 75 °C | 0.95 W, 86 °C (1.05 W and 90 °C from 12 V) | 150 °C [PJ-SBM1045 p. 1] |
| U1's dissipation | 1.84 W | 4.05 W | |
| U1's junction with the 529702B02500G | 72 °C (8.7 °C/W at 2 W) | 92 °C (7.5 °C/W at 4 W) | 125 °C [TI-LM2678 p. 4] |
| U1's tab above the case air | about 18 °C | about 34 °C | |
| L1's peak current at 15 V | 3.71 A | 5.52 A | Bourns 7.5 A; Murata 11 A |
| U1's peak switch current at 15 V | 3.71 A | 5.52 A, 0.23 A under | ≥ 5.75 A [TI-LM2678 p. 6] |
| J1 and SW1 | 1.83 A | 2.95 A | 5 A each [SS-PJ002AH p. 1; ES-100 p. 1] |
| Heat into the case | 3.9 W | 7.6 W | |

- **From 12 V** the input is 2.75 A at 5 A, and U1 dissipates 3.86 W (90 °C).
- **Without the heatsink,** U1 at 5 A would reach 232 °C on 4 in² of copper (45 °C/W) [TI-LM2678 p. 5].
- **Copper alone at the budget's load:** 133 °C. The power change's 118 °C at 3.04 A came from the smaller duty cycle that design D9 corrects. The design never relied on copper alone.
- **The heat at 5 A:**
  - U1 4.05 W
  - D1 1.42 W
  - D2 0.95 W
  - F1, J1 and SW1 0.78 W
  - L1 0.30 W
  - C1 0.09 W
- **The heat at 3.27 A:**
  - U1 1.84 W
  - D1 0.88 W
  - D2 0.67 W
  - F1, J1 and SW1 0.30 W
  - L1 0.13 W
  - C1 0.04 W
- **The ripple at 15 V:** 0.89 A peak to peak at 3.27 A and 1.04 A at 5 A, with the 2100LL sagged to 16.9 and 14.5 µH [BO-2100LL p. 23.3]. C3 carries 0.26 and 0.30 A RMS, against 1.71 A [NI-UPM p. 3].
- **The bring-up's limits** (design D10):
  - **The soak at 5 A:** the tab should rise about 34 °C above the case air. Corrected to 50 °C of case air, the junction reaches 125 °C at a rise of 125 − 50 − 4.05 × 2 ≈ 67 °C, so that is the step's limit.
  - **At the board's load,** the tab rises at most about 18 °C.

**Gate (task 1.4): pass.**
- U1's junction is 92 °C, at or below 105 °C.
- F1's margin is 31%, at least 10%.
- The peak switch current is 5.52 A, under 5.75 A.

## Datasheets this spike adds

Each was retrieved on 2026-12-19 into its own new directory under `/private/tmp/claude-503/s/870766957060/scratchpad/p5a/`, written `S/` below. Task 2.1 files each one under `parts/`, with an entry in `parts/sources.md`.

| Key | Document | Revision | Retrieved from | Scratchpad copy | SHA-256 (first 16) | Printed page = PDF page? |
|---|---|---|---|---|---|---|
| `BY-BLC` | Boyd, *Board Level Cooling*, catalogue | none printed; the PDF is dated 2024-07-25 and modified 2024-10-16 | <https://info.boydcorp.com/hubfs/Thermal/Air-Cooling/Boyd-Board-Level-Heatsinks-Catalog.pdf> | `S/dl-hs-boydcat/Boyd-Board-Level-Heatsinks-Catalog.pdf` | `985d70eb8ab6a8c4` | No: printed pp. 4–12 are PDF pp. 5–13, and printed pp. 25–61 are PDF pp. 27–63 |
| `WV-647` | Wakefield-Vette 647/657 series, catalogue spread | none printed; the PDF was modified 2020-08-18 | <https://wakefieldthermal.com/content/data_sheets/647%20%281%29.pdf> | `S/dl-hs-wak647/647.pdf` | `e709fcf3864835dd` | No: one PDF page holds printed p. 72 (left) and p. 73 (right) |
| `OH-FR` | Ohmite, F and R Series Heatsinks | none printed; the PDF is dated 2025-08-13 | DigiKey's copy, <https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/7182/f-and-r-series-heatsinks.pdf>. Ohmite's own link returned a 1-byte file | `S/dl-hs-ohmite/f-and-r-series-heatsinks.pdf` | `f11c999a8cbd1484` | No: printed pp. 176–177 are PDF pp. 1–2 |
| `PJ-SBM1045` | Panjit SBM1045VSS Low VF Schottky Rectifier | REV.01, 2016-04-21 | <https://www.panjit.com.tw/upload/datasheet/SBM1045VSS.pdf> | `S/dl-dio-sbm1045/SBM1045VSS.pdf` | `0deb429fd02a3de0` | Yes, "PAGE . 1–4" |
| `PJ-SBM845` | Panjit SBM845LSS Ultra Low VF Schottky Rectifier | REV.01, 2016-05-04 | <https://www.panjit.com.tw/upload/datasheet/SBM845LSS.pdf> | `S/dl-dio-sbm845/SBM845LSS.pdf` | `0ecd63e261573140` | Yes, "PAGE . 1–4" |
| `ON-80SQ045N` | onsemi 80SQ045N Axial Lead Rectifier, 80SQ045N/D | Rev. 4, October 2024 | <https://www.onsemi.com/pdf/datasheet/80sq045n-d.pdf> | `S/dl-dio-80sq045n/80sq045n-d.pdf` | `957657c11ae4b03f` | Yes for pp. 1–3. PDF p. 4 is the case outline and p. 5 the legal page |

`TI-LM2678`'s package drawing, NDZ0007B, is its PDF p. 38, past the printed pages; it is cited as "PDF p. 38".

## Documents read but not filed

These support only the rejections above, so they aren't filed. They are in the scratchpad with the workers' notes.
- **Same Sky HSE-BX-04H-01, HSE-B20X and HSE-BX-040H:** Farnell's copies <https://www.farnell.com/datasheets/4783110.pdf>, `4783101.pdf`, `4783102.pdf` and `4783107.pdf`, dated 09/12/2024.
- **Assmann ASS 0868 HS, rev 05:** <https://www.assmann-wsw.com/uploads/datasheets/ASS_0868_HS.pdf>.
- **Fischer SK 129:** a distributor copy, <https://cdn.soselectronic.com/productdata/c6/80/cfb3a062/sk-129-63-5-stsb.pdf>, and Fischer's web data sheet.
- **Wakefield's 2004 catalogue extract:** DigiKey's copy, <https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/1883/Wakefield-657-15ABPE-datasheet.pdf>.
- **Taiwan Semiconductor SR802 series, J2105:** <https://services.taiwansemi.com/storage/resources/datasheet/SR802%20SERIES_J2105.pdf>.
- **Diodes Inc. SD830–SD860, DS23006 rev. 8-4:** <https://diodes.com/datasheet/download/SD860.pdf>, kept as evidence that the part is obsolete.

## The owner's decisions

Put to the owner on 2026-12-19 (task 1.5). Each is recorded in the change's design as `[decided: owner, 2026-12-19]`.

| Question | Decision |
|---|---|
| The heatsink | **The Boyd 529702B02500G** (design D4). The alternate stays the Wakefield-Vette 647-10ABEP. |
| The catch diode | **The Panjit SBM1045VSS** (design D5). The alternate stays the Panjit SBM845LSS. |

**Defaults taken, which the owner didn't object to:**
- **The two UPM1V102MHDs are bought early.**
- **The board's thickness** is taken as 1.6 mm for the lead fit, which the layout change confirms.

## Limits of this spike

- **Stock is DigiKey Canada's alone.** The other distributors refused automated requests. Before ordering, check the 529702B02500G, the SBM1045VSS and the UPM1V102MHD elsewhere too.
- **The curves are read from page images,** not measured, and good to about ±0.3 °C/W. The 529702B02500G's 30 °C at 4 W agrees with DigiKey's listing, "4.0 W @ 30 °C" [inference; web: digikey.ca].
- **Panjit gives no maximum drop at 5 A, and none hot.** The 10 A maximum at 25 °C is used as a bound.
- **The SBM1045VSS's 38 °C/W has no stated mounting.** The cross-check uses onsemi's figure for the same package.
- **Panjit's lifecycle comes from DigiKey only.** Panjit's own product pages show no status.
- **The board's thickness,** taken as 1.6 mm for the lead fit, is the layout change's to confirm.
- **The onsemi sheet disagrees with itself.** Its table says "6.75 in × 6.75 in", its note "6.75 sq. in", and its Fig. 2 is labelled "MBR845". It and DigiKey also disagree on the maximum junction: 125 °C on the sheet, 175 °C at DigiKey. The sheet's figure is used.
- **The interface resistance** is still the power spike's assumed 1 °C/W with compound.
- **The scripts live in the scratchpad,** as in the earlier spikes.
