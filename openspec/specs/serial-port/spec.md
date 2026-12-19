# serial-port Specification

## Purpose

Defines PC816's RS-232 serial port on the TL16C550A: the DE-9's pinout, the lines it carries and their polarity, and the UART inputs it leaves unused. Firmware and cables can be made from it.

## Requirements

### Requirement: A male DE-9 wired as DTE
The port SHALL be a male DE-9 wired as DTE, like a PC's: pin 1 DCD in, 2 RXD in, 3 TXD out, 4 DTR out, 5 ground, 6 DSR in, 7 RTS out, 8 CTS in, and pin 9 (RI) unconnected. [decided: design; decided: owner, 2026-12-19]

#### Scenario: A null-modem cable to a PC
- **WHEN** a null-modem cable joins the port to a PC's serial port, both set to 115,200 baud with RTS/CTS flow control
- **THEN** data passes both ways without loss, and each side's RTS appears as the other's CTS

### Requirement: Seven lines at RS-232 levels
TXD, RTS and DTR SHALL be driven from the UART's SOUT, ~RTS and ~DTR, and RXD, CTS, DSR and DCD SHALL be received into SIN, ~CTS, ~DSR and ~DCD. Each SHALL pass through an inverting RS-232 driver or receiver, which gives RS-232 polarity. [TI-UART p. 26; TI-MAX232E p. 11; decided: owner, 2026-12-19]

#### Scenario: Asserting DTR
- **WHEN** firmware sets bit 0 of the UART's modem-control register
- **THEN** DE-9 pin 4 goes to a positive RS-232 level

#### Scenario: A modem's DCD
- **WHEN** a device drives DE-9 pin 1 to a positive RS-232 level
- **THEN** the UART's modem-status register reports DCD active

### Requirement: RI is held inactive
The UART's ~RI input SHALL be held at its inactive level on the board, so its modem-status register never reports a ring and never raises a modem-status interrupt for one. [decided: design]

#### Scenario: Reading the modem status
- **WHEN** firmware reads the UART's modem-status register, with or without a cable
- **THEN** RI reads inactive, and its change bit stays clear
