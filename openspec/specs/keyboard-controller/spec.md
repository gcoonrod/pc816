# keyboard-controller Specification

## Purpose

Defines the controller that reads a PS/2 keyboard and a PS/2 mouse for the 65C816. It covers the link to VIA 2, the messages it sends, the commands it accepts, and its reset and break outputs. The controller's firmware and the BIOS can then be built and tested apart.

## Requirements

### Requirement: Bytes to the CPU through VIA 2's port A
The controller SHALL present each byte for the CPU on VIA 2's PA0–PA7, latched into the VIA by a CA1 edge. It SHALL NOT present the next byte until the CPU's read of port A has been signalled back on CA2. [decided: owner]

#### Scenario: The CPU is slow to read
- **WHEN** the controller has presented a byte and the CPU hasn't read port A
- **THEN** the controller holds its next byte, and the CPU later reads every byte in order

### Requirement: Commands from the CPU through VIA 2's shift register
The CPU SHALL send command bytes with VIA 2's shift register, shifting out under timer 2 on CB1 and CB2, into the controller's serial input. Bytes within one command SHALL be at least 20 µs apart. The CPU SHALL NOT start a command until the previous command's reply has arrived. [decided: owner; inference]

#### Scenario: Two commands in a row
- **WHEN** the CPU sends "set LEDs" and then "set typematic rate", waiting for the first reply before sending the second
- **THEN** the controller carries out both and replies to each, in order

### Requirement: Message framing
Every message to the CPU SHALL start with a tag byte that fixes its length:

| Tag | Bytes after it | Message |
|---|---|---|
| $01 | key, modifiers | key pressed or repeated |
| $02 | key, modifiers | key released |
| $03 | 3 | a mouse packet, as the mouse sent it |
| $04 | command, result | a reply |
| $05 | device, state | a device's status |
| $06 | none | the queue overflowed |

Tag $00 SHALL never be sent. [decided: design]

#### Scenario: The first byte after a link reset
- **WHEN** the CPU sends the link-reset command
- **THEN** the controller discards its queue, and the next byte the CPU reads is a tag

### Requirement: Key numbers and modifiers
The key byte SHALL be the key's USB HID usage ID from the Keyboard/Keypad page ($07), whatever scan codes the keyboard sent. The modifiers byte SHALL use the bit layout of the HID boot report: bits 0–3 for left Ctrl, Shift, Alt and GUI, and bits 4–7 for the right ones. It SHALL give the state after the event. [USB-HUT pp. 89–94; USB-HID p. 56; decided: design]

#### Scenario: Shift and A
- **WHEN** left Shift is pressed, then A is pressed
- **THEN** the CPU receives $01 $E1 $02, then $01 $04 $02

#### Scenario: A key with a multi-byte scan code
- **WHEN** Print Screen is pressed
- **THEN** exactly one key event arrives, for usage $46, with no Shift event

#### Scenario: A key with no release code
- **WHEN** Pause is pressed
- **THEN** a press and then a release for usage $48 arrive

### Requirement: Key repeats
A key repeat SHALL be sent as a press of a key that is already down. The controller SHALL drop a repeat that arrives sooner than 400 ms after its key's press, and a repeat of any key other than the last pressed. [KBD-3; IBM-KBD p. 19]

#### Scenario: A held key
- **WHEN** A is held down long enough to repeat
- **THEN** the CPU receives a press for A, then further presses for A, then one release

### Requirement: Whole mouse packets only
The controller SHALL forward only whole 3-byte mouse packets. When a byte is lost, it SHALL drop that packet and resynchronize on the next byte with bit 3 set. [KBD-1; decided: design]

#### Scenario: A bad frame from the mouse
- **WHEN** one byte of a mouse packet fails its parity check
- **THEN** that packet is not sent, and the next complete packet is

### Requirement: Commands
The controller SHALL accept these commands, each answered by a reply:

| Byte | Then | Command |
|---|---|---|
| $01 | — | link reset |
| $02 | LED bits | keyboard LEDs: bit 0 Scroll, 1 Num, 2 Caps |
| $03 | PS/2 rate byte | typematic rate and delay |
| $04 | 0 or 1 | mouse reporting off or on |
| $05 | PS/2 rate | mouse sample rate |
| $06 | PS/2 resolution | mouse resolution |
| $07 | — | controller firmware version |

[decided: design]

#### Scenario: Setting Caps Lock's LED
- **WHEN** the CPU sends $02 $04
- **THEN** the keyboard's Caps Lock LED lights, and the CPU receives the reply $04 $02 $00

### Requirement: Reply results
A reply's result byte SHALL be $00 when the command succeeded, $FE when the device failed to answer, and $FF when no device is present. For command $07 it SHALL be the firmware version. [decided: design]

#### Scenario: No mouse
- **WHEN** no mouse is connected and the CPU sends $04 $01
- **THEN** the CPU receives the reply $04 $04 $FF

### Requirement: Device status
After a link reset, and whenever a device is connected, fails or disappears, the controller SHALL send a status message. The device byte is 0 for the keyboard and 1 for the mouse. The state byte is 0 for absent, 1 for ready, 2 for failed. A newly connected device SHALL be initialized before it is reported as ready. [decided: design]

#### Scenario: Plugging in a mouse
- **WHEN** a mouse is connected while the machine runs
- **THEN** the controller initializes it and sends $05 $01 $01

### Requirement: The queue
The controller SHALL queue at least 16 messages while the CPU isn't reading. It SHALL drop whole new messages, never parts, when the queue is full. Once there is room again, it SHALL send one overflow message. [decided: design]

#### Scenario: A stalled CPU
- **WHEN** the CPU stops reading while 30 keys are pressed and released
- **THEN** the CPU later receives whole messages, then $06, then whole messages

### Requirement: Ctrl-Alt-Del resets the machine
When either Ctrl, either Alt and either Delete key are held together, the controller SHALL pull the reset supervisor's input low, through an open-drain output, for at least 10 µs: ten times the supervisor's minimum [MX-DS1813 p. 4]. The output SHALL never drive high, because the supervisor and the reset button drive the same node. The controller SHALL NOT be reset by the system reset. [decided: owner; decided: design]

#### Scenario: A warm reset
- **WHEN** Ctrl, Alt and Delete are pressed together
- **THEN** the machine resets, the controller keeps running, and after the BIOS sends a link reset the controller reports both devices' status

#### Scenario: The pulse's length
- **WHEN** the controller's firmware handles a Ctrl-Alt-Del
- **THEN** it switches the reset output to low for at least 10 µs, then releases it to high impedance, and never drives it high

### Requirement: Ctrl-Break interrupts to the monitor
When Ctrl and Pause/Break are pressed together, the controller SHALL pull /NMI low once through an open-drain output, for 1–10 µs, and SHALL NOT send the keys as events. [decided: owner; inference]

#### Scenario: Breaking into the monitor
- **WHEN** Ctrl and Break are pressed together
- **THEN** the CPU takes exactly one NMI

### Requirement: Power-up independence
The controller SHALL start from its own power-on reset. It SHALL accept commands without the CPU having to wait for the PS/2 devices' power-up self-tests. [decided: design]

#### Scenario: The BIOS starts before the keyboard is ready
- **WHEN** the BIOS sends a link reset while the keyboard is still running its power-up self-test
- **THEN** the controller replies at once, and sends the keyboard's status when the self-test ends

### Requirement: A keyboard port and a mouse port
The board SHALL carry two 6-pin mini-DIN sockets, labelled on the panel for the keyboard and the mouse. Each SHALL be wired pin 1 data, 3 ground, 4 +5 V, 5 clock, with pins 2 and 6 unconnected and the shield on the ground plane at the socket. [IBM-KBD p. 49; decided: design; decided: owner, 2026-12-19]

#### Scenario: A keyboard and a mouse
- **WHEN** a PS/2 keyboard is plugged into the socket labelled for it and a PS/2 mouse into the other, and the BIOS sends a link reset
- **THEN** the controller reports both devices ready

### Requirement: The controller is programmed in place
The controller's UPDI pin SHALL be brought to a 3-pin header with ground and +5 V, so its firmware can be programmed and read back with the chip in its socket on the board. [MCHP-4809 p. 16; decided: design]

#### Scenario: Updating the firmware
- **WHEN** a UPDI programmer is connected to the header, with the board powered
- **THEN** the controller's flash can be written and verified without removing the chip
