# Spec Delta

## RENAMED Requirements

- FROM: `### Requirement: A slower oscillator is always safe`
- TO: `### Requirement: A slower oscillator never reduces a margin`

## MODIFIED Requirements

### Requirement: A slower oscillator never reduces a margin
Fitting a slower oscillator SHALL lower PHI2 in proportion, with no other hardware change, and SHALL NOT reduce any timing margin. Timers clocked by PHI2 scale with it. [decided: design]

#### Scenario: Running at half speed
- **WHEN** a 16 MHz HCMOS can with 10 ns edges replaces the 32 MHz one
- **THEN** PHI2 runs at 4 MHz, and the machine passes its self-test

#### Scenario: The timing budget at slower clocks
- **WHEN** the timing budget is computed with the oscillator at 32, 30, 28, 24, 20 and 16 MHz
- **THEN** no path's margin is smaller at a lower frequency than at a higher one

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

## ADDED Requirements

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
