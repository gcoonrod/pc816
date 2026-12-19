# Spike: the parts for the power supply, the reset circuit and the connector protection

**Date:** 2026-12-19. **Status:** research for `design-power-and-reset`, task group 1 and the budget's figures for task 3.1. Every recommendation is for the owner to decide. The decisions are recorded under "The owner's decisions" at the end.

**The question.** Can every part between the barrel jack and the +5 V rail, and every new protection and reset part, be bought in production, through-hole, from a major distributor? In particular, can the LM2676T-5.0's inductor, capacitors and diode be found, or should the design fall back early to the Traco TSR 3-2450 (design D11)? And does the board's current, taken from each part's datasheet, fit the 3 A plan (design D3)?

**Sources.** Tags follow `docs/vdp-uart-guide/README.md`. Keys are in `parts/sources.md` and the guide's `sources.md`. Each datasheet this spike adds is listed, with its proposed key, at the end. Other kinds of source:
- **Web sources** (distributors, maker pages, search summaries) are tagged `[inference; web: …]` with what was read and when.
- **Stock.** DigiKey's .com site, Mouser and Octopart refused automated requests. Stock therefore comes from findchips.com, which republishes Newark, Avnet, RS, TME, LCSC and others, and from DigiKey's Canadian site, which answered for some parts. No stock figure here is DigiKey's .com or Mouser's.
- **Not on file:** littelfuse.com, Bourns's product pages, Boyd's site and analog.com refused or timed out. The Littelfuse sheets come from distributor mirrors.

**Method.**
- Each part was checked against the criterion its task gives, citing both the requirement and the part's own figure.
- The arithmetic is in three scripts, each run with `python3 -I`:
  - `/private/tmp/claude-503/s/870766957060/scratchpad/spike-power/scripts/buck_calc.py`: the regulator, its ripple and its heat
  - `/private/tmp/claude-503/s/870766957060/scratchpad/spike-supervisor/scripts/drops.py`: the polyfuses' drops
  - `/private/tmp/claude-503/s/870766957060/scratchpad/budget/scripts/budget.py`: the current budget
- Every page the change cites under a new key was opened again (task 2.2, "Citations checked").

## Verdicts first

| Task | Question | Verdict | Proposed part |
|---|---|---|---|
| 1.1 | The LM2676T-5.0's support parts | **Pass.** Every role has an in-production through-hole part. The TSR 3-2450 fallback isn't triggered. | Inductor: Bourns 2100LL-220-V-RC toroid, if DigiKey or Mouser has it; otherwise the unshielded Murata 1422311C (Newark 882). Output: Nichicon UPM1A222MHD. Input: Nichicon UPM1V102MHD. Catch diode: Vishay SB540-E3/54. |
| 1.2 | The DS1813-5's lifecycle | **Pass.** Active; DigiKey 1,452. The TL7705ACP isn't needed. | DS1813-5+ |
| 1.3 | The MAX232E | **Pass, with a new order code.** Pin-for-pin with the MAX232, the same 1 µF capacitors. The MAX232ECN is obsolete. Its ±15 kV IEC rating is for air-gap discharge only; contact discharge is ±8 kV. | MAX232EIN (PDIP-16, −40 to 85 °C) |
| 1.4 | The three polyfuses | **Input and slot: pass. PS/2: no 0.5 A part qualifies.** Every 0.5 A part is 1.10–1.17 Ω after a trip, and two hold only 0.36 A at 50 °C. | Input: Bourns MF-RHT200/32-0. Slot: Littelfuse RUSBF110. PS/2: Littelfuse RUSBF075 (0.75 A), for the owner to decide. |
| 1.5 | Jack, switch, series diode, ferrite, LED | **Pass.** | Same Sky PJ-002AH; E-Switch 100SP1T1B1M2QEH; SB540-E3/54; Würth 74276032; Vishay TLLG4400 with 1.2 kΩ |
| 1.6 | The regulator's heat | **Pass only with a heatsink.** At 2.7 A the worst case is 1.48 W in the IC: 117 °C on 4 in² of copper (8 °C of margin), 146 °C bare (fails), 95 °C with a clip-on heatsink. | Boyd 576802B00000G clip-on, plus the copper |
| 3.1 (figures) | The board's current from its datasheets | **Over the plan.** The board is 2.36 A, not ≤ 2.0 A. With the keyboard, the mouse and a cartridge the total is 3.04 A, against a 3 A plan. It is 2.92 A without the allowances for the beeper and the parallel port, which aren't designed yet. | — |

## Recommendation (task 1.7)

**The regulator: stay with TI's discrete buck, not the Traco module.** Every LM2676 support part was found in production and through-hole (section 1.1), so D11's condition for falling back isn't met.

**But the 3 A budget fails, and the TSR 3-2450 can't fix that,** because it is a 3 A part too [TR-TSR3 p. 1]. The budget comes to 3.04 A ("The current budget", below), and task 3.1's check is "the grand total is ≤ 3 A". Its largest uncertainty adds current rather than removing it: ACT inputs driven at a GAL's 2.4 V high could draw up to about 225 mA more [TI-HCT14 p. 5; inference]. There are three ways out.

1. **The LM2678T-5.0, recommended.** It is the LM2676's 5 A sibling, sized in "Option 1: the LM2678T-5.0", below.
   - **The same footprint and the same output.** It has the same TO-220-7 pinout [TI-LM2678 p. 3] and the same 4.85–5.15 V, here from 100 mA to 5 A [TI-LM2678 p. 5].
   - **Headroom.** Its current limit is 5.75–8.75 A, and its switch is 0.225 Ω at most over temperature [TI-LM2678 p. 6], against the LM2676's 3.6 A and 0.29 Ω [TI-LM2676 p. 6].
   - **The same support parts.** At 15 V and 3.5 A its 5 V selection graph gives L41, 22 µH at 5.22 A [TI-LM2678 pp. 17–18]. That is the inductor section 1.1 chose. The input capacitor, rated 1.98 A, covers 1.75 A RMS [NI-UPM p. 6; TI-LM2678 p. 13; inference].

   - **Heat.** At the budget's 3.04 A the worst case is about 1.50 W, or 96 °C with section 1.6's heatsink, no worse than the LM2676 at 2.7 A. At a 3.5 A plan it is about 1.91 W, or 108 °C [inference].
   - **Stock.** It is Active Production [TI-LM2678 PDF p. 31]. TI lists it in stock. TME has 176 at $7.43, against the LM2676's 672 at $4.93 [inference; web: ti.com, findchips.com, 2026-12-19].
   - **Costs:**
     - The `power-and-reset` plan rises from 3 A to 3.5 A.
     - The input current is about 1.6 A at the budget and 1.9 A at the full plan, so a 12 V 2 A adapter has little margin at 3.5 A [inference].
     - The input fuse steps up to the RUEF250, which holds 1.93 A at 50 °C [LF-RUEF p. 2]. The MF-RHT200 holds 1.60 A [BO-MFRHT p. 2], 10 mA short of the budget.
2. **Keep the LM2676, and trim the board.** This takes two changes:
   - Cap the beeper's driver at 20 mA, which a piezo meets, in the audio-path change.
   - Clock the UART from a crystal rather than a 30 mA can.

   That gives about 2.9 A. The ΔICC uncertainty would then wait for a measurement at bring-up, with no margin left to absorb it.
3. **Keep the LM2676, and cut the cartridge contract** from 300 to 200 mA, for about 2.94 A, with the same caveat.

**The other parts:** as the verdicts table proposes. Four questions remain for the owner:
- **The PS/2 fuse.** The choice is a 0.75 A RUSBF075 or a 0.65 A RXEF065, either of which changes the spec's "holds 0.5 A".
- **The inductor.** Use the Bourns toroid if DigiKey or Mouser stocks it, or else the unshielded Murata.
- **The input fuse and the adapter.** A 2 A adapter may limit its current below the input fuse's trip. If so, a short is stopped by the adapter rather than the fuse (section 1.4).
- **The RS-232 wording.** The MAX232E is rated ±15 kV air-gap and ±8 kV contact (section 1.3). This spike rewords the requirement to name both figures, unless the owner meant something else.

**Defaults this spike takes, unless the owner says otherwise:**
- **The highest input voltage is 15 V** [inference]. The capacitors and diodes have margin over it.
- **The switch stands vertically,** with its nut through the case (section 1.5).
- **Cooling:** the regulator stands on its leads, with the clip-on heatsink and about 4 in² of 1 oz copper (section 1.6).
- **The plug.** Check the adapter's 2.1 mm plug on a PJ-002AH's 2.0 mm pin before the PCB order (section 1.5).
- **Order codes:** the DS1813-5+ and the MAX232EIN.

## 1.1 The LM2676T-5.0's support parts

**Verdict: pass.** Every role has an in-production through-hole part that meets the datasheet's figures, so the TSR 3-2450 fallback is not triggered. One soft spot: the preferred toroidal inductor (Bourns 2100LL-220-V-RC) showed no stock at the distributors I could read, so the stocked choice today is an unshielded Murata bobbin (1422311C). The owner should check DigiKey and Mouser by hand (both refused automated requests).

**Sources and method.**
- The datasheet is TI SNVS031N, revision N, June 2025, under the key `TI-LM2676`. Its document number is SNVS031N, not SNVS129. Printed pages equal PDF pages for pp. 1–31; the packaging addendum (PDF pp. 32–41) has no printed page numbers, and is cited by PDF page.
- Stock comes from findchips.com, which republishes Newark, Avnet, RS, TME and LCSC rows. DigiKey and Octopart returned 403, and Mouser returned an "access denied" page, so **no DigiKey or Mouser figure appears here**. TI's own part page answered.
- I followed the fixed-output design procedure, steps 1–7 [TI-LM2676 p. 15], with the nomograph [TI-LM2676 p. 19] and tables 7-2 to 7-8 [TI-LM2676 pp. 17, 18, 21, 22]. The arithmetic is in `buck_calc.py` (see Method).

### Step by step

- **Step 1, the conditions:** VOUT = 5 V; VIN max = 15 V, a 12 V adapter's tolerance plus its no-load rise [inference: owner to confirm]; ILOAD max = 3 A, the plan's ceiling (design D3).
- **Step 2:** the LM2676T-5.0 [decided: owner].
- **Step 3, the inductor:** the LM2676-5 nomograph at 15 V and 3 A falls in region **L41**, rendered and read from the figure [TI-LM2676 p. 19]. Table 7-3 gives L41 as **22 µH, 5.22 A**, through-hole parts Renco RL-1283-22-43 and Pulse PE-54041 [TI-LM2676 p. 17].
  - At 2.7 A and 15 V the point is in L33, also 22 µH, rated 3.02 A [TI-LM2676 pp. 17, 19]. At 3 A and 11.3 V it would drop into L34, 15 µH [TI-LM2676 p. 19]. The design is sized by the maximum input, so 22 µH holds [TI-LM2676 p. 15].
  - The nomographs keep the ripple current at or below 30% of the maximum load [TI-LM2676 p. 12].
- **Step 4, the output capacitor:** Table 7-6, 5 V and 22 µH, offers one each of OS-CON SA C5, MV-GX C5, Nichicon PL C5 or Panasonic HFQ C5 [TI-LM2676 p. 21]. The 15 µH row also lists **Nichicon PL C5** [TI-LM2676 p. 21], so that one entry covers an inductor that sags under load. Table 7-2 gives PL C5 as **2200 µF, 10 V, 1.71 A rms** [TI-LM2676 p. 17].
- **Step 5, the input capacitor:** Table 7-8, 5 V and 22 µH, offers one MV-GX C10, one Nichicon PL C18 or one Panasonic HFQ C13 [TI-LM2676 p. 22]. Table 7-2 gives MV-GX C10 as **1000 µF, 35 V, 1.7 A** [TI-LM2676 p. 17].
  - Its footnote says the table assumes the worst-case maximum input voltage for the inductance band [TI-LM2676 p. 22]. That is why it lists 35 V parts, well above this design's 19.5 V need [TI-LM2676 p. 13].
- **Step 6, the catch diode:** a 3 A Schottky from Table 7-4 [TI-LM2676 p. 18], with current above ILOAD max and reverse voltage above VIN max [TI-LM2676 p. 15].
- **Step 7:** a 0.01 µF, 50 V ceramic for CBOOST [TI-LM2676 pp. 14, 15].

### The tables give no ESR

- Tables 7-1, 7-2, 7-6 and 7-8 list only capacitance, working voltage and RMS current [TI-LM2676 pp. 16, 17, 21, 22]. So "matching a table entry's ESR" means matching the named series' own figure.
- **Nichicon PL 2200 µF/10 V (UPL1A222MHH):** 0.034 Ω maximum impedance at 100 kHz and 20 °C [inference; web: westfloridacomponents.com listing for UPL1A222MHH, 2026-12-19]. Nichicon's PL sheet was not retrievable (Mouser's copy refused; Nichicon's URL returned 404), so this figure is from a distributor and is unverified.
- For scale, TI's own waveform was taken with 200 µF at 26 mΩ and 33 µH [TI-LM2676 p. 8].

### The parts

| Role | Requirement (cited) | Chosen MPN and its figures (cited) | Stock, 2026-12-19 | Result |
|---|---|---|---|---|
| **Regulator** | LM2676T-5.0, TO-220-7 (NDZ) through-hole [TI-LM2676 p. 1]; in production | **TI LM2676T-5.0/NOPB.** TI status ACTIVE, $2.939, TI's own stock "OutOfStock" [inference; web: ti.com part page LM2676T-5.0/NOPB, 2026-12-19] | TME 672 ($4.93 at 1, $3.37 at 45); Rochester 10; New Advantage 128; Futuretech 150 (broker) [inference; web: findchips.com, 2026-12-19]. DigiKey, Mouser: refused (403) | **Pass** |
| **Inductor (preferred)** | 22 µH; ≥ 5.22 A, the L41 rating [TI-LM2676 p. 17]; above the peak switch current, 3.34–3.42 A at 3 A and 15 V [inference: `buck_calc.py`]; toroidal or shielded (design D10) | **Bourns 2100LL-220-V-RC** (vertical; -H- is horizontal): 22 µH ±15% at 1 kHz; 7.5 A for a 30 °C rise; 11.8 µH ±15% at 7.5 A; 12 mΩ max; low-core-loss toroid for SMPS output chokes [BO-2100LL p. 23.3] | Avnet 0, RS 0 (both orderable, factory pricing); -H-: Newark 0, Avnet 0, RS 0; Bristol (broker) 144 [inference; web: findchips.com, 2026-12-19]. DigiKey, Mouser: unverified | **Pass on figures; stock unverified** |
| **Inductor (stocked)** | as above | **Murata 1422311C:** 22 µH ±15%; 11 A max, where L falls to 60% or the rise reaches 50 °C; 14 mΩ max; bobbin type, radial, 27 × 24.4 mm [MU-1400 p. 1] | Newark 882 ($3.89 at 1); Sager 50; Avnet 0; TME 0 [inference; web: findchips.com, 2026-12-19] | **Pass on figures; unshielded** (D10 prefers toroid/shield) |
| **Output capacitor** | Nichicon PL C5: 2200 µF, 10 V, 1.71 A [TI-LM2676 pp. 17, 21]; ESR ≈ 0.034 Ω (PL, above); WV ≥ 1.3 × 5.15 = 6.7 V; RMS rating > ripple current, ≤ 30% of 3 A = 0.9 A [TI-LM2676 p. 13] | **Nichicon UPM1A222MHD:** 2200 µF, 10 V, 12.5 × 25 mm; impedance max 0.034 Ω at 20 °C/100 kHz, 0.068 Ω at −10 °C; ripple 1.71 A rms at 105 °C, 10–200 kHz [NI-UPM p. 3] | Newark 29 ($1.58 at 1); Unikey 30; TME 0 [inference; web: findchips.com, 2026-12-19]. Thin: buy early, or use the 18 × 15 mm UPM1A222MHD6 (0.039 Ω, 1.60 A [NI-UPM p. 3]), Unikey 656 | **Pass** (same C, ESR and ripple as PL C5) |
| **Input capacitor** | ≥ ½ × 3 A = 1.5 A rms; WV ≥ 1.3 × 15 = 19.5 V [TI-LM2676 p. 13]; table entry MV-GX C10, 1000 µF/35 V/1.7 A [TI-LM2676 pp. 17, 22] | **Nichicon UPM1V102MHD:** 1000 µF, 35 V, 12.5 × 30.5 mm; impedance max 0.029 Ω at 20 °C/100 kHz; ripple 1.98 A rms at 105 °C, 10–200 kHz [NI-UPM p. 6] | Newark 173 ($1.59 at 1); Bristol 400. Short can **UPM1V102MHD6** (16 × 20 mm, 0.034 Ω, 1.77 A [NI-UPM p. 6]): Newark 1,855, RS 1,323, TME 252 [inference; web: findchips.com, 2026-12-19] | **Pass** (32% ripple margin; ≥ C10 on every figure) |
| **Catch Schottky** | VR ≥ 1.3 × 15 = 19.5 V [TI-LM2676 p. 14]; current > 3 A [TI-LM2676 p. 15]; clamps the switch pin above −1 V [TI-LM2676 p. 13]; a higher current rating cuts the drop [TI-LM2676 p. 14] | **Vishay SB540-E3/54:** 40 V VRRM; 5.0 A IF(AV); VF ≤ 0.48 V at 5 A; DO-201AD [VS-SB5xx p. 1]. About 0.40 V at 3 A, 25 °C (Fig. 3) [VS-SB5xx p. 2] | Newark 4,647 and 4,386; TME 2,361; RS 703 [inference; web: findchips.com, 2026-12-19] | **Pass** |

- **The inductor's sag.** The 2100LL is powdered iron: 22 µH at no load, 11.8 µH at 7.5 A [BO-2100LL p. 23.3]. Interpolating linearly gives about 17.9 µH at 3.4 A [inference]. That gives 0.84 A p-p of ripple at 15 V and 225 kHz, 28% of 3 A, and a 3.42 A peak, under the IC's 3.6 A minimum current limit [TI-LM2676 p. 6; inference]. The chosen output capacitor is the table's entry for both 15 µH and 22 µH [TI-LM2676 p. 21], so the sag stays inside a tested combination.
- **The Murata part's field.** It is a bobbin core and unshielded [MU-1400 p. 1]. If it is used, D10's placement rule (regulator corner, away from the VDP, its crystal and the composite output) matters more [inference].
- **Output ripple.** 0.84 A p-p × 0.034 Ω ≈ 29 mV p-p at 20 °C, and about 57 mV at −10 °C [NI-UPM p. 3; inference]. TI assumes ≤ 1% of VOUT, 50 mV [TI-LM2676 p. 13]. Task 3.2 charges the low excursion, about 15 mV at 20 °C, to the 100 mV allowance.
- **Input RMS current.** IOUT × √(D(1−D)) is 1.50 A at 3 A, 12 V or 11.3 V, and 1.35 A at 2.7 A [inference: `buck_calc.py`]. That matches TI's "half the load" rule [TI-LM2676 p. 13].
- **The ripple ratings** are given for 10–200 kHz, with a coefficient of 1 [NI-UPM p. 1]. The LM2676 runs at 225–280 kHz [TI-LM2676 p. 6]. Electrolytic ripple ratings don't fall above that band [inference].
- **Add, per the datasheet:** a 0.1–0.47 µF ceramic beside the input capacitor [TI-LM2676 p. 13], and CBOOST of 0.01 µF, 50 V [TI-LM2676 p. 14]. Neither is chosen here.

### Rejected

| Part | Why |
|---|---|
| Pulse PE-54041NL, the table's own L41 | Pulse rates it at **3.0 A**, 25 µH nominal, 0.04 Ω, its ET product rated at 150 kHz [PU-SPM2007 p. 2]. That is below the table's 5.22 A [TI-LM2676 p. 17] and below the 3.34–3.42 A peak. TI's table and Pulse's sheet disagree. Stock: TME 68, IBS 148, Newark and Avnet 0 [inference; web: findchips.com, 2026-12-19] |
| Renco RL-1283-22-43, the table's other L41 | Only 2 at a broker (Bristol, as RL-1283-220) [inference; web: findchips.com, 2026-12-19] |
| Würth 7447017 (WE-FI, 22 µH, 9 A, 15 mΩ [WE-7447017 p. 1]) | Würth limits the WE-FI series to switching frequencies up to 100 kHz [inference; web: we-online.com WE-FI page, 2026-12-19]. Newark had 203 |
| Codaca CPD1480-220M (shielded, 22 µH) | findchips returned no rows for it [inference; web: findchips.com, 2026-12-19], and no datasheet was retrieved. Not evaluated |

### Which of the named Schottkys are still made

All four appear with authorized stock. I did not open each maker's lifecycle page, so stock is the evidence [inference; web: findchips.com, 2026-12-19]:
- **1N5822** (40 V, 3 A, in Table 7-4 [TI-LM2676 p. 18]): ST 1N5822, Newark 52,456; onsemi 1N5822G, Newark 14,487; Vishay 1N5822-E3/54, Newark 6,258; Taiwan Semi, Newark 3,889.
- **SB540** (40 V, 5 A): Vishay SB540-E3/54, as above; Diotec SB540, TME 9,965; Diodes SB540-T, Newark 40.
- **MBR360** (60 V, 3 A): onsemi MBR360G, Newark 3,490; MBR360RLG, Avnet 39,000; Diotec MBR360, TME 3,193.
- **SR540:** only second-tier makers: DC Components SR540, TME 2,675; several at LCSC.

The SB540 was chosen over the 1N5822 for its lower drop, and because one part serves both the catch and the series positions (section 1.5).

### Notes for the design

- **D2 and D11 cite the tables at pp. 16–17.** Only Table 7-1 (surface mount) is on p. 16. Corrected: Table 7-2 p. 17; Table 7-3 pp. 17–18; Table 7-4 p. 18; the nomograph Fig. 7-3 p. 19; Table 7-6 p. 21; Table 7-8 p. 22 [TI-LM2676].
- **The boost capacitor is inconsistent in the datasheet.** The pin table says "a high-quality 100-nF capacitor" [TI-LM2676 p. 3], while the text says 0.01 µF [TI-LM2676 pp. 11, 14, 15]. The schematic should follow the design procedure, 0.01 µF, 50 V [inference].
- **TI points new designs elsewhere.** The first page advertises the LMR51430 and the TLVM13630 [TI-LM2676 p. 1]. The LM2676 is still ACTIVE, not NRND [inference; web: ti.com, 2026-12-19].

## 1.2 The DS1813-5: lifecycle and stock

**Verdict: pass.** The DS1813-5+ (TO-92) is Active, and DigiKey and Newark have it in stock. The TL7705ACP fallback isn't needed, so its CT sizing and its stock check were skipped. Checked 2026-12-19.

### Status

| Source | What it says | Tag |
|---|---|---|
| DigiKey, the DS1813-5+ product page (DS1813-5+-ND) | Part status "Active". Manufacturer's lead time 10 weeks. One parametric substitute listed: the DS1811-5+. | [inference; web: digikey.ca, DS1813-5+ product page, 2026-12-19] |
| ADI's discontinuance notice PDN 26_0046, dated 2026-07-29 | Names the DS1813R-5+T&R (the SOT-23 DS1813-5) as the pin-for-pin replacement for the discontinued ADM1813-5ARTZ-RL7, and the DS1813R-10+T&R for the ADM1813-10ARTZ-RL7. ADI would not name a part that is itself at end of life [inference]. | [inference; web: us-chip.com summary of PDN 26_0046, and a search summary of the PDN, 2026-12-19]. The PDN itself timed out. |
| Octopart; ADI's Japanese DS1813 page | "Production"; 製造中 ("in production") | [inference; web: search-result summaries only, 2026-12-19]. Octopart refused (403), and analog.com timed out. |

- **Other variants are going away, but not the TO-92 "+" part.** DigiKey lists the leaded DS1813-5 (no "+"), the DS1813-15 and the DS1813R-5/T&R as obsolete. RS marks the DS1813-10+ "being discontinued" [inference; web: search-result summaries of DigiKey and RS pages, 2026-12-19]. **Order the DS1813-5+.**
- **DigiKey's substitute isn't a known drop-in.** It lists the DS1811-5+ as a parametric equivalent, with 86 in stock [inference; web: digikey.ca, DS1813-5+ product page, 2026-12-19]. Its datasheet wasn't read. Before treating it as a fallback, check that its output is open-drain and that it has the pushbutton input, since RST is shared with the button and the controller (D6).

### Stock, 2026-12-19

| Distributor | MPN | In stock | Price | Tag |
|---|---|---|---|---|
| DigiKey | DS1813-5+ (DS1813-5+-ND), TO-92-3 | 1,452, plus 23,654 in factory stock | CAD 7.80 at 1 | [inference; web: digikey.ca, product page, 2026-12-19] |
| Newark | DS1813-5+ | 415 | $2.47–4.72 | [inference; web: findchips.com, search "DS1813-5+", 2026-12-19] |
| Newark | DS1813-5+T&R (tape and reel; package not confirmed) | 2,374 | $2.44–4.76 | as above |
| Rochester Electronics | DS1813-5+ | 1,146 (ADI row) and 969 (Maxim row) | $2.02–2.53 | as above |

- Brokers (Vyrian, 6,810 DS1813-5+; Bristol) aren't counted.
- **Sites that refused automated requests:** analog.com (timed out on the product page, on the PDN PDF and with curl), Mouser (timed out three times), Octopart (403), DigiKey's .com product page (403; digikey.ca worked), Arrow, Farnell and Newark direct (timed out), RS and TME (403), LCSC (no product content; its API returned 403).

### The design's DS1813 figures, rechecked

The datasheet is `inbox/DS1813.pdf`, revision 022306. Its printed pages ("1 of 5" … "5 of 5") are its PDF pages.

| D5 says | Datasheet | Result |
|---|---|---|
| Pinout 1 RST, 2 VCC, 3 GND | TO-92 and SOT-23 both 1 RST, 2 VCC, 3 GND [MX-DS1813 p. 1] | ✓ |
| Trip 4.50–4.75 V, −40 to 85 °C | DS1813-5 VCCTP 4.50 / 4.62 / 4.75 V, TA −40 to +85 °C [MX-DS1813 p. 4] | ✓ |
| tRST 100–300 ms; tRPD 2–5 µs | tRST 100 / 150 / 300 ms; tRPD 2 µs typical, 5 µs maximum [MX-DS1813 p. 4] | ✓. tRPD is guaranteed only as ≤ 5 µs; 2 µs is typical. |
| Pull-up 3.5–7.5 kΩ; sinks 10 mA at 0.4 V | RP 3.50 / 5.5 / 7.5 kΩ; IOL ≥ 10 mA at 0.4 V [MX-DS1813 p. 4] | ✓, but see the first note below |
| "Its figures hold for VCC from 1.2 V to 5.5 V" | The tables are headed VCC = 1.2–5.5 V, but IOL is "measured with VCC ≥ 2.7 V" (note 2) [MX-DS1813 pp. 4–5] | **Partly.** Below 2.7 V the sink current isn't specified. |
| Pushbutton low ≥ 1 µs; reset held 100–300 ms after release | tPB ≥ 1 µs; tPBRST 100 / 150 / 300 ms [MX-DS1813 p. 4]; "at least 1µs" [MX-DS1813 p. 2] | ✓ |

- **The pushbutton input's levels.** RST reads low at VIL ≤ 0.4 V and high at VIH ≥ 0.7 × VCC [MX-DS1813 p. 4]. The button and the controller's open-drain output must therefore pull RST below 0.4 V. Against the 3.5 kΩ minimum pull-up at 5.15 V, that means sinking about 1.4 mA [inference]. This is a row for the logic-level audit (task 4.3).
- **An optional 1 kΩ pull-up.** Note 3 says "A 1kΩ external resistor may be required in some applications for proper operation of the microprocessor reset control circuit" [MX-DS1813 p. 5]. RST drives only one HCT14 input here, so it shouldn't be needed [inference]. The schematic could leave room for it.

### The fallback's citation

Not needed, but checked while the datasheet was open: the TL7705A's output pulse is 0.65 / 1.2 / 2.6 ms at CT = 0.1 µF, and RESIN needs a pulse of at least 0.4 µs [TI-TL7705A p. 5]. Design D5's page citation is correct. Printed pages equal PDF pages (checked on pp. 4–6).

## 1.3 The MAX232E

**Verdict: pass on the part, but the order code is wrong.** The MAX232E is pin-for-pin with the MAX232 and takes the same 1 µF capacitors. But the **MAX232ECN** that design D8 names is **obsolete**. The PDIP-16 to order is the **MAX232EIN** (−40 to 85 °C), which is Active and in stock at DigiKey. Also, "±15 kV IEC" is the air-gap rating only: contact discharge is ±8 kV. Checked 2026-12-19.

**Source.** Proposed key `TI-MAX232E`: *MAX232E Dual RS-232 Driver and Receiver With IEC61000-4-2 Protection*, SLLS723D (April 2006, revised February 2024), downloaded from TI on 2026-12-19. Printed pages 1–15 are PDF pages 1–15. The package option addendum, dated 5-Dec-2026, is printed as "Addendum-Page 1–2" on PDF pages 16–17.

### (a) Pin for pin with the MAX232

Both packages are 16-pin. The N package is the PDIP for both [TI-MAX232 p. 3; TI-MAX232E p. 3].

| Pin | MAX232 [TI-MAX232 p. 3] | MAX232E [TI-MAX232E p. 3] | Function (both sheets) | Match |
|---|---|---|---|---|
| 1 | C1+ | C1+ | positive lead of C1 | ✓ |
| 2 | VS+ | VS+ | positive charge-pump output, for its storage capacitor only | ✓ |
| 3 | C1- | C1– | negative lead of C1 | ✓ |
| 4 | C2+ | C2+ | positive lead of C2 | ✓ |
| 5 | C2- | C2– | negative lead of C2 | ✓ |
| 6 | VS- | VS– | negative charge-pump output, for its storage capacitor only | ✓ |
| 7 | T2OUT | DOUT2 | RS-232 line output | ✓ |
| 8 | R2IN | RIN2 | RS-232 line input | ✓ |
| 9 | R2OUT | ROUT2 | logic output, to the UART | ✓ |
| 10 | T2IN | DIN2 | logic input, from the UART | ✓ |
| 11 | T1IN | DIN1 | logic input, from the UART | ✓ |
| 12 | R1OUT | ROUT1 | logic output, to the UART | ✓ (see below) |
| 13 | R1IN | RIN1 | RS-232 line input | ✓ |
| 14 | T1OUT | DOUT1 | RS-232 line output | ✓ |
| 15 | GND | GND | ground | ✓ |
| 16 | VCC | VCC | 5 V supply | ✓ |

- **Only the names differ:** TxIN becomes DINx, TxOUT becomes DOUTx, RxIN becomes RINx and RxOUT becomes ROUTx.
- **The MAX232's pin table skips pin 12.** Its Figure 4-1 shows R1OUT on pin 12 [TI-MAX232 p. 3]. The MAX232E's logic diagram confirms the pairs: DIN1 11 to DOUT1 14, DIN2 10 to DOUT2 7, RIN1 13 to ROUT1 12, RIN2 8 to ROUT2 9 [TI-MAX232E p. 11].
- **The levels match too.** Both take VCC 4.5–5.5 V, and both read DIN high at 2 V and low at 0.8 V [TI-MAX232 p. 4; TI-MAX232E p. 4]. The MAX232E's ROUT gives ≥ 3.5 V at −1 mA and ≤ 0.4 V at 3.2 mA [TI-MAX232E p. 5].
- **It is faster:** 250 kbit/s against the MAX232's 120 kbit/s [TI-MAX232E p. 1; TI-MAX232 p. 1].

### (b) Charge-pump capacitors

- **Four 1 µF capacitors,** C1–C4 [TI-MAX232E pp. 1, 10, 13]. Every electrical table is specified with C1–C4 = 1 µF [TI-MAX232E pp. 5–6].
- **Up to 10 µF "without harm".** Ceramic is suggested. If a capacitor's value may sag with temperature, use about twice the nominal [TI-MAX232E p. 13].
- **Bypass VCC with at least 1 µF,** or with the same value as C1–C4 where charge-pump noise matters [TI-MAX232E p. 13].
- **C3 (on VS+) may return to VCC or to GND.** Polarized capacitors go as drawn in Figure 7-1 [TI-MAX232E p. 12].
- **The same as the MAX232,** which also takes 1 µF [TI-MAX232 p. 1]. The capacitors don't change from the MAX232 design [inference].

### (c) ESD ratings

| Model | Pins | MAX232E [TI-MAX232E p. 4] | MAX232 [TI-MAX232 p. 4] |
|---|---|---|---|
| HBM, JS-001 | 7, 8, 13, 14 | ±15 kV | 2 kV, all pins |
| HBM, JS-001 | all other pins | ±3 kV | 2 kV |
| CDM, JESD22-C101 | all pins | ±1.5 kV | 1 kV |
| IEC 61000-4-2, air-gap discharge | 7, 8, 13, 14 | **±15 kV** | not rated |
| IEC 61000-4-2, contact discharge | 7, 8, 13, 14 | **±8 kV** | not rated |

- **The covered pins are the four RS-232 line pins:** DOUT2, RIN2, RIN1 and DOUT1, the ones wired to the DE-9 [TI-MAX232E pp. 4, 10, 12]. The logic-side pins have only ±3 kV HBM, which is enough for pins that never leave the board [inference].
- **Correction to design D8, the proposal and the `power-and-reset` spec.** All three say "±15 kV IEC ESD", the headline on TI's product page. The datasheet's rating is ±15 kV air-gap and ±8 kV contact [TI-MAX232E pp. 1, 4, 10]. The spec's requirement "rated for ±15 kV IEC ESD on its line pins" holds only if air-gap counts. Its wording should name both figures.
- **For the layout change:** keep the impedance from the GND pin to the ground plane low for ESD performance, with wide copper and several vias [TI-MAX232E p. 14].

### Lifecycle and stock, 2026-12-19

TI's order codes for the PDIP [TI-MAX232E Addendum-Page 1 (PDF p. 16), dated 5-Dec-2026]:

| Order code | Package | Temperature | TI status |
|---|---|---|---|
| MAX232ECN | PDIP-16 | 0 to 70 °C | **Obsolete** |
| MAX232EIN | PDIP-16, 25 per tube | −40 to 85 °C | **Active** |
| MAX232EINE4 | PDIP-16, 25 per tube | −40 to 85 °C | Active |

| Distributor | MPN | In stock | Notes | Tag |
|---|---|---|---|---|
| DigiKey | MAX232EIN (296-27963-5-ND) | 3,551 | Part status Active; lead time 26 weeks; CAD 3.87 at 1 | [inference; web: digikey.ca, product page, 2026-12-19] |
| DigiKey | MAX232ECN (296-26139-5-ND) | — | "MAX232ECN is Obsolete and no longer manufactured." Lists the MAX232EIN as the "MFR Recommended" substitute. | [inference; web: digikey.ca, product page, 2026-12-19] |
| TME | MAX232EIN | 1,267 | $2.74–3.32 | [inference; web: findchips.com, search "MAX232EIN", 2026-12-19] |
| TI | MAX232EIN | out of stock | status "ACTIVE" | [inference; web: ti.com, MAX232EIN part page, 2026-12-19] |

- **The MAX232ECN is now sold only by brokers:** Ameya, 22,700, and Vyrian, 7,728 [inference; web: findchips.com, search "MAX232ECN", 2026-12-19]. Don't buy it.
- **Where D8 went wrong.** TI's product page, saved 2026-12-18, shows "ACTIVE" for the MAX232E as a family, and lists a PDIP (N) package [inference; web: ti.com MAX232E product page, saved in the scratchpad 2026-12-18]. That status isn't per order code. The addendum shows only the industrial PDIP is still made.
- **The MAX232EIN's wider range** (−40 to 85 °C, against 0 to 70 °C) changes nothing else on the board [TI-MAX232E p. 4; inference].
- **Mouser couldn't be checked.** It timed out.

### What has to change

- **Design D8 and task 1.3:** replace "MAX232ECN" with "MAX232EIN".
- **Design D8 and the proposal:** replace "±15 kV IEC ESD" with "±15 kV air-gap and ±8 kV contact (IEC 61000-4-2), on pins 7, 8, 13 and 14".
- **The `power-and-reset` spec's "±15 kV" requirement:** the owner should decide whether air-gap is what was meant, and reword the requirement either way.

## 1.4 The three polyfuses

**Verdicts.** Checked 2026-12-19.

| Fuse | Criterion (design D4) | Result | Part proposed |
|---|---|---|---|
| Input | holds about 2 A at 25 °C, ≥ 1.4 A at 50 °C; ≥ 16 V | **Pass** | Bourns **MF-RHT200/32-0** |
| PS/2 | holds 0.5 A, ≥ 375 mA at 50 °C; R1max ≤ about 0.9 Ω | **Fail at 0.5 A.** No 0.5 A part qualifies. Five parts at 0.65–0.75 A do. | Littelfuse **RUSBF075** (0.75 A), for the owner to decide |
| Slot | R1max ≤ 0.17 Ω; ≥ 300 mA at 50 °C | **Pass** | Littelfuse **RUSBF110** (1.1 A) |

**Sources.** Six radial-leaded series were read: Bourns MF-R and MF-RHT, and Littelfuse RXEF, RUEF and RUSBF. Bourns MF-RX was refused (403) and isn't used. The PolySwitch RXEF, RUEF and RUSBF lines are now Littelfuse's ("Littelfuse PolySwitch radial-leaded devices") [LF-RXEF p. 1].
- **Proposed keys:** `BO-MFR`, `BO-MFRHT`, `LF-RXEF`, `LF-RUEF`, `LF-RUSBF`. See "Datasheets this spike adds".
- **Pages.** Bourns sheets print no page numbers, so their citations are PDF pages. The Littelfuse sheets' printed pages are their PDF pages.
- **The Littelfuse sheets came from distributor mirrors.** littelfuse.com refused every request (403). Their revisions are GD 09/21/22 (RXEF), GD 07/16/21 (RUEF) and GD 10/26/22 (RUSBF). A newer revision may exist.
- **Reference temperatures differ.** Littelfuse rates hold current and resistance at 20 °C [LF-RXEF p. 1; LF-RUEF p. 1; LF-RUSBF p. 1], and also tabulates hold at 25 °C. Bourns rates them at 23 °C [BO-MFR p. 1; BO-MFRHT p. 1]. The tables below give the rated figure and the 50 °C hold from each derating table [BO-MFR p. 4; BO-MFRHT p. 2; LF-RXEF p. 3; LF-RUEF p. 2; LF-RUSBF p. 2].
- **Method.** The drop is the current times R1max, the maximum resistance one hour after a trip [LF-RXEF p. 1; BO-MFR p. 1]. The arithmetic is in `drops.py` (see Method).
- **A caution on resistance at 50 °C.** Every resistance figure is at 20 °C or 23 °C. A PPTC's resistance rises as it warms, by an amount none of these sheets publishes [inference]. So prefer parts with margin over parts that pass exactly.

### The input fuse

The criterion: hold about 2 A, ≥ 1.4 A at 50 °C, and Vmax ≥ 16 V.

| Part | Ihold, rated | Ihold at 50 °C | Itrip, rated | Vmax | Rmin | R1max | Drop at 1.4 A, Rmin–R1max | Result |
|---|---|---|---|---|---|---|---|---|
| **MF-RHT200/32** | 2.0 A [BO-MFRHT p. 1] | 1.60 A [BO-MFRHT p. 2] | 3.8 A | 32 V | 0.045 Ω | 0.110 Ω | 63–154 mV; 0.22 W at R1max | **Pass**, 0.20 A of margin |
| MF-RHT200 | 2.0 A [BO-MFRHT p. 1] | 1.60 A [BO-MFRHT p. 2] | 3.8 A | 16 V | 0.045 Ω | 0.110 Ω | 63–154 mV | Pass, but 16 V exactly |
| RUEF185 | 1.85 A; 1.79 A at 25 °C [LF-RUEF pp. 1–2] | 1.42 A [LF-RUEF p. 2] | 3.70 A | 30 V | 0.030 Ω | 0.09 Ω | 42–126 mV | Pass by 20 mA only |
| MF-R185 | 1.85 A [BO-MFR p. 1] | 1.42 A [BO-MFR p. 4] | 3.70 A | 30 V | 0.040 Ω | 0.11 Ω | 56–154 mV | Pass by 20 mA only |
| RXEF185 | 1.85 A [LF-RXEF p. 2] | 1.33 A [LF-RXEF p. 3] | 3.70 A | 72 V | 0.08 Ω | 0.19 Ω | 112–266 mV | **Fail:** hold |
| RUEF250 | 2.50 A; 2.43 A at 25 °C [LF-RUEF pp. 1–2] | 1.93 A [LF-RUEF p. 2] | 5.00 A | 30 V | 0.020 Ω | 0.07 Ω | 28–98 mV | Pass, but 2.5 A, not about 2 A |

- **Proposed: the MF-RHT200/32-0** (bulk bag). It is the only part near 2 A whose hold at 50 °C clears 1.4 A with margin. Its series is made for "low thermal derating" [BO-MFRHT p. 1]. The /32 version's 32 V rating is well above the 12 V adapter. The plain MF-RHT200's 16 V only just meets the criterion.
- **Its drop** is at most 154 mV at 1.4 A, which D1's estimate of about 11.3 V at the regulator should include [inference].
- **Stock, DigiKey, 2026-12-19, all "Active":** MF-RHT200/32-0, 1,851 (bag, CAD 1.49 at 1); MF-RHT200/32-2, 26,890 (cut tape); MF-RHT200/32-AP, 2,172; MF-RHT200-0, 16,319 [inference; web: digikey.ca, search "MF-RHT200", 2026-12-19]. RS and TME list the /32 versions with no stock [inference; web: findchips.com, 2026-12-19].
- **Open question: will it ever trip on this adapter?** Its trip current is 3.8 A at 23 °C [BO-MFRHT p. 1]. A 12 V, 2 A adapter may limit its own current below that. If so, a short behind the fuse is stopped by the adapter, not the fuse, and the spec's scenario "the fuse limits the current" depends on the adapter [inference]. This applies to any part here: each trips at about twice its hold current [BO-MFRHT p. 1; LF-RUEF p. 1]. The fuse still protects against a larger adapter.

### The PS/2 fuse

The criterion: each port ≥ 4.5 V at 375 mA from a 4.85 V rail [IBM-KBD p. 50; TI-LM2676 p. 5]. That is 4.85 − 0.375 × R1max − traces ≥ 4.5. With nothing for the traces, R1max ≤ 0.93 Ω [inference]. The hold at 50 °C must also be ≥ 375 mA.

| Part | Ihold, rated | Ihold at 50 °C | Itrip | Vmax | Rmin | R1max | Drop at 375 mA, R1max | Port, before traces | Left for traces | Result |
|---|---|---|---|---|---|---|---|---|---|---|
| RXEF050 | 0.50 A [LF-RXEF p. 2] | 0.36 A [LF-RXEF p. 3] | 1.00 A | 72 V | 0.50 Ω | 1.17 Ω | 439 mV | 4.41 V | −89 mV | **Fail:** hold and R1max |
| MF-R050 | 0.50 A [BO-MFR p. 1] | 0.36 A [BO-MFR p. 4] | 1.00 A | 60 V | 0.41 Ω | 1.17 Ω | 439 mV | 4.41 V | −89 mV | **Fail:** hold and R1max |
| MF-RHT050 | 0.5 A [BO-MFRHT p. 1] | 0.40 A [BO-MFRHT p. 2] | 0.92 A | 30 V | 0.48 Ω | 1.10 Ω | 413 mV | 4.44 V | −63 mV | **Fail:** R1max |
| RXEF065 | 0.65 A [LF-RXEF p. 2] | 0.47 A [LF-RXEF p. 3] | 1.30 A | 72 V | 0.31 Ω | 0.72 Ω | 270 mV | 4.58 V | 80 mV | Pass |
| MF-R065 | 0.65 A [BO-MFR p. 1] | 0.47 A [BO-MFR p. 4] | 1.30 A | 60 V | 0.27 Ω | 0.72 Ω | 270 mV | 4.58 V | 80 mV | Pass |
| MF-RHT070 | 0.7 A [BO-MFRHT p. 1] | 0.56 A [BO-MFRHT p. 2] | 1.4 A | 30 V | 0.30 Ω | 0.80 Ω | 300 mV | 4.55 V | 50 mV | Pass |
| RXEF075 | 0.75 A [LF-RXEF p. 2] | 0.54 A [LF-RXEF p. 3] | 1.50 A | 72 V | 0.25 Ω | 0.60 Ω | 225 mV | 4.63 V | 125 mV | Pass |
| MF-R075 | 0.75 A [BO-MFR p. 1] | 0.54 A [BO-MFR p. 4] | 1.50 A | 60 V | 0.18 Ω | 0.60 Ω | 225 mV | 4.63 V | 125 mV | Pass |
| **RUSBF075** | 0.75 A [LF-RUSBF p. 1] | 0.60 A [LF-RUSBF p. 2] | 1.30 A | 6 V | 0.110 Ω | 0.23 Ω | 86 mV | 4.76 V | 264 mV | **Pass** |

- **No 0.5 A part qualifies, and the 0.5 A parts fail twice.** The RXEF050 and MF-R050 exceed 0.9 Ω after a trip, and at 50 °C they hold only 0.36 A, below the 375 mA load. So they would also trip in normal use in a warm case. The MF-RHT050 holds, but its R1max is 1.10 Ω. Littelfuse makes no RUEF or RUSBF below 0.75 A [LF-RUEF p. 1; LF-RUSBF p. 1].
- **Proposed: the RUSBF075.** Its worst-case drop is 86 mV, a third of the next best. That leaves 264 mV for traces, the connector and the unpublished rise in resistance with heat. It holds 0.60 A at 50 °C. It trips at 1.30 A at 20 °C, the same as the 0.65 A parts [LF-RUSBF p. 1; LF-RXEF p. 2], and quickly: within 0.4 s at 8 A [LF-RUSBF p. 1].
- **Its 6 V rating is enough** [inference]. A tripped fuse holds off at most the +5 V rail, which is 5.15 V at most [TI-LM2676 p. 5]. Only a regulator whose switch fails short would put about 11 V on it, and the owner has accepted that the board is lost then (design risks).
- **If the owner prefers a higher voltage rating, or a hold nearer 0.5 A:** the RXEF065 (72 V; 80 mV left for traces) is the closest that qualifies.
- **Stock, DigiKey, 2026-12-19, all "Active":** RUSBF075 (RUSBF075HF-ND), 6,699, CAD 0.80; RXEF065 (RXEF065HF-ND), 21,447; MF-R065 (MF-R065-ND), 5,490; RXEF075 (RXEF075HF-ND), 35,788; MF-R075 (MF-R075-ND), 1,455; MF-RHT070-0, 2,482 [inference; web: digikey.ca product and search pages, 2026-12-19]. Other distributors: Newark and RS list the RUSBF075 with no stock; only brokers have it [inference; web: findchips.com, 2026-12-19].
- **What changes if the owner takes a 0.65 A or 0.75 A part:** design D4 and the proposal ("one 0.5 A polyfuse"), and the `power-and-reset` requirement "one resettable fuse that holds 0.5 A".

### The slot fuse

The criterion: R1max ≤ 0.17 Ω, and a hold of ≥ 300 mA at 50 °C. The design's figure of 50 mV at 300 mA strictly needs ≤ 0.167 Ω, so a 0.17 Ω part drops 51 mV [inference].

| Part | Ihold, rated | Ihold at 50 °C | Itrip | Vmax | Rmin | R1max | Drop at 300 mA, R1max | Result |
|---|---|---|---|---|---|---|---|---|
| RUSBF090 | 0.90 A [LF-RUSBF p. 1] | 0.69 A [LF-RUSBF p. 2] | 1.8 A | 16 V | 0.070 Ω | 0.180 Ω | 54 mV | **Fail:** R1max |
| MF-R110 | 1.10 A [BO-MFR p. 1] | 0.85 A [BO-MFR p. 4] | 2.20 A | 30 V | 0.10 Ω | 0.27 Ω | 81 mV | **Fail:** R1max |
| RXEF110 | 1.10 A [LF-RXEF p. 2] | 0.79 A [LF-RXEF p. 3] | 2.20 A | 72 V | 0.15 Ω | 0.38 Ω | 114 mV | **Fail:** R1max |
| RUEF110 | 1.10 A [LF-RUEF p. 1] | 0.85 A [LF-RUEF p. 2] | 2.20 A | 30 V | 0.070 Ω | 0.17 Ω | 51 mV | Pass, exactly at 0.17 Ω |
| **RUSBF110** | 1.10 A [LF-RUSBF p. 1] | 0.92 A [LF-RUSBF p. 2] | 2.2 A | 16 V | 0.050 Ω | 0.140 Ω | 42 mV | **Pass** |
| RUEF135 | 1.35 A [LF-RUEF p. 1] | 1.04 A [LF-RUEF p. 2] | 2.70 A | 30 V | 0.040 Ω | 0.13 Ω | 39 mV | Pass |
| RUSBF135 | 1.35 A [LF-RUSBF p. 1] | 1.04 A [LF-RUSBF p. 2] | 2.7 A | 16 V | 0.040 Ω | 0.112 Ω | 34 mV | Pass |
| MF-R135 | 1.35 A [BO-MFR p. 1] | 1.04 A [BO-MFR p. 4] | 2.70 A | 30 V | 0.065 Ω | 0.17 Ω | 51 mV | Pass, exactly at 0.17 Ω |

- **Proposed: the RUSBF110.** It is the lowest hold rating that clears 0.17 Ω with margin. It drops 42 mV at 300 mA, which leaves the slot's contacts at 4.81 V before traces, against the spec's 4.75 V [inference]. It holds 0.92 A at 50 °C, three times the 300 mA contract.
- **D4's inference is confirmed.** The lowest-rated parts with R1max ≤ 0.17 Ω hold 1.10 A [LF-RUSBF p. 1; LF-RUEF p. 1].
- **A dead short will trip it** [inference]. The regulator's current limit, at least 3.6 A [TI-LM2676 p. 6], is above the fuse's 2.2 A trip current at 20 °C [LF-RUSBF p. 1].
- **Stock, DigiKey, 2026-12-19, all "Active":** RUSBF110 (RUSBF110HF-ND), 561, CAD 0.95, lead time 17 weeks. The backup is the RUEF135 (RUEF135HF-ND), 25,911: it drops 39 mV and is rated 30 V. The RUEF110 (RUEF110HF-ND) has 46,833 [inference; web: digikey.ca product pages, 2026-12-19]. The only other RUSBF110 rows are RS, with none, and brokers [inference; web: findchips.com, 2026-12-19].

### Sites that refused

littelfuse.com (403 on product pages and on every datasheet URL), Bourns's MF-RX sheet (403), Mouser (timed out), and Octopart (403). DigiKey's .ca site answered, and DigiKey's stock is shared across its regional sites [inference].

## 1.5 The rest of the power path

**Verdict: pass.** Each part below meets its criterion by a cited rating. Two figures rest on inference and are marked: the 5.5 × 2.1 mm plug's fit on a 2.0 mm pin, and the switch's behaviour under capacitive inrush.

Stock is from findchips.com's republished Newark, Avnet, RS, TME and LCSC rows. DigiKey and Mouser refused automated requests, so they are absent.

| Part | Criterion | Chosen MPN and its rating (cited) | Stock, 2026-12-19 | Result |
|---|---|---|---|---|
| **Barrel jack** | 5.5 × 2.1 mm, centre positive, through-hole PCB mount, ≥ 2 A (design D1) | **Same Sky PJ-002AH:** 2.0 mm centre pin; 5.0 A, 24 V DC; contact resistance 30 mΩ; right angle, through hole; −40 to 85 °C [SS-PJ002AH p. 1]. Its mating-plug note gives only a 9.5 mm insertion depth [SS-PJ002AH p. 2] | Newark 1,450; TME 1,600 [inference; web: findchips.com, 2026-12-19] | **Pass** (2.5 × the 2 A adapter) |
| **Power switch** | ≥ 3 A at 12 V DC (design D1) | **E-Switch 100SP1T1B1M2QEH:** toggle, SPDT on–on, threaded bushing with hardware, PCB-mount pins, silver contacts, epoxy-sealed. Silver: **5 A resistive at 120 V AC or 28 V DC**; contact resistance 10 mΩ max initial; electrical life 6,000 cycles at full power; −40 to 85 °C [ES-100 p. 1] | Newark 476 and 184; TME 386; RS 173 [inference; web: findchips.com, 2026-12-19] | **Pass** |
| **Series input Schottky** | ≥ 3 A; reverse voltage well above a reversed 15 V [inference: VIN max, section 1.1] | **Vishay SB540-E3/54:** VRRM 40 V; IF(AV) 5.0 A at 9.5 mm lead length; VF ≤ 0.48 V at 5 A; IR ≤ 0.5 mA at 40 V and 25 °C; RθJA 25 °C/W, vertical PCB mounting with 9.5 mm leads [VS-SB5xx pp. 1–2] | Same part as the catch diode: Newark 4,647; TME 2,361; RS 703 [inference; web: findchips.com, 2026-12-19] | **Pass** (2.7 × the reversed 15 V) |
| **VDP-branch ferrite** | through-hole; DCR ≤ about 0.1 Ω; rated ≥ 275 mA (design D10) | **Würth 74276032** (WE-WAFB sleeve choke, axial): 49 Ω ±25% at 10 MHz, 83 Ω ±25% at 100 MHz; IR **6 A** for a 40 K rise; RDC **5 mΩ** max; −55 to 125 °C [WE-74276032 p. 1]. Würth status Active, "expected lifetime > 10 years" [inference; web: we-online.com WE-WAFB page, 2026-12-19] | Newark 1,247 [inference; web: findchips.com, 2026-12-19] | **Pass** (1.4 mV at 275 mA) |
| **Power LED** | through-hole; 2–3 mA from +5 V (design D10) | **Vishay TLLG4400:** 3 mm green, low current, specified at 2 mA; VF 1.9 V typ, 2.4 V max at 2 mA; IV 0.63 mcd min, 1.2 typ; IF max 7 mA [VS-TLL440 p. 1] | Newark 40,954; TME 4,541; RS 203 [inference; web: findchips.com, 2026-12-19] | **Pass** |
| **LED resistor** | sets 2–3 mA over a 4.85–5.15 V rail [TI-LM2676 p. 5] and VF 1.9–2.4 V [VS-TLL440 p. 1] | **1.2 kΩ, 1%, ¼ W metal film** (no maker needed). Current 2.04 mA (4.85 V rail, VF max) to 2.71 mA (5.15 V, VF typ); 8.8 mW [inference: `buck_calc.py`] | commodity | **Pass** |

### The jack

- **The pin.** The PJ-102AH sheet draws its mating plug at Ø5.5 mm outside, with no bore figure [SS-PJ102AH p. 2]. Same Sky's jacks, Switchcraft's RAPC722X and the rest of this class use a 2.0 mm pin [SS-PJ002AH p. 1; inference; web: Farnell and DigiKey listings for RAPC722X, 2026-12-19]. A "5.5 × 2.1 mm" plug has a 2.1 mm bore, which mates with a 2.0 mm pin. That is the usual pairing, but no source I found states it [inference]. **Check the chosen adapter's plug on a PJ-002AH before the PCB order.**
- **Drop.** 30 mΩ × 1.4 A ≈ 42 mV [SS-PJ002AH p. 1; inference].
- **Alternates with the same ratings:** Same Sky PJ-102AH, 5.0 A, 24 V DC, 2.0 mm pin [SS-PJ102AH p. 1], TME 1,167. Switchcraft RAPC722X, 5 A per distributors, Newark 5,565 [inference; web: findchips.com, 2026-12-19]; no datasheet was retrieved, so it is not cited.
- The 2.5 A PJ-002A and PJ-102A also pass ≥ 2 A [SS-PJ002A p. 1], but leave little margin over a 2 A adapter.

### The switch: PCB-mount, and why

- **Chosen: PCB-mount**, M2 straight pins with a threaded bushing and its nut (B1, H) [ES-100 p. 1]. Why:
  - Its datasheet states a DC rating, 5 A at 28 V DC, and many PCB rockers state only AC [ES-100 p. 1; inference].
  - It needs no wires or crimps on the 12 V side, which is one less hand-built joint [inference].
  - The nut clamps the printed case wall or a printed boss, so toggling loads the case, not the solder joints [inference].
- **The catch:** M2 pins stand the switch vertically, so the bushing points away from the board [ES-100 p. 1]. The enclosure change must put a hole over it, either in the lid or in a stepped back panel.
  - **If the owner wants it beside the jack on the back panel,** the right-angle version 100SP1T1B4M6QE has the same contact rating, but its B4 bushing is unthreaded, so it takes no nut and the solder joints carry the toggling force [ES-100 p. 1; inference]. Newark, TME and RS listed it orderable but with **0 in stock** on 2026-12-19 [inference; web: findchips.com]. The gold-contact 100SP1T1B4M6RE (TME 216) is rated only 0.4 VA and **must not** be used [ES-100 p. 1].
  - A panel-mount switch wired to a 2-pin header was considered. findchips returned no rows for E-Switch's solder-lug versions, 100SP1T1B1M1QE and -QEH [inference; web: findchips.com, 2026-12-19], so their stock is unverified. It also adds two wires and a crimped header [inference].
- **Wiring:** an SPDT on–on used as on–off, common to one throw, the other throw left open [inference].
- **Inrush.** The 5 A rating is for a resistive load [ES-100 p. 1]. At switch-on the contacts charge the 1000 µF input capacitor through the fuse, the diode and the cable, so the surge is limited only by those resistances and by the adapter [inference]. This is common practice at 12 V and 2 A, but the switch sees more than its resistive rating for microseconds [inference]. If the owner wants margin, the input polyfuse's cold resistance helps.
- **Drop.** 10 mΩ × 1.4 A = 14 mV, initially [ES-100 p. 1; inference].

### The series Schottky at 1.4 A

- **Forward drop at 1.4 A**, read from Fig. 3: about **0.35 V** at TJ = 25 °C, and about 0.24 V at 125 °C [VS-SB5xx p. 2].
- **Dissipation:** about **0.49 W** at the 25 °C drop. The guaranteed bound, using VF max at 5 A (0.48 V), is 0.67 W [VS-SB5xx p. 1; inference].
- **Temperature rise:** 0.49 W × 25 °C/W ≈ **12 °C**, or 17 °C at the bound [VS-SB5xx p. 2; inference].
- **Correction to design D1:** D1 estimates "about 0.5 V and 0.7 W at 1.4 A" [inference]. With the SB540 it is about 0.35 V and 0.49 W typical, and at most 0.48 V and 0.67 W.
- **Reversed adapter:** the diode passes only its leakage, ≤ 0.5 mA at 40 V and 25 °C, 50 mA at 100 °C [VS-SB5xx p. 1]. At 12 V reversed it is below those 40 V figures [inference]; Fig. 4 gives the typical curve [VS-SB5xx p. 2].
- **Why the SB540 and not a 3 A part:** the same part is the catch diode (section 1.1), and the 5 A die has a lower drop at 1.4 A [VS-SB5xx p. 2; inference].

### The ferrite

- **DC drop:** 5 mΩ × 275 mA = 1.4 mV, against D10's 100 mV allowance [WE-74276032 p. 1; inference].
- **Rated 6 A** (40 K rise), 22 × the VDP's 275 mA upper bound [WE-74276032 p. 1].
- It is a sleeve on a 0.65 mm tinned wire, about 58 mm lead to lead [WE-74276032 p. 1], so it is bent like a resistor.
- **Considered:** Fair-Rite 2743004112, a 43-material bead on 22 AWG wire: 3.5 mΩ wire, 126 Ω typical at 100 MHz. It is "controlled for impedances only," with no current rating [inference; web: fair-rite.com PN2743004112 datasheet page, 2026-12-19]. Stock: Newark 13,340 and TME 9,000. It meets the DCR criterion but has no current rating to cite, so the Würth part was chosen.
- **Not usable:** Fair-Rite 2743019447 is surface-mount [inference; web: fair-rite.com product page, 2026-12-19]. Murata's BL01RN1A1D2B is listed as no longer manufactured [inference; web: search summary of DigiKey listing, 2026-12-19].
- A ferrite in series with 10–50 µF forms an LC filter. The resonance and its damping are for task 3.2 or the schematic, not this spike [inference].

### The LED

- 1.2 kΩ sets 2.04–2.71 mA across a 4.85–5.15 V rail and VF from 1.9 V typical to 2.4 V maximum [TI-LM2676 p. 5; VS-TLL440 p. 1; inference]. No minimum VF is given. Even at 1.7 V the current would be 2.9 mA, still within 3 mA [inference].
- 2.7 mA is 39% of the 7 mA absolute maximum [VS-TLL440 p. 1].
- The TLLG4401 (1–2 mcd) is brighter, with the same VF [VS-TLL440 p. 1], but findchips returned no rows for it [inference; web: findchips.com, 2026-12-19].

## 1.6 Thermal

**Verdict: pass, with a heatsink.**
- On TI's ~4 in² copper alone, the worst-case junction is about **117 °C at 50 °C ambient, a margin of 8 °C.** That passes, but thinly.
- On minimum copper, the worst case is about 146 °C, which **fails**.
- With the Boyd 576802B00000G clip-on heatsink, the worst case is about **95 °C, a margin of 30 °C.**
- **Recommendation: the clip-on heatsink and the copper pour together.**

### The datasheet gives no method

- SNVS031N has no dissipation or junction-temperature procedure.
- Its thermal content is the RθJA and RθJC table [TI-LM2676 pp. 4–5], "Power dissipation: Internally Limited" [TI-LM2676 p. 4], a recommended junction range of −40 to 125 °C [TI-LM2676 p. 4], and the advice to use enough ground plane and 2 oz copper or heavier [TI-LM2676 p. 27]. It mentions built-in thermal shutdown without a threshold [TI-LM2676 p. 1].
- So the dissipation below is estimated as conduction + switching + quiescent, and cross-checked against TI's efficiency figure. The arithmetic is in `buck_calc.py` (see Method).

### The thermal table, checked

| Figure | Value | Condition, from the footnote | Page |
|---|---|---|---|
| RθJA, TO-220, footnote (2) | **65 °C/W** | no heatsink; mounted **vertically, 0.5 in leads, in a socket or on a PCB with minimum copper** | table p. 4, footnote p. 5 |
| RθJA, TO-220, footnote (3) | **45 °C/W** | no heatsink; mounted **vertically, 0.5 in leads, soldered to a PCB with about 4 in² of 1 oz copper surrounding the leads** | table p. 4, footnote p. 5 |
| RθJC(top), TO-220 | **2 °C/W** | none given | p. 4 |

[TI-LM2676 pp. 4–5]

- **Both of the design's RθJA values are confirmed.** Their footnotes are on p. 5, not p. 4.
- **What the design gets wrong:** D3 says "the tab goes on at least 4 in² of ground copper". The 45 °C/W figure is for a TO-220 standing vertically on half-inch leads, with the copper around the **leads** and the tab in free air [TI-LM2676 p. 5]. The datasheet does not characterise a TO-220 laid flat with its tab on copper [inference].
- The table labels its 2 °C/W "junction-to-case (top)" [TI-LM2676 p. 4]. For a TO-220 the heatsink touches the tab. I take 2 °C/W as the tab path [inference]. Even at 5 °C/W the heatsink case below keeps a margin of more than 25 °C [inference].
- The tab is at ground [TI-LM2676 p. 3], so a clip-on heatsink needs no insulator.
- The package is a standard TO-220 body: 10.16 mm wide, 4.57 mm thick, with a 1.27 mm tab [TI-LM2676 PDF p. 40, NDZ0007B]. A TO-220 clip therefore fits [inference].

### Dissipation at 2.7 A out

Inputs [TI-LM2676 p. 6]:
- RDS(on) is 0.15 Ω typical at 25 °C and 0.29 Ω maximum over −40 to 125 °C.
- IQ is 4.2 mA typical and 6 mA maximum.
- The switching frequency is 225–280 kHz.

Duty cycle uses the SB540's drop of 0.39 V at 2.7 A [VS-SB5xx p. 2]. The switch's rise and fall times are not given.

| Term | How | 12 V, worst | 11.3 V, worst | 12 V, typical |
|---|---|---|---|---|
| Duty cycle D | (VOUT + VD) / (VIN − I·RDS + VD) | 0.464 | 0.494 | 0.453 |
| Conduction | I_rms² × RDS × D; worst 0.29 Ω, typical 0.18 Ω (warm) | 0.99 W | 1.05 W | 0.60 W |
| Switching and drive | residual from TI's 88% efficiency (below), scaled to 2.7 A and to VIN | 0.39 W | 0.37 W | 0.39 W |
| Quiescent | VIN × IQ; 6 mA worst, 4.2 mA typical | 0.07 W | 0.07 W | 0.05 W |
| **LM2676 total** | | **1.45 W** | **1.48 W** | **1.04 W** |

[TI-LM2676 p. 6; VS-SB5xx p. 2; inference]

**The efficiency cross-check that sets the switching term** [inference unless cited]:
- TI gives 88% typical at 12 V and 3 A [TI-LM2676 p. 5]. The curves show about 89% at 12 V and 3 A, and about 88.5% at 2.7 A with 20 V in [TI-LM2676 p. 7, Figs. 5-3 and 5-4].
- At 15 W out, 88% means **2.05 W** lost in all.
- With this spike's parts, the external losses are:
  - the catch diode, 0.65 W [VS-SB5xx p. 2]
  - the inductor's DCR, 0.11 W [BO-2100LL p. 23.3]
  - the input capacitor's ESR, 0.07 W [NI-UPM p. 6]
- That leaves **1.22 W** for the IC. Of this, 0.74 W is conduction at a warm 0.18 Ω and 0.05 W is quiescent, so switching and drive take about **0.43 W** at 3 A, or 0.39 W at 2.7 A.
- This **over-states** the IC's share. TI's test parts were probably lossier than these, for example a 3 A diode with a higher drop [inference]. A bottom-up check with an assumed 50 ns of rise plus fall at 280 kHz gives 0.23 W [inference]. So 0.39 W is a conservative switching term.
- **The design's figure:** D3's "about 1.1 W … from conduction at 0.29 Ω hot plus switching losses" is close to the *typical* case, 1.04 W. With 0.29 Ω, conduction alone is about 1.0 W, and the worst case is **1.45–1.48 W**.
- **So D3's temperatures are low too.** On 4 in² it says about 100 °C; the worst case is about 117 °C. Bare it says about 120 °C, "under the 125 °C maximum"; the worst case is about 146 °C, over it. D3's conclusion, copper or a clip-on heatsink, still holds, but copper alone is thin.

### Junction temperature at 50 °C ambient (limit 125 °C, the top of the recommended range [TI-LM2676 p. 4])

| Cooling | θ to ambient | 12 V, worst (1.45 W) | 11.3 V, worst (1.48 W) | 12 V, typical (1.04 W) |
|---|---|---|---|---|
| **(a) Vertical, ~4 in² 1 oz copper around the leads** | 45 °C/W [TI-LM2676 pp. 4–5] | 115 °C, margin 10 °C | **117 °C, margin 8 °C** | 97 °C, margin 28 °C |
| Vertical, minimum copper | 65 °C/W [TI-LM2676 pp. 4–5] | **144 °C, fails** | **146 °C, fails** | 117 °C, margin 8 °C |
| **(b) Boyd 576802B00000G clip-on**, compound under the tab | 27.3 + 2 (RθJC) + 1 (interface, assumed) = 30.3 °C/W | 94 °C, margin 31 °C | **95 °C, margin 30 °C** | 81 °C, margin 44 °C |
| (b) the same, dry | 27.3 + 2 + 3 (assumed) = 32.3 °C/W | 97 °C, margin 28 °C | 98 °C, margin 27 °C | 84 °C, margin 42 °C |

[TI-LM2676 pp. 4–5; AA-576802 p. 1; inference]

- **The heatsink.** The Boyd (Aavid) 576802B00000G is a TO-220 plug-in heatsink with four spring clips, 19.05 mm high, black anodized, **27.3 °C/W**, for vertical or horizontal mounting [AA-576802 p. 1]. Its natural-convection curve is on p. 2 [AA-576802 p. 2].
  - Stock: Newark 1,403; Sager 8,554; Heilind 2,134; RS 93 of the "W/ROHS" variant [inference; web: findchips.com, 2026-12-19].
  - The source is an Aavid web printout from 2017, hosted by Farnell, not a formal datasheet. Boyd's site refused automated requests. The figure is therefore worth a second look by the owner [inference].
- **The interface resistance is assumed,** 1 °C/W with compound and 3 °C/W dry [inference]. No retrieved source gives it.
- The board's copper is in parallel with the heatsink and is not credited, so case (b) is conservative [inference].
- **A smaller alternative,** Fischer FK 237 SA 220 V, is listed at 21 K/W [inference; web: RS listings, 2026-12-19], with TME stock of 1,194 [inference; web: findchips.com, 2026-12-19]. Fischer's own datasheet was not retrieved, so it is not cited.
- **The 50 °C ambient** is the case's internal air (design D3). The enclosure change should confirm it. Each extra 10 °C costs 10 °C of margin [inference].

### Cooling the layout needs

1. **Mount the LM2676T vertically on its leads, with the Boyd 576802B00000G clipped on** and thermal compound under the tab. That keeps the worst case under 100 °C [inference, from the table above].
2. **Also pour about 4 in² of ground copper around the leads**, TI's 45 °C/W condition [TI-LM2676 p. 5]. Use 2 oz copper if the board's other constraints allow it [TI-LM2676 p. 27]. Without the heatsink the copper alone leaves 8 °C of worst-case margin. Treat that as a fallback, not the plan [inference].
3. **Never fit the LM2676 on minimum copper without a heatsink.** The worst case would pass 125 °C [inference].
4. **Leave room:** the heatsink is 19.05 mm high [AA-576802 p. 1], on top of the TO-220's standing height.

### Heat into the case at 2.7 A (for the enclosure change)

| Source | Worst | Basis |
|---|---|---|
| LM2676 | 1.48 W | above |
| Catch diode SB540 | 0.56 W | 0.39 V × 1.45 A average [VS-SB5xx p. 2; inference] |
| Series diode SB540 | 0.49 W (≤ 0.67 W) | section 1.5 |
| Inductor DCR | 0.09 W | 2.7² × 12 mΩ [BO-2100LL p. 23.3; inference] |
| Input capacitor ESR | 0.05 W | 1.35² × 29 mΩ [NI-UPM p. 6; inference] |
| **Total** | **about 2.7 W** | [inference] |

- The catch diode runs about 14 °C above ambient at 25 °C/W [VS-SB5xx p. 2; inference].
- The inductor runs about 4 °C above ambient, scaling its 30 °C rise at 7.5 A by (2.7/7.5)² [BO-2100LL p. 23.3; inference].

## The current budget (figures for task 3.1)

Worker C counted every active load on the +5 V rail, from the archived designs, this change's design and `logic/README.md`, and took each part's maximum supply current from its datasheet. "Arch D*n*", "harden D*n*", "GAL D*n*" and "power D*n*" mean the decisions of `define-system-architecture`, `harden-clock-and-bus-timing`, `write-gal-equations` and this change. Where decisions disagree, the newest wins. A part is counted only if a decision, a spec or the README places it.

**Outcome:** the parts behind D3's "everything else ≤ 500 mA" row come to **880 mA**, 765 mA of it from parts already designed. The board is then about **2.36 A**, not ≤ 2.0 A. With the keyboard, the mouse and a cartridge, the total is about **3.04 A, 40 mA over the 3 A plan.** Without the two allowances for circuits not yet designed, it is 2.92 A.

**Method.**
- Each part's figure is its datasheet's maximum at 5 V or above. Where the datasheet's maximum is given at another frequency or with no load, I computed the current at the frequency the part actually sees, and tagged the result `[inference]` beside the citation.
- The formula for the glue:

  I = ICC max [cited] + (inputs at TTL levels) × ΔICC [cited] + Σ CPD × VCC × f, per switching channel [CPD cited; TI gives it as typical only]

- The current that charges the nets outside the parts, C_load × VCC × f, is a row of its own, so that no net is counted twice [inference].
- **The figures used** [inference throughout]:
  - VCC = 5.25 V, the top of the `power-and-reset` spec's range for an IC.
  - f = 32 MHz on the clock path, 8 MHz on PHI2 and on anything that changes twice per bus cycle, and 4 MHz on a bus line, which changes at most once per 125 ns cycle.
  - C_load = 50 pF on a bus line, TI's own test load [TI-ACT245 p. 6]; 20 pF on a point-to-point line; 25 pF on the CPU's D0–D7 node.
  - Every channel is taken as switching at its highest rate at once, and every TTL-driven input as high at once. That is a bound, not a typical figure.
- `/private/tmp/claude-503/s/870766957060/scratchpad/budget/scripts/budget.py` computes every figure here. Run it with `python3 -I`.

### The inventory

#### ICs

| # | Qty | Part | Function | Placed by | Datasheet |
|---|---|---|---|---|---|
| 1 | 1 | W65C816S, 40-pin DIP | CPU, 8 MHz | planning document; arch D1 | WDC-816 |
| 2 | 2 | AS6C4008-55 | SRAM, 1 MB. CE is tied active, so both chips always draw operating current | arch D7, D5 | AM-SRAM |
| 3 | 1 | SST39SF040-70 | boot flash, in stacked machine-pin sockets, self-updated | arch D7 | MC-FLASH |
| 4 | 2 | W65C22S | VIA 1: parallel port. VIA 2: keyboard link, beep (PB7), switches 4–8, /CART_DET, user LED | arch D12; kept by harden D7 (L5, option b) | WDC-VIA |
| 5 | 1 | TL16C550A | UART, on the I/O bus | planning document; arch D6 | TI-UART |
| 6 | 1 | TMS9118 | VDP, on a ferrite branch | planning document; arch D6; power D10 | TI-9118 (D3 row, given) |
| 7 | 2 | TMS4416 | 16 KB VRAM, on the main rail | planning document ("16KB VRAM"); power D9, D10; the guide's `vdp/hardware.md` | **none in the repo.** Fetched: TI's 1984 MOS Memory Data Book (`TI-4416`) |
| 8 | 1 | DS12885+ | RTC. The socket also takes a DS12C887+ or an NW12887 | arch D11 | MX-RTC (D3 row, given) |
| 9 | 1 | ATmega4809, 40-pin DIP | keyboard controller, internal oscillator | arch D13 | MCHP-4809 |
| 10 | 1 | MAX232E | RS-232 driver and receiver, socketed | power D8, D9 (replaces the MAX232) | `TI-MAX232E`: planned by task 2.1, **not yet in `parts/sources.md`**. Fetched (`TI-MAX232E`) |
| 11 | 1 | DS1813-5, TO-92 | reset supervisor | power D5 | MX-DS1813 |
| 12 | 5 | ATF22V10C-7PX | address, memory, wait-state, I/O select and interrupt GALs | GAL D1 | MC-22V10 (D3 row, given) |
| 13 | 3 | ATF16V8C-7PU | VIA, boot and clock-term GALs | GAL D1; harden D1 (clock-term) | MC-16V8C (D3 row, given) |
| 14 | 1 | SN74AC244 | '244 #1, the PHI2 distributor: CPU, wait-state GAL, memory GAL, VIA 1, VIA 2, the CPU '245's /OE, the probe header. 7 of 8 outputs used | arch D1; harden D5 (probe header) | TI-AC244 |
| 15 | 2 | SN74ACT74N | the Johnson counter (FF_A, FF_C), LE (FF_B), the CPU '245's /OE (FF_D) | arch D1; harden D7 (L1) | TI-ACT74 |
| 16 | 1 | SN74ABT573AN | bank latch, A16–A23 | arch D4 | TI-ABT573 |
| 17 | 3 | SN74ACT573N | the I/O latch (A0–A3, DC2–DC0), and two slot address latches (A0–A15) | arch D6, D14; harden D7 (L3, L4) | TI-ACT573 |
| 18 | 1 | SN74ACT245N | CPU '245, between the CPU and the system bus | arch D4 | TI-ACT245 |
| 19 | 1 | SN74ACT245N | I/O data buffer, between the system bus and the I/O bus | arch D4, D6 | TI-ACT245 |
| 20 | 1 | SN74ACT245N, DIR tied | clock and RDY buffer: the can, RDY, the slot's PHI2, the CF's -IORD, -IOWR, -CS0, -CS1; channel 8 spare | harden D7 (L2, L6); GAL D7; README | TI-ACT245 |
| 21 | 1 | SN74ACT245N, DIR tied | VIA select buffer: CS1 for each VIA, CS2B, RS0–RS3, RWB | harden D7 (L5, option b) | TI-ACT245 |
| 22 | 1 | SN74ACT245N (family implied) | slot data buffer, enabled by /SLOTBUF_OE | GAL D1, D6; `system-bus` spec ("the I/O and slot data buffers"); the budget's `bus_next_on` uses ACT245 figures | TI-ACT245 |
| 23 | 1 (open) | SN74ACT245N, DIR tied (assumed) | slot control buffer: /ROMSEL, /IOSEL, RWB out | `expansion-slot` spec, "Every slot signal is buffered"; harden D7, L15: "the schematic change picks a TTL-input family. The budget takes an SN74ACT245 with DIR tied" | TI-ACT245 |
| 24 | 1 | CD74HCT14E | gates 1–3: IRQB and NMIB. Gates 4–6: the reset tree | GAL D4; power D6 | TI-HCT14 |

That is 36 IC packages on the +5 V rail, before the open counts below.

That is 36 IC packages on the +5 V rail, before the open counts below.

#### Other active loads

| Qty | Part | Function | Placed by | Datasheet |
|---|---|---|---|---|
| 1 | 32 MHz HCMOS can: Abracon ACO (DIP-14) or ACH (DIP-8), 15 pF load option | system clock, socketed | arch D1; harden D3, D8 | AB-ACO, AB-ACH |
| 1 (open) | 1.8432 MHz can | the UART's clock | not decided in PC816. Rev 2's design: "A 5 V, 1.8432 MHz oscillator can drives XIN through 33 Ω" (the guide's `uart/hardware.md`) | none chosen |
| 1 | CF card | storage, in a back-panel socket | arch D10 | CF-20 (D3 row, given) |
| 1 | video transistor: rev 2's 2N4401 emitter follower | composite output, on the VDP's ferrite branch | power D1, D10 ("VDP and video transistor"); the circuit is the guide's `vdp/hardware.md`, and the composite-video change is still to come | none in the repo |
| 1 | power LED | +5 V present | power D10 ("at a few mA"); `power-and-reset` spec | — |
| 1 | user LED | VIA 2 PB6, "sinking about 2 mA" | arch D12; `boot-rom` spec | — |
| — | pull-ups that can be held low | IORDY 1 kΩ, /WAIT 1 kΩ, /NMI 3.3 kΩ, VDP ~INT, RTC IRQ and slot /IRQ 4.7 kΩ, the DS1813's internal pull-up, the switches, /CART_DET, the write-protect jumper, the PS/2 lines | GAL D4, D7; arch D7, D14; power D5 | values in the pull-ups table |

### The parts

| Part | Qty | Condition | Max per part (mA) | Total (mA) | Source |
|---|---|---|---|---|---|
| W65C816S | 1 | 2.0 mA/MHz, no load, × 8 MHz | 16.0 | 16.0 | [WDC-816 p. 25; inference] |
| AS6C4008-55 | 2 | ICC1 10 mA at a 1 µs cycle and ICC 60 mA at the 55 ns minimum cycle, interpolated linearly to 8 MHz. CE is tied active, so both chips cycle at the bus rate (arch D5) | 30.4 | 60.7 | [AM-SRAM p. 3; inference] |
| SST39SF040-70 | 1 | program and erase. A read is 25 mA at 1/tRC minimum | 35.0 | 35.0 | [MC-FLASH p. 12] |
| W65C22S | 2 | 0.5 mA/MHz "with tester loading", × 8 MHz. WDC marks the figure as estimated | 4.0 | 8.0 | [WDC-VIA p. 38; inference] |
| TL16C550A | 1 | at 5.25 V and 25 °C, XTAL1 at 4 MHz, outputs unloaded | 10.0 | 10.0 | [TI-UART p. 6] |
| TMS4416 | 2 | IDD1 at the minimum cycle, -12 grade. The -15 is 48 mA and the -20 42 mA | 54.0 | 108.0 | [TI-4416 pp. 4-89, 4-90] |
| ATmega4809 | 1 | 11.4 mA typical at 20 MHz and 5 V. No maximum is given there, so it is scaled by the 5 MHz row's maximum over typical, 5 ÷ 3.8, to 15.0 mA; plus 1 mA for peripherals | 16.0 | 16.0 | [MCHP-4809 pp. 463, 466; inference] |
| MAX232E | 1 | 10 mA unloaded, at 25 °C. Plus two drivers into 3 kΩ at their typical 7 V, 2.33 mA each, which cost about twice that from VCC through the charge pump | 19.3 | 19.3 | [TI-MAX232E p. 5; inference] |
| DS1813-5 | 1 | operating current | 0.04 | 0.04 | [MX-DS1813 p. 4] |
| 32 MHz can, Abracon ACO or ACH | 1 | input current, 24–50 MHz, 15 pF load | 45.0 | 45.0 | [AB-ACO p. 1; AB-ACH p. 1] |
| 1.8432 MHz UART can (open) | 1 | input current at 24 MHz or below, if an Abracon ACH is chosen | 30.0 | 30.0 | [AB-ACH p. 1; inference] |
| **ICs from their datasheets** | | | | **348.1** | |
| SN74AC244, '244 #1 | 1 | 0.04 + 7 outputs × (45 pF × 5.25 V × 8 MHz = 1.89) | 13.3 | 13.3 | [TI-AC244 pp. 5, 6; inference] |
| SN74ACT74N | 2 | 0.02 + 1 GAL-driven D input × 1.5 + 2 flip-flops × (45 pF × 5.25 V × 32 MHz = 7.56) | 16.6 | 33.3 | [TI-ACT74 pp. 5, 6; inference] |
| SN74ACT245N, CPU '245 | 1 | 0.04 + 8 B-side inputs × 1.5, read from the SRAMs and the flash, whose VOH is 2.4 V [AM-SRAM p. 3; MC-FLASH p. 12] + 8 × (45 pF × 5.25 V × 4 MHz = 0.95) | 19.6 | 19.6 | [TI-ACT245 p. 6; inference] |
| SN74ACT245N, I/O data buffer | 1 | 0.04 + 10 × 1.5: /OE, DIR, and the B side read from the VDP, the UART, the RTC and the interrupt GAL + 8 × 0.95 | 22.6 | 22.6 | [TI-ACT245 p. 6; inference] |
| SN74ACT245N, clock and RDY buffer | 1 | 0.04 + 5 GAL-driven inputs × 1.5 (RDY, /IORD, /IOWR, /CF_CS0, /CF_CS1) + 45 pF × 5.25 V × (32 + 8 + 5 × 4) MHz = 14.2 | 21.7 | 21.7 | [TI-ACT245 p. 6; inference] |
| SN74ACT245N, VIA select buffer | 1 | 0.04 + 8 GAL-driven inputs × 1.5 + 8 × 0.95 | 19.6 | 19.6 | [TI-ACT245 p. 6; inference] |
| SN74ACT245N, slot data buffer | 1 | 0.04 + 9 × 1.5: /SLOTBUF_OE, and the B side from a cartridge of unknown levels + 8 × 0.95 | 21.1 | 21.1 | [TI-ACT245 p. 6; inference] |
| SN74ACT245N, slot control buffer (open) | 1 | 0.04 + 2 GAL-driven inputs × 1.5 (/ROMSEL, /IOSEL) + 3 × 0.95 | 5.9 | 5.9 | [TI-ACT245 p. 6; inference] |
| SN74ACT573N, I/O latch | 1 | 0.04 + 4 × 1.5 (DC2–DC0, IOLE) + 7 × (25 pF × 5.25 V × 4 MHz = 0.53) | 9.7 | 9.7 | [TI-ACT573 pp. 6, 7; inference] |
| SN74ACT573N, slot address latch | 2 | 0.04 + 1 × 1.5 (/HOLD) + 8 × 0.53 | 5.7 | 11.5 | [TI-ACT573 pp. 6, 7; inference] |
| SN74ABT573AN, bank latch | 1 | outputs low, as for bank $00. Its inputs come from the CPU and an ACT74, at CMOS levels. No CPD is given | 30.0 | 30.0 | [TI-ABT573 p. 4] |
| CD74HCT14E | 1 | 0.02 + gate 1's input from the interrupt GAL at 2.4 V: 1.8 mA, TI's "theoretical worst case" for VI = 2.4 V. Its other inputs are at CMOS levels | 1.8 | 1.8 | [TI-HCT14 p. 5] |
| **Glue** | | | | **210.1** | |

### Charging the nets

C_load × VCC × f for each net, outside every part's ICC [inference]. The GAL rows of D3 are measured with their outputs open [MC-22V10 p. 4; MC-16V8C p. 4], so the GALs' outputs are charged here.

| Net | Lines × C × f | mA |
|---|---|---|
| CPU A0–A15 | 16 × 50 pF × 4 MHz | 16.8 |
| CPU D0–D7 at the bank latch: the bank byte, then the data | 8 × 25 pF × 8 MHz | 8.4 |
| CPU RWB, VDA, VPA | 3 × 50 pF × 4 MHz | 3.2 |
| The bank latch's A16–A23 | 8 × 50 pF × 4 MHz | 8.4 |
| The system data bus | 8 × 50 pF × 4 MHz | 8.4 |
| The I/O bus's D0–D7 and A0–A3 | 12 × 50 pF × 4 MHz | 12.6 |
| The slot's A0–A15, D0–D7, /ROMSEL, /IOSEL and RWB | 27 × 50 pF × 4 MHz | 28.4 |
| The slot's PHI2 | 1 × 50 pF × 8 MHz | 2.1 |
| '244 #1's seven outputs | 7 × 20 pF × 8 MHz | 5.9 |
| The 32 MHz net to the four '74 clock pins (the can's own load is in its 45 mA) | 1 × 25 pF × 32 MHz | 4.2 |
| Q1, Q2, LE and the CPU '245's /OE | 4 × 20 pF × 8 MHz | 3.4 |
| GAL outputs not on a bus: 49 at 4 MHz, and the clock-term GAL's two at 8 MHz | 49 × 20 pF × 4 MHz + 2 × 20 pF × 8 MHz | 22.3 |
| The VIA select buffer's outputs to the VIAs | 8 × 20 pF × 4 MHz | 3.4 |
| The CF's strobes and selects and RDY, through the clock and RDY buffer | 5 × 20 pF × 4 MHz | 2.1 |
| **Total** | | **129.4** |

### Pull-ups held low, LEDs and the video output

| Load | Condition | mA | Source |
|---|---|---|---|
| CF IORDY, 1 kΩ | held low by the card | 5.3 | [decided: design] (GAL D7) |
| Slot /WAIT, 1 kΩ | held low by a cartridge | 5.3 | [decided: design] (arch D14) |
| /NMI, 3.3 kΩ | pulsed low by the controller or a cartridge | 1.6 | [decided: design] (GAL D4) |
| VDP ~INT, RTC IRQ, slot /IRQ, 4.7 kΩ each | asserted | 3.4 | [decided: design] (GAL D4) |
| The DS1813's internal pull-up, 3.5 kΩ minimum | held low by the button or the controller | 1.5 | [MX-DS1813 p. 4] |
| CF INTRQ's 10 kΩ pull-down | driven high by the card | 0.5 | [decided: design] (GAL D4) |
| Image switches 1–3 and configuration switches 4–8, 10 kΩ each (value not chosen) | all ON | 4.2 | [inference] |
| /CART_DET, 10 kΩ (value not chosen) | grounded by a cartridge | 0.5 | [inference] |
| The flash write-protect pull-up, 10 kΩ (value not chosen) | during /IOWR | 0.5 | [inference] |
| PS/2 clock and data, 4 lines, 4.7 kΩ each (value not chosen) | held low | 4.5 | [inference] |
| **Pull-ups** | | **27.2** | |
| Power LED | "a few mA" (power D10), taken as 5 mA | 5.0 | [decided: design; inference] |
| User LED, VIA 2 PB6 | "sinking about 2 mA" | 2.0 | [decided: design] (arch D12) |
| Video transistor, rev 2's 2N4401 emitter follower into 33 Ω and a 75 Ω monitor | its base at VCC at most: (5.25 − 0.6) V ÷ 108 Ω. At the VDP's typical 3.1 V white level [TI-9118 p. 4-2] it is 22.7 mA | 43.1 | [inference] (the guide's `vdp/hardware.md`) |

### Allowances for circuits not yet designed

| Circuit | Allowance (mA) | Why |
|---|---|---|
| The beeper's driver (the audio path change) | 100 | An 8 Ω speaker behind a transistor and a series resistor can draw about 100 mA, and a stuck PB7 would draw it continuously [inference]. A piezo would draw a few mA. |
| The parallel port's buffering and status pull-ups (arch D12) | 15 | Five status lines pulled up by about 4.7 kΩ, about 5.6 mA, plus one or two buffers [inference] |
| **Allowances** | **115** | |

### The new budget (design D3's rows, with "everything else" replaced)

D3's sourced rows are kept as given.

| Load | Current, max (mA) | Source |
|---|---|---|
| 5 × ATF22V10C-7 (address, memory, wait-state, I/O select, interrupt) | 750 | [MC-22V10 p. 4] |
| 3 × ATF16V8C-7 (VIA, boot, clock-term) | 345 | [MC-16V8C p. 4] |
| TMS9118 | ≤ 275 | [TI-9118 p. 4-1; inference] |
| CF card | 100 | [CF-20 p. 30] |
| DS12885 RTC | 15 | [MX-RTC p. 2] |
| ICs from their datasheets | 348.1 | the parts table |
| Glue | 210.1 | the parts table; [inference] |
| Charging the nets | 129.4 | [inference] |
| Pull-ups held low | 27.2 | as above |
| LEDs | 7.0 | [decided: design; inference] |
| Video transistor | 43.1 | [inference] |
| Allowances: the beeper, the parallel port | 115 | [inference] |
| **The board** | **2,364.8, about 2.36 A** (2.25 A without the allowances) | |
| Keyboard | 275 | [IBM-KBD p. 50] |
| Mouse | 100 | [inference] |
| Cartridge | 300 | [decided: owner] |
| **Total** | **3,039.8, about 3.04 A, against a 3 A plan: 40 mA over** (2.92 A without the allowances) | |

**What changes in D3 if the total stands** [inference]:
- The board row's "≤ 2.0 A" and the total's "≤ 2.7 A" no longer hold.
- The input current at 3.04 A is about 5.15 V × 3.04 A ÷ 0.88 ≈ 17.8 W, or 1.57 A at 11.3 V [TI-LM2676 p. 5]. That is still inside the 2 A adapter, but tasks 1.4 and 1.6 must use it, not 1.4 A at 2.7 A.
- The supply requirement is "+5 V SHALL deliver 3 A continuously" (`power-and-reset` spec), and the LM2676's current limit starts at 3.6 A [TI-LM2676 p. 6].
- The largest single entry is still D3's own GAL rows, 1,095 mA, taken from the GALs' clocked figure at 15 MHz with their outputs open [MC-22V10 p. 4; MC-16V8C p. 4]. The wait-state GAL is clocked at 8 MHz, and the other seven aren't clocked at all.

### Uncertainties, largest first

1. **ΔICC at a GAL's high level: 76.8 mA counted, up to about 225 mA more.**
   - 50 ACT inputs and one HCT input are driven by TTL-level outputs: GALs, the SRAMs, the flash, the VDP, the UART, the RTC, or a cartridge.
   - TI gives the ACT parts' ΔICC, 1.5 mA, with the input at 3.4 V [TI-ACT245 p. 6; TI-ACT74 p. 5; TI-ACT573 p. 6]. A GAL guarantees only 2.4 V [MC-22V10 p. 4; MC-16V8C p. 4].
   - For the HCT14, TI gives 1.8 mA at 2.4 V against 450 µA at VCC − 2.1 V, four times as much [TI-HCT14 p. 5]. If the ACT inputs behave alike, the 75 mA becomes 300 mA [inference].
2. **Charging the nets: 129.4 mA**, from 50 pF per bus line with every line changing every cycle [inference]. Real code changes far fewer lines per cycle. Only a measurement can replace this figure.
3. **The beeper: 100 mA**, an allowance for a circuit that hasn't been designed [inference].

Smaller ones:
- **The SRAMs.** At their minimum-cycle figure they would draw 60 mA each, 59 mA more than the interpolation [AM-SRAM p. 3]. Their test condition holds every other pin within 0.2 V of a rail, but A16–A18 come from the ABT573 and /OE and /WE from a GAL, at TTL levels. The datasheet doesn't bound the extra current [inference].
- **The video transistor:** 43 mA bounded, 23 mA at the typical white level.
- **The ATmega4809:** no maximum at 20 MHz [MCHP-4809 p. 463].
- **Maxima at 25 °C only:** the UART [TI-UART p. 6] and the MAX232E [TI-MAX232E p. 5].
- **WDC's VIA figure is estimated** [WDC-VIA p. 38, note 1].

### Not counted

Each would add to the board if a later change adopts it:
- **A second MAX232E**, for DTR, DSR and DCD as on rev 2: +14.7 mA [TI-MAX232E p. 5; inference].
- **A second slot control package**, for /WAIT and /IRQ: about +1.9 mA [TI-ACT245 p. 6; inference].
- **Rev 2's UART activity LEDs** and their 74HCT123: about +10 mA [inference].
- **The TL7705ACP fallback:** +3 mA [TI-TL7705A p. 5].

### Open counts

Each item gives the line that leaves it open. The parts table says what was assumed for each.

1. **The slot control buffer: one package or two, and which family.**
   - "The board SHALL buffer every signal it drives to the slot" (`expansion-slot` spec). Harden D7, L15: "family not chosen yet (arch D14) | the schematic change picks a TTL-input family. The budget takes an SN74ACT245 with DIR tied".
   - The README routes signals both ways through "slot buffer": out, the memory GAL's pin 20 ("slot buffer, then the slot's /ROMSEL") and the wait-state GAL's pin 18 (/IOSEL); in, the wait-state GAL's pin 5 ("slot buffer, then the slot's /WAIT") and the interrupt GAL's pin 7 ("slot buffer, then the slot's /IRQ").
   - One '245 with DIR tied can't carry both directions. So either two packages, or a '244-type part with its halves turned opposite ways, and the SN74ACT244N is Last Time Buy [TI-ACT244 p. 13]. Whether /NMI from the slot is buffered isn't said.
   - Counted: one SN74ACT245N.
2. **The slot data buffer's part and DIR.** The `system-bus` spec names "the I/O and slot data buffers", and the wait-state GAL makes /SLOTBUF_OE, but no document names the part or what drives DIR. Counted: one SN74ACT245N, DIR from RWB.
3. **The I/O data buffer's DIR.** Harden D7, L14 has "/OE and DIR | 22V10", but no GAL in GAL D1 or the README has a DIR output. Counted as a GAL-driven, TTL-level input.
4. **How many MAX232Es.** Power D8, D9 and the `power-and-reset` spec say "the MAX232E" and "the RS-232 driver", one part. Rev 2 needed two for TXD, RTS and DTR out and RXD, CTS, DSR and DCD in ("Two MAX232s turn the UART's 5 V signals into RS-232 levels", the guide's `uart/hardware.md`). No PC816 decision says which modem lines the DE-9 carries. Counted: one.
5. **The MAX232E's orderable part.** Power D8 says TI lists the MAX232E "ACTIVE, in PDIP-16 as the MAX232ECN". TI's package addendum dated 5 December 2026 lists the **MAX232ECN as Obsolete** and the **MAX232EIN (PDIP-16, −40 to 85 °C) as Active** [TI-MAX232E p. 16]. Task 1.3 should order the MAX232EIN. Same supply current [TI-MAX232E p. 5].
6. **The UART's clock.** Not decided in PC816. Counted: one 1.8432 MHz can, as rev 2 had.
7. **The parallel port.** "The buffering and protection between the VIA and the DB-25 are left to a later change" (arch D12). Counted as an allowance.
8. **The beeper's driver.** "Left for later changes: … the audio path" (arch proposal); VIA 2's PB7 makes the beep (arch D12). Counted as an allowance.
9. **The composite output.** Power D1 and D10 feed "the VDP and video transistor" from the ferrite branch, and the clamp diodes "go to the composite-video change" (power, non-goals). Counted: rev 2's 2N4401 emitter follower into 33 Ω and a 75 Ω monitor.
10. **The UART activity LEDs.** Rev 2 had two LEDs driven by a 74HCT123 (the guide's `uart/hardware.md`). No PC816 decision adopts them. Not counted.
11. **Pull-up values not yet chosen:** the image and configuration switches (README, boot GAL: "each switch to ground against a pull-up"), /CART_DET (`expansion-slot` spec), the flash write-protect jumper (arch D7), and the PS/2 clock and data lines (no decision). Counted at 10 kΩ, or 4.7 kΩ for PS/2.
12. **The TMS4416s' speed grade.** They come from the surplus market (arch risks). Counted as the -12, which has the highest current.

## Option 1: the LM2678T-5.0

This section sizes the recommended answer to the budget. It was added after worker C's budget came in, by the coordinator, from the LM2678's datasheet (SNVS029L, June 2025). The arithmetic is in `/private/tmp/claude-503/s/870766957060/scratchpad/opt1/scripts/lm2678_heat.py`, which follows section 1.6's method.

| Figure | LM2676T-5.0 | LM2678T-5.0 |
|---|---|---|
| Pinout, TO-220-7 | 1 switch output, 2 input, 3 CB, 4 GND, 5 NC, 6 FB, 7 ON/OFF [TI-LM2676 p. 3] | the same [TI-LM2678 p. 3] |
| Output, full Tj, 8–40 V in | 4.85–5.15 V, 100 mA–3 A [TI-LM2676 p. 5] | 4.85–5.15 V, 100 mA–5 A [TI-LM2678 p. 5] |
| Efficiency, 12 V in | 88% at 3 A [TI-LM2676 p. 5] | 84% at 5 A [TI-LM2678 p. 5] |
| Current limit, full Tj | 3.6–5.4 A [TI-LM2676 p. 6] | 5.75–8.75 A [TI-LM2678 p. 6] |
| Switch resistance, maximum over Tj | 0.29 Ω [TI-LM2676 p. 6] | 0.225 Ω [TI-LM2678 p. 6] |
| IQ, maximum | 6 mA [TI-LM2676 p. 6] | 6 mA [TI-LM2678 p. 6] |
| Oscillator | 225–280 kHz [TI-LM2676 p. 6] | 225–280 kHz [TI-LM2678 p. 6] |
| RθJA, TO-220, vertical: minimum copper / 4 in² | 65 / 45 °C/W [TI-LM2676 pp. 4–5] | 65 / 45 °C/W [TI-LM2678 pp. 4–5] |
| Inductor at 15 V | L41 at 3 A [TI-LM2676 p. 19] | L41 at 3.5 A, close to the L46 boundary (15 µH, 5.6 A) [TI-LM2678 pp. 17–18] |
| Lifecycle | ACTIVE [inference; web: ti.com, 2026-12-19] | Active Production [TI-LM2678 PDF p. 31] |
| Stock, 2026-12-19 | TME 672, $4.93 at 1 | TME 176, $7.43 at 1; TI "in stock" [inference; web: findchips.com, ti.com] |

**Heat, worst case** (switch resistance at its maximum, IQ at its maximum, and switching scaled from section 1.6's 0.43 W at 3 A) [inference]:

| Load | Input | Dissipation | Junction, clip-on heatsink | Junction, 4 in² copper only |
|---|---|---|---|---|
| 3.04 A, the budget | 12 V | 1.47 W | 95 °C | 116 °C |
| 3.04 A, the budget | 11.3 V | 1.50 W | 96 °C | 118 °C |
| 3.5 A, a new plan | 12 V | 1.86 W | 106 °C | 134 °C, fails |
| 3.5 A, a new plan | 11.3 V | 1.91 W | 108 °C | 136 °C, fails |

**Input side** [inference]:
- **At the budget's 3.04 A:** 5.15 V × 3.04 A ÷ 0.86 ≈ 18.2 W, or 1.61 A at 11.3 V. The 0.86 lies between 88% at 3 A [TI-LM2676 p. 5] and 84% at 5 A [TI-LM2678 p. 5].
- **At 3.5 A:** about 21.5 W, or 1.90 A at 84%.
- **Peak switch current:** about 3.4 A at 3.04 A and 3.9 A at 3.5 A, with the 2100LL's sag. Both are under the LM2678's 5.75 A minimum limit [TI-LM2678 p. 6] and the inductors' ratings (section 1.1).
- **The input fuse.** The MF-RHT200/32 holds 1.60 A at 50 °C [BO-MFRHT p. 2], short of 1.61 A. The RUEF250 holds 1.93 A at 50 °C, trips at 5.00 A and drops at most 0.07 Ω [LF-RUEF pp. 1–2].
- **The input capacitor.** Its RMS current is half the load [TI-LM2676 p. 13], 1.75 A at 3.5 A. The UPM1V102MHD is rated 1.98 A [NI-UPM p. 6], and the short UPM1V102MHD6 1.77 A.

**The LM2678's own capacitor tables,** checked after the owner's decision:
- **Output, 5 V and 22 µH:** one Nichicon PL C5 [TI-LM2678 p. 20], which is 2200 µF, 10 V, 1.71 A [TI-LM2678 p. 17]. The chosen UPM1A222MHD matches it [NI-UPM p. 3].
- **Input:** two MV-GX C13, one PL C25 or one HFQ C16 [TI-LM2678 p. 21]. These are 680 µF, 63 V, 1.5 A each; 1200 µF, 63 V, 2.51 A; and 1500 µF, 63 V, 2.51 A [TI-LM2678 p. 17]. They carry about 2.5 A, half of the LM2678's 5 A, where the text asks for half the maximum load, 1.75 A at 3.5 A [TI-LM2678 p. 13]. One UPM1V102MHD (1.98 A) meets the text. A second in parallel would meet the table [inference].
- **The adapter:** the owner kept the 12 V 2 A adapter.

## Citations checked (task 2.2)

Every page this change cites under a new key was opened again. The first table is the coordinator's check of the change's artifacts. The workers' own checks are in their sections: the DS1813 and TL7705A in section 1.2, the MAX232E and MAX232 in section 1.3, the polyfuses in section 1.4, the LM2676 tables and thermal footnotes in sections 1.1 and 1.6.

| Citation | Claimed | Found | Result |
|---|---|---|---|
| TI-LM2676 p. 1 | 8–40 V input | "8V to 40V wide input voltage range" | confirmed |
| TI-LM2676 p. 3 | TO-220-7 pins 1 switch output, 2 input, 3 CB, 4 GND, 5 NC, 6 FB, 7 ON/OFF | Figure 4-2, NDZ package | confirmed |
| TI-LM2676 p. 4 | Tj max 125 °C; ESD ±2000 V HBM; RθJA 65 / 45 °C/W | the table; footnotes checked in 1.6 | confirmed (thermal footnotes: task 1.6) |
| TI-LM2676 p. 5 | 4.85–5.15 V at 8–40 V, 100 mA–3 A, full Tj; 88% at 12 V, 3 A | 5 V table | confirmed |
| TI-LM2676 p. 6 | ICL 3.6–5.4 A; RDS(on) 0.15 typ, 0.29 hot; fO 225–280 kHz; VFB 1.174–1.246 V | the table | confirmed |
| TI-LM2676 p. 11 | ON/OFF pull-up about 20 µA; 6 V absolute maximum; leave open when unused | 6.3.6 | confirmed |
| TI-LM2676 p. 13 | output cap: crossover ≤ 40 kHz; input cap: RMS = half the load current, voltage 1.3 × Vin max | 7.1.3, 7.1.4 | confirmed |
| TI-LM2676 p. 14 | frequency foldback into a short | "frequency foldback in addition to the current limit" | confirmed |
| TI-LM2676 p. 27 | layout: small AC loops | 7.4.1 | confirmed |
| MX-DS1813 p. 1 | TO-92 pins 1 RST, 2 VCC, 3 GND | pin table | confirmed |
| MX-DS1813 p. 2 | pushbutton: RST low ≥ 1 µs gives a reset held after release | "Operation—pushbutton reset" | confirmed. It applies "when the DS1813 is not in a reset cycle". |
| MX-DS1813 p. 4 | trip 4.50–4.75 V (-5); tRST 100–300 ms; tRPD 2–5 µs; tPB 1 µs; tPBRST 100–300 ms; RP 3.5–7.5 kΩ; IOL 10 mA at 0.4 V; VCC 1.2–5.5 V | DC and AC tables | confirmed. Also found: VIL 0.4 V max and VIH 0.7 × VCC on the RST pin as an input. |
| TI-TL7705A p. 1 | outputs active from about 3.6 V | description | confirmed |
| TI-TL7705A p. 5 | VIT− 4.50–4.60 V at 25 °C; hysteresis 15 mV; 0.65–2.6 ms at CT = 0.1 µF; RESIN ≥ 0.4 µs | the tables | confirmed |
| TI-TL7705A p. 11 | open-collector outputs | the statement is on p. 10 | **corrected to p. 10** in design D5 |
| MC-MCP130 p. 2 | -475 trip 4.50–4.75 V; tRPU 150–700 ms | DC table | confirmed |
| TR-TSR3 p. 1 | 10–30 V in (24 V models); TSR 3-2450 nominal 3 V, adjustable 3.0–6.0 V; 91% at 5 V; full load to 50 °C, half load at 85 °C | | confirmed |
| TR-TSR3 p. 2 | ±2% set; 0.2% line; 0.8% load; ±0.02 %/K; 75 mV p-p (3 Vout models); 1,000 µF max (3 Vout models); current limit 220% typ | | confirmed. Also: transient peak 250 mV typ, 500 mV max, for a 50% load step. |
| TR-TSR3 p. 3 | 270–330 kHz (24 Vin models); Remote on when open, off when shorted (0–0.3 V) | | confirmed |
| TR-TSR3 p. 4 | pins 1 Remote, 2 +Vin, 3 GND, 4 +Vout, 5 Trim; 1.70 mm pitch | | confirmed |
| WDC-816 p. 15 (not a new key) | BE and ABORTB "have no internal pull-ups" | p. 15 describes RESB's internal pull-up; p. 14 RDY's. BE's and ABORTB's descriptions (p. 12) mention none. | **reworded** in the proposal, design D7 and the spec: "the datasheet gives an internal pull-up only for RDY and RESB" [WDC-816 pp. 12, 14, 15] |

**Corrections from the workers' sections,** carried into the change's design, proposal, spec and tasks on 2026-12-19:

| Artifact text | Correct | Source |
|---|---|---|
| D2, D11, task 1.1: the LM2676 tables at "pp. 16–17" | Table 7-2 p. 17; 7-3 pp. 17–18; 7-4 p. 18; the nomograph p. 19; 7-6 p. 21; 7-8 p. 22 | section 1.1 |
| D3: RθJA "[TI-LM2676 p. 4]" | the table is on p. 4, its footnotes on p. 5; the 45 °C/W is for a vertical part with copper around its leads | section 1.6 |
| D3: "about 1.1 W", "about 100 °C" on copper, "about 120 °C" bare | 1.45–1.48 W worst; 117 °C on copper; 146 °C bare, which fails | section 1.6 |
| D1: the series diode "about 0.5 V and 0.7 W at 1.4 A" | about 0.35 V and 0.49 W typical; at most 0.48 V and 0.67 W | section 1.5 |
| D5: tRPD "2–5 µs" | ≤ 5 µs; 2 µs is typical | section 1.2 |
| D5: the 10 mA sink "for VCC from 1.2 V to 5.5 V" | the sink is specified only for VCC ≥ 2.7 V [MX-DS1813 p. 5] | section 1.2 |
| D8, task 1.3: "MAX232ECN" | MAX232EIN; the ECN is obsolete [TI-MAX232E p. 16] | section 1.3 |
| D8, the proposal, the spec: "±15 kV IEC" | ±15 kV air-gap and ±8 kV contact, IEC 61000-4-2, on pins 7, 8, 13 and 14 [TI-MAX232E p. 4] | section 1.3 |
| D4: the slot fuse "≤ 0.17 Ω" for 50 mV at 300 mA | ≤ 0.167 Ω strictly; a 0.17 Ω part drops 51 mV | section 1.4 |
| D1: the regulator's input "about 11.3 V" | include the input fuse's drop, at most 154 mV at 1.4 A [BO-MFRHT p. 1] | section 1.4 |
| The LM2676's document number | SNVS031N, June 2025 | section 1.1 |

**The citations added to the artifacts after the owner's decision,** each checked on the filed PDF on 2026-12-19. The script is `/private/tmp/claude-503/s/870766957060/scratchpad/verify/scripts/check22.py`. Derating figures were read from the 50 °C column, whose header was checked: the seventh in Littelfuse's tables, the sixth in Bourns' MF-R table.

| Citation | Figure in the artifact | Found on the page | Result |
|---|---|---|---|
| TI-LM2678 p. 1 | 8–40 V input | "8V to 40V wide input voltage range" | confirmed |
| TI-LM2678 p. 3 | TO-220-7 pinout | Figure 4-2, NDZ package: 1 Switch_output … 7 ON/OFF | confirmed |
| TI-LM2678 pp. 4–5 | RθJA 65 / 45 °C/W, vertical, footnotes (2), (3); RθJC 2 °C/W; Tj ≤ 125 °C | the table and its footnotes | confirmed |
| TI-LM2678 p. 5 | 4.85–5.15 V at 100 mA–5 A, full Tj; 84% at 12 V, 5 A | 5 V table | confirmed |
| TI-LM2678 p. 6 | ICL 5.75–8.75 A; RDS(on) 0.12 / 0.14 Ω at 25 °C, 0.225 Ω over Tj; IQ 4.2 / 6 mA; 225–280 kHz | the table | confirmed |
| TI-LM2678 p. 11 | ON/OFF: 20 µA pull-up, 6 V maximum, leave open; CBoost 0.01 µF; a broad ground plane | 6.3.3, 6.3.6 | confirmed |
| TI-LM2678 p. 13 | output capacitor: crossover ≤ 40 kHz; input: half the load as RMS, 1.3 × VIN max, a 0.1–0.47 µF ceramic | 7.1.3, 7.1.4 | confirmed |
| TI-LM2678 p. 14 | frequency foldback; 0.01 µF, 50 V boost | 7.1.6 and the short-circuit text | confirmed |
| TI-LM2678 p. 15 | the design procedure; step 7, 0.01 µF | steps 3–7 | confirmed |
| TI-LM2678 p. 3 | the pin table's "100-nF" boost capacitor | "quality 100-nF capacitor from CB to VSW Pin" | confirmed: the datasheet disagrees with itself |
| TI-LM2678 p. 17 | Table 7-2: PL C5 2200 µF/10 V/1.71 A; PL C25 1200 µF/63 V/2.51 A; Table 7-3: L41 22 µH, 5.22 A | the tables | confirmed |
| TI-LM2678 p. 18 | Figure 7-3, LM2678-5: 15 V and 3.5 A in L41, near L46 | read from the rendered figure | confirmed |
| TI-LM2678 p. 20 | Table 7-6, 5 V and 22 µH: one PL C5 | the table | confirmed |
| TI-LM2678 p. 21 | Table 7-8, 5 V and 22 µH: two MV-GX C13, one PL C25 or one HFQ C16 | the table | confirmed |
| TI-LM2678 p. 26 | layout guidelines: ground plane, small loops | 7.4.1 | confirmed |
| TI-LM2678 PDF p. 31 | LM2678T-5.0/NOPB Active Production | addendum, "Addendum-Page 2" | confirmed |
| AA-576802 p. 1 | 27.3 °C/W; 19.05 mm | the printout | confirmed |
| BO-2100LL p. 23.3 | 22 µH; 7.5 A; 11.8 µH at 7.5 A; 0.012 Ω | the 2100LL-220 row | confirmed |
| BO-MFR pp. 1, 4 | MF-R050: 0.50 A hold, 1.00 A trip, 1.17 Ω; 0.36 A at 50 °C | the rows | confirmed |
| BO-MFRHT p. 1 | MF-RHT200: 2.0 A, 3.8 A, 0.045–0.110 Ω; MF-RHT050: 1.10 Ω | the rows | confirmed |
| BO-MFRHT p. 2 | MF-RHT200: 1.60 A at 50 °C | the derating row | confirmed |
| ES-100 p. 1 | 5 A resistive at 28 V DC (silver) | "Silver - 5 Amps with resistive load @ 120VAC or 28VDC" | confirmed |
| LF-RUEF pp. 1–2 | RUEF250: 2.50 A, 5.00 A trip, 30 V, 0.07 Ω; 1.93 A at 50 °C | the rows | confirmed |
| LF-RUSBF pp. 1–2 | RUSBF075: 0.75 A, 1.30 A, 6 V, 0.23 Ω; 0.60 A at 50 °C. RUSBF110: 1.10 A, 2.2 A, 0.140 Ω; 0.92 A at 50 °C | the rows | confirmed |
| LF-RXEF pp. 2–3 | RXEF050: 0.50 A, 1.00 A, 1.17 Ω; 0.36 A at 50 °C | the rows | confirmed |
| MU-1400 p. 1 | 1422311C: 22 µH, 11 A, 0.014 Ω | the row | confirmed |
| NI-UPM p. 3 | UPM1A222MHD: 0.034 Ω, 1710 mA | the row | confirmed |
| NI-UPM p. 6 | UPM1V102MHD: 0.029 Ω, 1980 mA | the row | confirmed |
| PU-SPM2007 p. 2 | PE-54041NL rated 3.0 A | the row (L41 code, 25 µH, 3.0 A) | confirmed |
| SS-PJ002AH p. 1 | 5.0 A, 24 V DC, 2.0 mm pin | the ratings | confirmed |
| TI-MAX232E p. 4 | ±15 kV air-gap, ±8 kV contact, IEC 61000-4-2, pins 7, 8, 13, 14 | the ESD table | confirmed |
| TI-MAX232E p. 13 | 1 µF capacitors | the application text | confirmed |
| TI-MAX232E p. 14 | GND to the plane with several vias | the layout text | confirmed |
| TI-MAX232E p. 16 | MAX232ECN Obsolete; MAX232EIN Active | the addendum | confirmed |
| VS-SB5xx p. 1 | 40 V, 5.0 A, VF ≤ 0.48 V | the ratings | confirmed |
| VS-TLL440 p. 1 | TLLG4400 at 2 mA; VF 1.9 typical, 2.4 maximum | the table | confirmed |
| WE-74276032 p. 1 | 49 Ω at 10 MHz, 83 Ω at 100 MHz; 6 A at 40 K; 5 mΩ | the table | confirmed |


## Datasheets this spike adds

Each was retrieved on 2026-12-19 into its own new directory under `/private/tmp/claude-503/s/870766957060/scratchpad/`, written `S/` below. Task 2.1 files each one under `parts/` and gives it an entry in `parts/sources.md`. The keys `TI-LM2676`, `TR-TSR3`, `MX-DS1813`, `TI-TL7705A` and `MC-MCP130` are already there.

| Key | Document | Revision | Retrieved from | Scratchpad copy | SHA-256 (first 16) | Printed page = PDF page? |
|---|---|---|---|---|---|---|
| `TI-LM2678` | LM2678 SIMPLE SWITCHER Power Converter, High Efficiency, 5A, Step-Down Voltage Regulator | SNVS029L, June 2025 | <https://www.ti.com/lit/ds/symlink/lm2678.pdf> | `S/dl-lm2678/lm2678.pdf` | `d0c40bf3d1fe1b44` | Yes for pp. 1–29; the package addendum is PDF pp. 30–32 ("Addendum-Page 1–3") |
| `TI-MAX232E` | MAX232E Dual RS-232 Driver and Receiver With IEC61000-4-2 Protection | SLLS723D, February 2024; addendum 5 December 2026 | <https://www.ti.com/lit/ds/symlink/max232e.pdf> | `S/spike-supervisor/dl-max232e-ds/max232e.pdf` | `822aee4176dc3ace` | Yes for pp. 1–15; the addendum is PDF pp. 16–17 |
| `TI-4416` | TMS4416 16,384-word by 4-bit DRAM, in TI's *MOS Memory Data Book* | 1984 | <https://bitsavers.mirrorservice.org/components/ti/_dataBooks/1984_TI_MOS_Memory_Data_Book.pdf> | `S/budget/dl-tms4416/1984_TI_MOS_Memory_Data_Book.pdf` (15 MB; task 2.1 files an extract of the TMS4416 pages) | `c36a2f30927a1b3c` | No: printed pp. 4-89 and 4-90 are PDF pp. 129 and 130. A scan with OCR; read as images |
| `BO-MFR` | MF-R Series PTC Resettable Fuses | REV. AR, 09/26 | <https://www.bourns.com/docs/Product-Datasheets/mfr.pdf> | `S/spike-supervisor/dl-bo-mfr/mfr.pdf` | `d22f0f06c8909784` | No numbers printed: cite PDF pages |
| `BO-MFRHT` | MF-RHT Series High Temperature PTC Resettable Fuses | REV. X, 09/26 | <https://www.bourns.com/docs/Product-Datasheets/mfrht.pdf> | `S/spike-supervisor/dl-bo-mfrht/mfrht.pdf` | `cb0275cab473e35d` | No numbers printed: cite PDF pages |
| `LF-RXEF` | PPTC Datasheet, RXEF Series, Radial Leaded | GD 09/21/22 | a distributor mirror, <https://store.comet.bg/download-file.php?id=28452>; littelfuse.com refused | `S/spike-supervisor/dl-lf-rxef2/rxef.pdf` | `ac4f96627a348777` | Yes |
| `LF-RUEF` | PPTC Datasheet, RUEF Series, Radial Leaded | GD 07/16/21 | a distributor mirror (LCSC), <https://atta.szlcsc.com/upload/public/pdf/source/20230529/DA264F2BEEFC9E6B92C0F3F7D2F1D9D2.pdf> | `S/spike-supervisor/dl-lf-ruef2/ruef.pdf` | `e08169d37f1fb91c` | Yes |
| `LF-RUSBF` | PPTC Datasheet, RUSBF Series, Radial Leaded | GD 10/26/22 | a distributor mirror of Farnell's 1895856, <https://novapart.co/media/D/5/B/2E69750D05E9BB5D.pdf> | `S/spike-supervisor/dl-lf-rusbf2/rusbf.pdf` | `3fe60d85ed10c3bc` | Yes |
| `PU-SPM2007` | Pulse, Power Inductors for National Semiconductor SIMPLE SWITCHER | SPM2007_47 (08/20) | a mirror, <https://static.chipdip.ru/lib/439/DOC012439133.pdf> | `S/spike-power/dl-pulse1/pulse.pdf` | `37576e60b73e5dbe` | Yes for pp. 1–4 |
| `BO-2100LL` | 2100LL Series High Current Toroidal Inductors | REV. 01/11 | <https://www.bourns.com/docs/Product-Datasheets/2100LL_series.pdf> | `S/spike-power/dl-bourns2100/b2100.pdf` | `25b6d39c01aeae9f` | No: catalog page 23.3 is PDF p. 1 |
| `MU-1400` | Murata Power Solutions 1400 Series Radial Lead Inductors | KMP_1400C_E01 | <https://pim.murata.com/asset/pim4/inductor/KMP_1400_PDF_INDUCTOR> | `S/spike-power/dl-mu1400/mu1400.pdf` | `895f053b5dc8dd0f` | Yes |
| `WE-7447017` | Würth WE-FI 7447017 (rejected) | 008.000, 2020-12-14 | <https://www.we-online.com/components/products/datasheet/7447017.pdf> | `S/spike-power/dl-we7447017/we7447017.pdf` | `2af96ae3b3bacc2f` | Yes |
| `NI-UPM` | Nichicon UPM series aluminum electrolytic capacitors | CAT.8100M | <https://www.nichicon.co.jp/english/series_items/catalog_pdf/e-upm.pdf> | `S/spike-power/dl-nichpm/upm.pdf` | `e2e48990ddf36f43` | No numbers printed: cite PDF pages |
| `VS-SB5xx` | Vishay SB520 thru SB560 Schottky Barrier Rectifiers | document 88721, 19-Oct-09 | <https://www.vishay.com/docs/88721/sb520.pdf> | `S/spike-power/dl-vssb540/sb540.pdf` | `b2d4c20cf8881929` | Yes |
| `SS-PJ002AH` | Same Sky PJ-002AH DC power jack | 09/12/2024 | <https://www.sameskydevices.com/product/resource/pj-002ah.pdf> | `S/spike-power/dl-ss-pj-002ah/pj-002ah.pdf` | `d9ebd50f9afb6c78` | Yes |
| `SS-PJ102AH` | Same Sky PJ-102AH DC power jack (alternate) | 09/12/2024 | <https://www.sameskydevices.com/product/resource/pj-102ah.pdf> | `S/spike-power/dl-ss-pj-102ah/pj-102ah.pdf` | `4b47c7374d7d02cc` | Yes |
| `SS-PJ002A` | Same Sky PJ-002A DC power jack (not chosen) | 03/11/2025 | <https://www.sameskydevices.com/product/resource/pj-002a.pdf> | `S/spike-power/dl-ss-pj-002a/pj-002a.pdf` | `2e76b8d4f992c72b` | Yes |
| `ES-100` | E-Switch 100 Series toggle switches | sheet dated 11.4.2025 | <https://configured-product-images.s3.amazonaws.com/Datasheets/100.pdf> | `S/spike-power/dl-esw100/esw100.pdf` | `2e9a5cc9a08bf672` | Yes |
| `WE-74276032` | Würth WE-WAFB Sleeve Choke 74276032 | 004.000, 2024-12-27 | <https://www.we-online.com/components/products/datasheet/74276032.pdf> | `S/spike-power/dl-we74276032/we74276032.pdf` | `c86f9f3a455a92bf` | Yes |
| `VS-TLL440` | Vishay TLLG440x / TLLx440x Low Current LED in Ø 3 mm | document 83029, Rev. 2.7, 05-Jul-2022 | <https://www.vishay.com/docs/83029/tllx440x.pdf> | `S/spike-power/dl-vstll440x/tll440x.pdf` | `00746719220c06b4` | Yes |
| `AA-576802` | Aavid (now Boyd) 576802B00000G product printout | a web printout, 2017; not a formal datasheet | <https://www.farnell.com/datasheets/2552796.pdf> | `S/spike-power/dl-aavid/aavid.pdf` | `cced4963d5fbe4bf` | Yes |

**Not obtained:**
- **Nichicon's PL series sheet.** The PL C5's 0.034 Ω is from a distributor's listing.
- **Fischer's FK 237 sheet,** Switchcraft's RAPC722X drawing and Codaca's CPD1480 sheet.
- **ADI's discontinuance notice PDN 26_0046.** Only summaries of it were read.
- **Littelfuse's own copies** of the three PPTC sheets. The owner may want to save current revisions to `inbox/` by hand. If the figures differ, the newer sheet wins.

## The owner's decisions

Put to the owner on 2026-12-19 (task 1.7). Each is recorded in the change's design as `[decided: owner, 2026-12-19]`.

| Question | Decision |
|---|---|
| The regulator, given the 3.04 A budget | **The LM2678T-5.0, with the +5 V plan raised to 3.5 A** (option 1). Its support parts are the ones section 1.1 chose. The input fuse becomes the Littelfuse RUEF250. The TSR 3-2450 fallback is not taken. |
| The PS/2 fuse | **The Littelfuse RUSBF075, 0.75 A.** The spec's "holds 0.5 A" changes. |
| The inductor | **The Bourns 2100LL-220-V-RC toroid if DigiKey or Mouser stocks it; otherwise the Murata 1422311C,** placed in the regulator corner, away from the VDP, its crystal and the composite output. The owner checks the stock. |
| The input fuse and the adapter | **Keep the 12 V 2 A adapter.** The scenario "a short behind the fuse" is reworded: the fuse, or the adapter's own current limit if that is lower, limits the current. |

**Defaults taken, which the owner didn't object to:**
- **The RS-232 requirement's wording.** It names both ratings: ±15 kV air-gap and ±8 kV contact discharge.
- **The highest input voltage is 15 V.**
- **The switch stands vertically,** with its nut through the case wall.
- **Cooling:** the regulator stands on its leads, with the clip-on heatsink and about 4 in² of copper.
- **The plug check.** Check the adapter's plug on the PJ-002AH before the PCB order.
- **Order codes:** the DS1813-5+ and the MAX232EIN.

## Limits of this spike

- **No DigiKey .com, Mouser or Octopart figure.** Those sites refused automated requests. Stock is from findchips.com's republished rows and DigiKey's Canadian site. Before ordering, the owner should check the Bourns 2100LL-220-V-RC, the RUSBF110 (DigiKey quoted 17 weeks) and the LM2678T-5.0, if chosen.
- **The budget is a bound, not a measurement.** It counts every bus line switching every cycle, and every TTL-driven input high at once. Only a measurement at bring-up can replace it.
- **ΔICC at a GAL's 2.4 V high is not published** for the ACT parts. The HCT14's figure suggests up to about 225 mA more [TI-HCT14 p. 5; inference].
- **No thermal measurement.** The heatsink's figure is from a 2017 printout, and the interface resistance is assumed.
- **The jack's fit to a 5.5 × 2.1 mm plug** is the usual pairing, but no source states it.
- **The Littelfuse sheets came from mirrors,** and may not be the current revisions.
- **The PE-54041NL disagreement.** TI's table rates L41 at 5.22 A, and Pulse rates the part it names at 3.0 A [TI-LM2676 p. 17; PU-SPM2007 p. 2]. This spike takes the lower figure and rejects the part.
- **The scripts live in the scratchpad,** as in the earlier spikes.
