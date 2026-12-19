# audio Specification

## Purpose

Defines how PC816 makes sound: the beep from VIA 2's PB7 and the cartridge slot's AUDIO_IN, mixed and amplified to one speaker. Firmware, cartridges and the bring-up rely on this contract.

## Requirements

### Requirement: The beep sounds from the speaker
A square wave on VIA 2's PB7, made by timer 1 running freely, SHALL sound from the speaker at any frequency from 200 Hz to 5 kHz. [decided: owner; decided: design]

#### Scenario: A 1 kHz beep
- **WHEN** firmware sets timer 1 to toggle PB7 at 1 kHz, with the volume trimmer at its middle setting
- **THEN** a steady 1 kHz tone sounds from the speaker

### Requirement: A steady PB7 is silent
The speaker SHALL be silent, and SHALL carry no DC current, whenever PB7 is steady: held high, held low, or floating as the VIA leaves it during and after reset [WDC-VIA p. 36]. [decided: design]

#### Scenario: Reset
- **WHEN** the machine is in reset, or has just left it with PB7 still an input
- **THEN** the speaker makes no sound

#### Scenario: PB7 left high
- **WHEN** firmware stops timer 1 with PB7 high and leaves it there
- **THEN** the speaker falls silent, and no DC current flows through it

### Requirement: AUDIO_IN is mixed with the beep
A signal on the slot's AUDIO_IN SHALL sound from the speaker together with the beep, each at a fixed share of the volume, without either source loading the other. [decided: design]

#### Scenario: A cartridge plays while the machine beeps
- **WHEN** a cartridge drives a 1 V peak-to-peak tone on AUDIO_IN while PB7 beeps at a different pitch
- **THEN** both tones sound from the speaker at once

### Requirement: One volume control
One trimmer on the board SHALL set the speaker's volume for the beep and AUDIO_IN together, from silent to the amplifier's full output. [decided: owner, 2026-12-19]

#### Scenario: Turning the volume down
- **WHEN** the trimmer is turned to its lowest setting while PB7 beeps and a cartridge plays
- **THEN** the speaker is silent

### Requirement: The amplifier's draw is budgeted
The audio amplifier's worst-case draw from +5 V, at full volume with the beep sounding, SHALL be a row of the +5 V current budget, and the budget SHALL still be within 5 A (`power-and-reset`). [decided: design; decided: owner, 2026-12-19]

#### Scenario: The budget
- **WHEN** the current budget is recomputed with the amplifier's worst case
- **THEN** the total is at most 5 A
