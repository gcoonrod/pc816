# ide-port Specification

## Purpose

The board's connection to the owner's CF-to-IDE adapter, a Mesa CFADPT-CS, which holds the CF card in 8-bit True IDE mode on the buffered I/O bus. It covers the 40-pin IDE header and its unused pins, the jumpers and straps that make the card the master, the adapter's power, its lack of termination, and the cable between them.

## Requirements

### Requirement: A 40-pin IDE header for the CF adapter
The board SHALL carry a shrouded 2 × 20 male header at 2.54 mm, with pin 20 removed as the key, in the adapter's pinout. The wired pins SHALL be:
- 1 -RESET; 3, 5, 7, 9, 11, 13, 15 and 17 D7 down to D0; 2, 19, 22, 24, 26, 30 and 40 ground
- 23 -IOWR; 25 -IORD; 27 IORDY; 28 CSEL; 29 -DMACK; 31 INTRQ
- 33 A1; 35 A0; 36 A2; 37 -CS0; 38 -CS1

The even pins 4–18 (D8–D15), 21 (DMARQ), 32 (-IOCS16), 34 (-PDIAG) and 39 (-DASP) SHALL be left open. [decided: owner, 2026-12-19; MESA-CFADPT p. 2]

#### Scenario: A standard IDE cable
- **WHEN** a 40-conductor IDE cable whose connector blocks pin 20 is plugged into the header
- **THEN** it fits only one way, with its pin 1 on the board's -RESET

#### Scenario: Reading the card's status
- **WHEN** the CPU reads `$00:DF87` with a card in the adapter
- **THEN** the adapter sees -CS0 low, -CS1 high, A2–A0 = 111 and -IORD low, and the card's status reaches the CPU on D0–D7

### Requirement: An empty adapter reads not busy
D7 at the header SHALL be held low through 10 kΩ, as ATA requires of a host, on the header's side of its series resistor, so a status read with no card answering returns bit 7, BSY, clear. [T13-ATA6 p. 13; decided: design]

#### Scenario: No card
- **WHEN** no card is in the adapter, or the cable is unplugged, and the CPU reads the status register
- **THEN** bit 7 reads 0, so firmware waiting for BSY to clear stops waiting

### Requirement: The card is the master
The adapter's master/slave jumper, W1, SHALL be set up, for master, since the adapter leaves IDE pin 28 unconnected. IDE pin 28, CSEL, SHALL still be grounded, as a PC host grounds it, so an adapter that passes CSEL through also makes its card the master. [MESA-CFADPT p. 2; CF-20 p. 27; decided: design]

#### Scenario: The card at power-up
- **WHEN** the machine is switched on with a card in the adapter and W1 up
- **THEN** the card answers as device 0

### Requirement: The card's DMA lines stay inactive
The adapter's jumpers W2 and W3 SHALL be set right, for NORmal rather than DMA. IDE pin 29, -DMACK, SHALL be pulled up to +5 V through about 10 kΩ, so the card's pin 44 is high, as True IDE mode needs, whichever way W2 and W3 route it. [MESA-CFADPT p. 2; CF-20 p. 28; decided: design]

#### Scenario: Pin 29 at rest
- **WHEN** the board is powered with the adapter connected and the BIOS idle
- **THEN** IDE pin 29 reads high, so -DMACK is inactive

### Requirement: The adapter's power is fused
The board SHALL supply the adapter's +5 V through a 4-pin, 2.5 mm header in the floppy-drive power pinout: 1 +5 V, 2 and 3 ground, 4 unconnected. No +12 V SHALL reach the header. The lead SHALL carry the header's +5 V to the adapter's power connector pin 4, and ground to its pins 2 and 3. The +5 V SHALL come through a resettable fuse rated to hold 0.75 A. [IN-ATX12V p. 39; MESA-CFADPT p. 2; LF-RUSBF pp. 1–2; decided: design]

#### Scenario: The lead before first power
- **WHEN** the lead is plugged into the board's header, with the adapter not yet connected, and the board is powered
- **THEN** +5 V appears only on the lead contact that meets the adapter's pin 4, and the contacts that meet pins 2 and 3 are ground

#### Scenario: A plug pushed on one pin off
- **WHEN** the power lead's plug is pushed onto the header one pin off
- **THEN** no +12 V reaches the adapter, the fuse limits any short of +5 V to ground, and no part is damaged

### Requirement: The adapter's supply holds up
The adapter's +5 V SHALL be at least 4.5 V while a card draws 100 mA, the most a CompactFlash storage card may draw, and the adapter's activity LED is lit. [CF-20 pp. 30, 50; decided: design]

#### Scenario: A card at full draw
- **WHEN** a card draws 100 mA and the adapter's activity LED is lit, with the board's +5 V at its lowest
- **THEN** the adapter's +5 V pin reads at least 4.5 V

### Requirement: The adapter's lines are unterminated
The adapter SHALL have no termination on its address and strobe lines: a CFADPT-CS-NT, or a CFADPT-CS with its AC termination removed. [MESA-CFADPT pp. 1, 2; decided: owner, 2026-12-19]

#### Scenario: Checking the adapter
- **WHEN** the adapter is fitted
- **THEN** it is a CFADPT-CS-NT, or a CFADPT-CS whose termination parts are absent

### Requirement: A short cable
The cable from the header to the adapter SHALL be a 40-conductor IDE ribbon cable no longer than 15 cm, keyed by a blocked pin 20 at both connectors, since both headers have pin 20 removed. Each strobe SHALL cross the card's input thresholds once per access, with no ringing back across them. [decided: owner, 2026-12-19; measured: owner's adapter, 2026-12-19; decided: design]

#### Scenario: Strobes at the adapter
- **WHEN** -IORD and -IOWR are probed at the adapter's header during reads and writes of the card
- **THEN** each falls and rises once per access, and no ringing crosses back over the card's 0.8 V low or 4.05 V high [CF-20 p. 32]
