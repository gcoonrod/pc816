# Proposal: write the GAL equations, fix the I/O page, and combine the interrupts

Source tags follow `docs/vdp-uart-guide/README.md`. Citation keys are defined in `parts/sources.md` and the guide's `sources.md`. "Arch D*n*" and "harden D*n*" mean decisions of the archived designs [define-system-architecture](../archive/2026-12-18-define-system-architecture/design.md) and [harden-clock-and-bus-timing](../archive/2026-12-18-harden-clock-and-bus-timing/design.md).

## Why

The schematic can't be drawn until every GAL has a pinout, and a GAL has no pinout until its equations fit. The architecture assumed five GALs. It also named the wait-state GAL's fit as a risk (arch D3, Risks). Counting pins for this proposal showed that the five don't fit:
- **The memory decode** needs about 23 inputs: the bank byte, A9–A15, VDA, VPA, RWB, PHI2, the VIA range and the image switches. A 22V10 has 22 pins in all.
- **The I/O decode** needs the bank byte, A3–A15 and VDA: 22 inputs before it has any outputs.
- **The wait-state GAL** needs at least 12 outputs once the I/O and slot data buffers' enables are counted. It has 10.
- **A latent bug.** The planned chip selects weren't qualified by the bank, but the flash's write strobe is the shared /IOWR. A flash write to `$F9:DF20` would therefore also write the UART.

The owner also chose to settle two things here, which were left to later changes [decided: owner, 2026-12-18]:
- the motherboard I/O page's layout, which the decode needs
- how the interrupt sources reach the CPU

## What Changes

- **The GAL set grows from five to eight**, each with one job (design D1):
  - **Address GAL (22V10).** Pre-decodes A5–A15, VDA and VPA into the VIAs' CS2B, a 2-bit memory-region code and a 3-bit I/O device code. Its outputs settle before the bank byte does, so they add no delay to any path.
  - **Memory GAL (22V10).** Takes the bank byte with the region code, and makes the SRAM and flash enables, /ROMSEL, a bank-0 flag and the boot-window flag.
  - **VIA GAL (16V8).** Unchanged in purpose: CS1 for each VIA, RS0–RS3 and RWB, each with the GAL's minimum delay.
  - **Boot GAL (16V8).** Latches image switches 1–3 when reset is released, and multiplexes the flash's A16–A18. It replaces the 74HCT175. The latching the owner decided is unchanged.
  - **Wait-state GAL (22V10).** RDY, the wait count, /HOLD, the shared /IORD and /IOWR, the slot's /IOSEL, and the slot data buffer's enable.
  - **I/O select GAL (22V10).** Sits after the I/O latch. It decodes the latched device code into each I/O-bus device's chip select and strobes, gated by /HOLD so that only bank-0 I/O accesses select a device. It also makes the I/O data buffer's enable.
  - **Interrupt GAL (22V10).** Combines seven interrupt sources into IRQ, and drives a read-only status register onto the I/O bus.
  - **Clock-term GAL (16V8).** Unchanged (harden D1).
- **The I/O latch** holds A0–A3 and the 3-bit device code, in place of four chip selects.
- **The I/O page's layout** is fixed. Each device gets a 32-byte block chosen by A5–A7, and repeats within its block (design D3).
- **Interrupts** (design D4):
  - IRQB is low while any of seven sources requests: VIA 1, VIA 2, the UART, the VDP, the RTC, the CF card and the cartridge.
  - A status register at `$00:DFC0` shows each source.
  - The keyboard controller's and the cartridge's open-drain /NMI share one line. That line, and IRQ, reach the CPU through a 74HCT14 Schmitt trigger at CMOS levels.
- **The RTC's strobes are gated per port** (design D5). Its AS, DS and R/W pulse only for its own accesses. The DS12885 forgets its latched index whenever it sees a data strobe with CS deasserted [MX-RTC p. 8], so shared strobes would break every index-then-data pair.
- **Host-side verification** in a Rust crate, `emu/gal/` (design D8):
  - It parses and evaluates galette's JEDEC files for the 22V10 and 16V8, in two-valued and three-valued logic.
  - Each GAL is compared with a reference model written from the specs: exhaustively for logic without registers, and cycle by cycle for the wait-state logic, with the clock flip-flops and latches simulated beside it.
  - Three-valued simulation finds every possible glitch.
  - Waveforms can be written as VCD files, to compare with the probe header on the bench.
  - The emulator's bus will later evaluate the same JEDEC files (arch D16).
- **`logic/`** holds the galette sources, the committed JEDEC files, a build script and `logic/README.md` with each GAL's pinout, part number and programmer entry, ready for the schematic.
- **The timing budget** is updated for the new structure. The structure adds a GAL level to the VDP's and the RTC's strobes, and changes the chip selects' and the I/O buffer's timing. Every path must still pass or stay pending as now.

**Out of scope:**
- the schematic, and the probe header's final pin list
- the reset supervisor, RESB and BE. They belong to the power-and-reset change, which gets the 74HCT14's three spare gates and supplies the clean reset edge that clocks the boot GAL.
- the emulator's bus and its rule checker, which belong to the emulator change. This change adds two rules to its list: no access to a repeat address in the I/O page (design D3), and no RTC data access without its index write (design D5).

## Capabilities

### New Capabilities

- `interrupts`: the interrupt sources and their polarities, how they combine onto IRQB, the interrupt status register, the shared /NMI line, and the levels at the CPU.
- `programmable-logic`: how the GALs are written, built, checked against their models, proved glitch-free and documented for the schematic.

### Modified Capabilities

- `memory-map`: "The motherboard I/O page" adds the interrupt status register to its devices, and drops "fixed by a later change". Two new requirements give the page's addresses, and each device's 32-byte block with its repeats and the reserved block.
- `system-bus`:
  - "Wait states per device" gains the interrupt status register.
  - "I/O-bus addresses and selects are held after each access" describes the latched device code.
  - "Access qualification" adds the bank: an I/O-bus device is selected and strobed only by a bank-0 access.
  - "The I/O bus is isolated from the bank byte and slow drivers" gives the buffer's exact window.
  - "The bank address outlasts every select" is narrowed to the selects decoded from the bank. The I/O latch already held its selects past the bank latch's opening (arch D6), so the old wording was never met.
  - A new requirement, "The RTC sees only its own accesses", with its firmware rule.

## Impact

- **Parts:**
  - three more ATF22V10C-7PX, one more ATF16V8C-7PU and one CD74HCT14E
  - the 74HCT175 goes
  - the CF's -CS0 and -CS1 take two spare channels of the clock and RDY buffer (design D7)
- **Pull resistors:** pull-ups on the VDP's ~INT, the RTC's IRQ, the slot's /IRQ, the /NMI line and the CF's IORDY. A pull-down on the CF's INTRQ (design D4, D7).
- **Code:** a new workspace member `emu/gal/`, the galette sources and JEDEC files in `logic/`, and `logic/README.md`.
- **Checks:** `checks/timing-figures.toml` and `checks/README.md` change.
- **Docs:** the logic-level audit gains the new nets (design D10). `docs/tools.md` records the new GALs' programmer entries.
- **Firmware rules:** the RTC's index-then-data pair, with interrupts disabled across it. Reading the interrupt status register instead of polling devices.
- **Board:** more GAL sockets than arch D4 planned. The schematic change takes the pinouts from `logic/README.md`.
