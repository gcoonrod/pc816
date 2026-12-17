# The UART: testing

How rev 2 proved its UART and serial port: a register test that names a dead address line, the internal loop, a loopback plug, a handshake check against a real computer, a clock comparison, and a host-side flood that judges the whole terminal by the cursor's final position.
Each test was proved first against a model of the board with faults injected, then on the board.

## Rules

- **UART-7.** Load the divisor latches before anything else. ([Why](programming.md#setting-it-up))
- **UART-8.** After power-up, wait out the frame the receiver holds before clearing the FIFO. ([Why](programming.md#setting-it-up))

## The register test

The test first proves the UART answers at all, and which address line doesn't reach it if one doesn't [decided: design]:
- **Two registers that should differ, read as one,** name the address line that tells them apart. The test writes LCR and then reads the scratch register (7 against 3: A2), the interrupt enable register (1 against 3: A1), and the divisor latch's two halves (0 against 1: A0).
- **A0 stuck low** leaves only the even registers reachable, so the test also looks for MCR changing while LCR and the scratch register don't.
- **The data path:** 256 values through the scratch register. A path that always reads the same, or wrong bits, is blamed on the bus, not the UART, if the VDP's path shows the same fault.
- **Reset:** after a reset, IER, IIR, LCR and MCR must read 00, 01, 00 and 00, and LSR must read 60 once the transmitter is idle.

An undriven bus can fool it: until the pull-ups have pulled the bus up, it still holds the last byte written, and a UART that doesn't answer seems to return it. The test waits 10 µs before each such read [decided: design].

The reset check failed the first time on the board, because LSR's idle bits follow the baud clock and no divisor had been loaded (see [programming.md](programming.md#setting-it-up)) [measured: rev 2, 2026-12-12].

## The internal loop

With MCR's loop bit set, the transmitter feeds the receiver and each modem output feeds an input inside the chip [TI-UART p. 27]. Rev 2's test then checks [decided: design]:
- that the FIFOs turn on, which shows the part is a working 16550A and not a 16450
- 256 bytes at 115,200 baud, counting wrong bytes, overruns, parity, framing and break errors
- the four modem outputs, one at a time, against MSR

If nothing comes back but the registers work, it blames the UART's clock first [decided: design]. All of this passes on rev 2 with nothing plugged into the port [measured: rev 2, 2026-12-12].

## Cold starts

The terminal's self-test caught the receiver's stray byte only after a true cold start (see [programming.md](programming.md#setting-it-up)) [measured: rev 2, 2026-12-17]:
- Every pass before 2026-12-17 had a USB adapter on the console header, with its transmit wire connected.
- With only that wire off, 3 of 3 cold starts failed; with it on, 1 of 2.
- A reset from the programmer, which keeps the power up, never showed it.

So the last power-up tests run with every bench lead unplugged, as the board will be used, and read the result from the screen and the fault LED [decided: design]. After the fix, the closed case with every lead off passed [measured: rev 2, 2026-12-17].

## The clock comparison

Rev 2 has three crystal clocks: the MCU's 20 MHz, the VDP's 10.738635 MHz and the UART's 1.8432 MHz. The test times a VDP frame and a block of 255 characters through the internal loop by the MCU's clock, and compares each with its nominal length [decided: design]:
- **Both off by the same amount:** the MCU's clock is wrong.
- **One off:** that chip's crystal is wrong.

A scope measured the UART's can at 1.843188 MHz, −7 ppm, a clean 0 to 4.9 V square wave at 50% [measured: rev 2, 2026-12-14].

## The loopback plug

The test `rs232` needs a female DE-9 that joins pins 2–3 (TXD to RXD), 7–8 (RTS to CTS) and 1–4–6 (DTR to DCD and DSR) [decided: design]. It sends data at 115,200 and 9600 baud through the RS-232 drivers and the connector, and checks each handshake line within 1 ms. That deadline is too short for a computer at the far end of a USB adapter, so with no plug the test is skipped, not failed [measured: rev 2, 2026-12-15].

## A real computer at the far end

A null-modem cable and a USB adapter tested what the plug doesn't need [measured: rev 2, 2026-12-15]:
- **Data:** the board sends back every byte it receives, at 115,200 and 9600 baud.
- **Handshakes:** the board steps its RTS and DTR a second apart, one line at a time, and prints CTS, DSR and DCD as they change; a script on the computer does the same from its end. Each output arrived at the far end's input.
- **DCD** stayed off at both ends throughout, so the cable most likely doesn't carry it, and the board's DCD receiver is still untested.

The activity LEDs were checked by eye: TX flashes as the board sends. RX needs something to come back, so it waits for the plug or a computer [measured: rev 2, 2026-12-14].

## The bus cycle on a scope

A loop of UART writes, about 74,000 a second, showed each one against the UART's limits on a logic analyser [measured: rev 2, 2026-12-14]:

| Event, from PHI2 rising | Time | The limit |
|---|---|---|
| Address and R/W set | −950 ns | |
| The chip select falls | −234 ns | |
| Data valid | −212 ns | 560 ns of setup before PHI2 falls; needs 15 |
| PHI2 falls, ending the strobe | 348 ns | a 348 ns strobe; needs 80 |
| The chip select rises | about 556 ns | about 208 ns of hold; needs 20 |

The limits are the TL16C550A's [TI-UART p. 7]. Every margin is large because the MCU drives the bus at about 1 MHz.

## The host-side check

A program on the computer judges the whole terminal through the serial port, with no camera [decided: design]:
- **The replies:** the identity and status queries, and a cursor-position report from a size probe that gives the host's rows.
- **The flood:** 100,020 printable characters with no CR or LF, so the screen wraps and scrolls every 40, then a cursor-position query. The final cursor must be at the last row, column 21: one lost byte moves it. The time to the reply gives the throughput, which must be at least 3,840 characters a second at 115,200 baud, or 90% of the line's rate below it.
- **Short and blank lines,** which cost the most: each line feed scrolls the whole screen.
- **The board's own log,** read at the same time from its debug port: the longest gap between UART reads must stay under 1 ms, with nothing lost, overrun, mistyped or unsent.

The flood ended at row 24, column 21, at 7,985 characters a second, with the longest gap 670 µs [measured: rev 2, 2026-12-15]. The log found every budget break that the flood's cursor didn't (see [programming.md](programming.md#the-polling-budget)) [measured: rev 2, 2026-12-16].

## Testing against a model first

Rev 2's tests run on the host against a model of the board, with one fault injected at a time: an open address line, a stuck data bit, a missing clock [decided: design]. Each test's report must name the faulty part, and a test that would do something unsafe, such as drive a line another output also drives, fails in the model [decided: design]. On the board, every test passed apart from the first-run divisor fault above [measured: rev 2, 2026-12-12].
