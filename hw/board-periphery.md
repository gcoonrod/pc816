# The board's periphery: audio, video, the ports and the connectors

**Status:** the hardware record of the change `design-board-periphery`, for the schematic change to draw from, beside [power-and-reset.md](power-and-reset.md) and [logic/README.md](../logic/README.md). The decisions and their reasons are in the change's [design](../openspec/changes/archive/2026-12-19-design-board-periphery/design.md) ("D*n*" below). The parts research, the owner's choices and every citation checked are in [the parts spike](../research/2026-12-19-periphery-parts-spike.md).

**Sources.** Tags follow `docs/vdp-uart-guide/README.md`. Keys are in [parts/sources.md](../parts/sources.md) and the guide's [sources.md](../docs/vdp-uart-guide/sources.md). The arithmetic is in `/private/tmp/claude-503/s/870766957060/scratchpad/hw2/periph.py`, run with `python3 -I`. It lives in the session's scratchpad, not the repo, so each figure here gives its inputs beside it.

**Designators** are local to each section, for reading. The schematic change assigns its own. The audio section keeps design D3's R1–R3.

## The audio path

Meets, in `audio`: "The beep sounds from the speaker", "A steady PB7 is silent", "AUDIO_IN is mixed with the beep", "One volume control". In `expansion-slot`: "AUDIO_IN is quiet when unused". The draw is in the budget section below.

```
 VIA 2 PB7 (pin 17) ------ R1 120k ------+
                                         |
 slot B20 AUDIO_IN --+-- C1 1 uF -- R2 22k --+-- N -- C2 1 uF --+-- RV1 10k, top
                     |                   |                      |   wiper --> LM386 pin 3 (+IN)
                  R4 100k             R3 10k                    +-- RV1 bottom, GND
                     |                   |
                    GND                 GND

 LM386N-1:  pin 2 (-IN) GND    pin 4 GND    pins 1 and 8 open: gain 20
            pin 6 (VS) +5 V main rail, with C4 100 uF and C5 0.1 uF to GND at the pin
            pin 7 (BYPASS) -- C3 10 uF -- GND
            pin 5 (VOUT) --+-- C6 470 uF, + at pin 5 --> front-panel pin 7 (speaker +)
                           +-- R5 10 ohm -- C7 47 nF -- GND      front-panel pin 8 (speaker -) GND
```

The pins are the LM386's DIP-8 [TI-LM386 p. 3] and the VIA's DIP-40 [WDC-VIA p. 28]. B20 is the slot's AUDIO_IN contact (`expansion-slot`).

| Part | Value | Rating | Why |
|---|---|---|---|
| R1 | 120 kΩ | 1%, ¼ W metal film | PB7's arm of the divider |
| R2 | 22 kΩ | 1%, ¼ W | AUDIO_IN's arm, and most of its load |
| R3 | 10 kΩ | 1%, ¼ W | to ground at N |
| R4 | 100 kΩ | 1%, ¼ W | holds an empty slot's AUDIO_IN at 0 V |
| C1 | 1 µF | film, 63 V, unpolarised | AUDIO_IN's coupling. Its cartridge side may sit at any DC level from 0 to 5 V |
| C2 | 1 µF | film, 63 V, unpolarised | N's coupling to the trimmer. N sits at 0–0.40 V DC |
| RV1 | 10 kΩ | Bourns 3386P-1-103LF, 0.5 W [BO-3386 PDF p. 1] | the volume |
| C3 | 10 µF | 16 V electrolytic | the bypass, the value in the PSRR test condition [TI-LM386 p. 5] |
| C4, C5 | 100 µF and 0.1 µF | 16 V electrolytic; ceramic | supply decoupling at pin 6 [TI-LM386 p. 17; decided: design] |
| C6 | 470 µF | 16 V electrolytic, + toward pin 5, which sits at about half the supply | blocks DC from the speaker. TI's circuit has 250 µF [TI-LM386 p. 10] |
| R5, C7 | 10 Ω and 47 nF | ¼ W; ceramic or film | the Zobel network. TI's is 10 Ω and 0.05 µF [TI-LM386 p. 10]; 47 nF is the nearest E6 value [decided: design] |

**The levels at the trimmer's top.** Each source's share comes from the divider at N, loaded by RV1 and, at the top of its travel, the LM386's 50 kΩ input [TI-LM386 p. 5]: 10 kΩ ‖ 50 kΩ = 8.33 kΩ. PB7 swings rail to rail into 120 kΩ, so its full swing is the rail's 4.85–5.15 V (`hw/power-and-reset.md`).

| Source | Divider | At the trimmer's top |
|---|---|---|
| PB7's full swing | (R2 ‖ R3 ‖ 8.33 kΩ) ÷ (R1 + R2 ‖ R3 ‖ 8.33 kΩ) = 0.0304 | 0.148–0.157 V peak-to-peak |
| AUDIO_IN, 1 V peak-to-peak | (R1 ‖ R3 ‖ 8.33 kΩ) ÷ (R2 + R1 ‖ R3 ‖ 8.33 kΩ) = 0.166 | 0.166 V peak-to-peak |

- **Within the input range.** The worst case is the first edge after PB7 has rested: a step of 0.157 V, with AUDIO_IN's 0.083 V peak on top, 0.240 V at pin 3. That is inside the LM386's ±0.4 V [TI-LM386 p. 4] with 0.16 V to spare. *(audio: AUDIO_IN is mixed with the beep.)*
- **Full output.** At gain 20, 26 dB typical [TI-LM386 p. 5], the 3.2 V peak-to-peak the LM386 swings into 8 Ω at 5 V [TI-LM386 p. 6; inference] takes 0.16 V at its input. So at full volume PB7 reaches 93–98% of full swing and AUDIO_IN 104%. AUDIO_IN, or both together, clip a little at the top of the trimmer, which harms nothing. *(audio: the beep sounds from the speaker.)*
- **Neither loads the other.** PB7 drives 120 kΩ. A cartridge sees R4 at DC, and R4 ‖ (R2 + R1 ‖ R3 ‖ 8.33 kΩ) = **20.9 kΩ** at audio frequencies, at least the 10 kΩ the slot spec asks. *(expansion-slot: AUDIO_IN is quiet when unused.)*
- **An empty slot is silent.** R4 holds B20 at 0 V, so C1 passes nothing. *(expansion-slot: AUDIO_IN is quiet when unused.)*
- **A steady PB7 is silent.** With PB7 held high, N rests at 5.15 V × R3 ÷ (R1 + R3) = 0.40 V, and C2 blocks it. A floating PB7 drifts low through R1 and R3, since the W65C22S's bus holder sources at most 9 µA [WDC-VIA p. 38]. It then rests, and is silent too. C6 keeps the LM386's half-supply output off the speaker, so no DC current flows through it. *(audio: a steady PB7 is silent.)*
- **The frequencies.** C2 into RV1 turns over at 10.7 Hz, C1 at 6 Hz, and C6 into 8 Ω at 42 Hz. All are far below the beep's 200 Hz. *(audio: the beep sounds from the speaker.)*
- **One volume.** RV1's wiper runs from N's level at the top to ground at the bottom, so one trimmer takes both sources from full output to silence. *(audio: one volume control.)*
- **The speaker** is Same Sky's CMS-40558N-L152: 8 Ω nominal, at least 6.8 Ω at 2 kHz, rated 0.5 W [SS-CMS40558N p. 1]. A full-volume square wave puts about 1.69 V peak across it at 5.25 V, which is 0.36 W into 8 Ω, under its rating [inference].
- **The amplifier** is the LM386N-1/NOPB. The N-4 is excluded, because it needs at least 5 V to run (the spike's section 1.3).

## The composite output

Meets, in `composite-video`: "COMPVID is loaded", "The output drives a 75 Ω monitor", "The jack is clamped", "A video test point".

```
 TMS9118 pin 36 COMPVID --+-- TP1 (with a ground point beside it)
                          |
                          +-- R1 470R -- GND
                          |
                          +-- Q1 2N4401BU base     Q1 collector: the VDP's ferrite branch, after FB1 (power D10)
                                                    Q1 emitter --R2 33R--+-- J RCA centre --+-- D1 1N4148, cathode to +5 V
                                                                         |                  +-- D2 1N4148, anode to GND
                                                                       C1 470 pF            J shell: the ground plane at the jack
                                                                         |
                                                                        GND
```

Pin 36 is COMPVID (the guide's `vdp/hardware.md`). D1's anode and D2's cathode are on the jack's centre pin.

| Part | Value | Rating |
|---|---|---|
| R1 | 470 Ω | 1%, ¼ W. The VDP needs at least 470 Ω [TI-9118 p. 4-5], and TI's figures are measured with 470 Ω ± 5% [TI-9118 p. 4-2] |
| Q1 | onsemi 2N4401BU; alternate 2N3904BU | fT ≥ 250 MHz; hFE ≥ 80 at 10 mA [ON-2N4401 p. 3] |
| R2 | 33 Ω | 1%, ¼ W |
| C1 | 470 pF | C0G ceramic, 50 V |
| D1, D2 | Vishay 1N4148-TAP | CD ≤ 4 pF [VS-1N4148 p. 2] |
| J | Same Sky RCJ-014 | right-angle RCA (D1's table in the design) |
| TP1 | a test point and a ground point | [TI-DM p. 3-8] |

- **The load.** R1 is the 470 Ω the VDP needs [TI-9118 p. 4-5]. The monitor reaches COMPVID only through Q1. *(composite-video: COMPVID is loaded.)*
- **The levels at a 75 Ω monitor.** Take the VDP's typical sync 1.7 V, black 2.1 V and white 3.1 V [TI-9118 p. 4-2]. Subtract Q1's VBE, about 0.71 V at 10–25 mA and 25 °C [ON-2N4401 p. 4]. Then divide by 75 ÷ (33 + 75) = 0.694:

  | Level | At COMPVID | At the monitor |
  |---|---|---|
  | Sync tip | 1.7 V | 0.69 V |
  | Black | 2.1 V | 0.97 V |
  | White | 3.1 V | 1.66 V |
  | **Sync tip to white** | 1.4 V | **0.97 V** typical |

  - **From the VDP's minimum swings,** 0.8 V white to black and 0.32 V black to sync [TI-9118 p. 4-2], the monitor sees at least 1.12 V × 0.694 = **0.78 V**. TI gives no maximum. Both figures lie inside 0.7–1.3 V, and rev 2's identical stage passed every picture test [measured: rev 2, 2026-12-12]. *(composite-video: the output drives a 75 Ω monitor.)*
  - VBE only shifts the DC level, so the swing doesn't depend on it. The alternate 2N3904's higher VBE, about 0.75 V at 25 mA [ON-2N3904 p. 3], lowers every level by about 0.03 V.
- **The transistor meets design D4's figures.** D4 asks for fT ≥ 100 MHz and hFE ≥ 50 at 25 mA. The 2N4401 gives fT ≥ 250 MHz [ON-2N4401 p. 3]. Its hFE is at least 80 at 10 mA and 100 at 150 mA [ON-2N4401 p. 3], so at least 80 between them [inference]. At peak white the emitter carries (3.1 − 0.71) V ÷ 108 Ω = 22 mA, so the base takes at most 0.28 mA from COMPVID.
- **The roll-off.** C1 with 33 Ω ‖ 75 Ω turns over at 14.8 MHz, far above the 3.58 MHz colour subcarrier [inference].
- **The clamp.** D1 and D2 sit at the jack, after R2. Static on the centre pin goes into the rails' decoupling, and R2 and Q1 stand between it and the VDP [inference]. Neither diode's datasheet rates ESD. Their surge ratings are for pulses of 1 µs and longer [VS-1N4148 p. 1; ON-1N4148 p. 2]. *(composite-video: the jack is clamped.)*
  - **Never forward-biased in use.** The signal lies between 0.69 and 1.66 V, well inside the rails.
  - **Their capacitance,** at most 4 pF each, is nothing beside C1's 470 pF.
- **The test point.** TP1 on COMPVID with a ground point beside it lets a scope trigger on sync, one pulse per line, about 63.7 µs apart [TI-DM p. 3-8]. *(composite-video: a video test point.)*

## The parallel port

Meets, in `parallel-port`: every requirement, named below.

| DB-25 pin | Signal | At the pin | Series | Buffer: pin, in → out | VIA 1 pin |
|---|---|---|---|---|---|
| 1 | /STROBE | — | 33 Ω | '125 1A pin 2 → 1Y pin 3 | PB0, pin 10 |
| 2 | D0 | 10 kΩ to +5 V | 33 Ω | '245 A1 pin 2 ↔ B1 pin 18 | PA0, pin 2 |
| 3 | D1 | 10 kΩ to +5 V | 33 Ω | '245 A2 pin 3 ↔ B2 pin 17 | PA1, pin 3 |
| 4 | D2 | 10 kΩ to +5 V | 33 Ω | '245 A3 pin 4 ↔ B3 pin 16 | PA2, pin 4 |
| 5 | D3 | 10 kΩ to +5 V | 33 Ω | '245 A4 pin 5 ↔ B4 pin 15 | PA3, pin 5 |
| 6 | D4 | 10 kΩ to +5 V | 33 Ω | '245 A5 pin 6 ↔ B5 pin 14 | PA4, pin 6 |
| 7 | D5 | 10 kΩ to +5 V | 33 Ω | '245 A6 pin 7 ↔ B6 pin 13 | PA5, pin 7 |
| 8 | D6 | 10 kΩ to +5 V | 33 Ω | '245 A7 pin 8 ↔ B7 pin 12 | PA6, pin 8 |
| 9 | D7 | 10 kΩ to +5 V | 33 Ω | '245 A8 pin 9 ↔ B8 pin 11 | PA7, pin 9 |
| 10 | /ACK | 4.7 kΩ to +5 V | 1 kΩ | '14 5A pin 11 → 5Y pin 10 | CA1, pin 40 |
| 11 | BUSY | 4.7 kΩ to +5 V | 1 kΩ | '14 1A pin 1 → 1Y pin 2 | PB4, pin 14 |
| 12 | PE | 4.7 kΩ to +5 V | 1 kΩ | '14 2A pin 3 → 2Y pin 4 | PB5, pin 15 |
| 13 | SELECT | 4.7 kΩ to +5 V | 1 kΩ | '14 3A pin 5 → 3Y pin 6 | PB6, pin 16 |
| 14 | /AUTOFD | — | 33 Ω | '125 2A pin 5 → 2Y pin 6 | PB1, pin 11 |
| 15 | /ERROR | 4.7 kΩ to +5 V | 1 kΩ | '14 4A pin 9 → 4Y pin 8 | PB7, pin 17 |
| 16 | /INIT | — | 33 Ω | '125 3A pin 9 → 3Y pin 8 | PB2, pin 12 |
| 17 | /SELECTIN | — | 33 Ω | '125 4A pin 12 → 4Y pin 11 | PB3, pin 13 |
| 18–25 | ground | the ground plane | | | |
| shell | | the ground plane at the connector (power D8) | | | |

- **The pinout** is IBM's printer adapter's [IBM-PA p. 7]. All 17 signal pins and the 8 grounds are assigned. Every signal passes a socketed buffer and a resistor, so no VIA 1 pin meets the cable. *(parallel-port: the PC's pinout on a female DB-25; the VIA never meets the cable.)*
- **The chips** are an SN74HCT245N, an SN74HCT125N and a second CD74HCT14E, each in a socket with 0.1 µF at its supply pins (power D8). Their pins: the '245 [TI-HCT245 p. 3], the '125 [TI-HCT125 p. 3], the '14 [TI-HCT14 p. 3], and VIA 1 [WDC-VIA p. 28]. *(parallel-port: each line has its VIA pin.)*
- **The resistors at the pin** sit on the connector's side of the series resistor. The 33 Ω are on the buffer's side of the 10 kΩ, and the 1 kΩ between the 4.7 kΩ and the '14.

**The other connections:**

| Pin | Goes to |
|---|---|
| '245 DIR, pin 1 | VIA 1 CA2, pin 39, with 2.2 kΩ to +5 V (D2) |
| '245 /OE, pin 19 | ground: it always drives one way or the other |
| '125 1/OE, 2/OE, 3/OE, 4/OE: pins 1, 4, 10, 13 | ground: it always drives |
| VIA 1 PB0–PB3, pins 10–13 | 2.2 kΩ to +5 V each, at the '125's inputs (D2) |
| '14 6A, pin 13 | ground. 6Y, pin 12, is left open |
| Supplies | '245: 20 VCC, 10 GND. '125 and '14: 14 VCC, 7 GND |

- **The '245 is turned round.** Its A side faces the cable. DIR high passes A to B, from the cable to the VIA [TI-HCT245 p. 3], so CA2's pull-up makes the data lines inputs while CA2 floats in reset [WDC-VIA pp. 30, 36]. *(parallel-port: the data lines start as inputs.)*
- **The control lines** follow PB0–PB3 at their own level. The pull-ups hold all four high while PB0–PB3 float. *(parallel-port: the control lines start inactive.)*
- **The status lines and /ACK** are pulled up at the pin, then pass 1 kΩ into the '14's Schmitt inputs, whose hysteresis is at least 0.4 V [TI-HCT14 p. 5]. With nothing connected, each pin reads high, so PB4–PB7 read low. *(parallel-port: status inputs have hysteresis and pull-ups.)*
- **The 1 kΩ** limits a fault's current into the '14's clamp diodes. A line held at 12 V drives (12 − 5.25 − 0.7) V ÷ 1 kΩ ≈ 6 mA into one, within the ±20 mA rating [TI-HCT14 p. 4; inference].

**The levels at the cable:**
- **The outputs,** the '245's A side and the '125's Y, give at least 3.84 V at −6 mA and at most 0.33 V at 6 mA [TI-HCT245 p. 5; TI-HCT125 p. 5]. 33 Ω takes 0.2 V of that at 6 mA, leaving at least 3.64 V and at most 0.53 V at the pin. A TTL input needs 2.0 V and 0.8 V [inference]. The '125's sheet prints its low-level row at 5.5 V, likely a table error (the spike's section 1.3).
- **The '245 reading the cable** needs 2.0 V high and 0.8 V low [TI-HCT245 p. 4], TTL's levels.
- **The '14** switches up at 1.9 V at most and down at 0.5 V at least, at 4.5 V [TI-HCT14 p. 5]. So a TTL high of 2.4 V clears VT+ by 0.5 V, and a TTL low of 0.4 V clears VT− by 0.1 V [inference]. Its inputs draw at most ±1 µA [TI-HCT14 p. 5], so the 1 kΩ drops nothing.

**The firmware rules.** The BIOS follows each one. Firmware isn't written in this change.
1. **Set up the controls first.** Write ORB's bits 0–3 high, then set DDRB's bits 0–3. The VIA clears ORB at reset [WDC-VIA p. 36], so setting DDRB first would pulse /STROBE and /INIT low. *(parallel-port: the control lines start inactive.)*
2. **Drive the data lines:** set CA2 low with PCR bits 3–1 at 110 [WDC-VIA p. 13], then write $FF to DDRA. **Read them:** write $00 to DDRA, then set CA2 high with 111. Neither order lets the VIA and the '245 drive PA0–PA7 together [WDC-VIA p. 32]. *(parallel-port: direction changes never fight.)*
3. **The status bits are inverted.** PB4–PB7 read the inverse of BUSY, PE, SELECT and /ERROR. A printer holding BUSY high with the rest low reads PB4 low and PB5–PB7 high. *(parallel-port: each line has its VIA pin.)*
4. **/ACK's fall arrives at CA1 as a rise.** Set PCR bit 0 to 1, a positive active edge [WDC-VIA p. 13], and enable CA1's flag in the IER. One acknowledged byte then sets the flag once and requests one interrupt. *(parallel-port: /ACK interrupts through CA1.)*

## The current budget's new rows

Meets, in `audio`: "The amplifier's draw is budgeted". In `power-and-reset`: "+5 V supplies 5 A", the plan as `plan-5a-supply` set it. These rows replace the power change's two allowances in [power-and-reset.md](power-and-reset.md)'s budget, by its method: each part's maximum at 5.25 V.

| Row | Condition | mA | Source |
|---|---|---|---|
| LM386N-1 at full volume | IQ 8 mA at most, at 6 V [TI-LM386 p. 5]. Plus the peak output current of a full-volume square wave. Its swing is about 3.4 V peak-to-peak at 5.25 V, read from Figure 6-3 [TI-LM386 p. 6], into the speaker's 6.8 Ω minimum impedance [SS-CMS40558N p. 1]. That is 1.69 V ÷ 6.8 Ω = 248 mA | **256.2** | [TI-LM386 pp. 5, 6; SS-CMS40558N p. 1; inference] |
| The parallel port | the table below | **55.7** | the table below |
| The second MAX232EIN | 10 mA unloaded at 25 °C, plus one driver, DTR, into 3 kΩ at its typical 7 V. That is 2.33 mA, which costs about twice that from VCC through the charge pump. Its other driver is unloaded | **14.7** | [TI-MAX232E p. 5; inference] |
| The CF adapter's activity LED | Mesa gives no current or resistor value, so design D12's 10 mA. The owner can refine it by reading the LED's resistor | **10.0** | [MESA-CFADPT p. 1; inference] |
| The panel's power LED | its own 1.2 kΩ from +5 V ("The front-panel header"). An LED of 1.6 V or more at 5.15 V: (5.15 − 1.6) V ÷ 1.2 kΩ | **3.0** | [TI-LM2678 p. 5; inference] |
| The user LED, above the power change's 2 mA row | the same LED and resistor, with PB6 at 0 V: 2.96 − 2.0 mA | **1.0** | [inference] |
| D7's 10 kΩ pull-down at the IDE header | driven high: 5.25 V ÷ 10 kΩ | **0.5** | [T13-ATA6 p. 13] (D13) |
| **The new rows** | | **341.0** | |
| Less the power change's allowances | the beeper's 100 mA and the parallel port's 15 mA | −115.0 | |

**The parallel port's row:**

| Part | Condition | mA | Source |
|---|---|---|---|
| SN74HCT245N | ICC, −40 to 85 °C | 0.08 | [TI-HCT245 p. 5] |
| | ΔICC: 8 inputs × 2.9 mA. Whichever side is the input may sit at a TTL level: the cable's, from an unknown device, or the VIA's, whose guaranteed high is 2.4 V by the N's table [WDC-VIA p. 38] | 23.20 | [TI-HCT245 p. 5; inference] |
| SN74HCT125N | ICC. Its inputs, PB0–PB3, are pulled to the rail when high, so no ΔICC | 0.08 | [TI-HCT125 p. 5; inference] |
| CD74HCT14E | ICC, plus 5 inputs from the cable at 2.4 V × 1.8 mA, TI's worst case | 9.02 | [TI-HCT14 p. 5] |
| CA2's 2.2 kΩ | driven low: 5.25 V ÷ 2.2 kΩ | 2.39 | [decided: design] (D2) |
| PB0–PB3's 2.2 kΩ | all four driven low | 9.55 | [decided: design] (D2) |
| The status and /ACK 4.7 kΩ | all five held low by a printer | 5.59 | [decided: design] (D5) |
| The data 10 kΩ | all eight driven low | 4.20 | [decided: design] (D5) |
| Charging the cable | 13 outputs × (40 pF + 200 pF of cable) × 5.25 V × 0.1 MHz | 1.64 | [inference] |
| **Total** | | **55.7** | |

**The new total:**
- **The board** is 2,364.8 − 115.0 + 341.0 = **2,590.8 mA, about 2.59 A**.
- **With the keyboard, the mouse and a cartridge** it is 3,039.8 − 115.0 + 341.0 = **3,265.8 mA, about 3.27 A, against the 5 A plan** [decided: owner, 2026-12-19]. That leaves 1,734 mA to spare. *(power-and-reset: +5 V supplies 5 A; audio: the amplifier's draw is budgeted.)*
- **The last three rows** came from task 4.3 and 4.5's sections. Each row is rounded to 0.1 mA here; the totals are from the unrounded figures.

**Uncertainties:**
- **The power change's two uncertainties,** +225 mA of ACT ΔICC and +59 mA of SRAM current, would bring the total to about **3.55 A, which still leaves about 1.45 A of the plan**, if every bound held at once [inference]. That case already needs every GAL to draw its 15 MHz figure with its outputs open: 1,095 mA between the eight. The bring-up's measured current (power bring-up step 15) settles it. A 16 Ω speaker would halve the LM386's 248 mA. That remains an option, but the 5 A plan no longer needs it.
- **The LM386's row is a peak.** A square wave sources it for half of each cycle, so the average is about half [inference].
- **The CF adapter's LED** is taken at 10 mA, a guess.

## Reset levels

Meets, in `parallel-port`: "The data lines start as inputs", "The control lines start inactive". In `front-panel`: "The user LED starts dark". In `audio`: "A steady PB7 is silent".

At reset the W65C22S leaves every port pin and CA2 an input, held by a bus holder [WDC-VIA pp. 30, 36]. So each pin this change connects outward gets a safe level, and every safe level is high (D2):

| VIA pin | Drives | Its safe level | How | Driven low by firmware |
|---|---|---|---|---|
| VIA 1 CA2, pin 39 | the data '245's DIR | high: the data lines are inputs | 2.2 kΩ to +5 V | the pull-up costs 2.2 mA |
| VIA 1 PB0–PB3, pins 10–13 | the '125, to /STROBE, /AUTOFD, /INIT and /SELECTIN | high: every control line inactive | 2.2 kΩ to +5 V each | 2.2 mA each |
| VIA 2 PB6, pin 16 | the user LED's cathode, through the front-panel header | high: the LED dark | the LED and its 1.2 kΩ from +5 V (D8) | the LED's current |
| VIA 2 PB7, pin 17 | the LM386's input, through R1 and C2 | either: a steady level is silent | nothing; R1 and R3 let it drift low | — |

- **The bus holder.** The W65C22S's own table gives its bus-holding current as 3–9 µA holding a high and 8–20 µA holding a low [WDC-VIA p. 38, Table 4-2b]. The 1.6 mA at 0.4 V and −200 µA at 2.4 V beside it are the NMOS W65C22N's, in Table 4-2a.
- **The pull-ups beat either.** At 0.4 V, 2.2 kΩ sources (4.75 − 0.4) V ÷ 2.2 kΩ ≥ 1.98 mA. That is more than the W65C22N's 1.6 mA, and about 100 times the W65C22S's 20 µA. With the S part, a floating pin pulled up sits within 2.2 kΩ × 9 µA = 20 mV of the rail.
- **Driving one low** sinks at most (5.25 − 0.4) V ÷ 2.2 kΩ = 2.2 mA, within the 3.2 mA a W65C22S output sinks at 0.4 V [WDC-VIA p. 38].
- **PB6 needs no pull-up.** Its LED and 1.2 kΩ pull the pin up until the LED stops conducting, at about 3 V, and the LED is dark [inference]. *(front-panel: the user LED starts dark.)*
- **The receivers' thresholds** are in the logic-level audit, rows L33–L37 of [logic/README.md](../logic/README.md). The '245's DIR and the '125's inputs need 2.0 V high and 0.8 V low [TI-HCT245 p. 4; TI-HCT125 p. 4]. The W65C22S's own inputs need 0.8 × VDD and 0.2 × VDD [WDC-VIA p. 38], which the HCT outputs meet into the VIA's light load.

## The serial port

Meets, in `serial-port`: "A male DE-9 wired as DTE", "Seven lines at RS-232 levels", "RI is held inactive". In `power-and-reset`: "The RS-232 driver is rated for IEC 61000-4-2 ESD".

Two MAX232EINs, U1 and U2, sit between the TL16C550A and the DE-9, J1, in rev 2's wiring (D6; the guide's `uart/hardware.md`). Every driver and receiver inverts [TI-MAX232E p. 11].

| UART pin [TI-UART p. 2] | MAX232EIN pins [TI-MAX232E pp. 3, 11] | DE-9 pin | Signal | Direction |
|---|---|---|---|---|
| 11, SOUT | U1 11 DIN1 → 14 DOUT1 | 3 | TXD | out |
| 32, ~RTS | U1 10 DIN2 → 7 DOUT2 | 7 | RTS | out |
| 10, SIN | U1 12 ROUT1 ← 13 RIN1 | 2 | RXD | in |
| 36, ~CTS | U1 9 ROUT2 ← 8 RIN2 | 8 | CTS | in |
| 33, ~DTR | U2 11 DIN1 → 14 DOUT1 | 4 | DTR | out |
| 37, ~DSR | U2 12 ROUT1 ← 13 RIN1 | 6 | DSR | in |
| 38, ~DCD | U2 9 ROUT2 ← 8 RIN2 | 1 | DCD | in |
| — | U2 10 DIN2 to ground; 7 DOUT2 unconnected | — | the spare driver | — |
| 39, ~RI, to +5 V | — | 9, unconnected | RI | — |
| — | — | 5 | ground | — |

- **Each line once.** The seven lines and ground take DE-9 pins 1–8, one each, and pin 9 is unconnected. Each UART pin and each MAX232EIN line pin appears once. *(serial-port: a male DE-9 wired as DTE.)*
- **Polarity.** The UART's ~RTS and ~DTR are active low: setting MCR bit 0 forces ~DTR low [TI-UART p. 26]. U2 inverts it, so DE-9 pin 4 goes to a positive RS-232 level, DTR on [TI-MAX232E p. 11]. SOUT idles high, which leaves TXD at the negative level, a mark. *(serial-port: seven lines at RS-232 levels.)*
- **An open input reads inactive.** A receiver whose input is open gives a high output [TI-MAX232E p. 11]. With no cable, ~CTS, ~DSR and ~DCD read inactive and SIN idles at a mark, so no false start bit arrives.
- **~RI** is tied straight to +5 V at the UART, as on rev 2. RI then reads inactive in bit 6 of the modem-status register, and bit 2, TERI, never sets, since it needs RI to change [TI-UART p. 5]. *(serial-port: RI is held inactive.)*
- **The spare driver.** U2's DIN2 is tied to ground, as on rev 2, so its input doesn't float. Its DOUT2 sits at a steady positive level and goes nowhere.
- **The capacitors, for each chip,** all 1 µF ceramic, X7R, 50 V, radial [TI-MAX232E pp. 12, 13; decided: design]:
  - C1 from pin 1 (C1+) to pin 3 (C1−), and C2 from pin 4 (C2+) to pin 5 (C2−)
  - C3 from pin 2 (VS+) to ground. TI allows VCC instead [TI-MAX232E p. 12]
  - C4 from pin 6 (VS−) to ground
  - C5 from pin 16 (VCC) to pin 15 (GND), the bypass, at least 1 µF [TI-MAX232E p. 13]

  That is ten in all. Ceramics need no polarity [TI-MAX232E p. 12]. TI suggests twice the value if the capacitance may sag with temperature [TI-MAX232E p. 13], and 50 V parts lose less of it to the pumps' DC bias than 16 V ones [inference].
- **Layout.** Keep the C1 and C2 traces short. Each GND pin joins the ground plane through wide copper and several vias [TI-MAX232E p. 14]. The two chips sit side by side near J1 (D11).
- **Both chips** are MAX232EINs in machine-pin sockets, each rated ±15 kV air-gap and ±8 kV contact on pins 7, 8, 13 and 14 [TI-MAX232E p. 4]. *(power-and-reset: the RS-232 driver is rated, both chips.)*
- **J1** is a NorComp 182-009-113R531, male, right-angle, with its shell soldered to ground-plane pads at the connector (power D8).

## The PS/2 ports and the UPDI header

Meets, in `keyboard-controller`: "A keyboard port and a mouse port", "The controller is programmed in place".

### The two sockets

Two Same Sky MD-60SM, black: J1 for the keyboard and J2 for the mouse, each labelled on the panel [decided: owner, 2026-12-19]. Their drawing numbers the six pins as the DIN standard does [SS-MDSM p. 3]. Use the footprint for date codes from 03/03/2022 on [SS-MDSM p. 3].

| Mini-DIN pin | IBM's name [IBM-KBD p. 49] | J1, the keyboard | J2, the mouse |
|---|---|---|---|
| 1 | +KBD DATA | KBD_DATA, to the controller | MS_DATA, to the controller |
| 2 | Reserved | unconnected | unconnected |
| 3 | Ground | ground | ground |
| 4 | +5.0 Vdc | +5 V through F2 | +5 V through F2 |
| 5 | +KBD CLK | KBD_CLK, to the controller | MS_CLK, to the controller |
| 6 | Reserved | unconnected | unconnected |
| Shield | Frame Ground | the ground plane, at the socket | the ground plane, at the socket |

- **The mouse** uses the keyboard's pinout [inference; IBM-KBD p. 49 gives the keyboard's].
- **The four lines** go to the ATmega4809, each pulled up to +5 V. The power budget counts four 4.7 kΩ (power D3). They are open-collector lines [IBM-CTL p. 16], so the firmware only pulls a line low or lets it go (the guide's `terminal/keyboard.md`). The controller's design chooses its port pins and confirms the pull-up value.
- **+5 V** for both sockets passes F2, the RUSBF075 in [power-and-reset.md](power-and-reset.md)'s power chain. *(power-and-reset: the PS/2 ports' power is fused.)*
- **Each shield** is soldered to ground-plane pads at its socket (power D8).
- **Every pin is assigned.** Pins 1, 3, 4 and 5 are wired, 2 and 6 are left open, and the shield is grounded, as the `keyboard-controller` delta requires. *(keyboard-controller: a keyboard port and a mouse port.)*

### The UPDI header

J3, a Sullins PREC003SAAN-RC, 1 × 3 at 2.54 mm. Its pins meet pins 2, 3 and 4 of the owner's Microchip Snap or PICkit [decided: owner, 2026-12-19]:

| J3 pin | Signal | Programmer pin [MC-SNAP p. 38; MC-PK4 p. 14; MC-PK5 p. 14] |
|---|---|---|
| 1 | +5 V | 2, VTG: the programmer senses the board's supply |
| 2 | ground | 3, GND |
| 3 | UPDI, the ATmega4809's pin 30 in the 40-pin DIP [MCHP-4809 p. 16] | 4, DAT |

- **Plugging in.** The programmer's connector has more pins than J3. Its pin 1, marked with an arrow, hangs off the end beyond J3's pin 1. So J3's silkscreen marks pin 1 "VTG", and the arrow points away from J3.
- **No pull-up or pull-down.** The ATmega4809 has its own pull-up on UPDI [MCHP-4809 p. 427]. The PICkit guides allow no pull-down and no pull-up under 10 kΩ [MC-PK4 p. 30; MC-PK5 p. 31].
- **The board powers itself.** Programming is done with the board switched on (`keyboard-controller`). A PICkit is set not to power the target, so it doesn't fight the regulator [inference]. *(keyboard-controller: the controller is programmed in place.)*

## The front-panel header

Meets, in `front-panel`: "One keyed header with a fixed pinout", "The reset pins start a manual reset", "LEDs need no resistor at the panel", "The user LED starts dark", "The board runs with nothing connected".

J1, a Sullins SBH11-PBPC-D05-ST-BK: a shrouded 2 × 5 header at 2.54 mm. The shroud's notch takes a 2 × 5 IDC socket's key, so the panel cable fits one way (D8). *(front-panel: one keyed header with a fixed pinout.)*

| Pin | Signal | Board side | Pin | Signal | Board side |
|---|---|---|---|---|---|
| 1 | RESET | the DS1813's RST node: the reset tree's "reset button" input ([power-and-reset.md](power-and-reset.md), Reset) | 2 | ground | |
| 3 | power LED + | +5 V through R1, 1.2 kΩ | 4 | power LED − | ground |
| 5 | user LED + | +5 V through R2, 1.2 kΩ | 6 | user LED − | VIA 2 PB6, pin 16 [WDC-VIA p. 28] |
| 7 | speaker + | the LM386's output capacitor, C6 in "The audio path" | 8 | speaker − | ground, returned beside the LM386 (D11) |
| 9 | unconnected | | 10 | unconnected | |

**The reset pins.** A button from pin 1 to pin 2 pulls RST low. A low of 1 µs or more starts a reset, held for 100–300 ms after the last release, so contact bounce only lengthens it [MX-DS1813 pp. 2, 4]. The node is the one the power change already designed for its button, so the panel adds no part. The chosen button is an E-Switch PS1024ALBLK on the case. *(front-panel: the reset pins start a manual reset.)*

**The LEDs.** Each has its own 1.2 kΩ, 1%, ¼ W on the board. R1 is a second resistor of the power LED's value, not a share of it: the board keeps its own power LED (power D10), so a bare board still shows power, and the two LEDs don't divide one current. Across the regulator's 4.85–5.15 V [TI-LM2678 p. 5]:

| LED | Condition | Current |
|---|---|---|
| The panel's power LED, a Vishay TLLG4400 or like part | VF 1.9–2.4 V [VS-TLL440 p. 1] | (4.85 − 2.4) ÷ 1.2 kΩ = 2.04 mA to (5.15 − 1.9) ÷ 1.2 kΩ = 2.71 mA |
| The user LED, the same LED | PB6 low, 0–0.4 V [WDC-VIA p. 38] | (4.85 − 2.4 − 0.4) ÷ 1.2 kΩ = 1.71 mA to (5.15 − 1.9) ÷ 1.2 kΩ = 2.71 mA |
| Either pair, with any LED of 1.6 V or more | | at most (5.15 − 1.6) ÷ 1.2 kΩ = 2.96 mA |
| Either pair, shorted | 0 V | at most 5.15 V ÷ 1.2 kΩ = 4.29 mA |

- **At most 5 mA.** Even a short across the pins draws 4.29 mA, so any LED wired anode to + lights within a 3 mm indicator's rating [inference]. A resistor dissipates at most 4.29 mA × 5.15 V = 22 mW. *(front-panel: LEDs need no resistor at the panel.)*
- **PB6's sink.** A W65C22S output sinks 3.2 mA at 0.4 V [WDC-VIA p. 38]. PB6 stays within it for any LED of more than 5.15 − 0.4 − 3.2 mA × 1.2 kΩ = 0.91 V, which takes in every visible LED [inference]. The TLLG4400 needs at most 2.71 mA.
- **The user LED starts dark.** During reset PB6 is an input with a bus holder. The LED and R2 pull it up, and once it passes the holder's threshold the holder holds it high, so the LED goes dark ("Reset levels"). *(front-panel: the user LED starts dark.)*
- **The budget** counts the panel's power LED at 3.0 mA, and the user LED at 3.0 mA, 1.0 mA above the power change's 2 mA row ("The current budget's new rows").

**The speaker** takes pins 7 and 8 on its own pair of conductors. Its return goes to ground beside the LM386, not across the board (D11). A full-volume peak of 248 mA ("The audio path") is well within a ribbon conductor [inference].

**Nothing connected.**
- **RST** keeps the DS1813's internal pull-up, 3.5 kΩ at least [MX-DS1813 p. 4], so no reset is held.
- **PB6** floats in its bus holder, which harms nothing.
- **The LM386** sees no load. Its Zobel network, R5 and C7 in "The audio path", keeps it stable [TI-LM386 p. 10; inference].
- **Pins 9 and 10** carry nothing, so no supply reaches the panel cable.

*(front-panel: the board runs with nothing connected.)*

## The slot's contact map

Meets, in `expansion-slot`: "The slot's contact map", "A vertical, top-loading 44-contact card edge", "AUDIO_IN is quiet when unused".

J1 is an EDAC 395-044-520-202: 44 contacts at 2.54 mm, vertical, for a 1.37–1.78 mm board, so a cartridge is 1.6 mm [ED-395 pp. 1, 2]. Row A is a cartridge's component side, with contact 1 at its left end seen from that side, fingers down (D9):

| Contact | Row A | Row B |
|---|---|---|
| 1 | GND | GND |
| 2 | +5 V | /CART_DET |
| 3 | A0 | D0 |
| 4 | A1 | D1 |
| 5 | A2 | D2 |
| 6 | A3 | D3 |
| 7 | A4 | D4 |
| 8 | A5 | D5 |
| 9 | A6 | D6 |
| 10 | A7 | D7 |
| 11 | A8 | GND |
| 12 | A9 | PHI2 |
| 13 | A10 | GND |
| 14 | A11 | /IOSEL |
| 15 | A12 | /RESET |
| 16 | A13 | /IRQ |
| 17 | A14 | /NMI |
| 18 | A15 | /WAIT |
| 19 | RWB | reserved |
| 20 | /ROMSEL | AUDIO_IN |
| 21 | +5 V | +5 V |
| 22 | GND | GND |

- **The count.** 34 signals: A0–A15, RWB and /ROMSEL on row A (18), and /CART_DET, D0–D7, PHI2, /IOSEL, /RESET, /IRQ, /NMI, /WAIT and AUDIO_IN on row B (16). Then 3 × +5 V (A2, A21, B21), 6 × ground (A1, B1, B11, B13, A22, B22) and 1 reserved (B19): 44 in all. PHI2, at B12, has ground on both sides, at B11 and B13. *(expansion-slot: the slot's contact map.)*
- **+5 V** reaches A2, A21 and B21 through F3, the RUSBF110 in [power-and-reset.md](power-and-reset.md)'s power chain.
- **AUDIO_IN, B20,** goes to the audio mixer, whose 100 kΩ holds it at ground when no cartridge drives it ("The audio path"). *(expansion-slot: AUDIO_IN is quiet when unused.)*
- **Where the slot sits:** on the board's top face, beside the slot's bus buffers (arch D14), so a cartridge stands up out of the case. *(expansion-slot: a vertical, top-loading 44-contact card edge.)*

### The key, and a cartridge turned round (for the enclosure change)

**The key.** The socket takes a polarising key between two contacts [ED-395 pp. 1, 2]. EDAC's 345-240-318 goes between contacts 2 and 3 [decided: design], and a cartridge has a matching notch between its fingers 2 and 3, sized from EDAC's drawing [ED-395 p. 2]. Any place but the middle, between 11 and 12, would do. Turned round, the cartridge's notch sits between the socket's contacts 20 and 21, where there is no key. The key then meets the cartridge's solid edge, and the cartridge doesn't go in.

**Without the key,** turned round, a cartridge's contact A*n* meets the socket's B(23 − *n*), and its B*n* meets the socket's A(23 − *n*). Then:
- **+5 V is shorted.** The cartridge's B2, /CART_DET, is tied to ground on the cartridge, and it meets the socket's A21, +5 V. F3 limits the current and trips (power D4).
- **Two address lines are grounded.** The cartridge's grounds at B13 and B11 meet the socket's A10 and A12, A7 and A9, so the slot's address buffer drives them into ground.
- **A cartridge's outputs meet the address bus.** Its D0–D7, at B3–B10, meet the socket's A20 down to A13: /ROMSEL, RWB and A15–A10.

The other +5 V and ground contacts meet like with like, or /CART_DET's pull-up, so nothing else is shorted [inference].

**For the enclosure change.** The case's slot opening is asymmetric, wider on the contact-1 end or with a tab, so a cartridge enters one way only, as D9 asks. The key is the second guard, and F3 is the last. A cartridge's shell should carry the matching shape [inference].

## The IDE header and the CF adapter

Meets, in `ide-port`: "A 40-pin IDE header for the CF adapter", "An empty adapter reads not busy", "The card is the master", "The card's DMA lines stay inactive", "The adapter's power is fused", "The adapter's supply holds up", "The adapter's lines are unterminated", "A short cable". In `power-and-reset`: "The CF card starts in True IDE mode", "The CF lines pass through series resistors", "Reset lines that leave the board are separate".

The owner's Mesa CFADPT-CS-NT (D13) mounts behind the rear panel, with its card slot at a cutout, and joins the board through a 40-way ribbon and a power lead.

### The header

J1, a Sullins SBH11-PBPC-D20-ST-BK: a shrouded 2 × 20 header at 2.54 mm. Pin 20 is pushed out before soldering, or clipped flush, as the key [decided: owner, 2026-12-19]. The pinout is Mesa's [MESA-CFADPT p. 2], the standard IDE one. The series resistors are RN1 and RN2, 33 Ω isolated networks beside J1 ([power-and-reset.md](power-and-reset.md), Connector protection).

| Pin | Signal | Board side | Pin | Signal | Board side |
|---|---|---|---|---|---|
| 1 | -RESET | the reset tree's gate 6, through RN2-8 | 2 | ground | |
| 3 | D7 | I/O bus D7, through RN1-8; R1, 10 kΩ, to ground on J1's side | 4 | D8 | open |
| 5 | D6 | RN1-7 | 6 | D9 | open |
| 7 | D5 | RN1-6 | 8 | D10 | open |
| 9 | D4 | RN1-5 | 10 | D11 | open |
| 11 | D3 | RN1-4 | 12 | D12 | open |
| 13 | D2 | RN1-3 | 14 | D13 | open |
| 15 | D1 | RN1-2 | 16 | D14 | open |
| 17 | D0 | RN1-1 | 18 | D15 | open |
| 19 | ground | | 20 | key | pin removed |
| 21 | DMARQ | open | 22 | ground | |
| 23 | -IOWR | RN2-7 | 24 | ground | |
| 25 | -IORD | RN2-6 | 26 | ground | |
| 27 | IORDY | the wait-state GAL, with its 1 kΩ pull-up (GAL D7) | 28 | CSEL | ground |
| 29 | -DMACK | R2, 10 kΩ, to +5 V | 30 | ground | |
| 31 | INTRQ | the interrupt logic, with its 10 kΩ pull-down (GAL D4) | 32 | -IOCS16 | open |
| 33 | A1 | RN2-2 | 34 | -PDIAG | open |
| 35 | A0 | RN2-1 | 36 | A2 | RN2-3 |
| 37 | -CS0 | RN2-4 | 38 | -CS1 | RN2-5 |
| 39 | -DASP | open | 40 | ground | |

- **Wired as the spec gives it.** D7–D0 on the odd pins 3–17, the seven grounds, the strobes, IORDY, CSEL, -DMACK, INTRQ, A0–A2 and both chip selects, and nothing on D8–D15, DMARQ, -IOCS16, -PDIAG or -DASP. Mesa's names differ: /CSEL0 and /CSEL1 for -CS0 and -CS1, IOCHRDY for IORDY, IRQ for INTRQ, and /DMAACK for -DMACK [MESA-CFADPT p. 2]. *(ide-port: a 40-pin IDE header.)*
- **D7's pull-down,** R1, holds D7 low when no card drives it, as ATA requires of a host, with no pull-up [T13-ATA6 p. 13]. An empty adapter then reads BSY clear. It sits on J1's side of RN1-8 and draws 0.5 mA while D7 is high ("The current budget's new rows"). *(ide-port: an empty adapter reads not busy.)*
- **-DMACK's pull-up,** R2, keeps pin 29 inactive. In NORmal the card's pin 44 is high either way (D13). *(ide-port: the card's DMA lines stay inactive.)*
- **CSEL is grounded,** as ATA requires of a host [T13-ATA6 p. 20]. This adapter leaves pin 28 unconnected [MESA-CFADPT p. 2], so W1 makes the card the master. *(ide-port: the card is the master.)*
- **-RESET** comes from the reset tree's gate 6, which also drives the slot's /RESET, apart from the on-board resets ([power-and-reset.md](power-and-reset.md), Reset). *(power-and-reset: reset lines that leave the board are separate.)*

### The adapter, set up for assembly

| Setting | Value | Source |
|---|---|---|
| Version | CFADPT-CS-NT, unterminated, or a CFADPT-CS with its AC termination removed | [MESA-CFADPT pp. 1, 2; decided: owner, 2026-12-19] |
| W1 | up: master | [MESA-CFADPT p. 2] |
| W2 and W3 | right: NORmal | [MESA-CFADPT p. 2] |
| The card's -ATA SEL, its pin 9 | grounded on the adapter: True IDE mode | [measured: owner's adapter, 2026-12-19; CF-20 p. 28] |
| Jumper orientation | as Mesa draws it: "Power connector on top, CF card facing right" | [MESA-CFADPT p. 2] |

- **Unterminated.** Taking the termination off is work on the adapter, after identifying its parts from the adapter or from Mesa (D13). *(ide-port: the adapter's lines are unterminated.)*
- **True IDE mode.** With -ATA SEL grounded, a card in the adapter at power-up starts in True IDE mode [CF-20 p. 56]. *(power-and-reset: the CF card starts in True IDE mode.)*

**For the enclosure change:**
- **Size:** 2.250 × 2.600 in, 57.2 × 66.0 mm [MESA-CFADPT p. 2].
- **Holes:** four, about 3.2 mm, for M3 or #4 screws [measured: owner's adapter, 2026-12-19]. Their centres are 0.100 in in from each edge, so 2.050 × 2.400 in apart, 52.1 × 61.0 mm [MESA-CFADPT p. 2; inference].
- **The card slot** is on the edge opposite the IDE headers, with a push-button ejector, so the slot faces a rear-panel cutout and the cable leaves inboard [MESA-CFADPT p. 1; inference]. P1 is on a side edge.
- **The cutout** passes a CF card and a finger to the ejector.

### The adapter's power

J2, a TE 171825-4, a vertical 4-pin header at 2.5 mm like a floppy drive's [TE-EIS p. 3]:

| J2 pin | Board side | The lead | The adapter's P1 [MESA-CFADPT p. 2] |
|---|---|---|---|
| 1 | +5 V through F4, a Littelfuse RUSBF075 | position 1 to position 1 | 4, +5V |
| 2 | ground | position 2 to position 2 | 3, GND |
| 3 | ground | position 3 to position 3 | 2, GND |
| 4 | open | position 4 to position 4 | 1, KEY: no pin |

- **The lead** has a TE 171822-4 housing at each end, with 170204-1 contacts on 20 AWG wire [TE-EIS p. 2], wired straight, like a PC's floppy cable. A PC's floppy plug carries +5 V on its pin 1 and +12 V on its pin 4 [IN-ATX12V p. 39]. Plugged onto P1, the plug's pin 1 meets P1's pin 4 and its pin 4 meets the key, so the lead's +5 V reaches P1's pin 4. The owner's meter check found P1's pin 4 joined to the card's VCC, and pins 2 and 3 to ground [measured: owner's adapter, 2026-12-19]. Each housing's latch ramp sets which way it goes on.
- **J2's pin 4 is open,** so a plug turned round puts J2's +5 V on nothing at P1, and the adapter just gets no power [inference].
- **F4** holds 0.75 A at 20 °C and trips at 1.30 A [LF-RUSBF pp. 1–2]. It is a fourth fuse beside the power chain's F2, the same part. A short in the lead, the adapter or a card trips it, not the rail. *(ide-port: the adapter's power is fused.)*
- **The contacts** are rated 5 A on 20 AWG [TE-EIS p. 2], far above the 110 mA drawn.

**The voltage at the adapter** at 110 mA, the card's 100 mA [CF-20 p. 30] and the LED's 10 mA:

| Step | Figure | Drop | Voltage |
|---|---|---|---|
| The main rail at its lowest | the regulator's 4.821 V, less the 71 mV the voltage budget allows to the farthest point ([power-and-reset.md](power-and-reset.md)) | | 4.750 V |
| F4, after a trip | ≤ 0.23 Ω [LF-RUSBF pp. 1–2] | 25.3 mV | |
| The lead | 2 × 30 cm of 20 AWG at 33.3 mΩ/m: 20 mΩ [inference] | 2.2 mV | |
| Four mated contacts, J2 and P1, +5 V and ground | taken as 20 mΩ each; TE gives no figure [inference] | 8.8 mV | |
| **At P1** | | **36.3 mV** | **4.714 V** |

The card needs 5 V ± 10%, at least 4.5 V [CF-20 p. 30], so 214 mV are left for the adapter's own copper. A lead longer than 30 cm, or thinner wire, still leaves plenty [inference]. *(ide-port: the adapter's supply holds up.)*

### The cable

A 40-conductor ribbon of 15 cm or less [decided: owner, 2026-12-19]: two 3M 3417-7640 sockets, each with a 3M 3435-0 keying plug in position 20, on 3M 3365/40 ribbon. Both ends' pin 20 is blocked, and both headers have pin 20 removed [measured: owner's adapter, 2026-12-19], so it fits each end one way. Pin 1 is the ribbon's marked edge at both ends.
- **Its capacitance** is 47.5 pF/m [3M-3365 p. 1], about 7 pF a line at 15 cm. The timing figures budget 20 pF a line for the cable, the headers and the adapter (`cf_cable_pf`). Every CF path passes, and the tightest, the write data hold, has 6.1 ns ([checks/README.md](../checks/README.md)). *(ide-port: a short cable; power-and-reset: the CF lines pass through series resistors.)*

## The connector list

For the layout and enclosure changes. Every connector design D11 places, once each. Shells are soldered to ground-plane pads at the connector (power D8).

| Connector | Part | Edge | Shell grounding | Pinout |
|---|---|---|---|---|
| Barrel jack | Same Sky PJ-002AH | rear | none: plastic. Its sleeve is the 12 V return | [power-and-reset.md](power-and-reset.md), The power chain |
| Power switch | E-Switch 100SP1T1B1M2QEH | rear | none: its bushing goes through the panel | [power-and-reset.md](power-and-reset.md), The power chain |
| DE-9, male | NorComp 182-009-113R531 | rear | its shell, at the connector | The serial port |
| DB-25, female | NorComp 182-025-213R531 | rear | its shell, at the connector | The parallel port |
| PS/2, × 2 | Same Sky MD-60SM, black | rear | each shield, at its socket | The PS/2 ports and the UPDI header |
| RCA | Same Sky RCJ-014 | rear | its sleeve is the video return, grounded at the jack | The composite output |
| The CF adapter | Mesa CFADPT-CS-NT, the owner's | rear: behind the panel, its card slot at a cutout | none. Its ground comes through the cable's seven grounds and the lead's two | The IDE header and the CF adapter |
| The slot | EDAC 395-044-520-202, key 345-240-318 | top | none. Six ground contacts | The slot's contact map |
| IDE header | Sullins SBH11-PBPC-D20-ST-BK, pin 20 removed | inside | none | The IDE header and the CF adapter |
| The adapter's power header | TE 171825-4 | inside | none | The IDE header and the CF adapter |
| Front-panel header | Sullins SBH11-PBPC-D05-ST-BK | inside | none | The front-panel header |
| UPDI header | Sullins PREC003SAAN-RC | inside | none | The PS/2 ports and the UPDI header |
| Bus probe header | chosen by the schematic change | inside | none | `system-bus`: "A bus probe header" |

**Placement constraints** (D11):
- **The RCA jack and the video stage** sit with the VDP, away from the regulator's corner (power D10).
- **The LM386** sits away from the video stage, and its speaker current returns to ground beside it.
- **The parallel port's three chips** sit between VIA 1 and the DB-25.
- **The two MAX232EINs** sit side by side, near the DE-9.
- **The IDE header** sits near the rear edge, close to where the adapter mounts, so the cable stays within 15 cm. RN1, RN2, R1 and R2 sit beside it.
- **Every metal shell** goes to the ground plane at its connector (power D8).
- **The rear edge's order** is left to the layout change and the enclosure. The DE-9 and DB-25 share a family and backset, so their faces line up (D1).

## Bring-up

For the `board-bring-up` change to adopt. The steps follow [power-and-reset.md](power-and-reset.md)'s bring-up steps 1–12, with every chip fitted. They are numbered P1, P2… so they don't clash with that document's. Each ends with the requirement it checks, in italics. Steps that need firmware use the function-test ROM; if it isn't ready, the `board-bring-up` change schedules them for when it is.

**Before any cable**

P1. **Reset levels at the VIAs' sockets.** With nothing plugged into any port or header, and the panel's user LED wired to front-panel pins 5 and 6, hold the reset button. With a meter on each pin, from ground at the socket:

| Pin | Expected during reset | Set by |
|---|---|---|
| VIA 1 CA2, pin 39 | at least 4.7 V | 2.2 kΩ to +5 V |
| VIA 1 PB0, PB1, PB2, PB3: pins 10, 11, 12, 13 | at least 4.7 V each | 2.2 kΩ to +5 V each |
| VIA 2 PB6, pin 16 | high, at least 3 V; the user LED dark | the LED and its 1.2 kΩ from +5 V |
| VIA 2 PB7, pin 17 | any steady level; low is likely. The speaker is silent | nothing: R1 and R3 let it drift low |

  The pulled-up pins sit within about 20 mV of the rail ("Reset levels"). One reading under 4.7 V means a missing pull-up or a pin driven low. *(parallel-port: the data lines start as inputs, the control lines start inactive; front-panel: the user LED starts dark; audio: a steady PB7 is silent, reset.)*

P2. **Inspection.**
- A resistor of 470 Ω runs from the VDP's COMPVID, pin 36, to ground, and the monitor reaches COMPVID only through the transistor (R1 and Q1 in "The composite output").
- The clamp diodes, D1 and D2 there, sit beside the RCA jack, from its centre pin to +5 V and to ground. The jack's shell goes to the ground plane there.
- No VIA 1 pin reaches the DB-25 except through a socketed buffer and a resistor.
- Both RS-232 chips are MAX232EINs.

  *(composite-video: COMPVID is loaded, the jack is clamped; parallel-port: the VIA never meets the cable; power-and-reset: the RS-232 driver is rated, both chips.)*

**The slot**

P3. **The slot.** A cartridge test card, 1.6 mm thick with 22 fingers a side at 2.54 mm and notched between fingers 2 and 3, goes into the socket one way only, past the key. Each finger rings through to its contact's net on the board ("The slot's contact map"). Once the enclosure exists, the card goes in through the case's opening. *(expansion-slot: a vertical, top-loading 44-contact card edge, inserting a cartridge.)*

**The audio path**

P4. **The beep.** With the trimmer at its middle, firmware toggles PB7 at 1 kHz from timer 1. A steady 1 kHz tone sounds. *(audio: the beep sounds from the speaker.)*

P5. **Silence.** In reset, and after firmware stops timer 1 with PB7 high, the speaker is silent. With PB7 left high, a meter across front-panel pins 7 and 8 reads under 10 mV DC: C6 blocks it. *(audio: a steady PB7 is silent.)*

P6. **AUDIO_IN.** With the slot empty and PB7 steady, a scope on the LM386's pin 5 shows no tone. Then a signal generator on a cartridge test card drives B20 with 1 V peak-to-peak at 2.5 V bias, through a 10 kΩ series resistor, while PB7 beeps at another pitch.
- Both tones sound.
- At B20 the generator's tone is at least half its open-circuit amplitude, so the load is at least 10 kΩ ("The audio path" gives 20.9 kΩ).

  *(audio: AUDIO_IN is mixed with the beep; expansion-slot: AUDIO_IN is quiet when unused.)*

P7. **The volume.** Turned to its lowest with both tones playing, the trimmer silences the speaker. *(audio: one volume control.)*

**The composite output**

P8. **Levels.** A scope across a 75 Ω termination at the RCA jack, on a white screen, shows sync tip to peak white of 0.7–1.3 V. "The composite output" expects about 0.97 V. *(composite-video: the output drives a 75 Ω monitor.)*

P9. **A picture.** A composite monitor shows each of the VDP's modes, Graphics I and II, Multicolor and Text, stable and correctly coloured. *(composite-video: the output drives a 75 Ω monitor, a picture.)*

P10. **The test point.** A probe on TP1, grounded at the point beside it, shows a sync pulse about every 63.7 µs. *(composite-video: a video test point.)*

**The parallel port**

P11. **Nothing connected.** With no cable, PB4–PB7 read 0, and a meter on VIA 1's CA1, pin 40, reads low: every status pin is high at the connector. No register shows CA1's level, hence the meter. *(parallel-port: status inputs have hysteresis and pull-ups.)*

P12. **A device at power-up.** Fit a plug that ties each data pin, 2–9, to ground through 1 kΩ. Through power-up and reset, each pin reads about 0.45 V, the 10 kΩ and 1 kΩ dividing, and never a driven high. *(parallel-port: the data lines start as inputs, a device driving the data lines at power-up.)*

P13. **Data in.** Fit a plug that grounds pins 3, 5, 6 and 8 (D1, D3, D4, D6) and leaves the others to their pull-ups. With CA2 high and DDRA clear, port A reads $A5. *(parallel-port: the data lines start as inputs, reading the data lines.)*

P14. **Data out.** Firmware lowers CA2, writes $FF to DDRA, then walks a one across port A. A meter or scope on pins 2–9 follows it, at least 3.6 V high and at most 0.55 V low.

P15. **The loopback plug.** It joins pin 1 to 13, 14 to 12, 16 to 10, 17 to 11, and 2 to 15, the usual PC parallel loopback [inference]:
- **/STROBE to SELECT.** PB0 low reads PB6 high, and PB0 high reads PB6 low. A scope on pin 1 sees it go low, then high.
- **/AUTOFD to PE.** PB1 likewise reads on PB5.
- **/SELECTIN to BUSY.** PB3 likewise reads on PB4.
- **D0 to /ERROR.** D0 likewise reads on PB7, with the data lines as outputs.
- **/INIT to /ACK.** With PCR bit 0 set and CA1's flag enabled, one low pulse on PB2 sets CA1's flag once and raises one interrupt.

  *(parallel-port: each line has its VIA pin, reading the status and driving a strobe; /ACK interrupts through CA1.)*

P16. **A printer.** Connect a PC printer with a standard cable, then power up and reset. A scope on pins 1 and 16 shows /STROBE and /INIT never going low, and the printer neither prints nor resets. A BIOS test page then prints. *(parallel-port: the control lines start inactive, a printer at power-up; the PC's pinout on a female DB-25.)*

**The serial port**

P17. **A DTE loopback plug** on the DE-9 joins 3 to 2, 7 to 8, and 4 to 6 and 1:
- **DTR.** With MCR bit 0 set, pin 4 reads a positive RS-232 level, and the modem-status register shows DSR and DCD active. Cleared, they go inactive.
- **RTS.** It reads as CTS.
- **Data.** Bytes sent come back.

  *(serial-port: seven lines at RS-232 levels.)*

P18. **RI.** With and without the plug, the modem-status register reads RI inactive, bit 6, and TERI clear, bit 2. *(serial-port: RI is held inactive.)*

P19. **A PC.** A null-modem cable to a PC, both at 115,200 baud with RTS/CTS flow control. A file passes both ways without loss, and each side's RTS appears as the other's CTS. *(serial-port: a male DE-9 wired as DTE.)*

**The PS/2 ports and the UPDI header**

P20. **UPDI.** With the board on, connect the Snap or PICkit to J3, its pin 2 on J3's pin 1. Set a PICkit not to power the target. Write the controller's flash, then verify it, with the chip in its socket. *(keyboard-controller: the controller is programmed in place.)*

P21. **Both devices.** Plug a PS/2 keyboard and a PS/2 mouse into their labelled sockets. After the BIOS sends a link reset, the controller reports both ready. *(keyboard-controller: a keyboard port and a mouse port.)*

**The front-panel header**

P22. **The cable** fits the header one way only, and each control and indicator meets its pins. *(front-panel: one keyed header with a fixed pinout.)*

P23. **A bare LED.** A 3 mm green LED with no resistor, wired to pins 3 and 4 with a meter in series, lights steadily at no more than 5 mA. Then the same on pins 5 and 6, with PB6 driven low. A TLLG4400 takes 2.0–2.7 mA, and any LED of 1.6 V or more at most 3.0 mA ("The front-panel header"). *(front-panel: LEDs need no resistor at the panel.)*

P24. **The user LED at power-up.** Switch on and hold reset. The user LED stays dark. *(front-panel: the user LED starts dark.)*

P25. **The button on its lead.** With the case's button on the panel cable at its full length, press and release it. A scope on /RESET sees it fall once and rise once, at least 100 ms after the release. *(front-panel: the reset pins start a manual reset.)*

P26. **Nothing connected.** With the header empty, the function test passes while firmware beeps. A scope on the LM386's pin 5 shows no oscillation. *(front-panel: the board runs with nothing connected.)*

**The IDE header and the CF adapter**

P27. **The adapter, before it is cabled.**
- W1 is up, and W2 and W3 are right.
- It is a CFADPT-CS-NT, or its termination parts are absent.
- The card's pin 9 reads 0 Ω to ground, unpowered and with no card. The owner's check of 2026-12-19 already passed.

  *(ide-port: the adapter's lines are unterminated; power-and-reset: the CF card starts in True IDE mode, checking the adapter.)*

P28. **The power lead, pin by pin.** Plug the lead into J2, with its far end free, and switch on. At the free housing:
- Position 1, the one that meets the adapter's P1 pin 4, reads +5 V.
- Positions 2 and 3 read 0 V and ring through to ground.
- Position 4 is open.

  Switch off before plugging it onto the adapter. *(ide-port: the adapter's power is fused, the lead before first power.)*

P29. **A short on the lead.** With the far end free, short position 1 to position 2 for a few seconds, in place of a plug pushed on one pin off. F4 limits the current, and the board keeps running. Remove the short and let F4 cool; P28 passes again. *(ide-port: the adapter's power is fused, a plug pushed on one pin off.)*

P30. **The cable** fits each header one way only, and pin 1 rings through from J1's pin 1, -RESET, to the adapter's pin 1. *(ide-port: a 40-pin IDE header, a standard IDE cable.)*

P31. **No card.** With the adapter cabled and powered and no card, and again with the cable unplugged, a read of the status register at `$00:DF87` gives bit 7 = 0. *(ide-port: an empty adapter reads not busy.)*

P32. **Pin 29** reads high at the adapter with the BIOS idle. *(ide-port: the card's DMA lines stay inactive.)*

P33. **A card.**
- Switched on with a card in the adapter, it answers in True IDE mode as device 0, at the I/O addresses the memory map gives it.
- A logic analyser at the adapter, on a read of `$00:DF87`, shows -CS0 low, -CS1 high, A2–A0 = 111 and -IORD low, and the status reaches the CPU.

  *(ide-port: the card is the master; a 40-pin IDE header, reading the card's status; power-and-reset: the CF card starts in True IDE mode, a card fitted at power-up.)*

P34. **The adapter's supply.** While the card is read continuously, with its LED lit, measure from J2's pin 1 to the adapter's P1 pin 4, and from its P1 pin 2 to J2's pin 2. Take both drops from 4.750 V, the rail's lowest. The result is at least 4.5 V, and "The adapter's power" expects about 4.71 V. *(ide-port: the adapter's supply holds up.)*

P35. **The strobes at the adapter.** A scope at the adapter's header pins 25 and 23, during reads and writes of the card, sees -IORD and -IOWR fall and rise once per access. No ringing crosses back over 0.8 V or 4.05 V [CF-20 p. 32]. *(ide-port: a short cable.)*

P36. **-RESET shorted.** Clip IDE pin 1 to ground at the adapter, then press the reset button. The CPU's RESB, both VIAs' RESB, the VDP's RESET and the UART's MR still go active and release. *(power-and-reset: reset lines that leave the board are separate, a damaged IDE cable shorts -RESET.)*

P37. **A card inserted with the power on** answers in True IDE mode only after the power is switched off and on (power bring-up step 21). *(power-and-reset: the CF card starts in True IDE mode, a card inserted while running.)*

## Where each requirement is met

Every requirement in the change's nine delta specs: the eight the task names, and the `power-and-reset` delta. "Section" is this document's unless another is named. Audit rows are [logic/README.md](../logic/README.md)'s. Timing paths are `checks/timing.py`'s. Steps are this document's P1–P37, or [power-and-reset.md](power-and-reset.md)'s numbered steps.

| Spec | Requirement | Section | Audit row or timing path | Current budget | Bring-up step |
|---|---|---|---|---|---|
| `audio` | The beep sounds from the speaker | The audio path | — | — | P4 |
| `audio` | A steady PB7 is silent | The audio path; Reset levels | — | — | P1, P5 |
| `audio` | AUDIO_IN is mixed with the beep | The audio path | — | — | P6 |
| `audio` | One volume control | The audio path | — | — | P7 |
| `audio` | The amplifier's draw is budgeted | The current budget's new rows | — | the LM386's 256.2 mA; the total, 3.27 A | — |
| `composite-video` | COMPVID is loaded | The composite output | — | — | P2 |
| `composite-video` | The output drives a 75 Ω monitor | The composite output | — | the video transistor's row (power) | P8, P9 |
| `composite-video` | The jack is clamped | The composite output | — | — | P2 |
| `composite-video` | A video test point | The composite output | — | — | P10 |
| `expansion-slot` | The slot's contact map | The slot's contact map | — | — | P3 |
| `expansion-slot` | A vertical, top-loading 44-contact card edge | The slot's contact map | — | — | P3 |
| `expansion-slot` | AUDIO_IN is quiet when unused | The slot's contact map; The audio path | — | — | P6 |
| `front-panel` | One keyed header with a fixed pinout | The front-panel header | — | — | P22 |
| `front-panel` | The reset pins start a manual reset | The front-panel header | L27 | — | P25 |
| `front-panel` | LEDs need no resistor at the panel | The front-panel header | — | the panel's LEDs, 4.0 mA | P23 |
| `front-panel` | The user LED starts dark | The front-panel header; Reset levels | — | — | P1, P24 |
| `front-panel` | The board runs with nothing connected | The front-panel header | — | — | P26 |
| `ide-port` | A 40-pin IDE header for the CF adapter | The IDE header and the CF adapter: the header, the cable | — | — | P30, P33 |
| `ide-port` | An empty adapter reads not busy | The IDE header and the CF adapter: the header | — | D7's pull-down, 0.5 mA | P31 |
| `ide-port` | The card is the master | The IDE header and the CF adapter: the header, the adapter set up | — | — | P33 |
| `ide-port` | The card's DMA lines stay inactive | The IDE header and the CF adapter: the header | — | — | P32 |
| `ide-port` | The adapter's power is fused | The IDE header and the CF adapter: the adapter's power | — | — | P28, P29 |
| `ide-port` | The adapter's supply holds up | The IDE header and the CF adapter: the adapter's power | — | the card's 100 mA (power) and the LED's 10 mA | P34 |
| `ide-port` | The adapter's lines are unterminated | The IDE header and the CF adapter: the adapter set up | — | — | P27 |
| `ide-port` | A short cable | The IDE header and the CF adapter: the cable | every CF path, with `cf_cable_pf` | — | P35 |
| `keyboard-controller` | A keyboard port and a mouse port | The PS/2 ports and the UPDI header: the two sockets | — | the PS/2 pull-ups and devices (power) | P21 |
| `keyboard-controller` | The controller is programmed in place | The PS/2 ports and the UPDI header: the UPDI header | — | — | P20 |
| `parallel-port` | The PC's pinout on a female DB-25 | The parallel port | — | — | P16 |
| `parallel-port` | Each line has its VIA pin | The parallel port | L34, L35, L36 | — | P15 |
| `parallel-port` | The data lines start as inputs | The parallel port; Reset levels | L33 | — | P1, P12, P13 |
| `parallel-port` | Direction changes never fight | The parallel port: firmware rule 2 | L33, L36, L37 | — | — (a firmware rule, for the BIOS's review) |
| `parallel-port` | The control lines start inactive | The parallel port; Reset levels | L34 | — | P1, P16 |
| `parallel-port` | Status inputs have hysteresis and pull-ups | The parallel port | L35 | the parallel port's 55.7 mA | P11 |
| `parallel-port` | /ACK interrupts through CA1 | The parallel port: firmware rule 4 | L35 | — | P15 |
| `parallel-port` | The VIA never meets the cable | The parallel port | — | — | P2 |
| `power-and-reset` | The RS-232 driver is rated for IEC 61000-4-2 ESD | The serial port; [power-and-reset.md](power-and-reset.md), Connector protection | — | — | P2 |
| `power-and-reset` | Reset lines that leave the board are separate | The IDE header and the CF adapter: the header; [power-and-reset.md](power-and-reset.md), Reset | L31 | — | P36; power step 10 |
| `power-and-reset` | The CF card starts in True IDE mode | The IDE header and the CF adapter: the adapter set up; [power-and-reset.md](power-and-reset.md), static straps | — | — | P27, P33, P37 |
| `power-and-reset` | The CF lines pass through series resistors | [power-and-reset.md](power-and-reset.md), the CF lines' resistors; the cable | every CF path (`cf_series`, `cf_cable_pf`) | — | — (on paper, by the timing script) |
| `serial-port` | A male DE-9 wired as DTE | The serial port | — | — | P19 |
| `serial-port` | Seven lines at RS-232 levels | The serial port | — | the second MAX232EIN's 14.7 mA | P17 |
| `serial-port` | RI is held inactive | The serial port | — | — | P18 |

All 42 requirements are mapped. Two have no bring-up step: "Direction changes never fight" is a firmware rule, and the CF resistors are checked by the timing script.
