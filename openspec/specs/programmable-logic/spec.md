# programmable-logic Specification

## Purpose

Defines how PC816's GALs are written, built, checked and documented, so that what is programmed into each part is what the specs require, and the schematic can be drawn from their pinouts.

## Requirements

### Requirement: Each GAL builds reproducibly from its source
Each GAL's equations SHALL be kept in `logic/` as a galette source, with its JEDEC file committed beside it. Building every source with the galette version pinned in `docs/tools.md` SHALL reproduce every committed JEDEC file exactly. [decided: design]

#### Scenario: A stale JEDEC file
- **WHEN** a source is edited and its JEDEC file isn't rebuilt
- **THEN** the logic check fails and names that GAL

#### Scenario: A fresh checkout
- **WHEN** the logic check runs on a fresh checkout with the pinned galette installed
- **THEN** every source rebuilds to its committed JEDEC file

### Requirement: The programmed logic matches a model written from the specs
Each committed JEDEC file SHALL be evaluated from its fuses on the host, and compared with a reference model written from the specs. Logic without registers SHALL be compared over every input combination. Registered logic SHALL be compared over every state and every input combination at each clock. [decided: design]

#### Scenario: An equation error
- **WHEN** a GAL's equations differ from its model in one input combination
- **THEN** the check fails and reports that combination, the expected output and the GAL's output

#### Scenario: A misread fuse map
- **WHEN** the evaluator is run on small test sources whose truth tables are known
- **THEN** every output matches its known truth table

### Requirement: Bus cycles are simulated through all the logic
A cycle-level simulation SHALL run sequences of bus cycles through every GAL's JEDEC file, the clock flip-flops and the I/O latch. For every device's reads and writes, waited or not and extended by IORDY or /WAIT, it SHALL check:
- the wait counts
- one strobe per access, with each edge where the design puts it
- RDY changing only after PHI2 rises
- LE and the '245 enable
- /HOLD's span
- the buffer enables' windows
- the chip selects' bank qualification

[decided: design]

#### Scenario: A UART read
- **WHEN** the simulation runs `LDA $DF20` with the data bank register at `$00`
- **THEN** RDY is low at two PHI2 falls, /IORD falls once and rises once, and the UART's chip select stays active until the first PHI2 rise after the access

#### Scenario: A CF read extended by IORDY
- **WHEN** the simulated CF card holds IORDY low long enough to add three wait states to a data-register read
- **THEN** the access lasts eight PHI2 cycles, and -IORD falls once and rises once

### Requirement: No GAL output can glitch
No strobe, chip select, buffer enable, RDY, /HOLD or IRQ output of any GAL SHALL glitch. For every input change the simulation makes, simultaneous ones included, three-valued evaluation of the fuse map SHALL show the output holding or changing once. Exempt are outputs decoded only from the CPU's address, bank, VDA, VPA and RWB, while those change in PHI2's low phase; the memories' /OE and the RAMs' /WE carry PHI2 and are not exempt. [decided: design; the exemption, decided: owner, 2026-12-18]

#### Scenario: A strobe across a wait
- **WHEN** a VDP read's three wait states are simulated, with PHI2 and the wait count treated as changing together at each PHI2 rise
- **THEN** ~CSR has no unknown value between its fall and its rise, and none before or after the access

#### Scenario: An address change during PHI2 low
- **WHEN** the CPU's address moves from one RAM-0 address to another during PHI2's low phase
- **THEN** the address GAL's region code may pass through an unknown value without failing the check, and /RAM0_OE and /RAM0_WE stay high throughout

#### Scenario: A hazard is reported
- **WHEN** an equation is edited to drop a term that held a strobe low across a PHI2 edge
- **THEN** the check fails, naming the output, the cycle and the inputs that changed

### Requirement: Pinouts and parts are documented for the schematic
`logic/README.md` SHALL give each GAL's part number, its programmer entry, and every pin's signal, direction and connection. Each table SHALL match its source's pin list, and SHALL list the GAL's spare pins. [decided: design]

#### Scenario: Drawing the schematic
- **WHEN** the schematic change places the wait-state GAL
- **THEN** it takes every pin's signal and connection from the table, and the table matches the pin list in the GAL's source

#### Scenario: A pin renamed in a source
- **WHEN** a source's pin list changes and `logic/README.md` doesn't
- **THEN** the logic check fails and names the GAL and the pin
