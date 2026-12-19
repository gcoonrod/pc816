# expansion-slot

## ADDED Requirements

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
