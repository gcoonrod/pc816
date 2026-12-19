# Design: write the GAL equations, fix the I/O page, and combine the interrupts

**Status:** approved by the owner on 2026-12-18 [decided: owner, 2026-12-18]. The approval covers the eight GALs, the boot GAL replacing the 74HCT175, the interrupt status register, the I/O page's repeats, the RTC firmware rule, the fit of one ATF22V10C (D6), the budget's new margins, and the additions made while applying it: the flash write's start at T1's Q2 rise (D6), the system data bus's hand-offs with the flash held by L (D11), and the CF read's data counted from -IORD's fall (D10).

Source tags follow `docs/vdp-uart-guide/README.md`. Keys are in `parts/sources.md` and the guide's `sources.md`. "Arch D*n*" and "harden D*n*" mean decisions of the archived designs [define-system-architecture](../archive/2026-12-18-define-system-architecture/design.md) and [harden-clock-and-bus-timing](../archive/2026-12-18-harden-clock-and-bus-timing/design.md). "The budget" means `checks/timing-figures.toml`, run on 2026-12-18. T1, W1, W2… are an access's first cycle and its wait cycles. "The final rise" and "the final fall" are the last PHI2 rise and fall of an access.

## Context

See [proposal.md](proposal.md) for why. What shapes the approach:

**What the architecture fixed:**
- **Wait states** come from RDY, registered at each PHI2 rise. The strobe shapes are in arch D3's table:
  - UART, RTC and VDP strobes start at W1's PHI2 fall.
  - The CF's starts at W1's rise.
  - The flash write and the slot's /IOSEL start at T1's rise. This change moves the flash write's start to T1's Q2 rise (D6).
  - A write strobe ends at the final rise, and a read strobe at the final fall.
- **The I/O latch** (an SN74ACT573N) holds the I/O bus's address and selects from T1's rise to the first rise after the access. Its LE was /HOLD (arch D6; harden D7). This change moves it to the wait-state GAL's IOLE (D6).
- **The bank byte** is latched by an SN74ABT573A and valid at about 48 ns, the budget's `bank_q`. The CPU's A0–A15, VDA, VPA and RWB are valid at 30 ns [WDC-816 p. 27].
- **The VIAs** are selected without the bank. CS2B must be one GAL level from the address, CS1, RS0–RS3 and RWB pass through a 16V8 for its minimum delay, and all eight lines then cross the VIA select buffer (arch D12; harden D7).
- **The clock-term GAL** is done: it makes the D inputs of FF_B and FF_D from Q1, Q2, RDY and RWB (harden D1).

**The parts:**
- **An ATF22V10C** has 12 input pins and 10 I/O pins, 22 in all, and each output has 8 to 16 product terms [MC-22V10 p. 2].
- **An ATF16V8C** has 8 outputs of 8 product terms each [MC-16V8C p. 1]. In registered mode, pins 1 and 11 are the clock and the output enable [MC-16V8C p. 11].
- **Speed grades** (the -7 parts):

  | | tPD | tCO | tCF | tS |
  |---|---|---|---|---|
  | ATF22V10C-7 | 3–7.5 ns | 5.5 ns max, DIP | 2.5 ns | 3.5 ns |
  | ATF16V8C-7 | 3–7.5 ns | 2–5 ns | 3 ns | 5 ns |

  Sources: [MC-22V10 p. 5; MC-16V8C p. 5].
- **Power-up and input pins.** Both reset their registers low at power-up [MC-22V10 p. 7; MC-16V8C p. 6]. Both have weak pin keepers that a driver overcomes with about 40 µA [MC-22V10 p. 8; MC-16V8C p. 9].

**The pin budget, counted for this design:**

| Function, as the architecture placed it | Inputs it needs | Outputs | Fits a 22V10? |
|---|---|---|---|
| Memory decode, with the flash's A16–A18 mux | bank byte (8), A9–A15 (7), VDA, VPA, RWB, PHI2, the VIA range, image switches (3) | 10 | no: 33 pins |
| I/O decode | bank byte (8), A3–A15 (13), VDA | CS2B, 4 chip selects, 8 device selects | no |
| Wait-state GAL | PHI2, RWB, IORDY, /WAIT, 8 device selects | arch D3's 10, plus the I/O and slot data buffers' enables | no: 12 outputs |

**Where time is free.**
- **The decode path into the wait-state GAL** is the tightest: "Decode valid before the wait-state GAL's clock in T1" has 0.6 ns. No GAL level can be added between the bank byte and the wait-state GAL.
- **The address arrives 18 ns before the bank byte.** Two GAL levels on the address alone end at 30 + 2 × 7.5 = 45 ns, still before the bank byte. The budget's `dec_in_q`, `max(bank_q, cpu_t_ads + 2 * gal_tpd)`, already says so. Pre-decoding the address therefore costs no path any time.

**A latent bug.** The flash's /WE is the shared /IOWR (arch D7). The planned I/O chip selects came from the address and the bank, but the I/O decode couldn't hold the bank's eight inputs, as the table shows. Selects decoded without the bank would make a flash write to `$F9:DF20` write the UART too. D7 qualifies every I/O-bus select by a bank-0 access.

**The tools.**
- galette 0.3.0 is MIT-licensed, and is a library as well as the command `galette` [measured: owner's Mac, 2026-12-18].
- It writes 5,892-fuse files for the 22V10 and 2,194-fuse files for the 16V8, which minipro's `ATF22V10C(UES)` and `ATF16V8C` entries take (`docs/tools.md`).

## Goals / Non-Goals

**Goals:**
- **Every GAL's pinout is final** before the schematic change starts, and each GAL fits with its spare pins listed.
- **Every equation is checked on the host** against a model written from the specs, from the fuse map that will be programmed, not from the source.
- **No strobe, select, enable or RDY can glitch,** shown by analysis, not by luck on the bench.
- **No timing path gets worse than pending.** The budget still shows no failing and no unverified path.

**Non-Goals:**
- the schematic, the probe header's final pin list, and pull-up values beyond those the timing needs
- the reset circuit. The power-and-reset change supplies the clean reset edge that clocks the boot GAL (D1).
- the emulator's bus and rule checker. This change provides the GAL evaluator the bus will use, and two new rules for the checker (D3, D5).
- programming or testing real parts. The `board-bring-up` change programs them and checks them on the probe header against VCD files from the simulator (D8).

## Decisions

### D1. Eight GALs, each with one job

**Choice** [decided: design]:

| GAL | Part | Inputs | Outputs | Spare pins |
|---|---|---|---|---|
| Address | ATF22V10C-7PX | A5–A15, VDA, VPA | CS2B, R1, R0, DC2–DC0 | 3 |
| Memory | ATF22V10C-7PX | A16–A23 (latched), R1, R0, RWB, PHI2, L | /RAM0_OE, /RAM0_WE, /RAM1_OE, /RAM1_WE, /FLASH_CE, /FLASH_OE, /ROMSEL, BANK0, BOOTWIN | 0: L took the last (D11) |
| VIA | ATF16V8C-7PU | A0–A4, RWB | RS0–RS3, RWB_VIA, CS1 for VIA 1 and VIA 2 | 5 |
| Boot | ATF16V8C-7PU, registered | reset (clock), switches 1–3, BOOTWIN, A16–A18 (latched) | flash A16–A18; the latched switches S1–S3 | 3 |
| Wait-state | ATF22V10C-7PX | PHI2 (clock and input), Q2, RWB, IORDY, /WAIT, /FLASH_CE, /ROMSEL, BANK0, DC2–DC0 | RDY, K1, K0, /HOLD, L, IOLE, /IORD, /IOWR, /IOSEL, /SLOTBUF_OE | 1 |
| I/O select | ATF22V10C-7PX | latched DC2–DC0 and A0, /IORD, /IOWR, /HOLD, L | /UART_CS, /CF_CS0, /CF_CS1, /RTC_CS, AS, /RTC_DS, /RTC_RW, ~CSR, ~CSW, /IOBUF_OE | 4 |
| Interrupt | ATF22V10C-7PX | seven interrupt sources, latched DC2–DC0, /IORD, /HOLD | IRQ; D0–D7 onto the I/O bus | 1 |
| Clock-term | ATF16V8C-7PU | Q1, Q2, RDY, RWB | the D inputs of FF_B and FF_D | as harden D1 |

**Why each boundary:**
- **The address GAL** takes only the CPU's pins, so its outputs are ready at 37.5 ns. That is ahead of the bank byte, so the memory GAL's inputs are no later than today.
  - It makes CS2B in one level, as the VIA's setup needs (arch D12).
  - It folds A9–A15, VDA, VPA and the VIA range into a 2-bit region code. The memory GAL then needs 4 address inputs, not 11.
  - It folds the I/O page into a 3-bit device code, which both the wait-state GAL and the I/O latch take.
- **The memory GAL** is the only GAL that takes the bank byte. It passes BANK0 to the wait-state GAL, which keeps the 0.6 ns path at one GAL level after the bank byte, as now.
- **The boot GAL** absorbs the 74HCT175 and the mux.
  - Its registers latch switches 1–3 on reset's rising edge, so the boot-rom spec's "The switches are read only at reset" holds unchanged.
  - Its three combinational outputs drive the flash's A16–A18: the latched switches in the boot window, the bank's A16–A18 elsewhere.
  - The budget's flash read already allows two GAL levels for "decode, then the A16–A18 mux".
  - One GAL replaces two parts. The owner decided when the switches are latched, which is kept, and named the '175 as the part, which this changes. It needs the owner's agreement.
- **The wait-state GAL** keeps the sequencing: RDY, the count, /HOLD, the shared strobes, /IOSEL and the slot data buffer's enable. The VDP's and the RTC's strobes move to the I/O select GAL.
- **The I/O select GAL** sits after the I/O latch.
  - It decodes the latched device code into each device's chip select and strobes, all gated by /HOLD (D7).
  - /HOLD is registered only for bank-0 I/O accesses, so a select can be active only in one. That fixes the latent bug.
  - It also makes the I/O data buffer's enable.
- **The interrupt GAL** is a whole device on the I/O bus (D4). Folding even a bare IRQ combiner into the I/O select GAL would need one pin more than it has spare.

**Alternatives considered:**
- **The architecture's fallback for the wait-state GAL alone,** a 3-bit device code. It frees inputs, but not the outputs, and leaves the memory and I/O decodes unfitted.
- **A '138 and gates after the I/O latch** instead of the I/O select GAL. That needs a 74ACT138, a 74ACT32 for ~CSR and ~CSW, and a 74ACT02 for AS. Three parts for one, with nowhere to put the RTC's gating.
- **An ATF750C.** It has buried registers and per-register clocks, which would fit the wait-state logic in one part. But galette doesn't support it, and it is a step past "GAL/22V10 class".
- **A CPLD, an ATF1508AS-7JX84 taking five of the GALs.** The spike [research/2026-12-18-cpld-spike.md](../../../research/2026-12-18-cpld-spike.md) found that it saves about 6% of the area, makes the SRAM write setup and the VIA chip-select hold worse, needs a Windows fitter under Wine, and loses D8's fuse-level check. The owner keeps the eight GALs and the planning document's rule against CPLDs [decided: owner, 2026-12-18].
- **A sequencer 16V8 beside a strobe 22V10.** The 16V8's tS of 5 ns [MC-16V8C p. 5] turns the 0.6 ns path to −0.9 ns. Any split of the wait-state logic must keep a 22V10 on the decode (D6).

### D2. The codes between the GALs

**The region code** comes from the address GAL. MEM is VDA + VPA, and the VIA range is a data access (VDA) to `$xx:DF00–$xx:DF1F`, for every bank:

| R1 R0 | Meaning |
|---|---|
| 00 | no memory cycle: VDA and VPA both low, or a data access to the VIA range |
| 01 | MEM, offset `$0000–$DDFF` |
| 10 | MEM, offset `$DE00–$DFFF`, outside the VIA range |
| 11 | MEM, offset `$E000–$FFFF` |

**The device code** also comes from the address GAL, and is active only with VDA. It is address-only, without the bank:

| DC2–DC0 | Address | Device |
|---|---|---|
| 000 | anything else, including the VIA range and `$DFE0–$DFFF` | none |
| 001 | `$DF20–$DF3F` | UART |
| 010 | `$DF40–$DF5F` | VDP |
| 011 | `$DF60–$DF7F` | RTC |
| 100 | `$DF80–$DF9F` | CF, -CS0 |
| 101 | `$DFA0–$DFBF` | CF, -CS1 |
| 110 | `$DFC0–$DFDF` | interrupt status |
| 111 | `$DE00–$DEFF` | cartridge I/O |

**The memory GAL's terms**, with B = A16–A23 and BANK0 = (B = `$00`):

| Output | Active when |
|---|---|
| RAM 0 (banks `$00–$07`) | B < `$08` and R = 01; or B < `$08`, R ≠ 00 and not BANK0 |
| RAM 1 (banks `$08–$0F`) | `$08` ≤ B < `$10` and R ≠ 00 |
| /FLASH_CE | B ≥ `$F8` and R ≠ 00; or BANK0, R = 11 and RWB high |
| /ROMSEL | `$F0` ≤ B < `$F8` and R ≠ 00 |
| BOOTWIN | BANK0 and R = 11 |

- Each RAM's /OE adds RWB high. Its /WE adds RWB low and PHI2 high, as now (budget: "SRAM write: WE pulse width").
- /FLASH_OE is /FLASH_CE with RWB high.
- **A write to the boot window selects nothing.** That meets the boot-rom spec's "Writes to the boot window SHALL NOT reach the flash" with no help from the jumper.

**Alternative considered:** a 4-bit device code that also names the flash and the ROM window. The wait-state GAL would then need no /FLASH_CE or /ROMSEL, but the address GAL can't see the bank, so the memory GAL would have to make the code, and it has one spare pin.

### D3. The I/O page's layout

**Choice:** the `memory-map` spec's table [decided: design]. Each device has a 32-byte block, chosen by A5–A7, and repeats through it.

**Why:**
- **The decode uses three address bits.** The address GAL tells the devices apart from A5–A7 alone. Only the I/O select GAL looks below A5, at the latched A0, for the RTC's two ports.
- **The page has room.** The VIAs keep `$DF00–$DF1F` (arch D12). The six other devices take 192 of the remaining 224 bytes, and `$DFE0–$DFFF` stays free for a later device.
- **The register positions are the usual ones.**
  - The VDP's MODE is A0, so the data port is even and the control port odd, as on rev 2.
  - The RTC is an index port and a data port, as the AT's ports 70h and 71h.
  - The CF's control block uses -CS1 with A2–A0 = 110 [CF-20 p. 63].
- **Firmware uses only the table's addresses,** so a later board may decode the repeats. The emulator's rule checker reports any access to a repeat. That is a new rule for its list (arch D16).

**Alternatives considered:**
- **A packed layout** in `$DF20–$DF3F`, decoded by A0–A4. That needs five more address inputs in the address GAL, which has three spare pins.
- **Decoding every address exactly.** It would cost a GAL's worth of pins, to protect against firmware the rule checker already catches.

### D4. Interrupts

**The interrupt GAL** [decided: design]:
- **Inputs:** the seven sources, the latched device code, /IORD and /HOLD.
- **IRQ** is high while any source is at its active level (`interrupts` spec).
- **D0–D7** drive the I/O bus only while /HOLD is low, the latched code is 110 and /IORD is low. D0–D6 are the sources, normalized so that 1 means requesting, and D7 is their OR.
  - The read takes 2 wait states, like the UART's, so the wait-state GAL needs no new class.
  - Its outputs are TTL-level, and drive the I/O '245's TTL-level B side (D10).

**The sources and their pulls** [decided: design]:

| Source | Output | Active | Pull on the board |
|---|---|---|---|
| VIA 1, VIA 2 IRQB | push-pull [WDC-VIA p. 25] | low | none |
| UART INTRPT | push-pull [TI-UART p. 4] | high | none |
| VDP ~INT | driven, VOH ≥ 2.4 V [TI-9118 p. 4-1; TI-DM p. 2-11] | low | 4.7 kΩ up, as on rev 2, for when the VDP is in reset |
| RTC IRQ | open drain [MX-RTC p. 10] | low | 4.7 kΩ up |
| CF INTRQ | three-state, type OZ1 [CF-20 pp. 25, 28, 32] | high | 10 kΩ down |
| slot /IRQ | open drain (`expansion-slot` spec) | low | 4.7 kΩ up |

Every pull is well under the 125 kΩ at which a pin keeper's 40 µA would hold a 5 V input [MC-22V10 p. 8].

**IRQB and NMIB pass through a CD74HCT14E** [decided: design]:
- **IRQ.** The interrupt GAL's IRQ takes one inverter of the '14 to the CPU's IRQB.
- **/NMI.** The shared line takes two inverters in series to NMIB. The keyboard controller's and the cartridge's open-drain outputs share that line, with a 3.3 kΩ pull-up.
- **Levels and edges:**
  - The '14's inputs switch below 1.9 V with at least 0.4 V of hysteresis [TI-HCT14 p. 5], so the GAL's 2.4 V high passes.
  - Its CMOS output meets the CPU's 0.8 × VDD [WDC-816 p. 25].
  - The pull-up's slow rise after an NMI pulse crosses the threshold once. NMIB is edge-triggered [WDC-816 p. 14], so a chattering edge would take two NMIs.
- **The '14's other three inverters** are left for the power-and-reset change: RESB, and a clean edge for the boot GAL's clock.
- **The part.** The CD74HCT14E is active [TI-HCT14 p. 15].

**Why a status register:**
- **The VDP.** A handler that must ask the VDP whether it interrupted reads its status register. That clears the frame flag and the VDP's address latch, which the `system-bus` spec's "VDP sequences are not split" forbids while main code is mid-sequence. With the register, the handler touches the VDP only when its bit is set.
- **Speed.** One I/O read, 375 ns, finds every pending source, instead of a poll of up to seven devices, several with side effects.
- **The bench.** It shows each source, as rev 2's probe header did [guide: bus/6502-bus.md].
- **Cost.** A combiner alone still needs its own part, a 16V8 (D1). The status register makes it a 22V10.

**Alternatives considered:**
- **Wire-OR.** The W65C22S's IRQB drives high, and WDC says to combine it through a gate or a diode [WDC-VIA p. 25].
- **Diodes into a pull-up.** That gives a slow RC edge into a 0.8 × VDD input, which the checklist rules out.
- **A priority-encoded vector.** Firmware can look the status byte up in a 256-byte table instead. Not needed.
- **NMIB through a spare channel of the clock and RDY buffer.** Its ACT inputs need edges faster than 8 ns/V [TI-ACT245 p. 5], which a pull-up's rise isn't.

### D5. The RTC's strobes

**The datasheet's rules** [MX-RTC p. 8]:
- AS latches the index on its falling edge, whether CS is asserted or not.
- "An address strobe must immediately precede each write or read access."
- "If a write or read is performed with CS deasserted, another address strobe must be performed prior to a read or write access with CS asserted."

With the shared /IORD and /IOWR on DS and R/W, every UART, CF or flash access between an index write and the data access would therefore lose the index.

**Choice** [decided: design]:
- The I/O select GAL makes the RTC's AS, DS and R/W:
  - **AS** for writes to `$DF60`
  - **DS** for reads of `$DF61`
  - **R/W** for writes of `$DF61`
- **CS** is low for both ports, as arch D11's table has it.
- **The RTC sees nothing of any other access.** Firmware writes the index before every data access, with interrupts disabled across the pair, as the AT's BIOS does.
- **The rule checker** reports a data access that no index write precedes. That is a new rule for its list (arch D16).

### D6. The wait-state GAL

**Wait counts and strobes, by class:**

| Class | Selected by | Waits | Strobe | Starts | A write ends | A read ends |
|---|---|---|---|---|---|---|
| flash | /FLASH_CE | 1 | /IOWR, writes only | T1's Q2 rise | final rise | — |
| ROM window | /ROMSEL | 1, extended by /WAIT | none | — | — | — |
| UART, RTC, interrupt status | DC = 001, 011, 110 | 2 | /IORD, /IOWR | W1's fall | final rise | final fall |
| VDP | DC = 010 | 3 | /IORD, /IOWR | W1's fall | final rise | final fall |
| CF | DC = 100, 101 | 4, extended by IORDY | /IORD, /IOWR | W1's rise | final rise | final fall |
| cartridge I/O | DC = 111 | 2, extended by /WAIT | /IOSEL | T1's rise | final rise | final fall |

- **I/O classes need BANK0.** Without it, the access is RAM or nothing, with no waits.
- **/HOLD** is registered at each rise from "an I/O class is selected", as in arch D6.
- **/SLOTBUF_OE** covers the ROM window's whole access, and a cartridge I/O access from T1's rise to the final fall.

**The state** [decided: design]:
- **Registered at each PHI2 rise:** RDY, the count K1 K0, and /HOLD.
  - RDY low means a wait: the access isn't over. While RDY is low, K counts the access's cycles in a Gray code, 00, 01, 11 and 10 for T1, W1, W2 and W3, so that each step changes one bit.
  - RDY high means the final cycle of a waited access, or a cycle with no waits. The next state then depends only on the next access's class, so K's value there is unused. K returns to 00 when a waited access starts.
- **IORDY and /WAIT** are sampled only at the final rise, and only for their own classes. A low there holds K and RDY for another cycle. RDY's register is the synchronizer: it has the rest of the cycle, about 60 ns, to settle before the CPU samples it.
  - K never depends on IORDY or /WAIT. A sample taken while either changes can only leave RDY low for one more cycle, and K is the same either way.

**Glitch-free edges.** Each strobe is combinational, from the state, the class, RWB, PHI2 and Q2. A registered output changes at least tCF = 2.5 ns after the PHI2 edge that clocks it [MC-22V10 p. 5]. A PHI2 term can be as slow as 7.5 ns, though, so both may be seen changing together at each rise. The rules [decided: owner, 2026-12-18, for Q2, L and IOLE]:
- **Every term that turns on at a PHI2 fall also carries Q2,** FF_C's output, a quarter cycle behind PHI2 (harden D1). Q2 is low at every PHI2 rise and high at every fall, so no such term can turn on at a rise, whatever the order in which PHI2 and the state are seen there.
- **Edges on PHI2's fall** come straight from PHI2: W1's fall starts a strobe, and L ends reads at the final fall.
- **Edges on PHI2's rise** come from the state change: T1's rise and W1's rise start strobes, and the final rise ends a write.
- **The flash write starts at T1's Q2 rise,** not at T1's rise as in arch D3 [decided: owner, 2026-12-18]. Its start term carries Q2. After a VDP or RTC access, /HOLD rises at the flash write's T1 rise while the I/O latch still holds that device's code, and the I/O select GAL's ~CSW, AS and R/W each have /HOLD and /IOWR in one term. A /IOWR falling at the same edge could pulse a write to the VDP or the RTC; the simulator found it. A quarter cycle later, /HOLD is steady. /WE is then low for three quarters, 93.75 ns, against the 40 ns the flash needs [MC-FLASH p. 13], and its data setup is unchanged.
  - These take tCF + tPD after the rise, within the budget's `gal_tco` + `gal_tpd`.
  - D10 moves the budget's paths to that figure.
- **A strobe stays low across a rise inside the access** through a holding term that uses its own output's feedback and no class or count literal: a read holds until L rises, a write until RDY rises. When the count changes, no product term turns off before its successor is on.
- **A read must end at the final fall, not at the next cycle's rise.** The final cycle's PHI2-high phase and the next cycle's first instant after its rise share one registered state. **L** separates them.
  - L is a combinational latch: set at any PHI2 fall while RDY is high and Q2 is high, held while RDY is high, and held until Q2 rises. So L rises at the final fall of every access, never changes at a PHI2 rise, and falls at Q2's rise in T1 of the next waited access.
  - Read strobes, /IOSEL on reads, the slot data buffer and the I/O data buffer all end at L. Only the I/O data buffer's start waits for L to fall; /IOSEL and the slot data buffer start at T1's rise without it.
  - Because L doesn't change at the rise after an access, /HOLD rising there is the only change the I/O select GAL sees (D7).
- **IOLE, the I/O latch's enable,** replaces /HOLD on the latch's LE. It is high, and the latch transparent, while /HOLD is high, but it opens only at the Q2 rise after /HOLD rises, and closes one GAL delay after /HOLD falls. The latch's outputs therefore never change while the I/O select GAL sees /HOLD change (D7). The slot's address latch stays on /HOLD, because the next access's ROM-window read needs its address at that rise (`expansion-slot` spec).
- **Every equation passes the three-valued check (D8)** before it is accepted.
- **Two accesses that hold /HOLD never come in consecutive cycles.** The system-bus spec's firmware rules leave no way to make them: 8-bit I/O only, no read-modify-write on I/O, no block moves on I/O. Two such accesses would keep the I/O latch closed between them, as in arch D6. The equations rely on it in one more place: an access to the UART, RTC, interrupt status register or cartridge I/O can end with K0 = 1, and a CF access straight after one would see its start term's /RDY rise as K0 falls. The simulation covers every other pair of accesses (D8).

**The fit: one ATF22V10C** [decided: design, 2026-12-18]. Task 4.4's equations fit one GAL, so the split below wasn't needed. Product terms used, of each macrocell's limit [MC-22V10 p. 2]:

| Pin | Output | Terms | Limit |
|---|---|---|---|
| 14 | IOLE | 2 | 8 |
| 15 | RDY, registered | 9 | 10 |
| 16 | /IOWR | 6 | 12 |
| 17 | /IORD | 5 | 14 |
| 18 | /IOSEL | 3 | 16 |
| 19 | /SLOTBUF_OE | 3 | 16 |
| 20 | L | 3 | 14 |
| 21 | /HOLD, registered | 2 | 12 |
| 22 | K1, registered | 3 | 10 |
| 23 | K0, registered | 2 | 8 |

Pin 13 is the one spare input. RDY is the tightest: a tenth term would still fit, and pins 17 to 20 have room if it ever needs more. The simulation's checks and the three-valued check pass on every pair of accesses (D8).

**The split, had it not fit.** The logic would have gone into:
- a sequencer 22V10 with RDY, K, /HOLD, L and IOLE
- a strobe 22V10 with /IORD, /IOWR, /IOSEL and /SLOTBUF_OE

That split would have gone to the owner, with its effect on the budget. A 16V8 can't be the sequencer (D1).

**Alternatives considered:**
- **Clocking the GAL at 32 MHz,** so every edge is registered at a quarter cycle. Registered edges can't glitch, but a read must then end a quarter cycle after the CPU's PHI2 fall, which leaves the CF's address hold 0.75 ns. It also loads the clock net.
- **Ending writes straight from PHI2's rise.** That needs a second latch like L, for one edge's 5 ns. The margins in D10 don't need it.
- **L set by PHI2 falling in a final-cycle state, held until K leaves it,** as first designed. Its set term, /PHI2 with the final state, has one literal falling and one rising at the final rise, so the three-valued check fails it there, and a glitch would split a read strobe into two accesses. It also cleared L at the rise where /HOLD rises, which races in the I/O select GAL.
- **The I/O latch on /HOLD,** as in arch D6. Its outputs change just after /HOLD rises, and can reach the I/O select GAL before /HOLD does, so a plain chip select can pulse with no strobe, for example in a UART read followed by a RAM read at `$05:DF60`.

### D7. The I/O select GAL, and the CF's buffered inputs

**Its terms** [decided: design]. HOLD means /HOLD low, and LDC and LA0 are the latched code and A0:

| Output | Active when |
|---|---|
| /UART_CS | HOLD and LDC = 001 |
| /RTC_CS | HOLD and LDC = 011 |
| AS (active high) | HOLD, LDC = 011, LA0 = 0 and /IOWR low |
| /RTC_DS | HOLD, LDC = 011, LA0 = 1 and /IORD low |
| /RTC_RW | HOLD, LDC = 011, LA0 = 1 and /IOWR low |
| ~CSR, ~CSW | HOLD, LDC = 010, and /IORD or /IOWR low |
| /CF_CS0, /CF_CS1 | HOLD and LDC = 100 or 101 |
| /IOBUF_OE | HOLD, LDC from 001 to 110, and not L |

**Why no output can glitch:**
- LDC, LA0 and HOLD are steady whenever /IORD or /IOWR is low, because the latch is closed then.
- Each strobe is one product term in which only the strobe input changes.
- The chip selects change only when HOLD does. The latch opens only at the Q2 rise after /HOLD rises (IOLE, D6), so LDC and LA0 never change while the GAL sees HOLD change [decided: owner, 2026-12-18].
- L never changes at a PHI2 rise (D6), so /HOLD rising is the only change at the end of an access, and /IOBUF_OE, already off since L rose, stays off.

**When the selects are valid:**
- **They start** at the first rise plus `gal_tco` + `gal_tpd`, about 75 ns. That is later than today's 68 ns, but the UART's strobe starts at 125 ns and the CF's at 187.5 ns (D10).
- **They end** when /HOLD rises, at the first rise after the access, as the latch's outputs did (arch D6). The latch's outputs, A0–A3 on the I/O bus, then hold a quarter cycle longer.

**The CF's inputs** [decided: design]:
- In True IDE mode, -CS0, -CS1, -IORD and -IOWR are type 3 Schmitt inputs, and A0–A2 are type 1 [CF-20 pp. 24–25]. Type 3 has a typical upper threshold of 2.8 V and no guaranteed one [CF-20 p. 32], above a GAL's guaranteed 2.4 V high (harden D7, L6).
- -CS0 and -CS1 therefore take two of the clock and RDY buffer's spare channels, as -IORD and -IOWR already do.
- A0–A2 come from the I/O latch at CMOS levels.

The buffer's channels are then:

| Channel | Carries |
|---|---|
| 1 | the 32 MHz clock to the '74s (harden D3) |
| 2 | RDY to the CPU (harden D7, L2) |
| 3 | the slot's PHI2 |
| 4, 5 | the CF's -IORD and -IOWR |
| 6, 7 | the CF's -CS0 and -CS1 |
| 8 | spare |

**Pulls:** IORDY is an open-drain output, type ON1 [CF-20 p. 25], so it takes a 1 kΩ pull-up, as the slot's /WAIT does. D10 adds its rise to the budget.

### D8. The host model: `emu/gal`

**Choice:** a library crate in the emulator's workspace [decided: owner, 2026-12-18]. Its parts [decided: design]:
- **`jedec`.** It reads a JEDEC file, checks its fuse checksum and the transmission checksum, and rejects a fuse count that isn't the device's: 5,892 or 2,194.
- **`device`.** It holds the fuse maps for the 22V10 and the 16V8, the 16V8 in simple, complex and registered modes.
  - It finds each row's product term and inputs, each macrocell's mode, its output polarity and its feedback.
  - The 22V10 also has the AR and SP rows.
  - The layouts follow galette 0.3.0's `src/chips.rs` and `src/writer.rs` (MIT).
- **Evaluation.** A GAL is evaluated from its fuses, never from its source:
  - in two values, for exhaustive comparison
  - in three values (0, 1, X), for hazards
  - with combinational feedback iterated to a fixed point, and registers stepped on their clock
- **`model`.** One reference model per GAL, written from the specs and this design, not from the equations.
- **`sim`.** A cycle-level simulator, built on the same evaluator. It models:
  - the 32 MHz edges E0–E3, FF_A to FF_D, and the clock-term GAL
  - PHI2, and the bank latch
  - the address, memory, wait-state, I/O select and interrupt GALs, and the I/O latch
  - device stubs that drive IORDY and /WAIT
  - the data paths the checks need, as built [decided: design, 2026-12-18]:
    - **The CPU's D0–D7 at the bank latch.** The CPU drives them with the bank byte from just after a PHI2 fall that ends a cycle [WDC-816 p. 27]. On a write it drives its data from Q2's rise and holds it through waits [WDC-816 p. 51]. On a read the '245 drives them while its /OE is low, with the device's byte, which is unknown unless the run gives one. So a bank latch that opens while the '245 drives, or during a wait, takes something other than the bank.
    - **The I/O bus.** The CPU's write data, and a fixed byte from each device's stub while its select and read strobe are low: the UART, the VDP, the CF card (unknown while it holds IORDY low), the RTC and the interrupt GAL. Two drivers at once fail as contention.
    - **The system data bus's drivers,** by their enables: the RAMs, the flash, the I/O and slot data buffers on a read, and the CPU '245 on a write. None may turn on while PHI2 is low, and no two may be on at once (D11).
    - **The RTC stub** follows its datasheet [MX-RTC p. 8]. AS's fall latches the index whether or not /CS is low, a strobe with /CS high loses it, and R/W's rise with /CS low writes the register.

  Its input is a list of bus cycles: bank, address, VDA, VPA and RWB. Its checks are the `programmable-logic` spec's. It can write any run as a VCD file.
- **`hazard`.** At each simulated event, every input that may change within the event's window is set to X. The window is set by the datasheet's minimum and maximum delays: for example, PHI2 and the registered outputs at a rise.
  - Then the GAL is evaluated to a fixed point, and then to the settled values.
  - An output that passes through X between two equal values is a static hazard, and fails.
  - A register that samples an X input is a setup violation, and fails, except for IORDY and /WAIT, whose two outcomes are both simulated.

  This is Eichelberger's ternary simulation, applied to the fuse map.
- **What it exempts** [decided: owner, 2026-12-18]. Outputs decoded only from the CPU's address, bank, VDA, VPA and RWB aren't checked in the PHI2-low windows where those inputs change: the address GAL's outputs, the memory GAL's enables, BANK0 and BOOTWIN, the VIA GAL's outputs and the boot GAL's FA16–FA18. Any decoder's outputs can glitch while its address changes, and these devices act only while PHI2 is high or under a wait-state strobe. The memories' /OE and the RAMs' /WE carry PHI2 (D11), so they are checked at every event.

**How the fuse map is trusted:**
- `emu/gal/tests/fixtures/` holds small galette sources with known truth tables: AND, OR, XOR, registered toggles, output enables, AR and SP, and each 16V8 mode.
- The tests compile them with the pinned galette and compare the evaluator with the known table.
- They also compare the evaluator's view of each fuse row with galette's `.fus` listing.

**How the models are checked:**
- **Exhaustively** for the address, memory, VIA, I/O select and interrupt GALs. Their inputs number 13 at most, so at most 8,192 combinations each.
- **The boot GAL** over every switch setting and reset sequence.
- **The clock-term GAL** over its 16 input combinations.
- **The wait-state GAL** over every class, RWB, and IORDY and /WAIT pattern up to three extra waits, from every reachable state.
- **Every scenario** in the specs that a GAL decides has a test named after it. Each bus scenario's test also runs with the equation that decides it broken, in memory, and must then fail.

**Why the emulator benefits.** Its bus (arch D16) will decode and count waits by evaluating the committed JEDEC files with this crate, so a wrong equation shows up in the emulator first.

**Alternatives considered:**
- **Python in `checks/`.** The owner chose Rust.
- **Evaluating the galette sources** rather than the fuses. That checks the equations, but not what is programmed, and it would trust galette's compiler.
- **Using galette's library** to parse the sources. That is unneeded, since the JEDEC file is the input, and it would tie the check to the compiler it checks.

### D9. `logic/`: sources, JEDEC files and the pinout tables

**Layout** [decided: design]:
- `logic/<gal>.pld`: one galette source per GAL. Its header names the design decision it implements, and each pin carries a comment saying where it connects.
- `logic/<gal>.jed`: the committed JEDEC files. The `.fus`, `.pin` and `.chp` files are rebuilt, never committed.
- `logic/sim/`: VCD files of a read and a write of each I/O-bus device, the flash and the cartridge's I/O, from the simulator, as references for the bench. A test regenerates them and compares.
- `logic/build.sh`: runs the pinned galette on every source. With `--check`, it builds into a scratch directory and fails on any difference from the committed files, naming the GAL.
- `logic/README.md`:
  - each GAL's part, minipro entry and programming command
  - a pin table: pin, signal, direction, connects to, notes
  - the spare pins
  - the commands to build, check and test

  A test in `emu/gal` parses each `.pld`'s pin list and fails if a table differs.

**Programming:** the 22V10s use `ATF22V10C(UES)`, and the 16V8s `ATF16V8C`, whose 16V8 file also covers registered mode (`docs/tools.md`).

**Security fuses** stay unprogrammed. A programmed part can then be read back and compared with its JEDEC file.

### D10. Budget and level-audit changes

**The budget**, in `checks/timing-figures.toml` [decided: design]:

| Item | Today | After this change |
|---|---|---|
| `dec_in_q` | `max(bank_q, cpu_t_ads + 2 * gal_tpd)` | `max(bank_q, cpu_t_ads + gal_tpd)`: one address level. Its value is unchanged, because `bank_q` dominates. |
| `io_sel_q` | `bank_q + gal_tpd + act573_tpd` | `max(cpu_t_ads + gal_tpd + act573_tpd, rise + gal_tco) + gal_tpd`, through the I/O select GAL |
| CF selects | as the UART's | the UART's, plus `act245_tpd`, through the buffer (D7) |
| `iobuf_on` | `phi2_period + gal_tpd + act245_ten` | `rise + gal_tco + gal_tpd + act245_ten`: on from T1's rise |
| The VDP's and the RTC's strobe edges | one GAL level | two: the wait-state GAL, then the I/O select GAL |
| Write-strobe ends, and starts at a rise | `gal_tpd` | `gal_tcf + gal_tpd` (D6), with the new figure `gal_tcf` = 2.5 [MC-22V10 p. 5] |
| "I/O latch: selects set up before /HOLD closes it" | the bank-qualified selects | the device code and A0–A3: `cpu_t_ads + gal_tpd` |
| "RTC select set up before the strobe" | the latched CS | /RTC_CS before AS, DS or R/W, all from the I/O select GAL |
| New: "Interrupt status read: data at the CPU" | — | /IORD, the interrupt GAL's tEA, then the two '245s |
| New: "I/O buffer off before the next cycle drives the system bus" | — | the final fall + L + the I/O select GAL + `act245_tdis`, against the next cycle's first driver. As first written, against the SRAM's /OE without PHI2, it failed by 11.5 ns, which led to D11. |
| New: the other hand-offs | — | "Memory off before the next cycle drives the system bus" and "CPU '245 off after a write before the next cycle drives the system bus" (D11) |
| "SRAM read: OE to data at the CPU", and new: "Flash read: OE to data at the CPU" | from the decode | from `max(dec_in_q, rise)`: /OE waits for PHI2's rise (D11) |
| "CF read: data at the CPU" | data valid t5 before -IORD rises | data valid t2 − t5 after -IORD falls [CF-20 p. 41]. The card can't know when the host will end the strobe, and a card that can't meet it holds IORDY low [decided: owner, 2026-12-18]. Counted from the rise, the read end through L would give −3.5 ns. |
| New: "CF IORDY released and risen" | — | as the slot's /WAIT, with a 1 kΩ pull-up: three paths, for IORDY low by its first sample, the data at the CPU after its release, and its rise through the pull-up |

**Expected effect:**
- The 0.6 ns decode path is unchanged.
- The I/O latch setup grows by about 18 ns.
- The VDP's write data hold falls from 22 ns to about 14.5 ns, and the RTC index's hold from 42 to about 34.5 ns.
- The slot I/O write's data hold, 3.0 ns today, loses up to 2.5 ns to the write end's `gal_tcf`. Task 6.3 checks it. If it goes negative, /IOSEL's write end takes the second latch that D6 rejected, rather than the slot's promise changing.

The run must still show 0 failing and 0 unverified. `checks/README.md` records the new results: 82 paths, 0 failing, 0 unverified, 80 pending. The slot I/O write's data hold kept 0.5 ns, so /IOSEL keeps one latch.

**The level audit** (harden D7) gains these rows:

| # | Net | Driver | Receiver: VIH needed | Result |
|---|---|---|---|---|
| L16 | interrupt sources into the interrupt GAL | VIAs: CMOS; UART: 2.4 V [TI-UART p. 6]; VDP: 2.4 V [TI-9118 p. 4-1]; CF: VCC − 0.8 V [CF-20 p. 33]; pulled lines | GAL: 2.0 V [MC-22V10 p. 4] | pass |
| L17 | the interrupt GAL's D0–D7 onto the I/O bus | GAL: 2.4 V | I/O '245 B side: 2.0 V [TI-ACT245 p. 5] | pass |
| L18 | IRQ into the '14 | GAL: 2.4 V | HCT14: VT+ ≤ 1.9 V [TI-HCT14 p. 5] | pass, +0.5 V |
| L19 | the '14 into IRQB and NMIB | HCT14: VCC − 0.1 V at −20 µA [TI-HCT14 p. 5] | CPU: 0.8 × VDD [WDC-816 p. 25] | pass |
| L20 | the I/O select GAL into the UART, the RTC and the VDP | GAL: 2.4 V | 2.0 V, 2.2 V, 2.2 V (as L7–L9) | pass |
| L21 | the I/O select GAL's -CS0 and -CS1 into the clock and RDY buffer | GAL: 2.4 V | ACT245: 2.0 V, then CMOS into the CF's Schmitt inputs (as L6) | pass |
| L22 | the latched device code into the I/O select and interrupt GALs | ACT573: CMOS | GAL: 2.0 V | pass |
| L23 | the boot GAL into the flash's A16–A18 | GAL: 2.4 V | flash: 2.0 V [MC-FLASH p. 12] | pass |
| L24 | IOLE into the I/O latch's LE (D6) | GAL: 2.4 V | ACT573: 2.0 V [TI-ACT573 p. 5] | pass |
| L25 | /SLOTBUF_OE into the slot data buffer's /OE | GAL: 2.4 V | as L15: the budget's SN74ACT245, 2.0 V [TI-ACT245 p. 5] | pass, given L15's TTL-input family |

The rows go into `logic/README.md`, and the schematic change carries them forward with the rest of the audit. L24 and L25 were added when the wait-state GAL's pinout was final (task 5.3). The UART's high is TTL-level, 2.4 V, not CMOS as first written in L16. It still passes.

### D11. The system data bus changes hands with a gap

**The problem.** D10's new path, "I/O buffer off before the next cycle drives the system bus", failed by 11.5 ns:
- After an I/O read, the I/O data buffer may drive the system data bus until 26 ns after PHI2 falls: L, the I/O select GAL, then the buffer's 11 ns turn-off [TI-ACT245 p. 6].
- The memory GAL's /OE terms had no clock. So the next cycle's flash could start driving 16 ns after the fall: the CPU's 10 ns address hold [WDC-816 p. 27], two GALs at their 3 ns minimum [MC-22V10 p. 5], and the flash's 0 ns turn-on [MC-FLASH p. 13].
- The same overlap, larger, was at every SRAM-to-flash hand-off: about 60 ns at worst, because the old memory turns off only when the late bank byte arrives. The budget had never checked a hand-off.
- No GAL interlock fixes it: the '245's turn-off is longer than any GAL path's minimum. Nor does a clock phase in PHI2's low half: the parts' delay spreads put Q2's fall as little as 14.3 ns after PHI2's at the CPU [TI-ACT74 p. 6; TI-AC244 p. 6].

**Choice** [decided: owner, 2026-12-18]:
- Every memory /OE term carries PHI2, so a memory drives the system data bus only while PHI2 is high. The terms keep their count.
- The flash's /OE repeats each term with /L in place of PHI2, so it stays on through its wait: 3 terms become 6, of pin 19's 16.
- The memory GAL takes L on pin 23, its last spare pin.

**Why L, not RDY.** The owner chose to hold the flash's /OE "by RDY", and L does that job. RDY rises at W1's rise, with PHI2, and the simulation, which treats a register's change and its clock edge as simultaneous (D8), finds that /FLASH_OE could glitch there. L falls a quarter into T1, when Q2 rises with RDY low, and rises one GAL level after the final fall, so it is steady at W1's rise. [decided: design]

**The result,** at 32 MHz:
- Every hand-off has a gap: "I/O buffer off before the next cycle drives the system bus" 34.0 ns, "Memory off before the next cycle drives the system bus" 20.0 ns, and "CPU '245 off after a write before the next cycle drives the system bus" 47.5 ns. The next driver starts no sooner than the next PHI2 rise.
- "SRAM read: OE to data at the CPU" falls from 18.7 ns to 3.5 ns. "Flash read: OE to data at the CPU" has 123.5 ns, because the flash's /OE stays on through its wait.
- The simulation checks the order at every edge: no driver turns on while PHI2 is low, and no two are on at once (D8). Two bus scenarios fail with the equations broken.
- The VIAs drive D0–D7 only while PHI2 is high, but give no maximum turn-off [WDC-VIA p. 43], so no path covers them.

**Alternatives considered:**
- **PHI2 on every /OE only.** No new pin. But the flash's data would then come 35 ns after the final PHI2 rise [MC-FLASH p. 13], whatever its wait count, and "Flash read" fails by 1.5 ns. The 55 ns grade's tOE is the same 35 ns.
- **Accepting the overlaps** as electrical stress, as "CPU '245 off before the CPU drives the bank byte" does. The CPU never latches wrong data. But the worst overlap, about 60 ns per RAM-to-ROM hand-off, is far longer than that path's.

## Risks / Trade-offs

- **[Eight GALs where the architecture planned five]** More sockets, board area and parts to program. → Each GAL has one job and is tested alone, and the 74HCT175 goes. Arch D4's board-area estimate is revisited in the schematic change.
- **[The wait-state GAL may not fit with glitch-free equations]** → D6's split, put to the owner with its budget. The schematic needs the answer, so task 4.5 settles it before the pin tables and the budget are final.
- **[The evaluator could misread a fuse map the same way galette writes it]** → fixture sources with known truth tables, the comparison with galette's `.fus` listing, and the bench: `board-bring-up` reads back each programmed part and compares its behaviour with the simulator's VCD files on the probe header.
- **[Firmware may come to rely on the I/O page's repeats]** → the rule checker (D3), and the spec's rule.
- **[The boot GAL is clocked by the reset line]** A slow or noisy edge could latch the switches twice. Latching the same switches twice is harmless, but noise while running could change the boot window. → The power-and-reset change must drive it from a Schmitt output, such as a spare '14 gate (D4).
- **[Slow open-drain edges into the interrupt GAL]** IRQ may chatter while the RTC's or the slot's line rises. → IRQB is level-sensitive, and a handler that finds the status register at `$00` returns. The pull-ups are sized for edges of about 100 ns.
- **[The I/O data buffer now turns on at T1's rise]** On a read it drives the system bus before the device does. → Nothing else drives the system bus during an I/O access: memory, the VIAs and the slot buffer are deselected. The data due at the final fall are unchanged.
- **[galette's support for the 22V10's AR and SP rows and the 16V8's registered mode]** → fixture tests for each, before any GAL uses them.
- **[The SRAM read's OE path keeps 3.5 ns]** Its /OE now waits for PHI2's rise (D11). → The address path, at 1.2 ns, was already the tighter one, and both grow when a slower can is fitted.
- **[The memory GAL has no spare pin]** → A later change that needs a memory input must take a pin from another GAL, or pre-decode in the address GAL.
- **[The CF's selects share a package with the 32 MHz clock]** → The CF's inputs are Schmitt triggers, and layout keeps channel 1 apart. The schematic change notes it.

## Migration Plan

There is no board yet:
- The schematic change takes its parts and pinouts from `logic/README.md`: eight GAL sockets, the CD74HCT14E, the I/O latch's new contents, and the clock and RDY buffer's channels (D7).
- The emulator change builds its bus on `emu/gal`.
- The power-and-reset change takes the '14's three spare gates, and must provide the boot GAL's clock edge.

## Open Questions

- **Whether the probe header carries DC2–DC0, BANK0, K1, K0 and L.** They help diagnose the GALs on the bench. The schematic change decides, along with the header's final pin count.
