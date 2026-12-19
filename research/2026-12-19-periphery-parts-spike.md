# Spike: the parts for the board's periphery

**Date:** 2026-12-19. **Status:** research for `design-board-periphery`, task group 1. Every recommendation is for the owner to decide. The decisions are recorded under "The owner's decisions" at the end.

**The question.** Can every connector and part the change adds be bought in production, through-hole, from a major distributor (design D1)? Does the owner's CF adapter match the design (design D13)? And do sources confirm the figures the design marks `[inference]`?

**Sources.** Tags follow `docs/vdp-uart-guide/README.md`. Keys are in `parts/sources.md` and the guide's `sources.md`. Each section lists the datasheets it adds, with their proposed keys, and task 2.1 files them. Other kinds of source:
- **Web sources** (distributors, maker pages) are tagged `[inference; web: …]`, with what was read and when.
- **Stock** comes from DigiKey's Canadian site, which answered every request, and from findchips.com's republished rows (Newark, Avnet, TME, RS, Rochester). DigiKey's .com site, Mouser and Octopart weren't tried, because the power spike found that they refuse automated requests. No stock figure here is from DigiKey's .com site or Mouser.
- **The owner's adapter** was checked by the owner, with answers and meter readings tagged `[measured: owner's adapter, 2026-12-19]`.

**Method.**
- **Workers.** Three workers did sections 1.1, 1.3 and 1.4. Each section was spot-checked against its PDFs before this summary was written:
  - the EDAC slot's board thickness and keys
  - TE's vertical and horizontal power headers
  - the LM386's input range, quiescent current and minimum-parts circuit
  - the HCT parts' ΔICC
  - ATA-6's DD7 pull-down, series resistors and CSEL rule, with its page offset
  - the 3M ribbon's capacitance
  - the SNAP's UPDI pin
- **Downloads.** Each download sits in its own new directory under `/private/tmp/claude-503/s/870766957060/scratchpad/`, written `S/` below. Scripts that read downloads were run with `python3 -I`.

## Verdicts first

| Task | Question | Verdict | Proposed |
|---|---|---|---|
| 1.1 | The connectors | **Pass.** Every connector has an Active through-hole part in stock. Every metal shell has legs or board locks for the ground plane. Three positions need the owner's choice. | DE-9: NorComp 182-009-113R531. DB-25: NorComp 182-025-213R531. PS/2: two Same Sky MD-60SM, the owner's choice (the spike proposed Kycon's stacked KMDGX-6S/6S-S4N). RCA: Same Sky RCJ-014. Slot: EDAC 395-044-520-202 with key 345-240-318. Headers: Sullins SBH11-PBPC-D05/-D20-ST-BK and PREC003SAAN-RC. Reset button: E-Switch PS1024ALBLK. Power header: TE 171825-4, with 171822-4 housings and 170204-1 contacts. IDE cable: built from 3M 3417-7640, 3435-0 and 3365/40. |
| 1.2 | The owner's CF adapter | **Pass.** A Mesa CFADPT-CS. -ATA SEL is grounded, and P1's pin 4 carries +5 V. | W1 up, W2 and W3 right; the adapter unterminated |
| 1.3 | The parts | **Pass.** Every part is Active and in stock. Five findings correct the design's figures. | LM386N-1/NOPB; SN74HCT245N, SN74HCT125N, CD74HCT14E; onsemi 2N4401BU; Vishay 1N4148-TAP; Same Sky CMS-40558N-L152; Bourns 3386P-1-103LF |
| 1.4 | The sources | **Pass.** Each fact has a source and a page, and each agrees with the design, with three small differences from ATA-6. | IBM-PA, T13-ATA6, IN-ATX12V, TE-171826, TE-171822, 3M-3365, MC-SNAP, MC-PK4, MC-PK5 |

## Recommendation (task 1.5)

### Choices for the owner

Each of these changes the design or a spec.

1. **The PS/2 sockets' colour.** The `keyboard-controller` delta asks for purple and green. Kycon's colour-coded stacked pair, the KMDGX-6SG/P-S4N, is Active, but no distributor has stock: DigiKey quotes 20 weeks. **Recommended: the black stacked pair, Kycon KMDGX-6S/6S-S4N** (DigiKey 357), with the panel labelled. The alternative is two black Same Sky MD-60SM sockets (DigiKey 13,081), which use more of the rear edge. Either way the spec's colours become labels.
2. **The IDE cable.** No stocked cable blocks pin 20 at both ends and is 15 cm or shorter. **Recommended: build it** from two 3M 3417-7640 sockets, two 3M 3435-0 keying plugs in position 20, and 3M 3365/40 ribbon cut to 15 cm or less. That needs a vice or an IDC press. The alternative is Samtec's HCSD-20-D-05.00-01-N-P20-G, 127 mm, made to order and non-returnable.
3. **Pin 20 on the board's header.** No stocked shrouded 2 × 20 header leaves pin 20 out. **Recommended: push pin 20 out of the Sullins SBH11-PBPC-D20-ST-BK before soldering, or clip it flush,** and try it on one header before the PCB order. The alternative keeps pin 20 and relies on the shroud's notch to key the cable, which drops the keying plug at the board end and changes the `ide-port` spec.

### Corrections the spike makes to the design

These correct figures or tags; none is a choice. Task 2.2 and group 3 carry them.
- **The LM386's input level (D3).** It swings only about 3.2 V p-p into 8 Ω at 5 V [TI-LM386 p. 6; inference], so about 0.16 V p-p at its input reaches full output. D3's target of 0.4 V p-p at the trimmer's top would clip AUDIO_IN above about 40% of the trimmer. Task 3.1 sets the dividers for about 0.16 V p-p.
- **The LM386's support parts (D3)** aren't in TI's minimum-parts circuit, which has only the input pot, 250 µF on the output and the 10 Ω + 0.05 µF Zobel network [TI-LM386 p. 10].
  - The pin 7 bypass comes from TI's PSRR condition, 10 µF [TI-LM386 p. 5].
  - TI asks for a supply capacitor close to the pin, with no value [TI-LM386 p. 17]. The 100 µF + 0.1 µF are the design's own choice.
- **The current budget (D12).** The LM386's peak current is about 0.2 A, inside D12's 250 mA row. The '245 can draw up to 2.9 mA more per input held at 2.4 V [TI-HCT245 p. 5], the VIA's guaranteed high [WDC-VIA p. 38]. PA0–PA7 have no pull-ups on the VIA's side, so that is up to about 23 mA more, which task 3.4 lists as an uncertainty. PB0–PB3 and CA2 have pull-ups, which lift their highs to the rail [inference].
- **The video levels (D4).** The 2N4401's VBE is about 0.71 V at 10–25 mA, not 0.65 V [ON-2N4401 p. 4], so every level at the monitor is about 0.04 V lower. The sync-to-white swing is unchanged.
- **The clamp diodes (D4).** Neither 1N4148 sheet rates ESD. Their surge ratings are for 1 µs and longer [VS-1N4148 p. 1; ON-1N4148 p. 2]. D4's claim that static goes into the rails stays `[inference]`.
- **The HCT outputs (D5)** are rated at 6 mA: VOH ≥ 3.84 V and VOL ≤ 0.33 V at 4.5 V [TI-HCT245 p. 5; TI-HCT125 p. 5]. That replaces D5's "about 4–6 mA".

### Defaults the spike takes, unless the owner says otherwise

- **The D-subs** are NorComp's 182 series, the DE-9 and the DB-25 from one family with the same backset, so their faces line up. TE's matching DE-9 has no stock until about 15 January 2027.
- **The slot** is EDAC's 395-044-520-202 with a between-contact key, which costs no contact, as D9 preferred.
  - It takes 0.054–0.070 in (1.37–1.78 mm) boards, 0.062 in (1.57 mm) nominal [ED-395 pp. 1, 2]. Task 2.3 carries this into the `expansion-slot` spec.
  - DigiKey has only 97, so buy early.
  - Inserting a card takes up to about 98 N, so the layout should anchor the slot well [inference].
- **The power header is TE's vertical 171825-4,** since it sits inside the case. The 171826-4 is the right-angle header a floppy drive has [TE-EIS p. 3].
- **The UPDI header's order is +5 V (VTG), GND, UPDI,** to meet the SNAP's and PICkit's pins 2, 3 and 4 [MC-SNAP p. 38; MC-PK4 p. 14; MC-PK5 p. 14]. No external pull-up is fitted: the ATmega4809 has one on UPDI [MCHP-4809 p. 427], and the PICkit guides forbid a pull-up below 10 kΩ and any pull-down [MC-PK4 p. 30].
- **The ATA differences stay as designed** (section 1.4). ATA-6's typical 22 Ω on the strobes and 82 Ω on IORDY and INTRQ are required only for Ultra DMA [T13-ATA6 pp. 14, 15]. Its 5.6 kΩ pull-down on DMARQ [T13-ATA6 p. 13] is left out, because nothing on the board reads DMARQ.
- **The reset button** is the E-Switch PS1024ALBLK. Its sheet gives no contact material or minimum load. If the bring-up sees missed resets, change to a gold-contact button.
- **The SN74HCT125N is the thinnest stock** among the parts (DigiKey 1,240; TME 60; Rochester 22,449), so buy it early.

## 1.1 The connectors

**Verdict: pass, with four points for the owner.** Every connector in design D1 has an Active, through-hole part from a known maker, in stock at DigiKey or Newark on 2026-12-19. Every part with a metal shell has legs or board locks for the ground plane. The four points:
- **The 2 × 20 header.** No stocked header omits pin 20, so pin 20 is pulled by hand before soldering.
- **The IDE cable.** No stocked assembly blocks pin 20 at both ends. It is built from 3M parts, or Samtec builds one to order.
- **The mini-DINs.** Kycon's colour-coded stacked pair is Active but has no stock, so the black stacked pair is recommended.
- **The power header.** The TE 171826-4 named in the brief is the right-angle header. Its vertical twin is the 171825-4.

Checked 2026-12-19. Stock is from DigiKey's Canadian site (digikey.ca), which answered for every part, and from findchips.com's republished Newark, Avnet, TME, RS, Sager and IBS rows. DigiKey's stock is shared across its regional sites [inference]. No figure here is from DigiKey's .com site, Mouser or Octopart. "Active" is DigiKey's product status unless the row says otherwise.

| # | Position | Recommended | Alternate | What qualifies it (cited) | Shell to the ground plane | Lifecycle | Stock, 2026-12-19, and source |
|---|---|---|---|---|---|---|---|
| 1 | DE-9, male, right angle | **NorComp 182-009-113R531** | Amphenol ICC LD09P13A4GX00LF (10.40 mm backset); TE 5747840-4 (no stock) | 9 pins, 0.318 in (8.08 mm) backset, PC mount; hardware code 53 = 4-40 flush inserts with metal-shell fork board locks; 5 A, 250 V [NC-182-113 pp. 1, 2] | **Yes.** Fork board locks of tin-plated steel on the nickel-plated steel shell, soldered in Ø3.2 mm holes [NC-182-113 pp. 1, 2] | Active | DigiKey 5,169. Alt.: Amphenol, DigiKey 6,625; TE 5747840-4, DigiKey **0**, 130 due 15-Jan-2027, 40-week lead [inference; web: digikey.ca, 2026-12-19] |
| 2 | DB-25, female, right angle | **NorComp 182-025-213R531** | TE 5747846-4 (AMPLIMITE HD-20) | 25 sockets, the same 0.318 in series and hardware code 53 as the DE-9; 5 A, 250 V [NC-182-213 pp. 1, 2] | **Yes,** as the DE-9 [NC-182-213 pp. 1, 2]. TE alternate: "Board Lock, Ground Strap" (DigiKey); its drawing wasn't obtained | Active (both) | DigiKey 7,743. Alt.: TE, DigiKey 4,689; Avnet 4,891; TME 4,247 [inference; web: digikey.ca, findchips.com, 2026-12-19] |
| 3 | Two 6-pin mini-DINs | **Kycon KMDGX-6S/6S-S4N**, stacked, black | Two Same Sky MD-60SM; colour-coded Kycon KMDGX-6SG/P-S4N (no stock) | Stacked 6 over 6, right angle; 2 A at 12 V DC; 500 cycles; "fully shielded" [KY-KMDGX66 p. 1] | **Yes.** Tin-plated steel shield with legs in Ø2.30 mm holes [KY-KMDGX66 p. 1]. DigiKey also lists "Board Lock" | Active | DigiKey 357, 20-week lead. Alt.: MD-60SM, DigiKey 13,081; KMDGX-6SG/P-S4N not stocked at DigiKey (20 weeks), Sager 0 [inference; web: digikey.ca, findchips.com, 2026-12-19] |
| 4 | RCA jack, right angle | **Same Sky RCJ-014** (yellow) | Switchcraft PJRAN1X1U04X (yellow; no drawing obtained) | Right angle, through hole; 1 A, 24 V DC; 30 mΩ; −40 to 85 °C [SS-RCJ01 pp. 1, 2] | **Yes.** The shell is tin-plated brass and is the sleeve contact (pin 2), soldered through Ø2.6 mm holes [SS-RCJ01 p. 2] | Active | DigiKey 3,449; IBS 1,000; Newark 0; TME 0. Alt.: DigiKey 1,436 [inference; web: digikey.ca, findchips.com, 2026-12-19] |
| 5 | Slot: vertical 2 × 22 card edge, 2.54 mm | **EDAC 395-044-520-202**, with key **EDAC 345-240-318** | Sullins EBC22DRXH (key only as a factory option) | 44 contacts, 0.100 in pitch, 0.200 in row spacing; PC tails; 3 A; takes **0.054–0.070 in (1.37–1.78 mm)** boards, 0.062 in (1.57 mm) nominal; "accepts between contact and in-contact polarizing keys" [ED-395 pp. 1, 2] | No shell | Active (both EDAC parts) | Socket: DigiKey 97, 9-week lead; IBS 120. Key: DigiKey 1,969; IBS 1,580. Alt.: DigiKey 147 [inference; web: digikey.ca, findchips.com, 2026-12-19] |
| 6 | Shrouded 2 × 5, vertical | **Sullins SBH11-PBPC-D05-ST-BK** | Würth 61201021621 (datasheet refused) | 2 × 5 box header, 2.54 mm, centred polarizing notch; 3 A; gold flash [SU-SBH11 p. 122] | No shell | Active | DigiKey 158,502. Alt.: DigiKey 54,363 [inference; web: digikey.ca, 2026-12-19] |
| 7 | 1 × 3 header | **Sullins PREC003SAAN-RC** | Three pins broken from PREC040SAAN-RC | 2.54 mm, straight; 3 A per contact; Ø1.00 mm holes [SU-PREC p. 1] | No shell | Active | DigiKey 57,802. Alt.: DigiKey 35,465 [inference; web: digikey.ca, 2026-12-19] |
| 8 | Reset button, panel mount | **E-Switch PS1024ALBLK** | E-Switch PS1024ALRED (red cap) | SPST off-(on), momentary, normally open; solder lugs; 3 A at 125 V AC; 50 mΩ max initial; 6,000 cycles; Ø7.2 mm panel hole, M7 × 0.75 bushing [ES-PS1024 p. 1] | No shell | Active | DigiKey 3,499 [inference; web: digikey.ca, 2026-12-19] |
| 9 | Shrouded 2 × 20, vertical, pin 20 removed | **Sullins SBH11-PBPC-D20-ST-BK**, pin 20 pulled by hand | Würth 61204021621, the same way | 2 × 20 box header, 2.54 mm, centred polarizing notch; 3 A [SU-SBH11 p. 122]. **No stocked part omits pin 20** (note 9) | No shell | Active | DigiKey 59,605. Alt.: DigiKey 3,617 [inference; web: digikey.ca, 2026-12-19] |
| 10a | Floppy-style power header, male, vertical | **TE 171825-4** (EI series, vertical) | TE 171826-4 (the right-angle header the brief names) | 4 positions, 2.5 mm, vertical; Ø0.9 mm holes for a 1.6 mm board [TE-EIHDR p. 8]; mates with the 171822 housing [TE-EIS p. 3]; 2 A (DigiKey) | No shell | Active (both) | DigiKey 13,880, 31-week lead. Alt.: DigiKey 3,889 [inference; web: digikey.ca, 2026-12-19] |
| 10b | Lead: two female housings | **TE 171822-4** × 2 | — | 4-position receptacle with latch; mates with 171825 and 171826 [TE-EIS p. 3] | — | Active | DigiKey 2,689 [inference; web: digikey.ca, 2026-12-19] |
| 10c | Lead: crimp contacts | **TE 170204-1** × 6, plus spares | — | Loose-piece receptacle contact, brass, pre-tinned, 26–20 AWG, for the 171822; hand tool 91556-1 [TE-EIS p. 3]. 3 A at 26 AWG, 4 A at 22 AWG, 250 V [TE-EIS p. 2] | — | Active | DigiKey 19,095 [inference; web: digikey.ca, 2026-12-19] |
| 11 | IDE cable, 40 conductors, ≤ 15 cm, pin 20 blocked at both ends | **Built:** 3M 3417-7640 × 2, 3M 3435-0 keying plug × 2 (in position 20), 3M 3365/40 ribbon | **Ready-made, to order:** Samtec HCSD-20-D-05.00-01-N-P20-G | Socket: 40-pin IDC, closed end, centre bump; 26 or 28 AWG; 1 A. Keying plug: "order separately" [3M-3417 pp. 1, 2]. Ribbon: 28 AWG 7 × 36 at 0.050 in; 47.5 pF/m [3M-3365 p. 1]. Samtec: "–P XX = position polarization" at both ends, 5.00 in ± 1/8 in [SAM-HCSD pp. 1, 2] | No shell | Socket and ribbon Active; key not stated (orderable at Newark) | Socket: DigiKey 945. Key: Newark 7,766; RS 338; Heilind 393; DigiKey doesn't list it. Ribbon: DigiKey 346 ft. Samtec: made to order, no distributor stock with -P20; DigiKey lists HCSD-20-D-05.00-01-N [inference; web: digikey.ca, findchips.com, 2026-12-19] |

**Verify (task 1.1):**
- **Every position has a part.** Every connector in design D1 is in the table: positions 1–9, the power header with its lead (10a–c), and the cable (11).
- **Every shell meets the ground plane.** The DE-9, the DB-25, the mini-DINs and the RCA jack each have a metal shell with legs or board locks to solder to the ground plane, per their drawings. The rest have no shell.

### Notes for the owner

**1–2. The D-subs.**
- **Why NorComp.** NorComp isn't on the preferred list, but the DE-9 and DB-25 come from one drawing family, with the same 8.08 mm backset and hardware, so both faces sit the same distance behind the panel [NC-182-113 p. 1; NC-182-213 p. 1].
- **The alternates.** TE's matching DE-9 plug, the 5747840-4, has no stock until about 15 January 2027. Amphenol's LD09P13A4GX00LF is stocked, but its 10.40 mm backset would put its face about 2.3 mm forward of a 0.318 in DB-25 [inference; web: digikey.ca, 2026-12-19]. The TE 5747846-4 DB-25 is a fine alternate on its own.
- **The cables' jackscrews.** The 4-40 flush inserts take them [NC-182-113 p. 2].
- **How the shell grounds.** The board locks are the shell's only path to the plane. NorComp's ground-strap options (16–18) are a different hardware code [NC-182-113 p. 2].

**3. The PS/2 sockets.**
- **Colour.** Kycon makes the stacked pair in the PC 99 colours as the KMDGX-6SG/P-S4N, Active, but nobody had stock on the day (DigiKey: not stocked, 20 weeks; Sager: 0). The black KMDGX-6S/6S-S4N is recommended, with the panel labelled.
- **Which port is which.** Kycon labels the bottom port's contacts A1–A6 and the top's B1–B6 [KY-KMDGX66 p. 1]. On PCs the keyboard (purple) is usually the bottom port and the mouse (green) the top [inference]. That is for the schematic.
- **The single-socket alternate.** Same Sky's MD-60SM is only "side shielded" [SS-MDSM p. 1]. Its footprint changed at date code 03/03/2022, and the sheet gives both [SS-MDSM p. 3], so the layout must use the newer one.

**4. The RCA jack.** RCJ-01 is a metal-shell jack, unlike Same Sky's plastic-bodied RCJ-04 (rejected for that reason). DigiKey's "Unshielded" means only that the jack has no separate shield. The Switchcraft alternate's linked bulletin covers only multi-jack versions, so its drawing wasn't obtained.

**5. The slot.**
- **Board thickness.** The EDAC slot takes 0.054–0.070 in (1.37–1.78 mm), 0.062 in (1.57 mm) nominal [ED-395 pp. 1, 2]. Sullins's alternate takes 0.062 ± 0.008 in (1.57 ± 0.20 mm) [SU-C10881 p. 1]. A JLCPCB 1.6 mm cartridge fits both [inference]. Task 2.3 carries the figure into the `expansion-slot` spec.
- **The key costs no contact.** EDAC's 345-240-318 is a separate "polarizing key between contact" (DigiKey: "Keying Plug (Intercontact)") [inference; web: digikey.ca, 2026-12-19]. The 345 and 395 series share one ordering guide and drawing, and the guide distinguishes them by insulator colour, green or black [ED-395 pp. 1, 2]. So the key fits the 395 [inference]. The cartridge then needs a 0.042 in (1.07 mm) slot at the key [ED-395 p. 2]. An in-contact key would need a 0.080 in (2.03 mm) slot and would replace a contact pair [ED-395 p. 2].
- **Where the key goes** is the design's choice (D9).
- **Sullins's key.** It is moulded in at the factory, either between positions (0.030 in wide, no contact lost) or in a position (0.070 in, replacing a pair). The code comes from Sullins drawing C13556 [SU-C10881 p. 3], which isn't public, so a keyed Sullins part is a special order.
- **Insertion force.** Up to 16 oz per contact pair [ED-395 p. 1; SU-C10881 p. 1], which is up to about 22 lb (98 N) for 22 pairs [inference]. EDAC's mounting code 02 gives Ø3.25 mm holes in flush lugs [ED-395 p. 1]. Screwing the lugs to the board keeps that force off the solder joints [inference].
- **Contact numbering.** EDAC numbers its two rows odd and even [ED-395 p. 2], and Sullins numbers them A and B [SU-C10881 p. 1]. D9's A/B map must be tied to one of them in the schematic.
- **PCB holes.** For the 520 tail: 0.042 in +0.004/−0.000 (1.07 mm) [ED-395 p. 2].

**6–7. The 2 × 5 and 1 × 3 headers.** The SBH11's centred notch keys a 2 × 5 IDC socket with a centre bump [SU-SBH11 p. 122]. The UPDI header's pin order is still the owner's open question (D10). The PREC003SAAN-RC is tin-plated, which is ample for a programming header.

**8. The reset button.**
- **The rating doesn't fit the circuit.** The PS1024 is rated for 3 A at 125 V AC [ES-PS1024 p. 1]. The reset node carries only the DS1813's pull-up current. The sheet gives no contact material and no minimum load. Silver contacts can be unreliable at milliamps [inference]. If the bring-up sees missed resets, a gold-contact button is the fix.
- **Panel.** It mounts in a Ø7.2 mm hole on an M7 × 0.75 bushing 6.0 mm long [ES-PS1024 p. 1], which suits a printed panel a few millimetres thick [inference].
- **The lead.** Two wires soldered to the lugs go to front-panel pins 1 and 2 (D8).

**9. The IDE header's pin 20.**
- **No stocked part omits it.** Searches found no stocked 2 × 20 shrouded header from a known maker with pin 20 left out, and Sullins's SBH11 coding has no such option [SU-SBH11 p. 122].
- **Recommended: pull it.** Push pin 20 out through the base from the tail side with pliers before soldering. The footprint keeps pin 20's hole, unconnected. Neither maker documents pin removal [inference], so **try it on one header before the PCB order.**
- **If it won't pull.** Clip it flush with the shroud floor. A cable with pin 20 blocked must seat fully, so a stub that is left will stop it.
- **The mating cable.** The header's centred notch [SU-SBH11 p. 122] takes the 3M socket's centre bump [3M-3417 p. 2].

**10. The adapter's power lead.**
- **Vertical, not right-angle.** TE's brochure lists the 171825 as "Vertical, w/o Kink" and the 171826 as "Horizontal" [TE-EIS p. 3]. The brief's 171826-4 is therefore the right-angle header found on floppy drives. Either mates with the 171822 housing [TE-EIS p. 3].
- **Contacts and wire.** Each housing needs three contacts, in positions 1–3. Position 4 is left empty at both ends, so the adapter end's empty position sits over P1's key (D13). Six contacts make one lead. 22 AWG gives a 4 A rating against a 110 mA load [TE-EIS p. 2].
- **Crimping.** TE's hand tool is the 91556-1 [TE-EIS p. 3]. A generic open-barrel crimper also works [inference].
- **Pin numbering: not from TE.** TE's 171822 and 171825 drawings would show which end is position 1, but te.com refused. The 1998 catalog page shows no numbers [TE-EIHDR p. 8].
- **The convention it rests on.** D13's wiring relies on the PC floppy convention (1 +5 V, 2 and 3 ground, 4 +12 V), which task 1.4 sources [inference]. The plan is a lead wired 1–1, 2–2 and 3–3, so the board's pin 1 (+5 V) meets P1's pin 4 [inference]. Task 1.2's meter check confirms it before the first power.

**11. The IDE cable.**
- **Built from 3M parts (recommended).** The socket's ordering code: 3417 is the 40-position series, 7 the closed-end cover, 6 the centre bump with military polarization, and 40 a 40-position plastic strain relief [3M-3417 p. 2]. 3M's sheet lists the 3435-0 keying plug only as "order separately" [3M-3417 p. 2]. It is pressed into the socket's position 20 [inference]. Cut the 3365/40 so the assembly is 15 cm or less end to end, with the red-marked conductor to pin 1 at both ends.
- **Pressing it.** The IDC sockets need a press or a smooth-jawed vice.
- **Ready-made, from Samtec (alternate).** Samtec's HCSD takes "–P XX", which polarizes position XX at both ends of a double-ended cable. Its positions are numbered 01/02 across the first pair, as IDE numbers its pins [SAM-HCSD p. 2]. "–N" (notch polarization) is required on the HCSD, "–G" gives grey cable with a red edge, and the length is in inches ± 1/8 in, 2 in minimum [SAM-HCSD pp. 1, 2].
- **The Samtec code.** HCSD-20-D-05.00-01-N-P20-G gives 127 mm [inference: Samtec's code built from the sheet]. Samtec IDC assemblies are "non-standard, non-returnable" [SAM-HCSD p. 1]. Confirm the code with Samtec before ordering.
- **For D13's capacitance (task 1.4).** 3M gives 47.5 pF/m unbalanced (ground–signal–ground) and 26.7 pF/m between a pair [3M-3365 p. 1], against D13's assumed 50 pF/m. 15 cm then adds about 7 pF a line [inference].
- **The adapter end.** If the Mesa adapter's 40-pin header has a shroud with no centre slot, the socket's centre bump won't fit. Most adapters' headers are unshrouded [inference]. Task 1.2 can look.

### Datasheets for 1.1

Each was retrieved on 2026-12-19 into its own new directory under `/private/tmp/claude-503/s/870766957060/scratchpad/spike-periph-conn/`, written `S/` below. "Sheet N" of a drawing is cited as page N. Where no page number is printed, cite the PDF page.

| Proposed key | Document | Revision | Retrieved from | Scratchpad copy | SHA-256 (first 16) | Printed page = PDF page? |
|---|---|---|---|---|---|---|
| `NC-182-113` | NorComp 182-YYY-113RYY1, R/A 0.318 in male economy D-sub | Rev 16 (PDF modified 2026-04-14) | <https://content.norcomp.net/rohspdfs/Connectors/18Y/182/182-yyy-113Ryy1.pdf> | `S/dl-norcomp-182/182-yyy-113Ryy1.pdf` | `bbdfba8ac0d25c59` | Yes: sheets 1–2 are PDF pp. 1–2 |
| `NC-182-213` | NorComp 182-YYY-213RYY1, R/A 0.318 in female economy D-sub | Rev 18 (PDF modified 2026-04-14) | <https://content.norcomp.net/rohspdfs/Connectors/18Y/182/182-yyy-213Ryy1.pdf> | `S/dl-norcomp-182f/182-yyy-213Ryy1.pdf` | `7a64ee459d272afa` | Yes: sheets 1–2 |
| `KY-KMDGX66` | Kycon KMDGX-6S/6S-S4N, stacked mini-DIN 6/6, fully shielded | Rev B10, 04/25/19 | <https://www.kycon.com/Pub_Eng_Draw/KMDGX-6S-6S-S4N.pdf> | `S/dl-kycon-6s6s/KMDGX-6S-6S-S4N.pdf` | `b16a77ec4a646195` | One sheet, unnumbered: p. 1 |
| `SS-MDSM` | Same Sky MD-SM series mini-DIN connector (alternate) | Rev 1.09, 09/12/2024 | <https://www.sameskydevices.com/product/resource/md-sm.pdf> | `S/dl-ss-mdsm/md-sm.pdf` | `6348a2d5469dcc8b` | Yes ("page N of 5") |
| `SS-RCJ01` | Same Sky RCJ-01 series RCA jack | Rev 1.06, 08/12/2026 | <https://www.sameskydevices.com/product/resource/rcj-01.pdf> | `S/dl-ss-rcj01/rcj-01.pdf` | `c45d8c238cf57757` | Yes ("page N of 3") |
| `ED-395` | EDAC 345/395 Series Card Edge Connectors 0.100 in Pitch, ordering guide | No revision printed; PDF created 2020-08-31 | <https://files.edac.net/edac/content/series/og/English/EDAC%20345%20395%20Series%20Card%20Edge%20Connectors%20English%20Ordering%20Guide.pdf> | `S/dl-edac-395/edac-345-395-og.pdf` | `2f5ab5d6977298b7` | No numbers printed: cite PDF pp. 1–3 |
| `SU-C10881` | Sullins drawing C10881, Edgecard .100 CC LP, `__C__D(RX,RJ)_` (EBC22DRXH; alternate) | Rev P, 2/1/2024 | <https://drawings-pdf.s3.amazonaws.com/C10881.pdf> | `S/dl-sullins-ebc/C10881.pdf` | `a0817cc8b3bc7902` | Yes: sheets 1–3 |
| `SU-SBH11` | Sullins catalog page, .100 in Shrouded (Box) Headers, SBH11 Series | Catalog p. 122 (PDF modified 2018-10-17) | <https://s3.amazonaws.com/catalogspreads-pdf/PAGE122%20.100%20SBH11%20SERIES%20MALE%20BOX%20HDR%20ST%20RA%20SMT.pdf> | `S/dl-sullins-sbh11/sbh11.pdf` | `4c3023a22e195045` | No: printed p. 122 is PDF p. 1 |
| `SU-PREC` | Sullins drawing 11635, Header Male .100 in Pitch, Straight, `_R_C___S__N-RC` | Rev B, 08/04/2011 | <https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/2585/z%20RzCzzzSzzN-RC%2C%20ST%2C11635-B.pdf> (DigiKey's copy) | `S/dl-sullins-prec/prec-11635-B.pdf` | `eeb7b323dee3205f` | One sheet: p. 1 |
| `ES-PS1024` | E-Switch PS1024 Panel Mount Push Button Switches | No revision printed (PDF modified 2025-01-16) | <https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/6531/141_E_Switch_PS1024-1165682.pdf> (DigiKey's copy) | `S/dl-es-ps1024/ps1024.pdf` | `e770c5d51b70581b` | One page, unnumbered: p. 1 |
| `TE-EIS` | TE Economy Interconnection Series (EIS) Connectors brochure | 1-1773972-5, 03/19 | <https://zoro.com/static/cms/enhanced_pdf/Waldom%20Electronics_ENGxxDSxx1xx1773972xx5xxEISxxConnectorsxxBrochurexx0319xxab15c7.pdf> (a distributor mirror; te.com refused) | `S/dl-te-eis-brochure/eis-brochure.pdf` | `d93ed246135b198b` | Yes for pp. 2–4; p. 1 unnumbered |
| `TE-EIHDR` | AMP catalog 1242174, EI Series, Post Headers (Board Applied), vertical 2.5 mm | Issued 6-98 | <https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/2590/Post%20Headers%20%28Board%20Applied%29.pdf> (DigiKey's copy) | `S/dl-te-postheaders/post-headers.pdf` | `c6c8bbb145dbfdab` | No: printed p. 8 is PDF p. 1. A scan with no text layer; read as an image |
| `3M-3417` | 3M .100 × .100 in Wiremount Socket, .050 in pitch cable, 3000 Series | TS-0718-04, September 17, 1999 | <https://sy-dep-epc-lpc.web.cern.ch/components/datasheets/epc-lpc%20(converters)/3000%20series%20-%20Wiremont%20socket%20-%203M.pdf> (a mirror; 3M refused) | `S/dl-3m-3000skt-cern/3m-3000-wiremount.pdf` | `b415e06f0a4771b4` | Yes: sheets 1–2. **Old;** DigiKey links a newer 3M copy that refused |
| `3M-3365` | 3M Round Conductor Flat Cable, .050 in, 28 AWG stranded, PVC, 3365 Series | TS-0080-15, December 12, 2006 | <https://www.farnell.com/datasheets/190363.pdf> (Farnell's copy; 3M refused) | `S/dl-3m-3365/ts0080.pdf` | `3244bab3a7df22df` | Yes: sheets 1–2; PDF p. 3 is 3M's notice |
| `SAM-HCSD` | Samtec HCMD, HCMS, HCSD, HCSS series, .100 in IDC socket and terminal cable | F-226 WEB, Rev 14MAY26 | <https://suddendocs.samtec.com/catalog_english/hcsd.pdf> | `S/dl-samtec-hcsd/hcsd.pdf` | `ef1cd9c49f534204` | No numbers printed: cite PDF pp. 1–2 |

**Not obtained:**
- **TE's drawings** for the 5747846-4, 5747840-4, 171825-4, 171826-4, 171822-4 and 170204-1, and TE's specs 108-5118 and 114-5035 (te.com refused).
- **Würth's** 61201021621 and 61204021621 sheets.
- **Amphenol's** D-sub brochure.
- **Sullins drawing C13556,** the key codes.
- **Kycon's** KMDGX-6SG/P-S4N drawing. DigiKey's link, `KMDGX-6S-P-S4N.pdf`, returned 404.
- **A current 3M TS-0718.**
- **The Switchcraft PJRAN1X1U04X drawing.**
- **The 3435-0 keying plug's own drawing.** Only TS-0718's ordering line names it.

### Sites that refused (1.1)

- **Refused (403):**
  - te.com: every DocumentDelivery URL. te.com.cn returned 567.
  - we-online.com: both datasheet URLs, though it answered on the previous spike.
  - multimedia.3m.com.
  - cdn.amphenol-cs.com.
  - Samtec's `tst.pdf` (the URL may be wrong; `hcsd.pdf` answered).
  - The S3 copy of Sullins drawing C13556.
  - rs-online.com product pages.
- **Failed:** kycon.com returned 404 on DigiKey's link for the colour-coded part, and datasheetspdf.com didn't resolve.
- **findchips.com.** Through WebFetch it worked for most parts, but it returned "No results" for parts that exist (TE 171826-4, TE 5747840-4, Amphenol L717SDE09P1ACH4F). So an empty findchips page isn't evidence of no stock. With curl it served only a partial page.
- **Not tried,** having refused on the previous spike: DigiKey's .com site, Mouser and Octopart.

## 1.2 The owner's CF-to-IDE adapter

**Verdict: pass.** The adapter is a Mesa CFADPT-CS [decided: owner, 2026-12-19]. Its datasheet gives its pinouts, jumpers and size. The owner's meter checks confirm the two facts the design depends on: the card's -ATA SEL is grounded, and P1's pin 4 carries +5 V. Nothing stops the spike.

**Source.** Mesa's CFADPT-CS datasheet, dated "8-05", two pages with no printed page numbers, cited by PDF page as `MESA-CFADPT` (see "Datasheets this spike adds"). Mesa's product page, <https://www.mesanet.com/diskcardinfo.html>, links it and lists no manual [inference; web: mesanet.com, 2026-12-19].

### From the datasheet

- **Connectors.** It has both a 44-pin 2 mm (laptop) and a 40-pin 0.1 in (motherboard) IDE connector [MESA-CFADPT p. 1].
- **The 40-pin pinout** [MESA-CFADPT p. 2]:

  | Pin | Signal | Pin | Signal | Pin | Signal | Pin | Signal |
  |---|---|---|---|---|---|---|---|
  | 1 | /RESET | 2 | GND | 3 | D7 | 4 | D8 |
  | 5 | D6 | 6 | D9 | 7 | D5 | 8 | D10 |
  | 9 | D4 | 10 | D11 | 11 | D3 | 12 | D12 |
  | 13 | D2 | 14 | D13 | 15 | D1 | 16 | D14 |
  | 17 | D0 | 18 | D15 | 19 | GND | 20 | KEY |
  | 21 | DMARQ | 22 | GND | 23 | /IOW | 24 | GND |
  | 25 | /IOR | 26 | GND | 27 | IOCHRDY | 28 | NC |
  | 29 | /DMAACK | 30 | GND | 31 | IRQ | 32 | /IOCS16 |
  | 33 | A1 | 34 | /PDIAG | 35 | A0 | 36 | A2 |
  | 37 | /CSEL0 | 38 | /CSEL1 | 39 | /DASP | 40 | GND |

  The 44-pin connector adds 41 and 42 VCC, 43 GND and 44 NC. It matches the `ide-port` spec pin for pin, under Mesa's names (/CSEL0 and /CSEL1 are -CS0 and -CS1; IOCHRDY is IORDY; IRQ is INTRQ). Pin 28, CSEL, is not connected on the adapter.
- **The power connector, P1** [MESA-CFADPT p. 2]: 1 KEY, 2 GND, 3 GND, 4 +5V. It powers the card when a 40-pin cable is used [MESA-CFADPT p. 1]. Mesa's product page calls it a "floppy style .1" header" and gives the card's supply as "5V at <100mA" [inference; web: mesanet.com, 2026-12-19].
- **Jumpers** [MESA-CFADPT p. 2], with the card oriented "Power connector on top, CF card facing right":
  - **W1:** up for master, down for slave. Set up.
  - **W2 and W3:** right for NORmal, left for DMA. Set right.
- **Termination.** The CFADPT-CS has passive AC termination on its address and strobe signals; the CFADPT-CS-NT has none [MESA-CFADPT pp. 1, 2]. The owner chose the CFADPT-CS-NT, or the termination removed [decided: owner, 2026-12-19].
- **Other features** [MESA-CFADPT p. 1]: an activity LED; a push-button card ejector, suited to panel mounting; support for DMA-capable cards; an optional 3.3 V regulator for 3.3 V IDE interfaces, not used here.
- **Size and holes,** read from the drawing [MESA-CFADPT p. 2]:
  - The board is 2.250 × 2.600 in (57.2 × 66.0 mm).
  - Four corner holes sit 0.100 in in from each edge, so their centres are 2.050 × 2.400 in apart (52.1 × 61.0 mm) [inference: the spacing is computed from the drawing's 0.100, 2.150, 2.500 and 2.600 in dimensions].
  - **The card slot.** The CF socket's open end and the ejector are on the edge opposite the IDE headers, as the datasheet's photo shows [MESA-CFADPT p. 1; inference]. So the slot faces the panel and the cable leaves inboard. P1 is on a side edge.

### The owner's answers (2026-12-19)

| Question | Answer | Tag |
|---|---|---|
| The adapter | Mesa CFADPT-CS, used through its 40-pin connector on a ribbon of 15 cm or less | [decided: owner, 2026-12-19] |
| Termination | the CFADPT-CS-NT, or the CFADPT-CS with its termination removed | [decided: owner, 2026-12-19] |
| The 40-pin header's pin 20 | removed | [measured: owner's adapter, 2026-12-19] |
| The mounting holes' diameter | about 3.2 mm, for M3 or #4 screws | [measured: owner's adapter, 2026-12-19] |

### The meter checks (owner, unpowered, no card, 2026-12-19)

| Check | Expected | Result |
|---|---|---|
| The CF socket's pin 9 (-ATA SEL) to ground | 0 Ω: True IDE mode [CF-20 p. 28] | pass [measured: owner's adapter, 2026-12-19] |
| P1's pins 2 and 3 to IDE pin 2 | 0 Ω: ground | pass [measured: owner's adapter, 2026-12-19] |
| P1's pin 4 to the 44-pin connector's pin 41 or 42 | 0 Ω: +5 V (VCC) | pass [measured: owner's adapter, 2026-12-19] |

The task also asked where the card's pin 44 goes with W2 and W3 right. The owner chose to skip that check [decided: owner, 2026-12-19]. It doesn't decide anything: IDE pin 29's 10 kΩ pull-up holds pin 44 high whichever way the jumpers route it (design D13), and the bring-up's check that the card answers in True IDE mode covers it.

**No stop condition is met.** Pin 9 is grounded, and P1's +5 V is its pin 4.

### Datasheets for 1.2

| Proposed key | Document | Revision | Retrieved from | Scratchpad copy | SHA-256 (first 16) | Printed page = PDF page? |
|---|---|---|---|---|---|---|
| `MESA-CFADPT` | Mesa Electronics CFADPT-CS Compact Flash Adapter | "8-05" (August 2005), footer | <https://www.mesanet.com/pdf/diskcard/cfadptcsds.pdf>, linked as DATASHEET from <https://www.mesanet.com/diskcardinfo.html> | `S/dl-mesa-a/a.pdf` | `a6f4f4922b03e55c` | No numbers printed: cite PDF pages 1 and 2 |

## 1.3 The parts

**Verdict: pass.** Every position in design D1 has an in-production through-hole part with authorized stock on 2026-12-19. None is a stop. Five findings change the design's text, and task 1.5 should carry them: D3's support parts aren't the datasheet's minimum-parts circuit; the LM386 swings less, and so needs less input, than D3 assumes; the '245 and '125 rate their outputs at 6 mA, not 4 mA, and draw up to 2.9 mA more per input held at 2.4 V; the 2N4401 and 2N3904 are made only under the ex-Fairchild order codes; and the 2N4401's VBE is about 0.71 V, not 0.65 V. Checked 2026-12-19.

**Sources.**
- Tags follow `docs/vdp-uart-guide/README.md`. Each new key is proposed in "Datasheets" below. `TI-HCT245` and `TI-HCT14` are the guide's bundled sheets, not downloaded again. Both bundled copies carry a package addendum from autumn 2026, which gives their lifecycle.
- **Stock** comes from DigiKey's Canadian site (digikey.ca), which answered every request, and from findchips.com, which republishes Newark, Avnet, TME, RS and Rochester. findchips answered only through curl, and it sometimes returned empty pages (see "Sites that refused"). DigiKey's .com site, Mouser and Octopart were not tried: the power spike found that they refuse automated requests. No stock figure here is from DigiKey's .com site or Mouser.
- **Brokers** (Bristol, Vyrian, Win Source, Chip 1, Ameya, ComSIT and the like) aren't counted. Rochester is counted as an authorized aftermarket distributor.
- **Scripts.** Each is in `/private/tmp/claude-503/s/870766957060/scratchpad/spike-periph-parts/scripts/` and is run with `python3 -I`:
  - `fcrows.py` parses a saved findchips page into distributor rows.
  - `curve_col.py` reads a curve's height from a rendered figure, here LM386 Figure 6-3.

### The parts

| Position | Recommended MPN | Alternate | Qualifying figures | Lifecycle | Stock, 2026-12-19, and source |
|---|---|---|---|---|---|
| **Audio amplifier** (D3) | **TI LM386N-1/NOPB**, PDIP-8 | TI LM386N-3/NOPB, PDIP-8 | Operating supply 4–12 V, so it covers the rail's 4.821 V low point [TI-LM386 p. 5]. IQ 4 mA typ, 8 mA max at 6 V [TI-LM386 p. 5]. Input −0.4 to +0.4 V [TI-LM386 p. 4]. Gain 26 dB typ with pins 1 and 8 open [TI-LM386 p. 5] | Active, Production [TI-LM386 PDF p. 22, addendum of 9-Nov-2025]. TI: "ACTIVE", out of stock at TI [inference; web: ti.com, 2026-12-19]. DigiKey: Active, 26 weeks | **N-1:** DigiKey 4,723 (296-44414-5-ND, CAD 1.89) [inference; web: digikey.ca, 2026-12-19]; TME 1,543 [inference; web: findchips.com, 2026-12-19]. **N-3:** DigiKey 786 (CAD 1.89); TME 0 [inference; web: digikey.ca, findchips.com, 2026-12-19] |
| **Parallel data buffer** (D5) | **TI SN74HCT245N**, PDIP-20 | TI SN74HCT245NE4 (the same part, also Active) [TI-HCT245 PDF p. 15] | VCC 4.5–5.5 V [TI-HCT245 p. 4]; VOH ≥ 3.84 V at −6 mA and VOL ≤ 0.33 V at 6 mA, 4.5 V, −40 to 85 °C [TI-HCT245 p. 5] | Active, Production [TI-HCT245 PDF p. 15, addendum of 27-Oct-2026]. DigiKey: Active, 26 weeks | DigiKey 2,730 (296-1612-5-ND, CAD 1.62) [inference; web: digikey.ca, 2026-12-19]; Newark 319; TME 656 [inference; web: findchips.com, 2026-12-19] |
| **Parallel control buffer** (D5) | **TI SN74HCT125N**, PDIP-14 | TI SN74HCT125NE4 (Active) [TI-HCT125 PDF p. 11] | As the '245: VOH ≥ 3.84 V at −6 mA, VOL ≤ 0.33 V at 6 mA, −40 to 85 °C [TI-HCT125 p. 5] | Active, Production [TI-HCT125 PDF p. 11, addendum of 9-Nov-2025]. TI: "ACTIVE", out of stock at TI [inference; web: ti.com, 2026-12-19]. DigiKey: Active, 26 weeks | DigiKey 1,240 (296-8386-5-ND, CAD 1.48), plus 22,449 from Rochester through DigiKey's marketplace [inference; web: digikey.ca, 2026-12-19]; Rochester 22,449; TME 60; none at Newark [inference; web: findchips.com, 2026-12-19]. **Thinnest of the three:** buy early |
| **Status receiver, second '14** (D5) | **TI CD74HCT14E**, PDIP-14 | none needed (TI's only PDIP code for it) | Hysteresis ≥ 0.4 V at 4.5 and 5.5 V [TI-HCT14 p. 5], which design D5 already cites | Active, Production [TI-HCT14 PDF p. 15, addendum of 18-Sep-2026]. DigiKey: Active, 26 weeks | DigiKey 1,297 (296-2093-5-ND, CAD 1.41) [inference; web: digikey.ca, 2026-12-19]; Newark 2,069; TME 394; Rochester 43 [inference; web: findchips.com, 2026-12-19] |
| **Video transistor** (D4) | **onsemi 2N4401BU**, TO-92, bulk | onsemi **2N3904BU**, TO-92, bulk | D4 asks for fT ≥ 100 MHz and hFE ≥ 50 at about 25 mA. **2N4401:** fT ≥ 250 MHz at 20 mA, 10 V [ON-2N4401 p. 3]; hFE ≥ 80 at 10 mA and 100–300 at 150 mA, 1 V [ON-2N4401 p. 3]. **2N3904:** fT ≥ 300 MHz at 10 mA, 20 V; hFE ≥ 100 at 10 mA and ≥ 60 at 50 mA [ON-2N3904 p. 2] | **2N4401BU:** DigiKey "Active", 17 weeks [inference; web: digikey.ca, 2026-12-19]; Rochester "Status: Active", likewise for 2N4401TA, TF, TFR and TAR [inference; web: findchips.com, 2026-12-19]. **2N3904BU:** "Active" banner on its datasheet [ON-2N3904 p. 1]; DigiKey Active, 39 weeks | **2N4401BU:** DigiKey 148,777 (2N4401-ND, CAD 0.45) [inference; web: digikey.ca, 2026-12-19]; Avnet 27,415; TME 4,897; Rochester 295,271; Newark 0, but Newark has 2N4401TF 8,184 and 2N4401TFR 9,590 on tape [inference; web: findchips.com, 2026-12-19]. **2N3904BU:** DigiKey 251,838 (2N3904FS-ND, CAD 0.47); Newark 61,798; Avnet 1,795,678; TME 7,047 [inference; web: digikey.ca, findchips.com, 2026-12-19] |
| **Video clamp diodes** (D4), two | **Vishay 1N4148-TAP**, DO-35 axial, ammo | onsemi **1N4148**, DO-35, bulk | CD ≤ 4 pF at 0 V, 1 MHz; VF ≤ 1 V at 10 mA; IR ≤ 25 nA at 20 V [VS-1N4148 p. 2]. onsemi: the same three limits [ON-1N4148 p. 2] | Vishay: DigiKey "Active", 28 weeks [inference; web: digikey.ca, 2026-12-19]. onsemi: "Active" banner on its datasheet [ON-1N4148 p. 1]; DigiKey Active, 68 weeks | **Vishay 1N4148-TAP:** DigiKey 63,894 (1N4148-TAPCT-ND, CAD 0.39) [inference; web: digikey.ca, 2026-12-19]; Newark 9,443 and 66,309; Avnet 100,000; TME 36,981 [inference; web: findchips.com, 2026-12-19]. **onsemi 1N4148:** DigiKey 363,917 (1N4148FS-ND, CAD 0.15); Newark 56,433; Avnet 608,047 [inference; web: digikey.ca, findchips.com, 2026-12-19] |
| **Speaker** (D3, D8) | **Same Sky CMS-40558N-L152**: 8 Ω, wire leads, no connector | PUI Audio AS04008PR-WR-R: 8 Ω, 0.5 W, Ø40 mm, **solder pads**, so the owner solders on the lead | 0.5 W rated, 1.0 W maximum; 8 Ω nominal (6.8–9.2 Ω at 2 kHz); Ø40 × 5.5 mm; 152 mm leads [SS-CMS40558N pp. 1–2] | DigiKey "Active", 16 weeks [inference; web: digikey.ca, 2026-12-19]. PUI: DigiKey Active, 28 weeks | **CMS-40558N-L152:** DigiKey 8,441 (102-3851-ND, CAD 9.44) [inference; web: digikey.ca, 2026-12-19]. findchips returned no rows for it (see "Sites that refused"), so DigiKey is its only figure. **AS04008PR-WR-R:** DigiKey 2,525 (668-1115-ND, CAD 8.33) [inference; web: digikey.ca, 2026-12-19] |
| **Volume trimmer** (D3) | **Bourns 3386P-1-103LF**: 10 kΩ, 3/8 in square, single turn, top adjust | Bourns 3362P-1-103LF: 10 kΩ, 1/4 in square, single turn, top adjust | 10 kΩ ±10%; 0.5 W at 85 °C; cermet, sealed; 280° adjustment [BO-3386 PDF p. 1]. 3362: 0.5 W at 70 °C, 240° [BO-3362 PDF p. 1] | DigiKey "Active", 15 weeks, for both [inference; web: digikey.ca, 2026-12-19] | **3386P-1-103LF:** DigiKey 13,847 (3386P-103LF-ND, CAD 2.92) [inference; web: digikey.ca, 2026-12-19]; Newark 34,165 and 10,236; TME 754; RS 308 [inference; web: findchips.com, 2026-12-19]. **3362P-1-103LF:** DigiKey 31,384 (3362P-103LF-ND, CAD 2.23); Newark 15,292 and 8,689; TME 1,579 [inference; web: digikey.ca, findchips.com, 2026-12-19] |

**Order codes to avoid:**
- **The LM386N-4.** It needs a 5 V minimum supply [TI-LM386 pp. 4, 5], and the rail can fall to 4.821 V (`hw/power-and-reset.md`).
- **onsemi's ex-Motorola codes:**
  - 2N4401G, 2N4401RLRAG and 2N4401RLRPG are covered by the older sheet 2N4401/D. Rochester lists 2N4401RLRPG as "Status: Obsolete" [inference; web: findchips.com, 2026-12-19].
  - 2N3904G and 2N3904RLRAG are covered by 2N3903/D, which is stamped "Obsolete" on its first page (downloaded and not filed; see "Datasheets").
  - Order the ex-Fairchild codes: 2N4401BU or TA, and 2N3904BU or TA.
- **The CD74HCT14M and SN74HCT125D** are obsolete [TI-HCT14 PDF p. 15; TI-HCT125 PDF p. 11]. They are surface-mount and not wanted here anyway.

### Figures for later tasks

#### The LM386 (TI-LM386)

| Figure | Value | Tag |
|---|---|---|
| Supply range | LM386N-1 and -3: 4–12 V operating; 15 V absolute maximum. LM386N-4: 5–18 V; 22 V absolute maximum | [TI-LM386 pp. 4, 5] |
| Works at 5 V? | Yes, and at 4.821 V, for the N-1 and N-3. TI's layout examples are drawn for "power 5V" | [TI-LM386 pp. 5, 18] |
| Quiescent current | 4 mA typ, 8 mA max, at VS = 6 V, VIN = 0. TI gives no figure at 5 V | [TI-LM386 p. 5] |
| Quiescent current at 5 V, typical | about 3.7 mA, read from Fig. 6-1. The curve rises with VS, so the 8 mA maximum at 6 V also bounds 5 V | [TI-LM386 p. 6; inference] |
| Input voltage range | −0.4 to +0.4 V, both as an absolute maximum and as the recommended range | [TI-LM386 p. 4] |
| Input resistance | 50 kΩ typ. Each input is biased to ground through 50 kΩ | [TI-LM386 pp. 5, 11] |
| Input bias current | 250 nA typ at 6 V. An open input sits at about 12.5 mV. "All offset problems are eliminated if the input is capacitively coupled" | [TI-LM386 pp. 5, 11] |
| Gain, pins 1 and 8 open | 26 dB (×20) typ at 6 V, 1 kHz; set by the internal 1.35 kΩ. **Typical only: no minimum or maximum** | [TI-LM386 pp. 5, 10] |
| Bandwidth, pins open | 300 kHz typ at 6 V | [TI-LM386 p. 5] |
| THD | 0.2% typ at 6 V, 8 Ω, 125 mW, 1 kHz | [TI-LM386 p. 5] |
| PSRR | 50 dB typ at 6 V, 1 kHz, **CBYPASS = 10 µF** on pin 7, referred to the output. Fig. 6-2: about 10 dB with no bypass capacitor | [TI-LM386 pp. 5, 6] |
| Output power | LM386N-1: 250 mW min, 325 mW typ, at 6 V, 8 Ω, 10% THD. LM386N-3: 500 mW min at 9 V, 8 Ω | [TI-LM386 p. 5] |
| Output swing into 8 Ω, typical | about **3.05 V p-p at 4.85 V, 3.2 V p-p at 5 V and 4.0 V p-p at 6 V**, read from Fig. 6-3 with `curve_col.py`. Into 16 Ω: about 3.5 V p-p at 5 V. Into 4 Ω: about 2.5 V | [TI-LM386 p. 6; inference] |
| Speaker impedance | ≥ 4 Ω recommended; the part drives 4–32 Ω | [TI-LM386 pp. 4, 9] |
| Package | LM386N: 1.25 W dissipation maximum; RθJA 53.4 °C/W in PDIP; TA 0 to 70 °C | [TI-LM386 p. 4] |
| ESD | ±1000 V HBM and CDM | [TI-LM386 p. 4] |
| Pins | 1 gain, 2 −input, 3 +input, 4 GND, 5 VOUT, 6 VS, 7 bypass, 8 gain | [TI-LM386 p. 3] |

**The minimum-parts gain-20 circuit,** Figure 9-1 [TI-LM386 p. 10]:
- **Input:** a 10 kΩ potentiometer from VIN to ground, its wiper to pin 3 (+input). Pin 2 (−input) goes to ground.
- **Gain:** pins 1 and 8 open, so the gain is 20.
- **Output:** pin 5 → **250 µF** (+ toward pin 5) → speaker → ground.
- **Zobel:** **0.05 µF in series with 10 Ω** from pin 5 to ground.
- **Pin 7 (bypass): nothing.** **Pin 6: no capacitor drawn.**
- The same 250 µF and 10 Ω + 0.05 µF appear in TI's layout examples [TI-LM386 pp. 18–19] and in Figs. 9-3, 9-5 and 9-9 [TI-LM386 pp. 12, 13, 15].

**Where the support parts D3 lists come from:**
- **The pin 7 bypass, 10 µF.** It is not in Figure 9-1. It appears in the AM radio circuit, Figure 9-13 [TI-LM386 p. 17], and in the PSRR test condition and curve [TI-LM386 pp. 5, 6]. So D3's "follow its datasheet's minimum-parts gain-20 circuit" should cite p. 17 and p. 5 for the bypass, not the minimum-parts circuit.
- **Supply decoupling.** TI asks only for "a capacitor to GND close to the LM386 power supply pin", with no value [TI-LM386 p. 17]. Figure 9-13 draws 0.05 µF at VS [TI-LM386 p. 17]. **D3's 100 µF and 0.1 µF are the design's own** [decided: design], not the datasheet's.
- **The output capacitor.** Every amplifier circuit uses 250 µF [TI-LM386 pp. 10, 12, 13, 15, 17]; only the two oscillators use 50 µF [TI-LM386 pp. 14, 16]. With 8 Ω, 250 µF puts the low-frequency corner at about 80 Hz, and 220 µF at about 90 Hz [inference], both well below the speaker's 400–600 Hz resonance [SS-CMS40558N p. 1]. D3's 220–470 µF is fine.
- **The Zobel network,** 10 Ω + 0.05 µF [TI-LM386 p. 10]. A 47 nF part is the nearest E12 value [inference]. TI doesn't say that it keeps the amplifier stable with no speaker. D8's "the Zobel network keeps it stable with no speaker" stays `[inference]`.

**What the swing means for D3 and D12** [inference, from TI-LM386 pp. 5, 6]:
- **The output.** At 4.85–5.15 V the output swings about ±1.5–1.7 V into 8 Ω, not D3's "about ±2 V". The peak speaker current is then about 0.19–0.21 A, and a full-volume square wave averages about 0.1 A from the rail, plus IQ. **D12's 250 mA row is a safe bound.**
- **The input.** At gain 20, full swing needs only about **0.16 V p-p** at pin 3. D3's target of about 0.4 V p-p at the trimmer's top would overdrive the amplifier about 2.5 times:
  - That is harmless for the beep, which is a square wave already.
  - A 1 V p-p AUDIO_IN would clip with the trimmer above about 40%.
  - Task 3.1 may want a target of about 0.16 V p-p, or a note that the top of the trimmer's travel clips.
- **The speaker's power.** The clipped square wave puts about 0.29–0.35 W into 8 Ω, within the speaker's 0.5 W rating [SS-CMS40558N p. 1].

#### The HCT parts (TI-HCT245, TI-HCT125, TI-HCT14)

All three run from VCC 4.5–5.5 V, which covers the rail's 4.821–5.15 V [TI-HCT245 p. 4; TI-HCT125 p. 4; TI-HCT14 p. 4].

| Figure | SN74HCT245 [TI-HCT245 p. 5] | SN74HCT125 [TI-HCT125 p. 5] | CD74HCT14 [TI-HCT14 p. 5] |
|---|---|---|---|
| ICC static, max, 25 °C | 8 µA at 5.5 V | 8 µA at 5.5 V | 2 µA at 5.5 V |
| ICC static, max, −40 to 85 °C | 80 µA | 80 µA | 20 µA (40 µA at −55 to 125 °C) |
| ΔICC per input at a TTL level, max | 2.4 mA at 25 °C, **2.9 mA** at −40 to 85 °C, with one input at **0.5 V or 2.4 V**, VCC 5.5 V. Typ 1.4 mA | the same: 2.4 mA, **2.9 mA**, typ 1.4 mA, at 0.5 V or 2.4 V | 360 µA at 25 °C, **450 µA** at −40 to 85 °C, with the input at VCC − 2.1 V. At VI = 2.4 V, VCC = 5.5 V: **1.8 mA**, TI's "theoretical worst case" |
| VOH at 4.5 V, −20 µA | ≥ 4.4 V (all temperatures) | ≥ 4.4 V | ≥ 4.4 V |
| VOH at 4.5 V, under load | **−6 mA:** ≥ 3.98 V at 25 °C, **≥ 3.84 V** at −40 to 85 °C | **−6 mA:** ≥ 3.98 V, **≥ 3.84 V** | **−4 mA:** ≥ 3.98 V at 25 °C, **≥ 3.84 V** at −40 to 85 °C |
| VOL at 4.5 V, 20 µA | ≤ 0.1 V | ≤ 0.1 V (printed at VCC = 5.5 V; see below) | ≤ 0.1 V |
| VOL at 4.5 V, under load | **6 mA:** ≤ 0.26 V at 25 °C, **≤ 0.33 V** at −40 to 85 °C | **6 mA:** ≤ 0.26 V, **≤ 0.33 V** (printed at 5.5 V) | **4 mA:** ≤ 0.26 V at 25 °C, **≤ 0.33 V** at −40 to 85 °C |
| VIH / VIL, VCC 4.5–5.5 V | 2.0 V min / 0.8 V max [TI-HCT245 p. 4] | 2.0 V / 0.8 V [TI-HCT125 p. 4] | 2.0 V / 0.8 V [TI-HCT14 p. 4]. Thresholds at 4.5 V: VT+ 1.2–1.9 V, VT− 0.5–1.2 V |
| Hysteresis | — | — | **ΔVT ≥ 0.4 V**, ≤ 1.4 V at 4.5 V; ≥ 0.4, ≤ 1.5 V at 5.5 V |
| Input leakage, II | DIR and /OE: ±100 nA at 25 °C, ±1 µA at −40 to 85 °C | ±100 nA at 25 °C, ±1 µA at −40 to 85 °C | ±0.1 µA at 25 °C, ±1 µA at −40 to 85 °C |
| Leakage of a port pin used as an input, IOZ | A or B: ±0.5 µA at 25 °C, ±5 µA at −40 to 85 °C | Y, disabled: ±0.5 µA, ±5 µA | — |
| Output current, absolute maximum | 35 mA per output, 70 mA per package [TI-HCT245 p. 10] | ±35 mA per output; ±70 mA through VCC or GND [TI-HCT125 p. 4] | — |

**What the figures mean for the design:**
- **Drive, for design D5's "4–6 mA [inference]".** The '245 and '125 are rated at 6 mA and the '14 at 4 mA. Each holds VOH ≥ 3.84 V and VOL ≤ 0.33 V over −40 to 85 °C at 4.5 V. At 4 mA the '245 and '125 do at least as well as at 6 mA [inference]. So D5 can cite "6 mA at TTL-safe levels" for the '245 and '125 [TI-HCT245 p. 5; TI-HCT125 p. 5].
- **The '125's VOL row is printed at VCC = 5.5 V** in revision G [TI-HCT125 p. 5]. Its figures are identical to the '245's, which are printed at 4.5 V [TI-HCT245 p. 5]. This is likely a table error in the '125 sheet [inference]. Cite the 4.5 V figure from the '245, or note the discrepancy.
- **ΔICC, for task 3.4's budget** [inference]:
  - The '245 and '125 draw up to 2.9 mA more for each input held at 2.4 V. That is the VIA's guaranteed VOH [WDC-VIA p. 38], and a TTL-output printer's high level is similar.
  - The '245's B side faces PA0–PA7, which have no pull-ups. Driving the cable, it could draw 8 × 2.9 ≈ 23 mA in the worst case. Reading the cable, the A side faces the printer, with the same bound.
  - The '125's inputs and DIR have 2.2 kΩ pull-ups, so they sit near VCC when high.
  - The '14's five inputs add at most 5 × 1.8 = 9 mA at 2.4 V [TI-HCT14 p. 5].
  - So the parallel port's worst case could approach twice D5's "about 30 mA". The figure is a bound: CMOS outputs lightly loaded sit near the rail.

#### The video transistor (ON-2N4401; alternate ON-2N3904)

| Figure | 2N4401BU [ON-2N4401] | 2N3904BU [ON-2N3904] |
|---|---|---|
| fT, minimum | **250 MHz** at IC = 20 mA, VCE = 10 V, f = 100 MHz [p. 3] | **300 MHz** at IC = 10 mA, VCE = 20 V, f = 100 MHz [p. 2] |
| hFE at 10 mA, VCE = 1 V | ≥ 80 [p. 3] | 100–300 [p. 2] |
| hFE at 50 mA | not specified | ≥ 60 at VCE = 1 V [p. 2] |
| hFE at 150 mA, VCE = 1 V | 100–300 [p. 3] | not specified. At 100 mA: ≥ 30 [p. 2] |
| hFE at about 25 mA, typical | about 200 at 25 °C and about 115 at −40 °C, VCE = 5 V, Fig. 3; nearly flat from 10 to 30 mA [p. 4] | about 215 at 25 °C and about 140 at −40 °C, VCE = 5 V, Fig. 1 [p. 3] |
| hFE at about 25 mA, the bound | ≥ 80, taking the 10 mA minimum along the flat typical curve [p. 3, p. 4; inference]. **D4's ≥ 50 is met** | ≥ 60, since the minimum is 100 at 10 mA and 60 at 50 mA, and the typical curve falls monotonically between them [p. 2, p. 3; inference]. **D4's ≥ 50 is met** |
| VBE(sat) | 0.75–0.95 V at 150 mA / 15 mA; ≤ 1.20 V at 500 mA / 50 mA [p. 3] | 0.65–0.85 V at 10 mA / 1 mA; ≤ 0.95 V at 50 mA / 5 mA [p. 2] |
| VBE(on), typical, 25 °C, VCE = 5 V | **about 0.70 V at 10 mA and 0.72 V at 25 mA**; about 0.82 V at −40 °C, Fig. 6 [p. 4] | about 0.72 V at 10 mA and 0.75 V at 25 mA, Fig. 4 [p. 3] |
| VCE(sat), maximum | 0.40 V at 150 mA / 15 mA [p. 3] | 0.2 V at 10 mA / 1 mA; 0.3 V at 50 mA / 5 mA [p. 2] |
| Capacitances | Ccb ≤ 6.5 pF; Ceb ≤ 30 pF [p. 3] | Cobo ≤ 4.0 pF; Cibo ≤ 8.0 pF [p. 2] |
| Absolute maxima | VCEO 40 V; IC 600 mA; PD 625 mW at 25 °C [p. 2] | VCEO 40 V; **IC 200 mA**; PD 625 mW [p. 1] |
| Pinout, TO-92 | E, B, C (Fig. 1) [p. 1] | 1 emitter, 2 base, 3 collector [p. 1] |

**What it means for D4** [inference]:
- **The base-emitter drop.** D4 subtracts 0.65 V across the junction. At the stage's 9–23 mA the 2N4401's typical drop is about 0.70–0.72 V at 25 °C [ON-2N4401 p. 4]. Through 75 / (33 + 75), the monitor's levels fall by about 0.04 V: sync tip about 0.69 V, black about 0.97 V, white about 1.65 V. The 0.97 V from sync tip to white is unchanged.
- **Dissipation.** About 2.6 V × 22 mA ≈ 60 mW at peak white, against 625 mW.
- **The alternate.** The 2N3904's 200 mA limit is far above the 43 mA bound. Its slightly higher VBE, about 0.75 V at 25 mA [ON-2N3904 p. 3], lowers the levels by about 0.02 V more.

#### The clamp diodes (VS-1N4148; alternate ON-1N4148)

| Figure | Vishay 1N4148 [VS-1N4148] | onsemi 1N4148 [ON-1N4148] |
|---|---|---|
| Capacitance at 0 V | CD ≤ **4 pF**, VR = 0 V, f = 1 MHz [p. 2] | CT ≤ **4.0 pF**, VR = 0, f = 1 MHz [p. 2] |
| VF at 1 mA, typical | about 0.6–0.65 V at 25 °C, Figs. 1 and 2 [p. 2] | about 0.62 V at 25 °C, Fig. 4 [p. 3] |
| VF at 10 mA | ≤ **1 V** [p. 2]; about 0.75 V typ, Fig. 1 [p. 2] | ≤ **1.0 V** [p. 2]; about 0.73 V typ, Figs. 4 and 5 [p. 3] |
| Peak surge current | IFSM **2 A at tp = 1 µs**; IFRM 500 mA; IF 300 mA [p. 1] | IFSM **4.0 A at 1.0 µs**, **1.0 A at 1.0 s**; If 400 mA; IF 300 mA [p. 2] |
| Reverse leakage | ≤ **25 nA** at 20 V; ≤ 50 µA at 20 V, Tj = 150 °C; ≤ 5 µA at 75 V [p. 2]. About 10 nA typ at 25 °C, Fig. 3 [p. 2] | ≤ **0.025 µA** at 20 V; ≤ 50 µA at 20 V, 150 °C; ≤ 5.0 µA at 75 V [p. 2] |
| Reverse voltage | VRRM 100 V; VR 75 V [p. 1] | VRRM 100 V; VR ≥ 75 V at 5 µA [p. 2] |
| Reverse recovery | ≤ 4 ns (10 mA, 6 V, 100 Ω) [p. 2] | ≤ 4.0 ns [p. 2] |
| Package | DO-35; 25.4 mm minimum leads; cathode band black [pp. 1, 3] | DO-35 (DO-204AH); black cathode band [p. 1] |

**What it means for D4** [inference]:
- **Never conducting.** In use both diodes are reverse-biased: the +5 V diode by 3.3–4.3 V, and the ground diode by the signal's 0.7–1.7 V.
- **Capacitance.** At most 4 pF each at 0 V, less when reverse-biased, so the pair adds at most 8 pF beside the 470 pF.
- **Leakage.** At most 25 nA each at 20 V, which is negligible into 108 Ω.
- **Surge.** Neither datasheet rates ESD or an IEC 61000-4-2 pulse; IFSM is given only for 1 µs and longer [VS-1N4148 p. 1; ON-1N4148 p. 2]. D4's claim that the clamps take static on the centre pin is therefore not covered by the datasheets. Task 1.5 may want to say so, or accept it as common practice.

#### The speaker (SS-CMS40558N; alternate PUI-AS04008PR)

| Figure | Same Sky CMS-40558N-L152 [SS-CMS40558N] | PUI AS04008PR-WR-R [PUI-AS04008PR] |
|---|---|---|
| Size | Ø40 ± 0.4 × 5.5 ± 0.3 mm. The back is Ø15.9 mm, 4.0 mm deep. The front ring is Ø38.7 mm [pp. 1, 2] | Ø40 ± 0.2 × 6.5 mm [p. 1] |
| Power | 0.5 W rated; **1.0 W maximum** (IEC 60268-5: 60 s on, 120 s off, 10 cycles) [p. 1] | 0.5 W rated; 0.8 W maximum [p. 1] |
| Impedance | 8 Ω typ; 6.8–9.2 Ω at 2.0 kHz, 1 V [p. 1] | 8 Ω ±15% [p. 1] |
| SPL | 87 / **90** / 93 dB at 0.1 W, 0.1 m, averaged at 0.8–1.5 kHz [p. 1] | 94 ± 3 dBA at **0.5 W**, 0.1 m [p. 1]. Not on the same basis as Same Sky's figure |
| Resonance and response | Fo 400 / 500 / 600 Hz; Fo to 6 kHz at −10 dB [p. 1] | 700 Hz ±20%; 700–4,800 Hz [p. 1] |
| Termination | **Wire leads, no connector,** 152 ± 5 mm, UL 1007, 28 AWG; red +, black − [p. 2]. The A and B suffixes add a Molex 51021-0200 or JST SHR-02V-S-B housing [p. 1] | **Solder pads** on the frame (drawing) [p. 1]. No leads |
| Mounting | No holes or flange: a round, frameless speaker [p. 2]. The case must clamp or glue it [inference] | Round metal frame with a front ring, no holes [p. 1] |
| Other | Nd-Fe-B magnet; PET cone; 10.3 g; −30 to 70 °C [p. 1] | Treated-paper cone; 9 g; −20 to 60 °C [p. 1] |

- **Why the Same Sky part:** it is the only one found with wire leads and no connector, it is in the 28–57 mm range, and it is rated 0.5 W with a 1 W maximum. Its leads reach the front-panel header's pins 7 and 8 through a crimped 2.54 mm housing, or through a splice into the panel cable [inference].
- **The beep's band:** a typical beep of 0.5–2 kHz lies within its 500 Hz–6 kHz response [SS-CMS40558N p. 1; inference].
- **For the enclosure change:** the size and the missing mounting holes. D3's open question about the speaker's size and mounting stays with that change.

#### The volume trimmer (BO-3386; alternate BO-3362)

| Figure | Bourns 3386P-1-103LF [BO-3386] | Bourns 3362P-1-103LF [BO-3362] |
|---|---|---|
| Resistance | 10 kΩ (code 103), ±10% standard [PDF pp. 1, 3] | 10 kΩ, ±10% [PDF pp. 1, 2] |
| Power rating | **0.5 W at 85 °C**, falling to 0 W at 125 °C; 300 V maximum [PDF p. 1] | **0.50 W at 70 °C**, 0 W at 125 °C; 300 V maximum [PDF p. 1] |
| Element and type | Cermet, single turn, sealed; "P" is a top-adjust style [PDF pp. 1, 2] | Cermet, single turn, sealed; 3362P is top adjust [PDF p. 1] |
| Adjustment | 280° nominal electrical; 310° mechanical; 5.0 oz-in maximum torque [PDF p. 1] | 240° nominal [PDF p. 1] |
| Rotational life | 200 cycles [PDF p. 1] | 200 cycles [PDF p. 1] |
| Contact resistance variation | 2% or 3 Ω, whichever is greater [PDF p. 1] | — (not read) |
| Temperature coefficient | ±100 ppm/°C [PDF p. 1] | ±100 ppm/°C [PDF p. 1] |
| Taper | **Not stated** in either sheet, and DigiKey lists none. A trimmer's resistive track is linear [inference] | the same |

**Is it suitable for audio volume?** Yes, as a set-and-left control [inference]:
- **Power.** It dissipates microwatts: about 0.15 V rms across 10 kΩ is about 2 µW, against 0.5 W.
- **Wear.** 200 cycles of rotational life is ample for a control that is set once.
- **No crackle.** D3 AC-couples the node, so no DC crosses the wiper.
- **Taper.** A linear track makes the low end coarse. That matters only for a knob the user turns often.
- **Which.** The 3386P is larger and easier to set with a screwdriver, and Bourns offers a finger knob for the F, P and X styles [BO-3386 PDF pp. 1, 2]. The 3362P is smaller and cheaper.

### Datasheets for 1.3

Each was retrieved on 2026-12-19 into its own new directory under `/private/tmp/claude-503/s/870766957060/scratchpad/spike-periph-parts/`, written `S/` below. Task 2.1 files each one under `parts/` and gives it an entry in `parts/sources.md`.

| Proposed key | Title | Revision | URL | Scratchpad copy | SHA-256 (first 16) | Printed page = PDF page? |
|---|---|---|---|---|---|---|
| `TI-LM386` | LM386 Low Voltage Audio Power Amplifier | SNAS545D, revised August 2023; package addendum dated 9-Nov-2025 | <https://www.ti.com/lit/ds/symlink/lm386.pdf> | `S/dl-lm386/lm386.pdf` | `69fc35afb00c6e25` | Yes for pp. 1–21. The addendum is PDF pp. 22–23 ("Addendum-Page 1–2"); PDF pp. 24–34 are packaging and drawings, unnumbered |
| `TI-HCT125` | SNx4HCT125 Quadruple Bus Buffer Gates With 3-State Outputs | SCLS069G, revised October 2022; addendum dated 9-Nov-2025 | <https://www.ti.com/lit/ds/symlink/sn74hct125.pdf> | `S/dl-sn74hct125/sn74hct125.pdf` | `7f06363847317c8a` | Yes for pp. 1–10. The addendum is PDF pp. 11–12; PDF pp. 13–20 are unnumbered |
| `TI-HCT245` (existing key, not downloaded) | SN74HCT245 Octal Bus Transceivers With 3-State Outputs | SCLS020H, December 2022; addendum dated 27-Oct-2026 | <https://www.ti.com/lit/ds/symlink/sn74hct245.pdf> | the guide's `datasheets/ti/SN74HCT245/sn74hct245.pdf` (read only) | `7b48b14b34db864e` | Yes for pp. 1–13. The addendum is PDF pp. 14–17 ("Addendum-Page 1–4"); SN74HCT245N is on PDF p. 15 |
| `TI-HCT14` (existing key, not downloaded) | CD74HCT14 Hex Inverters with Schmitt-Trigger Inputs | SCHS402, June 2021; addendum dated 18-Sep-2026 | <https://www.ti.com/lit/ds/symlink/cd74hct14.pdf> | the guide's `datasheets/ti/CD74HCT14/cd74hct14.pdf` (read only) | `2cbdbe5bea193f37` | Yes for pp. 1–14. The addendum is PDF pp. 15–16; CD74HCT14E is on PDF p. 15 |
| `ON-2N4401` | 2N4401 / MMBT4401 NPN General-Purpose Amplifier (onsemi, ex-Fairchild; lists 2N4401BU, TF, TFR, TA, TAR) | MMBT4401/D, Rev. 2, September 2017 | <https://www.onsemi.com/pdf/datasheet/mmbt4401-d.pdf> | `S/dl-mmbt4401/mmbt4401-d.pdf` | `ddc7330f6f3a7602` | **No.** PDF p. 1 is onsemi's "ON Semiconductor is now onsemi" cover. Printed p. N is PDF p. N + 1; printed p. 1 (unnumbered) is PDF p. 2. PDF p. 10 is a notice |
| `ON-2N3904` | 2N3904 NPN General-Purpose Amplifier (onsemi; lists 2N3904BU, TA, TAR, TF) | 2N3904/D, Rev. 3, October 2024; banner "Active" | <https://www.onsemi.com/pdf/datasheet/2n3904-d.pdf> | `S/dl-2n3904fs/2n3904-d.pdf` | `3f724a5c842f4108` | Yes for pp. 1–6; the later pages are package drawings |
| `VS-1N4148` | Vishay 1N4148 Small Signal Fast Switching Diodes | document 81857, Rev. 1.6, 07-Nov-2024 | <https://www.vishay.com/docs/81857/1n4148.pdf> | `S/dl-vs1n4148/1n4148.pdf` | `aefe85400a427ed8` | Yes |
| `ON-1N4148` | onsemi Small Signal Diode, 1N91x, 1N4x48, FDLL914, FDLL4x48 | 1N914/D, Rev. 6, September 2024; banner "Active" | <https://www.onsemi.com/pdf/datasheet/1n914-d.pdf> | `S/dl-on1n4148/1n914-d.pdf` | `3b863e1f84a886d0` | Yes for pp. 1–4; the later pages are package drawings and a notice |
| `SS-CMS40558N` | Same Sky CMS-40558N-L152 speaker | rev. 1.05, 02/26/2025 | <https://www.sameskydevices.com/product/resource/cms-40558n-l152.pdf> | `S/dl-ss-cms40558n/cms-40558n-l152.pdf` | `4b029d3b82474785` | Yes ("page N of 5") |
| `PUI-AS04008PR` | PUI Audio AS04008PR-WR-R speaker (alternate) | revision C, 9/26/2013; a one-sheet drawing | <https://puiaudio.com/file/specs-AS04008PR-WR-R.pdf> | `S/dl-pui-as04008pr/specs-AS04008PR-WR-R.pdf` | `5c935950dfe04539` | One sheet, "1/1" |
| `BO-3386` | Bourns 3386 3/8" Square Trimpot Trimming Potentiometer | REV. 12/26 | <https://www.bourns.com/docs/Product-Datasheets/3386.pdf> | `S/dl-bo-3386/3386.pdf` | `e13365740fd09dc3` | No numbers printed: cite PDF pages (4) |
| `BO-3362` | Bourns 3362 1/4" Square Trimpot Trimming Potentiometer (alternate) | REV. 03/25 | <https://www.bourns.com/docs/Product-Datasheets/3362.pdf> | `S/dl-bo-3362/3362.pdf` | `6f357bcbeddd27c6` | No numbers printed: cite PDF pages (3) |

**Downloaded and not proposed for filing:**
- **onsemi 2N4401/D,** Rev. 4, February 2010 (`S/dl-2n4401/2n4401-d.pdf`, `7280c3fcc01ad789`), from <https://www.onsemi.com/pdf/datasheet/2n4401-d.pdf>. It is the ex-Motorola sheet, and its order codes (2N4401G, RLRAG, RLRPG) are going or gone. Its figures match ON-2N4401's: fT ≥ 250 MHz at 20 mA, and hFE ≥ 80 at 10 mA [p. 2 of that sheet].
- **onsemi 2N3903/D,** Rev. 9, August 2021 (`S/dl-2n3904/2n3903-d.pdf`, `b7719468b473515b`), from <https://www.onsemi.com/pdf/datasheet/2n3903-d.pdf>. It is stamped "Obsolete" on p. 1.

### Sites that refused (1.3)

- **findchips.com through WebFetch** returned "No results were found" for 2N4401 and for 2N4401BU. The same searches through curl returned 138 and 19 rows.
- **findchips.com through curl** sometimes returned an empty results page of about 66 KB with no rows:
  - **LM386N-1:** three tries. The broader search "LM386" gave the LM386N rows.
  - **2N3904BU:** two tries. "2N3904" gave its rows.
  - **CMS-40558N-L152:** two tries, and "CMS-40558N" once, so the speaker's only stock figure is DigiKey's.
- **ti.com answered, but shows no counts.** Its inventory reads "Out of stock" for LM386N-1/NOPB and SN74HCT125N, with counts behind a login, though both are "ACTIVE".
- **Not tried:** DigiKey's .com site, Mouser and Octopart, which refused the power spike. digikey.ca, onsemi.com, vishay.com, sameskydevices.com, puiaudio.com and bourns.com's datasheet folder all answered.

## 1.4 The sources

**Verdicts.** Checked 2026-12-19. Each fact the design marks `[inference until task 1.4]`, and each pin in the `parallel-port` spec's pinout, now has a source and a page. Task 2.1 files the documents under the proposed keys in "Datasheets" below.

| Fact | Source | Page | Found | Against the design |
|---|---|---|---|---|
| The PC's DB-25 pinout | IBM, *Options and Adapters* vol. 2, "Printer Adapter" | `IBM-PA` p. 7 | All 17 rows as the spec has them | **Matches.** Four notes below: IBM's AT card names pin 11 "-BUSY"; IBM's card holds -INIT low through a reset; IBM's drivers sink more than HCT; IBM gives two different /ACK interrupt edges |
| The host's DD7 pull-down | T13/1410D (ATA/ATAPI-6) rev 3a, Table 5, note 3 | `T13-ATA6` p. 13 | **10 kΩ pull-down at the host, and no pull-up** | **Matches** design D13's 10 kΩ |
| The host's series resistors | the same draft, Table 6 | `T13-ATA6` p. 15 | **33 Ω** on DD15–DD0, DA2–DA0, CS0-/CS1-, RESET-; **22 Ω** on DIOR-, DIOW-, DMACK-; **82 Ω** on DMARQ, INTRQ, IORDY. "Typical", and required only for Ultra DMA | **Close, not identical.** The design has 33 Ω on the strobes, not 22 Ω, and no series resistor on IORDY or INTRQ |
| CSEL at the host | the same draft, 5.2.13 | `T13-ATA6` p. 20 | "CSEL shall be grounded by the host." | **Matches** |
| The floppy power pinout | Intel, ATX12V Power Supply Design Guide 2.2, 4.5.5 | `IN-ATX12V` p. 39 | 1 +5 V, 2 COM, 3 COM, 4 +12 V; AMP 171822-4 | **Matches** |
| Its pitch | TE drawings C-171826 (header) and C-171822 (housing) | `TE-171826` p. 1; `TE-171822` p. 1 | **2.5 mm** | **Matches.** TE's own web page for 171826-4 says 5 mm, which its drawing contradicts |
| Ribbon capacitance | 3M 3365 series, TS-0080-15 | `3M-3365` p. 1 | **47.5 pF/m** (14.47 pF/ft), ground-signal-ground; **no frequency stated** | **Matches** the design's "about 50 pF/m": 7.1 pF for 15 cm |
| The UPDI programmer's pinout | Microchip user's guides: MPLAB Snap, PICkit 4, PICkit 5 | `MC-SNAP` p. 38; `MC-PK4` p. 14; `MC-PK5` p. 14 | **Pin 2 VTG, 3 GND, 4 UPDI data** on all three. Pin 1 is used only for a high-voltage UPDI pulse | The 1 × 3 header's order is VTG, GND, UPDI, meeting the tool's pins 2–4 |

**Method.**
- **Downloads.** Each file was downloaded into its own new directory under `S/spike-periph-src/`, where `S/` is `/private/tmp/claude-503/s/870766957060/scratchpad/`. The two TE drawings came through WebFetch, because TE refused `curl`; each was then copied into its own new directory. Failed downloads were deleted.
- **Reading.** Text was read with `pdftotext`. Tables in scans, and any table whose meaning depends on an overbar, were rendered with `pdftoppm` and read as images. The crop script is `S/spike-periph-src/scripts/crop.py`, run with `python3 -I`.
- **Pages.** Every page cited below is the printed page, opened on the file. Each document's printed-to-PDF mapping was checked on at least two pages.

### The PC's DB-25 printer-port pinout

**The source.** IBM's *Technical Reference, Options and Adapters, Volume 2*, Revised Edition (April 1984), "Printer Adapter" module. Its "Connector Specifications" figure, "At Standard TTL Levels", read as an image [IBM-PA p. 7]:

| Signal name | Adapter pin number | Arrow in IBM's figure |
|---|---|---|
| − Strobe | 1 | adapter → printer |
| + Data Bit 0 … + Data Bit 7 | 2 … 9 | adapter → printer |
| − Acknowledge | 10 | printer → adapter |
| + Busy | 11 | printer → adapter |
| + P.End (out of paper) | 12 | printer → adapter |
| + Select | 13 | printer → adapter |
| − Auto Feed | 14 | adapter → printer |
| − Error | 15 | printer → adapter |
| − Initialize Printer | 16 | adapter → printer |
| − Select Input | 17 | adapter → printer |
| Ground | 18-25 | |

- **Every pin in the spec matches**, by name, polarity and direction: 1 /STROBE, 2–9 D0–D7, 10 /ACK, 11 BUSY, 12 PE, 13 SELECT, 14 /AUTOFD, 15 /ERROR, 16 /INIT, 17 /SELECTIN, 18–25 ground [IBM-PA p. 7]. The adapter's connector is a "25-pin, D-shell connector" [IBM-PA p. 1].
- **IBM's AT Serial/Parallel Adapter** gives the same pins and names, written -Strobe, Data Bit 0–7, -ACK, -BUSY, PE, SLCT, -AUTO FEED XT, -ERROR, -INIT, -SLCT IN, Ground 18-25 [IBM-ATSP p. 24]. Its one difference is pin 11's name (note 1 below).
- **The printer side agrees on BUSY's sense.** IBM's Graphics Printer: "BUSY … A 'high' signal indicates that the printer cannot receive data" [IBM-GP p. 29]. Its pin numbers are those of the printer's 36-pin connector, not the DB-25.

**Which signals the IBM registers invert.**
- **The control port (hex 37A),** read as an image: bit 0 is pin 1, bit 1 pin 14, bit 2 pin 16, and bit 3 pin 17, with overbars on bits 0, 1 and 3 [IBM-PA p. 3]. "The four least significant bits present their outputs, or inverted versions of their outputs, to the respective pins" [IBM-PA pp. 3–4]. The AT card spells out the sense of each bit [IBM-ATSP p. 22]:
  - Bit 0, "+STROBE": "A 0.5-microsecond minimum, high, active pulse clocks data into the printer. Valid data must be present for a minimum of 0.5 microsecond before and after the strobe pulse."
  - Bit 1, "+AUTO FD XT": "A logical 1 causes the printer to line-feed after a line is printed."
  - Bit 2, "-INIT": "A logical 0 starts the printer (50-microsecond pulse, minimum)."
  - Bit 3, "+SLCT IN": "A logical 1 in this bit position selects the printer."
  - Bit 4, "+IRQ Enable": "A logical 1 in this position allows an interrupt to occur when '-ACK' changes from active to inactive."

  So /STROBE, /AUTOFD and /SELECTIN are inverted, and /INIT is not.
- **The status port (hex 379):** bit 7 is pin 11, bit 6 pin 10, bit 5 pin 12, bit 4 pin 13, and bit 3 pin 15. Bits 2–0 are unused [IBM-PA p. 4]. The PC card's table has **no overbar on bit 7** [IBM-PA p. 4]. The same is true of the same table in the volume's "Monochrome Adapter" module (its p. 14, PDF p. 23). Both were checked at 300 dpi. The AT card defines the bits [IBM-ATSP pp. 22–23]:
  - Bit 7, "-BUSY": "When this signal is active, the printer is busy and cannot accept data."
  - Bit 6, "-ACK": "A 0 means the printer has received the character."
  - Bit 5, "+PE": "A logical 1 means the printer has detected the end of paper."
  - Bit 4, "+SLCT": "A logical 1 means the printer is selected."
  - Bit 3, "-Error": "A logical 0 means the printer has encountered an error condition."

  With BUSY high when busy at the pin [IBM-PA p. 7; IBM-GP p. 29], bit 7 reads 0 when the printer is busy. So BUSY is the one inverted status bit, and bits 6–3 read their pins' levels [inference]. The adapter's logic diagram [IBM-PA p. 9 and the foldout] would settle it; the scan is too poor to read. PC816 doesn't depend on it: its own inversions are in design D5.

**The adapter's drivers and pull-ups.**
- **The data pins:** "Each of these pins is capable of sourcing 2.6 mA and sinking 24 mA. It is essential that the external device does not try to pull these lines to ground." [IBM-PA p. 3]
- **The control pins:** "These pins are driven by open-collector drivers pulled to +5 Vdc through 4.7 kΩ resistors. They can each sink approximately 7 mA and maintain 0.8 volts down-level." [IBM-PA p. 4]
- **The AT card's table** gives the same 24 mA sink and −2.6 mA source, with VOH 2.4 V min and VOL 0.5 V max [IBM-ATSP p. 25].
- **The status inputs:** neither card's text gives pull-ups on them.

**Differences to note (none changes the pinout):**
1. **Pin 11's name.** The PC Printer Adapter says "+ Busy" [IBM-PA p. 7]. The AT Serial/Parallel Adapter's figure says "-BUSY" [IBM-ATSP p. 24], though its register text implies a high-active pin. The printer drives BUSY high when busy [IBM-GP p. 29]. The spec's "BUSY", active high, follows the PC card and the printer.
2. **IBM resets the printer with the computer.** "A reset from the power-on circuit is also ORed with a program output point, allowing a device to receive a 'power-on reset' when the system unit's microprocessor is reset" [IBM-PA p. 1]. The reset-state table gives pin 16 "Por=0", and pins 1, 14 and 17 "Por=1": "These pins assume the states shown after a reset" [IBM-PA p. 5]. So IBM's card holds /INIT low through a reset [inference]. PC816's spec deliberately holds /INIT high ("the control lines start inactive"). That is a choice, not an error; firmware can pulse /INIT itself.
3. **Drive.** IBM's data pins sink 24 mA, and its control pins sink about 7 mA [IBM-PA pp. 3–4]. That is more than the HCT outputs of design D5. Whether it matters depends on the printer's input pull-ups, which no source here gives [inference].
4. **The /ACK interrupt edge.** The PC card interrupts when "pin 10 changes from high to low" [IBM-PA p. 4]. The AT card interrupts when "'-ACK' changes from active to inactive" [IBM-ATSP p. 22]. PC816 picks its own edge at CA1 (design D5). The printer's /ACK pulse is "approximately 5 µs" [IBM-GP p. 29], so either edge comes once per byte [inference].

Also useful to firmware: the printer needs a STROBE pulse "more than 0.5 µs" wide and an INIT pulse "more than 50 µs" [IBM-GP pp. 29–30]. "Both the rise and fall times of each signal must be less than 0.2 µs" [IBM-GP p. 31], which HCT edges through 33 Ω easily meet [inference].

### ATA's host-side resistors, the DD7 pull-down, CSEL and the 40-pin pinout

**The source.** *Working Draft T13/1410D, Revision 3a, 14 December 2001: Information Technology – AT Attachment with Packet Interface – 6 (ATA/ATAPI-6)*, from a university mirror (MIT PDOS). It was published as ANSI INCITS 361-2002; revision 3b, the last draft, was not found on a mirror.

**Table 5, "Driver types and required termination"** (relevant rows) [T13-ATA6 p. 13]:

| Signal | Source | Driver type | Host | Device | Notes |
|---|---|---|---|---|---|
| RESET- | Host | TP | | | |
| DD(15:0) | Bidir | TS | | | 3 |
| DMARQ | Device | TS | 5.6 kΩ PD | | |
| IORDY:DDMARDY-:DSTROBE | Device | TS | 4.7 kΩ PU | | 6, 10 |
| CSEL | Host | | Ground | 10 kΩ PU | 4, 6 |
| INTRQ | Device | TS | 10 kΩ | | 5 |
| DA(2:0), CS0- CS1-, DMACK- | Host | TP | | | |
| DASP- | Device | OC | | 10 kΩ PU | 6, 9 |

- Note 2: "All resistor values are the minimum (lowest allowed) except for the 10 kΩ PU on PDIAG-:CBLID-".
- **Note 3:** "Devices shall not have a pull-up resistor on DD7. The host shall have a 10 kΩ pull-down resistor and not a pull-up resistor on DD7 to allow a host to recognize the absence of a device at power-up so that a host shall detect BSY as being cleared when attempting to read the Status register of a device that is not present."
- Note 4: "When used as CSEL, this line is grounded at the host and a 10 kΩ pull-up is required at both devices."
- Note 5 (INTRQ): "A 10 kΩ pull-down or pull-up, depending upon the level sensed, should be implemented at the host."
- Note 10 (IORDY): "For host systems not supporting modes greater than Ultra DMA mode 4, a pull-up of 1 kΩ may be used."
- **A device's own pull** on a released DD7 is limited to "−100 µA" to "10 µA" (IZDD7) [T13-ATA6 p. 11]. Against 10 µA, a 10 kΩ pull-down holds DD7 at about 0.1 V, below VIL's 0.8 V [T13-ATA6 p. 11; inference].

**Table 6, "Typical series termination for Ultra DMA"** [T13-ATA6 p. 15]:

| Signal | Host termination | Device termination |
|---|---|---|
| DIOR-:HDMARDY-:HSTROBE | 22 ohm | 82 ohm |
| DIOW-:STOP | 22 ohm | 82 ohm |
| CS0-, CS1- | 33 ohm | 82 ohm |
| DA0, DA1, DA2 | 33 ohm | 82 ohm |
| DMACK- | 22 ohm | 82 ohm |
| DD15 through DD0 | 33 ohm | 33 ohm |
| DMARQ | 82 ohm | 22 ohm |
| INTRQ | 82 ohm | 22 ohm |
| IORDY:DDMARDY-:DSTROBE | 82 ohm | 22 ohm |
| RESET- | 33 ohm | 82 ohm |

- The table's note: "The actual termination values should be selected to compensate for transceiver and trace impedance to match the characteristic cable impedance" [T13-ATA6 p. 15].
- **The condition.** "Series termination resistors are required at both the host and the device for operation in any of the Ultra DMA modes" [T13-ATA6 p. 14]. For PIO, the draft neither requires nor gives values. So the values are evidence of what hosts fit, not a PIO requirement.

**CSEL.** "CSEL shall be grounded by the host." [T13-ATA6 p. 20, 5.2.13]. Also Table 5, note 4 [T13-ATA6 p. 13].

**Table A.3, "40-pin I/O connector interface signals"** [T13-ATA6 p. 400]:

| Signal | Pin | Pin | Signal |
|---|---|---|---|
| RESET- | 1 | 2 | Ground |
| DD7 | 3 | 4 | DD8 |
| DD6 | 5 | 6 | DD9 |
| DD5 | 7 | 8 | DD10 |
| DD4 | 9 | 10 | DD11 |
| DD3 | 11 | 12 | DD12 |
| DD2 | 13 | 14 | DD13 |
| DD1 | 15 | 16 | DD14 |
| DD0 | 17 | 18 | DD15 |
| Ground | 19 | 20 | (keypin) |
| DMARQ | 21 | 22 | Ground |
| DIOW-:STOP | 23 | 24 | Ground |
| DIOR-:HDMARDY-:HSTROBE | 25 | 26 | Ground |
| IORDY:DDMARDY-:DSTROBE | 27 | 28 | CSEL |
| DMACK- | 29 | 30 | Ground |
| INTRQ | 31 | 32 | Obsolete ("Pin 32 was defined as IOCS16 in ATA-2") |
| DA1 | 33 | 34 | PDIAG-:CBLID- |
| DA0 | 35 | 36 | DA2 |
| CS0- | 37 | 38 | CS1- |
| DASP- | 39 | 40 | Ground |

- **The `ide-port` spec's pins all match**, wired and open alike: grounds on 2, 19, 22, 24, 26, 30 and 40; D8–D15 on the even pins 4–18; 21 DMARQ; 32, -IOCS16 (obsolete since ATA-2); 34 -PDIAG; and 39 -DASP.
- **Pin 20.** The host or device header has "Pos. 20 Pin removed" (Figure A.1) [T13-ATA6 p. 398]. The cable connector has "Pos. 20 Blocked" (Figure A.2) [T13-ATA6 p. 399]. "All the signals are relative to pin 20, which is keyed" [T13-ATA6 p. 397].

**The cable, from the same draft:**
- **The 40-conductor cable:** "Cable capacitance shall not exceed 35 pf." (A.1.1) [T13-ATA6 p. 400].
- **Its length** (Table A.4, a three-connector cable): 10–18 in overall, 5–12 in from the host to device 0, and 5–6 in between the devices [T13-ATA6 p. 401].
- **The connectors' own capacitance** (Table 4, "Capacitance measured at 1 MHz"): Chost is at most 25 pF at the host connector, and Cdevice at most 20 pF at the device connector [T13-ATA6 p. 12].

**Differences to note:**
1. **The DD7 pull-down matches.** ATA-6 has a 10 kΩ pull-down at the host and no pull-up [T13-ATA6 p. 13]; design D13 has 10 kΩ. Design D13's "[inference until task 1.4]" can become [T13-ATA6 p. 13].
2. **The strobes.** ATA-6's typical host resistor on DIOR- and DIOW- is 22 Ω; on data, address, chip selects and RESET- it is 33 Ω [T13-ATA6 p. 15]. The design puts 33 Ω on all sixteen lines. That is within the family Table 6 shows and is a PIO design, where no value is required [T13-ATA6 p. 14]. So D13's sentence "ATA hosts fit series resistors much like them" can cite [T13-ATA6 p. 15], saying that the table is for Ultra DMA.
3. **IORDY and INTRQ.** ATA-6's typical host has 82 Ω in series on the lines the device drives [T13-ATA6 p. 15]; the design has none. The pulls match ATA-6:
   - INTRQ's 10 kΩ pull-down (GAL D4) is note 5's 10 kΩ [T13-ATA6 p. 13].
   - IORDY's 1 kΩ pull-up (GAL D7) is allowed by note 10, since PC816 uses no Ultra DMA [T13-ATA6 p. 13].
4. **DMARQ.** ATA-6 has the host pull DMARQ down through 5.6 kΩ [T13-ATA6 p. 13]. The spec leaves pin 21 open. Nothing on the board reads it, so leaving it open is harmless [inference]. If the design wants to follow ATA, the fix is one resistor.
5. **CSEL matches.** The design grounds pin 28, as ATA-6 requires of a host [T13-ATA6 p. 20].
6. **The cable's length.** ATA-6 dimensions only a three-connector cable of at least 10 in [T13-ATA6 p. 401]. A two-connector cable of 15 cm or less is shorter than anything it dimensions. That leaves less capacitance and delay, not more, and nothing in A.1 forbids it [inference].

### The floppy-drive power connector

**The pinout.** Intel's *ATX12V Power Supply Design Guide*, Version 2.2, March 2005, section 4.5.5, "Floppy Drive Connector" [IN-ATX12V p. 39]:

> Connector: AMP 171822-4 or equivalent
>
> | Pin | Signal | 20 AWG Wire |
> |---|---|---|
> | 1 | +5VDC | Red |
> | 2 | COM | Black |
> | 3 | COM | Black |
> | 4 | +12V1DC | Yellow |

- **Version 1.3** (April 2003), section 4.5.6, gives the same table, with "+12VDC" for pin 4, split across pp. 31–32.
- **It matches the design:** +5 V on pin 1, ground on 2 and 3, and +12 V on 4 (design D13; `ide-port`, "The adapter's power is fused").

**The pitch, and which part numbers.**
- **The header, TE drawing C-171826**, "Post Header Assy (H), EI Series Connector", rev R4, 30 Mar 2023. It gives "2.5 PITCH TYP". In its table, the natural four-position part is **171826-4**, with A = 3, B = 7.5 (= 2.5 × 3) and C = 10.0 [TE-171826 p. 1].
  - "(H)" is a right-angle header: its pins leave the board horizontally.
  - The drawing doesn't number the circuits.
- **The housing, TE drawing C-171822**, "Housing, AMP EI Series Connector", rev L5, 20 Jan 2026. It gives "2.5 TYP PITCH". The housing's face is moulded with its circuit numbers, "1" and "2" at one end ("CIRCUIT NO."), and it uses contacts 170262 and 170263 [TE-171822 p. 1].
  - **The four-position row is partly struck as obsolete.** Its dimensions and its blue (4-171822-4) and black (2-171822-4) parts are struck through. The natural **171822-4** cell is not struck [TE-171822 p. 1]. The parts spike should confirm that 171822-4 is still made.
- **TE's web page disagrees with its drawing.** TE's product page for 171826-4 (a printout dated 12 Jan 2024, from an LCSC mirror) says "5 mm [.197 in] Centerline". The same page gives "Connector Length 10 mm", which fits 2.5 mm, not 5 mm. The drawing wins: B = 7.5 mm across four pins [TE-171826 p. 1].
- **TE's page for 171822-4** (via a chipdip mirror) says "4 Position, 2.5mm [.098in] Centerline" [inference; web: TE product page via static.chipdip.ru, 2026-12-19].

**What no source here gives:** which physical end of a PC's floppy plug carries the red +5 V wire, other than through the housing's moulded circuit number 1 [IN-ATX12V p. 39; TE-171822 p. 1]. Task 1.2's meter checks cover the lead and Mesa's P1.

### A 40-conductor, 1.27 mm ribbon cable's capacitance

**The source.** 3M's *Round Conductor Flat Cable, .050″ 28 AWG Stranded, PVC, 3365 Series*, TS-0080-15, "Date Modified: December 12, 2006", Sheet 1 of 2 [3M-3365 p. 1]:

| | Unbalanced | Balanced |
|---|---|---|
| Characteristic Impedance | 102 Ω | 172 Ω |
| Capacitance | 14.47 pF/ft [47.5 pF/m] | 8.14 pF/ft [26.7 pF/m] |
| Inductance | 0.15 µH/ft [0.49 µH/m] | 0.24 µH/ft [0.79 µH/m] |
| Propagation Delay | 1.47 ns/ft [4.86 ns/m] | 1.4 ns/ft [4.59 ns/m] |
| Velocity of Propagation | 69% | 73% |

> Note: Unbalanced is measured between ground-signal-ground conductors. Balanced is measured between conductors within a pair.

- **The configuration:** one signal conductor between two grounded neighbours, so the figure is a line's capacitance to both neighbours together.
- **The frequency is not stated** on this sheet, nor on the older TS-0080-12 (19 February 1999), which gave 12.8 pF/ft [42.0 pF/m] unbalanced, also ground-signal-ground. The 3365/40 is the 40-conductor width, 2.000 in wide [3M-3365 p. 2].
- **A second source:** ATA-6's 80-conductor cable (Table A.5, "Ground-signal-ground") is specified at "13-22" pF/ft, or "42-72" pF/m [T13-ATA6 p. 402]. That is a different cable, with a ground between every pair of signals, but the same 0.050 in family.
- **An upper bound:** ATA-6 caps a whole 40-conductor cable of up to 18 in at 35 pF [T13-ATA6 pp. 400–401]. Spread over 457 mm, that is about 77 pF/m at most [inference].
- **Not found first-hand:** a sheet that states a frequency. Distributors list Amphenol's Spectra-Strip 135-2801 at "13 pF/ft at 1 MHz" (42.7 pF/m), but Amphenol's own sheet wasn't found [inference; web: nz.element14.com and uk.rs-online.com listings, 2026-12-19].

**Against the design.** The design's "about 50 pF/m" is 3M's 47.5 pF/m, rounded [3M-3365 p. 1]:

| Figure | For 15 cm |
|---|---|
| 3M's 47.5 pF/m | 7.1 pF; the design says "about 8 pF" |
| ATA-6's 72 pF/m, the top of the 80-conductor range | 10.8 pF |

Both are well inside the 20 pF a line that design D13 budgets for the cable, the headers and the adapter [inference].
- **On the IDE cable, a line's neighbours aren't grounds.** Its neighbours are mostly other signals, and D8–D15's conductors are left open. An open neighbour adds less than a grounded one, so the per-line load to the neighbours is at most about 3M's figure [inference].
- Task 3.6 may want to note that the 3365 is 28 AWG stranded PVC, the usual IDE ribbon. A ready-made IDE cable's maker may not publish its figure.

### The UPDI programmer's pinout

**The sources.** All three of Microchip's tools use the same 8-pin single in-line connector at 0.100 in pitch [MC-SNAP p. 36]. All three put UPDI on the same pins.
- **MPLAB Snap,** *MPLAB Snap In-Circuit Debugger User's Guide*, DS50002787C, 2020. Table 10-4, "Pinouts for Debug Interfaces", read as an image, UPDI column [MC-SNAP p. 38]:

  | Pin # | Pin name | UPDI |
  |---|---|---|
  | 1 | TVPP | — |
  | 2 | TVDD | VTG |
  | 3 | GND | GND |
  | 4 | PGD | DAT |
  | 5 | PGC | — |
  | 6 | TAUX | — |
  | 7 | TTDI | — |
  | 8 | TTMS | — |

  - Figure 10-2 marks pin 1 with a "Pin 1 Indicator" triangle on the case [MC-SNAP p. 38].
  - Revision A of the same document (the 2018 information sheet) lists "UPDI: Yes, low voltage only" and "UPDI/HV: No" for the Snap. It also says "The pinouts for the MPLAB Snap are the same as the MPLAB PICkit 4" (DS50002787A p. 5).
- **MPLAB PICkit 4,** *User's Guide*, DS50002751H, 2023. Every page's footer says "Draft User Guide". Table 3-1, "Pinouts for Debug Interfaces", read as an image, "AVR UPDI" column [MC-PK4 p. 14]:
  - 1 TVPP: RESET, with note 3
  - 2 TVDD: VTG
  - 3 GND: GND
  - 4 PGD: DAT, with note 3
  - 5–8: none

  Note 3: "Pin may be used for High-Voltage Pulse reactivation of UPDI function depending on device." Table 3-7, "Legacy UPDI Pin Mapping", repeats it: PICkit pin 2 "VCC/VTG, Target voltage (reference voltage)"; pin 3 "GND"; pin 4 "UPDI_DATA" [MC-PK4 p. 21].
- **MPLAB PICkit 5,** *User's Guide*, DS-50003525B, 2024. Table 3-1, "AVR UPDI" column [MC-PK5 p. 14]: 1 TVPP RESET (note 4, the same high-voltage note); 2 TVDD VTG; 3 GND GND; 4 PGD DAT.

**Against the board.**
- **The order.** A 1 × 3 header wired VTG, GND, UPDI meets the tool's pins 2, 3 and 4. The tool's pin 1 then hangs past the header's end, on the VTG side. Its pin-1 marker goes toward that end of the header.
- **Pin 1 isn't needed.** It carries only the high-voltage reactivation pulse. The ATmega4809's UPDI "uses a dedicated pin of the device for programming" [MCHP-4809 p. 423], so it needs no such pulse [inference]. The Snap can't make one anyway (DS50002787A p. 5).
- **The pull-up.** The PICkit guides say: "Pull-up resistors on the UPDI line must not be smaller than 10 kΩ. A pull-down resistor should not be used, or it should be removed when using UPDI. The UPDI physical is push-pull capable, so only a weak pull-up resistor is required to prevent false Start bit triggering when the line is idle." [MC-PK4 p. 30; MC-PK5 p. 31]
  - The Snap's guide says: "If you are having problems with programming and debugging with AVR microcontroller devices that use the UPDI/PDI/TPI interfaces, the MPLAB Snap may require an external pull-up resistor", and points to ETN36 [MC-SNAP p. 20]. ETN36 wasn't obtained: Microchip's site refused.
  - The ATmega4809's UPDI pad "is configured as an input with pull-up" [MCHP-4809 p. 427].
  - So if the board fits a pull-up for the Snap, it should be 10 kΩ or more, and the board must not pull UPDI down [MC-PK4 p. 30; inference]. The owner's tool, a Snap or a PICkit, takes the same header either way.

### Datasheets for 1.4

Each was retrieved on 2026-12-19. `S/` is `/private/tmp/claude-503/s/870766957060/scratchpad/`. Task 2.1 files each under `parts/` and gives it an entry in `parts/sources.md`. `MCHP-4809` is already a guide key and is not repeated.

| Key | Document | Revision | Retrieved from | Scratchpad copy | SHA-256 (first 16) | Printed page to PDF page |
|---|---|---|---|---|---|---|
| `IBM-PA` | IBM Personal Computer *Technical Reference, Options and Adapters, Volume 2*: the "Printer Adapter" module | Revised Edition, April 1984 | <http://bitsavers.org/pdf/ibm/pc/cards/Technical_Reference_Options_and_Adapters_Volume_2_Apr84.pdf> | `S/spike-periph-src/dl-ibm-oa2/oa2.pdf` (25 MB, 692 pp.; task 2.1 files an extract of PDF pp. 254–265) | `b5bf24ea3e63082d` | p. N is PDF p. N + 255 (p. 1 = PDF 256, p. 7 = PDF 262). A scan with OCR; read tables as images |
| `IBM-ATSP` | The same volume: the "Personal Computer AT Serial/Parallel Adapter" module | Pages dated August 31, 1984 | the same file | the same file (extract PDF pp. 517–522) | `b5bf24ea3e63082d` | p. N is PDF p. N + 497 (p. 22 = PDF 519, p. 24 = PDF 521) |
| `IBM-GP` | IBM *Technical Reference, Options and Adapters, Volume 1*: the "Graphics Printer" module | Revised Edition, April 1984 | <http://bitsavers.org/pdf/ibm/pc/cards/Technical_Reference_Options_and_Adapters_Volume_1_Apr84.pdf> | `S/spike-periph-src/dl-ibm-oa1/oa1.pdf` (13 MB, 501 pp.; extract PDF pp. 130–132) | `21586244cfbab7cf` | p. N is PDF p. N + 101 (p. 29 = PDF 130) |
| `T13-ATA6` | Working Draft T13/1410D, AT Attachment with Packet Interface – 6 (ATA/ATAPI-6) | Revision 3a, 14 December 2001 | <https://pdos.csail.mit.edu/6.828/2018/readings/hardware/ATA-d1410r3a.pdf> | `S/spike-periph-src/dl-t13-ata6/ata6.pdf` | `a39075eee5434a28` | p. N is PDF p. N + 14, checked at pp. 11–20 and 396–403; front matter in roman numerals |
| `IN-ATX12V` | Intel, ATX12V Power Supply Design Guide | Version 2.2, March 2005 | a mirror, <https://xDevs.com/doc/xDevs.com/Neutron/pdf/ATX12V_PSDG_2_2_public_br2.pdf> | `S/spike-periph-src/dl-atx12v-22/atx12v22.pdf` | `9e32967d69623ca7` | Yes |
| — | The same guide, for comparison only | Version 1.3, April 2003 | <https://docs.rs-online.com/8dc0/0900766b804e62e5.pdf> | `S/spike-periph-src/dl-atx12v-13/atx12v13.pdf` | `290a86391fb4ed4e` | Yes |
| `TE-171826` | TE customer drawing C-171826, Post Header Assy (H), EI Series Connector | R4, 30 Mar 2023 | <https://www.te.com/commerce/DocumentDelivery/DDEController?Action=srchrtrv&DocNm=171826&DocType=Customer+Drawing&DocLang=English> (through WebFetch; `curl` was refused) | `S/spike-periph-src/dl-te-171826-cd/te171826cd.pdf` | `2d7000795693a13f` | One sheet: p. 1 |
| `TE-171822` | TE customer drawing C-171822, Housing, AMP EI Series Connector | L5, 20 Jan 2026 | the same URL with `DocNm=171822` (through WebFetch) | `S/spike-periph-src/dl-te-171822-cd/te171822cd.pdf` | `d4ec72df068a1654` | One sheet: p. 1 |
| `3M-3365` | 3M Round Conductor Flat Cable, .050″ 28 AWG Stranded, PVC, 3365 Series | TS-0080-15, December 12, 2006 | a mirror, <https://www.farnell.com/datasheets/190363.pdf>; 3M's site refused | `S/spike-periph-src/dl-3m-ts0080-15/ts0080-15.pdf` | `3244bab3a7df22df` | "Sheet 1 of 2" is PDF p. 1, "Sheet 2" PDF p. 2; PDF p. 3 is 3M's notice |
| `MC-SNAP` | MPLAB Snap In-Circuit Debugger User's Guide | DS50002787C, 2020 | <http://ww1.microchip.com/downloads/en/DeviceDoc/50002787C.pdf> | `S/spike-periph-src/dl-mc-snap-ug/50002787C.pdf` | `68dd664d710a6431` | Yes |
| `MC-PK4` | MPLAB PICkit 4 In-Circuit Debugger User's Guide | DS50002751H, 2023, marked "Draft User Guide" | a mirror, <https://cdn.sparkfun.com/assets/6/4/5/3/9/MPLAB-PICkit-4-In-Circuit-Debugger-Users-Guide-DS50002751.pdf> | `S/spike-periph-src/dl-mc-pk4-ug/pk4.pdf` | `7a5d6167ea2a4954` | Yes |
| `MC-PK5` | MPLAB PICkit 5 In-Circuit Debugger User's Guide | DS-50003525B, 2024 | <http://ww1.microchip.com/downloads/aemDocuments/documents/DEV/ProductDocuments/UserGuides/MPLAB-PICkit-5-In-Circuit-Debugger-Users-Guide-50003525.pdf> | `S/spike-periph-src/dl-mc-pk5-ug/pk5.pdf` | `ed8a7c060ed46b4b` | Yes |

**Downloaded for cross-checks, not proposed as keys:**

| Document | Retrieved from | Scratchpad copy | SHA-256 (first 16) |
|---|---|---|---|
| 3M TS-0080-12, 19 February 1999 | <https://static.chipdip.ru/lib/282/DOC027282124.pdf> | `S/spike-periph-src/dl-3m-ts0080-12/ts0080-12.pdf` | `ec3a56b912eec556` |
| MPLAB Snap Information Sheet, DS50002787A, 2018 | <https://static.chipdip.ru/lib/447/DOC011447627.pdf> | `S/spike-periph-src/dl-mc-snap-info-2018/snap-info.pdf` | `c66791c6cc29f29f` |
| TE product printout for 171826-4, 12 Jan 2024 | an LCSC redirect, <https://datasheet.lcsc.com/datasheet/pdf/636626714c50c303b46845885b913e97.pdf?productCode=C590635> | `S/spike-periph-src/dl-te-lcsc171826/te171826-4-product.pdf` | `01115b5280220528` |
| TE product printout for 171822-4 | <https://static.chipdip.ru/lib/775/DOC031775859.pdf> | `S/spike-periph-src/dl-te-171822-chipdip/te171822-4-product.pdf` | `18821114d8ae632e` |

**Not obtained:**
- **ATA/ATAPI-6 revision 3b,** the last draft. Revision 3a is cited. If 3b turns up, check Table 5 note 3 and Table 6 against it.
- **3M's own current copy of TS-0080.** The 2006 revision is from Farnell.
- **Any first-party ribbon sheet that states a frequency,** including Amphenol's Spectra-Strip sheets.
- **Microchip's ETN36,** "MPLAB Snap AVR Interface Modification".

### Sites that refused (1.4)

- **te.com:** its document delivery returned "Access Denied" to `curl`. WebFetch got both drawings.
- **www.microchip.com:**
  - "Access Denied" or 403 to `curl` and WebFetch, for the Snap guide and the product pages.
  - ww1.microchip.com served the Snap and PICkit 5 guides. Its DS50002751 (PICkit 4) links redirected to www.microchip.com and were refused, so the PICkit 4 guide is SparkFun's mirror.
- **Mouser:** its copy of 3M's TS-0080 returned an HTML page, not the PDF.
- **3m.com:** 403 on the 3365 product page.
- **datasheet.ciiva.com:** returned no file.


## Datasheets this spike adds

Each section's own table gives every document's revision, link, scratchpad copy, SHA-256 and page mapping. Task 2.1 files each one under `parts/` and gives it an entry in `parts/sources.md`. The keys `TI-HCT245`, `TI-HCT14`, `MCHP-4809` and `CF-20` are already defined.

| Section | Keys |
|---|---|
| 1.1 The connectors | `NC-182-113`, `NC-182-213`, `KY-KMDGX66`, `SS-MDSM`, `SS-RCJ01`, `ED-395`, `SU-C10881`, `SU-SBH11`, `SU-PREC`, `ES-PS1024`, `TE-EIS`, `TE-EIHDR`, `3M-3417`, `3M-3365`, `SAM-HCSD` |
| 1.2 The adapter | `MESA-CFADPT` |
| 1.3 The parts | `TI-LM386`, `TI-HCT125`, `ON-2N4401`, `ON-2N3904`, `VS-1N4148`, `ON-1N4148`, `SS-CMS40558N`, `PUI-AS04008PR`, `BO-3386`, `BO-3362` |
| 1.4 The sources | `IBM-PA`, `IBM-ATSP`, `IBM-GP`, `T13-ATA6`, `IN-ATX12V`, `TE-171826`, `TE-171822`, `MC-SNAP`, `MC-PK4`, `MC-PK5`, and `3M-3365` again |

`3M-3365` was downloaded twice, by sections 1.1 and 1.4. Task 2.1 files one copy and checks that the two are the same revision.

## Filed (task 2.1)

Each document above is filed under `parts/`, with an entry in `parts/sources.md`. The SHA-256 is of the filed file. Each matches the scratchpad copy's first 16 digits above, except the three IBM extracts, which are cut from the volumes whose hashes are given above.

| Key | Filed at | SHA-256 |
|---|---|---|
| `NC-182-113` | `parts/norcomp/182-113/182-yyy-113Ryy1-rev16.pdf` | `bbdfba8ac0d25c595c55f286e606ac15c4c2a380b5da94d82a660867486fdde6` |
| `NC-182-213` | `parts/norcomp/182-213/182-yyy-213Ryy1-rev18.pdf` | `7a64ee459d272afa7924b2c90d7a9b66316deb1f725fa81ef5c998c6b55c7917` |
| `KY-KMDGX66` | `parts/kycon/KMDGX-6S-6S-S4N/KMDGX-6S-6S-S4N-revB10.pdf` | `b16a77ec4a64619599749d5ea50f0bfc20adde3773b26c805d32134282817eee` |
| `SS-MDSM` | `parts/samesky/MD-SM/md-sm-rev1.09.pdf` | `6348a2d5469dcc8ba5268c90183af9d4ceb1fb31e3fe7974c340e7e64efb9630` |
| `SS-RCJ01` | `parts/samesky/RCJ-01/rcj-01-rev1.06.pdf` | `c45d8c238cf577577d3542f3308d4d3322de2ad0c37c1205945bb17413cb9645` |
| `ED-395` | `parts/edac/345-395/edac-345-395-ordering-guide.pdf` | `2f5ab5d6977298b7f48897a83db9bb8e95164720aea358619687f4ba9bb9188a` |
| `SU-C10881` | `parts/sullins/EBC/C10881-revP.pdf` | `a0817cc8b3bc7902ae4b5205940e3bfae4c33e28ae08e1304a896c5249e8d1df` |
| `SU-SBH11` | `parts/sullins/SBH11/sbh11-catalog-p122.pdf` | `4c3023a22e1950459e6c34c44757f861314e7b7872a6abe3d7d57e95a098c29b` |
| `SU-PREC` | `parts/sullins/PREC/prec-11635-revB.pdf` | `eeb7b323dee3205fc20ea758676eb283dc238358a2ecb06ec429bd46f880aa17` |
| `ES-PS1024` | `parts/e-switch/PS1024/ps1024.pdf` | `e770c5d51b70581b2343ded45d57791a1674c6f3e6aa102e28111eb61b53f123` |
| `TE-EIS` | `parts/te/EIS/eis-brochure-1-1773972-5.pdf` | `d93ed246135b198b197f2241690ffdb2ee37ac82869979ad22173dd864eb72c6` |
| `TE-EIHDR` | `parts/te/EI-post-headers/amp-1242174-ei-post-headers-1998.pdf` | `c6c8bbb145dbfdabb0b96b74a3ccb60520ea84c8d27e43d2864f9ed37c5f4694` |
| `3M-3417` | `parts/3m/3417/ts-0718-04-1999.pdf` | `b415e06f0a4771b4dd5b22ba2e874274f968efa57d95a41ee508b50cbd5a22da` |
| `3M-3365` | `parts/3m/3365/ts-0080-15-2006.pdf` | `3244bab3a7df22dfe7a59dfb3129b72a853658b3321f8f87961a0dcd43849557` |
| `SAM-HCSD` | `parts/samtec/HCSD/hcsd-F-226-14may26.pdf` | `ef1cd9c49f5342043616211df1d76310d81c85dea3f0c0fa5bd0cf458b9dd9f0` |
| `MESA-CFADPT` | `parts/mesa/CFADPT-CS/cfadptcs-8-05.pdf` | `a6f4f4922b03e55c69e5cb8cb8c85889d7327988657f2a4b5726f89d5df647e1` |
| `TI-LM386` | `parts/ti/LM386/lm386-SNAS545D.pdf` | `69fc35afb00c6e254b15916dc245702562e4d13ac4c17d7210321e97a7e606d9` |
| `TI-HCT125` | `parts/ti/SN74HCT125/sn74hct125-SCLS069G.pdf` | `7f06363847317c8aa5892435313656e6f592ab0f6d0d7bfd4234e46996c5fe42` |
| `ON-2N4401` | `parts/onsemi/2N4401/mmbt4401-d-rev2.pdf` | `ddc7330f6f3a760209432dabf24e46be508645fdb9922164845f29e82bb44638` |
| `ON-2N3904` | `parts/onsemi/2N3904/2n3904-d-rev3.pdf` | `3f724a5c842f41080b29c9d152fcd0b65f10930d38800de7f6df4a13cdceee80` |
| `VS-1N4148` | `parts/vishay/1N4148/1n4148-81857-rev1.6.pdf` | `aefe85400a427ed886a4e1c88205ceabb9f9b38044b29c6acee4bb00146a44b7` |
| `ON-1N4148` | `parts/onsemi/1N4148/1n914-d-rev6.pdf` | `3b863e1f84a886d0a2ae91b2bd9777c7876546aac6eba8bbaf69daa1fc0792a8` |
| `SS-CMS40558N` | `parts/samesky/CMS-40558N-L152/cms-40558n-l152-rev1.05.pdf` | `4b029d3b8247478532a1c2f153fd6899a57a8af41b96741f215346f326e30b5a` |
| `PUI-AS04008PR` | `parts/pui/AS04008PR-WR-R/as04008pr-wr-r-revC.pdf` | `5c935950dfe045395d990e9928a5a5cdca4dbc48c36d86368d66ea5c91540daf` |
| `BO-3386` | `parts/bourns/3386/3386-rev12-26.pdf` | `e13365740fd09dc31dc07daafd1744089d3f59d5739ad88de82a5f3d37d05c76` |
| `BO-3362` | `parts/bourns/3362/3362-rev03-25.pdf` | `6f357bcbeddd27c62f6e98db13596aaf7fe2c4315554fde5e0cc4061a51f0de3` |
| `IBM-PA` | `parts/ibm/OptionsAdapters/oa2-1984-printer-adapter.pdf` | `2fd02e329374ba448efae74449c2b31803450fa6398af6c98b71ad58b17836aa` |
| `IBM-ATSP` | `parts/ibm/OptionsAdapters/oa2-1984-at-serial-parallel-pp20-25.pdf` | `449de9c5900b9358c189eaa72a99c747101be5f8520a74f4d2da9d3853f6962d` |
| `IBM-GP` | `parts/ibm/OptionsAdapters/oa1-1984-graphics-printer-pp29-31.pdf` | `b6f015c47dc5d837b745f5e1373e13d2d9bc38fdb065c43ced8e43ac50124431` |
| `T13-ATA6` | `parts/t13/ATA6/ata-atapi-6-d1410r3a.pdf` | `a39075eee5434a28fdf69be200696e8abcb451aefe98fa8a33ee08170b588a5c` |
| `IN-ATX12V` | `parts/intel/ATX12V/atx12v-psdg-2.2.pdf` | `9e32967d69623ca72f9553c5d613f0260c1746d01e3687d87ffc34a2b32e8cb8` |
| `TE-171826` | `parts/te/171826/c-171826-R4.pdf` | `2d7000795693a13f833136e43c0d627830c73c8646ab3921a5932d01d15f3c65` |
| `TE-171822` | `parts/te/171822/c-171822-L5.pdf` | `d4ec72df068a1654de2890d6734b994737693ed216216e0495cbf92e7b9553a6` |
| `MC-SNAP` | `parts/microchip/SNAP/snap-users-guide-DS50002787C.pdf` | `68dd664d710a6431fe2bc6458235e500134897f232bd473835e33eaf2ae89878` |
| `MC-PK4` | `parts/microchip/PICkit4/pickit4-users-guide-DS50002751H.pdf` | `7a5d6167ea2a4954453a42f6796b60b71d7a4d83f94524e1e2a69ba1d6ed65ba` |
| `MC-PK5` | `parts/microchip/PICkit5/pickit5-users-guide-DS50003525B.pdf` | `ed8a7c060ed46b4ba64562984cb119c404b88312e7a28d8dce7c408fbcde2149` |

## Citations checked (task 2.2)

Each page the change's artifacts now cite from a document this spike adds was read on the filed PDF in `parts/`, on 2026-12-19. Where the printed page isn't the PDF's, the PDF page is given too.

| Citation | What it was checked for | Result |
|---|---|---|
| TI-LM386 p. 4 | The input voltage, −0.4 to 0.4 V, as an absolute maximum and as the recommended range | Confirmed |
| TI-LM386 p. 5 | IQ of 4 mA typical and 8 mA maximum at VS = 6 V. A gain of 26 dB typical with pins 1 and 8 open. The PSRR test condition, CBYPASS = 10 µF | Confirmed |
| TI-LM386 p. 6 | Figure 6-3: about 3.2 V peak-to-peak into 8 Ω at 5 V | Confirmed, read from the curve. D3's 0.4 V target becomes 0.16 V, and its ±2 V swing ±1.6 V |
| TI-LM386 p. 10 | Figure 9-1: a 10 k pot, 250 µF, and 10 Ω with 0.05 µF. No pin 7 bypass and no supply capacitor | Confirmed. D3's support parts are now tagged `[decided: design]` |
| TI-LM386 p. 17 | "a capacitor to GND close to the LM386 power supply pin", with no value | Confirmed |
| ON-2N4401 p. 3 (PDF p. 4) | hFE ≥ 80 at 10 mA; fT ≥ 250 MHz | Confirmed |
| ON-2N4401 p. 4 (PDF p. 5) | Figure 6: VBE(on) about 0.70 V at 10 mA and 0.72 V at 25 mA, at 25 °C | Confirmed. D4's 0.65 V becomes 0.71 V, and its levels drop by about 0.04 V |
| VS-1N4148 p. 1 | IFSM of 2 A at tp = 1 µs, and no ESD rating | **Corrected.** Section 1.3 had it right, but this spike's recommendation cited p. 2; fixed |
| VS-1N4148 p. 2 | CD ≤ 4 pF | Confirmed |
| ON-1N4148 p. 2 | IFSM at 1.0 ms and 1.0 s, and no ESD rating | Confirmed |
| TI-HCT245 p. 5 | VOH ≥ 3.84 V at −6 mA and VOL ≤ 0.33 V at 6 mA, at 4.5 V and −40 to 85 °C. ΔICC 2.9 mA | Confirmed. D5's "about 4–6 mA" becomes 6 mA |
| TI-HCT125 p. 5 | The same figures, with its VOL row printed at 5.5 V | Confirmed, with the 5.5 V as printed |
| 3M-3365 p. 1 | 14.47 pF/ft (47.5 pF/m), the unbalanced figure | Confirmed. D13's 50 pF/m becomes 47.5 pF/m, and its 8 pF a line 7 pF. `cf_cable_pf` stays 20 pF |
| T13-ATA6 p. 13 (PDF p. 27) | Table 5, note 3: the host has a 10 kΩ pull-down on DD7 and no pull-up. DMARQ's 5.6 kΩ pull-down | Confirmed |
| T13-ATA6 p. 15 (PDF p. 29) | Table 6, "Typical series termination for Ultra DMA": 33 Ω on data, address and chip selects, 22 Ω on the strobes, 82 Ω on IORDY, INTRQ and DMARQ | Confirmed |
| T13-ATA6 p. 20 (PDF p. 34) | "CSEL shall be grounded by the host." | Confirmed |
| IN-ATX12V p. 39 | The floppy connector: 1 +5 V, 2 and 3 COM, 4 +12 V | Confirmed. Now cited by the `ide-port` spec's power requirement |
| IBM-PA p. 7 (the extract's PDF p. 9) | The printer adapter's DB-25: 1 −Strobe, 2–9 Data 0–7, 10 −Acknowledge, 11 Busy, 12 P.End, 13 Select, 14 −Auto Feed, 15 −Error, 16 −Initialize, 17 −Select Input, 18–25 ground | Confirmed, matching the `parallel-port` spec pin for pin. Now cited there |
| ED-395 pp. 1, 2 | Boards of 0.054–0.070 in, 0.062 in nominal, and keys between contacts | Confirmed |
| TE-EIS p. 3 | 171825 is vertical and 171826 horizontal, both mating the 171822 housing | Confirmed |
| SS-MDSM p. 3 | Two footprints, for date codes before and after 03/03/2022 | Confirmed |
| MC-SNAP p. 38 | UPDI on pin 2 VTG, 3 GND, 4 DAT | Confirmed |
| MC-PK4 p. 14; MC-PK5 p. 14 | The same pins for UPDI | Confirmed |
| MC-PK4 p. 30; MC-PK5 p. 31 | UPDI pull-ups no smaller than 10 kΩ, and no pull-down | Confirmed |
| MCHP-4809 p. 427 | "The dedicated UPDI pad is configured as an input with pull-up." | Confirmed |

## The owner's decisions

Put to the owner on 2026-12-19 (task 1.5). Each is recorded in the change's design as `[decided: owner, 2026-12-19]`.

| Question | Decision |
|---|---|
| The PS/2 sockets' colour | **Two separate black sockets, Same Sky MD-60SM,** with the panel labelled for the keyboard and the mouse. The `keyboard-controller` delta's purple and green become labels. Use the MD-60SM's footprint from date code 03/03/2022 on. |
| The IDE cable | **Build it from 3M parts:** two 3417-7640 sockets, two 3435-0 keying plugs in position 20, and 3365/40 ribbon cut to 15 cm or less. |
| Pin 20 on the board's IDE header | **Push it out of the Sullins SBH11-PBPC-D20-ST-BK before soldering, or clip it flush,** trying it on one header before the PCB order. The `ide-port` spec stands. |

The owner also answered task 1.2's questions (section 1.2). They chose an unterminated adapter, and to skip the pin 44 check.

**Defaults taken, which the owner didn't object to:** everything under "Defaults the spike takes" above. That covers the NorComp D-subs, the EDAC slot and its key, TE's vertical power header, the UPDI header's order, the ATA differences left as designed, the E-Switch reset button and buying the SN74HCT125N early.

## Limits of this spike

- **No DigiKey .com, Mouser or Octopart figure.** Stock is from DigiKey's Canadian site and findchips.com. findchips sometimes returned "no results" for parts that exist, so an empty row there doesn't mean no stock. Before ordering, check these two, which have the thinnest stock:
  - the EDAC slot (DigiKey 97)
  - the SN74HCT125N
- **TE refused every drawing.** So the floppy connector's pin numbering doesn't come from TE. It comes from Intel's ATX12V guide [IN-ATX12V p. 39], and the owner's meter check confirms the adapter's end (section 1.2).
- **The 3M keying plug's position** in socket position 20 is inferred. 3M's socket sheet names the 3435-0 only as "order separately" (section 1.1).
- **The LM386's swing is read from a curve,** Figure 6-3 [TI-LM386 p. 6]. TI gives no guaranteed swing at 5 V.
- **The clamp diodes' ESD survival isn't rated** by either 1N4148 sheet.
- **The ATA figures come from ATA-6 revision 3a,** a draft. Revision 3b wasn't found.
