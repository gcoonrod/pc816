# Practices

How the project worked, as distinct from what it learned about the chips: what made bring-up quick, and what found the faults.
Each practice says where it paid off; take them as working habits for the new machine.

## Rules

- **PRAC-1.** Keep the logic that doesn't touch pins in a core with no hardware headers, and test it on the host. ([A host-tested core](#a-host-tested-core))
- **PRAC-2.** Every register value and timing figure in code cites its datasheet page. ([Cite the page](#cite-the-page))
- **PRAC-3.** When the board and the reference disagree, find which one is wrong before fixing either. ([Fix the right thing](#fix-the-right-thing))

## A host-tested core

Code that doesn't touch pins lives in a core with no Arduino or AVR headers, and runs its tests on the host: the VRAM test's diagnosis, the font, the pin map, the terminal's parser, screen, keyboard decoder, settings and Set-Up [decided: design]. The terminal's core makes the guarantee mechanical: its build defines a flag that turns the Arduino header into a compile error [decided: design]. The cores are bundled as `reference/vdp_core` and `reference/term_core`, with their tests in `reference/test`.

## A model of the board, with faults

Rev 2's board code is written only against an interface to the hardware, so a model of the board can run it on the host [decided: design]:
- **One fault at a time** is injected: an open address line, a stuck data bit, a missing clock, a garbled keyboard reply, an EEPROM busy too long.
- **Each test must name the right part** in its report when its fault is injected, and a new check gets a new fault.
- **The model refuses unsafe tests:** a test that drives a line another output also drives fails in the model, before it can on the board.
- **Faults found on the board come back as model faults,** so the fix has a test that failed before it: the keyboard's reply glitch, the clock editor, and the UART gaps all did [measured: rev 2, 2026-12-16].

## Measure before building

Costs were measured on the board before more was built on them [measured: rev 1, 2026-11-24; measured: rev 2, 2026-12-15]:
- **The bus write** took 20.5 µs, not the 1–2 µs its timing needs, because of a table-driven loop; found by timing the first demo.
- **The parse cost a byte** and **the longest gap between UART reads** are logged every 10 s by the terminal itself, so a change that slows them shows up in the next run.
- **Every new feature's cost was checked against the UART's 1 ms budget,** and three broke it: each was found in the log, not by reasoning about it (see [uart/programming.md](uart/programming.md#the-polling-budget)).

## A dated bench log

Every bench session goes into a log with its date, the firmware version, the power source and what was connected, newest first: what passed, what failed, the cause, and the fix [decided: owner]. Hardware facts learned on the bench go into the board's description at the same time [decided: owner]. Every `[measured: ...]` tag in this guide comes from that log.

## Cite the page

Every register value and timing figure in code and docs cites the datasheet page it comes from, and the datasheets are kept with a manifest of where each came from and how its page numbers map to the PDF's [decided: owner]. That's how this guide could check its own figures, and how it found that the TMS9118 datasheet and the TMS9918A manual give different access spacing for text mode: 2 µs against 2–3.1 µs [TI-9118 p. 4-4; TI-DM p. 2-4]. Scanned manuals' text layers misread characters, so a figure that matters is checked against the page image [decided: design].

## Fix the right thing

When the board and the reference renderer disagreed, the evidence decided which was wrong, and the fix to the renderer or the tests got a host test of its own [decided: owner]. On rev 1, three rounds of failures were all in the tests, not the board: colour edges that ring, colour pairs too close to show detail, and a strict cut-off that failed cells that were clearly right (see [vdp/testing.md](vdp/testing.md#the-capture-comparator)) [measured: rev 1, 2026-11-24].

## Tools worth reusing

These are in the project's bench package, not this bundle, apart from the renderer [decided: design]:
- **The reference renderer and capture comparator:** render a VDP state from TI's rules, capture the composite output with a USB capture device, and judge it cell by cell after calibrating colours and geometry from the screen itself.
- **A camera server:** a process in a terminal app that has camera permission, which other processes ask for frames and recordings; a session without camera access captures through it.
- **A scope driver:** saves a USB oscilloscope's screen, and times digital leads against each other to judge bus timing against the datasheets' limits.
- **A host-side serial check:** floods the terminal through its serial port and judges it by the replies and the cursor's final position (see [uart/testing.md](uart/testing.md#the-host-side-check)).
