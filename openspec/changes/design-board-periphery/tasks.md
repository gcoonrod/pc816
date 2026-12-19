# Tasks

## 1. The parts spike

Run this group first (design D1). Write its findings to `research/<date>-periphery-parts-spike.md`, dated the day it runs. Put each downloaded file in its own new directory in the scratchpad until task 2.1 files it.

- [x] 1.1 Find an in-production through-hole part, stocked at a major distributor, for each connector in design D1:
  - a male DE-9 and a female DB-25, right-angle, with board locks
  - two 6-pin mini-DINs, or a stacked pair
  - a right-angle RCA jack
  - the slot's vertical 2 × 22 card edge at 2.54 mm, with its board thickness and whether it takes a polarising key without losing a contact
  - a shrouded 2 × 5 header, a 1 × 3 header, and a panel-mount momentary button
  - a shrouded 2 × 20 header with pin 20 removed (or one whose pin 20 can be pulled), a 4-pin, 2.5 mm floppy-style power header with two female housings and contacts for its lead, and a 40-conductor IDE ribbon cable of 15 cm or less, ready-made or with IDC connectors, keyed with pin 20 blocked at both connectors, since both headers have pin 20 removed (design D13)

  For each, record the MPN, the rating that qualifies it, its lifecycle status and its stock on the day. Verify: every connector in design D1 has a part, and each part's shell, if it has one, has tabs or pins for the ground plane.
- [x] 1.2 Record the owner's CF-to-IDE adapter, a Mesa CFADPT-CS (design D13). Copy from its datasheet [MESA-CFADPT pp. 1, 2] its pinouts, its jumpers, and its size and hole positions for the enclosure change. Record the owner's answers of 2026-12-19: the adapter will be unterminated (a CFADPT-CS-NT, or the termination removed), and its 40-pin header has pin 20 removed. Ask the owner for its mounting holes' diameter, which the datasheet doesn't give.

  Ask the owner to check with a meter, unpowered and with no card:
  - the card's pin 9 (-ATA SEL) to ground, and where the card's pin 44 goes with W2 and W3 right
  - P1's pins 2 and 3 to IDE pin 2 (ground), and P1's pin 4 to pin 41 or 42 of the 44-pin connector (VCC)
  - which end of P1 is its pin 1, the key, so the lead's +5 V contact can be placed to meet pin 4

  Stop and ask the owner how to proceed if pin 9 isn't grounded, or if P1's +5 V isn't its pin 4. Verify: the spike records each answer and check, tagged with the owner's date.
- [x] 1.3 Find the parts in design D1, recording each as in 1.1:
  - the LM386 in DIP-8
  - SN74HCT245N, SN74HCT125N and CD74HCT14E
  - the 2N4401, or an NPN that meets design D4's figures
  - a 1N4148-class diode
  - an 8 Ω, ~0.5 W speaker with leads
  - a 10 kΩ trimmer

  Verify: each has a part, or a named equivalent that meets the design's figures.
- [x] 1.4 Find sources for:
  - the PC's DB-25 printer-port pinout, such as IBM's technical reference for the parallel printer adapter
  - ATA's host-side series resistors and its DD7 pull-down, such as a T13 ATA draft
  - the floppy power connector's pinout
  - a 40-conductor ribbon cable's capacitance per metre

  Verify: they give every pin in the `parallel-port` spec's pinout and the figures design D13 marks `[inference]`, and the spike records each page.
- [x] 1.5 Write the spike's verdicts and a recommendation for each position. Bring any choice that would change the design or a spec to the owner before group 3 starts. Verify: every position in design D1 has a part or a recorded stop, and every owner decision is tagged with its date.

## 2. Datasheets and citations

- [x] 2.1 File each datasheet the spike used in `parts/<maker>/<part>/`. Give each a key in `parts/sources.md`, with its Document, Revision, Stored at, Retrieved from and, where they differ, Pages, as in the power change's entries. Include Mesa's CFADPT-CS datasheet as `MESA-CFADPT`: revision "8-05", from <https://www.mesanet.com/pdf/diskcard/cfadptcsds.pdf>, with no printed page numbers, so cited by PDF page. Verify: every Stored at path exists, and each file's SHA-256 is recorded in the spike.
- [x] 2.2 Replace each `[inference]` in `design.md` that a filed datasheet now covers with its page, and correct any figure that differs. Check each new page on the filed PDF. Verify: the spike's table lists every page checked and its result, and `openspec validate design-board-periphery --strict` passes.
- [x] 2.3 Carry the spike's outcomes into the artifacts:
  - Add the slot socket's board thickness to the `expansion-slot` delta. It goes in as a MODIFIED "A vertical, top-loading 44-contact card edge", with the whole block copied from the main spec.
  - Note each chosen part in `design.md` and `proposal.md`, and the adapter's details from task 1.2.
  - Replace the `ide-port` spec's `[inference]` on the DD7 pull-down with the source's page from task 1.4.

  Verify: `openspec validate design-board-periphery --strict` passes.

## 3. The circuits and the budget

Start this group only after task 1.5's choices are made.

- [x] 3.1 Create `hw/board-periphery.md`, checking first that it doesn't exist. Give it the audio path (design D3) with every value:
  - R1, R2 and R3
  - the coupling capacitors, the 100 kΩ, the trimmer
  - the pin 7 bypass, the Zobel network and the supply decoupling

  Compute each source's level at the trimmer's top from the LM386's input range. Verify:
  - PB7's full swing and a 1 V peak-to-peak AUDIO_IN each stay within the input range.
  - AUDIO_IN's load is at least 10 kΩ.
  - Each `audio` requirement is named beside the paragraph that meets it.
- [x] 3.2 Add the composite output (design D4) to `hw/board-periphery.md`:
  - the stage, the clamp diodes and the test point
  - the level calculation into 75 Ω, from the VDP's typical and minimum swings [TI-9118 p. 4-2]

  Verify: the calculation gives 0.7–1.3 V from sync tip to white, the chosen transistor meets design D4's figures, and each `composite-video` requirement is named.
- [x] 3.3 Add the parallel port (design D5) to `hw/board-periphery.md`:
  - a table from each DB-25 pin, through its resistor and buffer pin, to its VIA pin
  - the pull-ups, CA2's DIR and the '14's spare gate
  - the firmware rules: the direction sequence, ORB before DDRB, the status inversion, and CA1's edge

  Verify: all 17 signal pins and the 8 grounds are assigned, each signal through a socketed buffer and a resistor, and each `parallel-port` requirement is named.
- [x] 3.4 Compute the budget's new rows from the filed datasheets:
  - the LM386 at full volume with a square wave into 8 Ω
  - the three HCT chips with their pull-ups
  - the second MAX232EIN
  - the CF adapter's activity LED, from its resistor if the owner can read it, or else design D12's 10 mA

  Replace the two allowances in `hw/power-and-reset.md`'s current budget, recompute its totals, and copy the rows into `hw/board-periphery.md`. Verify: the grand total is ≤ 3.5 A (`power-and-reset`), and each row is cited or marked `[inference]`.
- [x] 3.5 Add design D2's table of reset levels to `hw/board-periphery.md`. Add rows to `logic/README.md`'s logic-level audit, after L32 and in its columns:
  - CA2 into the '245's DIR, with its pull-up
  - PB0–PB3 through the '125
  - the '14's outputs into PB4–PB7 and CA1
  - the '245's B side into PA0–PA7, and PA0–PA7 into it

  Verify: every row gives the driver's guaranteed level and the receiver's threshold, each cited by page, and passes at 4.75 V.
- [x] 3.6 Count the IDE cable in the timing checks, for an unterminated adapter (design D13):
  - Add `cf_cable_pf`, the cable's and the adapter's capacitance per line, to `checks/timing-figures.toml`, with task 1.4's figure for the cable.
  - Add it to the load in `cf_series`, and to IORDY's load in its pull-up path.
  - Reword `cf_load_pf`'s and `cf_series_ohms`'s notes from the socket to the card in its adapter.

  Run `uv run checks/timing.py` and `uv run pytest checks/`. Record the before-and-after margins of every CF path in `checks/README.md`, as the power change did. Verify: 0 paths fail, and every CF path's new margin is recorded.

## 4. The connectors and their pinouts

- [x] 4.1 Add the serial port (design D6) to `hw/board-periphery.md`:
  - both MAX232EINs' pin assignments, from TI-MAX232E pp. 3 and 11
  - the DE-9's table
  - ~RI's tie, the spare driver's input, the capacitors and the GND vias

  Verify: the seven lines and ground are each assigned once, and each `serial-port` requirement is named.
- [x] 4.2 Add the PS/2 ports and the UPDI header (design D7, D10) to `hw/board-periphery.md`. Ask the owner for the UPDI programmer's pin order. Verify: each mini-DIN pin is assigned [IBM-KBD p. 49], the UPDI header matches the owner's programmer, and each `keyboard-controller` requirement this change adds is named.
- [x] 4.3 Add the front-panel header (design D8) to `hw/board-periphery.md`:
  - its table
  - each LED's current, across the rail's range and the LED's forward voltage
  - the reset node, and the behaviour with nothing connected

  Verify: each LED's current is at most 5 mA, PB6's sink is within the VIA's rating [WDC-VIA p. 38], and each `front-panel` requirement is named.
- [x] 4.4 Add the slot's contact map (design D9) to `hw/board-periphery.md`, with the note on a reversed cartridge for the enclosure change. Verify, by counting the table:
  - its 44 contacts hold the slot spec's 34 signals, 3 × +5 V, 6 × ground and 1 reserved
  - B11 and B13 are ground
  - it matches the `expansion-slot` delta contact for contact
- [x] 4.5 Add the IDE header and the adapter's power (design D13) to `hw/board-periphery.md`:
  - the header's pin table
  - D7's pull-down, pin 29's pull-up and CSEL's ground
  - the adapter's jumpers for assembly: W1 up for master, W2 and W3 right for NORmal; and its version, unterminated
  - the power header, its lead's wiring to the adapter's P1 and its fuse
  - the adapter's size, holes and card slot, for the enclosure change
  - the adapter's voltage at 100 mA, from the rail's low point, less the fuse and the lead
  - the cable

  Then rewrite `hw/power-and-reset.md`'s CF socket text for the header and the adapter: the static straps, the resistor table's pin column (IDE pins), the decoupling row, bring-up step 20 and the traceability rows. Verify:
  - the adapter's +5 V is at least 4.5 V
  - `grep -n "CF socket" hw/power-and-reset.md` finds nothing that describes the board as it now is
  - each `ide-port` requirement, and each `power-and-reset` requirement this change modifies, is named
- [x] 4.6 Add a connector list to `hw/board-periphery.md`, for the layout and enclosure changes. For each connector give its part, its edge (rear, top or inside), its shell grounding and the section with its pinout, and add design D11's placement constraints. Verify: every connector in design D11 appears once.

## 5. Bring-up and integration checks

- [x] 5.1 Add a bring-up procedure for these circuits to `hw/board-periphery.md`, for the `board-bring-up` change to adopt:
  - the beep at 1 kHz; silence in reset and with PB7 left high, with no DC through the speaker
  - AUDIO_IN's tone, and the volume turned down to silence
  - the video's levels into 75 Ω, and a picture in every mode
  - the parallel port on a loopback plug: data out and in, the controls, the status, and /ACK's interrupt; and a printer at power-up
  - the serial port to a PC on a null-modem cable, DTR and DCD, and RI inactive
  - both PS/2 devices ready, and the UPDI header programming the controller
  - the front panel: a bare LED's current, the user LED dark in reset, the board with nothing connected, and the reset button on a long lead
  - the CF adapter: its jumpers checked and its termination absent, the power lead checked pin by pin with a meter before it is plugged in, the adapter's +5 V under load, the card answering as device 0, a status read with no card showing BSY clear, and -IORD and -IOWR probed at the adapter for clean edges

  Verify: each scenario in this change's delta specs that can only be checked on the board maps to a step.
- [x] 5.2 Add a step to 5.1's procedure that measures, during reset, the level of each pin in design D2's table at the VIA's socket. Verify: the step gives each pin's expected level and its pull-up, and it comes before any cable is connected.
- [x] 5.3 Check that every requirement in this change's eight delta specs is met by one of these:
  - a section of `hw/board-periphery.md`
  - a row of the logic-level audit
  - the current budget
  - a bring-up step

  Write the mapping as a table at the end of `hw/board-periphery.md`. Verify: no requirement is unmapped, and `openspec validate design-board-periphery --strict` passes.
- [x] 5.4 Check every source tag and relative link. Cover this change's artifacts, `hw/board-periphery.md`, the spike, and the edited parts of `hw/power-and-reset.md`, `logic/README.md`, `checks/README.md` and `checks/timing-figures.toml`. Verify: each `[KEY p. N]` resolves to `parts/sources.md` or the guide's `sources.md`, and each relative link opens a file that exists.

## Workflow follow-up

- Review the applied change with the owner, and commit only when asked.
- Archive the change with a spec sync. Then repoint its relative links, which move one level deeper, and any link into it from `hw/` or other docs.
- The follow-ups for other changes are listed in `proposal.md` under "Out of scope".
