# The UART: programming

The TL16C550A's registers, setting it up, its errors and break, a self-test through its internal loop, flow control done by hand, and the polling budget that rev 2's terminal had to keep.
Rev 2 polled the UART because its MCU drove the shared bus in software; the last section says what changes with interrupts on a real CPU.

## Rules

- **UART-5.** At 115,200 baud the 16-byte receive FIFO fills in 1.39 ms: read the UART at least every 1 ms. ([The polling budget](#the-polling-budget))
- **UART-6.** The TL16C550A has no automatic flow control: firmware must drive RTS and obey CTS. ([Flow control](#flow-control))
- **UART-7.** Load the divisor before anything else. ([Setting it up](#setting-it-up))
- **UART-8.** After power-up, wait out the frame the receiver holds before clearing the FIFO. ([Setting it up](#setting-it-up))

## Registers

A2–A0 and LCR's bit 7, DLAB, select the register [TI-UART p. 19]:

| A2–A0 | DLAB | Read | Write |
|---|---|---|---|
| 0 | 0 | receiver buffer | transmitter holding register |
| 1 | 0 | interrupt enable | interrupt enable |
| 0, 1 | 1 | divisor latch LSB, MSB | divisor latch LSB, MSB |
| 2 | — | interrupt identification | FIFO control |
| 3 | — | line control (LCR) | line control |
| 4 | — | modem control (MCR) | modem control |
| 5 | — | line status (LSR) | (not to be written) |
| 6 | — | modem status (MSR) | |
| 7 | — | scratch | scratch |

The line control register sets the framing [TI-UART pp. 24–25]:
- bits 0–1: 5 to 8 data bits
- bit 2: 1 stop bit, or 2 (1½ with 5 data bits); the receiver checks only the first
- bit 3: parity enable; bit 4: even parity; bit 5: stick parity, which with bits 3 and 4 makes the parity bit always 0 (bit 4 set) or 1 (bit 4 clear)
- bit 6: break
- bit 7: DLAB

The line status register reports [TI-UART pp. 25–26]: bit 0 data ready, bit 1 overrun, bit 2 parity error, bit 3 framing error, bit 4 break, bit 5 transmitter holding register empty, bit 6 transmitter empty, and in FIFO mode bit 7, an error somewhere in the FIFO. Bits 2–4 belong to the character at the top of the FIFO [TI-UART p. 26].

The modem control register drives ~DTR (bit 0), ~RTS (bit 1), ~OUT1 and ~OUT2 (bits 2–3) and the internal loop (bit 4) [TI-UART pp. 26–27]. Its bits 5–7 read 0: the TL16C550A has no automatic flow control [TI-UART p. 20].

The FIFO control register enables the 16-byte FIFOs, clears them, and sets the receive interrupt's trigger level to 1, 4, 8 or 14 bytes [TI-UART p. 21].

## Setting it up

The divisor latches "must be loaded during initialization" [TI-UART p. 28]. Rev 2's first UART test failed on this: after a reset, LSR read 0x00 where 0x60 (both transmitter-empty bits) was expected, because LSR's idle bits follow the baud clock, which hadn't run [measured: rev 2, 2026-12-12]. Loading a very slow divisor reproduced it, and the test now loads the divisor first [measured: rev 2, 2026-12-12].

The divisor powers up as 0x0000, and the receiver can power up part-way through a frame, which a divisor of 0 never clocks [measured: rev 2, 2026-12-17]. It finishes once the divisor is set, after the FIFO has been cleared. In loop-back with nothing sent, 0xFF arrived 63 or 112 µs after set-up at divisor 1, on every one of 5 cold starts. That is up to about 15 bit times after the divisor was written, longer than any frame. The terminal's self-test read it as its first byte and failed. A reset that keeps the power up leaves the divisor loaded, and nothing arrives [measured: rev 2, 2026-12-17].

The order rev 2's set-up uses [decided: design]:
1. Write LCR with DLAB set and the framing.
2. Read the old divisor. If it is 0, this is the first set-up since power-up.
3. Write the divisor's low byte, then its high byte.
4. Write LCR again with the framing and DLAB clear.
5. Write 0 to the interrupt enable register: the terminal polls, so the UART never pulls the IRQ line.
6. Write MCR: DTR and RTS on for the terminal, or the loop bit for the self-test.
7. After power-up only, wait 32 bit times at the new rate: 278 µs at 115,200 baud, twice the latest stray byte seen.
8. Turn the FIFOs on and clear them.
9. Read LSR and the receiver buffer once each, to clear stale error flags and data.

The terminal changes the rate, framing or flow control only when its settings change, and sets the UART up again only then [decided: design].

## Errors and break

A byte that arrives with a parity or framing error shows on the terminal as the error glyph, a reversed "?", and ends any control sequence it lands in [decided: design]. On the board, a byte sent at 7O1 between two at 7E1 showed the error glyph, and the log counted one error [measured: rev 2, 2026-12-16]. A break from the host shows nothing, and the log counts overruns, errors and breaks [decided: design].

Setting LCR bit 6 holds the serial output in break until it is cleared [TI-UART p. 25]. The terminal's Break key holds it for 250 ms [decided: design].

## The loopback self-test

MCR bit 4 loops the UART back on itself: the serial output is held high, the input is disconnected, the transmitter feeds the receiver, and the modem outputs are forced inactive, so nothing reaches the line [TI-UART p. 27]. The terminal's power-up check sends 16 bytes through the loop at 115,200 baud and expects them back; a failure blinks the FAULT LED three times [decided: design]. It needs no plug and disturbs no host [decided: design].

## Flow control

Rev 2's terminal receives into a 256-byte ring [decided: design]:
- **At three-quarters full (192 bytes)** it stops the host: RTS off under RTS/CTS, or DC3 under XON/XOFF.
- **At a quarter full (64 bytes)** it starts the host again: RTS on, or DC1.
- **Under RTS/CTS** it sends only while CTS is on. **Under XON/XOFF** a DC3 from the host stops it sending until a DC1, and neither reaches the screen.
- **With no flow control,** bytes beyond the ring are lost, and counted.
- **Replies to the host** go whole or not at all, through a 64-byte transmit queue.

RTS/CTS let the terminal survive floods at 115,200 baud that it can't display at the line's rate: it took 100,020 characters at 7,985 a second with nothing lost [measured: rev 2, 2026-12-15].

## The polling budget

At 115,200 baud a character takes 86.8 µs, so the 16-byte FIFO fills in 1.39 ms; the terminal holds itself to reading the UART at least every 1 ms [decided: design]. On rev 2 every UART access is a cycle on the bus the VDP also uses, which the MCU drives in software, so all bus traffic stays in the main loop and the UART is polled, never interrupt-driven [decided: design].

The firmware logs the longest gap between UART reads every 10 seconds. Costs that were harmless alone broke the 1 ms budget three times, and came close once [measured: rev 2, 2026-12-15; measured: rev 2, 2026-12-16]:

| What | Gap | Cause | Fix |
|---|---|---|---|
| A statistics log line | 1,972 µs | about 2 ms of software division to build it | build it in pieces with a read after each number: 708 µs, then 570 µs with a read every 16 parsed bytes |
| Line feeds during `seq` | 1,120 µs | marking 24 rows changed with `1ul << r` (about 100 µs), with a read only every 16 bytes | walk a bit; read once 400 µs have passed: 565–600 µs |
| The status line's rebuild (close, not over) | 866–872 µs; 953 µs during a flood | 0.3 ms of formatting straight into its 0.54 ms row copy | one read between them: 535–567 µs |
| Leaving Set-Up | 1.09 ms | applying the settings, then formatting a log line (about 0.3 ms of software division), with no read | reads between the steps and between pieces |

The first one lost bytes: every 10 seconds one or two overruns put the flood's rows 4 characters out of step [measured: rev 2, 2026-12-15]. The others were caught by the logged gap before they lost anything [measured: rev 2, 2026-12-16].

The lesson that generalises: measure the gap, not the parts. A 0.54 ms row copy and 0.3 ms of formatting were each safe; back to back they took 870 µs, 953 µs during a flood, and the same formatting after the settings were applied took 1.09 ms. A UART read between the two costs is the fix each time [measured: rev 2, 2026-12-16]. The same rule covers slow writes: the terminal polls the UART while each 4 ms EEPROM page write runs [decided: design].

## With interrupts on a real CPU (inference)

Rev 2 polled because its bus was shared and driven in software. A CPU with its own bus can serve the UART by interrupt, and then [inference]:
- **The deadline becomes latency.** The FIFO still fills in 1.39 ms at 115,200 baud; the interrupt's worst latency plus the handler's time must stay under the time from the trigger level to a full FIFO. At a trigger of 14 that is 2 characters, 174 µs; at 8 it is 8 characters, 694 µs.
- **The handler must own the bus while it runs.** The VDP's two-byte sequences (an address, a register write) mustn't be split by a handler that also touches the VDP; a handler that touches only the UART is safe.
- **RTS still needs software.** The TL16C550A has no automatic flow control, so the handler drops RTS at the ring's high-water mark [TI-UART p. 20].
- **A later 16C550 variant** with automatic RTS/CTS would take that job from software; check its datasheet, as the TL16C550A's says nothing of it.
