# Proposal: design the audio path, the video output, the parallel and serial ports, and every connector

Source tags follow `docs/vdp-uart-guide/README.md`. Citation keys are defined in `parts/sources.md` and the guide's `sources.md`. The keys for the parts this change adds are filed by its parts spike. "Arch D*n*", "GAL D*n*" and "power D*n*" mean decisions of the archived designs [define-system-architecture](../archive/2026-12-18-define-system-architecture/design.md), [write-gal-equations](../archive/2026-12-18-write-gal-equations/design.md) and [design-power-and-reset](../archive/2026-12-19-design-power-and-reset/design.md).

## Why

The architecture left four small pieces of hardware to later changes: parallel-port buffering, the audio path, the composite video output, and the connectors. The schematic can't be drawn without them. Power and reset are now designed, so these are the last pieces before the schematic.
- **The beep has no driver.** VIA 2's PB7 makes the tone from timer 1 (arch D12), and the slot's AUDIO_IN must be mixed in at a level this change sets (`expansion-slot`).
- **The VDP's output reaches no jack.** Rev 1 and rev 2 proved an output stage, and the power change deferred clamp diodes at the RCA jack to this change.
- **The parallel port has a VIA but no buffers.** VIA 1's lines are allocated (arch D12), but nothing stands between it and the DB-25.
- **No connector has a part or a full pinout.** That covers the serial port, the PS/2 ports, the parallel port, the video jack, the CF card's connection and the slot's 44 contacts. The case and the layout both need the connectors' parts and positions.
- **At reset the W65C22S leaves every port pin an input,** held by a bus holder at an undefined level [WDC-VIA p. 36]. So any pin that drives a buffer, an LED or a cable needs a resistor to give it a known level. The W65C22S's bus holder takes at most 20 µA, and the NMOS W65C22N's table allows 1.6 mA [WDC-VIA p. 38]. So the design chooses a high as every pin's safe level, and sets it with a pull-up strong enough to beat even the 1.6 mA.

## What Changes

- **A parts spike comes first.** It finds an in-production through-hole part, stocked at a major distributor, for:
  - every connector: the DE-9, the DB-25, two PS/2 mini-DINs, the RCA jack, the IDE and adapter-power headers, and the slot's 2 × 22 card edge
  - the LM386, the parallel port's buffers, the video transistor, the speaker, the front-panel header and the reset button
  - It also records the owner's CF-to-IDE adapter, a Mesa CFADPT-CS: its jumpers, its mounting holes, and a meter check of its straps and power pins.
  - **It passed** (`research/2026-12-19-periphery-parts-spike.md`), and design D1 lists every part it chose. The owner chose two black PS/2 sockets, an IDE cable built from 3M parts, and a stocked 2 × 20 header with pin 20 removed by hand [decided: owner, 2026-12-19]. The owner's adapter has about 3.2 mm mounting holes, and its -ATA SEL is grounded [measured: owner's adapter, 2026-12-19].
- **The audio path:** one LM386 drives an 8 Ω speaker on the front-panel header, with a volume trimmer [decided: owner, 2026-12-19].
  - PB7 is divided down and AC-coupled into it, so a PB7 left high makes no sound and puts no DC through the speaker.
  - AUDIO_IN is mixed in through its own resistor, at line level.
- **The composite output:** rev 2's stage, which passed every picture test [measured: rev 2, 2026-12-12]:
  - 470 Ω load on COMPVID [TI-9118 p. 4-5]
  - a 2N4401 emitter follower on the VDP's ferrite-filtered branch
  - 33 Ω in series, and 470 pF at the RCA jack

  This change adds clamp diodes to +5 V and ground at the jack, which the power change deferred to it.
- **The parallel port:** bidirectional and buffered [decided: owner, 2026-12-19]. Every buffer is a socketed HCT part, so a cable fault damages a cheap chip, not the VIA.
  - **The data lines** go through a 74HCT245, its direction set by VIA 1's CA2. A pull-up on CA2 makes the lines inputs at reset, so nothing drives the data pins until firmware asks.
  - **The four control lines** go out through a 74HCT125. Pull-ups on PB0–PB3 hold them inactive while the VIA's pins float at reset.
  - **The five status lines,** ACK included, come in through a 74HCT14's Schmitt inputs.
  - Series resistors and pull-ups at the DB-25 complete it, which is wired in the PC's pinout.
- **The serial port:** a male DE-9 wired as DTE, in rev 2's pinout. It carries TXD, RXD, RTS, CTS, DTR, DSR and DCD [decided: owner, 2026-12-19].
  - That takes a second MAX232EIN, as rev 2 had two MAX232s.
  - The UART's RI input is held inactive.
- **The CF card goes in the owner's CF-to-IDE adapter,** a Mesa CFADPT-CS, not a socket on the board [decided: owner, 2026-12-19]:
  - **The board has a 40-pin IDE header.** A ribbon cable of 15 cm or less runs from it to the adapter on the rear panel. Only D0–D7 are wired, because the card runs in 8-bit mode. The header's pinout is the one Mesa's datasheet gives for the adapter [MESA-CFADPT p. 2].
  - **The adapter's jumper makes the card the master.** The adapter leaves CSEL unconnected and sets master or slave with a jumper [MESA-CFADPT p. 2]. The board grounds CSEL anyway, as ATA requires of a host [T13-ATA6 p. 20]. It pulls up -DMACK, which the adapter's DMA jumpers can pass to the card's pin 44, a pin True IDE mode needs high [CF-20 p. 28].
  - **The adapter's +5 V** comes from a 4-pin floppy-style header through its own resettable fuse, with no +12 V. The adapter's power connector is floppy-style, with +5 V on its pin 4 [MESA-CFADPT p. 2], which the owner's meter check confirmed [measured: owner's adapter, 2026-12-19].
  - **The adapter must be unterminated.** The CFADPT-CS has AC termination on its address and strobe lines, of values the datasheet doesn't give; the CFADPT-CS-NT has none [MESA-CFADPT pp. 1, 2]. The timing checks can't count a termination, and a 15 cm cable with 33 Ω at the source doesn't need one [inference]. The owner chose a CFADPT-CS-NT, or the CFADPT-CS with its termination removed [decided: owner, 2026-12-19].
  - **The power change's CF requirements move from the socket to the header and the adapter.** The 33 Ω resistors now sit at the header, and the timing script counts the cable's capacitance.
- **The PS/2 ports:** two black 6-pin mini-DINs, labelled for the keyboard and the mouse, in IBM's pinout [IBM-KBD p. 49]. The colour-coded part had no stock, so the PC 99 colours are left out [decided: owner, 2026-12-19].
- **The front panel:** one keyed 2.54 mm header carries the reset button, the power LED, the user LED and the speaker [decided: owner, 2026-12-19]. The case mounts them, and the board works with nothing plugged in.
- **The slot's contact map:** each of the 44 contacts gets its signal, with the slot spec's six grounds spread along both rows and on both sides of PHI2. The chosen socket, EDAC's 395-044-520-202, takes 1.37–1.78 mm boards, so a cartridge is a 1.6 mm board [ED-395 pp. 1, 2].
- **A programming header for the keyboard controller:** a 3-pin UPDI header, so its firmware can be updated without pulling the chip [decided: design]. The owner can drop it at review.
- **The current budget:** the LM386's worst case replaces the beep's 100 mA allowance, and the port buffers replace the parallel port's 15 mA. The second MAX232EIN adds about 15 mA. The total must stay within the 3.5 A plan (power D3).

## Capabilities

### New Capabilities

- `audio`: the beep and the cartridge's audio, mixed and amplified to the speaker, silent at reset, with no DC through the speaker.
- `composite-video`: the VDP's output stage, its levels into a 75 Ω monitor, and the protection at the RCA jack.
- `parallel-port`: the 25-pin port's signals and pinout, its bidirectional data and direction control, the levels at reset, the buffering and the protection.
- `serial-port`: the DE-9's pinout and the lines it carries, the RS-232 drivers, and the UART inputs it leaves unused.
- `front-panel`: the header for the reset button, the two LEDs and the speaker, with its pinout and what happens when nothing is connected.
- `ide-port`: the 40-pin IDE header for the owner's CF adapter, its unused pins, the jumpers and straps that make the card the master, the adapter's fused power, its lack of termination, and the cable.

### Modified Capabilities

- `expansion-slot`: adds the slot's contact map. AUDIO_IN gets its level, its coupling and its input impedance. The card edge requirement gets the chosen socket's board thickness.
- `keyboard-controller`: adds the keyboard and mouse ports' connectors, labelled rather than coloured, their pinout, and the UPDI programming header.
- `power-and-reset`: the RS-232 ESD requirement covers each RS-232 driver chip, now that there are two. The CF requirements move from a socket to the IDE header and the adapter: the True IDE strap, the series resistors and the separate reset line.

## Impact

- **Parts** (design D1 gives each one's maker and part number):
  - an LM386N-1
  - an 8 Ω speaker, Same Sky's CMS-40558N-L152, and a Bourns 3386 volume trimmer
  - a second MAX232EIN
  - SN74HCT245N, SN74HCT125N and CD74HCT14E for the parallel port
  - a 2N4401BU and two 1N4148 clamp diodes
  - the connectors: NorComp's DE-9 and DB-25, two Same Sky MD-60SM mini-DINs, a Same Sky RCA jack, EDAC's 2 × 22 card edge with its key, a Sullins shrouded 2 × 20 IDE header, and a TE 4-pin power header
  - an IDE ribbon cable of 15 cm or less built from 3M parts, a TE power lead for the adapter, and a resettable fuse for it
  - Sullins front-panel and UPDI headers, and an E-Switch reset button
- **Datasheets:** each new part's datasheet goes into `parts/`, with a key in `parts/sources.md`, as in the power change. So do Mesa's CFADPT-CS datasheet, and sources for the PC's DB-25 pinout, ATA's host-side resistors, the floppy power connector and a ribbon cable's capacitance.
- **Hardware docs:** a new `hw/board-periphery.md` holds the circuits, the pin tables and the budget's new rows. `hw/power-and-reset.md`'s budget is updated to match, and its CF socket sections are rewritten for the IDE header.
- **The current budget:** recomputed with the new rows, and checked against 3.5 A.
- **The timing checks:** `checks/timing-figures.toml` adds the cable's and the adapter's capacitance to the CF paths and IORDY, and `checks/README.md` records the new margins.
- **The board:**
  - three more sockets for the parallel port's chips, one more for the second MAX232EIN, and one for the LM386
  - six connectors on the rear edge and the CF adapter on the rear panel, the slot on top, and the IDE, adapter-power, front-panel and UPDI headers inside
- **No firmware is written here.** The specs set the rules the BIOS must follow: the parallel port's direction sequence, the beep's idle level, and the UART's unused inputs.

**Out of scope, noted for later changes:**
- **schematic:** the bus probe header's pin order, set for the owner's logic analyser; the RTC's battery holder; every part's footprint.
- **enclosure:** the rear panel's cutouts, the CF adapter's mount, the front panel's button, LEDs and speaker mount, and the slot's opening.
- **firmware:** the beep routine and the parallel-port driver, following the `audio` and `parallel-port` specs.
- **board-bring-up:** the checks this change adds to the procedure in `hw/power-and-reset.md`.
