# PC816 Planning Document

### Goal
I want to design, build, and program a personal computer that is roughly equivalent to an IBM PC/XT but based on the WDC 65C816 CPU and its peripherals. I would prefer to avoid wait-states, but if they seem necessary then I'm willing to put in the time to make them work correctly.

### Hardware Requirements
- All through hole parts
- PLDs are ok, CPLDs are not
- Video: TMS9118 with 16KB VRAM
- SerialIO: TL16C550
- HID: PS2 Keyboard and Mouse support
- Timekeeping: Parallel RTC with battery backup
- Memory Map: 64K System ROM, 512K RAM, Basic ROM, space for RAM expansion, MMIO
- 8MHz System Clock, with RDY wait-states for slow devices (decided in the define-system-architecture change)
- Storage: IDE (CF Card) in 8-bit True IDE mode on the buffered I/O bus (decided in the define-system-architecture change)
- Sound: PC Speaker (Beep)
- GPIO: 25 pin parallel port

### Software Requirements
- Custom DOS
- EhBASIC or OSI MS BASIC
- Function Test ROMs

### General Guidance
- Try not to re-invent the wheel. Use sides like the forumns at 6502.org to find known working examples
- We're not making a commercial product, just a single personal hobby level device
- KISS and YAGNI are your friends
- Fabrication will be at JLCPCB for the PCB, JLC3DP for any enclosure, and assembly will be done by hand by me.
- Respins of the PCB or enclosure are expensive, strive to get it right the first time.