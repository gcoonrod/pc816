# memory-map Specification

## Purpose

Fixes where the 65C816 finds RAM, the boot flash, the cartridge and the I/O devices in its 24-bit address space. Firmware, cartridges, the GAL equations and the emulator are all built against this one map.

## Requirements

### Requirement: RAM in banks $00–$0F
The system SHALL provide 1 MB of read/write memory at $000000–$0FFFFF, in two 512K devices: banks $00–$07 and banks $08–$0F. Each address SHALL reach exactly one byte. There are two exceptions: the top of bank 0, which the I/O pages and the boot window cover, and the VIAs' range $xx:DF00–$xx:DF1F in each bank, where data accesses reach the VIAs. [decided: owner]

#### Scenario: Every RAM bank holds its own data
- **WHEN** a different pattern is written to offset $1234 in each bank from $01 to $0F, and all 15 are read back
- **THEN** each address returns its own pattern

#### Scenario: A RAM bank's VIA range
- **WHEN** the CPU reads $05:DF0D
- **THEN** VIA 1's interrupt flag register is read, and no RAM drives the bus

#### Scenario: The second RAM device is absent
- **WHEN** only the device for banks $00–$07 is fitted
- **THEN** banks $00–$07 work as specified, and reads of banks $08–$0F return undefined data without disturbing banks $00–$07

### Requirement: Bank 0 layout
In bank 0 the system SHALL decode:

| Range | Contents |
|---|---|
| $0000–$DDFF | RAM, the first 55.5K of the device for banks $00–$07 |
| $DE00–$DEFF | the cartridge I/O page |
| $DF00–$DFFF | the motherboard I/O page |
| $E000–$FFFF | the boot window |

The RAM behind $DE00–$FFFF SHALL NOT be reachable. [decided: design]

#### Scenario: The top of bank-0 RAM
- **WHEN** a byte is written to $00:DDFF and read back
- **THEN** the same byte is returned

#### Scenario: The I/O pages don't reach RAM
- **WHEN** a byte is written to $00:DF80
- **THEN** no RAM location changes

### Requirement: The boot window shows the selected image
$00:E000–$00:FFFF SHALL read the top 8K of the flash block chosen by the image switches at the last reset. That is block n's offsets $E000–$FFFF, which are also visible at $F8+n:E000–$F8+n:FFFF. Every 65C816 vector SHALL therefore come from the selected block. [decided: owner]

#### Scenario: The reset vector comes from the selected block
- **WHEN** the image switches select block 3 and reset is released
- **THEN** the CPU reads its reset vector from $00:FFFC–$00:FFFD, and the bytes match those at $FB:FFFC–$FB:FFFD

#### Scenario: Writes to the boot window don't reach the flash
- **WHEN** the write-protect jumper is set to allow writes and the CPU writes any byte sequence to $00:E000–$00:FFFF
- **THEN** the flash's contents don't change

### Requirement: Flash mapped linearly at $F8–$FF
The 512K flash SHALL appear at $F80000–$FFFFFF. Bank $F8+n SHALL be flash block n, for n from 0 to 7. The exception is offsets $DF00–$DF1F of each block, where data accesses reach the VIAs. Images leave those offsets unused. [decided: owner; decided: design]

#### Scenario: A linear flash read
- **WHEN** the CPU reads $FA:1234
- **THEN** it receives the byte at flash offset $21234

### Requirement: The cartridge ROM window at $F0–$F7
Accesses to banks $F0–$F7 SHALL select the cartridge's ROM window, except data accesses to offsets $DF00–$DF1F, which reach the VIAs. The 64K window SHALL repeat in each of the eight banks, and the slot SHALL receive only the 16-bit offset within the bank. [decided: owner; decided: design]

#### Scenario: The window repeats in every bank
- **WHEN** the CPU reads $F3:8000 and then $F0:8000 with a cartridge fitted
- **THEN** the slot sees the same offset, $8000, with its ROM select active both times, and both reads return the same byte

### Requirement: The cartridge I/O page
Accesses to $00:DE00–$00:DEFF SHALL select the cartridge's I/O page, and SHALL select nothing on the motherboard. [decided: design]

#### Scenario: A cartridge register access
- **WHEN** the CPU writes $00:DE10
- **THEN** the slot's I/O select is active for that access, with offset $DE10 on the slot's address lines
- **AND** no motherboard device sees the access

### Requirement: The motherboard I/O page
Every motherboard device's registers SHALL be decoded within $00:DF00–$00:DFFF: the VIAs, the UART, the VDP, the CF card, the RTC and the interrupt status register. The VIAs SHALL also answer data accesses to $DF00–$DF1F in every other bank, because their selects don't use the bank byte. No other device SHALL respond outside the I/O pages. [decided: owner; decided: design]

#### Scenario: The VIAs repeat in every bank
- **WHEN** the CPU reads $00:DF1D and then $0C:DF1D
- **THEN** both reads return VIA 2's interrupt flag register

#### Scenario: The rest of the I/O page doesn't repeat
- **WHEN** the CPU reads $01:DF20
- **THEN** it reads RAM, and no I/O device sees the access

### Requirement: Unmapped banks select nothing
Banks $10–$EF SHALL select no device, except the VIAs at $DF00–$DF1F in each bank. Writes elsewhere there SHALL change nothing, and reads SHALL return undefined data. [decided: design]

#### Scenario: No repeat of RAM above bank $0F
- **WHEN** the CPU writes $55 to $10:0000 after writing $AA to $00:0000
- **THEN** $00:0000 still reads $AA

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
