## MODIFIED Requirements

### Requirement: The amplifier's draw is budgeted
The audio amplifier's worst-case draw from +5 V, at full volume with the beep sounding, SHALL be a row of the +5 V current budget, and the budget SHALL still be within 5 A (`power-and-reset`). [decided: design; decided: owner, 2026-12-19]

#### Scenario: The budget
- **WHEN** the current budget is recomputed with the amplifier's worst case
- **THEN** the total is at most 5 A
