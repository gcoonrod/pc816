# keyboard-controller

## ADDED Requirements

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
