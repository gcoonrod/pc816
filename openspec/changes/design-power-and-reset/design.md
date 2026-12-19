# Design: power, reset and connector protection

Source tags follow `docs/vdp-uart-guide/README.md`. Citation keys are defined in `parts/sources.md` and the guide's `sources.md`. This change adds `TI-LM2676`, `TI-LM2678`, `TR-TSR3`, `MX-DS1813`, `TI-TL7705A`, `MC-MCP130` and `TI-MAX232E`, and a key for each part the parts spike chose or rejected (task 2). The spike is [research/2026-12-19-power-parts-spike.md](../../../research/2026-12-19-power-parts-spike.md). "Arch D*n*" and "GAL D*n*" mean decisions of the archived designs [define-system-architecture](../archive/2026-12-18-define-system-architecture/design.md) and [write-gal-equations](../archive/2026-12-18-write-gal-equations/design.md). The requirements are in this change's `specs/`. Motivation is in `proposal.md`.

## Context

- **The supply floor is 4.75 V.** The timing budget's `vcc_min` is 5 V − 5%, which the W65C22S's figures require [WDC-VIA p. 43]. The VDP's VCC range is 4.75–5.25 V [TI-9118 p. 4-1]. Every check so far assumes this floor.
- **What the GAL change left open** (GAL D1, D4; `logic/README.md`):
  - The 74HCT14's gates 4–6 are spare. Their inputs are tied to ground until this change.
  - The boot GAL latches the image switches on RSTCLK's rising edge. GAL D1's risks ask for that edge to come from a Schmitt output.
- **What other specs already require:**
  - `expansion-slot` already buffers every slot signal through about 33 Ω, /RESET included.
  - `keyboard-controller` already has the controller pull the supervisor's input through an open-drain output, and keeps the controller out of the system reset.
- **The CF card** sits on the I/O bus (arch D10), with -IORD and -IOWR buffered by spare ACT245 channels (harden L2, L6). Its socket is on the back panel [decided: owner].
- **Parts that can't be replaced:** the TMS9118, the TL16C550A and the TMS4416s.

## Goals / Non-Goals

**Goals:**
- Choose every part between the barrel jack and the +5 V rail, and every part between the supervisor and each reset pin, so the schematic change can draw them.
- Prove the budget: current, voltage drop, regulator heat and input current, each figure with its source.
- Find out early whether the LM2676's support parts can be bought in through-hole form, and fall back to the Traco module before the schematic, not after.

**Non-Goals:**
- **Footprints, placement and copper.** These belong to the schematic and layout changes. Placement rules that the supply needs are stated in D10 for those changes to follow.
- **ESD protection on the PS/2 data lines, the parallel port and the video output.** The PS/2 lines and the parallel port end at the ATmega4809 and a W65C22S, which are still made. The composite output's clamp diodes go to the composite-video change.
- **The firmware's waits.** The RTC wait and the CF card's 8-bit mode are recorded as rules for the firmware changes (proposal, out of scope).

## Decisions

### D1. The power chain

```
 12 V 2 A adapter
      |
 [barrel jack PJ-002AH, 5.5 x 2.1, centre +]
      |
 [polyfuse RUEF250, 2.5 A] --> [toggle switch, 5 A at 28 V DC] --> [SB540 Schottky, series]
      |
 [input caps: 1000 uF 35 V, >= 1.75 A RMS]
      |
 [LM2678T-5.0 buck, clip-on heatsink] -- ON/OFF pin open
      |
      +--> +5 V main rail (board, ~2.4 A max) --+--> [ferrite] --> VDP and video transistor
      |                                         +--> DS1813-5, power LED
      +--> [polyfuse RUSBF075, 0.75 A] --> both PS/2 ports' +5 V
      +--> [polyfuse RUSBF110, <= 0.14 ohm] --> slot +5 V (3 contacts)
```

- **The adapter:** 12 V and 2 A, on a 5.5 × 2.1 mm centre-positive jack [decided: owner; kept, decided: owner, 2026-12-19]. At the budget's full load it supplies about 1.61 A (D3).
  - The jack, a Same Sky PJ-002AH, is rated 5 A and 24 V DC, with a 2.0 mm pin [SS-PJ002AH p. 1]. A 2.1 mm plug on a 2.0 mm pin is the usual pairing, but no source states it, so the adapter's plug is checked on the jack before the PCB order [inference].
  - The input at the regulator is about 11.3 V at full load. That allows up to 0.11 V for the fuse [LF-RUEF p. 1], about 0.36 V for the diode, and the jack's and switch's contacts [inference]. It is well inside the LM2678's 8–40 V [TI-LM2678 p. 1].
  - The highest input is taken as 15 V: a 12 V adapter's tolerance plus its rise at no load [inference]. The capacitors and diodes are sized for it.
- **The order** is fuse, switch, diode. Every part after the jack is then protected by the fuse, and the diode drops no voltage while the switch is off [decided: owner].
- **The switch** is an E-Switch 100SP1T1B1M2QEH toggle, rated 5 A resistive at 28 V DC [ES-100 p. 1]. It stands vertically on PCB pins, and its nut clamps the case wall [inference].
- **The series Schottky,** a Vishay SB540-E3/54 (40 V, 5 A [VS-SB5xx p. 1]), blocks a reversed adapter. At 1.6 A it drops about 0.36 V and dissipates about 0.58 W, typical [VS-SB5xx p. 2; inference]. The bound, from VF ≤ 0.48 V, is 0.77 W [VS-SB5xx p. 1; inference]. That is acceptable from 12 V, and simpler than a MOSFET ideal diode.
- **No input TVS and no 5 V crowbar** [decided: owner]. See the risks.
- **The ON/OFF pin is left open,** which means on: it has a 20 µA internal pull-up, and tying it to the input would exceed its 6 V absolute maximum [TI-LM2678 p. 11]. The power switch does the switching.

### D2. The regulator: an LM2678T-5.0

**How it was chosen.** The owner chose the LM2676T-5.0, with the TSR 3-2450 as the fallback [decided: owner, 2026-12-18]. The parts spike found every LM2676 support part in production and through-hole (D11). But the current budget, from each part's datasheet, came to 3.04 A against the 3 A plan (D3). The owner then chose the LM2676's 5 A sibling, the LM2678T-5.0, and raised the plan to 3.5 A [decided: owner, 2026-12-19].

**The LM2678T-5.0:**
- **Its output** is 4.85–5.15 V from 8 to 40 V in, at 0.1–5 A, over its full junction temperature range [TI-LM2678 p. 5]. That leaves 100 mV for distribution drops and ripple above the 4.75 V floor.
- **Efficiency** is 84% at 12 V in and 5 A out [TI-LM2678 p. 5].
- **Current limit** is 5.75–8.75 A. Switch resistance is 0.12 Ω typical and 0.14 Ω maximum at 25 °C, and 0.225 Ω maximum over temperature. It switches at 225–280 kHz [TI-LM2678 p. 6]. Into a short it folds its frequency back [TI-LM2678 p. 14].
- **Its pinout** in the TO-220-7 is the LM2676's: 1 switch output, 2 input, 3 boost capacitor, 4 ground, 5 no connection, 6 feedback, 7 ON/OFF [TI-LM2678 p. 3; TI-LM2676 p. 3]. An LM2676T-5.0 therefore fits the same footprint.
- **Support parts,** sized at 15 V and 3.5 A [TI-LM2678 p. 15], are the ones the spike chose (its sections 1.1 and "Option 1"):
  - **The inductor:** L41, 22 µH at 5.22 A [TI-LM2678 pp. 17–18]. Use the Bourns 2100LL-220-V-RC toroid if DigiKey or Mouser stocks it; otherwise the Murata 1422311C [decided: owner, 2026-12-19]. The 2100LL is rated 7.5 A and 12 mΩ [BO-2100LL p. 23.3]. The 1422311C is rated 11 A and 14 mΩ, and is unshielded [MU-1400 p. 1].
  - **The output capacitor:** a Nichicon UPM1A222MHD, 2200 µF and 10 V, at most 0.034 Ω at 100 kHz, rated 1.71 A RMS [NI-UPM p. 3]. It matches the table's entry for 5 V and 22 µH, one Nichicon PL C5: 2200 µF, 10 V, 1.71 A [TI-LM2678 pp. 17, 20]. It holds the loop's crossover at 40 kHz or below [TI-LM2678 p. 13].
  - **The input capacitor:** a Nichicon UPM1V102MHD, 1000 µF and 35 V, rated 1.98 A RMS [NI-UPM p. 6]. That covers the datasheet's rule for a 3.5 A load: half the load, 1.75 A, as RMS ripple, and 1.3 times the 15 V input [TI-LM2678 p. 13]. A 0.1–0.47 µF ceramic goes beside it [TI-LM2678 p. 13].
    - The table's entries for 5 V and 22 µH carry about 2.5 A, for example one PL C25, 1200 µF, 63 V, 2.51 A [TI-LM2678 pp. 17, 21]. They appear sized for the LM2678's full 5 A [inference]. The schematic leaves room for a second UPM1V102MHD in parallel, which would match them [inference].

  - **The catch diode:** a Vishay SB540-E3/54, 40 V and 5 A [VS-SB5xx p. 1], the same part as the series diode.
  - **The boost capacitor:** 0.01 µF, 50 V ceramic. The datasheet says 100 nF in its pin table, but 0.01 µF in its text and its design procedure [TI-LM2678 pp. 3, 11, 14, 15]. The schematic follows the procedure.
- **Layout** follows the datasheet's guidance: a broad ground plane, and a short loop through the input capacitor, the switch and the catch diode [TI-LM2678 pp. 11, 26].

- **Status:** Active Production [TI-LM2678 PDF p. 31]. On 2026-12-19 TI listed it in stock, and TME had 176 at $7.43 [inference; web: ti.com, findchips.com].

**Why not the alternatives:**
- **The LM2676T-5.0,** the first choice, is limited to 3 A [TI-LM2676 p. 5], below the budget. It drops into the same footprint if a bring-up measurement shows the board well under 3 A [inference].
- **The adjustable versions:** the LM2676-ADJ's feedback reference alone is 1.174–1.246 V [TI-LM2676 p. 6], about ±3%. With 1% divider resistors that comes to about ±4.5%, against ±3% for the fixed version [inference].
- **A linear regulator from 12 V** would dissipate about 7 V × 3 A ≈ 21 W [inference].
- **The TSR 3-2450:** it is a 3 A module [TR-TSR3 p. 1], so it can't carry the budget either. Its output band is also wider (risks), and it needs an external trim resistor, since its nominal output is 3.0 V, adjustable over 3–6 V [TR-TSR3 p. 1]. Its ripple is 75 mV p-p typical [TR-TSR3 p. 2].

**The fallback, the Traco TSR 3-2450, was not taken** [decided: owner, 2026-12-19]. Its figures, as checked:

- 10–30 V in, 91% efficient at 5 V out [TR-TSR3 p. 1].
- Set accuracy ±2%; line regulation 0.2%; load regulation 0.8%; drift ±0.02 %/K; at most 1,000 µF of load capacitance; current limit 220% typical [TR-TSR3 p. 2].
- Switches at 270–330 kHz [TR-TSR3 p. 3]. Its Remote pin turns it off when shorted to ground, and is left open [TR-TSR3 p. 3].
- Five pins at 1.7 mm pitch: 1 Remote, 2 Vin, 3 GND, 4 Vout, 5 Trim [TR-TSR3 p. 4].
- Full load up to 50 °C ambient, half load at 85 °C [TR-TSR3 p. 1].

### D3. The current budget

The design first estimated "everything else" at 500 mA, for a board of 2.0 A and a total of 2.7 A against a 3 A plan. The parts spike replaced that row with each part's datasheet maximum (its section "The current budget"):

| Load | Current, max | Source |
|---|---|---|
| 5 × ATF22V10C-7 (address, memory, wait-state, I/O select, interrupt) | 5 × 150 = 750 mA | [MC-22V10 p. 4] |
| 3 × ATF16V8C-7 (VIA, boot, clock-term) | 3 × 115 = 345 mA | [MC-16V8C p. 4] |
| TMS9118 | ≤ 275 mA: 1.3 W absolute maximum ÷ 4.75 V, an upper bound | [TI-9118 p. 4-1; inference] |
| CF card | 100 mA | [CF-20 p. 30] |
| DS12885 RTC | 15 mA | [MX-RTC p. 2] |
| The other ICs: CPU, SRAM, flash, VIAs, UART, TMS4416s, ATmega4809, MAX232E, DS1813, the two cans | 348 mA | each part's datasheet; the spike |
| The AC, ACT, ABT and HCT glue | 210 mA | [TI-ACT245 p. 6] and the others; [inference] |
| Charging the nets outside the parts | 129 mA | [inference] |
| Pull-ups held low, the LEDs, the video transistor | 77 mA | [inference] |
| Allowances for the beeper and the parallel port, not yet designed | 115 mA | [inference] |
| **The board** | **about 2.36 A** | |
| Keyboard | 275 mA | [IBM-KBD p. 50] |
| Mouse | 100 mA | [inference] |
| Cartridge | 300 mA | [decided: owner] |
| **Total** | **about 3.04 A, against a 3.5 A plan** [decided: owner, 2026-12-19] | |

- **The budget is a bound.** It counts every bus line switching every cycle and every TTL-driven input high at once. Its largest uncertainty runs the other way: ACT inputs driven at a GAL's 2.4 V high could draw up to about 225 mA more [TI-HCT14 p. 5; inference]. The 3.5 A plan covers that.
- **The input current** at 3.04 A out is about 18.2 W, or 1.61 A at 11.3 V; at the full 3.5 A it is about 1.90 A [TI-LM2676 p. 5; TI-LM2678 p. 5; inference]. The 2 A adapter covers the budget [decided: owner, 2026-12-19].
- **The regulator's heat,** by the spike's method (its sections 1.6 and "Option 1") [inference]:
  - At 3.04 A the worst case is about 1.50 W in the IC: switch resistance 0.225 Ω hot [TI-LM2678 p. 6], switching scaled from TI's efficiency figure, and IQ.
  - With a Boyd 576802B00000G clip-on heatsink, 27.3 °C/W [AA-576802 p. 1], the junction reaches about 96 °C in a 50 °C case. On 4 in² of copper alone, at 45 °C/W [TI-LM2678 pp. 4–5], it reaches about 118 °C, a margin of 7 °C.
  - At 3.5 A the worst case is about 1.91 W: about 108 °C with the heatsink, and 136 °C, over the 125 °C maximum [TI-LM2678 p. 4], on copper alone.
  - **So the regulator stands on its leads with the clip-on heatsink,** and its leads are surrounded by about 4 in² of ground copper. The 45 °C/W figure is for a vertical part with copper around its leads, not for the tab on copper [TI-LM2678 p. 5].
- **The full table,** part by part, goes into `hw/power-and-reset.md` (task 3.1).

### D4. Fused connector power

- **One polyfuse feeds both PS/2 ports.** IBM's own system board protected this line [IBM-CTL p. 1].
  - The keyboard needs +5 V ±10%, 4.5 V or more, at 275 mA [IBM-KBD p. 50]. With a mouse drawing 100 mA and the rail at its 4.85 V minimum, the fuse and its traces may drop at most 0.35 V at 375 mA. The fuse's resistance one hour after a trip must therefore be at most about 0.93 Ω [inference].
  - **The owner first chose 0.5 A** [decided: owner, 2026-12-18], but no 0.5 A part qualifies. The RXEF050 and MF-R050 reach 1.17 Ω after a trip and hold only 0.36 A at 50 °C, and the MF-RHT050 reaches 1.10 Ω [LF-RXEF pp. 2–3; BO-MFR pp. 1, 4; BO-MFRHT p. 1].
  - **The Littelfuse RUSBF075** is used instead [decided: owner, 2026-12-19]. It holds 0.75 A at 20 °C and 0.60 A at 50 °C, trips at 1.30 A, and is at most 0.23 Ω after a trip, so it drops at most 86 mV at 375 mA [LF-RUSBF pp. 1–2; inference]. Its 6 V rating is above the 5.15 V rail [LF-RUSBF p. 1; TI-LM2678 p. 5].
- **The slot's polyfuse** drops at most 50 mV at 300 mA, so its resistance after a trip must be 0.167 Ω or less [decided: owner].
  - **The Littelfuse RUSBF110:** at most 0.140 Ω after a trip, so 42 mV at 300 mA. It holds 1.10 A at 20 °C and 0.92 A at 50 °C, and trips at 2.2 A [LF-RUSBF pp. 1–2; inference].
  - No lower rating is that low in resistance [LF-RUSBF p. 1; LF-RUEF p. 1]. It protects against a short, not against a cartridge that merely overdraws.
  - The 300 mA limit is therefore a contract for cartridge designers (`expansion-slot`), not something the board enforces.
- **The input polyfuse.** The owner first chose about 2 A [decided: owner, 2026-12-18]. At the budget's 1.61 A the best 2 A part, the MF-RHT200/32, falls short: it holds 1.60 A at 50 °C [BO-MFRHT p. 2].
  - **The Littelfuse RUEF250** is used instead [decided: owner, 2026-12-19]. It holds 2.50 A at 20 °C and 1.93 A at 50 °C, trips at 5.00 A, is rated 30 V, and is at most 0.07 Ω after a trip [LF-RUEF pp. 1–2].
  - **The adapter may stop a short first.** A 12 V 2 A adapter is likely to limit its own current below the fuse's trip. The fuse then guards against a larger adapter, and the adapter's own limit stops a short [decided: owner, 2026-12-19].

### D5. The supervisor: a DS1813-5, with the TL7705ACP as the fallback

**The DS1813-5** in TO-92 [decided: owner]:
- **Pinout:** 1 RST, 2 VCC, 3 GND [MX-DS1813 p. 1].
- **Trip point** 4.50–4.75 V, from −40 to 85 °C [MX-DS1813 p. 4].
- **Hold time.** It holds RST low for 100–300 ms after VCC rises past the trip point (tRST), and asserts it within 5 µs of a fall below it, 2 µs typical (tRPD) [MX-DS1813 p. 4].
- **Output.** RST is an open-drain output with an internal pull-up of 3.5–7.5 kΩ, and sinks 10 mA at 0.4 V [MX-DS1813 p. 4]. Its tables are headed VCC 1.2–5.5 V, but the sink current is specified only for VCC ≥ 2.7 V [MX-DS1813 pp. 4–5].
- **As an input,** RST reads low at 0.4 V or less and high at 0.7 × VCC or more [MX-DS1813 p. 4]. The button and the controller must pull it below 0.4 V against the pull-up (logic-level row L27).
- **Manual reset.** The same pin is its pushbutton input. A low of 1 µs or more forces reset, held for 100–300 ms (tPBRST) after the pin is released [MX-DS1813 pp. 2, 4]. So the button and the keyboard controller's Ctrl-Alt-Del share the pin, and bounce only extends the reset.
- **Why this trip point:**
  - The trip point should be as high as possible, but below the regulator's 4.85 V floor, so a healthy supply never trips it. 4.75 V maximum leaves 100 mV.
  - Its minimum, 4.50 V, matches the 74HCT14's lowest rated supply [TI-HCT14 p. 4], so the reset tree is within its ratings at every trip.
  - It also equals the RTC's highest power-fail threshold, VPF 4.0–4.5 V [MX-RTC p. 2]. The CPU is therefore in reset by the time the RTC protects itself.
- **Where it senses.** The DS1813 sits near the regulator's output, where +5 V is at least 4.85 V. At the far end of the rail, up to 100 mV lower, a healthy board could come within its trip band [inference].
- **Lifecycle:** Active, and in stock at DigiKey and Newark on 2026-12-19. Order the DS1813-5+; other variants are going out of production (the spike's section 1.2).

**The fallback, the TL7705ACP** in PDIP-8 [decided: owner], is not needed, since the DS1813-5+ is Active:
- **Thresholds.** VIT− is 4.50–4.60 V at 25 °C only, with 15 mV of hysteresis [TI-TL7705A p. 5].
- **Hold time.** 0.65–2.6 ms per 0.1 µF of CT [TI-TL7705A p. 5]. A 22 µF CT would give 143–572 ms, meeting the specs' 100 ms minimum [inference].
- **Manual reset.** Its RESIN input takes the button and the controller. It needs a pulse of 0.4 µs or more [TI-TL7705A p. 5].
- **Outputs.** They are open-collector, with external pull-ups [TI-TL7705A p. 10]. They are active from about 3.6 V [TI-TL7705A p. 1].
- **Status:** ACTIVE at TI.

**Rejected: the MCP130-475.** Its trip point is 4.50–4.75 V and its hold 150–700 ms [MC-MCP130 p. 2], but it has no manual-reset input that restarts the hold. Ctrl-Alt-Del and the button would then need their own pulse stretcher.

### D6. The reset tree

The 74HCT14's gates 4–6 [decided: owner]. Gate and pin numbers follow `logic/README.md`'s suggestion, and the schematic may swap gates within the package.

```
 reset button --+
                |
 AVR Ctrl-Alt-Del (open drain) --+
                                 |
                       DS1813 RST (open drain, internal pull-up)
                                 |
                          '14 gate 4 (in 9, out 8)
                                 |  RST, high in reset
           +---------------------+---------------------+
           |                     |                     |
       UART MR        '14 gate 5 (in 11, out 10)   '14 gate 6 (in 13, out 12)
                              |  /RESET                  |  /RESET_EXT
          +--------+------+---+----+-------+         +---+----------+
          |        |      |        |       |         |              |
        CPU     VIA 1   VIA 2    VDP    boot GAL   33 ohm         33 ohm
        RESB    RESB    RESB    RESET   pin 1      |              |
                                        (RSTCLK)  slot /RESET    CF -RESET
```

- **Why a tree of Schmitt gates.** The DS1813's output rises through its pull-up, slowly. Gate 4 turns that into one clean edge, and gates 5 and 6 restore the polarity, as gates 2–3 do for NMIB (GAL D4). The boot GAL's clock then rises once per reset (GAL D1's risk).
- **Why the slot and the CF have their own gate.** A cartridge or a CF card that shorts its reset line loads only gate 6, so the CPU, the VIAs, the VDP and the UART still reset and release.
- **The CF's 33 Ω** is the 16th resistor of the CF networks (D8). The slot's 33 Ω is the slot's own series resistor (`expansion-slot`).
- **Levels.** The logic-level audit's new rows (task 4.3) take these figures:

| Net | Driver gives | Receiver needs |
|---|---|---|
| DS1813 RST → gate 4 | ≤ 0.4 V at 10 mA; high through the pull-up, with only input leakage as load [MX-DS1813 p. 4] | switches high at VT+ ≤ 1.9 V and low at VT− ≥ 0.5 V, at 4.5 V [TI-HCT14 p. 5] |
| gate 4 → UART MR | '14 high ≥ 3.84 V at 4 mA, 4.5 V and 85 °C [TI-HCT14 p. 5] | active high, ≥ 1 µs [TI-UART p. 7] |
| gate 5 → RESB | as above | low for ≥ 2 clocks; Schmitt input with an internal pull-up [WDC-816 p. 15] |
| gate 5 → VDP RESET | as above | ≤ 0.8 V for ≥ 3 µs [TI-DM p. 2-5]; released at 3.5–6 V [TI-9118 p. 4-1] |
| gate 5 → VIA RESB | as above | a Schmitt input with a bus holder [WDC-VIA p. 36] |
| gate 5 → boot GAL pin 1 | as above | a clock edge that rises once (GAL D1) |
| gate 6 → CF -RESET | as above, through 33 Ω | active low in True IDE mode [CF-20 p. 28] |

- **The hold time** of 100–300 ms is far past every pin's minimum. It also lets the oscillator and the CF card start before the CPU runs [inference].

### D7. Static straps: BE, ABORTB and the CF card's -OE

- **BE and ABORTB** each get a 10 kΩ pull-up to +5 V. The datasheet gives an internal pull-up only for RDY and RESB [WDC-816 pp. 14, 15], and none in BE's and ABORTB's descriptions [WDC-816 p. 12]. Both need 0.8 × VDD to read high, and leak at most ±0.2 µA [WDC-816 p. 25]. A resistor rather than a tie lets a test clip pull BE low to float the CPU's buses, or pull ABORTB low [decided: design].
- **The CF socket's -OE** is grounded, so a card present at power-up starts in True IDE mode [CF-20 p. 56].
  - A card removed and reinserted with the power on comes back in PC Card ATA mode, until the socket is power-cycled with the card in it [CF-20 p. 56].
  - The socket is on the back panel, so this will happen. The `power-and-reset` spec states it, and the user manual must say "switch off before changing the card".

### D8. Connector protection

- **The CF socket.** Its 16 driven lines get 33 Ω in series: D0–D7, A0–A2, -CS0, -CS1, -IORD, -IOWR and -RESET [decided: owner].
  - They are built as two isolated 8-resistor DIP-16 networks.
  - The resistors limit the current that static on a card's contacts can push into the ACT parts' clamp diodes [inference].
  - IORDY and INTRQ are inputs to the board and keep their pull-up and pull-down (GAL D7).
  - **Timing.** Task 4.4 charged 33 Ω against a card's 50 pF [CF-20 p. 34], 3.2 ns to reach 4.05 V, on every CF path. The tightest, the write data hold, went from 10.5 ns to 7.3 ns, and every CF path passes (`checks/README.md`).
- **The RS-232 port: a MAX232E in place of the MAX232.**
  - The MAX232 is rated 2 kV HBM [TI-MAX232 p. 1]. The MAX232E is rated ±15 kV air-gap and ±8 kV contact discharge (IEC 61000-4-2), and ±15 kV HBM, on its line pins 7, 8, 13 and 14 [TI-MAX232E p. 4].
  - It is pin for pin with the MAX232, and takes the same four 1 µF capacitors [TI-MAX232E pp. 3, 5, 13; TI-MAX232 pp. 1, 3].
  - **Order the MAX232EIN** (PDIP-16, −40 to 85 °C). The MAX232ECN is obsolete [TI-MAX232E p. 16].
  - TI's own suggested upgrade, the MAX202, comes only in SMD packages.
  - Its GND pin joins the ground plane through wide copper and several vias, for ESD [TI-MAX232E p. 14].

- **Connector shells.** Each metal shell is tied to the ground plane at its connector [decided: design]. A discharge to a shell then takes the shortest path to ground and doesn't cross the board through a signal line.

### D9. Sockets and bring-up

- **Machine-pin sockets** for the TMS9118, the TL16C550A, both TMS4416s and the MAX232E [decided: owner].
- **Bring-up order.** The first power-up has those sockets empty. +5 V is measured at the regulator (4.85–5.15 V) and at the far end of the rail, and the button and Ctrl-Alt-Del are checked on a scope. Only then are the obsolete parts fitted. The `board-bring-up` change writes this into its procedure.

### D10. Decoupling, the VDP's branch, placement and the power LED

- **0.1 µF ceramic at every IC,** next to its supply pins [decided: design].
- **The VDP's branch.**
  - The VDP and the video transistor take +5 V through a ferrite, with 10–50 µF across the VDP's supply [TI-9118 p. 4-1], as on rev 2. The TMS4416s stay on the main rail, so their refresh spikes stay off the VDP's supply (guide, `vdp/hardware.md`).
  - The ferrite's DC resistance at 275 mA counts against the 100 mV allowance, so it should be about 0.1 Ω or less [inference].
  - **The ferrite:** a Würth 74276032 sleeve choke, at most 5 mΩ, rated 6 A, 83 Ω at 100 MHz [WE-74276032 p. 1]. It drops 1.4 mV at 275 mA [inference].
- **Placement, for the layout change.** The regulator, its inductor and its input loop sit at the power-entry corner, away from the VDP, its crystal and the composite output.
  - A toroidal or shielded inductor keeps its field local [inference]. That is why the Bourns toroid comes first (D2). If the unshielded Murata is fitted instead, this placement rule matters more.
  - The 225–280 kHz switching [TI-LM2678 p. 6] isn't locked to the 3.58 MHz colour subcarrier, so its harmonics could beat with it [inference]. The `power-and-reset` spec's picture check catches that at bring-up.
  - The heatsink stands 19.05 mm above the TO-220's own height [AA-576802 p. 1]. The enclosure change leaves room for it.
- **A power LED** on +5 V: a Vishay TLLG4400 low-current green LED through 1.2 kΩ, which gives 2.0–2.7 mA across the rail's band and the LED's forward voltage [VS-TLL440 p. 1; TI-LM2678 p. 5; inference].

### D11. The parts spike decides the regulator early

The spike is task group 1 and runs before anything else [decided: owner]. It finds an in-production through-hole part, stocked at a major distributor, for:
- the LM2676T-5.0 itself
- its inductor, from or equivalent to the tables [TI-LM2676 pp. 17–19]
- its output capacitor, matching a table entry's capacitance and ESR
- its input capacitor, rated for ≥ 1.5 A RMS and ≥ 1.3 × the highest input voltage [TI-LM2676 p. 13]
- its 3 A catch Schottky, and the series input Schottky
- the DS1813-5, the MAX232E, the jack, the switch and the three polyfuses

**What the tables name is likely gone.** They name Renco and Pulse inductors, and OS-CON SA, MV-GX, Nichicon PL and Panasonic HFQ capacitors [TI-LM2676 pp. 17, 21–22], which are probably discontinued [inference]. Substitutes are checked by hand against the tables' capacitance, ESR and ripple-current figures. WEBENCH needs a TI login, so the owner runs it if a second opinion is wanted.

**The decision.** If any LM2676 support part has no in-production through-hole substitute that meets those figures, the spike recommends the TSR 3-2450, and the owner decides before task 3 starts [decided: owner].

**The outcome** [decided: owner, 2026-12-19]:
- Every support part was found. The Pulse PE-54041NL that the table names is rated only 3.0 A by Pulse, against the table's 5.22 A [PU-SPM2007 p. 2; TI-LM2676 p. 17], so a Bourns or Murata part replaces it (D2).
- The tables give capacitance, voltage and ripple current, but no ESR [TI-LM2676 pp. 16–17, 21–22]. The chosen output capacitor's impedance, 0.034 Ω at 100 kHz [NI-UPM p. 3], equals a distributor's figure for the PL part it replaces [inference].
- So the TSR 3-2450 fallback was not taken. The current budget then moved the regulator to the LM2678T-5.0 (D2, D3).


## Risks / Trade-offs

- **[No crowbar]** A regulator whose switch fails short would put about 11 V on +5 V and could destroy every part on the board. → The owner accepted this [decided: owner]. The obsolete parts go in only after the supply has been measured (D9), which covers the most likely time for a fault: a mistake in the first build.
- **[No input TVS]** A surge on the adapter's output passes to the regulator's input. → The LM2678 takes up to 40 V [TI-LM2678 p. 1], and the 12 V adapter is regulated. The owner accepted this [decided: owner].
- **[The budget is a bound, not a measurement]** It may overstate the real draw by a wide margin, or, through ΔICC at a GAL's 2.4 V high, understate it by up to about 225 mA [inference]. → The 3.5 A plan covers the second. A measurement at bring-up replaces the bound, and if it shows the board well under 3 A, the LM2676T-5.0 drops into the same footprint (D2).
- **[The adapter, not the fuse, may stop a short]** A 2 A adapter likely limits below the RUEF250's 5 A trip. → Accepted [decided: owner, 2026-12-19]. The spec's scenario allows either, and the fuse still guards against a larger adapter.
- **[The 2 A adapter at the full plan]** At 3.5 A out the board would draw about 1.9 A from the adapter (D3). → The budget's 3.04 A needs about 1.61 A, and the owner kept the 2 A adapter [decided: owner, 2026-12-19].
- **[The inductor's stock]** The Bourns 2100LL-220-V-RC showed no stock at the distributors the spike could read. → The owner checks DigiKey and Mouser. The Murata 1422311C, unshielded, is the fallback (D2, D10).
- **[The trip band lies below the parts' floor]** Between 4.50 and 4.75 V a failing supply runs the parts below their 4.75 V rating without a reset. → A 5% supervisor can do no better, and the regulator holds 4.85 V or more in service. Only a fault reaches that band.
- **[The '14 below 4.5 V]** During power-up and power-down, from 1.2 V, where the DS1813's output becomes valid, to 4.5 V, the 74HCT14 is outside its rated supply [TI-HCT14 p. 4]. → Every other IC is outside its rating there too. CMOS gates keep switching well below their rated supply [inference], and the regulator ramps through this range in milliseconds [inference].
- **[A PS/2 fuse low enough in resistance]** Every 0.5 A polyfuse exceeds 0.9 Ω after a trip (D4). → Resolved: the RUSBF075, 0.75 A [decided: owner, 2026-12-19].
- **[The input fuse derates with heat]** A polyfuse's hold current falls as it warms. → Resolved: the RUEF250 holds 1.93 A at 50 °C against 1.61 A (D4). A PPTC's resistance also rises with heat, by an amount the sheets don't publish [inference], so each fuse has margin rather than passing exactly.
- **[The regulator runs warm]** About 1.5 W worst case at the budget, in a closed printed case (D3). → The clip-on heatsink and copper, and vents in the enclosure change. About 2.7 W in all is dissipated in the power path at 2.7 A (the spike's section 1.6), more at the budget.
- **[The DS1813 may be at end of life]** → Resolved: Active on 2026-12-19 (D5).
- **[Switching noise in the picture]** → D10's placement and filtering, and the spec's solid-screen check at bring-up.
- **[A CF card changed with the power on]** It won't answer in True IDE mode. → Documented in the spec and for the user manual (D7).

## Migration Plan

No board exists yet, so nothing is migrated. The schematic change takes its parts and nets from this design, from `hw/power-and-reset.md` and from `logic/README.md`. The spike's outcome, the LM2678T-5.0 and a 3.5 A plan, is already carried into this design and the `power-and-reset` delta.

## Open Questions

- **The CF socket's other strap pins.** -REG must be high in True IDE mode [CF-20 p. 28]. -WE, -CSEL and the remaining pins are checked and drawn by the schematic change. None of them changes a requirement here.
- **The connectors' footprints** are chosen with the layout. The jack, the switch, the heatsink and the power path's parts are chosen here (D1, D2, D10).
- **The highest input voltage** is taken as 15 V [inference]. An adapter whose no-load voltage exceeds that would need the capacitors and diodes rechecked.
- **The Bourns inductor's stock** is for the owner to check at DigiKey and Mouser (D2).

