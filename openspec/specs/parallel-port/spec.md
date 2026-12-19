# parallel-port Specification

## Purpose

Defines PC816's 25-pin parallel port, driven by VIA 1: its pinout, its bidirectional data lines and how their direction is set, the levels at reset, the status inputs, and the buffering that keeps a cable fault away from the VIA. It serves as a printer port and as general-purpose I/O.

## Requirements

### Requirement: The PC's pinout on a female DB-25
The port SHALL be a female DB-25 wired as a PC's printer port: pin 1 /STROBE, pins 2–9 D0–D7, 10 /ACK, 11 BUSY, 12 PE, 13 SELECT, 14 /AUTOFD, 15 /ERROR, 16 /INIT, 17 /SELECTIN, and pins 18–25 ground. [IBM-PA p. 7; decided: owner; decided: design]

#### Scenario: A printer cable
- **WHEN** a standard PC printer cable joins the port to a printer with a Centronics input
- **THEN** every signal meets its namesake at the printer

### Requirement: Each line has its VIA pin
D0–D7 SHALL connect to VIA 1's PA0–PA7. /STROBE, /AUTOFD, /INIT and /SELECTIN SHALL follow PB0–PB3 at their own level. BUSY, PE, SELECT and /ERROR SHALL reach PB4–PB7, and /ACK SHALL reach CA1, each inverted. [decided: owner; decided: design]

#### Scenario: Reading the status
- **WHEN** a printer holds BUSY high and every other status line low
- **THEN** a read of VIA 1's port B shows PB4 low and PB5–PB7 high

#### Scenario: Driving a strobe
- **WHEN** firmware writes PB0 low, then high
- **THEN** pin 1 goes low, then high

### Requirement: The data lines start as inputs
D0–D7 SHALL be inputs to the board from power-up until firmware makes them outputs. VIA 1's CA2 SHALL set their direction: low drives them out, high reads them in. During reset, while CA2 floats [WDC-VIA pp. 30, 36], the board SHALL pull it high, so the lines stay inputs. [decided: owner, 2026-12-19; decided: design]

#### Scenario: A device driving the data lines at power-up
- **WHEN** a device connected to the port drives D0–D7 while the machine powers up and resets
- **THEN** nothing on the board drives D0–D7 against it, and nothing is damaged

#### Scenario: Reading the data lines
- **WHEN** firmware holds CA2 high with DDRA clear, and a device drives $A5 onto D0–D7
- **THEN** a read of VIA 1's port A returns $A5

### Requirement: Direction changes never fight
Firmware SHALL change the data lines' direction in an order that never lets the VIA and the board's buffer drive PA0–PA7 at once. To make them outputs, it sets CA2 low, then DDRA. To make them inputs, it clears DDRA, then sets CA2 high. [WDC-VIA p. 32; decided: design]

#### Scenario: Switching to output
- **WHEN** firmware switches the data lines from input to output
- **THEN** it lowers CA2 before it writes $FF to DDRA

#### Scenario: Switching to input
- **WHEN** firmware switches the data lines from output to input
- **THEN** it writes $00 to DDRA before it raises CA2

### Requirement: The control lines start inactive
/STROBE, /AUTOFD, /INIT and /SELECTIN SHALL be high at the DB-25 from power-up, through reset, until firmware drives them. Firmware SHALL write each control bit of VIA 1's ORB high before it makes the bit an output in DDRB, so no control line pulses low by accident. [WDC-VIA p. 36; decided: design]

#### Scenario: A printer at power-up
- **WHEN** a printer is connected and the machine powers up, resets, and its BIOS sets up VIA 1
- **THEN** /STROBE and /INIT never go low, and the printer neither prints nor resets

### Requirement: Status inputs have hysteresis and pull-ups
BUSY, PE, SELECT, /ERROR and /ACK SHALL be received through Schmitt-trigger inputs, and each SHALL be pulled up at the board, so with nothing connected each reads as high at the connector. [decided: design]

#### Scenario: Nothing connected
- **WHEN** the port has no cable, firmware reads VIA 1's port B, and a meter reads VIA 1's CA1 pin, since no register shows CA1's level
- **THEN** BUSY, PE, SELECT, /ERROR and /ACK all read as high at the connector, so PB4–PB7 read low and CA1 sits low

### Requirement: /ACK interrupts through CA1
An active edge of /ACK SHALL set VIA 1's CA1 interrupt flag, so firmware can take one interrupt per acknowledged byte. [WDC-VIA p. 30; decided: design]

#### Scenario: A printer acknowledges a byte
- **WHEN** firmware has CA1's flag enabled for the edge that /ACK's fall makes after the inversion, and the printer pulses /ACK low
- **THEN** VIA 1's CA1 flag sets once, and VIA 1 requests an interrupt

### Requirement: The VIA never meets the cable
Every line between VIA 1 and the DB-25 SHALL pass through a socketed buffer and a series resistor, so a fault on the cable can damage only a part that can be replaced by hand. [decided: owner, 2026-12-19]

#### Scenario: Inspecting the board
- **WHEN** the port's circuit is inspected
- **THEN** no VIA 1 pin connects to the DB-25 except through a socketed buffer and a resistor
