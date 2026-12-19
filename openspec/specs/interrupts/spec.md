# interrupts Specification

## Purpose

Defines how PC816's interrupt sources reach the 65C816's IRQB and NMIB, and the register that tells firmware which sources are requesting. Firmware, cartridges and the emulator rely on this contract.

## Requirements

### Requirement: Seven sources share IRQB
IRQB SHALL be low while one or more of seven sources requests an interrupt, and high while none does. The sources are VIA 1, VIA 2, the UART, the VDP, the RTC, the CF card and the cartridge. [decided: design]

#### Scenario: The UART's active-high request
- **WHEN** the UART raises INTRPT, and no other source is requesting
- **THEN** IRQB goes low

#### Scenario: Clearing the last request
- **WHEN** the handler clears the only source that is requesting
- **THEN** IRQB returns high

### Requirement: Each source is read at its own polarity
A source SHALL count as requesting at its active level: low on VIA 1's and VIA 2's IRQB, the VDP's ~INT, the RTC's IRQ and the slot's /IRQ; high on the UART's INTRPT and the CF card's INTRQ. The sources that float when idle, the RTC's open-drain IRQ, the CF card's three-state INTRQ and the slot's open-drain /IRQ, SHALL be pulled to their idle levels. [WDC-VIA p. 25; TI-UART p. 4; TI-DM p. 2-11; MX-RTC p. 10; CF-20 pp. 25, 28, 32; decided: design]

#### Scenario: An empty CF socket
- **WHEN** no CF card is fitted, or the card's interrupts are disabled by nIEN
- **THEN** the CF card's source reads idle, and it doesn't hold IRQB low

#### Scenario: An empty slot
- **WHEN** no cartridge is fitted
- **THEN** the slot's source reads idle, and it doesn't hold IRQB low

### Requirement: The interrupt status register
A read of `$00:DFC0` SHALL return a 1 in the bit of each source that is requesting: bit 0 VIA 1, bit 1 VIA 2, bit 2 the UART, bit 3 the VDP, bit 4 the RTC, bit 5 the CF card, bit 6 the cartridge. Bit 7 SHALL be 1 whenever any of bits 0–6 is. Reading the register SHALL change no device's state. Writing it SHALL have no effect. [decided: design]

#### Scenario: The VDP's frame interrupt, found without touching the VDP
- **WHEN** the VDP's frame interrupt is pending and no other source is requesting, and the CPU reads `$00:DFC0`
- **THEN** it reads `$88`, and the VDP's status register and its address latch are unchanged

#### Scenario: Nothing pending
- **WHEN** no source is requesting and the CPU reads `$00:DFC0`
- **THEN** it reads `$00`

#### Scenario: Several sources at once
- **WHEN** VIA 2 and the RTC are both requesting
- **THEN** a read of `$00:DFC0` returns `$92`

### Requirement: One NMI for each pulse on the /NMI line
The keyboard controller and the cartridge SHALL share one /NMI line, which each pulls low only through an open-drain output, and which the board pulls up. NMIB SHALL fall exactly once for each low pulse on that line, including when the pull-up's slow rise ends the pulse. [WDC-816 p. 14; decided: design]

#### Scenario: Ctrl-Break
- **WHEN** the keyboard controller pulls /NMI low for 1 µs and releases it
- **THEN** NMIB falls exactly once, and the CPU takes exactly one NMI

#### Scenario: No cartridge fitted
- **WHEN** the slot is empty and the keyboard controller isn't pulling /NMI
- **THEN** NMIB stays high

### Requirement: IRQB and NMIB are driven at CMOS levels
IRQB and NMIB SHALL each be driven by a Schmitt-trigger output whose guaranteed high level is at least 0.8 × VDD, the CPU's VIH on those pins. [WDC-816 p. 25; TI-HCT14 p. 5; decided: design]

#### Scenario: IRQB released
- **WHEN** no source is requesting at VCC = 4.5 V
- **THEN** IRQB is at least 3.6 V
