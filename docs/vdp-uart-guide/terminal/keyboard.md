# The terminal: the keyboard

How rev 2 reads a PS/2 keyboard: the line protocol, a pin interrupt that only collects bits, sending commands, the reply glitch that broke Set LEDs and its four fixes, a gate for keyboards that repeat too soon, and the scan codes.
A 286-era PC reads the same keyboard, so all of this carries over; the IBM references are bundled.

## Rules

- **KBD-1.** The keyboard interrupt only collects bits; check frames in the main loop. ([The receiver](#the-receiver))
- **KBD-2.** After sending a command, wait for the keyboard to release the data line before listening. ([The reply glitch](#the-reply-glitch))
- **KBD-3.** Drop a repeat that comes sooner than 400 ms after its key's press, or of a key other than the last pressed. ([Repeats](#repeats))

## The line protocol

Two open-collector lines, clock and data, both pulled high; an input is low at 0.8 V or less and high at 2.0 V or more [IBM-CTL p. 16]. The keyboard drives the clock in both directions [IBM-CTL p. 14]:
- **A frame is 11 bits:** a start bit (0), eight data bits least significant first, odd parity, and a stop bit (1) [IBM-CTL p. 13].
- **From the keyboard:** the clock is low for 30–50 µs and high for 30–50 µs; data changes 5–25 µs before the clock falls, so it is valid at the falling edge [IBM-CTL p. 14].
- **To the keyboard:** the system holds the clock low for more than 60 µs, pulls data low, and releases the clock; the keyboard looks at the clock at least every 10 ms, so it may take that long to start clocking [IBM-KBD p. 39]. The system puts each bit on data while the clock is low, and after the stop bit the keyboard pulls data low for one clock as its acknowledgement [IBM-CTL pp. 14–15].
- **Inhibit:** while the system holds the clock low, the keyboard keeps its data until the clock is released [IBM-KBD p. 38].

## The receiver

Rev 2 reads the keyboard on the clock pin's falling-edge interrupt [decided: design]:
- **The handler only collects bits.** It shifts the data pin into an 11-bit frame and queues each complete raw frame in a 16-byte queue; it never touches the shared bus, and takes a few microseconds.
- **The main loop checks each frame:** start, parity and stop. A bad frame is logged and dropped: a lost key is better than a wrong one.
- **A stalled part-frame is dropped** after 2 ms, or one stray edge would put every later frame a bit out of step.
- **The handler has at least 35 µs** to read a bit, because data stays valid from the falling edge until 5–25 µs before the next one [IBM-CTL p. 14].

Polling instead was rejected: holding the clock low except in short windows costs main-loop time every window, and a key that starts as a window closes is aborted and sent again [decided: design].

## Sending commands

Commands are sent with the pin interrupt off, and the send polls the UART while it waits for the keyboard to start clocking and after each bit, so a command can't overrun the UART's FIFO [decided: design]. Commands don't wait for their replies: the acknowledgement (FA) comes back through the queue, and a small state machine sends a command's second byte [decided: design].

The commands and replies the terminal uses [IBM-KBD p. 21; IBM-KBD p. 22; IBM-KBD p. 24; IBM-KBD p. 26]:

| Code | Meaning |
|---|---|
| FF | Reset: acknowledged, then a self-test |
| ED, then a byte | Set the LEDs: bit 2 Caps Lock, bit 1 Num Lock, bit 0 Scroll Lock |
| FA | acknowledge |
| AA | self-test passed |
| FC | self-test failed |
| FE | resend |

The keyboard answers a command within 20 ms, except the self-test [IBM-KBD p. 21]. The self-test ends 450 ms to 2.5 s after power-on [IBM-KBD p. 20], so the terminal shows "no keyboard" only if nothing has answered 3 s after power-up, and sends a keyboard that is plugged in later its LEDs when its AA arrives [decided: design].

## The reply glitch

On the board, the first Set LEDs failed every time: its FA arrived as the frame 0x07E8, FA shifted by one 0 bit [measured: rev 2, 2026-12-15]. The interrupt was armed as soon as the command's 11th clock rose, while the keyboard was still holding data low for its acknowledgement bit [IBM-CTL p. 15]. The clock pin on the ATmega4809 detects edges fully asynchronously, so a glitch shorter than one system clock cycle still triggers it [MCHP-4809 p. 19; MCHP-4809 p. 144], and it caught an edge in that window.

Four changes fixed it, each with a fault in the board model and a test [decided: design]:
1. The send waits for the keyboard to release the data line before arming the interrupt.
2. The handler starts a frame only at an edge that finds data low, its start bit.
3. The interrupt's sense is set with interrupts off, and its flag cleared afterwards, because a condition caught while the setting changes may be requested anyway or lost [MCHP-4809 p. 143].
4. A garbled or missing reply to Set LEDs sends both bytes again, up to three tries, as IBM says to [IBM-KBD p. 39].

Every Set LEDs on the board has gone through since [measured: rev 2, 2026-12-15].

## Repeats

IBM's keyboards repeat a held key's make code after 500 ms ±20%, then at 10.9 a second ±20%, and only the last key pressed repeats [IBM-KBD p. 19]. The owner's Perixx keyboard doesn't: holding Shift long enough to repeat, then pressing 9, gave 9's make code again 47 ms later with no release between, so a slowly typed `(` arrived as `((` [measured: rev 2, 2026-12-15].

The fix is a repeat gate in the core: a repeat sooner than 400 ms after its key's press, or of a key other than the last pressed, is dropped [decided: design]. The terminal never changes the keyboard's own delay [decided: design]. A model test replays the logged bytes at their logged times, and without the gate it gives `((` [decided: design]. Return, Caps Lock and the terminal's local keys never repeat, or a held Caps Lock would toggle with every repeat [decided: design].

## Scan codes

The terminal reads scan code set 2, the keyboard's default, and names keys by IBM's key numbers, so its decoder table can be checked line by line against IBM's figure [IBM-KBD p. 2; IBM-KBD pp. 31–33]:
- **A release** is F0 before the make code; an extended key has E0 before both.
- **The fake shifts:** the keyboard wraps the navigation keys, keypad / and Print Screen in E0 12 and E0 59 codes, which mean no change to Shift [IBM-KBD p. 32]. The decoder drops them, or a real Shift held across such a key would read as released [decided: design].
- **Print Screen** is E0 7C, or 84 with Alt; **Pause** sends E1 14 77 E1 F0 14 F0 77 on the make only, and E0 7E with Ctrl [IBM-KBD pp. 31–33].

## The key maps

The terminal turns key events into bytes through one of two maps, a setting [decided: design]:
- **xterm's,** the default for Unix hosts: F1–F4 send PF1–PF4, and the editing keys send `CSI 1 ~` to `CSI 6 ~`.
- **DEC's,** with the VT220's local keys on F1–F5 (Hold Screen, Print Screen, Set-Up, Break) and PF1–PF4 on the keypad's top row.

Ctrl with a letter sends 0x01–0x1A, Alt sends ESC and then the key, the arrows send `CSI A`–`D` (or `SS3` while cursor-key mode is set), and Caps Lock makes letters upper case and nothing else [decided: design]. The maps are in `reference/term_core`, with host tests [decided: design].
