## MODIFIED Requirements

### Requirement: Wait states per device
An access SHALL add a fixed number of wait states, set by the device it selects:

| Device | Wait states |
|---|---|
| SRAM, VIAs | 0 |
| flash | 1 |
| UART, RTC, interrupt status register | 2 |
| VDP | 3 |
| CF card | 4, extended while the card holds IORDY low |

The slot's counts are in the `expansion-slot` spec. [TI-UART p. 7; MX-RTC p. 3; TI-9118 p. 4-3; CF-20 p. 41; decided: design]

#### Scenario: A UART read takes three cycles
- **WHEN** the CPU executes `LDA` with an absolute address of a UART register
- **THEN** the data cycle lasts 375 ns, three PHI2 periods

#### Scenario: The CF card extends an access
- **WHEN** the CF card holds IORDY low during a data-register read
- **THEN** the access lasts until IORDY goes high, and the CPU receives the byte the card drives at that point

#### Scenario: Reading the interrupt status register
- **WHEN** the CPU reads $00:DFC0
- **THEN** the data cycle lasts three PHI2 periods

### Requirement: I/O-bus addresses and selects are held after each access
Each I/O-bus device's chip select, and the I/O bus's A0–A2, SHALL be valid before its strobe begins, by its datasheet's setup, and stay unchanged until the first PHI2 rise after the access. The I/O latch SHALL hold A0–A3 and the device code from the access's first PHI2 rise until at least that later rise, and SHALL NOT change while the selects decoded from it end. [TI-UART p. 7; CF-20 p. 41; decided: design; the latch's enable, decided: owner, 2026-12-18]

#### Scenario: A UART FIFO read followed by an opcode fetch
- **WHEN** the CPU reads the UART's receive FIFO and then fetches its next opcode from SRAM
- **THEN** the UART's chip select and A0–A2 stay unchanged for ≥ 20 ns after /IORD rises, while the CPU's own address lines already carry the fetch's address

#### Scenario: A CF register write
- **WHEN** the CPU writes the CF card's sector count register
- **THEN** -CS0 and A0–A2 are valid ≥ 70 ns before -IOWR falls, and stay valid ≥ 20 ns after it rises [CF-20 p. 41]

### Requirement: Access qualification
A memory device SHALL be selected only in cycles where VDA or VPA is high. An I/O device SHALL be selected only in cycles where VDA is high. An I/O-bus device's chip select and strobes, and the cartridge's /IOSEL, SHALL be active only in accesses to bank $00. [WDC-816 p. 14; decided: design]

#### Scenario: An internal cycle at an I/O address
- **WHEN** the CPU makes a cycle with VDA and VPA both low, and its address falls in an I/O page
- **THEN** no device is selected, and the UART's receive FIFO doesn't advance

#### Scenario: A flash write at an I/O offset
- **WHEN** the write-protect jumper allows flash writes and the CPU writes $F9:DF20
- **THEN** the flash is written, no I/O-bus device's chip select is active during the access, and the UART's registers don't change

#### Scenario: RAM at an I/O offset in another bank
- **WHEN** the CPU reads $05:DF60
- **THEN** the access has no wait states, it reads RAM, and no I/O-bus device's chip select or strobe is active

### Requirement: The I/O bus is isolated from the bank byte and slow drivers
The I/O bus's data buffer SHALL be enabled only during an access to an I/O-bus device: no earlier than the access's first PHI2 rise, and no later than its final PHI2 fall. It SHALL never be enabled while PHI2 is low at the start of a cycle. [checklist; decided: design]

#### Scenario: A VDP read followed by an opcode fetch
- **WHEN** a VDP read is followed at once by an opcode fetch from SRAM
- **THEN** the fetch returns the correct byte, even though the VDP may drive its pins for up to 100 ns after ~CSR rises [TI-9118 p. 4-9]

#### Scenario: A UART write's data hold
- **WHEN** the CPU writes a UART register
- **THEN** the I/O bus carries the write data from before /IOWR falls until ≥ 15 ns after it rises [TI-UART p. 7]

### Requirement: The bank address outlasts every select
The latched A16–A23 SHALL NOT change until every select and strobe decoded from them for the ending access has ended. The I/O-bus chip selects, which the I/O latch holds after the access, don't depend on them once the latch has closed. The bank latch SHALL open no sooner than a quarter of a PHI2 period after PHI2 falls. [WDC-816 p. 27; TI-ABT573 p. 5; decided: design]

#### Scenario: The end of an SRAM write
- **WHEN** the CPU writes $07:4000, and the next cycle is in bank $00
- **THEN** A16–A18 at the SRAM still read 7 when its /WE rises

#### Scenario: The end of a flash read in the boot window
- **WHEN** the CPU reads $00:FFFC, and the next cycle is in bank $05
- **THEN** the flash's A16–A18 still select the image switches' block until the CPU has taken the data

## ADDED Requirements

### Requirement: The RTC sees only its own accesses
The RTC's AS SHALL pulse only for writes to its index port, and its DS and R/W only for reads and writes of its data port. Firmware SHALL write the index port before every access to the data port, and SHALL keep interrupts disabled from the index write until that data access ends. [MX-RTC p. 8; decided: design]

#### Scenario: A UART access between the index and the data
- **WHEN** the RTC's index port is written with $0A, a UART register is then read, and then the RTC's data port is read
- **THEN** the read returns the RTC's register A

#### Scenario: The rule checker catches a second data access
- **WHEN** firmware in the emulator reads the RTC's data port twice after one index write
- **THEN** the rule checker reports a breach of this rule

### Requirement: The system data bus changes hands with a gap
No driver of the system data bus SHALL start driving it until the last one has stopped, by the parts' datasheet limits. The drivers are the RAMs, the flash, the I/O and slot data buffers on a read, and the CPU '245 on a write. A memory SHALL drive the bus only while PHI2 is high, except the flash, which SHALL drive it from its access's first PHI2 rise through its wait to the final PHI2 fall. [decided: owner, 2026-12-18]

#### Scenario: An I/O read followed by an opcode fetch from RAM
- **WHEN** the simulation runs a UART read and then an opcode fetch from RAM in bank $00
- **THEN** the I/O data buffer is off at the UART read's final PHI2 fall, and no memory's /OE falls until the fetch's PHI2 rise

#### Scenario: A flash read followed by a RAM read
- **WHEN** the simulation runs a read of bank $F9 and then a read of RAM
- **THEN** the flash's /OE is low from its access's first PHI2 rise to its final PHI2 fall, high before and after, and the RAM's /OE stays high until the next PHI2 rise

#### Scenario: The budget's hand-offs
- **WHEN** the timing budget runs at 32 MHz
- **THEN** the I/O data buffer, the memories and the CPU '245 each stop driving the system data bus before the next cycle's first driver can start, with a margin of 0 or more
