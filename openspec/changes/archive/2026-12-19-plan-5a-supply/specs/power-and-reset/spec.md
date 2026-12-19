## MODIFIED Requirements

### Requirement: A 12 V input on a barrel jack, with a power switch
The board SHALL take 12 V DC from an external adapter rated for at least 4 A, through a 5.5 × 2.1 mm centre-positive barrel jack. A power switch SHALL break the input before the regulator. [decided: owner; decided: owner, 2026-12-19]

#### Scenario: Switching on
- **WHEN** a 12 V, 4 A centre-positive adapter is plugged in and the switch is turned on
- **THEN** +5 V comes up, and the machine starts

#### Scenario: Switched off
- **WHEN** the adapter is plugged in and the switch is off
- **THEN** no current flows into the regulator, and the power LED is dark

### Requirement: The input current is limited by a resettable fuse
A resettable fuse at the input SHALL limit the current a fault behind it can draw from an adapter able to supply more than the fuse's trip current. With an adapter that limits its own current below that, the adapter's limit MAY stop a fault instead. The fuse SHALL NOT trip while +5 V delivers 5 A, at the case's highest internal temperature. [decided: owner; decided: owner, 2026-12-19]

#### Scenario: A short behind the fuse
- **WHEN** the regulator's input is shorted to ground with the switch on
- **THEN** the fuse, or the adapter's own current limit if that is lower, limits the current, and after the short is cleared and the fuse has cooled, the board works

#### Scenario: Full load
- **WHEN** the board, two PS/2 devices and a cartridge all draw their maximum
- **THEN** the input fuse does not trip

#### Scenario: The full plan
- **WHEN** a bench load on +5 V brings the regulator's output to 5 A for an hour in the closed case
- **THEN** the input fuse does not trip

### Requirement: The regulator's output is 4.85–5.15 V
The +5 V regulator's DC output SHALL stay within 4.85–5.15 V at every load from 0.1 A to 5 A, at every input voltage the 12 V adapter supplies, and at every temperature inside the case. [TI-LM2678 p. 5; decided: owner, 2026-12-19]

#### Scenario: Full load
- **WHEN** the board's load and a bench load on +5 V together draw 5 A from the regulator
- **THEN** +5 V at the regulator's output reads 4.85–5.15 V

#### Scenario: Light load
- **WHEN** only the regulator, the supervisor and the power LED are fitted
- **THEN** +5 V at the regulator's output reads 4.85–5.15 V

### Requirement: +5 V supplies 5 A
+5 V SHALL deliver 5 A continuously inside the closed case, with the regulator's junction at or below 125 °C at the case's highest internal temperature. The board's own worst case, plus 375 mA for the PS/2 devices and 300 mA for a cartridge, SHALL be at most 5 A, by a current budget that records each figure's source. [TI-LM2678 p. 4; decided: owner, 2026-12-19]

#### Scenario: The budget
- **WHEN** the board's worst-case current, taken from each part's datasheet, is added to 375 mA for the PS/2 devices and 300 mA for a cartridge
- **THEN** the total is at most 5 A

#### Scenario: An hour at 5 A
- **WHEN** a bench load on +5 V brings the regulator's output to 5 A for an hour in the closed case
- **THEN** +5 V stays within 4.85–5.15 V, and the regulator's tab temperature, corrected to the case's highest internal temperature, puts its junction at or below 125 °C

## RENAMED Requirements

- FROM: `### Requirement: +5 V supplies 3.5 A`
- TO: `### Requirement: +5 V supplies 5 A`
