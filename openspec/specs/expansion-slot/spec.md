# expansion-slot Specification

## Purpose

Defines the cartridge slot as a contract for cartridges: its form, its signals, its two address windows, its timing, and its electrical rules. A cartridge can be designed from this spec and the `memory-map` and `boot-rom` specs alone.

## Requirements

### Requirement: A vertical, top-loading 44-contact card edge
The slot SHALL be a vertical card-edge socket reached through the top of the case, with 2 × 22 contacts at 2.54 mm pitch. A cartridge's edge SHALL match the board thickness the chosen socket specifies: EDAC's 395-044-520-202 takes 1.37–1.78 mm (0.054–0.070 in), so a cartridge SHALL be a 1.6 mm (0.062 in) board. [decided: owner; ED-395 pp. 1, 2]

#### Scenario: Inserting a cartridge
- **WHEN** a cartridge with 22 fingers a side at 2.54 mm pitch is pushed down through the case's opening
- **THEN** the case's cutout guides it into the socket, and every finger meets its contact

#### Scenario: A cartridge's thickness
- **WHEN** a cartridge is ordered from a board house
- **THEN** it is specified as 1.6 mm thick, inside the socket's 1.37–1.78 mm range

### Requirement: The slot's signals
The slot SHALL carry exactly these signals: A0–A15, D0–D7, RWB, PHI2, /ROMSEL, /IOSEL, /RESET, /IRQ, /NMI, /WAIT, /CART_DET, AUDIO_IN, +5 V on 3 contacts, ground on 6, and 1 reserved contact. Ground SHALL be spread along both rows, with ground contacts on both sides of PHI2. [decided: owner; decided: design]

#### Scenario: The reserved contact
- **WHEN** a cartridge is designed
- **THEN** it leaves the reserved contact unconnected, and the board connects nothing to it

### Requirement: Signal directions
A0–A15, RWB, PHI2, /ROMSEL, /IOSEL and /RESET SHALL be driven by the board. D0–D7 SHALL be bidirectional. /IRQ, /NMI and /WAIT SHALL be driven only low by a cartridge, with pull-ups on the board. /CART_DET SHALL be grounded by a cartridge. AUDIO_IN SHALL be an analog input to the board. [decided: design]

#### Scenario: No cartridge fitted
- **WHEN** the slot is empty
- **THEN** /IRQ, /NMI and /WAIT read high and /CART_DET reads high

### Requirement: Every slot signal is buffered
The board SHALL buffer every signal it drives to the slot, through a series resistor of about 33 Ω. It SHALL enable the slot's data buffer only during accesses to the cartridge's two windows. A fault on the slot's data lines SHALL NOT disturb any other access. [decided: owner; decided: design]

#### Scenario: A shorted data line
- **WHEN** a faulty cartridge holds slot D3 low
- **THEN** reads from RAM, the flash and the motherboard I/O page return correct data

### Requirement: The ROM window
For any access to banks $F0–$F7 with VDA or VPA high, the board SHALL drive /ROMSEL low for the whole access, with the bank's 16-bit offset on A0–A15. The access SHALL take 1 wait state. [decided: owner; decided: design]

#### Scenario: A ROM read
- **WHEN** the CPU reads $F0:1234
- **THEN** /ROMSEL is low for the two PHI2 cycles of the access, A0–A15 read $1234, and RWB is high

### Requirement: ROM-window read timing
A cartridge that drives D0–D7 from a memory with an access time of 120 ns or less, enabled by /ROMSEL and RWB, SHALL be read correctly at 8 MHz. That SHALL hold in the cycle after an I/O-bus or slot I/O access too, when A0–A15 reach the slot only after PHI2 rises. The timing script confirms this figure. [decided: design]

#### Scenario: A 120 ns flash on a cartridge
- **WHEN** a cartridge's 120 ns flash has its chip enable on /ROMSEL and its output enable on RWB, and the CPU reads every address of the window
- **THEN** every byte read matches the flash's contents

### Requirement: ROM-window writes
A write to the ROM window SHALL keep valid data on D0–D7 for the whole final PHI2-high phase of the access, until PHI2 falls. Data in the access's earlier PHI2-high phase are undefined. A cartridge RAM that writes while PHI2 is high SHALL therefore end up with the correct byte. [decided: design]

#### Scenario: Writing cartridge RAM
- **WHEN** a cartridge RAM's write enable is /ROMSEL, PHI2 and RWB low, and the CPU writes $A5 to $F0:2000
- **THEN** $F0:2000 then reads $A5

### Requirement: The I/O strobe
For an access to $00:DE00–$00:DEFF with VDA high, the board SHALL pulse /IOSEL low exactly once. The pulse SHALL start after PHI2 rises in the access's first cycle, and end at the final PHI2 rise for a write or the final PHI2 fall for a read. The access SHALL take 2 wait states. [decided: design]

#### Scenario: One pulse per access
- **WHEN** the CPU writes $00:DE00 once
- **THEN** /IOSEL falls exactly once during the access

### Requirement: Cartridges strobe with /IOSEL, never PHI2
A cartridge's I/O registers SHALL take /IOSEL with RWB as their only strobe. PHI2 pulses on every waited cycle, so a register strobed with PHI2 would see one access as several. [checklist; decided: design]

#### Scenario: A cartridge register with a read side effect
- **WHEN** the CPU reads a cartridge's receive register once, using /IOSEL with RWB high as its read strobe
- **THEN** the cartridge's receive pointer advances by exactly one

### Requirement: I/O-strobe timing
For an I/O write, data SHALL be valid at the slot ≥ 150 ns before /IOSEL rises, and held ≥ 40 ns after it. For an I/O read, a cartridge SHALL drive valid data within 200 ns of /IOSEL falling, and stop driving within 50 ns of /IOSEL rising. A0–A15 SHALL stay valid ≥ 20 ns after /IOSEL rises, and RWB SHALL be valid for as long as /IOSEL is low. The timing script confirms these figures. [decided: design]

#### Scenario: A cartridge latch
- **WHEN** a cartridge latches D0–D7 on /IOSEL's rising edge during a write
- **THEN** it latches the byte the CPU wrote

### Requirement: Cartridges may extend an access with /WAIT
A cartridge SHALL be able to extend any access to its windows by pulling /WAIT low ≥ 10 ns before PHI2 rises in the cycle that would otherwise end the access. It SHALL stop pulling /WAIT ≥ 30 ns before PHI2 rises in the cycle that is to end the access. /WAIT SHALL be an input to the board's wait-state logic only, never connected to the CPU's RDY. [MC-22V10 p. 4; decided: owner; decided: design]

#### Scenario: A slow cartridge device
- **WHEN** a cartridge pulls /WAIT low during an I/O read, and stops pulling it 30 ns before the PHI2 rise three cycles later
- **THEN** the access ends at that cycle's PHI2 fall, and /IOSEL stays low until then

### Requirement: Cartridge interrupts
A cartridge that drives /IRQ SHALL provide a register in its I/O page that shows its request and clears it. A cartridge SHALL drive /NMI only in pulses, because the keyboard controller shares /NMI and the CPU takes NMI on an edge. [WDC-816 p. 14; decided: design]

#### Scenario: Servicing a cartridge interrupt
- **WHEN** a cartridge raises /IRQ and the handler reads and clears the cartridge's request register
- **THEN** the cartridge releases /IRQ

### Requirement: Cartridge detection
The board SHALL pull /CART_DET up, and firmware SHALL read it on VIA 2's PB5. A cartridge SHALL ground it. [decided: owner]

#### Scenario: Detecting a cartridge at boot
- **WHEN** the machine starts with a cartridge fitted
- **THEN** VIA 2's PB5 reads 0

### Requirement: Cartridges are changed with power off
Cartridges SHALL be inserted and removed only with the power off. A cartridge's ground and +5 V fingers SHALL be longer than its signal fingers, and its /CART_DET finger shorter, so an accidental insertion with the power on makes ground first. [decided: owner]

#### Scenario: Staggered fingers
- **WHEN** a cartridge's fingers are inspected
- **THEN** its ground and +5 V fingers reach furthest, and its /CART_DET finger is the shortest

### Requirement: Cartridges larger than 64K switch their own banks
A cartridge with more than 64K of memory SHALL map it into the ROM window through registers in its own I/O page. [decided: owner]

#### Scenario: A 256K cartridge
- **WHEN** firmware writes 2 to a 256K cartridge's bank register
- **THEN** the ROM window shows the cartridge's third 64K

### Requirement: AUDIO_IN is quiet when unused
AUDIO_IN SHALL accept a line-level signal of up to 1 V peak-to-peak, centred on any DC level from 0 to 5 V. The board SHALL AC-couple it and load it with at least 10 kΩ, and SHALL hold it at ground through a resistor when no cartridge drives it, so it adds no audible noise. Its share of the volume is set by the `audio` spec. [decided: design]

#### Scenario: An empty slot
- **WHEN** the slot is empty and the beep is silent
- **THEN** the audio output carries no signal from AUDIO_IN

#### Scenario: A cartridge's sound
- **WHEN** a cartridge drives a 1 V peak-to-peak tone on AUDIO_IN, biased at 2.5 V
- **THEN** the tone sounds from the speaker, and the cartridge's output sees a load of at least 10 kΩ

### Requirement: Cartridge power
A cartridge SHALL draw at most 300 mA from the slot's +5 V. The board SHALL feed the slot's +5 V through a resettable fuse, and SHALL keep it at 4.75 V or more at the slot's contacts for any draw up to 300 mA. [decided: owner]

#### Scenario: A cartridge at its limit
- **WHEN** a cartridge draws 300 mA, with the board's +5 V at its lowest allowed level
- **THEN** +5 V at the slot's contacts reads ≥ 4.75 V

#### Scenario: A shorted cartridge
- **WHEN** a faulty cartridge shorts +5 V to ground
- **THEN** the slot's fuse limits the current, no part on the board is damaged, and the slot works again once the cartridge is removed and the fuse has cooled

### Requirement: /RESET follows the machine's reset
The slot's /RESET SHALL be low whenever the machine is in reset: from power-up until at least 100 ms after +5 V has passed 4.50 V, and for at least 100 ms after a manual reset is released. It SHALL go high only while the board's +5 V is above the supervisor's trip point. A cartridge SHALL treat /RESET as asynchronous to PHI2. [MX-DS1813 p. 4; decided: design]

#### Scenario: Power-up
- **WHEN** the machine is switched on with a cartridge fitted
- **THEN** /RESET stays low until at least 100 ms after +5 V has passed 4.50 V, and rises once

#### Scenario: A reset from the keyboard
- **WHEN** Ctrl, Alt and Delete are pressed together
- **THEN** /RESET falls with the CPU's RESB, and rises with it at least 100 ms later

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
