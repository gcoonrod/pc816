# The terminal: setup, the status line and the self-test

How rev 2's terminal keeps settings in the MCU's EEPROM, shows a status line, draws a Set-Up screen without disturbing the host's, reads a battery-backed clock, tests itself at power-up, reports a failure when the screen can't, and recovers from bad settings; and what an Apple II host taught.
A PC-like machine needs the same pieces: settings in nonvolatile memory, a setup screen, a power-on self-test with codes for when the screen is dead, and a way back to the defaults.

## Rules

- **SET-1.** Store settings as a versioned record, field by field, with a CRC for each part. ([Profiles](#profiles))
- **SET-2.** Nothing slow may stop the UART being read: EEPROM writes and clock reads poll it as they go. ([Saving](#saving))
- **SET-3.** Give every failure a report that needs no screen. ([Reporting a failure](#reporting-a-failure))

## Profiles

Three profiles, each a complete set of settings, with one chosen for power-up [decided: owner]:

| Profile | For | Rate and framing | Flow control | Received data | Colours |
|---|---|---|---|---|---|
| MAC | Linux and macOS | 115,200, 8N1 | RTS/CTS | UTF-8 | white on dark blue |
| SBC | the owner's 6502 boards | 19,200, 8N1 | none | 7-bit | white on dark blue |
| A2 | an Apple II's serial card | 9600, 8N1 | none | 7-bit | light green on black |

A2 also sends a line feed after each CR, starts with Caps Lock on, and makes Backspace send BS [decided: owner].

They are stored in the ATmega4809's 256-byte EEPROM, 4 pages of 64 bytes [MCHP-4809 p. 38]. The record is written field by field, never as the struct's bytes, so the firmware's struct can change while the layout stays put [decided: design]:

| Offset | Bytes | What |
|---|---|---|
| 0 | 2 | "TS", so a blank (0xFF) or foreign EEPROM is never read as settings |
| 2 | 1 | the layout version |
| 3 | 1 | the power-up profile |
| 4 | 2 | a CRC-16 of bytes 0–3 |
| 6 | 3 × 32 | each profile: 30 bytes of settings, then its CRC-16 |

A profile whose CRC fails takes its built-in values alone; a bad header or another layout version gives the built-in values for all three [decided: design]. The CRC is CRC-16/CCITT (polynomial 0x1021, initial 0xFFFF), tested on the host against known vectors [decided: design].

## Saving

A save compares the new record with the EEPROM, loads only the changed bytes into a page buffer, starts that page's write, and reads the UART until the write finishes, then does the next page [decided: design]. The library routine that busy-waits about 4 ms a page was rejected: at 115,200 baud the UART's FIFO fills in 1.39 ms [decided: design]. The profiles are written before the header, so a power cut mid-save leaves at worst one profile failing its CRC [decided: design].

The EEPROM write needs the configuration-change unlock first, and the CPU keeps running during it [MCHP-4809 p. 73]. Rev 2's EESAVE fuse bit is set, so a chip erase keeps the EEPROM [MCHP-4809 p. 56]: the saved profiles survived three reflashes, and an unsaved change was gone after a power cycle [measured: rev 2, 2026-12-16].

## The status line

The status line is a setting: off, at the top or at the bottom. It shows, in reverse video, the profile's name, the port's settings, indicators, and the time [decided: design]:

```
 MAC 115200 8N1 RTS HOLD XOFF KBD? 12:04
```

- **HOLD:** the screen is held. **XOFF:** the host has stopped the terminal sending. **KBD?:** no keyboard has answered by 3 s after power-up.
- **The cost:** text mode has exactly 24 rows, so with the line on the host's screen is 40 × 23 [TI-DM p. 2-16]. Turning it on or off clears the host's screen, because the host's idea of the size is wrong until it asks again [decided: design].
- **Building it** divides numbers in software, about 0.3 ms, which once sat straight before its 0.54 ms row copy and stretched the UART gap to 870 µs; one UART read between them fixed it (see [../uart/programming.md](../uart/programming.md#the-polling-budget)) [measured: rev 2, 2026-12-16].

## Set-Up drawn as views

The frame copy asks, for each of the VDP's 24 rows, for 40 bytes from one of: Set-Up while it is up, the self-test's message, the status line, or the host's screen at an offset of 0 or 1 [decided: design]. Set-Up and the status line never write into the host's cells, so leaving Set-Up needs no saved copy, and the host can't overwrite the status line [decided: design]. Saving the 960 cells and drawing over them was rejected: it costs 960 bytes of RAM and mixes Set-Up into the host's changed-row tracking [decided: design].

While Set-Up is up, data from the host waits under flow control, and nothing reaches the host [measured: rev 2, 2026-12-16]. Leaving puts the host's screen and cursor back as they were [decided: design].

## The clock

The time comes from an MCP7940N battery-backed clock, read over bit-banged I²C at about 100 kHz [decided: design]. A read of all seven time and date bytes takes over a millisecond, so the read calls a hook between bytes that reads the UART; without the hook the board model's flood test saw a 1.6 ms gap [decided: design]. The terminal reads it at power-up and then about once a minute, half a second after the minute changes, so the status line's minute changes within 2 s of the true one [decided: design].

Setting it in Set-Up first failed: the editor opened holding the current time and only added to its end, so every digit typed was dropped. The model's test had set the clock with the clock stopped, so its editor had opened empty. The clock is now typed over, and a model test with the clock running failed on the old code [measured: rev 2, 2026-12-16].

## The self-test

At power-up, with the display blanked and RTS off so the host waits, the terminal checks [decided: design]:

| Check | How |
|---|---|
| VRAM | one pattern through all 16 KB (see [../vdp/testing.md](../vdp/testing.md#the-power-up-check)) |
| UART | 16 bytes through its internal loop at 115,200 baud; nothing reaches the port |
| Clock | it answers, and its oscillator runs |
| Profiles | the record's CRCs |

On rev 2 it took 0.40 s, and the screen was up 0.47 s after that [measured: rev 2, 2026-12-16]. The result shows on the bottom row in reverse video, for 3 s after a pass or until a key after a failure [decided: design].

## Reporting a failure

A failed VRAM or UART may leave no screen to report on, so the FAULT LED blinks a code: 300 ms on and 300 ms off for each count, then 1.5 s dark, repeating until a key is pressed [decided: design]:

| Blinks | Meaning |
|---|---|
| 2 | VRAM failed |
| 3 | the UART failed its loop |

No code is a single blink, so a code can't be mistaken for one slow flash; fast flashing (no crystal) and a steady light (brown-out) keep priority, because they mean the board itself is suspect [decided: design]. A missing clock or a damaged profile gives only the message and the log, because neither stops the terminal working [decided: design]. The case is translucent resin, so every LED shows through it [decided: owner].

## Recovery at power-up

For 3 s after the keyboard's self-test byte (AA), a Print Screen press makes the terminal use the built-in profiles and open Set-Up saying so; nothing is written until the user saves [decided: design]. The window starts at the AA, not at power-up, because the keyboard's own self-test may take 2.5 s [IBM-KBD p. 20]. On the board it worked with the key held at power-on and with a press 0.64 s after the AA [measured: rev 2, 2026-12-16].

## What an Apple II host taught

An emulated Apple IIe with its serial card in slot 2, at 9600 8N1 [measured: rev 2, 2026-12-16]:
- **A blank row after every command** is a second CR the Apple sends: the Monitor echoes Return as a CR, and Applesoft prints another before every prompt. The terminal was left unchanged: it is right to move down for each, because it can't tell that CR from a blank line a program prints on purpose.
- **Ctrl-C typed on the terminal doesn't stop a program:** Applesoft checks the Apple's own keyboard for it, never the serial card.
- **In slot 3 the first line's echo was lost,** because on a IIe slot 3 shares its address space with the built-in 80-column firmware. Slot 2 worked from the start.
- **The cable carried no DCD,** so the emulator's "force DCD" option had to be on.
- **7-bit decoding** turned the Apple's high-bit characters into ASCII, and the card's own "auto LF after CR" had to be off because the profile adds the LF.
