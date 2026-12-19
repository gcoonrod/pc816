# Proposal: design the power supply, the reset circuit and the connector protection

Source tags follow `docs/vdp-uart-guide/README.md`. Citation keys are defined in `parts/sources.md` and the guide's `sources.md`; the keys this change adds (`TI-LM2676`, `TI-LM2678`, `TR-TSR3`, `MX-DS1813`, `TI-TL7705A`, `MC-MCP130`, `TI-MAX232E`, and the parts spike's keys) are filed by its tasks. "Arch D*n*" and "GAL D*n*" mean decisions of the archived designs [define-system-architecture](../archive/2026-12-18-define-system-architecture/design.md) and [write-gal-equations](../archive/2026-12-18-write-gal-equations/design.md).

## Why

The schematic can't be drawn without the parts that power the board and start it. Those parts were left to this change:
- **The GAL change left the reset circuit open.** The boot GAL latches the image switches on RSTCLK's rising edge, and the 74HCT14's three spare inverters are reserved for RESB and that edge (GAL D1, D4; `logic/README.md`). Until this change, the schematic would tie them to ground.
- **Nothing yet supplies +5 V,** or says how much current the board, the PS/2 devices and a cartridge may draw.
- **Some parts can't be replaced.** The TMS9118, the TL16C550A and the TMS4416s are out of production [decided: owner]. A fault on the supply, or static on a connector, could cost the board one of them. The CF socket is on the back panel [decided: owner], so its lines can be touched from outside the case.

## What Changes

- **The power input:** a 12 V, 2 A adapter on a 5.5 × 2.1 mm centre-positive barrel jack. Then a polyfuse, a series power switch, a series Schottky diode against reverse polarity, and the regulator's input capacitors. No input TVS and no 5 V crowbar [decided: owner].
- **The regulator:** an LM2678T-5.0 buck in a TO-220-7 with a clip-on heatsink, giving 4.85–5.15 V over line, load (0.1–5 A) and temperature [TI-LM2678 p. 5; decided: owner, 2026-12-19]. Its ON/OFF pin is left open, which means on [TI-LM2678 p. 11].
  - The owner first chose the LM2676T-5.0, a 3 A part [decided: owner, 2026-12-18]. The current budget then came to 3.04 A, so the LM2676's 5 A sibling replaces it. It has the same pinout, takes the same support parts, and fits the same footprint.
- **A parts spike comes first.** It finds in-production through-hole parts for the regulator's inductor, capacitors and diode, and checks every new part's stock. If the parts were hard to find, the change would have fallen back early to a Traco TSR 3-2450 module [decided: owner]. They weren't, so the fallback wasn't taken (`research/2026-12-19-power-parts-spike.md`).
- **The current budget:** a 3.5 A plan, with every figure's source recorded [decided: owner, 2026-12-19]. From each part's datasheet, the worst case is about 3.04 A: about 2.36 A for the board, 375 mA for the PS/2 devices, and 300 mA for a cartridge.
- **Fused connector power:**
  - One 0.75 A polyfuse feeds both PS/2 ports' +5 V. No 0.5 A part was low enough in resistance after a trip [decided: owner, 2026-12-19].
  - A low-resistance polyfuse feeds the slot's +5 V.
  - A cartridge may draw at most 300 mA [decided: owner].
- **The reset supervisor:** a DS1813-5 in TO-92, ordered as the DS1813-5+, which is Active. The TL7705ACP was the fallback if the spike found the DS1813 unobtainable [decided: owner].
  - It holds reset while +5 V is below 4.50–4.75 V, and for 100–300 ms after it recovers [MX-DS1813 p. 4].
  - The reset button and the keyboard controller's open-drain Ctrl-Alt-Del output both pull its RST pin low. It debounces both and stretches each into a full reset [MX-DS1813 pp. 2, 4].
- **The reset tree.** It uses the 74HCT14's three spare inverters:
  - **Gate 4** gives the UART's active-high MR.
  - **Gate 5** gives the on-board /RESET: the CPU's RESB, both VIAs, the VDP and the boot GAL's RSTCLK.
  - **Gate 6** gives /RESET_EXT, through 33 Ω, to the slot and the CF card.
- **Static CPU and CF straps:**
  - The CPU's BE and ABORTB get 10 kΩ pull-ups. The datasheet gives an internal pull-up only for RDY and RESB [WDC-816 pp. 12, 14, 15].
  - The CF card's -OE is grounded, so the card powers up in True IDE mode [CF-20 p. 56].
- **Connector protection:**
  - 33 Ω series resistors on the CF socket's 16 driven lines, in two isolated DIP-16 networks.
  - A MAX232E in place of the MAX232. Its line pins are rated ±15 kV air-gap and ±8 kV contact discharge (IEC 61000-4-2) [TI-MAX232E p. 4]. It is ordered as the MAX232EIN, because the MAX232ECN is obsolete.
  - Every connector shell tied to the ground plane at the connector.
- **Sockets and bring-up:**
  - The VDP, the UART, the two TMS4416s and the MAX232E go in machine-pin sockets.
  - The obsolete parts are fitted only after +5 V and reset have been checked.
- **Decoupling:**
  - 0.1 µF at every IC.
  - The VDP on a ferrite-filtered branch with 10–50 µF [TI-9118 p. 4-1].
  - A power LED.
  - The regulator and its inductor placed away from the VDP and the composite output.

**Out of scope, noted for later changes:**
- **composite-video:** clamp diodes to +5 V and ground at the RCA jack.
- **enclosure:** vents for about 4–8 W dissipated inside the printed case [inference].
- **firmware:**
  - The BIOS waits at least 100 ms after reset before its first RTC access. The supervisor's 100 ms minimum is shorter than the RTC's 200 ms tRPU maximum [MX-DS1813 p. 4; MX-RTC p. 12].
  - It sets the CF card's 8-bit mode on every boot [CF-20 p. 56].
- **board-bring-up:** the fitting order, with the obsolete parts last.
- **schematic:** the CF socket's other strap pins, and every part's footprint.

## Capabilities

### New Capabilities

- `power-and-reset`: the power input and its protection, the +5 V regulator and its tolerance, the current budget, fused connector power, the reset supervisor and its sources, the reset tree and its levels, the static CPU and CF straps, connector protection, sockets for the obsolete parts, and decoupling.

### Modified Capabilities

- `expansion-slot`:
  - A new requirement limits a cartridge to 300 mA from the slot's +5 V, which the board fuses and keeps at 4.75 V or more at the contacts.
  - A new requirement says how long /RESET is held, so a cartridge can rely on it.
  - The 33 Ω on /RESET is already required by "Every slot signal is buffered", so no change is needed there.
- `keyboard-controller`: "Ctrl-Alt-Del resets the machine" replaces "long enough to start a reset" with a pulse of at least 10 µs on the supervisor's RST pin, ten times the DS1813's minimum [MX-DS1813 p. 4].

## Impact

- **Parts:**
  - New: the LM2678T-5.0 with its inductor, capacitors, diode and clip-on heatsink; the jack, the switch, the input Schottky and three polyfuses; the DS1813-5; the MAX232E; two 33 Ω DIP-16 networks; machine-pin sockets; pull-ups; the ferrite.
  - Gone: the MAX232.
- **Datasheets:** `inbox/DS1813.pdf` and `inbox/lm2676.pdf` are filed under `parts/`, with the LM2678, TSR 3, TL7705A, MCP130 and MAX232E documents, every datasheet the parts spike cites, and entries in `parts/sources.md`.
- **Hardware docs:** a new `hw/power-and-reset.md` records the power chain, the current, voltage and input budgets, the reset tree, and the CF resistor positions, for the schematic change.
- **Logic docs:** in `logic/README.md`:
  - The 74HCT14 table gives gates 4–6 their reset nets.
  - The boot GAL's pin 1 names its source.
  - The logic-level audit gains rows for the reset nets, after L25.
- **Checks:** `checks/timing-figures.toml` gains the 33 Ω on the CF lines, and `checks/timing.py` is rerun.
- **Firmware rules:** the RTC wait after reset, and the CF card's 8-bit mode set on every boot.
- **Board:** a TO-220 regulator standing on its leads, with a clip-on heatsink and copper around its leads; sockets; and the connector shells' ground connections. The schematic change takes all of it from this change's design and `hw/power-and-reset.md`.

