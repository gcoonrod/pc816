# power-and-reset

## MODIFIED Requirements

### Requirement: The RS-232 driver is rated for IEC 61000-4-2 ESD
Each RS-232 line driver and receiver chip on the board SHALL be rated on its line pins for ±15 kV air-gap and ±8 kV contact discharge under IEC 61000-4-2, in a through-hole package that fits the board's socket. [TI-MAX232E p. 4; decided: owner; decided: owner, 2026-12-19]

#### Scenario: Choosing the part
- **WHEN** the RS-232 driver is chosen
- **THEN** its datasheet states ±15 kV air-gap and ±8 kV contact discharge (IEC 61000-4-2) on its RS-232 pins, and it comes in a DIP that is still in production

#### Scenario: Both chips
- **WHEN** the board's RS-232 drivers are inspected
- **THEN** both chips that serve the DE-9 are the same rated part

### Requirement: Reset lines that leave the board are separate
The reset lines to the slot and to the IDE header SHALL come from their own buffer output, through about 33 Ω each, apart from the on-board reset lines. A fault on either, in a cartridge or in the CF card, its adapter or its cable, SHALL NOT stop the on-board reset from starting or ending. [decided: design]

#### Scenario: A cartridge shorts /RESET
- **WHEN** a faulty cartridge holds the slot's /RESET low, and the reset button is pressed and released
- **THEN** the CPU, both VIAs, the VDP and the UART are reset and released as usual

#### Scenario: A damaged IDE cable shorts -RESET
- **WHEN** the IDE cable holds -RESET low, and the reset button is pressed and released
- **THEN** the CPU, both VIAs, the VDP and the UART are reset and released as usual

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

## RENAMED Requirements

- FROM: `### Requirement: The CF socket's lines pass through series resistors`
- TO: `### Requirement: The CF lines pass through series resistors`
