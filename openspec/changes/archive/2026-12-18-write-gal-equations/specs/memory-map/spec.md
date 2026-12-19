## MODIFIED Requirements

### Requirement: The motherboard I/O page
Every motherboard device's registers SHALL be decoded within $00:DF00–$00:DFFF: the VIAs, the UART, the VDP, the CF card, the RTC and the interrupt status register. The VIAs SHALL also answer data accesses to $DF00–$DF1F in every other bank, because their selects don't use the bank byte. No other device SHALL respond outside the I/O pages. [decided: owner; decided: design]

#### Scenario: The VIAs repeat in every bank
- **WHEN** the CPU reads $00:DF1D and then $0C:DF1D
- **THEN** both reads return VIA 2's interrupt flag register

#### Scenario: The rest of the I/O page doesn't repeat
- **WHEN** the CPU reads $01:DF20
- **THEN** it reads RAM, and no I/O device sees the access

## ADDED Requirements

### Requirement: Addresses in the motherboard I/O page
The motherboard devices' registers SHALL be at these addresses in bank $00:

| Address | Registers |
|---|---|
| $DF00–$DF0F | VIA 1 |
| $DF10–$DF1F | VIA 2 |
| $DF20–$DF27 | UART |
| $DF40, $DF41 | VDP data (MODE 0), control (MODE 1) |
| $DF60, $DF61 | RTC index (write only), data |
| $DF80–$DF87 | CF command block (-CS0) |
| $DFA0–$DFA7 | CF control block (-CS1) |
| $DFC0 | interrupt status (read only) |

[decided: owner; decided: design]

#### Scenario: The VDP's control port
- **WHEN** the CPU writes $00:DF41
- **THEN** the VDP receives the byte with MODE high

#### Scenario: The CF card's alternate status
- **WHEN** the CPU reads $00:DFA6
- **THEN** the CF card sees a read with -CS1 low, -CS0 high and A2–A0 = 110, its alternate status register [CF-20 p. 63]

### Requirement: Each I/O device repeats within its 32-byte block
Each device in the table other than the VIAs SHALL also answer throughout its 32-byte block: $DF20–$DF3F for the UART, $DF40–$DF5F for the VDP, and so on. Its registers repeat through the block: every 8 bytes for the UART and the CF card, every 2 for the VDP and the RTC, and every byte for the interrupt status register. Firmware SHALL use only the addresses in the table, so that a later board may decode the rest. $DFE0–$DFFF SHALL select nothing. [decided: design]

#### Scenario: A repeat of the UART
- **WHEN** the CPU reads $00:DF28
- **THEN** the UART's register 0 is read

#### Scenario: The reserved block
- **WHEN** the CPU writes $00:DFE0
- **THEN** no device sees the access

#### Scenario: The rule checker catches a repeat address
- **WHEN** firmware in the emulator reads $00:DF28
- **THEN** the rule checker reports a breach of this rule
