# boot-rom Specification

## Purpose

Defines how the boot flash is divided into images, how one is chosen at reset, and how images and cartridges identify themselves to the BIOS. Also defines how the flash is updated in place. Each image can then be built, tested and replaced on its own.

## Requirements

### Requirement: Eight images, one per 64K block
The flash SHALL hold up to eight images, each in its own 64K block. An image SHALL be built for the block it is programmed into, and SHALL NOT depend on the contents of any other block. [decided: owner]

#### Scenario: Replacing one image
- **WHEN** block 5 is reprogrammed with a new image
- **THEN** the images in the other seven blocks boot and run as before

### Requirement: The image switches choose the boot block
DIP switches 1–3 SHALL select the boot block as a binary number, switch 1 being the least significant bit and ON meaning 1. With all three switches off, block 0 SHALL boot. [decided: owner; decided: design]

#### Scenario: Selecting block 6
- **WHEN** switches 2 and 3 are ON, switch 1 is off, and the machine is reset
- **THEN** the CPU starts from block 6's reset vector

### Requirement: The switches are read only at reset
The image switches SHALL be latched when reset is released. Changing them while the machine runs SHALL NOT change the boot window. [decided: owner]

#### Scenario: Flipping a switch while running
- **WHEN** the image switches are changed while the machine runs
- **THEN** the boot window keeps showing the block chosen at the last reset until the next reset

### Requirement: The configuration switches
DIP switches 4–8 SHALL be readable by firmware on VIA 2's PB0–PB4. A switch that is ON SHALL read 0. What each switch means is defined by the images that read it. [decided: owner; decided: design]

#### Scenario: Reading the switches
- **WHEN** switch 4 is ON and switches 5–8 are off
- **THEN** VIA 2's PB0 reads 0, and PB1–PB4 read 1

### Requirement: Every image starts with a header
Every image, and every cartridge with code, SHALL start with a 32-byte header at offset $0000 of its bank. [decided: owner]

#### Scenario: A cartridge's header
- **WHEN** a cartridge with code is fitted
- **THEN** its header is at $F0:0000

### Requirement: The header's layout
The header SHALL be laid out as below, with multi-byte fields low byte first:

| Offset | Size | Field |
|---|---|---|
| $00 | 4 | signature `P816` ($50 $38 $31 $36) |
| $04 | 1 | header version: 1 |
| $05 | 1 | kind: 1 boot, 2 extension, 3 program |
| $06 | 2 | length in 256-byte pages, 1–256 |
| $08 | 3 | entry address |
| $0B | 1 | checksum byte |
| $0C | 4 | reserved, 0 |
| $10 | 16 | name, ASCII, padded with $00 |

[decided: design]

#### Scenario: A BASIC image's header
- **WHEN** an image of BASIC 24K long is built for block 2
- **THEN** its header reads `P816`, version 1, kind 3, a length of 96 pages, an entry in bank $FA, and a checksum byte that makes the image's sum 0

### Requirement: A header is valid only if it checks out
The BIOS SHALL accept a header only if the signature matches, the version is 1, the length is 1–256 pages, and the entry's bank is the bank the header was found in. The 8-bit sum of all the bytes the length covers, starting at offset $0000, SHALL also be 0. [decided: design]

#### Scenario: An erased block
- **WHEN** the BIOS scans a block that reads $FF throughout
- **THEN** it skips the block without reporting an error

#### Scenario: A damaged image
- **WHEN** the BIOS scans a block whose signature matches but whose checksum is wrong
- **THEN** it skips the block and reports a checksum fault naming the block

#### Scenario: An image in the wrong block
- **WHEN** an image built for block 2 is programmed into block 4
- **THEN** the BIOS skips it and reports that the image is in the wrong block

### Requirement: The scan
At start-up the BIOS SHALL scan blocks 0 to 7 in order, then the cartridge window, but only if /CART_DET is low. It SHALL call each valid extension's entry once, in scan order, and list each valid program. Boot images SHALL be listed but never called. [decided: owner; decided: design]

#### Scenario: No cartridge
- **WHEN** the machine starts with /CART_DET high
- **THEN** the BIOS doesn't read the cartridge window

#### Scenario: An extension on a cartridge
- **WHEN** a cartridge holds a valid extension and the machine starts
- **THEN** the BIOS calls the cartridge's entry once, after it has called the extensions in the flash

### Requirement: Entry conditions
The BIOS SHALL enter an extension's or a program's entry with JSL, in native mode, with M = 1, X = 1 and interrupts disabled. The entry SHALL return with RTL, or not return at all. Any other register conventions are set by the BIOS change. [decided: owner; decided: design]

#### Scenario: An extension that returns
- **WHEN** an extension's entry returns with RTL
- **THEN** the BIOS continues its scan with the next block

### Requirement: Emulation-mode programs run from bank 0
A program written for emulation mode, such as BASIC, SHALL be copied by its entry code into bank-0 RAM and run from there. An interrupt in emulation mode clears the program bank without saving it. [WDC-816 p. 51; decided: owner]

#### Scenario: An interrupt during BASIC
- **WHEN** BASIC is running in emulation mode and an IRQ is taken
- **THEN** the handler returns to BASIC at the right address in bank 0

### Requirement: Flash writes need the jumper and the linear region
The flash SHALL accept writes only while the write-protect jumper allows them, and only through $F8–$FF. Writes to the boot window SHALL NOT reach the flash. [decided: owner; decided: design]

#### Scenario: Protected
- **WHEN** the jumper is set to protect the flash and software sends a complete sector-erase command to block 3
- **THEN** block 3 reads the same as before

### Requirement: In-place update is safe
The updater SHALL run from RAM. It SHALL keep interrupts disabled while it erases and programs, and SHALL receive the whole new image into RAM and check its header before erasing anything. It SHALL erase and program only the target block's sectors. [decided: owner; decided: design]

#### Scenario: An interrupted transfer
- **WHEN** the transfer of a new image stops before it is complete
- **THEN** the flash is unchanged

#### Scenario: Updating one block
- **WHEN** block 1 is updated
- **THEN** blocks 0 and 2–7 read the same as before

#### Scenario: Recovering from a bad update
- **WHEN** an update leaves the selected block unbootable
- **THEN** setting the image switches to another block and resetting boots that block's image

### Requirement: Start-up failures are reported without a screen
Until video works, the BIOS SHALL report a start-up failure by blinking the user LED on VIA 2's PB6 a counted number of times, one count for each stage. The table of counts is set by the BIOS change. [SET-3; decided: owner]

#### Scenario: A RAM failure
- **WHEN** the RAM test fails at start-up
- **THEN** the user LED repeats the RAM stage's count, with a pause between repeats
