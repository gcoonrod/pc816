# expansion-slot

## ADDED Requirements

### Requirement: The slot's contact map
The slot's contacts SHALL be assigned as below. Row A is a cartridge's component side, contact 1 at its left end seen from that side, fingers down. Row A: 1 GND, 2 +5 V, 3–18 A0–A15, 19 RWB, 20 /ROMSEL, 21 +5 V, 22 GND. Row B: 1 GND, 2 /CART_DET, 3–10 D0–D7, 11 GND, 12 PHI2, 13 GND, 14 /IOSEL, 15 /RESET, 16 /IRQ, 17 /NMI, 18 /WAIT, 19 reserved, 20 AUDIO_IN, 21 +5 V, 22 GND. [decided: design]

#### Scenario: Laying out a cartridge
- **WHEN** a cartridge's edge is laid out from the map
- **THEN** its address lines run in order along row A, its data lines along row B, and every signal in the slot's signal list has exactly one contact

#### Scenario: PHI2's neighbours
- **WHEN** the map is checked against the slot's signal requirement
- **THEN** B11 and B13, on either side of PHI2, are ground, and ground contacts sit at both ends of both rows

#### Scenario: Grounding /CART_DET
- **WHEN** a cartridge grounds /CART_DET
- **THEN** it can join B2 to the ground finger beside it, B1

## MODIFIED Requirements

### Requirement: A vertical, top-loading 44-contact card edge
The slot SHALL be a vertical card-edge socket reached through the top of the case, with 2 × 22 contacts at 2.54 mm pitch. A cartridge's edge SHALL match the board thickness the chosen socket specifies: EDAC's 395-044-520-202 takes 1.37–1.78 mm (0.054–0.070 in), so a cartridge SHALL be a 1.6 mm (0.062 in) board. [decided: owner; ED-395 pp. 1, 2]

#### Scenario: Inserting a cartridge
- **WHEN** a cartridge with 22 fingers a side at 2.54 mm pitch is pushed down through the case's opening
- **THEN** the case's cutout guides it into the socket, and every finger meets its contact

#### Scenario: A cartridge's thickness
- **WHEN** a cartridge is ordered from a board house
- **THEN** it is specified as 1.6 mm thick, inside the socket's 1.37–1.78 mm range

### Requirement: AUDIO_IN is quiet when unused
AUDIO_IN SHALL accept a line-level signal of up to 1 V peak-to-peak, centred on any DC level from 0 to 5 V. The board SHALL AC-couple it and load it with at least 10 kΩ, and SHALL hold it at ground through a resistor when no cartridge drives it, so it adds no audible noise. Its share of the volume is set by the `audio` spec. [decided: design]

#### Scenario: An empty slot
- **WHEN** the slot is empty and the beep is silent
- **THEN** the audio output carries no signal from AUDIO_IN

#### Scenario: A cartridge's sound
- **WHEN** a cartridge drives a 1 V peak-to-peak tone on AUDIO_IN, biased at 2.5 V
- **THEN** the tone sounds from the speaker, and the cartridge's output sees a load of at least 10 kΩ
