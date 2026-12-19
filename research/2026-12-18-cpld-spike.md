# Spike: could an ATF15xx CPLD replace the GALs, and can it be programmed without Windows?

**Date:** 2026-12-18. **Status:** research only. Nothing here changes the design, the specs, the budget or the planning document. Every recommendation is for the owner to decide.

**Outcome:** the owner keeps the eight GALs of `write-gal-equations` as proposed, and keeps the planning document's rule "PLDs are ok, CPLDs are not" [decided: owner, 2026-12-18].

**The question.** The change `write-gal-equations` (not yet applied) plans eight GALs: five ATF22V10C-7PX and three ATF16V8C-7PU (its design D1). The owner asks whether an in-production CPLD, the ATF1504AS, could replace some or all of them, and what it would take to compile and program one without WinCUPL and without a Windows host. The owner works on macOS on Apple silicon and owns a TL866II+.

**Sources.** Tags follow `docs/vdp-uart-guide/README.md`. Keys are in `parts/sources.md`, and this spike adds three:
- `MC-1504`, the datasheet the owner saved.
- `MC-1508` and `MC-1502`, fetched from Microchip's PDF host.

Printed pages are PDF pages in all three. Other kinds of source:
- **Web sources** (distributors, GitHub, search summaries) are tagged `[inference; web: …]` with what was read and when. Microchip's product pages and Microchip Direct refused automated requests (403), so stock comes from findchips.com, which republishes Microchip Direct's rows.
- **Checks on the owner's Mac** (installed tools, KiCad footprints) are tagged `[measured: owner's Mac, 2026-12-18]`. Nothing was installed.
- **The budget's figures** are cited by their names in `checks/timing-figures.toml`.

**Method.**
- I read the three datasheets. The AC and DC tables were checked against rendered page images.
- I evaluated the budget with the CPLD's figures in place of the GALs' for each partition. I added the CPLD figures, cited to `MC-1504`, and rewrote the few paths whose structure changes when GALs merge. Each variant loads the repo's `checks/timing.py` read-only and evaluates in memory, so nothing under `checks/` was edited. The script is `/private/tmp/claude-503/s/870766957060/scratchpad/cpld/scripts/cpld_budget.py`.
- I measured the KiCad 10.0.6 footprints' courtyards.
- I read the toolchain repositories through the GitHub API.

## Verdicts first

| Question | Answer |
|---|---|
| The planning rule | **Broken.** The ATF15xx is a CPLD by its own title [MC-1504 p. 1], and line 8 says "PLDs are ok, CPLDs are not". It comes only in PLCC and TQFP [MC-1504 p. 25], so line 7 ("All through hole parts") holds only if a J-lead part in a through-hole socket counts. Design D1 has already turned down the ATF750C as "a step past GAL/22V10 class". |
| Availability | ATF1504AS-7JX44 and -10JU44 are in stock at Microchip Direct. **The only 84-pin ATF1504AS is -10**, and the -10 grade fails the SRAM holds, so **the only usable 84-pin part is the ATF1508AS-7JX84** (661 in stock, $11.43). |
| Fit | All eight GALs need about 88 signal pins. The largest part has 64 once JTAG is reserved. **Partition A** puts five GALs in one ATF1508AS-7JX84 (58 of 64 pins), so 8 GALs become 1 CPLD + 3 GALs. Two PLCC-44 partitions (B, C) save one or two GALs. |
| Timing | Merging fixes the tightest path, decode to the wait-state register: +0.6 → **+4.8 ns**. The I/O latch setup goes from +2.6 to +26.5 ns. But **no minimum delay is published** for any -7 or -10 output [MC-1504 p. 12; MC-1508 p. 19]. So the SRAM write setup falls from −1.0 to **−4.0 ns** at 32 MHz (zero near 30.1 MHz; a 28 MHz can is needed), and the VIA chip-select hold falls from +0.7 to **−0.5 ns**, fixed in time. |
| Levels | **No change.** The only VOH given is TTL, 2.4 V at −4 mA [MC-1504 p. 11; MC-1508 p. 14], like the GALs'. No buffer or level-audit "short" goes away. |
| Toolchain | **No usable open fitter exists.** The Atmel fitter (2007, Win32) must run under Wine, in Docker, on a CI runner or on the Mac. Everything else is native on the Mac and mostly installed: Yosys for synthesis, prjbureau's `fuseconv` for JED→SVF, and OpenOCD 0.12's `svf` with an FT232H. The TL866II+ can't program any ATF15xx. |
| Verification | D8's fuse-level check **can't be rebuilt for the ATF1508AS**, because the open fuse database is partial. Substitute: simulate the fitter's post-fit netlist against the D8 models, and verify the programmed part by readback. |
| Board space | Partition A saves **about 150 mm² of 2,491 (6%)**. B and C save nothing. |
| Recommendation | **Stay with the eight GALs on this board.** A CPLD would buy fewer chips and nets, and ISP, at the cost of the planning rule, two timing regressions, a Wine-bound closed fitter, and D8. |

## 1. The planning rule

- Line 7 of `PC816_Planning_Document.md` says "All through hole parts", and line 8 says "PLDs are ok, CPLDs are not" [decided: owner].
- The ATF1504AS's datasheet calls it a "Complex Programmable Logic Device" [MC-1504 p. 1], so a CPLD replacing the GALs breaks line 8.
- Its packages are 44-pin PLCC, 84-pin PLCC, 44-pin TQFP and 100-pin TQFP [MC-1504 p. 25]. A PLCC in a through-hole socket leaves the board all through-hole, but the part itself is surface-mount.
- `write-gal-equations` design D1 already read the rule strictly: it rejected the ATF750C as "a step past GAL/22V10 class" [decided: design].
- This spike can only show what the rule costs and what changing it would buy. The rule is the owner's.

## 2. Availability

### 2a. Parts and grades

| Part | Macrocells | Grades in production (ordering table) | Packages |
|---|---|---|---|
| ATF1502AS(L) | 32 | -7 commercial; -10 industrial; ASL-25 industrial | PLCC-44, TQFP-44 [MC-1502 p. 25] |
| ATF1504AS(L) | 64 [MC-1504 p. 1] | -7: AX44, JX44, AX100, commercial. -10: AU44, JU44, AU100, **JU84**, industrial. ASL-25: AU44, JU44, AU100 [MC-1504 p. 25] | PLCC-44, PLCC-84 (only -10), TQFP-44, TQFP-100 |
| ATF1508AS(L) | 128 [MC-1508 p. 1] | -7JX84, -7AX100 commercial; -10JU84, -10QU100, -10AU100 industrial (green table) [MC-1508 p. 24] | PLCC-84, TQFP-100, PQFP-100 |

- Revision 0950P of the ATF1504AS sheet removed the 68-pin PLCC, the 100-pin PQFP, and the -15 and -20 grades [MC-1504 p. 30].
- The ATF1508AS sheet stored here is from 2005 (0784P). Its "last time buy Sept 30 2005" note applies only to the shaded, non-green rows [MC-1508 p. 24].
- A 2014 revision exists, but Microchip's file handler refused it (403) [inference; web: ww1.microchip.com, 2026-12-18].
- The L parts (ASL) add automatic standby, 10 µA typical [MC-1504 p. 11]. They come only in -25, which is far too slow for this budget [MC-1504 p. 12].

### 2b. Stock and price

Microchip Direct's rows, as republished by findchips.com [inference; web: findchips.com search for each part, retrieved 2026-12-18]:

| Part | In stock | Price at 25 |
|---|---|---|
| ATF1504AS-7JX44 | 194 | $7.26 |
| ATF1504AS-10JU44 | 6,134 | $4.06 |
| ATF1504AS-10JU84 | 30 | $5.45 |
| ATF1504ASL-25JU44 | 148 | — |
| ATF1508AS-7JX84 | 661 | $11.43 |
| ATF1508AS-10JU84 | 149 | $12.40 |
| ATF1508ASL-25JU84 | 146 | $10.67 |
| ATF1502AS-7JX44 | 260 | $3.24 |
| ATF1502AS-10JU44 | 2,927 | $2.96 |

- **Status claims I couldn't confirm.**
  - A search summary said Microchip's product page shows the ATF1504AS as "In Production". Microchip's page refused the fetch [inference; web: search summary, 2026-12-18].
  - Search summaries also said Arrow lists the ATF1504AS-10JU84 as obsolete, and DigiKey lists the ATF1508AS-7JX84 as obsolete with the -7AX100 (TQFP) as its replacement. Microchip Direct still stocks both. Treat the 84-pin parts as **at risk**, and buy spares if the owner goes ahead [inference; web: search summaries, 2026-12-18].
- **For comparison, the GALs.** The ATF22V10C and ATF16V8C are in the same family and sold the same way. They need no special tools, and the TL866II+ programs them (design D8; `docs/tools.md`).

### 2c. Through-hole PLCC sockets

| Socket | Pins | Status | Source |
|---|---|---|---|
| 3M 8444-11B1-RK-TP | 44 | RS: 1,438 at $2.30 | [inference; web: findchips.com, 2026-12-18] |
| 3M 8484-11B1-RK-TP | 84 | Newark: 479 at $3.54. Search summaries: DigiKey last-time-buy 2026-03-31; Mouser EOL; Octopart obsolete | [inference; web: findchips.com; search summaries, 2026-12-18] |
| On-Shore ED084PLCZ (LCSC C7182403), Assmann A-CCS 084-Z-T (LCSC C6850240), Adam Tech PLCC-84-AT, Multicomp MC-84PLCC | 84 | found by search; stock not checked | [inference; web: search, 2026-12-18] |

- TE's 822516 is surface-mount: avoid it.
- Pulling a PLCC needs an extraction tool. With ISP the part need never come out [inference].

## 3. Fit

### 3a. The pin budget

- The PLCC-84 has 68 signal pins: 64 I/O and 4 dedicated inputs [MC-1504 p. 20; MC-1508 p. 21]. The PLCC-44 has 36 [MC-1504 p. 20].
- **With the four JTAG pins reserved** (section 5), 64 pins are usable on the PLCC-84 and 32 on the PLCC-44.
  - On the ATF1508AS PLCC-84: TDI 14, TMS 23, TCK 62, TDO 71 [MC-1508 p. 21].
  - On the ATF1504AS PLCC-44: TDI 7, TMS 13, TCK 32, TDO 38 [MC-1504 p. 20].
- Each macrocell has 5 product terms, and cascading reaches 40 [MC-1504 p. 1]. The widest GAL equations use up to 16 [MC-22V10 p. 2], so they would cascade, at +0.8 ns per step [MC-1504 p. 12].
- **All eight GALs in one part don't fit.** Their external signals are about 43 inputs and 45 outputs, 88 in all, against 64 [inference: counted from design D1's table, merging shared inputs and dropping the nets between GALs].
- The macrocell and product-term figures below are my estimates. **No fitter was run.**

### 3b. Partition A: one ATF1508AS-7JX84 takes five GALs

- **Absorbs:** the address, memory, wait-state, I/O select and boot GALs, plus the I/O latch's device-code bits (DC2–DC0 and A0, held in macrocells from T1's rise).
- **Kept outside:**
  - **The VIA 16V8.** Its 3 ns minimum keeps the VIA register-select holds [MC-16V8C p. 5].
  - **The interrupt 22V10.** It now takes one read select from the CPLD instead of LDC, /IORD and /HOLD.
  - **The clock-term 16V8.** The owner dedicated it (harden D1) [decided: owner].
  - **The ACT573, for A0–A3 only.** The CF's A0–A2 need CMOS levels (harden D7).
  - **The bank latch, and every buffer.**
- **Pins in, 30:**
  - A0 and A5–A15 from the CPU
  - VDA, VPA, RWB
  - PHI2, on GCLK1, pin 83
  - A16–A23 from the bank latch
  - IORDY, /WAIT
  - S1–S3
  - the boot reset clock, on GCLK2, pin 2 [MC-1508 p. 21]
- **Pins out, 28:**
  - CS2B
  - the seven memory selects
  - flash A16–A18
  - RDY, /HOLD, /IORD, /IOWR, /IOSEL, /SLOTBUF_OE
  - the ten I/O-bus selects
  - the interrupt GAL's read select
- **58 of 64 pins**, so 6 are spare for probe outputs: the wait count, L, the internal device code [inference].
- **About 46–49 of 128 macrocells (36–38%):** 28 outputs, plus about 18–21 buried registers and terms (K1, K0, L, the latched code and A0, R1, R0, BANK0, BOOTWIN, the boot state) [inference].
- **Result: 8 GALs become 1 CPLD + 3 GALs**, and about 15–20 nets between GALs go inside the CPLD [inference].
- The 1504's 84-pin part has only 64 macrocells [MC-1504 p. 1], which would be about 75% full. More importantly, it is only -10 (section 4c).

### 3c. Partition B: one ATF1504AS-7JX44 takes the memory and wait-state GALs

- **Pins in, 17:** A16–A23, R1, R0, RWB, PHI2, IORDY, /WAIT, DC2–DC0.
- **Pins out, 15:** the seven memory selects, BOOTWIN, RDY, /HOLD, /IORD, /IOWR, /IOSEL, /SLOTBUF_OE, L.
- **32 of 32 pins, none spare.** About 23–26 of 64 macrocells [inference].
- 2 GALs become 1. The 0.6 ns path is fixed inside the CPLD.

### 3d. Partition C: two ATF1504AS-7JX44

- CPLD 1 is partition B.
- CPLD 2 holds the address and boot GALs. Its 21 inputs are A5–A15, VDA, VPA, the reset clock, S1–S3, BOOTWIN and A16–A18. Its 9 outputs are CS2B, R1, R0, DC2–DC0 and flash A16–A18. **That is 30 of 32 pins.**
- 4 GALs become 2.

### 3e. Pairs that don't fit a PLCC-44

- I/O select + interrupt needs 34 pins.
- Address + memory needs 36.
- **Wait-state without memory fits, but fails timing** (section 4c).

## 4. Timing

### 4a. Mapping the figures (fastest production grade, -7)

| Budget figure | GAL value | CPLD figure | -7 | -10 | Source |
|---|---|---|---|---|---|
| `gal_tpd` | 7.5 | tPD1 | 7.5 | 10 | [MC-1504 p. 12] |
| `gal_tco` | 5.5 | tCOP (global clock to output) | 4.5 | 5 | [MC-1504 p. 12] |
| `gal_ts` | 3.5 | tSU (global clock) | 6 | 7 | [MC-1504 p. 12] |
| hold | — | tH | 0 | 0 | [MC-1504 p. 12] |
| `gal_tpd_min` | 3 | **none printed** → 0 | 0 | 0 | [MC-1504 p. 12] |
| `gal_tco_min` | 2 | **none printed** → 0 | 0 | 0 | [MC-1504 p. 12] |
| `gal_tmin_light` (pending) | 1.2 | **none printed** → 0 | 0 | 0 | [MC-1504 p. 12] |
| (none) | — | slow slew, tOD3 − tOD1 | +3 | +4 | [MC-1504 p. 12] |
| (none) | — | cascade, per step (tPEXP) | +0.8 | +0.8 | [MC-1504 p. 12] |
| (none) | — | foldback (tSEXP) | +4 | +5 | [MC-1504 p. 12] |
| (none) | — | buried register → one array level → pin | 9.5 | 13 | [MC-1504 pp. 12–14], summed from the timing model |

- The ATF1508AS's -7 and -10 columns are the same as the ATF1504AS's [MC-1508 pp. 19–20].
- **Outputs default to slow slew** [MC-1504 p. 8]. Every output must be made fast in the design (the fitter's `output_fast`), or it gains 3 ns [MC-1504 p. 12].
- Merging two GALs removes a pin-to-pin crossing. A one-for-one swap keeps it, and then the CPLD's longer tSU makes the tightest path **worse**: −1.9 ns at -7 and −7.0 at -10, in the "substituted" columns of the script.
- **Minimums.** Only the ATF1508AS's -15 grade printed a minimum tPD, 3 ns [MC-1508 p. 19], and -15 is not in the green ordering table [MC-1508 p. 24]. With no minimum printed, the budget's datasheet-only rule takes zero.

### 4b. The minimum delays the budget relies on

| Minimum | Value | Paths that use it |
|---|---|---|
| `gal_tpd_min` | 3 ns [MC-22V10 p. 5] | SRAM address setup, address valid to end, WE pulse width, **data setup**; flash write; every strobe width and select setup; VDP MODE; CF; slot write setup |
| `gal16_tpd_min` | 3 ns [MC-16V8C p. 5] | VIA register-select and RWB paths through the 16V8 |
| `gal_tco_min` | 2 ns [MC-22V10 p. 5] | I/O latch setup; `io_hold_end` (UART, CF and slot address holds); clock-term RDY hold |
| `gal_tmin_light` | 1.2 ns [inference], pending `board-bring-up` | VIA register-select and chip-select holds; LE flip-flop D hold |

- 49 paths also use a GAL maximum.
- Any logic moved into a CPLD loses its minimum. A logic level kept in a GAL keeps it.

### 4c. Results at 32 MHz (margins in ns, from the script)

| Path | GALs today | A: ATF1508AS-7 | A: ATF1504AS-10 (84) | B: ATF1504AS-7 | C: 2 × ATF1504AS-7 |
|---|---|---|---|---|---|
| Decode or bank byte set up at the wait-state register in T1 | +0.6 | **+4.8** | +3.8 | **+4.8** | **+4.8** |
| I/O latch set up before /HOLD | +2.6 | **+26.5** (A0–A3 only) | +26.5 | +19.0 (D10 form; GALs +21.0) | +19.0 |
| SRAM write: data setup before WE rises (pending) | −1.0 | **−4.0** | −4.0 | **−4.0** | **−4.0** |
| SRAM write: WE pulse width | +10.5 | +7.5 | +5.0 | +7.5 | +7.5 |
| SRAM write: data hold after WE rises | +2.0 | +2.0 | **−0.5** | +2.0 | +2.0 |
| SRAM write: A0–A15 held after WE rises | +1.0 | +1.0 | **−1.5** | +1.0 | +1.0 |
| VIA chip select held after PHI2 falls | +0.7 | **−0.5** | −0.5 | +0.7 | **−0.5** |
| VIA select set up before PHI2 rises | +3.5 | +3.5 | +1.0 | +3.5 | +3.5 |
| VIA register select and RWB held | +0.7 | +0.7 | +0.7 | +0.7 | +0.7 |
| Slot I/O write data hold after /IOSEL rises | +3.0 | +6.0 if /IOSEL is a registered output; +1.0 if it is combinational from buried state | +5.5 / **−2.5** | about as A | about as A |
| Clock-term RDY hold | +7.2 | +5.2 | +5.2 | +5.2 | +5.2 |
| CPLD: device code set up at its internal I/O registers | — | +17.0 | +14.0 | — | — |

- Every other path keeps at least the margin it has today, less 2–8 ns on paths that already have tens of ns.
- The four negative paths in today's budget are unchanged in every column: the '245 off and DIR (−4.0), the VIA write hold N2 (−0.5) and the SRAM write.
- **The -10 grade fails two SRAM holds** (WE's later rise against the CPU's 10 ns address hold). So the 84-pin ATF1504AS is ruled out, which leaves **the ATF1508AS-7JX84 as the only PLCC-84 choice**.
- **The SRAM write setup scales with the clock.** Its CPLD margin is +0.2 ns at 30 MHz and +4.9 at 28 MHz; the GALs have +3.2 and +7.9.
  - The slow-clock spike's board-load allowance (section 1b) takes about 1–3 ns more [inference].
  - With the CPLD, then, **the 30 MHz fallback no longer works. The board must ship with, or fall back to, a 28 MHz can**: 7 MHz PHI2.
  - **A way out.** Keep the two SRAM WE terms in a GAL, so WE again rises at least 3 ns after PHI2 falls [MC-22V10 p. 5]. The clock-term 16V8 has room for PHI2, RWB, two selects and two WEs [inference]. That breaks harden D1's "dedicated" clock-term GAL. Otherwise it costs another 16V8, which costs the area back.
- **The VIA chip-select hold is fixed in time.** A slower clock doesn't help it.
  - The slow-clock spike's provisions P4 (a delay on the CPU's PHI2) and P5 (0 Ω positions on the VIA lines, where a resistor buys hold at the setup's expense) are its rescues [inference].
  - Today's +0.7 itself rests on `gal_tmin_light`, an inference pending measurement.

## 5. Levels and electrical

- **Input levels:** VIL 0.8 V and VIH 2.0 V [MC-1504 p. 11]. VIH reaches VCCIO + 0.3 V on the ATF1508AS [MC-1508 p. 14], so 5 V CMOS drivers are fine at VCCIO = 5 V.
- **Output levels:** VOL is 0.45 V at 12 mA (TTL) or 0.20 V at 0.1 mA (CMOS). **The only VOH is TTL: 2.4 V at −4 mA** [MC-1504 p. 11; MC-1508 p. 14]. No CMOS VOH is specified, exactly as for the GALs. Harden D7's level audit is therefore unchanged:
  - The VIA select buffer stays. The W65C22S needs 0.8 × VDD.
  - The clock and RDY buffer channels stay: the RDY lift, and the CF's −IORD, −IOWR, −CS0 and −CS1, which are Schmitt inputs.
  - The ACT parts stay.
  - The ACT573 stays for the CF's A0–A2.
  - The SRAM's 2.4 V VIH (L11) still has 0.0 V of margin.
- **Leakage:** ±10 µA inputs, ±40 µA tri-state [MC-1504 p. 11].
- **Capacitance:** 8 pF typical, 10 pF maximum [MC-1504 p. 10].
- **Pin keepers:** an optional keeper on every input and I/O, which holds the last level [MC-1504 p. 7]. Its strength isn't stated in the pages read.
- **Power-up:**
  - At VRST, every register initializes, and each output's state depends on its buffer's polarity [MC-1504 p. 8].
  - VCC must rise monotonically. All setups must be met before the clock goes high, and the clock must be stable during TD [MC-1504 p. 8]. PHI2 runs from power-up, so **put the board reset on GCLR (pin 1)**, to hold the state machine until reset ends [inference].
  - The Large-hysteresis option requires VCC to go fully off if it dips below 2.0 V [MC-1504 p. 8].
- **During ISP:** an interrupted program leaves the outputs at high-Z, and the keeper can hold the pins' state [MC-1504 p. 9]. Parts ship erased [MC-1504 p. 9].
- **Supply current:**
  - ATF1508AS standby: 160 mA typical, no maximum printed [MC-1508 p. 14].
  - ATF1504AS: 105 mA typical [MC-1504 p. 11].
  - The eight GALs' standby maximum is 5 × 130 + 3 × 115 = **995 mA** [MC-22V10 p. 4; MC-16V8C p. 4].
  - Partition A is about 160 + 130 + 2 × 115 ≈ **520 mA** (a typical plus three maximums).
  - This is a real saving for the supply and the heat [inference].
- **Endurance:** 10,000 program/erase cycles [MC-1504 p. 1; MC-1508 p. 1], against the GALs' 100 [MC-22V10 p. 1; MC-16V8C p. 1].
- **JTAG and the board's header:**
  - The JTAG signals are 5 V TTL-level [MC-1504 p. 16]. With a VIH of 2.0 V [MC-1504 p. 11], a 3.3 V adapter's drive passes.
  - TDO swings to 5 V, so the adapter must be 5 V tolerant. FTDI says the FT232H is, but that came from secondary sources [inference; web: FTDI product page via search, 2026-12-18].
  - There is no TRST. The TAP resets at power-up [MC-1504 p. 16].
  - Pull-ups on TMS and TDI are a design option [MC-1504 p. 16]: enable them.
  - **Keep JTAG enabled in every design.** A part fitted with JTAG off can only be recovered with 12 V on OE1, pin 84 on the PLCC-84 [inference; web: peterzieba/5Vpld README; bkw777/ATF150x_uDEV README, 2026-12-18].
  - **Header:** a keyed 2 × 5, 2.54 mm, carrying TCK, TDO, TMS, TDI, two GNDs and VCC (for the adapter's sense).
    - Use the Altera ByteBlaster layout: 1 TCK, 2 GND, 3 TDO, 4 VCC, 5 TMS, 9 TDI, 10 GND [inference: from memory; confirm against the chosen programmer].
    - Pin 6 can carry a solder jumper to OE1 for 12 V recovery, as bkw777's board does [inference; web: bkw777/ATF150x_uDEV].
    - Fit a 4.7 kΩ pull-down on TCK [inference].

## 6. The toolchain without WinCUPL or Windows

### 6a. Candidates

| Piece | Job | On the owner's Mac (Apple silicon) | Notes |
|---|---|---|---|
| Yosys | Synthesis to EDIF | **Native, installed** (0.71) [measured: owner's Mac, 2026-12-18] | Needs `write_edif -lsbidx`, Yosys 0.30 or later [inference; web: hoglet67/atf15xx_yosys README] |
| hoglet67/atf15xx_yosys | Scripts from Yosys to Atmel's fitter | Scripts native; the fitter needs **Wine** | Last pushed 2025-12-30. Outputs `.fit`, `.jed` and a `.vo` post-fit Verilog netlist. `-preassign keep` honours a `.pin` file. Known fitter internal errors [inference; web: repo and issues #4, #5, #9] |
| Atmel fitters `fit1502/1504/1508.exe` | Fitting to JED | **Wine only** (Win32, "Version 1918 (3-21-07)") | From ProChip 5.0.1. Microchip still serves `ProChip5.0.1.zip` (HTTP 200, 224 MB, checked 2026-12-18). Options: `JTAG=ON`, `TDI_pullup`, `TMS_pullup`, `output_fast`, `pin_keep`, `power_reset`, `Verilog_sim` [inference; web: atf15xx_yosys docs] |
| WinCUPL `CUPL.EXE` | — | Wine | Excluded by the owner |
| Quartus II 13.0sp1, then POF2JED | Fit as an EPM7128S, then convert | **Linux x86-64 or Windows only**, and POF2JED is a Windows exe | Needs an emulated x86-64 Linux *and* Wine. No better than the Atmel fitter [inference; web: peterzieba/5Vpld] |
| prjbureau `fuseconv.py`, `fusecli.py` | JED ↔ SVF; reading fuses | **Native** (Python 3 + bitarray) | 0BSD. ATF1502AS: database and programming complete. **ATF1504AS: database near-complete, programming "untested". ATF1508AS: database partial, programming untested.** The SVF checks IDCODE, erases, programs and verifies every word [inference; web: whitequark/prjbureau README and `util/`] |
| teknoman117's prjbureau fork | ATF1508AS database; ATMISP and fitters headless under Wine, in a container | Same as prjbureau | Branches pushed 2026-11-26 to 2026-12-08, not merged [inference; web: GitHub API] |
| teknoman117/open-atf15xx | A claimed open toolchain with its own fitter | — | **404 on 2026-12-18: unverifiable** |
| XekriRedmane/pla_fitter | Open fitter | Native (Python) | "Very simple … Doesn't support much!" Not usable for this design [inference; web: README] |
| ATMISP 7 + ATDH1150USB | JED → SVF; programming | Wine; the cable needs ATMISP | About $100 [inference; web: peterzieba/5Vpld] |
| OpenOCD 0.12 `svf` / `xsvf` | Playing an SVF | **Native, installed** | `interface/ftdi/um232h.cfg` (FT232H, 0403:6014) ships with it [measured: owner's Mac, 2026-12-18] |
| urJTAG; openFPGALoader | SVF players | Not installed. openFPGALoader supports macOS and has an SVF player | Not tried [inference; web: openFPGALoader README and source tree] |
| Glasgow `jtag-svf` | SVF player | Native Python; needs Glasgow hardware | No ATF-specific applet [inference; web: Glasgow docs] |
| Little ATF Programmer + `atfu` | Programs a JED directly (`fuseconv` inside), erases, verifies, force-erases locked parts | `atfu` is Python, on macOS, Linux and Windows | **Retired on Tindie.** The hardware is GPL-2.0 (an ATmega32U4 with PLCC-44 and PLCC-84 sockets). Its `atf_compile_v` "does *basically* work, at least on macOS" under Wine [inference; web: tindie.com, roscopeco/atfprog-hardware and atfprog-tools, 2026-12-18] |
| ATF2FT232HQ | An FT232H board with 12 V recovery, for OpenOCD | Native (OpenOCD) | Open hardware [inference; web: peterzieba/5Vpld] |
| minipro + TL866II+ | — | Native | **Lists no ATF15xx or EPM7xxx part** (0.7.4) [measured: owner's Mac, 2026-12-18] |

### 6b. What is on the Mac now [measured: owner's Mac, 2026-12-18]

- **Installed:**
  - Yosys 0.71 (arm64)
  - OpenOCD 0.12.0 (arm64, with the `ftdi` and `ft232r` drivers and `svf`)
  - Icarus Verilog 13.0
  - galette 0.3.0
  - minipro 0.7.4
  - uv, Rust, Python 3
  - Docker 29.9.3, with its daemon running (linux/aarch64)
  - KiCad 10.0.6
  - libftdi and libusb (Homebrew)
- **Rosetta 2 works.**
- **Not installed:** Wine, innoextract, urJTAG, openFPGALoader, Glasgow.
- **Wine.** Homebrew's `wine-stable` and `wine@devel` casks were disabled on 2026-09-01 for failing Gatekeeper. Gcenx's macOS builds are still released (11.23 on 2026-12-04) [inference; web: formulae.brew.sh, GitHub releases, 2026-12-18].
- **Rosetta.** Apple has said macOS 27 is the last release with full Rosetta, and macOS 28 keeps only a subset for games [inference; web: MacRumors 2025-06-10 and AppleInsider via search, not Apple's pages]. The Mac runs 27.2.1.

### 6c. The recommended flow

1. **Source in Verilog,** one module per old GAL, so design D1's jobs survive as structure. Pins go in a `.pin` file.
2. **Synthesis:** Yosys, native, with atf15xx_yosys's script → EDIF.
3. **Fitting:** `fit1508.exe` under Wine, **in a linux/amd64 Docker container**, built from the recipe of dinoboards/cpld-toolchain (Ubuntu, WineHQ i386, oss-cad-suite).
   - The container keeps Wine off the Mac.
   - It pins the whole toolchain in one image that can be archived.
   - Fitter options: `-preassign keep`, JTAG on, TMS and TDI pull-ups on, `output_fast`, `Verilog_sim`.
   - Outputs: `.jed`, `.fit` and `.vo`.
   - [inference; web: dinoboards/cpld-toolchain README, atf15xx_yosys docs]
4. **Check:**
   - Read the fit report: pins, macrocells, product terms, and whether any equation used foldback (+4 ns).
   - Simulate the `.vo` netlist in Icarus against the D8 models (section 7).
   - Re-run the budget with the fit report's paths.
5. **JED → SVF:** prjbureau's `fuseconv.py`, native, in a uv venv with bitarray. Check the IDCODE line.
6. **Program and verify:** OpenOCD with an FT232H, for example `openocd -f interface/ftdi/um232h.cfg -c "transport select jtag; adapter speed 500; init; svf design.svf; shutdown"` [inference: not run].
   - The SVF erases, programs, then compares every word on TDO.
   - Wiring: AD0 TCK, AD1 TDI, AD2 TDO, AD3 TMS [inference; web: bkw777/ATF150x_uDEV `programming.md`].
7. **Commit** the source, the `.pin` file, the `.jed`, the `.fit` and the SVF.

### 6d. Fallbacks

- **If the amd64 container won't run 32-bit Wine on Apple silicon** (untested): run the same image on a CI Linux x86-64 runner, which needs no emulation. Or use Gcenx's Wine on the Mac, under Rosetta, at risk after macOS 27.
- **If `fuseconv`'s ATF1508AS SVF fails verification** (prjbureau marks it untested): make the SVF with ATMISP 7 under the same Wine. teknoman117's branch drives it headless. Or build a Little ATF Programmer from its open design and use `atfu`.
- **Quartus 13.0sp1 with POF2JED** is not a fallback worth having on this Mac. It needs both x86-64 Linux and Wine.

### 6e. To install or buy (nothing was installed)

- **Software:**
  - a Wine image (Docker) or Gcenx's Wine
  - ProChip 5.0.1's fitters, from Microchip
  - innoextract, to unpack them
  - prjbureau and atf15xx_yosys
  - bitarray, in a venv
  - optionally ATMISP 7 and openFPGALoader or urJTAG
- **Hardware:**
  - an FT232H breakout (UM232H, C232HM or similar), price not checked
  - or an ATF2FT232HQ, or a self-built Little ATF Programmer

## 7. Verification (design D8)

- **What D8 does today:**
  - It evaluates the exact JEDEC fuse map that minipro programs, in two-valued and three-valued (Eichelberger) logic, against models written from the specs.
  - It checks for glitches and hazards on the fuses.
  - It compares its view of each fuse row with galette's listing (design D8).
- **For an ATF1504AS,** a fuse-level evaluator is possible from prjbureau's near-complete database, but large. It would have to model:
  - the switch matrix's 40 inputs per block [MC-1504 p. 2]
  - the product-term mux, cascade and foldback
  - the XOR
  - the register's D, T, JK, SR and latch modes, its clock and clock-enable choices, AR and AP
  - the output enables [MC-1504 p. 6]
- **For the ATF1508AS (partition A), it isn't possible yet.** The open database is partial [inference; web: prjbureau status table], and teknoman117's ATF1508AS branch is unmerged.
- **What remains:**
  - **Post-fit simulation.** The fitter's `.vo` netlist runs in Icarus (installed) against D8's models and VCD expectations, with X-propagation standing in for the three-valued check [inference]. This checks what the fitter *says* it built, not the bits programmed. It trusts a closed 2007 tool.
  - **Readback.** The SVF verifies every programmed word on TDO, and `atfu verify` compares against the JED [inference; web: prjbureau `fuseconv`, atfprog-tools]. This proves the part holds the JED, not that the JED is right.
  - **Boundary scan.** SAMPLE/PRELOAD and EXTEST [MC-1504 p. 16] can read every CPLD pin on the bench. That is a bring-up bonus the GALs can't offer.
- **What the test plan would lose:**
  - the guarantee that the model checks the programmed fuses
  - galette's and minipro's open, native, scriptable flow
  - the existing fixtures for the 22V10 and 16V8 in `emu/gal`, which `write-gal-equations` hasn't built yet
  - the requirement "every equation is checked on the host … from the fuse map that will be programmed" (design.md, the change's goals) can no longer be met as written

## 8. Board space

Courtyards of KiCad 10.0.6's library footprints [measured: owner's Mac, 2026-12-18]:

| Footprint | Courtyard |
|---|---|
| DIP-24, 7.62 mm, socket | 10.66 × 31.11 = 332 mm² |
| DIP-20, 7.62 mm, socket | 10.66 × 26.02 = 277 mm² |
| PLCC-44, through-hole socket | 24.50 × 24.50 = 600 mm² |
| PLCC-84, through-hole socket | 37.00 × 37.00 = 1,369 mm² |
| Pin header 2 × 5, 2.54 mm | 6.09 × 13.70 = 83 mm² (boxed IDC: 211 mm²) |

| Layout | Parts | Area | Against eight GALs |
|---|---|---|---|
| Eight GALs (design D1) | 5 DIP-24 + 3 DIP-20 | **2,491 mm²** | — |
| A: ATF1508AS + 22V10 + two 16V8s + header | 1 PLCC-84 + 1 DIP-24 + 2 DIP-20 + 2 × 5 | 2,338 mm² (2,466 with a boxed header) | **−153 mm² (−6%)**, or −25 |
| A, with the WE terms in an extra 16V8 (section 4c) | as A + 1 DIP-20 | 2,615 mm² | +124 mm² |
| B: ATF1504AS replaces two 22V10s | 1 PLCC-44 + header vs 2 DIP-24 | 683 vs 664 mm² | +19 mm² |
| C: two ATF1504AS replace four 22V10s | 2 PLCC-44 + header vs 4 DIP-24 | 1,283 vs 1,328 mm² | −45 mm² |

- A PLCC-84 socket's 84 pins also need escape routing that eight DIPs spread out [inference].
- **The real saving is in parts and nets, not in area:**
  - eight chips become four
  - about 15–20 nets between GALs disappear
  - about 0.5 A of supply current goes [inference]

## 9. Recommendation

**Stay with the eight GALs for this board** [inference]. The case, both ways:

**For a CPLD (partition A):**
- **ISP is a real hedge for "get it right the first time".** A logic fix that needs a signal another GAL holds becomes a reprogram instead of a bodge wire. That is because every signal in partition A lives in one array. Six spare pins can bring internal state to the probe header.
- The tightest path gains 4 ns, and the I/O latch setup gains 24 ns.
- Four chips instead of eight; about half the supply current; 10,000 program cycles instead of 100 [MC-1504 p. 1; MC-22V10 p. 1].
- About 80 of 128 macrocells (and 6 pins) are left for later [inference].
- Boundary scan helps bring-up.

**Against:**
- **It breaks the owner's own rule** (line 8), and it stretches line 7 (section 1).
- **It saves about 6% of the area,** the owner's stated reason. It removes no buffer, because its outputs are TTL-level like the GALs' (section 5).
- **It makes two paths worse, because the CPLD has no published minimum delay:**
  - The SRAM write setup goes to −4.0 ns, which forces a 28 MHz can. That is unless the WE terms stay in a GAL, which costs the clock-term GAL's dedication or another 16V8.
  - The VIA chip-select hold goes to −0.5 ns, fixed in time.
  - The -10 grade fails outright, so the design depends on one commercial part, the ATF1508AS-7JX84, with conflicting "obsolete" listings.
- **The fitter is a closed 2007 Win32 binary.** It runs only under Wine. Homebrew has dropped its Wine casks, and full Rosetta ends after macOS 27. A container or CI runner can carry it, but the project's longevity would rest on it.
- **The programming path for the ATF1504AS and ATF1508AS is marked "untested"** in the only open tool. The ready-made macOS programmer is retired.
- **D8's fuse-level verification can't be rebuilt** for the ATF1508AS.
- **It undoes most of `write-gal-equations`:** D1's eight-way partition, D2's codes between GALs, D8, D10's budget changes, and the galette and minipro flow. The change is unapplied, so the work lost is design text, not code.

**If the owner wants a CPLD anyway,** use partition A on an ATF1508AS-7JX84:
- a through-hole PLCC-84 socket (buy two spares of each)
- a keyed 2 × 5 JTAG header, with pull-ups enabled and TCK pulled down
- GCLR on the board reset
- `output_fast` set on every output
- the WE terms kept in a GAL
- the budget run again from the fit report
- the flow in section 6c

**Decisions only the owner can make:**
1. Whether to change line 8 ("CPLDs are not"), and whether a PLCC in a through-hole socket satisfies line 7.
2. Whether the toolchain may depend on Wine: in a container, on CI, or on the Mac.
3. The partition, and whether the clock-term GAL stays dedicated or takes the SRAM WE terms.
4. Whether to ship at 28 MHz (or keep WE in a GAL), and whether to fit the P4 and P5 provisions for the VIA chip-select hold.
5. The programmer hardware: an FT232H with OpenOCD, or a built Little ATF Programmer.
6. Whether post-fit simulation plus readback may replace D8's fuse-level check.

## Limits of this spike

- **No fitter was run.** The pin counts, macrocell and product-term estimates, and timing are hand-made from the datasheets. A real fit may need cascade or foldback (+0.8 ns or +4 ns), or may fail. The fitter has known internal errors.
- **Unverified claims:**
  - Microchip's "In Production" status (the page refused the fetch).
  - The "obsolete" listings at Arrow and DigiKey.
  - The 3M 84-pin socket's last-time-buy.
  - teknoman117/open-atf15xx (404).
  - Whether 32-bit Wine runs in an amd64 container on Apple silicon.
  - Rosetta's timeline (secondary sources).
  - The FT232H's 5 V tolerance (secondary).
  - The ByteBlaster header pinout (from memory).
  - Whether prjbureau's ATF1504AS and ATF1508AS SVF programs a real part (the project marks it untested).
- **The ATF1508AS sheet is the 2005 revision.** The 2014 revision was refused, so its AC table and ordering codes should be checked against the newer one.
- **The 6502.org thread** on programming the ATF150x with OpenOCD (t=7920) and Steckschwein's CPLD post didn't load, so their experience isn't included.
- **The "buried register → pin" delay** (9.5 ns at -7) is my sum along the datasheet's timing model, not a printed figure.
- **The budget variants** live only in the scratch script. Nothing under `checks/` was changed.
