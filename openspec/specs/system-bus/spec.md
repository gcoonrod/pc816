# system-bus Specification

## Purpose

Defines the clock, the bus cycle and the wait states. Every device on PC816's bus meets its datasheet timing at 8 MHz. Firmware and the emulator can rely on a fixed cost for each access.

## Requirements

### Requirement: An 8 MHz symmetric clock
PHI2 SHALL run at 8 MHz with a 50% duty cycle, within the distributor's skew. [decided: owner; decided: design]

#### Scenario: PHI2 at the CPU
- **WHEN** PHI2 is measured at the CPU's pin with the standard oscillator fitted
- **THEN** its period is 125 ns, and its high and low phases are each 62.5 ns, within about 1 ns

### Requirement: A slower oscillator never reduces a margin
Fitting a slower oscillator SHALL lower PHI2 in proportion, with no other hardware change, and SHALL NOT reduce any timing margin. Timers clocked by PHI2 scale with it. [decided: design]

#### Scenario: Running at half speed
- **WHEN** a 16 MHz HCMOS can with 10 ns edges replaces the 32 MHz one
- **THEN** PHI2 runs at 4 MHz, and the machine passes its self-test

#### Scenario: The timing budget at slower clocks
- **WHEN** the timing budget is computed with the oscillator at 32, 30, 28, 24, 20 and 16 MHz
- **THEN** no path's margin is smaller at a lower frequency than at a higher one

### Requirement: Wait states hold RDY low; PHI2 never stretches
A slow access SHALL be extended by holding RDY low across PHI2's falling edges. PHI2 SHALL keep its period through every wait. [decided: owner]

#### Scenario: The beep is steady during I/O
- **WHEN** VIA 2's timer 1 drives the beep while the CPU copies a block to the VDP
- **THEN** the beep's frequency is the same as when the CPU is idle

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

### Requirement: One strobe per access
Each access to a device on the I/O bus SHALL produce exactly one read or write strobe, however many wait states it has. [decided: design]

#### Scenario: A waited VDP read advances the address once
- **WHEN** the CPU reads the VDP's data port once, with its three wait states
- **THEN** ~CSR falls once, and the VDP's address pointer advances by one

### Requirement: I/O-bus timing meets each datasheet
Every timing that an I/O-bus device's datasheet requires SHALL be met at 8 MHz, under worst-case figures: strobe width, setup, and the hold of data, address and select after the strobe. [decided: owner]

#### Scenario: A UART write
- **WHEN** the CPU writes a UART register
- **THEN** write data stay valid ≥ 15 ns after /IOWR rises, and the address and chip select stay valid ≥ 20 ns after it [TI-UART p. 7]

#### Scenario: A UART read
- **WHEN** the CPU reads a UART register
- **THEN** /IORD is low ≥ 80 ns, the address is set up ≥ 15 ns before it, and the chip select stays valid ≥ 20 ns after /IORD rises [TI-UART p. 7]

#### Scenario: A VDP write
- **WHEN** the CPU writes a VDP port
- **THEN** ~CSW is low ≥ 200 ns, data are set up ≥ 100 ns before ~CSW rises and held ≥ 30 ns after, and MODE is set up ≥ 30 ns before ~CSW falls [TI-9118 p. 4-3]

#### Scenario: A VDP read
- **WHEN** the CPU reads a VDP port
- **THEN** the data the VDP drives 150 ns after ~CSR falls [TI-9118 p. 4-9] reach the CPU before its read-data setup window [WDC-816 p. 27]

#### Scenario: A CF access
- **WHEN** the CPU reads or writes a CF register
- **THEN** -IORD or -IOWR is low ≥ 290 ns, the address is set up ≥ 70 ns before it and held ≥ 20 ns after it, and write data are held ≥ 30 ns after it [CF-20 p. 41]

#### Scenario: An RTC access
- **WHEN** the CPU writes the RTC's index port, then reads or writes its data port
- **THEN** the index is valid ≥ 30 ns before AS falls and ≥ 10 ns after it, the chip select is set up ≥ 20 ns before the strobe, the strobe is low ≥ 150 ns, and write data are set up ≥ 100 ns before /IOWR rises [MX-RTC p. 3]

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

### Requirement: The bank address is held through waits
The latched A16–A23 SHALL keep the access's bank on every PHI2-low phase of an access, waits included. The CPU drives D0–D7 with data, not the bank, while RDY holds it. [WDC-816 p. 51; decided: design]

#### Scenario: A waited access in bank $F9
- **WHEN** the CPU reads $F9:0000 and the access is waited
- **THEN** the latched A16–A23 read $F9 from the access's start to its end

### Requirement: The bank address outlasts every select
The latched A16–A23 SHALL NOT change until every select and strobe decoded from them for the ending access has ended. The I/O-bus chip selects, which the I/O latch holds after the access, don't depend on them once the latch has closed. The bank latch SHALL open no sooner than a quarter of a PHI2 period after PHI2 falls. [WDC-816 p. 27; TI-ABT573 p. 5; decided: design]

#### Scenario: The end of an SRAM write
- **WHEN** the CPU writes $07:4000, and the next cycle is in bank $00
- **THEN** A16–A18 at the SRAM still read 7 when its /WE rises

#### Scenario: The end of a flash read in the boot window
- **WHEN** the CPU reads $00:FFFC, and the next cycle is in bank $05
- **THEN** the flash's A16–A18 still select the image switches' block until the CPU has taken the data

### Requirement: The I/O bus is isolated from the bank byte and slow drivers
The I/O bus's data buffer SHALL be enabled only during an access to an I/O-bus device: no earlier than the access's first PHI2 rise, and no later than its final PHI2 fall. It SHALL never be enabled while PHI2 is low at the start of a cycle. [checklist; decided: design]

#### Scenario: A VDP read followed by an opcode fetch
- **WHEN** a VDP read is followed at once by an opcode fetch from SRAM
- **THEN** the fetch returns the correct byte, even though the VDP may drive its pins for up to 100 ns after ~CSR rises [TI-9118 p. 4-9]

#### Scenario: A UART write's data hold
- **WHEN** the CPU writes a UART register
- **THEN** the I/O bus carries the write data from before /IOWR falls until ≥ 15 ns after it rises [TI-UART p. 7]

### Requirement: RDY is driven by the wait-state logic alone
The wait-state logic SHALL drive RDY high and low at CMOS levels, through a series resistor. RDY SHALL change only just after PHI2 rises. The CF's IORDY and the slot's /WAIT SHALL reach RDY only through that logic. Nothing else SHALL drive RDY. [WDC-816 pp. 14, 25; decided: design]

#### Scenario: A stray WAI
- **WHEN** the CPU executes WAI
- **THEN** RDY stays high, and the CPU goes on to the next instruction [WDC-816 p. 14]

#### Scenario: The CPU and the bank latch agree about waits
- **WHEN** the CF card releases IORDY at an arbitrary moment during an access
- **THEN** RDY changes only after the next PHI2 rise, and the bank latch stays closed through exactly the PHI2-low phases in which the CPU waits

### Requirement: A bus probe header
The board SHALL carry a probe header with the latched A0–A23, D0–D7, PHI2, RWB, VDA, VPA, RDY, the bank latch's LE, the CPU '245's /OE and DIR, /HOLD, every device select and strobe, and ground. The header's PHI2 SHALL come from its own output of the distributor that clocks the CPU. The board SHALL also carry test points on the clock at the '74s' clock pins, on the counter's Q2 and at the CPU's PHI2 pin. [decided: owner; decided: owner, 2026-12-18]

#### Scenario: Watching a waited access
- **WHEN** a logic analyser on the probe header captures a VDP write
- **THEN** the capture shows the address, the data, ~CSW and RDY for every cycle of the access

#### Scenario: Timing the CPU '245's turnaround
- **WHEN** a scope on the probe header captures a read cycle
- **THEN** it shows the CPU '245's /OE and DIR against PHI2 and LE, so the overlap between the '245 and the CPU on D0–D7 can be measured

#### Scenario: Measuring the distributor's skew
- **WHEN** a scope compares the header's PHI2 with the test point at the CPU's PHI2 pin
- **THEN** the difference between their edges is the distributor's output-to-output skew, with no other part between them

### Requirement: 8-bit I/O is accessed 8 bits wide
Firmware SHALL access 8-bit I/O registers only with an 8-bit register: M = 1 for the accumulator, or X = 1 for the index registers. A 16-bit access would also touch the next register. [checklist; decided: design]

#### Scenario: The rule checker catches a 16-bit store
- **WHEN** firmware in the emulator stores to a UART register with M = 0
- **THEN** the rule checker reports a breach of this rule

### Requirement: No read-modify-write on I/O
Firmware SHALL NOT use read-modify-write instructions on I/O registers: INC, DEC, ASL, LSR, ROL, ROR, TSB and TRB. They read the register and then write it, and in emulation mode they write it twice. [checklist; WDC-816 p. 43; decided: design]

#### Scenario: The rule checker catches TSB on a VIA
- **WHEN** firmware in the emulator executes TSB on a VIA register
- **THEN** the rule checker reports a breach of this rule

### Requirement: No WAI
Firmware SHALL NOT execute WAI. It does nothing on PC816, because RDY is driven high. [WDC-816 p. 14; decided: design]

#### Scenario: The rule checker catches WAI
- **WHEN** firmware in the emulator executes WAI
- **THEN** the rule checker reports a breach of this rule

### Requirement: No block moves on I/O
Firmware SHALL NOT use MVN or MVP with a source or destination in an I/O page, or in the VIAs' range $xx:DF00–$xx:DF1F of any bank. Such a move would make I/O accesses in consecutive cycles, which the latched I/O address can't follow (design D6). It could also lower RWB while a cartridge's /IOSEL is low, or read VIA registers, which clears their interrupt flags. [decided: design]

#### Scenario: The rule checker catches MVN from the cartridge's I/O page
- **WHEN** firmware in the emulator executes MVN with its source in $00:DE00–$00:DEFF
- **THEN** the rule checker reports a breach of this rule

#### Scenario: The rule checker catches a copy through a VIA range
- **WHEN** firmware in the emulator executes MVN that copies $03:DE00–$03:E0FF to bank 4
- **THEN** the rule checker reports a breach of this rule

### Requirement: Access spacing in software
Firmware SHALL space VDP accesses by VDP-7's cycle times: 2 µs to 8 µs, by mode [TI-9118 p. 4-4]. It SHALL leave ≥ 425 ns between a UART FIFO read and a status read [TI-UART p. 8], and ≥ PIO mode 0's cycle time between CF accesses. [decided: design]

#### Scenario: The rule checker catches a fast VDP copy
- **WHEN** firmware in the emulator writes the VDP twice, 1.5 µs apart, in Graphics II mode with the display active
- **THEN** the rule checker reports a breach of this rule

### Requirement: VDP sequences are not split
An interrupt handler SHALL NOT access the VDP while other code is between the two writes of a VDP address or register setup. Reading the VDP's status, for example to clear its frame interrupt, counts as an access. [guide: vdp/programming.md; decided: design]

#### Scenario: The rule checker catches a split sequence
- **WHEN** an interrupt handler in the emulator reads the VDP status between the two bytes of an address setup
- **THEN** the rule checker reports a breach of this rule

### Requirement: The oscillator socket takes any HCMOS can
The oscillator socket SHALL accept a 5 V can oscillator with HCMOS output levels, in a full-size (DIP-14) or a half-size (DIP-8) package, at 32 MHz or below, with output edges of 10 ns or less. Within those limits, no timing margin SHALL depend on the can's edge rate. [decided: owner, 2026-12-18]

#### Scenario: A half-size can
- **WHEN** a half-size 28 MHz HCMOS can is fitted in the socket in place of the full-size 32 MHz can
- **THEN** PHI2 runs at 7 MHz, and the machine passes its self-test

#### Scenario: A slow-edged can
- **WHEN** the stocked 24 MHz can, whose edges may take 10 ns, is fitted in place of the 28 MHz can, whose edges take 5 ns or less [AB-ACH p. 1; AB-ACO p. 1]
- **THEN** the edge at the '74s' clock pins is unchanged, and no figure in the timing budget depends on the can's edge

#### Scenario: A TTL-output can
- **WHEN** a can's datasheet guarantees its output high only at 2.4 V
- **THEN** it doesn't meet this requirement, and it isn't fitted

### Requirement: Margins fixed in time pass at the standard clock
A timing path whose margin is the same at every oscillator frequency SHALL pass at 32 MHz by worst-case figures, or SHALL await a named bench measurement and have a rescue that needs no slower oscillator. [decided: design]

#### Scenario: A fixed path in the budget
- **WHEN** the timing budget reports a path whose margin is the same at 32 MHz and at 16 MHz
- **THEN** that path passes at 32 MHz, or it is pending a named change, and the design's rescue for it names no oscillator

### Requirement: The bank latch captures only the CPU's bank byte
On a read, the CPU '245 SHALL NOT drive the CPU's side of D0–D7 until the bank latch has closed and its hold time has passed, by the parts' absolute limits. [WDC-816 p. 27; TI-ABT573 p. 5; decided: owner, 2026-12-18]

#### Scenario: A read of $FF in bank $00
- **WHEN** the CPU reads $00:4000, which holds $FF
- **THEN** the latched A16–A23 read $00 from the access's start to its end

#### Scenario: No fight with the bank byte at PHI2's rise
- **WHEN** the CPU starts a read cycle
- **THEN** the CPU '245 doesn't drive the CPU's side of D0–D7 within 10 ns after the CPU's PHI2 rises, while the CPU still holds the bank byte there [WDC-816 p. 27]

### Requirement: Logic levels meet each receiver's datasheet
Every input SHALL be driven within its datasheet's VIH and VIL by the levels its driver guarantees, at every supply voltage the board allows. Typical output levels SHALL NOT be relied on. [decided: design]

#### Scenario: A VIA select
- **WHEN** a decode output drives a VIA's CS1 high
- **THEN** the level its driver guarantees is at least the VIH of the VIA fitted [WDC-VIA p. 38]

#### Scenario: RDY
- **WHEN** the wait-state logic drives RDY high
- **THEN** every stage between the wait-state GAL and the CPU meets its input's VIH, and the CPU sees at least 0.8 × VDD [WDC-816 p. 25]

#### Scenario: A clock flip-flop's D input
- **WHEN** the clock-term GAL drives the D input of the LE or '245-enable flip-flop high
- **THEN** the level it guarantees is at least that flip-flop's VIH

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
