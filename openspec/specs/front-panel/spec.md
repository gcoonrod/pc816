# front-panel Specification

## Purpose

Defines the one header that joins PC816's board to the controls and indicators the case carries: the reset button, the power LED, the user LED and the speaker. The enclosure's panel wiring and the board can be made from it apart.

## Requirements

### Requirement: One keyed header with a fixed pinout
The board SHALL carry one shrouded, keyed 2 × 5 header at 2.54 mm pitch, wired: 1 RESET, 2 ground, 3 power LED +, 4 power LED −, 5 user LED +, 6 user LED −, 7 speaker +, 8 speaker −, 9 and 10 unconnected. [decided: owner, 2026-12-19; decided: design]

#### Scenario: Wiring the panel
- **WHEN** a panel cable is made with a 2 × 5 IDC socket, following the pinout
- **THEN** it fits the header one way only, and each control and indicator meets its pins

### Requirement: The reset pins start a manual reset
Joining the header's RESET pin to its ground pin, through a momentary button, SHALL start a manual reset, held until at least 100 ms after the button is released however its contacts bounce (`power-and-reset`). [MX-DS1813 pp. 2, 4]

#### Scenario: Pressing the panel's button
- **WHEN** the case's reset button is pressed and released
- **THEN** the machine resets once

### Requirement: LEDs need no resistor at the panel
The board SHALL set each LED's current with its own resistor, so a bare LED wired across either pair of LED pins, anode to +, lights at a current within a 3 mm indicator LED's rating. [decided: design]

#### Scenario: Fitting a bare LED
- **WHEN** a 3 mm green LED with no resistor is wired to pins 3 and 4, and the machine is switched on
- **THEN** it lights steadily, at no more than 5 mA

### Requirement: The user LED starts dark
The user LED SHALL be dark from power-up, through reset, until firmware turns it on, although VIA 2's PB6 floats during reset [WDC-VIA p. 36]. [decided: design]

#### Scenario: Power-up
- **WHEN** the machine powers up and stays in reset
- **THEN** the user LED stays dark

### Requirement: The board runs with nothing connected
With nothing plugged into the header, the board SHALL run normally: no reset is held, and the audio amplifier stays stable with no speaker. [decided: design]

#### Scenario: A bare board
- **WHEN** the board runs its function test with the header empty, while firmware beeps
- **THEN** the test passes, and the amplifier's output shows no oscillation on a scope
