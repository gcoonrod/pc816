# composite-video Specification

## Purpose

Defines PC816's composite video output: the load the TMS9118's COMPVID needs, the buffered signal that leaves the board for a 75 Ω monitor, and the protection between the RCA jack and the VDP, which can't be replaced.

## Requirements

### Requirement: COMPVID is loaded
The TMS9118's COMPVID output SHALL be loaded with at least 470 Ω to ground on the board. [TI-9118 p. 4-5]

#### Scenario: Inspecting the board
- **WHEN** the board's video circuit is inspected
- **THEN** a resistor of at least 470 Ω runs from COMPVID to ground, and the monitor's load reaches COMPVID only through the buffer

### Requirement: The output drives a 75 Ω monitor
The board's video output SHALL drive a 75 Ω composite input with 0.7–1.3 V from sync tip to peak white, through a buffer, so the monitor's load never loads COMPVID directly. [TI-9118 p. 4-2; measured: rev 2, 2026-12-12; inference]

#### Scenario: The levels at a monitor
- **WHEN** a scope across a 75 Ω termination at the RCA jack measures a white screen with its sync
- **THEN** sync tip to peak white is 0.7–1.3 V

#### Scenario: A picture
- **WHEN** a composite monitor or TV is connected and the VDP shows each of its screen modes
- **THEN** the picture is stable and correctly coloured

### Requirement: The jack is clamped
Static discharged onto the RCA jack's centre pin SHALL be clamped to +5 V and ground at the jack, so it reaches the VDP only through the buffer. [decided: design]

#### Scenario: Inspecting the board
- **WHEN** the board is inspected
- **THEN** a diode from the jack's centre pin to +5 V and another to ground sit next to the jack, and the jack's shell goes to the ground plane there

### Requirement: A video test point
The board SHALL carry a test point on COMPVID with a ground point beside it, so a scope can trigger on the video's sync, one pulse per line. [TI-DM p. 3-8; decided: design]

#### Scenario: Triggering on sync
- **WHEN** a scope probe is on the COMPVID test point, grounded at the point beside it
- **THEN** the scope shows a sync pulse every 63.7 µs or so
