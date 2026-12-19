# Design: the audio path, the video output, the parallel and serial ports, and every connector

**Status:** proposed on 2026-12-19. The owner chose four things that day: the bidirectional buffered parallel port, the LM386 to a speaker, all of rev 2's RS-232 lines, and a front-panel header [decided: owner, 2026-12-19]. They then chose their own CF-to-IDE adapter, a Mesa CFADPT-CS, on a short ribbon cable in place of a CF socket (D13).

Source tags follow `docs/vdp-uart-guide/README.md`. Keys are in `parts/sources.md` and the guide's `sources.md`. "Arch D*n*", "GAL D*n*" and "power D*n*" mean decisions of the archived designs [define-system-architecture](../archive/2026-12-18-define-system-architecture/design.md), [write-gal-equations](../archive/2026-12-18-write-gal-equations/design.md) and [design-power-and-reset](../archive/2026-12-19-design-power-and-reset/design.md). A figure from a part whose datasheet isn't filed yet is tagged `[inference]`. The parts spike (D1) files the sheet, and task group 2 replaces the tag with a page. The one exception is Mesa's CFADPT-CS datasheet, read while planning: it is cited as `MESA-CFADPT`, by PDF page, since none are printed, and task 2.1 files it under that key.

## Context

See `proposal.md` for why. What shapes the approach:
- **VIA 1 and VIA 2's lines are already allocated** (arch D12):
  - VIA 1: PA0–PA7 data; PB0–PB3 the four control lines; PB4–PB7 the four status lines; CA1 /ACK. CA2, CB1 and CB2 are free.
  - VIA 2: PB7 the beep, from timer 1; PB6 the user LED, sinking about 2 mA, off at reset.
- **At reset the W65C22S makes every port pin an input,** held by a bus holder at whatever level it had, "not initialized by on chip circuitry" [WDC-VIA p. 36]. CA1, CA2, CB1 and CB2 hold the same way [WDC-VIA p. 30].
- **The W65C22S's bus holder takes 3–9 µA holding a high and 8–20 µA holding a low** [WDC-VIA p. 38, Table 4-2b]. The same page's Table 4-2a gives the NMOS W65C22N's 1.6 mA at 0.4 V and −200 µA at 2.4 V. The design keeps the N's 1.6 mA as its margin: a resistor that sets a floating pin's level beats it [decided: design]. Task 3.5 found the S part's own figures. An earlier draft took the 1.6 mA as the S part's.
- **The 74HCT14 on the bus has no spare gate** (`logic/README.md`).
- **The owner has a CF-to-IDE adapter,** a Mesa CFADPT-CS, and will use its 40-pin, 2.54 mm connector [decided: owner, 2026-12-19]. Mesa's datasheet gives its pinouts, jumpers and size [MESA-CFADPT pp. 1, 2]. The power change designed the CF card's strap, series resistors and reset line for a socket on the board (`hw/power-and-reset.md`).
- **Proven circuits exist** for the video output and the serial port. Rev 2's composite stage passed every picture test [measured: rev 2, 2026-12-12], and its DE-9 worked both ways at 115,200 baud [measured: rev 2, 2026-12-15].
- **The current budget stands at 3.04 A against a 3.5 A plan** (power D3). It holds two allowances this change replaces: 100 mA for the beep's driver and 15 mA for the parallel port.

## Goals / Non-Goals

**Goals:**
- **Every reset level by pull-up.** Each VIA pin that drives something outside the VIA rests high when the VIA leaves it floating, and a pull-up strong enough to beat the bus holder makes it high.
- **Nothing that can't be replaced meets a cable.** The VDP, the UART and the VIAs each sit behind a buffer, a driver or a clamp.
- **Reuse rev 2** wherever it built the same thing.
- **The connectors and pinouts are settled** for the schematic, the case and cartridge makers.

**Non-Goals:**
- **No firmware.** The specs set the rules the BIOS follows.
- **No layout.** The rear edge's order and the routing belong to the layout change; D11 gives only constraints.
- **The bus probe header's pin order** is left to the schematic change, to suit the owner's logic analyser.
- **IEEE 1284's ECP and EPP modes** are out of scope. The port is a PC-compatible bidirectional port, the kind IBM's PS/2 introduced [inference].

## Decisions

### D1. A parts spike comes first

**Choice** [decided: design]. Task group 1 finds an in-production through-hole part, stocked at a major distributor, for each new position, and files its datasheet:
- **The connectors:**
  - a male DE-9 and a female DB-25, right-angle, with board locks
  - two 6-pin mini-DINs, or one stacked pair
  - a right-angle RCA jack
  - the slot's vertical 2 × 22 card edge at 2.54 mm
  - a shrouded 2 × 20 header with pin 20 removed, a 4-pin, 2.5 mm floppy-style power header and its lead, and a 40-conductor IDE ribbon cable of 15 cm or less (D13)
  - a shrouded 2 × 5 header, a 1 × 3 header, and a panel-mount momentary button for the case
- **The parts:**
  - an LM386 in DIP-8
  - SN74HCT245N, SN74HCT125N and a second CD74HCT14E
  - a 2N4401 or an equivalent NPN in TO-92
  - 1N4148-class clamp diodes
  - an 8 Ω speaker of about 0.5 W with leads
  - a 10 kΩ volume trimmer
- **Sources** for the PC's DB-25 pinout, ATA's host-side resistors and DD7 pull-down, the floppy power connector's pinout, and a ribbon cable's capacitance per metre, since the specs cite none yet. The adapter's own datasheet already gives the IDE pinout (D13).

**The owner's CF adapter,** a Mesa CFADPT-CS, replaces the CF socket (D13). Its datasheet gives its pinouts, its jumpers and its size [MESA-CFADPT p. 2]. The owner has said that its 40-pin header has pin 20 removed, and chose an unterminated adapter (D13). The spike recorded the rest (its section 1.2):
- its mounting holes are about 3.2 mm, for M3 or #4 screws [measured: owner's adapter, 2026-12-19]
- the owner's meter check found the card's -ATA SEL grounded, and P1's +5 V on its pin 4 [measured: owner's adapter, 2026-12-19]

Either failing would have stopped the spike for the owner. Neither did.

**The slot's socket** fixes the cartridge's board thickness. EDAC's 395 series takes boards of 0.054–0.070 in (1.37–1.78 mm), 0.062 in (1.57 mm) nominal [ED-395 pp. 1, 2]. The `expansion-slot` delta carries it, as that spec's first requirement asks.

**The chosen parts.** They come from the spike, `research/2026-12-19-periphery-parts-spike.md`. Each was Active and in stock at an authorized distributor on 2026-12-19 [inference; web: DigiKey's Canadian site and findchips.com, 2026-12-19].

| Position | Part | Datasheet | Note |
|---|---|---|---|
| DE-9, male, right-angle | NorComp 182-009-113R531 | NC-182-113 | |
| DB-25, female, right-angle | NorComp 182-025-213R531 | NC-182-213 | the DE-9's family and backset, so their faces line up |
| PS/2, two sockets | Same Sky MD-60SM, black | SS-MDSM | [decided: owner, 2026-12-19]. Use the footprint from date code 03/03/2022 on [SS-MDSM p. 3]. |
| RCA jack | Same Sky RCJ-014 | SS-RCJ01 | |
| The slot | EDAC 395-044-520-202, with the 345-240-318 key | ED-395 | DigiKey had 97, so buy early |
| IDE header | Sullins SBH11-PBPC-D20-ST-BK, with pin 20 pushed out or clipped flush | SU-SBH11 | [decided: owner, 2026-12-19]. Try one before the PCB order. |
| The adapter's power header | TE 171825-4, vertical | TE-EIS | The lead uses two TE 171822-4 housings with 170204-1 contacts. |
| IDE cable | two 3M 3417-7640 sockets, two 3M 3435-0 keying plugs in position 20, and 3M 3365/40 ribbon cut to 15 cm or less | 3M-3417, 3M-3365 | [decided: owner, 2026-12-19]. Built with a vice or an IDC press. |
| Front-panel header | Sullins SBH11-PBPC-D05-ST-BK | SU-SBH11 | |
| UPDI header | Sullins PREC003SAAN-RC | SU-PREC | |
| Reset button, on the panel | E-Switch PS1024ALBLK | ES-PS1024 | The sheet gives no contact material or minimum load. |
| Amplifier | TI LM386N-1/NOPB | TI-LM386 | |
| Logic | TI SN74HCT245N, SN74HCT125N and CD74HCT14E | TI-HCT245, TI-HCT125, TI-HCT14 | The '125 had the thinnest stock, so buy early. |
| Video transistor | onsemi 2N4401BU; the alternate is the 2N3904BU | ON-2N4401, ON-2N3904 | |
| Clamp diodes | Vishay 1N4148-TAP | VS-1N4148 | |
| Speaker | Same Sky CMS-40558N-L152: 8 Ω, 0.5 W, 40 mm, with leads | SS-CMS40558N | It has no mounting holes, so the enclosure holds it. |
| Volume trimmer | Bourns 3386P-1-103LF, 10 kΩ | BO-3386 | |

### D2. Reset levels: every safe level is high, set by a pull-up

**Choice** [decided: design]. Each VIA pin that this change connects outward gets a safe level that is high:

| VIA pin | Drives | Its safe level | How |
|---|---|---|---|
| VIA 1 CA2 | the data '245's DIR | high: the data lines are inputs (D5) | 2.2 kΩ to +5 V |
| VIA 1 PB0–PB3 | the '125, to /STROBE, /AUTOFD, /INIT, /SELECTIN | high: every control line inactive | 2.2 kΩ to +5 V each |
| VIA 2 PB6 | the user LED's cathode | high: the LED dark | the LED and its 1.2 kΩ (D8) |
| VIA 2 PB7 | the LM386's input, AC-coupled | either: a steady level makes no sound | nothing |

- **Why 2.2 kΩ.** At 0.4 V it sources (5 − 0.4) / 2.2 kΩ ≈ 2.1 mA. That is more than the W65C22N's 1.6 mA, and about 100 times the W65C22S's 20 µA [WDC-VIA p. 38]. So it lifts the pin out of a held low with the margin to spare [inference].
- **The cost when firmware drives the pin low:** about 2.3 mA more, within the 3.2 mA a VIA output sinks at 0.4 V [WDC-VIA p. 38].
- **Why every safe level is high.** To keep the same margin, a pull-down would have to sink 1.6 mA at 0.4 V, which means 250 Ω or less. A VIA output couldn't then be relied on to drive the pin high: the N's table guarantees only 200 µA at 2.4 V [WDC-VIA p. 38]. So the circuits are arranged so that high is safe:
  - the '245 is turned round (D5)
  - the controls idle high anyway
  - the LED is wired from +5 V into PB6
- **PB6 needs no extra pull-up.** Its LED and 1.2 kΩ source about 2.2 mA at 0.4 V, which beats the holder the same way. The pin then rises until the LED stops conducting, at about 3 V, and the LED is dark [inference]. A 2.2 kΩ pull-up as well would make PB6 sink about 5 mA when the LED is on, over the VIA's 3.2 mA. With nothing plugged into the header, PB6 drives nothing.
- **The bring-up measures it.** If the bus holders turn out weaker, as is likely, the pull-ups still work; they just cost a little current [inference].

**Alternatives considered:**
- **10 kΩ pull-ups.** They would beat the W65C22S's own 20 µA many times over, but not the W65C22N's 1.6 mA, which the design keeps as its margin. They would save about 9 mA while firmware holds the five pins low.
- **Gating the outputs with /RESET.** It would cover reset itself, but not the time between reset's release and the BIOS setting up VIA 1, when the pins still float.

### D3. The audio path: an LM386 to an 8 Ω speaker

**Choice** [decided: owner, 2026-12-19]:

```
 VIA 2 PB7 --R1--+                                   +5 V
                 |                                    |
 slot AUDIO_IN --C--R2--+---- trimmer 10k ----> LM386 + in   (pin 3)
       |                 |        (wiper)        - in to GND (pin 2)
     100k               R3                       gain 20: pins 1, 8 open
       |                 |                       bypass 10 uF on pin 7
      GND               GND                      out (pin 5) --C 220-470 uF--> speaker + (front panel 7)
                                                 Zobel 10 ohm + 47 nF, pin 5 to GND
```

- **The beep.** R1 and R3 divide PB7's 0–5 V square wave down to the LM386's input range. The divider's output is AC-coupled at the trimmer, so a steady PB7, high, low or floating, puts nothing through the speaker. The speaker's own coupling capacitor blocks DC on the output side too. *(audio: a steady PB7 is silent.)*
- **AUDIO_IN.** It is AC-coupled through C, then mixed through R2 into the same node. The 100 kΩ to ground holds an empty slot's contact at 0 V, so it adds no noise (`expansion-slot`). R2 and R3 together give it a load of at least 10 kΩ. *(audio: AUDIO_IN is mixed.)*
- **The volume.** One 10 kΩ trimmer, on the board, sets both sources' level together. *(audio: one volume control.)*
- **The values** are set in task 3.1 from the LM386's output swing. Into 8 Ω at 5 V it swings only about 3.2 V peak-to-peak, read from a curve [TI-LM386 p. 6; inference]. At gain 20, 26 dB typical [TI-LM386 p. 5], about 0.16 V peak-to-peak at its input reaches that. So the targets are that PB7's full swing and a 1 V peak-to-peak AUDIO_IN each reach about 0.16 V peak-to-peak at the trimmer's top. That is well inside the ±0.4 V input range [TI-LM386 p. 4]. A larger signal would clip for most of the trimmer's travel.
- **The LM386's support parts.** Its datasheet's minimum-parts gain-20 circuit has an input pot, 250 µF on the output, and a Zobel network of 10 Ω and 0.05 µF [TI-LM386 p. 10]. The Zobel network keeps it stable with long speaker leads or none [inference]. The design adds two parts that circuit leaves out [decided: design]:
  - a 10 µF bypass on pin 7, the value in the datasheet's PSRR test condition [TI-LM386 p. 5]
  - 100 µF and 0.1 µF across its supply pins. The datasheet asks only for a capacitor to ground close to the supply pin, and gives no value [TI-LM386 p. 17].
- **Its supply.** It runs from the main +5 V rail, not the VDP's ferrite branch. Its speaker current returns to ground beside it, away from the video stage (D11).
- **Its draw.** It takes 4 mA typical and 8 mA at most quiescent, at 6 V [TI-LM386 p. 5]. A full-volume square wave swings about ±1.69 V at 5.25 V [TI-LM386 p. 6; inference]. Into the speaker's 6.8 Ω minimum impedance [SS-CMS40558N p. 1], that is 248 mA while the output sources current. The budget takes 256.2 mA, in place of the 100 mA allowance (D12; task 3.4). *(audio: the amplifier's draw is budgeted.)*

**Alternatives considered:**
- **A transistor beep, PC-style.** It can't pass AUDIO_IN's analog signal, so the slot's audio would need a separate jack. The owner chose the LM386.
- **A piezo.** It can't mix AUDIO_IN either.
- **A line-out jack.** YAGNI. The owner chose a speaker only.
- **Class-D amplifiers.** None is through-hole.

### D4. The composite output: rev 2's stage, with clamp diodes

**Choice** [decided: design], as built on rev 1 and rev 2 (the guide's `vdp/hardware.md`):

```
 COMPVID --+-- 2N4401 base          2N4401 collector: the VDP's ferrite branch (power D10)
           |
         470R             emitter --33R--+-- RCA centre --+-- 1N4148 --> +5 V
           |                             |                +-- 1N4148 <-- GND
          GND                          470 pF            shell: ground plane at the jack
                                         |
                                        GND
```

- **The load.** 470 Ω from COMPVID to ground, which the VDP needs [TI-9118 p. 4-5]. Rev 1 showed no picture without it [measured: rev 1, 2026-11-23]. *(composite-video: COMPVID is loaded.)*
- **The levels at a 75 Ω monitor.** The VDP's typical sync, black and white are 1.7, 2.1 and 3.1 V [TI-9118 p. 4-2]. Less about 0.71 V across the base-emitter junction at 10–25 mA [ON-2N4401 p. 4], then divided by 75 / (33 + 75), the monitor sees:
  - sync tip about 0.69 V, black about 0.97 V, white about 1.66 V: 0.97 V from sync tip to white
  - from the VDP's minimum swings, 0.8 V white to black and 0.32 V black to sync, at least 0.78 V [TI-9118 p. 4-2]

  [inference] *(composite-video: the output drives a 75 Ω monitor.)*
- **The 470 pF** at the jack, with the 33 Ω and 75 Ω, rolls off above about 15 MHz, far above the 3.58 MHz colour subcarrier [inference].
- **The clamp diodes,** deferred from power D8:
  - **Placement.** They sit at the jack, after the 33 Ω. Static on the centre pin goes into the rails' decoupling, and the 33 Ω and the transistor stand between it and the VDP [inference]. Neither 1N4148 datasheet rates ESD. Their surge ratings are for pulses of 1 µs and longer [VS-1N4148 p. 1; ON-1N4148 p. 2]. *(composite-video: the jack is clamped.)*
  - **Never forward-biased in use.** The signal lies between about 0.7 and 1.7 V.
  - **Low capacitance.** A 1N4148 adds at most 4 pF [VS-1N4148 p. 2], nothing beside 470 pF.
- **The test point.** On COMPVID, with a ground point beside it [TI-DM p. 3-8]. *(composite-video: a video test point.)*
- **The transistor.** The onsemi 2N4401BU, which is in production: fT ≥ 250 MHz, and hFE ≥ 80 at 10 mA [ON-2N4401 p. 3]. The alternate is the 2N3904BU. Any TO-92 NPN switching transistor with fT ≥ 100 MHz and hFE ≥ 50 at 25 mA would do [inference]. The emitter draws up to about 23 mA at peak white into 108 Ω. The power budget's video row already bounds it at 43 mA (power D3).

**Alternatives considered:**
- **A TVS array.** The through-hole ones have hundreds of picofarads, which would load the video [inference].
- **No clamp.** That leaves the VDP's protection to the transistor's base-emitter junction alone.

### D5. The parallel port: a bidirectional '245, a '125 and a '14

**Choice** [decided: owner, 2026-12-19; circuit, decided: design]:

| Lines | Path | At the DB-25 |
|---|---|---|
| D0–D7 | VIA 1 PA0–PA7 ↔ 74HCT245 B side; A side → 33 Ω → pins 2–9 | 10 kΩ pull-up on each pin |
| /STROBE, /AUTOFD, /INIT, /SELECTIN | VIA 1 PB0–PB3 → 74HCT125, enables tied low → 33 Ω → pins 1, 14, 16, 17 | — |
| BUSY, PE, SELECT, /ERROR | pins 11, 12, 13, 15 → 1 kΩ → 74HCT14 → VIA 1 PB4–PB7 | 4.7 kΩ pull-up on each pin |
| /ACK | pin 10 → 1 kΩ → 74HCT14 → VIA 1 CA1 | 4.7 kΩ pull-up |
| DIR | VIA 1 CA2 → the '245's DIR, with 2.2 kΩ to +5 V (D2) | — |
| ground | pins 18–25 | the shell to the ground plane at the connector |

- **The '245 is turned round.** Its A side faces the cable and its B side the VIA. DIR high passes A to B, from the cable to the VIA, and DIR low passes B to A [TI-HCT245 p. 3]. So CA2's safe high (D2) makes the data lines inputs. *(parallel-port: the data lines start as inputs.)*
  - Firmware sets CA2 with the PCR's manual-output modes: 110 for low, 111 for high [WDC-VIA p. 13].
  - The '245's /OE is tied low, so it always drives one way or the other.
- **The direction sequence.** To drive the cable, firmware lowers CA2, then sets DDRA. To read, it clears DDRA, then raises CA2. The VIA and the '245 then never drive PA0–PA7 together. Between the two steps the '245 copies the VIA's held levels onto the cable, which harms nothing [inference]. *(parallel-port: direction changes never fight.)*
- **The control lines** follow PB0–PB3 at their own level through the '125. Its four enables are tied low, so it always drives. PB0–PB3's pull-ups hold every control line high through reset (D2). After reset, firmware writes ORB's low four bits high before it sets them as outputs in DDRB. The VIA clears ORB at reset [WDC-VIA p. 36], so setting DDRB first would pulse /STROBE and /INIT low. *(parallel-port: the control lines start inactive.)*
- **The status lines and /ACK** come in through a second CD74HCT14's Schmitt inputs. Its hysteresis is at least 0.4 V [TI-HCT14 p. 5], which suits slow edges on a long cable. *(parallel-port: status inputs have hysteresis.)*
  - **Each input is inverted,** so PB4–PB7 read the inverse of BUSY, PE, SELECT and /ERROR. /ACK's fall arrives at CA1 as a rise, and firmware sets CA1 for a positive edge. *(parallel-port: each line has its VIA pin; /ACK interrupts through CA1.)*
  - **The 1 kΩ before each input** limits the current into its clamp diodes if a cable carries a wrong voltage. The 4.7 kΩ pull-ups make an open port read high at the connector [inference].
  - **The '14's sixth gate** is spare, its input tied to ground.
- **Series resistors.** 33 Ω on every output damps the ringing of fast HCT edges on a long cable [inference]. With the buffers, they keep a cable fault to the socketed HCT chips. *(parallel-port: the VIA never meets the cable.)*
- **Drive.** An HCT output is rated at 6 mA: at least 3.84 V high and at most 0.33 V low, at 4.5 V and up to 85 °C [TI-HCT245 p. 5]. The '125's sheet gives the same figures, though it prints its low-level row at 5.5 V [TI-HCT125 p. 5]. That is enough for a printer's inputs and for general-purpose use [inference].
- **The current** is 55.7 mA at most (task 3.4; `hw/board-periphery.md`):
  - the three chips' supply current. ΔICC raises it: the '245 draws up to 2.9 mA more for each input held at a TTL level rather than at a rail [TI-HCT245 p. 5]. Whichever side is its input may sit at one, from the cable or from the VIA, so the budget counts 8 × 2.9 mA. The '14's five cable inputs add 1.8 mA each [TI-HCT14 p. 5]. PB0–PB3 and CA2 have pull-ups that lift their highs to the rail, so the '125 adds none [inference].
  - CA2's and PB0–PB3's pull-ups when driven low
  - the status pull-ups when a printer holds its lines low
  - the data pull-ups when the port drives low

  It replaces the 15 mA allowance (D12).

**Alternatives considered:**
- **The VIA straight to the DB-25.** The owner chose buffers.
- **IBM's adapter:** a '374 for the data, '240s to read back and open-collector control lines with pull-ups. That is six chips for what three do here.
- **One '244 for the controls and the status.** It has eight buffers, and the port needs nine one-way lines with /ACK. It would also give the status lines no hysteresis.
- **Filter capacitors on every line,** as some PC adapters carry. Left out: YAGNI. The series resistors and HCT edges are slow enough for a hobby printer port [inference].

### D6. The serial port: rev 2's DE-9 and two MAX232EINs

**Choice** [decided: owner, 2026-12-19], rev 2's wiring (the guide's `uart/hardware.md`):
- **The first MAX232EIN** carries TXD and RTS out, and RXD and CTS in.
- **The second** carries DTR out, and DSR and DCD in.
  - Its spare driver's input is tied low.
  - Its four 1 µF capacitors, VCC bypass and GND vias follow power D8 [TI-MAX232E pp. 13, 14].
- **Polarity.** Every driver and receiver inverts [TI-MAX232E p. 11]. The UART's modem outputs are active low [TI-UART p. 26], so the inversion gives RS-232's positive "on". *(serial-port: seven lines at RS-232 levels.)*
- **An unplugged input reads inactive.** An open receiver input gives a high output [TI-MAX232E p. 11], which is inactive on the UART's ~CTS, ~DSR and ~DCD.
- **~RI** is tied to +5 V at the UART, inactive. DE-9 pin 9 is unconnected. *(serial-port: RI is held inactive.)*
- **The DE-9** is male, wired as DTE in rev 2's pinout [measured: rev 2, 2026-12-15], with its shell on the ground plane at the connector. *(serial-port: a male DE-9 wired as DTE.)*
- **Both chips are MAX232EINs,** each rated ±15 kV air-gap and ±8 kV contact on its line pins [TI-MAX232E p. 4]. *(power-and-reset: the RS-232 driver is rated.)*
- **The second chip draws about 14.7 mA** (the power spike's figure, D12).

**Alternatives considered:**
- **TXD, RXD, RTS and CTS only,** on one chip. The owner chose all of rev 2's lines.
- **A MAX238-class chip** with four drivers and four receivers in one package. It isn't the part already qualified for ESD here, and rev 2 proved two MAX232s [inference].

### D7. The PS/2 ports

**Choice** [decided: design]:
- **Two 6-pin mini-DIN sockets,** Same Sky MD-60SM, black, with the panel labelled for the keyboard and the mouse [decided: owner, 2026-12-19]. The PC 99 colours, purple and green, are left out. The one colour-coded part in production, Kycon's stacked KMDGX-6SG/P-S4N, had no stock and a 20-week lead time (the spike's section 1.1).
- **The pinout:** 1 data, 3 ground, 4 +5 V, 5 clock, 2 and 6 reserved, and the shield to frame ground [IBM-KBD p. 49]. Pins 2 and 6 are left unconnected. The shield goes to the ground plane at the socket (power D8).
- **+5 V** comes through the shared 0.75 A polyfuse (power D4).
- **Clock and data** go to the keyboard controller's pins, with the pull-ups the power budget already counts (power D3).

### D8. The front-panel header

**Choice** [decided: owner, 2026-12-19; pinout, decided: design]. A shrouded 2 × 5 box header at 2.54 mm. The case's panel cable uses a 2 × 5 IDC socket, which the shroud keys.

| Pin | Signal | Board side | Pin | Signal | Board side |
|---|---|---|---|---|---|
| 1 | RESET | the DS1813's RST node | 2 | ground | |
| 3 | power LED + | +5 V through 1.2 kΩ | 4 | power LED − | ground |
| 5 | user LED + | +5 V through 1.2 kΩ | 6 | user LED − | VIA 2 PB6 |
| 7 | speaker + | the LM386's output capacitor | 8 | speaker − | ground |
| 9 | unconnected | | 10 | unconnected | |

- **Pairs.** Each function takes a pair of adjacent pins, so a two-wire lead from a button, an LED or the speaker fits across one pair.
- **The reset button** joins pin 1 to pin 2. The DS1813 debounces it and stretches it into a full reset [MX-DS1813 pp. 2, 4]. The panel lead adds no part: the node is the same one the board's own button would use (power D5). *(front-panel: the reset pins start a manual reset.)*
- **The LEDs** have their resistors on the board, one each. The panel's power LED gets its own 1.2 kΩ from +5 V, the value of power D10's. The board's own power LED keeps its resistor, so a bare board still shows power, and the two LEDs don't share one current (task 4.3). The user LED's 1.2 kΩ gives about 1.7–2.7 mA when PB6 is low, across the rail's 4.85–5.15 V, the LED's 1.9–2.4 V and PB6's low of 0–0.4 V [VS-TLL440 p. 1; WDC-VIA p. 38; inference], within the VIA's 3.2 mA at 0.4 V [WDC-VIA p. 38]. *(front-panel: LEDs need no resistor at the panel; the user LED starts dark, D2.)*
- **Nothing plugged in.** The RST node keeps the DS1813's internal pull-up [MX-DS1813 p. 4], so the board runs. The LM386's Zobel network keeps it stable with no speaker [inference]. *(front-panel: the board runs with nothing connected.)*
- **Pins 9 and 10 are unconnected,** so no supply reaches the panel cable.

### D9. The slot's contact map

**Choice** [decided: design], as the `expansion-slot` delta gives it:

| Contact | Row A (component side) | Row B | Contact | Row A | Row B |
|---|---|---|---|---|---|
| 1 | GND | GND | 12 | A9 | PHI2 |
| 2 | +5 V | /CART_DET | 13 | A10 | GND |
| 3 | A0 | D0 | 14 | A11 | /IOSEL |
| 4 | A1 | D1 | 15 | A12 | /RESET |
| 5 | A2 | D2 | 16 | A13 | /IRQ |
| 6 | A3 | D3 | 17 | A14 | /NMI |
| 7 | A4 | D4 | 18 | A15 | /WAIT |
| 8 | A5 | D5 | 19 | RWB | reserved |
| 9 | A6 | D6 | 20 | /ROMSEL | AUDIO_IN |
| 10 | A7 | D7 | 21 | +5 V | +5 V |
| 11 | A8 | GND | 22 | GND | GND |

- **Why this order:**
  - **Grounds:** at both ends of both rows, and on both sides of PHI2 (B11, B13), as the slot spec asks.
  - **Address and data** run in order along their rows, which keeps a cartridge's routing short.
  - **+5 V** sits beside a ground at each end.
  - **/CART_DET is at B2, beside ground at B1.** A cartridge grounds it with a short trace, and its finger is the shortest (`expansion-slot`).
  - **AUDIO_IN is at B20,** between the reserved contact and +5 V, away from the data lines and PHI2.
  - **The strobes and controls** (/IOSEL, /RESET, /IRQ, /NMI, /WAIT) sit on row B beside PHI2's guard, near the board's slot buffers.
- **A reversed cartridge.** With three +5 V contacts the map can't be symmetric, so a cartridge turned round would short +5 V to ground on A21 and B2. The slot's polyfuse limits the current (power D4). The case's cutout is to be asymmetric so a cartridge enters one way only (risk below). The socket takes a polarising key between contacts [ED-395 pp. 1, 2]. The chosen key, EDAC's 345-240-318, therefore costs no contact [inference; web: digikey.ca, 2026-12-19], and the cartridge carries a matching slot.

### D10. The keyboard controller's programming header

**Choice** [decided: design]. A 1 × 3 header at 2.54 mm, with +5 V, ground and UPDI in that order. They meet pins 2, 3 and 4 of the owner's Microchip Snap or PICkit [MC-SNAP p. 38; MC-PK4 p. 14; MC-PK5 p. 14; decided: owner, 2026-12-19]. UPDI is the ATmega4809's pin 30 in the 40-pin DIP [MCHP-4809 p. 16]. The controller's firmware can then be updated with the chip in its socket. No pull-up is fitted. The ATmega4809 has one on UPDI [MCHP-4809 p. 427], and the PICkit guides forbid a pull-up below 10 kΩ and any pull-down [MC-PK4 p. 30; MC-PK5 p. 31]. *(keyboard-controller: the controller is programmed in place.)*

### D11. Where the connectors go

**Choice** [decided: design]:
- **On the rear edge:**
  - the barrel jack and the power switch (power D1)
  - the DE-9, the DB-25, the two PS/2 sockets and the RCA jack
  - the CF adapter, mounted behind the panel with its card slot at a cutout, and cabled to the IDE header (D13)
- **On top:** the slot, beside the bus buffers (arch D14).
- **Inside:** the IDE header and the adapter's power header, the front-panel header, the UPDI header and the bus probe header.
- **Constraints for the layout change:**
  - **The RCA jack and the video stage** sit with the VDP, away from the regulator's corner (power D10).
  - **The LM386** sits away from the video stage. Its speaker current returns to ground beside it.
  - **The parallel port's three chips** sit between VIA 1 and the DB-25.
  - **The second MAX232EIN** sits beside the first, and both near the DE-9.
  - **The IDE header** sits near the rear edge, close to where the adapter mounts, so the cable stays within 15 cm. RN1, RN2 and the header's pulls sit beside it.
  - **Every metal shell** goes to the ground plane at its connector (power D8).
- The rear edge's order is left to the layout change and the enclosure.

### D12. The current budget's new rows

| Row | Was (power D3) | Now (task 3.4; `hw/board-periphery.md`) |
|---|---|---|
| The beep's driver | 100 mA allowance | the LM386 at full volume: 256.2 mA |
| The parallel port | 15 mA allowance | the three HCT chips, their ΔICC and their pull-ups: 55.7 mA |
| The second MAX232EIN | not counted | 14.7 mA |
| The video transistor | 43.1 mA | unchanged: D4 keeps rev 2's stage |
| The CF card and its adapter | 100 mA for the card [CF-20 p. 30] | the card's 100 mA, through the adapter's fuse (D13), and 10 mA for the adapter's activity LED [MESA-CFADPT p. 1; inference] |
| The panel's LEDs and D7's pull-down | not counted | 4.4 mA: the panel's power LED on its own resistor, the user LED above its 2 mA row, and D7's 10 kΩ (D8, D13) |

- **The new total** is 3,039.8 − 115.0 + 341.0 = 3,265.8 mA, about 3.27 A, within the 3.5 A plan. The board alone is about 2.59 A. Task 3.4 computed it from the filed datasheets, tasks 4.3 and 4.5 added the last 4.4 mA, and `hw/power-and-reset.md`'s budget now carries it.

### D13. The IDE header for the owner's CF adapter

**Choice** [decided: owner, 2026-12-19; circuit, decided: design]. The owner already has a CF-to-IDE adapter, a Mesa CFADPT-CS, and will use its 40-pin, 2.54 mm connector. It replaces the CF socket the power change designed for, and mounts behind the rear panel on a ribbon cable, so the card is still reachable from outside. Its card slot, with a push-button ejector, is on the edge opposite its IDE header, so the slot faces the panel and the cable leaves inboard [MESA-CFADPT pp. 1, 2].

```
                         board                                          rear panel
 I/O bus --33R x 16 (RN1, RN2)--+-- 2 x 20 IDE header ==40-way ribbon, <= 15 cm== CFADPT-CS-NT -- CF card
                                |     28 CSEL to GND (no connection on the adapter)    W1 up: master
          D7 (header side): 10k to GND  29 -DMACK to +5 V through 10k                  W2, W3 right: NORmal
                                      27 IORDY: 1k pull-up (GAL D7); 31 INTRQ: 10k pull-down (GAL D4)

 +5 V --RUSBF075-- 4-pin floppy-style header (1 +5 V, 2-3 GND, 4 open) --lead-- adapter's P1 (4 +5 V, 2-3 GND, 1 key)
```

- **The header.** A shrouded 2 × 20 male header with pin 20 removed, as on a PC motherboard, so a keyed IDE cable fits one way. No stocked header leaves pin 20 out. So pin 20 of a Sullins SBH11-PBPC-D20-ST-BK is pushed out before soldering, or clipped flush [decided: owner, 2026-12-19]. The pinout is the one Mesa gives for the adapter's 40-pin connector [MESA-CFADPT p. 2], which is the standard IDE pinout. *(ide-port: a 40-pin IDE header.)*
- **Only D0–D7 are wired.** The card runs in 8-bit mode, so the BIOS never makes a 16-bit transfer and D8–D15 are left open [inference].
- **The straps that the socket had move to the adapter and the header:**
  - **-ATA SEL,** the card's pin 9, must be grounded for True IDE mode [CF-20 p. 28]. Mesa's datasheet doesn't say how the adapter wires it. The owner's meter check found it grounded [measured: owner's adapter, 2026-12-19]. *(power-and-reset: the CF card starts in True IDE mode.)*
  - **The card's pin 44** must be high in True IDE mode [CF-20 p. 28]. The adapter's jumpers W2 and W3 select NORmal or DMA [MESA-CFADPT p. 2], and they are set to NORmal, since the BIOS uses no DMA. The datasheet doesn't say what either setting does to pin 44; in DMA it likely carries -DMACK from IDE pin 29 [inference]. 10 kΩ from pin 29 to +5 V keeps -DMACK inactive, so pin 44 is high either way. The owner chose not to meter pin 44 [decided: owner, 2026-12-19]. *(ide-port: the card's DMA lines stay inactive.)*
  - **Master or slave** is set by the adapter's jumper W1: up for master [MESA-CFADPT p. 2]. W1 is set up. The adapter leaves IDE pin 28, CSEL, unconnected [MESA-CFADPT p. 2], so the board's ground on it doesn't reach this card. The board grounds it anyway, as ATA requires of a host [T13-ATA6 p. 20], so an adapter that passes CSEL through would also make its card the master [CF-20 p. 27]. *(ide-port: the card is the master.)*
  - **Left open:** DMARQ, since the BIOS uses no DMA; ATA asks the host for a 5.6 kΩ pull-down on it [T13-ATA6 p. 13], which the board leaves out, since nothing reads it; -IOCS16, which only 16-bit transfers use; and -PDIAG and -DASP, the master/slave handshake [CF-20 p. 26], which a single device doesn't need. The adapter has its own activity LED [MESA-CFADPT p. 1].
- **No termination on the adapter.** The CFADPT-CS has passive AC termination on its address and strobe lines "to reduce ringing with long cables"; the CFADPT-CS-NT is the same adapter without it [MESA-CFADPT pp. 1, 2]. The datasheet gives no values. *(ide-port: the adapter's lines are unterminated.)*
  - **Why it matters.** An AC terminator is a resistor and a capacitor in series to ground at the far end. While its capacitor charges, it holds the line part of the way, so a strobe takes longer to reach the card's high threshold [CF-20 p. 32]. How much longer depends on how hard the driver pulls up, which the timing figures don't model [inference]. The write data hold, the tightest CF path, has 6.1 ns of margin with the cable counted (task 3.6).
  - **The choice** [decided: owner, 2026-12-19]. The adapter is a CFADPT-CS-NT, or a CFADPT-CS with its termination removed, as the design recommended. The board's 33 Ω source resistors damp a 15 cm cable without it [inference].
  - **Removing it** is work on the adapter, not the board. The datasheet doesn't say which parts form the termination, so they are identified first, from the adapter or from Mesa.
- **D7's pull-down.** ATA requires the host to hold DD7 low through a 10 kΩ pull-down, and no pull-up, so that a port with no device reads BSY clear [T13-ATA6 p. 13]. A 10 kΩ on the header side of D7's series resistor does the same. It also pulls the I/O bus's D7 low when nothing drives it, which no reader minds. *(ide-port: an empty adapter reads not busy.)*
- **The resistors move to the header.** RN1 and RN2's sixteen 33 Ω resistors sit beside the IDE header, not a socket. ATA-6's typical host series resistors are 33 Ω on the data, address and chip-select lines, but 22 Ω on the strobes [T13-ATA6 p. 15]. It gives them only for Ultra DMA. So the board keeps 33 Ω on all sixteen, the value the timing figures use [inference]. *(power-and-reset: the CF lines pass through series resistors.)*
- **The cable.** A 40-conductor IDE ribbon of 15 cm or less [decided: owner, 2026-12-19]. It is built from two 3M 3417-7640 sockets with 3M 3435-0 keying plugs in position 20, on 3M 3365/40 ribbon [decided: owner, 2026-12-19]. No stocked cable is that short with pin 20 blocked at both ends. The adapter's 40-pin header has pin 20 removed [measured: owner's adapter, 2026-12-19], like the board's, so a keyed cable, with pin 20 blocked at both connectors, fits each end only one way. *(ide-port: a short cable.)*
  - **Capacitance.** 3M's 3365 ribbon has 47.5 pF/m, its unbalanced figure [3M-3365 p. 1], so 15 cm adds about 7 pF a line. With the adapter's header, traces and socket, and the board's header, the timing figures take a budget of 20 pF a line, `cf_cable_pf` [decided: design]. It is added to the card's 50 pF on every CF path, and to IORDY's 30 pF.
  - **What that costs.** Task 3.6 ran the timing checks with it. `cf_series` rises from 3.16 ns to 4.42 ns. The tightest CF margin, the write data hold, falls from 7.3 ns to 6.1 ns. IORDY's rise through its 1 kΩ takes 10.9 ns more, and its margin falls from 103.6 ns to 92.7 ns. All 82 paths still pass (`checks/README.md`).
  - **Ringing.** 15 cm of ribbon is long enough to ring with an ACT part's fast edges [inference]. The 33 Ω at the header, with the driver's own resistance, damps it, and PIO mode 0's long strobes leave it time to settle. The bring-up probes the strobes at the adapter.
  - **Not an 80-conductor cable.** Its extra grounds would ring less, but its three connectors are wired for a host and two drives in fixed places [inference]. At 15 cm and PIO mode 0, 40 conductors are enough [inference].
- **The adapter's power.** Its power connector, P1, is floppy-style: 1 key, 2 and 3 ground, 4 +5 V [MESA-CFADPT p. 2]. It powers the card when a 40-pin cable is used [MESA-CFADPT p. 1]. The board gets a 4-pin, 2.5 mm male header like a floppy drive's, TE's vertical 171825-4 [TE-EIS p. 3]. A lead with a female floppy housing at each end, TE's 171822-4, joins it to the adapter. *(ide-port: the adapter's power is fused.)*
  - **Which way round.** A PC's floppy plug has +5 V on pin 1 and +12 V on pin 4 [IN-ATX12V p. 39]. Mesa numbers P1 from the other end, so a floppy plug's +5 V meets P1's pin 4, and its +12 V meets the key, where no pin is fitted [inference: a PC's +12 V would otherwise reach the card]. The owner's meter check found P1's pin 4 joined to VCC on the adapter's 44-pin connector, and its pins 2 and 3 to IDE ground [measured: owner's adapter, 2026-12-19].
  - **Pin 4** of the board's header, +12 V in a PC, is left open. A plug pushed on one pin off can then put 12 V nowhere, and a plug turned round puts the open pin on the adapter's +5 V, so the adapter simply gets no power [inference].
  - **The fuse.** The +5 V passes a RUSBF075, the PS/2 ports' part [LF-RUSBF pp. 1–2]. A short in the lead, the adapter or a card then trips it rather than pulling down the rail.
  - **The draw.** A CompactFlash storage card draws at most 100 mA [CF-20 p. 30], and it must not support Power Level 1 [CF-20 p. 50]. The budget's 100 mA for the card stands (power D3), and D12 adds 10 mA for the adapter's LED. Only CF+ cards, such as microdrives, may draw 500 mA, after the host enables it [CF-20 p. 30]; the board doesn't support them.
  - **The voltage.** From the rail's low point, 4.821 V (`hw/power-and-reset.md`), less the fuse and the lead at 110 mA (the card and the adapter's LED), the adapter stays above the card's 4.5 V [CF-20 p. 30]. Task 4.5 computes it. *(ide-port: the adapter's supply holds up.)*
- **Changing the card.** As before, a card changed with the power on isn't relied on until a power cycle [CF-20 p. 56]. "Switch off before changing the card" stays in the user manual.

**Alternatives considered:**
- **A CF socket on the board.** The owner chose their adapter. It also spares the spike the search for a through-hole CF socket, which may not exist.
- **The adapter plugged straight onto the board.** The owner chose a cable, so the adapter can sit at the rear panel wherever the layout puts the header.
- **No fuse on the adapter's power.** The socket had none. A cable and a plug that can go on one pin off are new ways to short +5 V.
- **The adapter's 44-pin, 2 mm connector.** Its pins 41 and 42 carry VCC [MESA-CFADPT p. 2], so one 44-way cable would carry the power and the lead would go. The owner chose the 40-pin connector, and 2 mm headers and 44-way cables are harder to find than 40-pin IDE ones [inference]. The fuse would stay either way.
- **Keeping the AC termination.** It would need the termination's values and a timing model that includes the driver's output resistance. A cable of 15 cm or less doesn't need it [inference]. The owner chose not to keep it [decided: owner, 2026-12-19].

## Risks / Trade-offs

- **[The adapter's termination is left on]** → The owner chose an unterminated adapter (D13). Task 4.5 records it for assembly, and the bring-up checks it before the strobes are probed.
- **[The power lead goes on the wrong way]** → The board's pin 4 is open and the adapter's pin 1 is a key, so a lead turned round gives no power, and a short from a plug one pin off trips the fuse. The lead and P1 are checked with a meter before the first power (D13).
- **[The IDE cable rings]** → 33 Ω at the header, a cable of 15 cm or less, and PIO mode 0's long strobes. The bring-up probes the strobes at the adapter (D13).
- **[The adapter's jumper is left at slave]** → The adapter ignores CSEL, so only W1 sets it. Task 4.5 lists the jumper settings for assembly, and the bring-up checks that the card answers as device 0.
- **[The VIA's bus holders are stronger, or weaker, than assumed]** → The 2.2 kΩ pull-ups beat the datasheet's worst case. The bring-up measures each pin's level in reset (task 5.2).
- **[The budget's margin shrinks]** → About 3.27 A against 3.5 A. With every uncertainty the power change listed (+225 mA of ΔICC, +59 mA of SRAM), it would be about 3.55 A, 50 mA over. The GAL rows are a bound taken at 15 MHz, so the measured current at bring-up (power bring-up step 15) is expected well below. A 16 Ω speaker would halve the LM386's worst case if needed [inference].
- **[The LM386 picks up the regulator or the bus]** → Its pin 7 bypass, its own supply decoupling, and placement away from the regulator and the VDP. The regulator switches at 225–280 kHz [TI-LM2678 p. 6], far above hearing. The bring-up listens at full volume with the beep off.
- **[A cartridge inserted backwards]** → The case's cutout is asymmetric. The slot's polyfuse limits a +5 V short (D9). The enclosure change carries the rule.
- **[The status inversion confuses firmware]** → The `parallel-port` spec states it, with scenarios.
- **[The 2N4401 is out of production]** → D4 names the figures an equivalent must meet.
- **[The panel's reset lead picks up noise]** → The DS1813 needs a low of at least 1 µs to start a reset [MX-DS1813 p. 4]. The bring-up checks for spurious resets with a long panel lead.

## Migration Plan

No board exists yet, so nothing is migrated. The schematic change takes its parts, nets and pin tables from this design and `hw/board-periphery.md`. The enclosure change takes the rear edge's connectors and the front panel's controls.

## Open Questions

- **The speaker's mounting** belongs to the enclosure change. The chosen speaker has no mounting holes (D1).
