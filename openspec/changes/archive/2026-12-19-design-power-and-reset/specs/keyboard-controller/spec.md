# keyboard-controller

## MODIFIED Requirements

### Requirement: Ctrl-Alt-Del resets the machine
When either Ctrl, either Alt and either Delete key are held together, the controller SHALL pull the reset supervisor's input low, through an open-drain output, for at least 10 µs: ten times the supervisor's minimum [MX-DS1813 p. 4]. The output SHALL never drive high, because the supervisor and the reset button drive the same node. The controller SHALL NOT be reset by the system reset. [decided: owner; decided: design]

#### Scenario: A warm reset
- **WHEN** Ctrl, Alt and Delete are pressed together
- **THEN** the machine resets, the controller keeps running, and after the BIOS sends a link reset the controller reports both devices' status

#### Scenario: The pulse's length
- **WHEN** the controller's firmware handles a Ctrl-Alt-Del
- **THEN** it switches the reset output to low for at least 10 µs, then releases it to high impedance, and never drives it high
