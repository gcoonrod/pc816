# Design: PC816 system architecture

**Status:** approved by the owner on 2026-12-18 [decided: owner]. Five figures and two timing paths await the `board-bring-up` change (D17).

Source tags follow `docs/vdp-uart-guide/README.md`, and keys such as `WDC-816` are defined in its `sources.md`. A figure that no datasheet or measurement backs yet is tagged `[inference]`, and the timing script (D17) fails while any path uses one. Those that only a board can give are measured in the `board-bring-up` change.

## Context

See [proposal.md](proposal.md) for why this change exists. This section gives only what shapes the approach.

- **Nothing exists yet.** There is no hardware, no firmware and no spec. The inputs are:
  - the owner's requirements: [PC816_Planning_Document.md](../../../../PC816_Planning_Document.md)
  - the guide's hard rules: [rules.md](../../../../docs/vdp-uart-guide/rules.md)
  - its reasoning about the 65C816: [65c816/checklist.md](../../../../docs/vdp-uart-guide/65c816/checklist.md)
  - what rev 2 measured, driving the same TMS9118 and TL16C550A
- **Owner constraints:**
  - through-hole parts only
  - GAL-class PLDs only
  - JLCPCB fabrication with hand assembly
  - right first time
  - the VDP and the UART stay on the CPU bus, not behind VIAs [decided: owner]
- **The CPU's bus figures at 5 V** [WDC-816 p. 27]. The datasheet has only a 14 MHz column at 5 V. Its limits are measured from PHI2's edges, so they hold at 8 MHz.

  | Figure | Value | Meaning |
  |---|---|---|
  | tADS | ≤ 30 ns | A0–A15 valid after PHI2 falls |
  | tBAS | ≤ 33 ns | bank byte valid on D0–D7 after PHI2 falls |
  | tDSR | ≥ 10 ns | read data setup before PHI2 falls |
  | tMDS | ≤ 30 ns | write data valid after PHI2 rises |
  | tDHW | ≥ 10 ns | write data hold after PHI2 falls |
  | tPCS | ≥ 10 ns | RDY setup before PHI2 falls |

- **Two behaviours shape everything below:**
  - While RDY is low, the CPU keeps its data bus in the data-transfer state, and the bank latch must stay closed [WDC-816 p. 51].
  - RDY is bidirectional: WAI pulls it low [WDC-816 p. 14].

## Goals / Non-Goals

**Goals:**
- **A paper-clean bus.** Every device's datasheet timing is met at 8 MHz under worst-case figures, and each margin traces to a cited figure, computed by a script (D17).
- **Contracts stable before hardware.** The memory map, the expansion slot, the boot ROM and the keyboard-controller link are fixed firmly enough that firmware and cartridges can be built against them, and the emulator can run that firmware.
- **Reuse where the 65C816 allows it.** Rev 2's proven circuits and code are reused, and the guide's rules and checklist are treated as constraints.

**Non-Goals:**
- running without wait states (abandoned: see D1)
- DMA or bus mastering from the slot
- hot-plugging cartridges
- 16-bit IDE devices: CF cards only
- 80-column video
- anything the proposal leaves for later changes

## Decisions

### D1. An 8 MHz PHI2, symmetric, from a socketed 32 MHz oscillator and a Johnson counter

**Choice:**
- A 32 MHz can oscillator clocks all four flip-flops of two 74AC74s [decided: design].
- Two of them, one in each package, form a two-stage Johnson counter: Q1 is PHI2, and Q2 follows it a quarter cycle (31.25 ns) later. The counter steps 00 → 10 → 11 → 01, so PHI2's duty cycle is exactly 50%.
  - A two-stage Johnson counter has no unused states, so it needs no reset.
  - Every flip-flop uses only the oscillator's rising edge, so the can's own duty cycle doesn't matter.
  - The 74AC74 is good to 125 MHz [TI-AC74 p. 6].
- The other two flip-flops make the enables that track the bus cycle (D3):
  - **LE**, the bank latch's enable, in '74 #2. It opens one oscillator period after PHI2 falls, and closes as PHI2 rises.
  - **The CPU '245's /OE**, in '74 #1 beside PHI2's flip-flop, so it moves with the CPU's clock.
- The oscillator sits in a socket, so the clock can be lowered without a respin.
- PHI2 drives only a clock distributor of two 74AC244s [decided: owner; the parts, decided: design].
  - Each PHI2 load gets its own output.
  - Each output has a series resistor at the source, about 33 Ω, set during layout.
  - The first '244 serves every load whose timing is budgeted against the CPU's PHI2, and the CPU '245's enable.
  - The second serves the slot and the probe header, and lifts the wait-state GAL's RDY to CMOS levels for the CPU (D3).

  ```
  32 MHz osc -+-> '74 #1 FF_A: D = /Q2, Q1 = PHI2 --> '244 #1 -+-[R]-> CPU PHI2
              |                                              +-[R]-> wait-state GAL, pin 1
              |                                              +-[R]-> memory decode GAL
              |                                              +-[R]-> VIA 1
              |                                              +-[R]-> VIA 2
              +-> '74 #1 FF_D: D = Q2 . RDY ---------------->+-[R]-> CPU '245 /OE
              |                                              +-----> spares
              |                       PHI2 --> '244 #2 ------+-[R]-> slot PHI2
              |                                              +-[R]-> probe header PHI2
              |           RDY (wait-state GAL) ------------->+-[R]-> CPU RDY
              |                                              +-----> spares
              +-> '74 #2 FF_C: D = Q1, Q2 (90 degrees behind PHI2)
              +-> '74 #2 FF_B: D = /Q1 . Q2 . RDY, Q = LE --> bank latch LE, unbuffered

  The two AND terms come from the I/O decode GAL, which takes Q1 and Q2 straight from the '74s.
  ```

**Why a distributor:**
- **Skew.** Every load the timing budget relates to the CPU gets its edge from one package, so they move together. The timing script carries the package's output-to-output skew as a term.
- **Clean edges.** Each output runs point to point and is terminated at its source.
- **Isolation.** A fault on one output can't drag down another load's clock. The slot and the probe header get their own outputs, so a cartridge or a probe never loads the CPU's clock.
- **Duty cycle.** The counter changes state only on the oscillator's rising edges, so PHI2 is high for two oscillator periods and low for two. At the loads its rise can still move, because TI bounds each rising and falling delay of the '74 and the '244 [TI-AC74 p. 6; TI-AC244 p. 6] but not the difference between them on one output. The timing script takes 1 ns for this, `phi2_duty_err` [inference], from every path that uses PHI2's rise, and the `board-bring-up` change measures it.

**Why symmetric:** PHI2 low is 62.5 ns, and the decode must finish in it (D5). A can oscillator's own duty cycle isn't held to 50%, so PHI2 is never taken from the can directly.

**Why 32 MHz and a quarter-cycle phase:** the bank latch mustn't reopen until the ending access's selects have ended (D3). The quarter-cycle phase gives that delay from a crystal, where gates would give it only between their minimum and maximum delays.

**Why 8 MHz:**
- The owner set 8 MHz as the target once wait states were accepted [decided: owner].
- It's about the most a 55 ns DIP SRAM allows without a wait state (D5).

**Alternatives considered:**
- **4 MHz with no wait states.** Rejected. The TL16C550A needs 15 ns of write-data hold after its strobe [TI-UART p. 7], but the CPU guarantees only 10 ns after PHI2 falls [WDC-816 p. 27]. And a VDP read needs about 240 ns of PHI2 high through glue (BUS-4).
- **4 MHz with the VDP and UART behind VIAs.** Rejected by the owner [decided: owner].
- **A 16 MHz oscillator divided by one flip-flop, with LE from the other.** This was the first revision. LE opened as PHI2 fell, so A16–A23 could change about 7 ns before the CPU, the SRAM's /WE and the VIAs saw the fall. A write could land in the wrong bank.
- **Delays made from chains of gates** (the owner's suggestion, researched). Rejected:
  - A gate's delay is specified only between about 1 and 8.5 ns [inference: TI SCAS536F p. 6, SN74AC08], so a chain can't promise a few nanoseconds.
  - A delayed VIA clock costs the VIAs' holds more than it gains.
  - A delay line in DIP is accurate, but it moves both of LE's edges, and LE's closing edge has 1.7 ns to give.

### D2. Wait states by RDY, not by stretching PHI2

**Choice:** a wait state holds RDY low across PHI2's falling edge, and PHI2 keeps running steadily [decided: owner].

**Why:**
- The VIAs' timers count PHI2, so the beep and the system tick stay accurate.
- During a wait the CPU holds its address and write data [WDC-816 p. 51]. So an I/O strobe can end half a cycle before the cycle completes, which gives every device its hold time:

  ```
              T1            W1            W2        8 MHz: 125 ns a cycle
           +-----+       +-----+       +-----+
  PHI2  ---+     +-------+     +-------+     +-----
  RDY   ~~~~\____________________________/~~~~~~~~   low at two sampling edges
  /CSW  ~~~~~~~\_____________________/~~~~~~~~~~~~   ends at the final PHI2 rise
  data  ---<=========== CPU holds it (RDY low) ===>--
                                     |<-- ~65 ns -->|  hold after the strobe
  ```

**Alternative considered:** stretching PHI2. It keeps rev 2's PHI2-made strobes, but the VIA timers drift on every stretched cycle, and it needs a glitch-free clock switch.

### D3. One 22V10 wait-state GAL

**Choice:** one ATF22V10C makes every wait state and slow-device strobe [decided: owner]. Inputs:
- PHI2 (its clock)
- RWB
- the device selects from the decode GALs
- the CF's IORDY
- the slot's /WAIT (D14)

Outputs (10 of 10):

| Output | Purpose |
|---|---|
| Q0, Q1 | cycle counter |
| RDY | registered at each PHI2 rise; reaches the CPU through '244 #2 and a series resistor (below) |
| /HOLD | registered at each PHI2 rise; freezes the I/O-bus and slot address latches (D6, D14) |
| /IORD, /IOWR | shared strobes for the UART, CF, RTC and flash writes, each device enabled by its own chip select |
| VDP /CSR, /CSW | the VDP's own strobes, which are also its only selects (BUS-1) |
| RTC AS | latches the RTC's register index |
| /SLOT_IO | the slot's /IOSEL, shaped like a strobe (D14) |

**Strobe shapes** [decided: design]:

| | Starts | A write ends | A read ends |
|---|---|---|---|
| UART, RTC, VDP | the PHI2 fall that starts W1 | the final PHI2 rise | the final PHI2 fall |
| CF | the PHI2 rise in W1 | the final PHI2 rise | the final PHI2 fall |
| Flash write, /SLOT_IO | the PHI2 rise in T1 | the final PHI2 rise | the final PHI2 fall (/SLOT_IO) |

**Why I/O-bus strobes start at W1.** The I/O-bus chip selects pass through the I/O address latch (D6), so they settle about 64 ns into the access, after PHI2 rises. That time is tBAS, then the bank latch, the decode and the I/O latch [WDC-816 p. 27; TI-AC573 p. 6; MC-22V10 p. 5]. Starting at W1 gives:
- the UART and the RTC their select setup [TI-UART p. 7; MX-RTC p. 3]
- the VDP its 30 ns of MODE setup [TI-9118 p. 4-3]

The CF needs 70 ns [CF-20 p. 41], so its strobe starts half a cycle later.

**Input count:** PHI2 on pin 1, plus RWB, IORDY, /WAIT and eight device selects: 12, which fills a 22V10's inputs. If it runs short, the decode GAL sends the device as a 3-bit code instead, which frees five.

**RDY is registered and driven** [decided: design]:
- **When it changes.** RDY changes only just after PHI2 rises, from the count, the selects, IORDY and /WAIT. So it holds steady across the PHI2 fall where the CPU samples it [WDC-816 p. 27]. The asynchronous IORDY and /WAIT are synchronized on the way.
- **How it reaches the CPU.** A GAL output guarantees only 2.4 V high [MC-22V10 p. 4], but the CPU reads RDY high only at 0.8 × VDD [WDC-816 p. 25]. So RDY goes through a 74AC244 channel, which gives 4.4 V [TI-AC244 p. 5], then a 470 Ω series resistor [decided: design]. With the CPU's 5 pF input [WDC-816 p. 25] and a 10 pF budget for the trace and probe, RDY reaches 0.8 × VDD with about 27 ns to spare (D5).
- **Nothing else drives it.** There is no pull-up and no wired-OR. A cartridge asks for a wait on its own /WAIT line (D14).
- **If the CPU executes WAI,** it tries to pull RDY low against the buffer, through the resistor. "The processor will not stop after a WAI instruction if RDY has been forced to a high state" [WDC-816 p. 14], so WAI does nothing. Firmware never uses WAI, and the emulator's rule checker reports it (D16).

**How a wait ends:** an access ends when its count is reached and IORDY and /WAIT are both high, as sampled at the final cycle's PHI2 rise. So the CF's IORDY, a cartridge's /WAIT and the count all extend the same access.

**The latch-enable rule.** The bank latch must stay closed through every wait, because "When RDY is low, the Data Bus is held in the data transfer state (i.e. PHI2 high)" [WDC-816 p. 51]. It must also stay closed until the ending access's selects have ended. Its enable, LE, comes from a flip-flop on the 32 MHz clock, not from a GAL [decided: design]:
- **What it samples.** FF_B's D input is /Q1 · Q2 · RDY, from the I/O decode GAL. The counter is in state 01 only in the first quarter of each PHI2-low phase. So:
  - LE opens one oscillator period after PHI2 falls, but only if RDY is high, that is, only if this PHI2-low phase isn't a wait.
  - LE closes at the edge that makes PHI2 rise.
- **Agreement with the CPU.** RDY changes only after PHI2 rises, so the flip-flop and the CPU always agree about which phases are waits.
- **The CPU '245's enable.** FF_D's D input is Q2 · RDY. So the '245 is off from the edge that makes PHI2 fall until the edge that makes it rise, unless the phase is a wait. That covers PHI2 high and every wait, as LE did in the first revision. Its /OE reaches the '245 through '244 #1, so it tracks the CPU's clock.
- **Why it opens late.** When PHI2 falls, the CPU holds its write data on D0–D7 for 10 ns [WDC-816 p. 27], and the SRAM's /WE rises up to 7.5 ns later [MC-22V10 p. 5].
  - By the parts' absolute limits, LE opens 16.25–38.25 ns after the CPU sees PHI2 fall [TI-AC74 p. 6; TI-AC244 p. 6].
  - So A16–A23 can't change until 18.45 ns after the fall [TI-ABT573 p. 5], after /WE has risen.
  - The bank byte isn't valid until 33 ns after the fall anyway [WDC-816 p. 27]. With LE's latest opening, the bank reaches the latch's outputs by 45.45 ns.
- **Why it meets the hold.** LE goes straight to the latch, skipping the distributor that delays the CPU's PHI2.
  - By the parts' own limits, LE falls at most 6.5 ns after the CPU sees PHI2 rise. That is the '74's slowest 10.5 ns against its fastest 3 ns plus the '244's fastest 1 ns [TI-AC74 p. 6; TI-AC244 p. 6].
  - The CPU holds the bank byte for 10 ns [WDC-816 p. 27], and the latch needs 1.8 ns of hold [TI-ABT573 p. 5]. That leaves 1.7 ns, before counting the series resistor's delay on PHI2.
- **Absolute limits, not tracking.** LE's flip-flop is in the other package from PHI2's, and none of these figures assumes the two track. Tracking on the real board only adds margin.

**Alternatives considered:**
- counter chips such as the '161, which need more parts and still need a GAL for the strobes
- one GAL per device, which spends board space on the same counter several times
- LE from a GAL or a gate, which takes up to 7.5 ns [MC-22V10 p. 5; TI-AC244 p. 6] of the bank byte's 10 ns hold
- LE in PHI2's package, so the two track. The margins would grow on paper, but only through the tracking figure, which TI doesn't give. The '245's enable sits there instead, because its paths already rely on tracking (D5).
- RDY open-drain with a pull-up. To reach 0.8 × VDD in the time left, about 45 ns, the pull-up must be about 560 Ω or less at 50 pF. That is a heavy load for the CPU's own RDY output during WAI.

### D4. AC/ACT bus glue on a 4-layer board

**Choice** [decided: owner]:
- an SN74ABT573AN bank latch, active in DIP at TI [TI-ABT573 p. 7]. It is up to 6.2 ns from D to Q and 7.2 ns from LE [TI-ABT573 p. 5].
  - A 74AC573 fits the same socket. With it, the decode before the wait-state GAL's clock is 0.25 ns short once PHI2's duty-cycle allowance is charged (D5).
  - Its outputs are TTL-level: at least 2.5 V high at 4.5 V and −3 mA [TI-ABT573 p. 4]. Every load on A16–A23 accepts that: the GALs need 2.0 V [MC-22V10 p. 4; MC-16V8C p. 4], and the SRAM 2.4 V [AM-SRAM p. 3]. The SRAM's 0.1 V is thin (risks).
- 74AC573 latches for the I/O bus's address (D6) and the slot's address (D14)
- a 74ACT245 between the CPU and the system bus
- a 74ACT245 between the system bus and the I/O bus (D6)
- GALs in their fastest DIP grades [MC-22V10 p. 14; MC-16V8C p. 20]:
  - the ATF22V10C-7PX: 7.5 ns at most and 3 ns at least, with a 5.5 ns clock-to-output in DIP [MC-22V10 p. 5]
  - the ATF16V8C-7PU: the same 7.5 ns [MC-16V8C p. 5]
  - neither comes faster in a DIP, and the ATF16V8B comes in DIP only at 15 ns [MC-16V8B p. 20], so PC816 uses the C

**Why:** zero-wait SRAM doesn't fit at 8 MHz with HCT (D5). An HCT245 alone takes up to 28 ns [TI-HCT245 p. 6], against the ACT245's 9 ns [TI-ACT245 p. 6]. The extra 19 ns is more than the SRAM read's whole margin, even before an HCT latch adds its delay.

**Why 4 layers:** AC/ACT edges switch in a few nanoseconds. Signal, ground, power and signal layers keep every long bus line referenced to a solid plane. Series resistors terminate the clock and the slot (D14).

### D5. Wait states per device, and the 8 MHz timing budget

**Figures:** every figure is cited in `checks/timing-figures.toml`, and `checks/timing.py` computes every path (D17). This section summarizes its run. The script is the authority: change a figure or a path there, then update this table.
- SN74ABT573A bank latch: up to 6.2 ns from D to Q and 7.2 ns from LE [TI-ABT573 p. 5].
- LE opens 16.25–38.25 ns after the CPU sees PHI2 fall (D3).
- 74AC573 I/O and slot latches: up to 11.5 ns from D to Q [TI-AC573 p. 6].
- ATF22V10C-7: 3–7.5 ns [MC-22V10 p. 5].
- 74ACT245: up to 9 ns, and on in up to 12 ns [TI-ACT245 p. 6].
- AS6C4008-55: tAA 55 ns and tOE 30 ns [AM-SRAM p. 4].
- SST39SF040-70: 70 ns [MC-FLASH p. 13].

All times are counted from PHI2 falling at the start of the access:
- PHI2 rises at 62.5 ns.
- Read data is due at the CPU 10 ns before the final PHI2 fall.
- With N wait states, the final PHI2 fall is at 125 × (N + 1) ns.
- Every margin below already has the 1.5 ns distributor skew taken off (D1). A path that uses PHI2's rise also has 1 ns of duty-cycle error taken off (D1).
- `uv run checks/timing.py` computes every figure in this table.

| Device | Waits | Critical path | Result | Needed | Margin |
|---|---|---|---|---|---|
| SRAM read (AS6C4008-55) | 0 | LE open 38.25 + latch 7.2 + tAA 55 + '245 9 | 109.5 ns | ≤ 115 | 4 ns |
| SRAM write | 0 | data at 62.5 + 30 + 9; /WE rises at 125 + 3 | 26.5 ns of data setup | ≥ 25 | **−1 ns** (risks) |
| Flash (SST39SF040-70) | 1 | bank 45.5 + decode and mux 15 + 70 + '245 9 | 139.5 ns | ≤ 240 | 99 ns |
| W65C22S select (D12) | 0 | A4–A15 30 + GAL 7.5 + tACR 10 [WDC-VIA p. 43] | 47.5 ns | ≤ 62.5 | 12.5 ns |
| W65C22S holds (D12) | 0 | tAH 10 + the GAL's minimum 3 [WDC-816 p. 27; MC-16V8C p. 5] | 13 ns | ≥ 10 [WDC-VIA p. 46] | 1.5 ns |
| SRAM bank held after /WE (D3) | 0 | LE open 16.25 + latch 2.2; /WE rises by 7.5 | 18.45 ns | ≥ 7.5 | 9.5 ns |
| TL16C550A | 2 | strobe from W1; data at 132.5 + 60 + two '245s 18 | 210.5 ns; write strobe 183 ns; select held 59 ns after /IORD | ≤ 365; ≥ 80; ≥ 20 [TI-UART p. 7] | 153, 100.5, 36.5 ns |
| DS12885 | 2 | strobe from W1 | strobe 183 ns; CS setup 63.5 ns; data 270.5 ns | ≥ 150; ≥ 20; ≤ 365 [MX-RTC p. 3] | 30.5, 42, 93 ns |
| TMS9118 | 3 | strobe from W1 | ~CSW 308 ns; MODE setup 86.5 ns; write hold 54.5 ns | ≥ 200; ≥ 30; ≥ 30 [TI-9118 p. 4-3] | 105.5, 55, 22 ns |
| CF, PIO mode 0, 8-bit | 4 | strobe from W1's rise | strobe 370.5 ns; -CE setup 126 ns; address held 59 ns after -IORD | ≥ 290; ≥ 70; ≥ 20 [CF-20 p. 41] | 78, 53.5, 36.5 ns |
| Slot /ROMSEL | 1 | the card's own budget is set in the `expansion-slot` spec | 161.6 ns for the card; 143 ns after an I/O access | ≥ 120 | 40.1, 20.5 ns |
| Slot /IOSEL | 2 | as above | 269.5 ns for the card | ≥ 200 | 67 ns |

**With a 74AC573 bank latch instead:** the SRAM read keeps 0.25 ns, and the decode before the wait-state GAL's clock is 0.25 ns short. Every other path keeps more than 0.25 ns, except the SRAM write, which stays 1 ns short [TI-AC573 p. 6].

**SRAM chip enable:** the SRAM's CE is tied active, and each chip is selected by OE and WE alone. The OE path is the fast one: decode at about 53 ns, plus tOE 30 ns [AM-SRAM p. 4] and the '245, gives about 92 ns [decided: design].

**Why the VIAs get no wait state:** a VIA kept selected through a wait would treat each PHI2 pulse as another access [inference].

**Software timing rules at 8 MHz:**
- A copy loop that writes the VDP takes about 2 µs per byte, which is right at the 2 µs minimum spacing [TI-9118 p. 4-4]. The VDP driver must enforce VDP-7.
- Two back-to-back loads from the UART land about 750 ns apart, above its 425 ns minimum between FIFO reads and status reads [TI-UART p. 8].
- Two back-to-back loads from the CF land about 1000 ns apart, above PIO mode 0's 600 ns minimum cycle [CF-20 p. 41].

### D6. An XT-style buffered I/O bus

**Choice:** the TMS9118, the TL16C550A, the CF card and the DS12885 sit on an I/O bus behind a 74ACT245 [decided: owner]. That buffer is on only during a strobe to an I/O-bus device, and turns off when PHI2 falls at the end of the access.

**The I/O bus's address is latched** [decided: owner; the circuit, decided: design]. A 74AC573 drives the I/O bus's A0–A3 and the chip selects: the UART's, the RTC's and the CF's two.
- Its inputs are the CPU's A0–A3 and the I/O decode GAL's selects.
- Its LE is the wait-state GAL's /HOLD. HOLD is registered at each PHI2 rise from "an I/O-bus or slot I/O device is selected". So it rises at the PHI2 rise in T1 and falls at the first PHI2 rise after the access.
- So the latch is transparent until the access's first PHI2 rise. It then holds the address and selects through the rest of the access and the next cycle's PHI2-low phase.

**Why a latch.** A read strobe can end no sooner than the final PHI2 fall, because the CPU takes the data at that edge. The CPU then holds the address only 10 ns [WDC-816 p. 27]. The UART needs its chip select held 20 ns after the read strobe ends, and the CF its address and select [TI-UART p. 7; CF-20 p. 41].
- A buffer gives about 2.5 ns.
- The latch holds them until about 60 ns after the strobe.
- The IBM XT met the same need with address latches loaded once per bus cycle.

**What it costs:**
- **Later selects.** They settle about 64 ns into the access, too late for a strobe that starts at PHI2's rise in T1. So I/O-bus strobes start at W1 (D3), and the UART and the CF each need one more wait state than with a buffer (D5).
- **No back-to-back I/O.** Two I/O-bus accesses in consecutive bus cycles would both go to the first one's address. PC816's firmware rules rule this out:
  - 8-bit I/O only
  - no read-modify-write on I/O
  - no MVN or MVP to or from an I/O page. This one also keeps RWB steady while a cartridge's /IOSEL is low (D14).

  The emulator's rule checker reports any breach (D16).
- **No extra parts.** The '573 replaces the I/O bus's address buffer.

**Why:**
- **Containment.** The VDP may drive the bus for up to 100 ns after ~CSR rises [TI-9118 p. 4-9], and the UART for up to 60 ns [TI-UART p. 7]. Without the buffer, that overlaps the next instruction fetch from memory.
- **Levels.** The VDP's and UART's outputs guarantee only 2.4 V high (VDP-5, UART-4), and the ACT245's inputs accept TTL levels.
- **Load.** The fast memory bus carries fewer loads.
- **Precedent.** Rev 2 had this buffer in front of the same devices, and the IBM XT kept its slow peripherals on a buffered "X bus" the same way.

### D7. Memory devices and the boot window

**SRAM:**
- Two AS6C4008 chips, 512K each, giving 1 MB [decided: owner].
- CE is tied active, and A19 chooses which chip's OE and WE respond [decided: design].

**Flash:**
- One SST39SF040 (512K) in stacked machine-pin sockets. A ZIF goes on top only during ROM development [decided: owner].
- It's mapped linearly at $F8–$FF (D8).
- Its A16–A18 come from a 2-to-1 multiplexer in the decode GAL:
  - in the bank-0 boot window: the image switches
  - everywhere else: the bank bits
- The 128K and 256K versions, the SST39SF010A and SST39SF020A, share the 32-pin PDIP pinout [MC-FLASH p. 5]. A16 is pin 2 on all three. Pin 30 is A17 except on the 010A, and pin 1 is A18 only on the 040; a part without that address line leaves the pin NC. So the footprint wires A16–A18 for all three.

**The image switches:**
- An 8-position DIP switch.
- Positions 1–3 choose the boot image. They're latched when reset is released by a 74HCT175, so flipping them while the machine runs does nothing [decided: owner].
- Positions 4–8 are configuration bits, read by the BIOS through VIA 2 (D12).

**Self-update** [decided: owner]:
- The flash's /WE takes the shared /IOWR, enabled by the flash's own select, through a write-protect jumper with a pull-up on the flash side.
- The updater:
  - runs from RAM
  - keeps interrupts off during erase and program, because the vectors live in the flash window
  - receives the whole image into RAM, and checks it, before erasing anything

**Alternatives considered:**
- **A second ROM socket for BASIC.** Dropped by the owner.
- **Choosing the image in software.** Rejected: the images wouldn't be independent, and a bad boot block would hide every other image.
- **An XOR mapping, so any image runs from any block.** Rejected for KISS.

### D8. The memory map

**Choice** [decided: owner, except where marked; the `memory-map` spec holds the requirement]:

| Banks | Contents |
|---|---|
| $F8–$FF | flash, 512K, linear: block n at bank $F8 + n |
| $F0–$F7 | cartridge window, 64K, repeated through all eight banks (/ROMSEL) |
| $10–$EF | unmapped |
| $08–$0F | SRAM 2 |
| $01–$07 | SRAM 1 |
| $00 | see below |

Bank 0 [decided: design]:

| Address | Contents |
|---|---|
| $0000–$DDFF | RAM (SRAM 1), 55.5K |
| $DE00–$DEFF | cartridge I/O page (/IOSEL) |
| $DF00–$DFFF | motherboard I/O page: the VIAs at $DF00–$DF1F (D12); the rest of its layout is left to a later change |
| $E000–$FFFF | boot window: the top 8K of the switch-selected flash block, including the vectors |

**The VIAs repeat in every bank** [decided: owner; the range, decided: design]. A data access (VDA) to $xx:DF00–$xx:DF1F reaches the VIAs in every bank, because their selects skip the bank byte (D12). The memory decode leaves that range out of RAM, the flash and the cartridge window:
- **What it costs:**
  - 32 bytes of RAM in each of banks $01–$0F, 480 bytes in all;
  - 32 bytes in each flash block and in the cartridge window, below the boot window;
  - nothing new in bank 0, where the range is already the I/O page.
- **What software must do:**
  - The DOS's allocator marks each bank's hole as taken.
  - The RAM test and size probe skip the holes.
  - Block copies, and arrays reached by 24-bit pointers, split at the holes, because reading a VIA register can clear its interrupt flags.
  - Flash and cartridge images leave those offsets unused.
- **A gain:** firmware can reach the VIAs with 16-bit absolute addressing whatever the data bank register holds.
- **Program fetches** (VPA without VDA) from the range reach RAM, not the VIAs. No code is placed there.

**Why:**
- **An 8K boot window.** The BIOS copies itself to RAM and keeps only the vectors, the reset code and interrupt stubs in the window. That maximizes bank-0 RAM for the stack, the direct page and 6502-mode programs.
- **The I/O pages directly below the window,** so the whole top of bank 0 decodes with a few terms.
- **The cartridge just below the flash,** as a PC places option ROMs just below its BIOS. The test is one term:
  - A23–A20 = 1111 selects the ROM region.
  - A19 then picks the flash (1) or the cartridge (0).
- **Qualification:**
  - Memory selects require VDA or VPA.
  - I/O selects require VDA (checklist: stray cycles).
  - 8-bit I/O ports are touched only with M = 1.
  - No read-modify-write instruction ever targets an I/O port.

### D9. Option-ROM headers and payload images

**Choice:** a flash block or a cartridge starts with a header [decided: owner]. The `boot-rom` spec holds the format. The header gives:
- a multi-byte signature
- a name
- a length
- a checksum
- a native-mode entry point, called with JSL

**The scan:** the BIOS scans the flash blocks, and the cartridge window only when /CART_DET is low.

**Each image is linked for its own block** [decided: design]:
- An image's code is built for its block's bank, $F8 + n, or $F0 for a cartridge. Its header's entry is a full 24-bit address.
- Calypsi's far calls embed their bank, so an image can't run unchanged from another block.
- The scan rejects a header whose entry is in a different bank from the one where it was found. That catches an image programmed into the wrong block.
- A boot image's reset code, which runs in the boot window, knows its own bank from its build. It needs no hardware to read back the switches.

**Kinds** [decided: design]:
- **Boot images** are entered only through the reset vector.
- **Extensions** are called once by the scan, like a PC's option ROMs.
- **Programs,** such as BASIC, are listed and run on request.

The `boot-rom` spec gives the header's layout.

**Why a checksum:** on rev 2, reading an empty address returned the last byte written for a few microseconds [measured: rev 2, 2026-12-14]. A single magic byte could be faked by a floating bus.

**BASIC:** a 6502-mode program like EhBASIC can't run from a high bank, because an emulation-mode interrupt clears the program bank without saving it [WDC-816 p. 51]. So BASIC's entry is a loader that copies it into bank-0 RAM.

### D10. The CF card on the I/O bus

**Choice** [decided: owner]:
- 8-bit True IDE mode, set by SET FEATURES subcommand 01h. With it, all data transfers use D0–D7 only [CF-20 pp. 63, 98–99].
- PIO mode 0.
- 4 wait states, with the strobe starting at the PHI2 rise in W1 [decided: design]. In PIO modes 0–2, an 8-bit access needs its -IORD/-IOWR strobe low for at least 290 ns. That is longer than the 165 ns a 16-bit data-register access needs [CF-20 p. 41], and in 8-bit mode every access is 8 bits.
  - The strobe can't start before W1's PHI2 rise, because the latched -CE needs 70 ns of setup [CF-20 p. 41] (D3, D6).
  - From there, a write strobe ends at the final PHI2 rise. 3 wait states would give it about 250 ns, and 4 give about 375.
- IORDY wired into the wait-state GAL
- /CS0 and /CS1 from the decode

**Alternatives considered:**
- **Behind a VIA,** the original plan. Its only purpose was avoiding wait states, which no longer applies.
- **The XT-IDE's latch for the high byte, giving full 16-bit IDE.** Rejected: the requirement is a CF card. Real IDE devices, and reportedly some SD-to-CF adapters, lack 8-bit mode (risk below).

### D11. The RTC

**Choice** [decided: owner]:
- A socketed DS12885+ in a 24-pin DIP, with a 32.768 kHz crystal specified for a 6 pF load [MX-RTC p. 8], and a CR2032 holder.
- The same socket also accepts a DS12C887+ or an NW12887 module (wiring below).
- Access is through an AT-style pair of ports:
  - writing the index port pulses AS
  - the data port uses /IORD and /IOWR, with 2 wait states (D5)
  - MOT is tied low for Intel bus timing
- The BIOS keeps the century in a CMOS RAM byte.

**The socket's wiring** [decided: design; pin functions as cited]:

| Pin | DS12885 PDIP | DS12C887 module | NW12887 module | Board connection |
|---|---|---|---|---|
| 1 | MOT [MX-RTC p. 8] | MOT | MOT | GND: Intel timing |
| 2, 3 | X1, X2 [MX-RTC p. 8] | absent [MX-RTC p. 9] | unconnected [NW-12887 sch] | the crystal |
| 4–11 | AD0–AD7 [MX-RTC p. 8] | AD0–AD7 | AD0–AD7 | I/O bus D0–D7 |
| 12 | GND [MX-RTC p. 8] | GND | GND | GND |
| 13 | CS [MX-RTC p. 8] | CS | CS | the I/O decode |
| 14 | AS [MX-RTC p. 8] | AS | AS | AS from the wait-state GAL |
| 15 | R/W, a write strobe in Intel mode [MX-RTC p. 8] | R/W | R/W | /IOWR |
| 16 | GND [MX-RTC p. 8] | absent [MX-RTC p. 9] | unconnected [NW-12887 sch] | GND |
| 17 | DS, a read strobe in Intel mode [MX-RTC p. 9] | DS | DS | /IORD |
| 18 | RESET [MX-RTC p. 9] | RESET | RESET | VCC, as the datasheet suggests |
| 19 | IRQ, open drain [MX-RTC p. 10] | IRQ | IRQ | the interrupt combining, with a pull-up |
| 20 | VBAT [MX-RTC p. 10] | absent [MX-RTC p. 9] | unconnected [NW-12887 sch] | CR2032 + |
| 21 | RCLR, with an internal pull-up [MX-RTC p. 10] | absent; RCLR on the DS12C887A | unconnected [NW-12887 sch] | unconnected: no external pull-up allowed [MX-RTC p. 10] |
| 22 | N.C. [MX-RTC p. 9] | absent | unconnected [NW-12887 sch] | unconnected |
| 23 | SQW [MX-RTC p. 10] | SQW | SQW | a test point |
| 24 | VCC [MX-RTC p. 10] | VCC | VCC | +5 V |

**What the table shows:**
- Every pin the board connects is either the same signal on all three parts, or a pin both modules lack or leave unconnected: 2, 3, 16 and 20.
- With a module fitted, the crystal and battery holder are simply unused.
- RESET is tied high, so a system reset doesn't clear the RTC's interrupt enables. The BIOS sets them itself at start-up.

**Alternatives considered:**

| Part | Why not |
|---|---|
| DS12C887+ | its sealed battery can't be replaced |
| DS1511Y+ | simpler bus, but not the AT's register map |
| M48T02 | needs a 2K window, has no interrupt, and a long lead time |
| NW12887 as the main part | its bq3285LD is near end of life, and it's surface-mount |

### D12. VIA allocation

VIA 1, the parallel port [decided: owner; the line allocation is decided: design]:

| Lines | Use |
|---|---|
| PA0–PA7 | data |
| PB0–PB3 | control: STROBE, AUTOFD, INIT, SELECTIN |
| PB4–PB7 | status: BUSY, PE, SELECT, ERROR |
| CA1 | ACK |

The buffering and protection between the VIA and the DB-25 are left to a later change. T1 can run freely as the system tick without touching PB7.

VIA 2 [decided: owner]:

| Lines | Use |
|---|---|
| PA0–PA7, CA1, CA2 | bytes from the keyboard controller, latched on CA1; CA2 handshake back |
| CB1, CB2 | shift register shifting out under T2: commands to the AVR's SPI input |
| PB7 | beep, from T1 running freely |
| PB0–PB4 | configuration switches 4–8 |
| PB5 | /CART_DET |
| PB6 | user LED, sinking about 2 mA; off at reset; the power-on self-test's blink codes (SET-3) |

**Decoding** [decided: owner; the circuit, decided: design]:
- VIA 1 is at $DF00–$DF0F and VIA 2 at $DF10–$DF1F, in every bank (D8).
- **No bank in the selects.** The bank byte isn't latched until about 45 ns into the cycle, too late for the VIA's 10 ns of setup before PHI2 rises [WDC-VIA p. 43]. So:
  - CS2B of both VIAs comes from the I/O decode GAL, from A8–A15 and VDA.
  - CS1 of each comes from a new ATF16V8C, from A4–A7.
  - Both are ready by 37.5 ns [WDC-816 p. 27; MC-22V10 p. 5; MC-16V8C p. 5].
- **RS0–RS3 and RWB go through the same 16V8.** The CPU holds them 10 ns after PHI2 falls [WDC-816 p. 27], and the VIA needs exactly 10 [WDC-VIA p. 46]. That leaves nothing for the skew between the CPU's and the VIA's clocks. The GAL guarantees at least 3 ns of delay [MC-16V8C p. 5], which a '244 can't (1 ns [TI-AC244 p. 6]). The chip selects get the same 3 ns.
- **The 16V8 also tells the memory decode GAL** when an address is in $xx:DF00–$xx:DF1F, so RAM, flash and the cartridge stay off.
- Its pins are full: ten inputs (A0–A7, RWB and the page select) and eight outputs.
- **Alternatives considered:**
  - a faster bank latch alone, which fixes the setup but not the holds;
  - one wait state per VIA access, with a chip select windowed by a flip-flop to the last PHI2-high, as ttlworks and Drass did on 6502.org. That keeps the VIAs in bank 0 only, but its margins are 2.25 ns and its only precedent ran at 2 MHz;
  - all I/O decoded without the bank, which leaves 7.5K of holes.

**Clocking and interrupts:**
- Both VIAs run with no wait states (D5).
- The W65C22S's IRQB drives both high and low, unlike the open-drain IRQB of the W65C22N and older parts [WDC-VIA p. 25; WDC-VIA p. 31]. It can't be wire-ORed directly: WDC says to combine it through a gate, or through a diode that conducts when IRQB is low [WDC-VIA p. 25]. How the interrupts are combined is left to a later change.

### D13. The keyboard controller

**Choice** [decided: owner]:
- An ATmega4809 in a 40-pin DIP, on its internal oscillator, with its own power-on reset.
- It reads a PS/2 keyboard and a PS/2 mouse, reusing rev 2's receiver: its bit-collecting interrupt, frame checks, reply-glitch fixes and repeat gate (KBD-1 to KBD-3).
- It sends key events, not raw scan codes: a key number, make or break, and the modifier state. Mouse packets are tagged.
- It accepts commands such as LEDs, mouse setup and typematic rate.
- It drives two open-drain outputs:
  - a Ctrl-Alt-Del reset, onto the reset supervisor's input
  - a break-to-monitor NMI
- The `keyboard-controller` spec holds the link and the message format.

**Why the shift register shifts out under T2:**
- Under T2, the VIA makes the shift clock on CB1 from its own PHI2 [WDC-VIA p. 24], and the AVR's SPI input follows it as a slave. Nothing enters the VIA asynchronously.
- In the externally clocked modes, the VIA samples CB1 against PHI2. Each CB1 pulse must be at least two PHI2 cycles wide and two apart [WDC-VIA p. 45], and a bit shifts in the PHI2 cycle after CB1 rises [WDC-VIA p. 23]. The AVR would have to keep to that.
- Older 6522s are reported to lose a CB1 edge that lands close to PHI2's fall. WDC's datasheet says nothing either way for the W65C22S [inference]. Under T2 the question doesn't arise.

**Alternatives considered:**
- **Handling PS/2 directly on a VIA.** It would impose PS/2's 35 µs bit deadline [IBM-CTL p. 14] on every interrupt handler, and the mouse needs commands sent to it.
- **An 8042-class chip.** These are obsolete, have slow bus timing, and their firmware is fixed in mask ROM.

### D14. The expansion slot

**Choice:** a vertical, top-loading card-edge socket at 2.54 mm pitch with 44 contacts [decided: owner]. It sits beside the bus buffers rather than at a board edge, and the case's cutout guides the cartridge. The contacts:

| Group | Pins |
|---|---|
| A0–A15 | 16 |
| D0–D7, buffered | 8 |
| RWB, PHI2 | 2 |
| /IOSEL, /ROMSEL | 2 |
| /IRQ, /NMI, /RESET, /WAIT | 4 |
| /CART_DET, AUDIO_IN | 2 |
| +5 V | 3 |
| GND | 6 |
| reserved | 1 |

**The rest of the slot design** [decided: owner]:
- **Staggered fingers:** ground and +5 V longest, /CART_DET shortest.
- **About 33 Ω series resistors** between the slot's buffers and the socket.
- **A0–A15 come through two 74AC573s** that share the I/O bus latch's /HOLD (D6) [decided: design].
  - So a cartridge gets the same address hold after /IOSEL ends a read.
  - The cost is in the cycle after an I/O-bus or slot I/O access. There, the slot's address arrives only after PHI2 rises, about 80 ns into the cycle. A 120 ns cartridge ROM still fits in the ROM window's 1 wait state (the `expansion-slot` spec).
- **Cartridges do their own bank switching** for anything larger than 64K.
- **A probe header on the board carries the full bus:** latched A0–A23, D0–D7, the selects, RDY, LE, /HOLD, PHI2, VDA, VPA and RWB.

**Slot wait states and strobes** [decided: design]:
- **/ROMSEL gets 1 wait state and is a plain select.** ROM reads are idempotent, and cartridge RAM written under PHI2 rewrites the same byte, which is harmless.
- **/IOSEL gets 2 wait states and is shaped like a strobe** by the wait-state GAL (D3).
  - The checklist warns that a strobe made from PHI2 repeats on every wait cycle. So a cartridge must use /IOSEL with RWB as its I/O strobe, never PHI2, the way the VDP uses ~CSR and ~CSW.
- **A cartridge needing more time pulls /WAIT low.**
  - /WAIT is an open-drain input to the wait-state GAL, with a pull-up of about 1 kΩ on the board. The GAL samples it at each PHI2 rise, as it does the CF's IORDY (D3).
  - The GAL's inputs switch at TTL levels, high at 2.0 V [MC-22V10 p. 4], so the pull-up's rise isn't critical the way RDY's was.

**Alternatives considered:**
- **A 60-pin slot with A16–A23 and /MEMSEL.** Rejected: too many pins once RAM expansion moved onto the board.
- **An internal Apple II-style card.** Rejected by the owner.
- **A C64-style rear port.** The owner chose top-loading.

### D15. Software split and tools

**Choice:**
- **The 65C816 code:** Calypsi C, closed source and free for hobby use [decided: owner].
  - A host-tested core with no hardware dependencies, built with clang for tests on the host: the DOS's filesystem and command parser, the keymaps, the option-ROM scan, and the keyboard message decoder.
  - Assembly at the hardware edges: reset, interrupt entry, and the drivers with timing rules (VDP spacing, the UART's 425 ns).
- **Each flash block is a separate binary,** linked to nothing else. The header (D9) is the only interface between blocks, so blocks can come from different toolchains.

**Proposed in exploration, decided here unless the owner objects** [decided: design]:
- ca65 for the BASIC images
- galette for the GAL sources, each with a model and tests on the host
- PlatformIO with C++ for the AVR, as on rev 2
- KiCad 10

**The device programmer** is the owner's XGecu TL866II, driven by `minipro` 0.7.4 on macOS. The owner has already used it to program the SST39SF040, the ATF22V10C and the ATF16V8 [decided: owner]. Its device entries are `ATF22V10C(UES)` and `ATF16V8C`, which keep the power-down pin off [MC-22V10 p. 9; MC-16V8C p. 7]. `docs/tools.md` records the entries and the pinned versions.
- It reads the `.jed` files galette writes, through XGecu's Xgpro software or the open-source `minipro`.
- Xgpro lists the ATF22V10C twice: one entry for the part with the power-down pin, one without. The entry must match the parts bought.

### D16. The emulator

**Choice:** a Rust workspace at `emu/` [decided: owner for Rust; decided: design for the location]. It has three parts:
- **The CPU core:** a fork of the `m65c816` crate (MIT or Apache-2.0), owned by the project. The emulator depends on the fork pinned to a commit, never on the published crate [decided: owner].
  - Every bus cycle reaches the emulator in order through callbacks.
  - RDY stalls report the stalled cycle's address, which fits per-device wait states.
  - It has no ABORT and no MLB, and doesn't pass E, M and X to the bus. PC816 ties ABORTB high and uses neither MLB nor those pins. The rule checker detects a 16-bit access to an 8-bit I/O port from the pattern of accesses instead: the port and the next address, both touched in one instruction.
  - **A regression gate:** SingleStepTests/65816, plus the spike's probes for the behaviour the suite doesn't test, run before any change from upstream is merged into the fork:
    - IRQ masked by the I flag
    - D cleared on interrupt entry
    - RTI in emulation mode taking 6 cycles
    - an interruptible MVN
    - the page wrap in emulation mode with the direct page at $00
    - WAI and STP
  - **The gate is built** in `emu/`: `cargo gate` runs the suite and `cargo test` runs the probes. On 2026-12-18 both passed on the pinned commit, and the core ran at 167–179 times real time at 8 MHz [measured: owner's Mac, 2026-12-18]. `emu/README.md` gives the commands and the rule for merging from upstream.
  - **The spike** [measured: spike, 2026-12-17]:
    - `m65c816` 0.2.4 passed the final state of all 5,080,400 tests.
    - It matched address, data, VDA, VPA, VPB and RWB on every cycle.
    - It passed every probe.
    - It ran at about 1.3 × 10⁹ cycles per second on the host, about 167 times real time at 8 MHz.
  - **Rejected:** the `w65c816` crate. It takes an IRQ while I = 1, doesn't clear D on interrupt entry, and its emulation-mode RTI takes 7 cycles and pulls a stray program-bank byte. It is also dormant.
  - **Rejected:** a core of our own, estimated at 2–4 weeks [inference].
- **The bus:** the memory map and wait states, timed at 8 MHz. It starts from a hand-written map, then evaluates the decode and wait-state GAL sources once they exist, so a mistake in an equation shows up in the emulator first.
- **Device models at register level:**
  - the flash, with its switch-selected boot window and its command set
  - SRAM
  - two VIAs
  - the keyboard controller, as message-level events from the host keyboard
  - the VDP, which ports the guide's reference renderer: its design, not its code, refusing wherever TI's documents are silent
  - the UART, connected to a host pty
  - the CF card, backed by an image file
  - the RTC, reading the host's clock
  - the cartridge

**A rule checker** reports breaches of:
- VDP-7's spacing
- 8-bit I/O accessed with M = 0
- read-modify-write instructions on I/O
- two I/O-bus or slot I/O accesses in consecutive bus cycles, and MVN or MVP to or from an I/O page (D6)
- a data access to a VIA hole outside bank 0 by MVN or MVP, or by long (24-bit) addressing (D8)
- WAI, which the driven RDY turns into a no-op (D3)
- the UART's 425 ns between FIFO and status reads
- an interrupt handler touching the VDP in the middle of a sequence
- flash writes made from flash, or with interrupts on

The rule checker makes the emulator the board model the guide's practices call for (PRAC-1).

### D17. A timing-budget script

**Choice:** a script in `checks/` computes every row of D5 from figures that each carry their source tag. It fails when a margin goes negative, or when a path uses a figure tagged `[inference]` or one with an undefined source key [decided: design]. A figure that only a later change can measure is marked pending with that change's name, and so is any path it decides. Those are reported as pending and don't fail the run, so a negative margin is excused only while the measurement that decides it is outstanding. Reserves, such as the distributor's skew and PHI2's duty-cycle error, are taken from margins as its figures file lists them.

**Why:** D5's margins are only as good as their sources. A script lets the table be regenerated whenever a part or a figure changes.

## Risks / Trade-offs

- **[The zero-wait SRAM read has 4 ns of margin, and the write data's setup is 1 ns short]** By cited figures, the CPU's write data reach the SRAM 26.5 ns before /WE rises, and it needs 25 [WDC-816 p. 27; TI-ACT245 p. 6; AM-SRAM p. 4]. Charging the distributor's skew (1.5 ns) and PHI2's duty-cycle error (1 ns) leaves −1 ns. Both are inferences until the `board-bring-up` change measures them. With a 74AC573 in the bank latch's socket, the read keeps 0.25 ns, and the decode before the wait-state GAL's clock is 0.25 ns short. → PC816 keeps 8 MHz, and the first board settles this [decided: owner]. Measure the skew and PHI2's high time there (the `board-bring-up` change). Fallbacks, in order:
  - a 30 MHz oscillator in the socket, for a 7.5 MHz PHI2. Every path then passes with either latch, except the '245's turn-off that the `board-bring-up` change settles. The write setup has 3.2 ns, and the read 10.3 ns (6.5 ns with a 74AC573)
  - one wait state for RAM, which roughly halves speed
- **[The VIAs' holds have 1.5 ns, exactly the skew allowance]** Their register and chip selects are held 13 ns after PHI2 falls, against the 10 ns needed (D12). → Measure the CPU's PHI2 fall against RS0–RS3, CS1 and CS2B at a VIA's pins on the first board (the `board-bring-up` change).
- **[The SN74ABT573AN's outputs are TTL-level]** It guarantees 2.5 V high at 4.5 V and −3 mA [TI-ABT573 p. 4]. The SRAM needs 2.4 V [AM-SRAM p. 3], which leaves 0.1 V at the worst case, though the bank lines draw only leakage current. → Check the levels on the first board. A 74AC573, with CMOS levels, fits the same socket.
- **[The SN74ABT573AN may be hard to buy]** TI lists it as active, but showed no stock on 2026-12-17. → Buy early. The 74AC573 is the fallback.
- **[Glitches in the wait-state GAL's product terms]** →
  - a host model of the GAL and the LE flip-flop with tests: no strobe pulses twice in an access, LE never rises before a wait, and /HOLD covers every I/O access and the PHI2-low phase after it
  - 6502.org's wait-state circuits as the reference design
  - the probe header for the bench
- **[The CPU's read-data hold and its bank byte may overlap]** On a read, the CPU wants data held 10 ns after PHI2 falls. It then drives the bank byte onto the same pins, with no stated earliest time [WDC-816 p. 27]. The '245 turns off 1–11 ns after LE rises [TI-ACT245 p. 6], so the two may overlap by a few nanoseconds.
  - → The '245's enable comes from its own flip-flop, beside PHI2's in '74 #1, through '244 #1, so it tracks the CPU's clock (D3).
  - → Measure the overlap on the probe header with the first board (the `board-bring-up` change). If it is real, add series resistors on the CPU's D0–D7 to limit the current.
- **[The VDP takes 3 wait states]** Its strobe starts at W1 so that MODE (A0) is set up 30 ns before ~CSW falls [TI-9118 p. 4-3]. Then ~CSW needs 3 wait states to stay low ≥ 200 ns. The extra wait state costs nothing, because VDP-7 already spaces VDP accesses at least 2 µs apart.
- **[The decode needs about 15 outputs, more than one 22V10 has]** These are:
  - the SRAM OEs and WEs
  - the flash select and its A16–A18 mux
  - the VIAs' page select, from A8–A15 and VDA (D12)
  - the device selects for the wait-state GAL
  - the I/O-bus chip selects for the I/O latch
  - the two AND terms for the LE and '245-enable flip-flops (D3)

  → Split the decode into a memory GAL and an I/O GAL, each one GAL delay deep, which D5 already assumes. The VIAs' chip selects, register selects and hole signal are in a third, a 16V8 (D12). If the I/O GAL runs short, the two AND terms can move to a 74AC08.
- **[The wait-state GAL is full]** It uses all 12 inputs and all 10 outputs (D3). → If the equations don't fit, send the device as a 3-bit code (five inputs freed), or move AS or /SLOT_IO to the I/O decode GAL.
- **[An LE clock edge with little margin]** The bank latch's hold has 1.7 ns by the parts' own limits (D3). → Keep LE's trace short. Check it on the probe header on the first board.
- **[Ringing on fast AC/ACT edges]** → a 4-layer board, plus series termination on the clock and the slot.
- **[The 8 MHz software rules (VDP spacing, the UART's 425 ns, the CF's 600 ns) are easy to break]** → the emulator's rule checker (D16), and drivers that own the spacing.
- **[`m65c816` is two weeks old, from one maintainer, with seven versions in its first week]** → The project owns a fork, pinned to a commit, and merges from upstream only after the regression gate passes (D16). Fallback: our own core, held to the same suite and probes.
- **[The suite and the datasheet disagree on a read-modify-write instruction's internal cycle when M = 1]** The suite shows the operand address, and the datasheet that address plus one [WDC-816 pp. 36–42]. → VDA and VPA are both low on that cycle, so PC816's qualified decode never sees it. A bus trace from the emulator follows the suite.
- **[Calypsi is closed source]** → Pin its version in the repo, and keep the assembly edges small enough to move to ca65.
- **[Some CF cards and adapters lack 8-bit mode]** → Test the cards used, and keep a list of known-good ones. Full IDE would need a respin, which the owner accepted as out of scope.
- **[Cartridges invite plugging in with the power on]** → staggered fingers, buffers, series resistors, and the documented rule "power off to swap".
- **[A failed flash update]** → the known-good image on the switches, the write-protect jumper, and the socket for an external programmer.
- **[Supply of obsolete or slow-to-arrive parts]** → Buy early:
  - TMS9118 and TMS4416, from the surplus market
  - DS12885+, about 10 weeks' lead time
  - SN74ABT573AN
  - the fastest ATF22V10C and ATF16V8 DIP grades
  - a 30 MHz oscillator alongside the 32 MHz one, for the SRAM write's fallback [decided: owner]

## Migration Plan

There's no system to migrate. The one document that changes is the planning document: its clock line and its storage line are updated by a task in this change, because it is the project's source of truth.

## Open Questions

- **Where does the system tick come from?** VIA 1's T1 or the DS12885's periodic interrupt. The hardware supports both, so it's a firmware choice.
