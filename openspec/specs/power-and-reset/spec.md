# power-and-reset Specification

## Purpose

Defines how PC816 is powered and started: the power input and its protection, the +5 V supply and its tolerance, the current each connector may draw, the reset supervisor and the reset lines it drives, the static straps that set the CPU's and the CF card's modes at power-up, and the protection of parts that can't be replaced. The schematic, the bring-up and the firmware rely on this contract.

## Requirements

### Requirement: A 12 V input on a barrel jack, with a power switch
The board SHALL take 12 V DC from an external adapter rated for at least 4 A, through a 5.5 × 2.1 mm centre-positive barrel jack. A power switch SHALL break the input before the regulator. [decided: owner; decided: owner, 2026-12-19]

#### Scenario: Switching on
- **WHEN** a 12 V, 4 A centre-positive adapter is plugged in and the switch is turned on
- **THEN** +5 V comes up, and the machine starts

#### Scenario: Switched off
- **WHEN** the adapter is plugged in and the switch is off
- **THEN** no current flows into the regulator, and the power LED is dark

### Requirement: A reversed input does no damage
An adapter of the wrong polarity SHALL NOT damage any part. The board SHALL simply not start. [decided: owner]

#### Scenario: A centre-negative adapter
- **WHEN** a 12 V centre-negative adapter is plugged in and switched on
- **THEN** no current flows into the regulator, and the board later works with a correct adapter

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

### Requirement: Every IC sees 4.75–5.25 V
Every IC's supply pin SHALL stay within 4.75–5.25 V, ripple and noise included, at every load the board allows. The drop from the regulator to any IC, plus the ripple's low excursion, SHALL therefore be at most 100 mV. [WDC-VIA p. 43; TI-9118 p. 4-1; decided: design]

#### Scenario: The farthest IC at full load
- **WHEN** the board draws its worst-case current and a scope measures the supply pin farthest from the regulator
- **THEN** the lowest point of the waveform is ≥ 4.75 V

### Requirement: +5 V supplies 5 A
+5 V SHALL deliver 5 A continuously inside the closed case, with the regulator's junction at or below 125 °C at the case's highest internal temperature. The board's own worst case, plus 375 mA for the PS/2 devices and 300 mA for a cartridge, SHALL be at most 5 A, by a current budget that records each figure's source. [TI-LM2678 p. 4; decided: owner, 2026-12-19]

#### Scenario: The budget
- **WHEN** the board's worst-case current, taken from each part's datasheet, is added to 375 mA for the PS/2 devices and 300 mA for a cartridge
- **THEN** the total is at most 5 A

#### Scenario: An hour at 5 A
- **WHEN** a bench load on +5 V brings the regulator's output to 5 A for an hour in the closed case
- **THEN** +5 V stays within 4.85–5.15 V, and the regulator's tab temperature, corrected to the case's highest internal temperature, puts its junction at or below 125 °C

### Requirement: The PS/2 ports' power is fused
Both PS/2 ports' +5 V SHALL come through one resettable fuse rated to hold 0.75 A, which still holds their 375 mA at the case's highest internal temperature. With a keyboard drawing 275 mA and a mouse drawing 100 mA, each port's +5 V SHALL still be at least 4.5 V, even after the fuse has tripped and recovered. [IBM-KBD p. 50; IBM-CTL p. 1; LF-RUSBF pp. 1–2; decided: owner, 2026-12-19]

#### Scenario: A keyboard and a mouse at full draw
- **WHEN** a keyboard draws 275 mA and a mouse 100 mA, with the board's +5 V at 4.85 V
- **THEN** each port's +5 V pin reads ≥ 4.5 V

#### Scenario: A shorted PS/2 cable
- **WHEN** a PS/2 cable shorts +5 V to ground
- **THEN** the fuse limits the current, no part is damaged, and both ports work again once the short is removed and the fuse has cooled

### Requirement: Reset is held while +5 V is low
The supervisor SHALL hold every reset line active while +5 V is below its trip point, which SHALL lie within 4.50–4.75 V, and for at least 100 ms after +5 V rises back above it. [MX-DS1813 p. 4; decided: owner]

#### Scenario: Power-up
- **WHEN** the switch is turned on
- **THEN** every reset line is active from the time the supervisor's supply reaches 1.2 V until at least 100 ms after +5 V passes the trip point

#### Scenario: A dip in the supply
- **WHEN** +5 V falls below 4.50 V while the machine runs
- **THEN** every reset line goes active within 5 µs, and stays active for at least 100 ms after +5 V recovers

#### Scenario: A healthy supply never resets
- **WHEN** +5 V stays within 4.85–5.15 V
- **THEN** the supervisor never asserts reset

### Requirement: Manual resets
A reset button and the keyboard controller's open-drain Ctrl-Alt-Del output SHALL each pull the supervisor's input low. A low of 10 µs or more from either SHALL give exactly one reset, held for at least 100 ms after the input is released, however much the button's contacts bounce. [MX-DS1813 pp. 2, 4; decided: owner]

#### Scenario: A bouncing press
- **WHEN** the reset button is pressed and released, its contacts bouncing for 10 ms each way
- **THEN** the CPU is reset once, and starts once, at least 100 ms after the button is released

#### Scenario: Ctrl-Alt-Del
- **WHEN** the keyboard controller pulls the supervisor's input low for 10 µs
- **THEN** the machine is reset, and the controller keeps running

### Requirement: One clean edge per reset
Every reset line SHALL be driven by a Schmitt-trigger output, so that it changes state exactly once when a reset starts and once when it ends, however slowly the supervisor's output moves. The boot GAL's clock SHALL rise exactly once per reset, when reset is released. [TI-HCT14 p. 5; decided: design]

#### Scenario: The image switches are latched once
- **WHEN** reset is released
- **THEN** the boot GAL's RSTCLK rises once, and the CPU fetches its reset vector from the block the switches select

### Requirement: Each reset input gets its level and duration
Every reset input SHALL be driven within its datasheet's levels, at every supply voltage the board allows, and held active for at least its datasheet's minimum: the CPU's RESB low for 2 clocks or more, the VDP's RESET at 0.8 V or less for 3 µs or more, and the UART's MR high for 1 µs or more. [WDC-816 p. 15; TI-DM p. 2-5; TI-UART p. 7; decided: design]

#### Scenario: The VDP's release level
- **WHEN** reset ends with +5 V at 4.75 V
- **THEN** the VDP's RESET pin is at 3.5–6 V [TI-9118 p. 4-1]

#### Scenario: The UART's polarity
- **WHEN** a reset is in progress
- **THEN** the UART's MR is high, and the CPU's RESB is low

### Requirement: Reset lines that leave the board are separate
The reset lines to the slot and to the IDE header SHALL come from their own buffer output, through about 33 Ω each, apart from the on-board reset lines. A fault on either, in a cartridge or in the CF card, its adapter or its cable, SHALL NOT stop the on-board reset from starting or ending. [decided: design]

#### Scenario: A cartridge shorts /RESET
- **WHEN** a faulty cartridge holds the slot's /RESET low, and the reset button is pressed and released
- **THEN** the CPU, both VIAs, the VDP and the UART are reset and released as usual

#### Scenario: A damaged IDE cable shorts -RESET
- **WHEN** the IDE cable holds -RESET low, and the reset button is pressed and released
- **THEN** the CPU, both VIAs, the VDP and the UART are reset and released as usual

### Requirement: The CPU's BE and ABORTB are held inactive
The CPU's BE and ABORTB, for which the datasheet gives no internal pull-up, SHALL each be pulled up to +5 V through about 10 kΩ, so the CPU drives its buses and never aborts an instruction. A test clip SHALL still be able to pull either low. [WDC-816 pp. 12, 25; decided: design]

#### Scenario: Nothing connected
- **WHEN** the board runs with nothing connected to BE or ABORTB
- **THEN** both read at least 0.8 × VDD, the CPU drives its address bus, and no instruction is aborted

### Requirement: The CF card starts in True IDE mode
The CF card's adapter SHALL ground the card's -OE (-ATA SEL), so a card in the adapter when power is applied starts in True IDE mode. A card inserted with the power on SHALL NOT be relied on until the power has been cycled. [CF-20 pp. 28, 56; decided: owner; decided: owner, 2026-12-19]

#### Scenario: A card fitted at power-up
- **WHEN** the machine is switched on with a CF card in the adapter
- **THEN** the card answers in True IDE mode, at the I/O addresses the memory map gives it

#### Scenario: A card inserted while running
- **WHEN** a CF card is inserted with the power on
- **THEN** it answers in True IDE mode only after the power has been switched off and on again

#### Scenario: Checking the adapter
- **WHEN** the owner's adapter is checked with a meter, unpowered and with no card
- **THEN** its CF socket's pin 9 reads 0 Ω to ground

### Requirement: The CF lines pass through series resistors
Every line the board drives to the IDE header SHALL pass through a series resistor of about 33 Ω, placed at the header: D0–D7, A0–A2, -CS0, -CS1, -IORD, -IOWR and -RESET. Every CF timing path SHALL still pass at 8 MHz with the resistors, the cable and the adapter counted. [decided: owner; decided: owner, 2026-12-19]

#### Scenario: The timing script
- **WHEN** the timing script runs with the 33 Ω resistors' delay, and the cable's and the adapter's capacitance, included
- **THEN** every CF path passes

### Requirement: The RS-232 driver is rated for IEC 61000-4-2 ESD
Each RS-232 line driver and receiver chip on the board SHALL be rated on its line pins for ±15 kV air-gap and ±8 kV contact discharge under IEC 61000-4-2, in a through-hole package that fits the board's socket. [TI-MAX232E p. 4; decided: owner; decided: owner, 2026-12-19]

#### Scenario: Choosing the part
- **WHEN** the RS-232 driver is chosen
- **THEN** its datasheet states ±15 kV air-gap and ±8 kV contact discharge (IEC 61000-4-2) on its RS-232 pins, and it comes in a DIP that is still in production

#### Scenario: Both chips
- **WHEN** the board's RS-232 drivers are inspected
- **THEN** both chips that serve the DE-9 are the same rated part

### Requirement: Connector shells are grounded at the connector
Every connector with a metal shell SHALL have the shell connected to the ground plane at the connector, so static discharged onto the shell reaches ground there and not through a signal line. [decided: design]

#### Scenario: Inspecting the board
- **WHEN** the board's connectors are inspected
- **THEN** each metal shell's tabs or pins are soldered to pads on the ground plane, next to the connector

### Requirement: Parts that can't be replaced are socketed
The TMS9118, the TL16C550A, the two TMS4416s and the RS-232 driver SHALL sit in machine-pin sockets. +5 V and reset SHALL be checkable with those sockets empty. [decided: owner]

#### Scenario: The first power-up
- **WHEN** the board is first switched on with those sockets empty
- **THEN** +5 V reads 4.85–5.15 V and the reset button gives a reset, before any of those parts is fitted

### Requirement: Every IC is decoupled
Every IC SHALL have a 0.1 µF ceramic capacitor between its supply and ground pins, placed next to the IC. [decided: design]

#### Scenario: Inspecting the board
- **WHEN** the board is inspected
- **THEN** every IC has a 0.1 µF capacitor beside it, connected to its supply and ground pins

### Requirement: The VDP's supply is filtered
The VDP and the video output transistor SHALL take their supply from a branch of +5 V behind a ferrite, with 10–50 µF between the VDP's VCC and ground. The VRAM SHALL stay on the main +5 V. The VDP's VCC SHALL stay at 4.75 V or more. [TI-9118 p. 4-1; decided: design]

#### Scenario: The VDP's supply under load
- **WHEN** the VDP runs and the board draws its worst-case current
- **THEN** the VDP's VCC pin reads ≥ 4.75 V

### Requirement: The regulator doesn't mark the picture
The switching regulator SHALL add no visible interference to the composite picture. [decided: design]

#### Scenario: A solid screen
- **WHEN** the VDP shows a full-screen solid colour on a composite monitor, with the board at full load
- **THEN** no bars, ripples or moving patterns are visible

### Requirement: A power indicator
An LED SHALL light while +5 V is present. [decided: design]

#### Scenario: Switching on
- **WHEN** the switch is turned on with a working adapter
- **THEN** the power LED lights
