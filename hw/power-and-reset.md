# Power, reset and connector protection

**Status:** the hardware record of the change `design-power-and-reset`, for the schematic change to draw from, as it draws the GALs from [logic/README.md](../logic/README.md). The decisions and their reasons are in the change's [design](../openspec/changes/archive/2026-12-19-design-power-and-reset/design.md) ("D*n*" below). The parts research, the current budget's working and every citation checked are in [the parts spike](../research/2026-12-19-power-parts-spike.md). The change `plan-5a-supply` raised the +5 V plan from 3.5 A to 5 A. Its [design](../openspec/changes/archive/2026-12-19-plan-5a-supply/design.md) ("5 A D*n*" below) and [its parts spike](../research/2026-12-19-5a-supply-parts-spike.md) cover the adapter, the input fuse, C1A, the heatsink, the catch diode, the input side and the cooling.

**Sources.** Tags follow `docs/vdp-uart-guide/README.md`. Keys are in [parts/sources.md](../parts/sources.md) and the guide's [sources.md](../docs/vdp-uart-guide/sources.md). Stock figures were read on 2026-12-19 from findchips.com's republished rows and DigiKey's Canadian site. DigiKey's .com site, Mouser and Octopart refused automated requests, so check them before ordering. The arithmetic for the voltage and input budgets is in `/private/tmp/claude-503/s/870766957060/scratchpad/hw/scripts/power_budget.py`, run with `python3 -I`. The input side and the cooling come from `/private/tmp/claude-503/s/870766957060/scratchpad/p5a/scripts/plan5a_tables.py`, also run with `python3 -I`. These scripts and worker C's, below, live in the session's scratchpad, as the spikes' do, and not in the repo. Each figure here gives its inputs beside it, so it can be recomputed without them.

## The power chain

Meets, in `power-and-reset`: "A 12 V input on a barrel jack, with a power switch", "A reversed input does no damage", "The regulator's output is 4.85–5.15 V", "+5 V supplies 5 A". In `expansion-slot`: "Cartridge power", for the slot's fuse.

```
 12 V 4 A adapter, 5.5 x 2.1 mm plug, centre +
      |
 J1  PJ-002AH barrel jack
      |
 F1  RUEF500 polyfuse --> SW1 100SP1T1B1M2QEH toggle --> D1 SB540 (series)
      |
 C1, C1A  2 x UPM1V102MHD 1000 uF 35 V, in parallel  ||  C2 0.1-0.47 uF ceramic
      |
 U1  LM2678T-5.0, bolted to a 529702B02500G heatsink
      |   pin 1 SW --> L1 22 uH --+--> +5 V     D2 SBM1045VSS catch diode, SW to GND
      |   pin 3 CB: 0.01 uF to SW  |           C3 UPM1A222MHD 2200 uF 10 V, at +5 V
      |   pin 7 ON/OFF: open       |
      |                            +--> +5 V main rail (board, about 2.59 A max)
      |                            |      +--> FB1 74276032 --> VDP and video transistor, 10-50 uF
      |                            |      +--> DS1813-5+, power LED
      |                            +--> F2 RUSBF075 --> both PS/2 ports' +5 V
      |                            +--> F3 RUSBF110 --> the slot's +5 V (3 contacts)
      |                            +--> F4 RUSBF075 --> the CF adapter's power header
```

Reference designators here are for reading the document. The schematic change assigns its own.

| Position | Part | Rating that qualifies it | Source | Stock, 2026-12-19 [inference; web: findchips.com, digikey.ca] |
|---|---|---|---|---|
| Adapter | 12 V, 4 A, 5.5 × 2.1 mm plug, centre positive. Not a 5.5 × 2.5 mm plug, which fits the jack's 2.0 mm pin loosely (5 A D8) | supplies 2.95 A at the 5 A plan and 1.83 A at the budget (the input side, below) | [decided: owner, 2026-12-19] | the owner's to buy |
| Jack J1 | Same Sky PJ-002AH | 5.0 A, 24 V DC; 2.0 mm pin; 30 mΩ | [SS-PJ002AH p. 1] | Newark 1,450; TME 1,600 |
| Input fuse F1 | Littelfuse RUEF500 (5 A D6) | holds 5.00 A at 20 °C and 3.85 A at 50 °C; trips at 10.00 A; 30 V; ≤ 0.05 Ω after a trip; 20 AWG leads | [LF-RUEF pp. 1–3] | DigiKey CA 28,041 |
| Switch SW1 | E-Switch 100SP1T1B1M2QEH, SPDT on–on used as on–off, vertical PCB pins, threaded bushing and nut | 5 A resistive at 28 V DC (silver contacts); 10 mΩ | [ES-100 p. 1] | Newark 476 and 184; TME 386; RS 173 |
| Series diode D1 | Vishay SB540-E3/54 | 40 V; 5.0 A; VF ≤ 0.48 V at 5 A; TJ ≤ 150 °C | [VS-SB5xx p. 1] | Newark 4,647; TME 2,361; RS 703 |
| Input capacitors C1 and C1A | 2 × Nichicon UPM1V102MHD in parallel (5 A D7). Alternate: 2 × the shorter UPM1V102MHD6, 16 × 20 mm, 0.034 Ω, 1.77 A each [NI-UPM p. 6], now Not For New Designs at DigiKey; check the MHD6AA first | 1000 µF; 35 V; 1.98 A RMS; ≤ 0.029 Ω at 100 kHz, each. Two carry 3.96 A, against 2.45 A at 5 A | [NI-UPM p. 6] | DigiKey CA 40, with a 23-week lead time: buy both early. The MHD6: 526; the MHD6AA: 748 |
| Input ceramic C2 | 0.1–0.47 µF ceramic, 50 V | beside C1 | [TI-LM2678 p. 13] | commodity |
| Regulator U1 | TI LM2678T-5.0/NOPB, TO-220-7 | 4.85–5.15 V at 0.1–5 A, 8–40 V in, full TJ; current limit 5.75–8.75 A | [TI-LM2678 pp. 1, 5, 6] | TME 176; TI "in stock" |
| Heatsink | Boyd 529702B02500G, bolted to U1's tab with an M3 screw and compound (5 A D4) [decided: owner, 2026-12-19]. Alternate: Wakefield-Vette 647-10ABEP, 8.2 °C/W at 4 W [WV-647 p. 72] | 7.5 °C/W at 4 W and about 8.7 °C/W at 2 W, read from its curve; 25.40 mm tall; 41.91 × 25.40 mm; two solder pins on 25.40 mm centres; a Ø3.17 mm hole 18.29 mm up | [BY-BLC p. 56; inference] | DigiKey CA 4,344 |
| Boost capacitor | 0.01 µF, 50 V ceramic, pin 3 to pin 1 | | [TI-LM2678 pp. 14, 15] | commodity |
| Inductor L1 | Bourns 2100LL-220-V-RC toroid if DigiKey or Mouser has it; otherwise Murata 1422311C [decided: owner, 2026-12-19] | 22 µH (L41 needs 5.22 A [TI-LM2678 p. 17]). Bourns: 7.5 A, ≤ 12 mΩ. Murata: 11 A, ≤ 14 mΩ, unshielded | [BO-2100LL p. 23.3; MU-1400 p. 1] | Bourns: Avnet 0, RS 0, orderable. Murata: Newark 882 |
| Catch diode D2 | Panjit SBM1045VSS, axial DO-201AD (5 A D5) [decided: owner, 2026-12-19]. Alternate: Panjit SBM845LSS, 8 A [PJ-SBM845 p. 1] | 45 V; 10 A, above the 5 A load [TI-LM2678 p. 15] and the LM2678's 8.75 A maximum current limit [TI-LM2678 p. 6]; VF ≤ 0.47 V at 10 A; 38 °C/W; TJ ≤ 150 °C | [PJ-SBM1045 p. 1] | DigiKey CA 3,439 |
| Output capacitor C3 | Nichicon UPM1A222MHD. Alternate: the UPM1A222MHD6, 0.039 Ω, 1.60 A [NI-UPM p. 3] | 2200 µF; 10 V; 1.71 A RMS; ≤ 0.034 Ω at 20 °C and 0.068 Ω at −10 °C, 100 kHz. Matches the table's PL C5 [TI-LM2678 pp. 17, 20] | [NI-UPM p. 3] | Newark 29; Unikey 30. Thin: buy early. The MHD6: Unikey 656 |
| PS/2 fuse F2 | Littelfuse RUSBF075 | holds 0.75 A at 20 °C and 0.60 A at 50 °C; trips at 1.30 A; 6 V; ≤ 0.23 Ω after a trip | [LF-RUSBF pp. 1–2] | DigiKey 6,699 |
| Slot fuse F3 | Littelfuse RUSBF110 | holds 1.10 A at 20 °C and 0.92 A at 50 °C; trips at 2.2 A; 16 V; ≤ 0.140 Ω after a trip | [LF-RUSBF pp. 1–2] | DigiKey 561, 17 weeks. Backup: RUEF135 (0.13 Ω, 30 V [LF-RUEF p. 1]), DigiKey 25,911 |
| CF adapter fuse F4 | Littelfuse RUSBF075, as F2 (`design-board-periphery` D13) | as F2 | [LF-RUSBF pp. 1–2] | as F2 |
| VDP ferrite FB1 | Würth 74276032 sleeve choke | ≤ 5 mΩ; 6 A for a 40 K rise; 83 Ω at 100 MHz | [WE-74276032 p. 1] | Newark 1,247 |
| Supervisor | Maxim (ADI) DS1813-5+, TO-92 | see "Reset" | [MX-DS1813 p. 4] | DigiKey 1,452; Newark 415 |
| Power LED | Vishay TLLG4400, 3 mm green, with 1.2 kΩ 1% ¼ W | see "Sockets, decoupling and placement" | [VS-TLL440 p. 1] | Newark 40,954 |

- **The order** is fuse, switch, diode (D1). The diode blocks a reversed adapter, passing at most its leakage, 0.5 mA at 40 V and 25 °C [VS-SB5xx p. 1].
- **ON/OFF is left open,** which means on. Its internal pull-up is about 20 µA, and it must not see more than 6 V [TI-LM2678 p. 11].
- **The highest input** is taken as 15 V [inference]. C1's 35 V is more than 1.3 × 15 V, and the diodes' 40 V and 45 V are more than 2.5 times it [TI-LM2678 p. 13; VS-SB5xx p. 1; PJ-SBM1045 p. 1].
- **Check the adapter's plug on the PJ-002AH before the PCB order.** Many 12 V 4 A adapters have a 5.5 × 2.5 mm plug, which fits the 2.0 mm pin loosely [SS-PJ002AH p. 1; inference]. Buy one with a 5.5 × 2.1 mm plug. That is the usual pairing for a 2.0 mm pin, but no source states it [inference].

## The current budget

Each part's maximum supply current from its datasheet, at 5.25 V and the frequency it sees on this board (D3). Worker C's method, figures and part inventory are in the spike's section "The current budget", and the script is `/private/tmp/claude-503/s/870766957060/scratchpad/budget/scripts/budget.py`. In short [inference]:
- **The glue:** ICC max + (inputs at TTL levels) × ΔICC + Σ CPD × VCC × f per switching channel.
- **The nets outside the parts** are charged in a row of their own: 50 pF on a bus line, 20 pF point to point.
- **Rates:** 32 MHz on the clock path, 8 MHz on PHI2, 4 MHz on a bus line.
- **Every channel switches at its highest rate at once,** so the result is a bound.

### The ICs and the glue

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

### Pull-ups held low, the LEDs and the video output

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

### The periphery's rows (`design-board-periphery`)

These replace the power change's two allowances, 100 mA for the beeper and 15 mA for the parallel port. The working is in [board-periphery.md](board-periphery.md), section "The current budget's new rows".

| Load | Condition | mA | Source |
|---|---|---|---|
| LM386N-1 at full volume | IQ 8 mA, plus a square wave's peak, about 1.69 V into the speaker's 6.8 Ω minimum | 256.2 | [TI-LM386 pp. 5, 6; SS-CMS40558N p. 1; inference] |
| The parallel port | the '245, '125 and second '14 with their ΔICC, their pull-ups held low, and the cable | 55.7 | [TI-HCT245 p. 5; TI-HCT125 p. 5; TI-HCT14 p. 5; inference] |
| The second MAX232EIN | 10 mA, plus one loaded driver | 14.7 | [TI-MAX232E p. 5; inference] |
| The CF adapter's activity LED | taken as 10 mA | 10.0 | [MESA-CFADPT p. 1; inference] |
| The panel's power LED, on its own 1.2 kΩ | any LED of 1.6 V or more | 3.0 | [inference] |
| The user LED, above its 2 mA row below | the same | 1.0 | [inference] |
| D7's 10 kΩ pull-down at the IDE header | driven high | 0.5 | [T13-ATA6 p. 13] |
| **The periphery** | | **341.0** | |

### The total

| Load | Current, max (mA) | Source |
|---|---|---|
| 5 × ATF22V10C-7 (address, memory, wait-state, I/O select, interrupt) | 750 | [MC-22V10 p. 4] |
| 3 × ATF16V8C-7 (VIA, boot, clock-term) | 345 | [MC-16V8C p. 4] |
| TMS9118: 1.3 W absolute maximum ÷ 4.75 V, an upper bound | 275 | [TI-9118 p. 4-1; inference] |
| CF card | 100 | [CF-20 p. 30] |
| DS12885 RTC | 15 | [MX-RTC p. 2] |
| The other ICs, from their datasheets | 348.1 | the ICs table |
| The glue | 210.1 | the ICs table; [inference] |
| Charging the nets | 129.4 | [inference] |
| Pull-ups held low | 27.2 | as above |
| LEDs | 7.0 | [decided: design; inference] |
| Video transistor | 43.1 | [inference] |
| The periphery: the LM386, the parallel port, the second MAX232EIN, the CF adapter's LED, the panel's LEDs, D7's pull-down | 341.0 | the periphery's rows; [inference] |
| **The board** | **2,590.8, about 2.59 A** | |
| Keyboard | 275 | [IBM-KBD p. 50] |
| Mouse | 100 | [inference] |
| Cartridge | 300 | [decided: owner] |
| **Total** | **3,265.8, about 3.27 A, against the 5 A plan** [decided: owner, 2026-12-19] (`plan-5a-supply`) | |

- **Recomputed** from the unrounded figures by worker C's script, rerun on 2026-12-19: board 2,364.8 mA, total 3,039.8 mA. The tables show each row rounded to 0.1 mA, so their rows sum to within 0.3 mA of these. `design-board-periphery` then took out the 115 mA of allowances and added its 341.0 mA of rows: board 2,590.8 mA, total 3,265.8 mA.
- **Within the plan:** 3.27 A ≤ 5 A, with 1,734 mA to spare. The plan was 3.5 A until `plan-5a-supply`; the loads didn't change [decided: owner, 2026-12-19]. *(+5 V supplies 5 A.)*
- **The largest uncertainty adds current.** ACT inputs driven at a GAL's 2.4 V high could draw up to about 225 mA more than the ΔICC counted here [TI-HCT14 p. 5; inference]. If the two SRAMs also drew their 60 mA minimum-cycle figure instead of the 30.4 mA interpolated to 8 MHz, that would add 59 mA [AM-SRAM p. 3; inference]. Both together would give about 3.55 A, which still leaves about 1.45 A of the plan. That needs every bound to hold at once, the GAL rows' 15 MHz figure included, so bring-up step 15's measurement settles it [inference].
- **The largest single entry** is the GAL rows, 1,095 mA. They are taken at 15 MHz with the outputs open [MC-22V10 p. 4; MC-16V8C p. 4], so they overstate the seven GALs that aren't clocked.
- **Not counted,** but each would add to the board if a later change adopts it:
  - A second slot control package, about +1.9 mA.
  - UART activity LEDs, about +10 mA [inference].
- **Open counts** the schematic change settles are listed in the spike: the slot buffers, the I/O data buffer's DIR, the UART's clock, the pull-up values and the TMS4416s' speed grade.

## The voltage budget

Meets, in `power-and-reset`: "Every IC sees 4.75–5.25 V", "The PS/2 ports' power is fused", "The VDP's supply is filtered". In `expansion-slot`: "Cartridge power".

**The rail's low point.**
- **The regulator's floor** is 4.85 V at every load to 5 A, every input from 8 to 40 V and every junction temperature [TI-LM2678 p. 5].
- **The ripple** is about 0.85 A p-p at 15 V in, 225 kHz and the inductor sagged to about 17.9 µH, at 3.04 A or 3.5 A, either side of the budget's 3.27 A [TI-LM2678 p. 6; BO-2100LL p. 23.3; inference]. That is under the 30% the datasheet's tables assume [TI-LM2678 p. 13].
- **C3's impedance** turns that into a low excursion of 14 mV at 20 °C and 29 mV at −10 °C [NI-UPM p. 3; inference]. The budget takes 29 mV.
- **So the rail's low point is 4.821 V** at the regulator. Its high point is 5.15 V + 29 mV = 5.179 V, under 5.25 V.

| Point | Drop before the copper | Level before the copper | Must be | Left for copper and contacts |
|---|---|---|---|---|
| Any IC on the main rail | ripple 29 mV | 4.821 V | ≥ 4.75 V [WDC-VIA p. 43; TI-9118 p. 4-1] | **71 mV**, regulator to the farthest IC, +5 V and ground together |
| The VDP, behind the ferrite | ripple 29 mV; ferrite 5 mΩ × 275 mA = 1.4 mV [WE-74276032 p. 1] | 4.820 V | ≥ 4.75 V [TI-9118 p. 4-1] | **70 mV** |
| Each PS/2 port's +5 V pin | ripple 29 mV; F2 0.23 Ω × 375 mA = 86 mV [LF-RUSBF p. 1] | 4.735 V | ≥ 4.5 V [IBM-KBD p. 50] | **235 mV**, at 375 mA |
| The slot's +5 V contacts | ripple 29 mV; F3 0.140 Ω × 300 mA = 42 mV [LF-RUSBF p. 1] | 4.779 V | ≥ 4.75 V (`expansion-slot`) | **29 mV**, about 97 mΩ at 300 mA |

- **The fuses are taken at their resistance one hour after a trip,** the highest the datasheets give [LF-RUSBF p. 1]. A PPTC's resistance also rises as it warms, by an amount the sheets don't publish [inference].
- **The slot is the tight one.** Its 29 mV covers the board's copper from the regulator to the slot and the slot's three +5 V contacts in parallel, at 300 mA. The layout change routes the slot's +5 V as a short, wide feed from F3 [inference].
- **The main rail's 71 mV** covers about 2.59 A. That is about 27 mΩ of +5 V and ground path to the farthest IC, which needs a ground plane and a +5 V pour or wide traces [inference]. Bring-up step 15 measures it.
- **With C3's alternate,** the UPM1A222MHD6 at 0.039 Ω [NI-UPM p. 3], the excursion grows in proportion, to about 33 mV at −10 °C. That takes about 4 mV from each margin, and the slot keeps about 25 mV [inference].
- **Not counted:** switching spikes through C3's inductance, and load transients. The scope at bring-up step 15, with a 20 MHz limit, sees them [inference].
- **This budget is worked at the budget's load.** At the full 5 A plan, L1 sags to about 14.5 µH, the ripple grows to about 1.04 A p-p at 15 V, and C3's low excursion to about 35 mV at −10 °C [BO-2100LL p. 23.3; NI-UPM p. 3; inference]. The copper drop grows with the current too. A change that uses the spare redoes this budget (`plan-5a-supply`, design Non-Goals).

## The input side

Meets, in `power-and-reset`: "The input current is limited by a resettable fuse", and the heat side of "+5 V supplies 5 A".

From [the 5 A spike](../research/2026-12-19-5a-supply-parts-spike.md), section 1.4, by 5 A D9's method.
- **The duty cycle:** D = (Vout + VF2) ÷ (VIN at U1 − I × RDS), with VIN at U1 taken after the drops in F1, J1, SW1 and D1.
- **Inputs:**
  - U1: RDS 0.225 Ω and IQ 6 mA, the maxima, with switching scaled from the power spike's 0.43 W at 3 A [TI-LM2678 p. 6].
  - F1 0.05 Ω [LF-RUEF p. 1]; J1 30 mΩ [SS-PJ002AH p. 1]; SW1 10 mΩ [ES-100 p. 1].
  - D1 0.48 V [VS-SB5xx p. 1]; D2 0.47 V [PJ-SBM1045 p. 1].
  - L1 12 mΩ [BO-2100LL p. 23.3]; C1 and C1A 29 mΩ each [NI-UPM p. 6].
- **Conditions:** the adapter at its lowest, 11.3 V, and the case air at 50 °C.

| Figure | The budget, 3.27 A out | The plan, 5 A out | The part's rating | Source |
|---|---|---|---|---|
| U1's input, and the duty cycle | 10.66 V; D = 0.567 | 10.55 V; D = 0.596 | | [inference] |
| Input power and current, from 11.3 V, and the efficiency from the adapter | 20.7 W, 1.83 A; 81% | 33.3 W, 2.95 A; 77% | the adapter: 48 W, 4 A | [inference] |
| F1's hold at 50 °C | 1.83 A | 2.95 A | 3.85 A | [LF-RUEF p. 2] |
| F1's drop, at its highest resistance | 92 mV | 147 mV | | [LF-RUEF p. 1; inference] |
| C1 and C1A's ripple current: I × √(D(1 − D)) | 1.62 A | 2.45 A | 3.96 A, 1.98 A each at 105 °C | [NI-UPM p. 6; inference] |
| D1's dissipation at its 0.48 V bound, and its junction at 25 °C/W | 0.88 W, 72 °C | 1.42 W, 85 °C | 5.0 A; 150 °C | [VS-SB5xx pp. 1–2; inference] |
| D2's average current, its dissipation at its 0.47 V bound, and its junction at 38 °C/W | 1.42 A, 0.67 W, 75 °C | 2.02 A, 0.95 W, 86 °C | 10 A; 150 °C | [PJ-SBM1045 p. 1; inference] |
| L1's peak current, at 15 V in | 3.71 A | 5.52 A | Bourns 7.5 A; Murata 11 A | [BO-2100LL p. 23.3; MU-1400 p. 1; inference] |
| U1's peak switch current, at 15 V in | 3.71 A | 5.52 A | current limit ≥ 5.75 A | [TI-LM2678 p. 6; inference] |
| J1 and SW1 | 1.83 A | 2.95 A | 5 A each | [SS-PJ002AH p. 1; ES-100 p. 1] |

- **From 12 V** the input is 1.72 A at the budget and 2.75 A at 5 A [inference].
  - D2 then carries more: 1.05 W, with a junction of 90 °C, at 5 A.
  - C1 and C1A's ripple rises a little, to 2.49 A.
  - Every other part carries less.
- **The adapter's margin.** At 5 A it supplies at most 33.3 W, 70% of its 48 W [inference].
  - The 77% here is a bound. It takes U1's and the diodes' worst figures, and it counts D1, F1, J1 and SW1.
  - TI's typical efficiency for the regulator alone, at 12 V and 5 A, is 84% [TI-LM2678 p. 5]. That would be 29.8 W at U1's input [inference].
- **The fuse holds at the full plan.** Its 2.95 A is 31% under its 3.85 A hold at 50 °C [LF-RUEF p. 2; inference]. *(The input current is limited by a resettable fuse: full load; the full plan.)*
- **The adapter, not the fuse, may stop a short.** A 12 V 4 A adapter is likely to limit its own current below F1's 10.00 A trip. F1 then guards against a larger adapter [decided: owner, 2026-12-19]. *(The input current is limited by a resettable fuse: a short behind the fuse.)*
- **C1A is fitted** (5 A D7). Two UPM1V102MHDs match the LM2678's own input-table entries, which carry about 2.5 A [TI-LM2678 pp. 17, 21].
- **The peak switch current at 5 A and 15 V** is 0.23 A under the LM2678's minimum current limit [TI-LM2678 p. 6; inference].
  - TI's nomograph picks a 15 µH inductor at that load, which gives the same ripple [TI-LM2678 pp. 17–18; inference].
  - From the 12 V adapter the margin is 0.30 A [inference].
  - At the budget's load the margin is about 2 A [inference].
- **The power change's figures** took the duty cycle as about 0.49, which understated U1's share of the loss (5 A D9). These figures replace them.

### The regulator's cooling

By the same method. Ambient is the case's internal 50 °C, and the limit is the top of the recommended junction range, 125 °C [TI-LM2678 p. 4].

| Load, from 11.3 V | U1's dissipation | With the 529702B02500G and compound | On about 4 in² of 1 oz copper alone (45 °C/W) | Bare (65 °C/W) |
|---|---|---|---|---|
| 3.27 A, the budget | 1.84 W | 72 °C, at 8.7 + 3 = 11.7 °C/W; margin 53 °C | 133 °C, fails | 170 °C, fails |
| 5 A, the plan | 4.05 W | 92 °C, at 7.5 + 3 = 10.5 °C/W; margin 33 °C | 232 °C, fails | 313 °C, fails |

[TI-LM2678 pp. 4–6; BY-BLC p. 56; inference]

- **The mounting.**
  - U1 stands vertically on its leads, bolted to the 529702B02500G with an M3 screw and compound under the tab.
  - Its leads are also surrounded by about 4 in² of ground copper, 2 oz if the board allows it [TI-LM2678 pp. 5, 26].

  *(+5 V supplies 5 A.)*
- **No insulator.** The tab is at ground [TI-LM2678 p. 3]. The datasheet's 45 °C/W is for a vertical TO-220 with copper around its leads, not for a tab laid on copper [TI-LM2678 p. 5].
- **The heatsink's resistance is read at U1's dissipation.** Boyd's curve gives a 30 °C rise at 4 W and about 17 °C at 2 W [BY-BLC p. 56; inference]. A heatsink is less effective at low power, so the budget's row uses 8.7 °C/W.
- **The totals** add RθJC, 2 °C/W [TI-LM2678 p. 4], and an assumed 1 °C/W for the compound [inference].
- **The tab's rise above the case air** is the heatsink's rise plus the compound's: about 18 °C at the budget's load and about 34 °C at 5 A [inference]. Bring-up steps 17 and 18 measure it.
- **Copper alone fails even at the budget's load,** at 133 °C. The power change's 118 °C at 3.04 A came from its smaller duty cycle (5 A D9).
- **From 12 V,** U1 dissipates 1.78 W at the budget and 3.86 W at 5 A, and runs 1–2 °C cooler [inference].

**Heat into the case** [inference]:

| Load | U1 | D1 | D2 | F1, J1 and SW1 | L1 | C1 and C1A | Total |
|---|---|---|---|---|---|---|---|
| 3.27 A, the budget | 1.84 W | 0.88 W | 0.67 W | 0.30 W | 0.13 W | 0.04 W | about 3.9 W |
| 5 A, the plan | 4.05 W | 1.42 W | 0.95 W | 0.78 W | 0.30 W | 0.09 W | about 7.6 W |

The enclosure change vents for the plan's 7.6 W.

## Reset

Meets, in `power-and-reset`: "Reset is held while +5 V is low", "Manual resets", "One clean edge per reset", "Each reset input gets its level and duration", "Reset lines that leave the board are separate". In `expansion-slot`: "/RESET follows the machine's reset". In `keyboard-controller`: "Ctrl-Alt-Del resets the machine".

### The tree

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

- **Gates.** The CD74HCT14E's gates 4–6, as `logic/README.md` assigns them. The schematic may swap gates within the package.
- **One edge per reset.** The DS1813's RST rises slowly, through its pull-up. Gate 4's hysteresis, at least 0.4 V [TI-HCT14 p. 5], turns that into one clean edge. Gates 5 and 6 restore the polarity, so /RESET and the boot GAL's RSTCLK rise once when reset ends. *(One clean edge per reset.)*
- **A separate gate for the slot and the CF card.** A cartridge or a card that shorts its reset line loads only gate 6, so the CPU, the VIAs, the VDP and the UART still reset and release. Each line has its own 33 Ω: the CF's is the 16th resistor of the CF networks ("Connector protection"), and the slot's is the slot's own series resistor (`expansion-slot`). *(Reset lines that leave the board are separate.)*
- **Levels.** Rows L26–L32 of `logic/README.md`'s logic-level audit check every net here at 4.75 V.
- **Durations.** The hold time, at least 100 ms, is far past every pin's minimum: RESB 2 clocks [WDC-816 p. 15], the VDP's RESET 3 µs [TI-DM p. 2-5] and the UART's MR 1 µs [TI-UART p. 7]. *(Each reset input gets its level and duration.)*

### The supervisor: DS1813-5+

- **Part:** DS1813-5+ in TO-92, which is Active. Pins: 1 RST, 2 VCC, 3 GND [MX-DS1813 p. 1]. A 0.1 µF capacitor sits across VCC and GND.
- **Where it senses.** It sits next to the regulator's output, where +5 V is at least 4.85 V. At the far end of the rail, up to 100 mV lower, a healthy board could come within its trip band [inference].
- **Power-fail reset.**
  - It holds RST low while VCC is below its trip point, 4.50–4.75 V, and for 100–300 ms after VCC rises past it (tRST).
  - It asserts RST within 5 µs of a fall below the trip point, 2 µs typical (tRPD).
  - Its tables are headed VCC = 1.2–5.5 V [MX-DS1813 p. 4], but its sink current is specified only for VCC ≥ 2.7 V [MX-DS1813 p. 5].

  *(Reset is held while +5 V is low; the slot's /RESET follows.)*
- **No external pull-up.** RST has an internal 3.5–7.5 kΩ pull-up, and sinks 10 mA at 0.4 V [MX-DS1813 p. 4]. The datasheet says an external 1 kΩ "may be required in some applications" [MX-DS1813 p. 5]. RST drives only one HCT14 input here, so it isn't fitted, but the schematic may leave a place for it [inference].
- **The trip point** lies below the regulator's 4.85 V floor, so a healthy supply never trips it, and at or above the RTC's power-fail threshold, VPF 4.0–4.5 V [MX-RTC p. 2] (D5).

### Manual reset: the button and Ctrl-Alt-Del

- **The button** is a momentary switch from RST to ground, with no debounce parts. A low of 1 µs or more starts a reset, held for 100–300 ms after the last release (tPBRST) [MX-DS1813 pp. 2, 4], so bounce only extends it. *(Manual resets: a bouncing press.)*
- **The keyboard controller** pulls the same node low through an ATmega4809 pin:
  - The pin's output register holds 0.
  - The firmware makes the pin an output for at least 10 µs, then an input again.
  - It never drives the node high, because the button and the supervisor share it (`keyboard-controller`).
  - The pin must reach the DS1813's 0.4 V low [MX-DS1813 p. 4] against the pull-up, about 1.5 mA: audit row L27.

  *(Manual resets: Ctrl-Alt-Del; Ctrl-Alt-Del resets the machine.)*
- **No series part.** A series resistor or a diode would lift the low above the DS1813's 0.4 V VIL [MX-DS1813 p. 4], so the pin connects directly. That makes the never-drive-high rule a firmware rule, which the `keyboard-controller` spec carries.
- **The controller isn't reset** by the system reset (`keyboard-controller`).

### Static straps

- **BE and ABORTB** each get a 10 kΩ pull-up to +5 V. The datasheet gives an internal pull-up only for RDY and RESB [WDC-816 pp. 12, 14, 15]. Both need 0.8 × VDD to read high [WDC-816 p. 25]: audit row L32. A test clip may pull BE low to float the buses, or ABORTB low. *(The CPU's BE and ABORTB are held inactive.)*
- **The CF card's -OE,** its pin 9 (-ATA SEL in True IDE mode), is grounded on the owner's adapter, a Mesa CFADPT-CS-NT [measured: owner's adapter, 2026-12-19]. So a card in the adapter at power-up starts in True IDE mode [CF-20 pp. 28, 56]. The board has no CF socket: `design-board-periphery` put an IDE header in its place, cabled to the adapter ([board-periphery.md](board-periphery.md), The IDE header and the CF adapter). *(The CF card starts in True IDE mode.)*
- **A card changed with the power on** comes back in PC Card ATA mode. It answers in True IDE mode only after a power cycle with the card in place [CF-20 p. 56]. The adapter's card slot is at the back panel, so the user manual must say "switch off before changing the card".
- **The card's other straps** are the adapter's and the header's. Pin 44, which is -REG in the other modes, must be high in True IDE mode [CF-20 p. 28]. The adapter's W2 and W3 are set to NORmal, and the header's 10 kΩ holds -DMACK, IDE pin 29, inactive, so pin 44 is high either way. W1 makes the card the master, and the header grounds CSEL, IDE pin 28.

## Connector protection

Meets, in `power-and-reset`: "The CF lines pass through series resistors", "The RS-232 driver is rated for IEC 61000-4-2 ESD", "Connector shells are grounded at the connector".

### The CF lines' resistors

The 16 lines the board drives to the IDE header pass through 33 Ω, in two isolated 8-resistor DIP-16 networks beside the header [decided: owner; decided: owner, 2026-12-19]. IORDY (IDE pin 27) and INTRQ (IDE pin 31) are inputs to the board and keep their pull-up and pull-down (GAL D7).

| Network | Resistor | CF line | IDE pin |
|---|---|---|---|
| RN1 | 1 | D0 | 17 |
| RN1 | 2 | D1 | 15 |
| RN1 | 3 | D2 | 13 |
| RN1 | 4 | D3 | 11 |
| RN1 | 5 | D4 | 9 |
| RN1 | 6 | D5 | 7 |
| RN1 | 7 | D6 | 5 |
| RN1 | 8 | D7 | 3 |
| RN2 | 1 | A0 | 35 |
| RN2 | 2 | A1 | 33 |
| RN2 | 3 | A2 | 36 |
| RN2 | 4 | -CS0 | 37 |
| RN2 | 5 | -CS1 | 38 |
| RN2 | 6 | -IORD | 25 |
| RN2 | 7 | -IOWR | 23 |
| RN2 | 8 | -RESET | 1 |

- **Pin numbers** are the IDE header's, the adapter's 40-pin pinout [MESA-CFADPT p. 2]. The schematic may reorder resistors within a network for layout.
- **Timing.** `checks/timing-figures.toml` charges the resistors 4.4 ns on every CF path (`cf_series`): 33 Ω against a card's 50 pF [CF-20 p. 34] and the cable's and the adapter's 20 pF (`cf_cable_pf`), to the 4.05 V a card's CMOS inputs need [CF-20 p. 32]. Every CF path passes. The tightest, the write data hold, has 6.1 ns (`checks/README.md`).
- **Why.** The resistors limit the current that static on a card's contacts, or on the cable, can push into the ACT parts' clamp diodes [inference]. With the driver's own resistance they also damp the cable's ringing [inference].
- **D7's pull-down,** 10 kΩ to ground on the header's side of RN1-8, is the one host pull ATA asks of D7 [T13-ATA6 p. 13] ([board-periphery.md](board-periphery.md), The header).

### The RS-232 driver: MAX232EIN

- **Part:** TI MAX232EIN, PDIP-16, −40 to 85 °C, in a machine-pin socket. The MAX232ECN is obsolete [TI-MAX232E p. 16]. DigiKey had 3,551 and TME 1,267 on 2026-12-19 [inference; web: digikey.ca, findchips.com].
- **ESD.** Its line pins, 7, 8, 13 and 14, are rated ±15 kV air-gap and ±8 kV contact discharge (IEC 61000-4-2), and ±15 kV HBM. Its other pins are rated ±3 kV HBM [TI-MAX232E p. 4]. *(The RS-232 driver is rated for IEC 61000-4-2 ESD.)*
- **Pin for pin with the MAX232.** Only the names differ: DINx for TxIN, DOUTx for TxOUT, RINx for RxIN, ROUTx for RxOUT [TI-MAX232E p. 3; TI-MAX232 p. 3]. The pairs are DIN1 11 to DOUT1 14, DIN2 10 to DOUT2 7, RIN1 13 to ROUT1 12, and RIN2 8 to ROUT2 9 [TI-MAX232E pp. 3, 11].
- **Capacitors.** C1–C4 are 1 µF ceramic. Every electrical table assumes 1 µF [TI-MAX232E pp. 5–6], and up to 10 µF does no harm [TI-MAX232E p. 13]. C3, on VS+, may return to VCC or GND [TI-MAX232E p. 12]. VCC is bypassed with at least 1 µF [TI-MAX232E p. 13].
- **Layout.** Its GND pin joins the ground plane through wide copper and several vias [TI-MAX232E p. 14].
- **Two of them.** The DE-9 carries all of rev 2's lines, so a second MAX232EIN carries DTR, DSR and DCD [decided: owner, 2026-12-19] ([board-periphery.md](board-periphery.md), The serial port).

### Connector shells

Each connector's metal shell is soldered to ground-plane pads next to the connector [decided: design]. A discharge to a shell then takes the shortest path to ground and doesn't cross the board through a signal line. *(Connector shells are grounded at the connector.)*

## Sockets, decoupling and placement

Meets, in `power-and-reset`: "Parts that can't be replaced are socketed", "Every IC is decoupled", "The VDP's supply is filtered", "The regulator doesn't mark the picture", "A power indicator".

### Sockets

The parts that can't be replaced, and the RS-232 driver, go in machine-pin sockets [decided: owner]. *(Parts that can't be replaced are socketed.)*

| Part | Package | Pins | Source |
|---|---|---|---|
| TMS9118 | DIP | 40 | the guide's `vdp/hardware.md`, Pins [measured: rev 1, 2026-11-24] |
| TL16C550A | PDIP | 40 | [TI-UART p. 2] |
| TMS4416, × 2 | DIP (NL package) | 18 | [TI-4416 p. 4-85] |
| MAX232EIN, × 2 | PDIP | 16 | [TI-MAX232E p. 3] |

Other sockets, such as the flash's stacked machine-pin sockets and the clock can's, belong to their own designs (arch D7; harden D3, D8).

### Decoupling

**0.1 µF ceramic at every IC,** next to its supply pins, one per supply pin pair [decided: design]. Every IC in the current budget is counted. *(Every IC is decoupled.)*

| IC | Qty | 0.1 µF each | Total |
|---|---|---|---|
| W65C816S | 1 | 1 | 1 |
| AS6C4008-55 | 2 | 1 | 2 |
| SST39SF040-70 | 1 | 1 | 1 |
| W65C22S | 2 | 1 | 2 |
| TL16C550A | 1 | 1 | 1 |
| TMS9118, plus 10–50 µF on its branch | 1 | 1 | 1 |
| TMS4416 | 2 | 1 | 2 |
| DS12885 | 1 | 1 | 1 |
| ATmega4809: VDD 5 with GND 6, VDD 31 with GND 32, AVDD 17 with GND 18 [MCHP-4809 p. 16] | 1 | 3 | 3 |
| DS1813-5+ | 1 | 1 | 1 |
| ATF22V10C-7 | 5 | 1 | 5 |
| ATF16V8C-7 | 3 | 1 | 3 |
| SN74AC244 | 1 | 1 | 1 |
| SN74ACT74N | 2 | 1 | 2 |
| SN74ABT573AN | 1 | 1 | 1 |
| SN74ACT573N | 3 | 1 | 3 |
| SN74ACT245N: CPU, I/O data, clock and RDY, VIA select, slot data, and the slot control buffer (open count) | 6 | 1 | 6 |
| CD74HCT14E | 1 | 1 | 1 |
| The 32 MHz can, and the 1.8432 MHz can (open count) | 2 | 1 | 2 |
| The CF adapter's power header, after F4 | 1 | 1 | 1 |
| **0.1 µF in all** | | | **40** |

- **Each MAX232EIN** takes at least 1 µF on VCC instead [TI-MAX232E p. 13], plus its four 1 µF pump capacitors.
- **The regulator** takes C1, C1A, C2 and C3 ("The power chain").

**The VDP's branch.** The VDP and the video transistor take +5 V through FB1, with 10–50 µF across the VDP's supply [TI-9118 p. 4-1], as on rev 2. The TMS4416s stay on the main rail, so their refresh spikes stay off the VDP's supply (the guide's `vdp/hardware.md`). FB1 drops 1.4 mV at 275 mA ("The voltage budget"). *(The VDP's supply is filtered.)*

### The power LED

A Vishay TLLG4400, 3 mm green, through 1.2 kΩ 1% ¼ W from +5 V to ground. Its forward voltage is 1.9 V typical and 2.4 V maximum at 2 mA, and its absolute maximum current is 7 mA [VS-TLL440 p. 1]. Across the rail's 4.85–5.15 V [TI-LM2678 p. 5] that gives 2.0–2.7 mA, and 9 mW in the resistor [inference]. *(A power indicator.)*

### Placement rules for the layout change

- **The power-entry corner.** U1 with its heatsink, L1, D2, C1, C1A and C3 sit at the power-entry corner, away from the VDP, its crystal and the composite output (D10).
- **The loop.** Keep the loop through C1 and C1A, U1's switch and D2 short, with a broad ground plane [TI-LM2678 pp. 11, 26].
- **The inductor.** If the unshielded Murata 1422311C is fitted, keep it at least as far from the VDP as the regulator [inference].
- **The heatsink: the Boyd 529702B02500G.**
  - **Size:** it stands 25.40 mm above the board, on a 41.91 × 25.40 mm footprint.
  - **Pins:** two solder pins on 25.40 mm centres, in 2.67 mm plated holes [BY-BLC p. 56].
  - **The lead fit.** U1 bolts to it through its Ø3.17 mm hole, 18.29 mm up [BY-BLC p. 56]. U1's formed leads end 21.59 mm from its tab's hole [TI-LM2678 PDF p. 38]. They then reach 3.3 mm below the board's top surface: through a 1.6 mm board, with 1.7 mm to spare [inference].
  - **For the layout change:**
    - Confirm the board's thickness.
    - Check the footprint against the alternate Wakefield-Vette 647-10ABEP's drawing [WV-647 p. 72].
    - Leave room in the enclosure.
- **D1 and D2** dissipate up to 1.4 W and 1.05 W at the full plan. Keep both away from the electrolytics [inference].
  - **D1, the SB540,** keeps its 9.5 mm leads, which its 25 °C/W assumes [VS-SB5xx p. 2].
  - **D2, the SBM1045VSS,** has the same DO-201AD body and leads as its alternates. Its 38 °C/W is stated without a mounting [PJ-SBM1045 p. 1], so give each lead about 1 in² of copper [ON-80SQ045N p. 2; inference]. Its cathode is the switch node, so keep that copper no larger than that [inference].
- **The voltage budget is worked at the budget's load** ("The voltage budget"). A change that uses the 5 A plan's spare redoes it, and the copper widths with it.
- **The beat.** The 225–280 kHz switching [TI-LM2678 p. 6] isn't locked to the 3.58 MHz colour subcarrier, so its harmonics could beat with it [inference]. Bring-up step 19 checks the picture. *(The regulator doesn't mark the picture.)*

## Bring-up: power and reset

For the `board-bring-up` change to adopt into its procedure. Each step names the requirement scenario it checks. Record each result in the bench log, with the date, the board and the instruments [measured: board, date].

**Before the first power-up**
1. **Inspect.** Every IC position has its 0.1 µF capacitor beside it, wired to its supply and ground pins. Each connector's metal shell is soldered to ground-plane pads next to it. *(Every IC is decoupled; connector shells are grounded at the connector.)*
2. **Empty sockets.** Leave the TMS9118, the TL16C550A, both TMS4416s and both MAX232EINs out of their sockets. *(Parts that can't be replaced are socketed: the first power-up.)*

**The supply, from a current-limited bench supply**

3. **Reversed input.** Apply 12 V of the wrong polarity, limited to 0.5 A, with the switch on. No current flows. *(A reversed input does no damage.)*
4. **Switched off.** Apply 12 V correctly with the switch off. No current flows, and the power LED is dark. *(A 12 V input on a barrel jack: switched off.)*
5. **Light load.** Switch on, still limited to 0.5 A. +5 V at the regulator's output reads 4.85–5.15 V, and the power LED lights. BE and ABORTB read at least 0.8 × +5 V at the CPU's pins, and the CPU drives its address bus. *(A 12 V input: switching on; the regulator's output: light load; a power indicator; the CPU's BE and ABORTB are held inactive: nothing connected.)*
6. **Power-up reset, on a scope.** Trigger on +5 V rising, and check each of these:
   - RST, /RESET and /RESET_EXT stay active from the DS1813's 1.2 V until at least 100 ms after +5 V passes the trip point.
   - The UART's MR is high while RESB is low.
   - RSTCLK at the boot GAL's pin 1 rises once.
   - With a function-test image in the block the image switches select, a logic analyser on the address bus shows the CPU's first fetch, its reset vector, from that block.

   *(Reset is held while +5 V is low: power-up; one clean edge per reset: the image switches are latched once; each reset input gets its level and duration: the UART's polarity; /RESET follows the machine's reset: power-up.)*
7. **The button, on a scope.** Press and release the reset button. /RESET falls once and rises once, at least 100 ms after the release, however the contacts bounce. *(Manual resets: a bouncing press.)*
8. **The controller's line.** With the controller removed or held off, pull its reset pin's node to ground for about 10 µs, with a pulse generator through a clip. The machine resets, as at step 7, and the slot's /RESET falls and rises with RESB. *(Manual resets: Ctrl-Alt-Del, on the hardware side. Step 20 repeats it with the controller's firmware.)*
9. **A supply dip.** Lower +5 V below 4.50 V, for example by lowering the input until the regulator drops out. Every reset line goes active within 5 µs, and stays active until at least 100 ms after +5 V recovers. Between 4.85 and 5.15 V reset is never asserted. *(Reset is held while +5 V is low: a dip in the supply; a healthy supply never resets.)*
10. **Slot reset isolation.** Short the slot's /RESET to ground through a clip, then press the button. The CPU's RESB, both VIAs' RESB, the VDP's RESET and the UART's MR still go active and release. *(Reset lines that leave the board are separate.)*
11. **The VDP's release level.** With +5 V set to 4.75 V, the VDP socket's RESET pin reads 3.5–6 V when reset ends. *(Each reset input gets its level and duration: the VDP's release level.)*

**Fit the obsolete parts**

12. Only after steps 1–11 pass, switch off and fit the TMS9118, the TL16C550A, both TMS4416s and both MAX232EINs.

**Full load, from the 12 V 4 A adapter**

13. **Load.** Switch on from the 12 V 4 A adapter, with a 5.5 × 2.1 mm plug: +5 V comes up and the machine starts. *(A 12 V input on a barrel jack: switching on.)* Load the connectors, then run the board's function test:
    - **The slot:** 300 mA on its +5 V, for example about 16 Ω, 2 W, on a cartridge-edge adapter.
    - **The PS/2 ports:** 375 mA across their +5 V, from a keyboard and a mouse or from resistors.
14. **The regulator at full load.** Add a bench electronic load on +5 V until the regulator delivers 5 A, measured at its output. +5 V at the regulator's output reads 4.85–5.15 V. Remove the bench load. *(The regulator's output: full load.)*
15. **The farthest IC.** A scope on the supply pin farthest from the regulator, with a 20 MHz limit, shows a lowest point ≥ 4.75 V. The VDP's VCC pin reads ≥ 4.75 V. Record the board's measured current against the budget's 2.59 A. *(Every IC sees 4.75–5.25 V; the VDP's supply under load.)*
16. **The connectors.** Each PS/2 port's +5 V pin reads ≥ 4.5 V, and the slot's +5 V contacts read ≥ 4.75 V. *(The PS/2 ports' power: a keyboard and a mouse at full draw; cartridge power: a cartridge at its limit.)*
17. **The input fuse and the heat.** After an hour at full load in the closed case:
    - The input fuse hasn't tripped.
    - The regulator's tab is no more than about 18 °C above the air in the case. That is the rise for the budget's 1.84 W through the heatsink, about 8.7 °C/W at 2 W, and the compound's 1 °C/W [BY-BLC p. 56; inference]. The board's real load may be lower.

    *(The input current is limited: full load.)*
18. **The 5 A soak.** With the board running, add the bench load until the regulator delivers 5 A. Leave it for an hour in the closed case, then record the case air's temperature and the tab's.
    - +5 V at the regulator's output stays within 4.85–5.15 V.
    - The input fuse hasn't tripped.
    - **The tab's rise:** it should be about 34 °C above the case air. Corrected to 50 °C of case air, the junction is 50 °C plus the tab's rise plus 4.05 W × 2 °C/W [TI-LM2678 p. 4]. It must be at most 125 °C, so the rise must be at most about 67 °C [inference].

    *(+5 V supplies 5 A: an hour at 5 A; the input current is limited by a resettable fuse: the full plan.)*
19. **The picture.** The VDP shows a full-screen solid colour on a composite monitor. No bars, ripples or moving patterns are visible. *(The regulator doesn't mark the picture.)*
20. **Ctrl-Alt-Del.** Once the keyboard controller's firmware is loaded, press Ctrl, Alt and Delete on the keyboard, with a scope on the controller's reset pin, RESB and the slot's /RESET:
    - The controller's pin goes low for at least 10 µs, then is released. The node never rises above the level the DS1813's pull-up gives it.
    - RESB and the slot's /RESET fall together, and rise together at least 100 ms later.
    - The controller keeps running. After the BIOS sends a link reset, it reports both devices' status.

    *(Ctrl-Alt-Del resets the machine: a warm reset; the pulse's length. /RESET follows the machine's reset: a reset from the keyboard.)* If the firmware isn't ready at bring-up, the `board-bring-up` change schedules this step for when it is.
21. **The CF card.** Switched on with a card in the adapter, cabled to the IDE header and powered from it, the card answers in True IDE mode at its I/O addresses. A card inserted with the power on answers only after the power is switched off and on. *(The CF card starts in True IDE mode.)*

**Fault tests, with the obsolete parts removed again**

22. **A PS/2 short.** Short a PS/2 port's +5 V to ground. The fuse limits the current. Remove the short, let the fuse cool, and both ports work. *(The PS/2 ports' power: a shorted PS/2 cable.)*
23. **A slot short.** Short the slot's +5 V to ground. The fuse limits the current. Remove it, let the fuse cool, and the slot works. *(Cartridge power: a shorted cartridge.)*
24. **An input short.** Short the regulator's input to ground with the switch on, from the adapter. The fuse, or the adapter's own limit if that is lower, limits the current. Remove the short, let the fuse cool, and the board works. *(The input current is limited: a short behind the fuse.)*

## Traceability

Every requirement in the change's three delta specs, and where it is met.

| Spec | Requirement | Section of this document | Logic-level row or timing path | Bring-up step |
|---|---|---|---|---|
| `expansion-slot` | Cartridge power | The power chain (F3); the voltage budget | — | steps 16, 23 |
| `expansion-slot` | /RESET follows the machine's reset | Reset: the tree and the supervisor | L31 | steps 6, 8, 20 |
| `keyboard-controller` | Ctrl-Alt-Del resets the machine | Reset: manual reset (the hardware side; the firmware is the keyboard-controller firmware's) | L27 | steps 8, 20 |
| `power-and-reset` | A 12 V input on a barrel jack, with a power switch | The power chain (J1, SW1, the adapter) | — | steps 4, 5, 13 |
| `power-and-reset` | A reversed input does no damage | The power chain (D1) | — | step 3 |
| `power-and-reset` | The input current is limited by a resettable fuse | The power chain (F1); the input side | — | steps 17, 18, 24 |
| `power-and-reset` | The regulator's output is 4.85–5.15 V | The power chain (U1) | — | steps 5, 14, 18 |
| `power-and-reset` | Every IC sees 4.75–5.25 V | The voltage budget | — | step 15 |
| `power-and-reset` | +5 V supplies 5 A | The current budget; the input side; the regulator's cooling | — | steps 14, 15, 17, 18 |
| `power-and-reset` | The PS/2 ports' power is fused | The power chain (F2); the voltage budget | — | steps 16, 22 |
| `power-and-reset` | Reset is held while +5 V is low | Reset: the supervisor | L26 | steps 6, 9 |
| `power-and-reset` | Manual resets | Reset: manual reset | L27 | steps 7, 8 |
| `power-and-reset` | One clean edge per reset | Reset: the tree | L26, L28–L30 | step 6 |
| `power-and-reset` | Each reset input gets its level and duration | Reset: the tree | L26–L31 | steps 6, 11 |
| `power-and-reset` | Reset lines that leave the board are separate | Reset: the tree | L31 | step 10 |
| `power-and-reset` | The CPU's BE and ABORTB are held inactive | Reset: static straps | L32 | step 5 |
| `power-and-reset` | The CF card starts in True IDE mode | Reset: static straps | — | step 21 |
| `power-and-reset` | The CF lines pass through series resistors | Connector protection: the CF lines' resistors | the CF paths in `checks/timing.py` (`cf_series`, `cf_cable_pf`) | — |
| `power-and-reset` | The RS-232 driver is rated for IEC 61000-4-2 ESD | Connector protection: the RS-232 driver | — | — |
| `power-and-reset` | Connector shells are grounded at the connector | Connector protection: connector shells | — | step 1 |
| `power-and-reset` | Parts that can't be replaced are socketed | Sockets | — | steps 2, 12 |
| `power-and-reset` | Every IC is decoupled | Decoupling | — | step 1 |
| `power-and-reset` | The VDP's supply is filtered | Decoupling: the VDP's branch; the voltage budget | — | step 15 |
| `power-and-reset` | The regulator doesn't mark the picture | Placement rules | — | step 19 |
| `power-and-reset` | A power indicator | The power LED | — | steps 4, 5 |

Every requirement is mapped. Two have no bring-up step, because they are checked on paper: the CF resistors by the timing script, and the ESD rating by the MAX232EIN's datasheet. "+5 V supplies 5 A" is met on paper by the budget and the cooling, and steps 14, 15, 17 and 18 measure the board against it. `plan-5a-supply` added step 18 and renumbered the steps after it.
