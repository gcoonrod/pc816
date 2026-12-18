# Spike: can a slower oscillator rescue the first board?

**Date:** 2026-12-18. **Status:** research only. Nothing here changes the design, the specs or the budget. Every recommendation is for the owner to decide.

**The question.** The board goes to JLCPCB once. If a timing path fails on the bench, can the owner fit a slower oscillator can in the clock socket and get the board working? A slower clock fixes a path only if the path's margin grows with the clock period. A path set by fixed delays, skews or edge rates stays where it is, and anything like that has to be caught at the schematic stage.

**Sources.** Tags follow `docs/vdp-uart-guide/README.md`. Keys are in `parts/sources.md` and the guide's `sources.md`. Four kinds of source here have no key yet:
- Oscillator datasheets fetched from the web are tagged `[inference; web: …]` until they are stored in `parts/` and given keys.
- The 74AC14, 74ABT245 and ATmega4809 datasheets aren't in the repo, so anything about them is `[inference]`.
- The 6502.org forum didn't answer during this spike, so its threads weren't read. A search summary is cited as `[inference]`.
- The budget's figures are cited by their names in `checks/timing-figures.toml`.

**Method.** I copied `checks/timing-figures.toml` to a scratch directory and set `osc_period` = 1000 / f and `phi2_period` = 4 × `osc_period` for f = 32, 30, 28, 24, 20 and 16 MHz. I evaluated each copy with the repo's `checks/timing.py`, imported read-only. Five paths the budget lacks were added to the copies only, marked SPIKE. Nothing under `checks/` was edited. The script is `sweep.py` in the session scratchpad, at `/private/tmp/claude-503/s/870766957060/scratchpad/slow-clock-spike/sweep/`.

## Verdicts first

| Path | Margin at 32 MHz | Does a slower clock fix it? | Why |
|---|---|---|---|
| CPU '245 off before the CPU drives the bank byte (budget) | −4.0 ns | **No, never.** −4.0 ns at every frequency. | Both edges are fixed times after the same PHI2 fall. On a read it is a short bus fight: electrical stress, not a timing failure. On a write it becomes the VIA write-hold case (N2 below). |
| SRAM write: data setup before WE rises (budget) | −1.0 ns | **Yes.** Zero at 31.50 MHz; +3.2 ns at 30 MHz, +7.9 at 28, +19.8 at 24. | The margin is 2 × `osc_period` − 63.5 ns. It is set by PHI2's high time. |
| SPIKE N1: CPU '245 turns on before the bank latch has held the bank byte (reads) | −7.3 ns | **No, never.** | Fixed delays after the 32 MHz edge that both closes LE and enables the '245. This is a **timing failure**: the latch can capture system-bus data as the bank. A GAL equation change fixes it, if the GAL has RWB (provision P1). |
| SPIKE N2: VIA write-data hold while the '245 is still on | −0.5 ns | **No, never.** | Set by the CPU's 10 ns write hold against the VIA's 10 ns need. The budget's VIA write-hold path assumes the bus floats instead. |
| SPIKE N3: hold paths between the two '74 packages, against the can's edge rate | not in the budget | **No. A slower can can make it worse.** | The Johnson counter's 2.0 ns hold and the bank latch's 1.7 ns hold don't depend on the clock period. Skew between the two '74 packages grows with a slower oscillator edge, and lower-frequency cans are specified with slower edges. |

**In short:** the owner's 30 MHz fallback is sound for the SRAM write. A 28 MHz can is the safer choice once board loads are counted (section 1b). Three hazards are fixed in time, and no oscillator fixes them: N1, N2 and N3. Two have schematic-stage provisions: P1 for N1 and P2 for N3. Path 1 and N2 are small, and the bench decides them.

## 1. The two pending paths

Times are counted from the CPU's PHI2 fall at its pin, as in the budget. T is `osc_period` and P = 4T is `phi2_period`.

### 1a. CPU '245 off before the CPU drives the bank byte

| Term | Value | Source | Scales with T? |
|---|---|---|---|
| `ff_skew`: FF_D against FF_A, same edge, same package | 1.5 ns | [inference] | no |
| `clk_skew`: '244 #1's outputs to the '245's /OE and to the CPU | 1.5 ns | [inference] | no |
| `act245_tdis`: /OE to outputs off | ≤ 11 ns | [TI-ACT245 p. 6] | no |
| **have:** the '245 has let go by | 14.0 ns | | no |
| `cpu_bank_drive_min`: earliest bank-byte drive | 10 ns | [inference]; WDC gives only tBAS ≤ 33 ns [WDC-816 p. 27] | no |

- **Margin:** 10 − 14.0 = **−4.0 ns at every frequency.** No term involves T or P. It would reach zero only if the CPU drove no sooner than 14 ns, or if the '245 let go within 11 ns of its /OE edge.
- **Why the guess is 10 ns.** It equals the CPU's read-data hold, tDHR ≥ 10 ns [WDC-816 p. 27]. A CPU that drove its own pins sooner would fight its own hold requirement [inference]. Figure 4-1 shows read data ending, then a gap, then BA0–BA7, but gives no time for the bank byte's start [WDC-816 p. 28].

**What happens if it is negative on the board:**
- **Only reads fight.** On a write the CPU already drives D0–D7 and the '245's A side is an input. On a read the '245 drives the CPU's side from the system bus until it lets go.
- **How long.** At most 14.0 − t ns, where t is when the CPU starts driving: 4 ns if t = 10 ns, and up to about 14 ns if the CPU drove at once [inference].
- **Who wins, and how much current.**
  - The ACT245 guarantees 24 mA at 0.44 V and 3.76 V, and 75 mA at 1.65 V and 3.85 V [TI-ACT245 p. 6].
  - The CPU guarantees only 3.2 mA sinking at 0.4 V and 0.7 mA sourcing at VDD − 0.4 V [WDC-816 p. 25].
  - So the '245 wins, and the current is whatever the CPU's output transistor passes into a near-short: probably tens of mA per bit [inference].
  - TI warns that contention can exceed maximum limits, and recommends at most 35 mA per output and 70 mA per package [TI-ACT245 p. 10]. Eight bits at once can pass the package limit for a few nanoseconds [inference].
  - The heat is negligible: about 30 mA × 4 ns × 4 differing bits × 8 MHz ≈ 4 mA on average [inference].
- **The bank latch can't capture a wrong bank.**
  - LE opens no sooner than `le_open_early` = T − 15.0 ns: 16.25 ns at 32 MHz [TI-AC74 p. 6; TI-AC244 p. 6]. The fight is over by 14.0 ns, so the latch is still shut. The gap is T − 29.0 ns: 2.25 ns at 32 MHz and 33.5 ns at 16 MHz, and it grows as the clock slows.
  - The latch keeps only what D0–D7 hold when LE falls at PHI2's rise. The bank byte is valid by tBAS ≤ 33 ns [WDC-816 p. 27], with 11.1 ns to spare at 32 MHz.
- **Ground bounce is the main risk.**
  - Up to eight outputs fight through the CPU's single VDD and VSS pins, 8 and 21 [WDC-816 p. 10]. At about 10 nH and 0.24 A in 2 ns, that is roughly 1 V [inference].
  - It starts at or after 10 ns, when the CPU's control inputs have finished their hold (tPCH ≥ 10 ns [WDC-816 p. 27]). RDY, IRQB and NMIB are already sampled.
  - PHI2 is low and stays low relative to a lifted VSS, so a false clock edge is unlikely [inference].
- **Verdict.** On reads, the fight is electrical stress and noise, not a timing failure. On writes the same event is a timing question, N2 (section 3b).
- **Not budgeted: the '245's DIR.** DIR's source isn't fixed in design.md. WDC's reference circuit takes it straight from R/WB [WDC-816 p. 44]. RWB can change from tAH ≥ 10 ns [WDC-816 p. 27], inside the '245's turn-off window of up to 14 ns. For up to 4 ns, the '245 could then reverse while still enabled [inference]. The rescue is the same as for path 1.

### 1b. SRAM write: data setup before WE rises

| Term | Value | Source | Scales with T? |
|---|---|---|---|
| WE rises: the final PHI2 fall plus `gal_tpd_min` | 4T + 3 ns | [MC-22V10 p. 5] | yes |
| Data at the SRAM: `rise` + tMDS + the '245 | 2T + 30 + 9 ns | [WDC-816 p. 27; TI-ACT245 p. 6] | yes, the 2T |
| **have** | 2T − 36 ns | | yes |
| **need:** tDW | 25 ns | [AM-SRAM p. 4] | no |
| Reserves: `clk_skew` and `phi2_duty_err` | 2.5 ns | [inference] | no |

- **Margin(f) = 2000 / f − 63.5 ns**, with f the oscillator frequency in MHz. It reaches **zero at 31.50 MHz**: +3.2 ns at 30 MHz, +7.9 at 28, +19.8 at 24 and +61.5 at 16.
- **If it is negative on the board:** the SRAM latches data on WE's rise, so late data store a wrong byte. That is silent corruption, depending on the data pattern and worst when hot. It is a timing failure, and a slower clock fixes it.
- **The board may be worse than the budget, so prefer 28 MHz to 30 MHz** [inference]:
  - **The system bus is loaded well past the '245's 50 pF test load** [TI-ACT245 p. 8]. The cited capacitances alone are:
    - three '245 ports at 15 pF typical [TI-ACT245 p. 6]: the CPU's, the I/O bus's and, if it is a '245, the slot's
    - two SRAMs at 8 pF [AM-SRAM p. 4]
    - the flash at 12 pF [MC-FLASH p. 12]
    - two VIAs at 5 pF [WDC-VIA p. 38]

    That is 83 pF before the traces and the probe header.
  - **How much that slows the '245.** TI gives no derating. Atmel's typical curve for the 22V10 is about +1.7 ns per 50 pF over its own 50 pF test load [MC-22V10 p. 12]. Applied to the '245, it gives about +1.2–1.8 ns [inference].
  - **WE drives one SRAM pin** (6 pF [AM-SRAM p. 4]), far below the GAL's 50 pF test load [MC-22V10 p. 6]. Its minimum delay can be up to about 1.5 ns shorter than the cited 3 ns [MC-22V10 p. 12; inference that the minimum moves like the typical].
  - **Together:** the 30 MHz margin could fall from 3.2 ns to about 0–2 ns. The 28 MHz margin stays at about 5–6 ns.

## 2. The sweep

Margins in ns, with every reserve the budget takes. "fixed" means the margin is the same at every frequency. The rows marked SPIKE are added in this spike and aren't in the budget (section 3).

| Path (oscillator frequency →) | 32 MHz | 30 MHz | 28 MHz | 24 MHz | 20 MHz | 16 MHz | With a slower clock |
|---|---|---|---|---|---|---|---|
| Bank latch: bank byte held until LE falls | 1.7 | 1.7 | 1.7 | 1.7 | 1.7 | 1.7 | fixed |
| Bank latch: bank byte set up before LE falls | 11.1 | 15.3 | 20.0 | 31.9 | 48.6 | 73.6 | grows |
| LE and '245-enable flip-flops: RDY settled before the edge that makes PHI2 fall | 26.0 | 30.2 | 34.9 | 46.8 | 63.5 | 88.5 | grows |
| LE and '245-enable flip-flops: D settled before the next 32 MHz edge | 10.2 | 12.3 | 14.7 | 20.7 | 29.0 | 41.5 | grows |
| Johnson counter: D settled before the next 32 MHz edge | 17.8 | 19.8 | 22.2 | 28.2 | 36.5 | 49.0 | grows |
| Johnson counter: D held after the 32 MHz edge | 2.0 | 2.0 | 2.0 | 2.0 | 2.0 | 2.0 | fixed |
| LE and '245-enable flip-flops: D held after the 32 MHz edge | 5.0 | 5.0 | 5.0 | 5.0 | 5.0 | 5.0 | fixed |
| Decode valid before the wait-state GAL's clock in T1 | 3.5 | 5.6 | 8.0 | 14.0 | 22.3 | 34.8 | grows |
| RDY at the CPU reaches VDD x 0.8 before tPCS | 25.7 | 29.8 | 34.6 | 46.5 | 63.2 | 88.2 | grows |
| CPU '245 on before read data are due | 36.5 | 40.7 | 45.4 | 57.3 | 74.0 | 99.0 | grows |
| CPU '245 off before the CPU drives the bank byte | -4.0 | -4.0 | -4.0 | -4.0 | -4.0 | -4.0 | fixed |
| Read data held at the CPU after PHI2 falls | 8.5 | 8.5 | 8.5 | 8.5 | 8.5 | 8.5 | fixed |
| SRAM read: address to data at the CPU | 4.0 | 10.3 | 17.4 | 35.3 | 60.3 | 97.8 | grows |
| SRAM read: OE to data at the CPU | 21.5 | 27.8 | 34.9 | 52.8 | 77.8 | 115.3 | grows |
| SRAM write: address setup before WE falls | 17.5 | 19.6 | 22.0 | 28.0 | 36.3 | 48.8 | grows |
| SRAM write: address valid to the end of the write | 31.0 | 37.3 | 44.4 | 62.3 | 87.3 | 124.8 | grows |
| SRAM write: WE pulse width | 10.5 | 14.7 | 19.4 | 31.3 | 48.0 | 73.0 | grows |
| SRAM write: data setup before WE rises | -1.0 | 3.2 | 7.9 | 19.8 | 36.5 | 61.5 | grows |
| SRAM write: data hold after WE rises | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | 11.0 | fixed |
| SRAM write: A0-A15 held after WE rises | 1.0 | 1.0 | 1.0 | 1.0 | 1.0 | 1.0 | fixed |
| SRAM write: bank address held until WE rises | 9.4 | 11.5 | 13.9 | 19.9 | 28.2 | 40.7 | grows |
| Flash read | 99.1 | 113.6 | 130.3 | 172.0 | 230.3 | 317.8 | grows |
| Flash write: WE pulse width | 79.0 | 87.3 | 96.9 | 120.7 | 154.0 | 204.0 | grows |
| Flash write: data setup before WE rises | 46.5 | 54.8 | 64.4 | 88.2 | 121.5 | 171.5 | grows |
| Flash write: data hold after WE rises | 52.0 | 56.2 | 60.9 | 72.8 | 89.5 | 114.5 | grows |
| VIA select set up before PHI2 rises | 12.5 | 16.7 | 21.4 | 33.3 | 50.0 | 75.0 | grows |
| VIA register select and RWB set up through the 16V8 | 12.5 | 16.7 | 21.4 | 33.3 | 50.0 | 75.0 | grows |
| VIA read: data at the CPU | 21.0 | 25.2 | 29.9 | 41.8 | 58.5 | 83.5 | grows |
| VIA write: data setup before PHI2 falls | 11.0 | 15.2 | 19.9 | 31.8 | 48.5 | 73.5 | grows |
| VIA write: data hold after PHI2 falls | 8.5 | 8.5 | 8.5 | 8.5 | 8.5 | 8.5 | fixed |
| VIA register select and RWB held after PHI2 falls | 1.5 | 1.5 | 1.5 | 1.5 | 1.5 | 1.5 | fixed |
| VIA chip select held after PHI2 falls | 1.5 | 1.5 | 1.5 | 1.5 | 1.5 | 1.5 | fixed |
| I/O latch: selects set up before /HOLD closes it | 5.5 | 7.6 | 10.0 | 16.0 | 24.3 | 36.8 | grows |
| UART read: data at the CPU | 153.0 | 169.7 | 188.7 | 236.3 | 303.0 | 403.0 | grows |
| UART strobe width, write | 100.5 | 113.0 | 127.3 | 163.0 | 213.0 | 288.0 | grows |
| UART address and select set up before the strobe | 47.0 | 53.3 | 60.4 | 78.3 | 103.3 | 140.8 | grows |
| UART write: data setup before /IOWR rises | 153.5 | 166.0 | 180.3 | 216.0 | 266.0 | 341.0 | grows |
| UART write: data hold after /IOWR rises | 37.0 | 41.2 | 45.9 | 57.8 | 74.5 | 99.5 | grows |
| UART write: address and select hold after /IOWR rises | 99.0 | 107.3 | 116.9 | 140.7 | 174.0 | 224.0 | grows |
| UART read: address and select hold after /IORD rises | 36.5 | 40.7 | 45.4 | 57.3 | 74.0 | 99.0 | grows |
| RTC strobe width, write | 30.5 | 43.0 | 57.3 | 93.0 | 143.0 | 218.0 | grows |
| RTC select set up before the strobe | 42.0 | 48.3 | 55.4 | 73.3 | 98.3 | 135.8 | grows |
| RTC read: data at the CPU | 93.0 | 109.7 | 128.7 | 176.3 | 243.0 | 343.0 | grows |
| RTC write: data setup before /IOWR rises | 68.5 | 81.0 | 95.3 | 131.0 | 181.0 | 256.0 | grows |
| RTC write: data hold after /IOWR rises | 52.0 | 56.2 | 60.9 | 72.8 | 89.5 | 114.5 | grows |
| RTC index set up before AS falls | 138.5 | 151.0 | 165.3 | 201.0 | 251.0 | 326.0 | grows |
| RTC index held after AS falls | 42.0 | 46.2 | 50.9 | 62.8 | 79.5 | 104.5 | grows |
| RTC AS width | 120.5 | 133.0 | 147.3 | 183.0 | 233.0 | 308.0 | grows |
| VDP ~CSW width | 105.5 | 126.3 | 150.1 | 209.7 | 293.0 | 418.0 | grows |
| VDP MODE set up before ~CSW falls | 55.0 | 63.3 | 72.9 | 96.7 | 130.0 | 180.0 | grows |
| VDP write: data setup before ~CSW rises | 193.5 | 214.3 | 238.1 | 297.7 | 381.0 | 506.0 | grows |
| VDP write: data hold after ~CSW rises | 22.0 | 26.2 | 30.9 | 42.8 | 59.5 | 84.5 | grows |
| VDP read: data at the CPU | 188.0 | 213.0 | 241.6 | 313.0 | 413.0 | 563.0 | grows |
| CF strobe width, 8-bit write | 78.0 | 103.0 | 131.6 | 203.0 | 303.0 | 453.0 | grows |
| CF address and -CE set up before the strobe | 53.5 | 64.0 | 75.9 | 105.6 | 147.3 | 209.8 | grows |
| CF write: data setup before -IOWR rises | 358.5 | 387.7 | 421.0 | 504.3 | 621.0 | 796.0 | grows |
| CF write: data hold after -IOWR rises | 22.0 | 26.2 | 30.9 | 42.8 | 59.5 | 84.5 | grows |
| CF write: address hold after -IOWR rises | 99.0 | 107.3 | 116.9 | 140.7 | 174.0 | 224.0 | grows |
| CF read: address hold after -IORD rises | 36.5 | 40.7 | 45.4 | 57.3 | 74.0 | 99.0 | grows |
| CF read: data at the CPU | 13.0 | 13.0 | 13.0 | 13.0 | 13.0 | 13.0 | fixed |
| CF cycle time, two back-to-back loads | 398.5 | 465.2 | 541.4 | 731.8 | 998.5 | 1398.5 | grows |
| Slot ROM read: time left for the cartridge | 40.1 | 54.6 | 71.3 | 113.0 | 171.3 | 258.8 | grows |
| Slot ROM read after an I/O access: time left for the cartridge | 20.5 | 33.0 | 47.3 | 83.0 | 133.0 | 208.0 | grows |
| Slot I/O read: time left for the cartridge after /IOSEL | 67.0 | 87.8 | 111.6 | 171.2 | 254.5 | 379.5 | grows |
| Slot I/O read: address held after /IOSEL rises | 29.0 | 33.2 | 37.9 | 49.8 | 66.5 | 91.5 | grows |
| Slot I/O write: data setup before /IOSEL rises | 52.5 | 69.2 | 88.2 | 135.8 | 202.5 | 302.5 | grows |
| Slot I/O write: data hold after /IOSEL rises | 4.5 | 8.7 | 13.4 | 25.3 | 42.0 | 67.0 | grows |
| Slot /WAIT set up at the wait-state GAL | 5.0 | 5.0 | 5.0 | 5.0 | 5.0 | 5.0 | fixed |
| Slot /WAIT released and risen through its pull-up | 8.6 | 8.6 | 8.6 | 8.6 | 8.6 | 8.6 | fixed |
| SPIKE N1: CPU '245 drives D0-D7 only after the bank latch's hold (read) | -7.3 | -7.3 | -7.3 | -7.3 | -7.3 | -7.3 | fixed |
| SPIKE N1b: as N1, '245 enabled one osc period after PHI2 rises on reads (GAL change) | 23.9 | 26.0 | 28.4 | 34.4 | 42.7 | 55.2 | grows |
| SPIKE N1c: '245 on before read data are due, with the N1b change | 5.2 | 7.3 | 9.7 | 15.7 | 24.0 | 36.5 | grows |
| SPIKE N2: VIA write data hold if the '245 is still on when the CPU's pins change | -0.5 | -0.5 | -0.5 | -0.5 | -0.5 | -0.5 | fixed |
| SPIKE N2s: SRAM write data hold, same case | 2.0 | 2.0 | 2.0 | 2.0 | 2.0 | 2.0 | fixed |

**What the sweep shows:**
- **No path shrinks as the clock slows.** Every path that involves P or T grows.
- **Thirteen budget paths are fixed in time**, and no oscillator changes them:

  | Path | Margin |
  |---|---|
  | CPU '245 off before the bank byte | −4.0 |
  | SRAM A0–A15 held after WE rises | 1.0 |
  | VIA register-select and RWB hold | 1.5 |
  | VIA chip-select hold | 1.5 |
  | Bank latch held until LE falls | 1.7 |
  | Johnson counter D held | 2.0 |
  | LE and '245-enable flip-flops' D held | 5.0 |
  | Slot /WAIT set up | 5.0 |
  | Read data held at the CPU | 8.5 |
  | VIA write-data hold | 8.5 |
  | Slot /WAIT released | 8.6 |
  | SRAM write-data hold | 11.0 |
  | CF read data at the CPU | 13.0 |

  The spike's N1 and N2 are fixed too.
- **Nothing else assumes 8 MHz.**
  - The wait-state counts are counts of cycles, so every waited access gets longer in proportion.
  - The only oscillator-period offsets are `le_open_early` and `le_open_late`, and LE's one-period width. All of them grow.
  - `phi2_duty_err`, `clk_skew` and `ff_skew` are fixed in ns, so they cost less of each cycle at a slower clock.
- **The SRAM read is the next-thinnest path that a slower clock fixes:** 3 × T − 89.7 ns, which reaches zero at 33.4 MHz. The decode before the wait-state GAL's clock, at 3.5 ns, also grows.

## 3. Where slew and edge rates enter

**Explicitly in the budget:** only RDY's RC through 470 Ω, and /WAIT's RC through its 1 kΩ pull-up. Both have `ln()` terms.

**Hidden inside the datasheet figures:**

| Part | Test load | Test input edge | Reference level | Source |
|---|---|---|---|---|
| SN74ACT245 | 50 pF, 500 Ω | ≤ 2.5 ns | 1.5 V in, 50% VCC out; tPZ/tPHZ measured to 0.3 V of the rail | [TI-ACT245 p. 8] |
| SN74AC74 | 50 pF | ≤ 2.5 ns | 50% VCC | [TI-AC74 p. 7] |
| ATF22V10C | 50 pF, 300 Ω / 390 Ω | 0–3 V | 1.5 V | [MC-22V10 p. 6] |
| AS6C4008 | 30 pF + 1 TTL | 3 ns | 1.5 V | [AM-SRAM p. 4] |
| W65C816S | 35 pF | — | 50% VDD | [WDC-816 pp. 27–28] |

What that means on this board:
- **Heavy nets have longer maximum delays.** The system bus carries 83+ pF (section 1b). The CPU's A0–A3 drive two SRAMs, the flash, up to three GALs and two or three '573s, at 6–8 pF each [AM-SRAM p. 4; MC-22V10 p. 6], against the CPU's 35 pF test load and its weak drivers [WDC-816 pp. 25, 27]. That thins setup paths, such as the SRAM read, the SRAM write and the decode before the wait-state GAL's clock. A slower clock fixes all of them.
- **Light nets have shorter minimum delays than cited.** These are the CPU's side of D0–D7, each '244 output with its one load, LE, WE and the VIA selects. The cited minimums are at 50 pF, and Atmel's curve shows about 1.7 ns less delay at 0 pF than at 50 pF [MC-22V10 p. 12]. That thins the fixed hold paths, which no clock fixes. Examples are the VIA holds at 1.5 ns, the bank latch at 1.7 ns and N1 [inference].
- **Different reference levels turn edge rate into time.** The CPU and the AC parts are timed at 50% of VDD; the ACT, ABT, GAL and SRAM inputs at 1.5 V. With a 2 ns edge, that 1 V difference is worth about 0.5 ns on each crossing between families [inference].
- **The tPHZ and tPLZ figures include a little of their test load's RC.** In the circuit there is no pull resistor, so "off" means the driver has stopped. This makes little difference [inference].

### 3a. The oscillator can against the 74AC74

- **The input-transition rate is no problem.** The 74AC74 allows up to 8 ns/V [TI-AC74 p. 4]. A 5 V HCMOS can with 10 ns edges (10–90%, 4 V) is 2.5 ns/V. Every HCMOS can in section 6 meets the limit by at least 3 times. The 40 ns edges that Abracon allows below 2 MHz [inference; web: Abracon ACH, rev 09.24.15] would not, but no one would fit such a can. **By the datasheet, a slower HCMOS can won't double-clock the counter.**
- **The output level is a problem with TTL-output cans.**
  - TTL cans guarantee only VOH ≥ 2.4 V. Examples: the ECS-100X, 2.4 V at 1 mA [inference; web: ECS-100X], and the Fox F1100E [inference; web search].
  - The 74AC74 needs VIH ≥ 3.15 V at VCC = 4.5 V [TI-AC74 p. 4].
  - **Fit only cans specified for HCMOS levels** (VOH ≥ 0.9 VCC or ≥ 4.5 V).
- **N3, the real edge-rate hazard: skew between the two '74 packages.**
  - The Johnson counter crosses packages: FF_A is in '74 #1 and FF_C in '74 #2 (design D1). Each package switches somewhere between VIL = 1.35 V and VIH = 3.15 V [TI-AC74 p. 4].
  - On a sloped oscillator edge, two packages can therefore see the same edge up to 1.8 V × (edge time / 4 V) apart:

    | Edge (10–90%) | Worst-case skew | Johnson hold left (2.0 ns) | Bank-latch hold left (1.7 ns) |
    |---|---|---|---|
    | 5 ns | 2.25 ns | −0.25 | −0.55 |
    | 8 ns | 3.6 ns | −1.6 | −1.9 |
    | 10 ns | 4.5 ns | −2.5 | −2.8 |

  - These assume the two packages' thresholds sit at opposite ends of the window. That is the budget's absolute-limits method, and it is pessimistic. If their real thresholds lie within about 0.6 V of each other, a 10 ns edge still costs about 1.5 ns [inference].
  - The 74AC74's timing figures are also characterized only with input edges of 2.5 ns or less [TI-AC74 p. 7].
  - **Lower-frequency cans are specified with slower edges:**
    - CTS MXO45: ≤ 10 ns at 1–20 MHz, ≤ 8 ns at 20–80 MHz [inference; web: CTS 008-0258-0 Rev. M p. 2]
    - Abracon ACH: ≤ 10 ns at 2–24 MHz, ≤ 5 ns above [inference; web: Abracon ACH]
  - **So a 16–24 MHz can from these families can make these fixed holds worse than the 32 MHz can does.** This is exactly the owner's worry.
- **What a hold failure looks like.** If FF_C sees FF_A's new Q1 on the same edge, the counter goes 00 → 11 and skips 10. Then PHI2 is high for one oscillator period: about 31 ns at 32 MHz, below the CPU's tPWH ≥ 35 ns [WDC-816 p. 27]. The ring has no illegal states, so it recovers, but that bus cycle is corrupt. Systematic skew would corrupt every cycle [inference].
- **Rescue:** provision P2.

### 3b. D0–D7's turnaround at PHI2's fall, and at its rise

- **At the fall, reads:** path 1 (section 1a), and DIR if it comes from RWB.
- **At the fall, writes: SPIKE N2.**
  - The CPU guarantees write data for tDHW ≥ 10 ns [WDC-816 p. 27]. Its pins may then change to the bank byte. If the '245 is still on, which it may be until 14.0 ns, the change reaches the system bus after at least 1 ns more [TI-ACT245 p. 6].
  - The VIA needs tHW ≥ 10 ns after its own PHI2 falls [WDC-VIA p. 43]. That leaves 10 + 1 − 10 = +1.0 ns, and **−0.5 ns** after `clk_skew`.
  - The budget's "VIA write: data hold" uses `max(act245_tdis_min - ff_skew, bus_float_hold)` = 20 ns. That takes the better of two cases that exclude each other: the '245 off before the CPU's pins change, or still on. The worst case is the minimum.
  - The SRAM's version of N2 passes with 2.0 ns, because WE rises within 7.5 ns.
  - On the board the system bus is heavy, so the '245's real minimum delay is above 1 ns, which helps [inference].
- **At the rise, reads: SPIKE N1.** This is new, and it is the most serious finding.
  - The same 32 MHz edge, E2, makes PHI2 rise, closes LE through FF_B in '74 #2, and enables the '245 through FF_D in '74 #1 and '244 #1 (design D3).
  - **When the '245 can drive.** The '245 can drive the CPU's side of D0–D7 from E2 + 2.5 + 1 + 1.5 = 5.0 ns. These are the minimums of the '74's tPHL, the '244's delay and the '245's tPZH and tPZL [TI-AC74 p. 6; TI-AC244 p. 6; TI-ACT245 p. 6].
  - **When the latch is done with its inputs.** The bank latch, whose inputs share that net, closes as late as E2 + 10.5 ns and needs 1.8 ns of hold: E2 + 12.3 ns [TI-AC74 p. 6; TI-ABT573 p. 5].
  - **Margin:** 5.0 − 12.3 = **−7.3 ns by absolute limits, at every frequency.**
  - **The '245 wins the fight**, because the CPU is much weaker (section 1a). So the latch can take a system-bus bit as a bank bit, and the read goes to the wrong bank. That is a timing failure, not just stress.
  - **With typical figures it passes** by about 8 ns: the '74 at 6 ns, the '244 at 5 and the '245 at 5–5.5 [TI-AC74 p. 6; TI-AC244 p. 6; TI-ACT245 p. 6]. So the first board will probably work, but the budget's own method says it may not.
  - WDC's reference circuit drives the latch's E and the '245's /CE from one inverter, so its two edges track [WDC-816 p. 44]. PC816 splits them across two packages.
- **At the rise, reads: a further fight, on top of path 1.** The CPU holds the bank byte for tBH ≥ 10 ns after PHI2 rises [WDC-816 p. 27]. The '245 typically turns on about 5 ns after PHI2 rises. So with typical figures, every read cycle has a fight of 5 ns or more at PHI2's rise. That is likely longer, and more certain, than path 1's fight at the fall. The design's risk list covers only the fall.
- **The fix for both read cases at the rise is a GAL change** (provision P1). On reads only, enable the '245 one oscillator period after PHI2 rises. FF_D's D input becomes `RDY · (Q2 + /Q1 · RWB)` in place of `Q2 · RDY` [inference]. The sweep's results for this change:
  - **N1b, the latch's hold:** +23.9 ns at 32 MHz. The margin is T − 7.3 ns.
  - **N1c, the '245 on before read data are due:** +5.2 ns at 32 MHz, against 36.5 ns now. It grows by T per ns.
  - **The VIA read** becomes limited by the enable, with the same 5.2 ns.
  - **The SRAM read is unchanged**, because its data arrive later than the enable.
  - **Writes are unchanged.**
  - **Without RWB.** Delaying the enable for writes too would cut the SRAM write's setup to T − 38 ns. That works only with a can of 26 MHz or less.

### 3c. `bus_float_hold` and the read-data hold

- **Read-data hold, 8.5 ns, fixed.** After PHI2 falls, the CPU's side of D0–D7 is driven by the '245 with read data until it lets go, which is at least 1 ns after its /OE edge [TI-ACT245 p. 6]. After that, the net holds its level on its own capacitance.
  - The leakage is tiny: the '245's IOZ ≤ ±5 µA [TI-ACT245 p. 6] and the CPU's ±0.2 µA [WDC-816 p. 25] hold 25 pF for microseconds.
  - On rev 2, a floating bus kept its level for a few microseconds [measured: rev 2, 2026-12-14, as recorded in design D9].
  - Only the CPU's own bank byte can disturb it, and that would contradict its own tDHR [inference]. Crosstalk from address edges is the residual risk. It is set by edge rate and layout, not by the clock.
  - **The 20 ns figure is conservative for this path.**
- **Write-data holds.** The same `max()` is wrong for write-data holds (N2 above). For those, the case that decides is the '245 still being on, not the bus floating.
- **None of this depends on the clock.** The float time that matters is 10 ns after the edge at any frequency.
- **The system bus floats for longer at slower clocks.** With the '245 off, it floats through PHI2's low phase: P/2, 125 ns at 4 MHz. That is far inside the microseconds measured, and nothing samples it then.

### 3d. Other paths locked to one edge with thin margins

All of these are fixed, so a slower clock doesn't help them:
- **Bank latch held until LE falls, 1.7 ns.**
  - It also loses N3's skew between the '74 packages (section 3a).
  - It also loses the shorter real minimums of the '74 and '244 on their light loads (section 3).
  - It is helped by the CPU's PHI2 resistor delay.
  - Rescues: P2, and the P4 knob.
- **VIA register-select, RWB and chip-select holds, 1.5 ns.**
  - They rest on the GAL's 3 ns minimum at 50 pF [MC-22V10 p. 5]. Each select drives two VIAs at 5 pF each [WDC-VIA p. 38], so at that light load the real minimum may be about 1 ns less [MC-22V10 p. 12; inference].
  - Rescues: P4 or P5.
- **SRAM A0–A15 held after WE rises, 1.0 ns.** WE's light load makes its maximum delay shorter, which helps. The CPU's heavily loaded address lines hold longer, which also helps [inference]. Probably fine.
- **Johnson counter and LE/'245 flip-flops: D held, 2.0 and 5.0 ns.** See N3.
- **Slot /WAIT set up and released, 5.0 and 8.6 ns.** These are the cartridge's contract, in ns. They scale with nothing, by design.
- **Not budgeted: an I/O read followed by an SRAM fetch.**
  - The I/O '245 can drive the system bus until about 20 ns after the PHI2 fall: the GAL, plus tdis, plus skew [MC-22V10 p. 5; TI-ACT245 p. 6].
  - The SRAM can be driving from 13 + 5 = 18 ns: tAH, the GAL's minimum, then tOLZ [WDC-816 p. 27; MC-22V10 p. 5; AM-SRAM p. 4].
  - That is a fight of up to about 2 ns on the system-bus side. It is electrical only, because the CPU's '245 is off then [inference].
- **Not budgeted: cartridge RAM written under PHI2.**
  - The slot's PHI2 comes through '244 #2, the CPU's through '244 #1. By absolute limits they can be up to 6.5 ns apart [TI-AC244 p. 6].
  - Data at the slot change no sooner than 10 + 1 + 1 ns, through two buffers [WDC-816 p. 27; TI-ACT245 p. 6; TI-AC244 p. 6]. That leaves about +5 ns before the cartridge's own needs [inference].
  - The `expansion-slot` spec promises this case, so the budget should carry it.

## 4. Rescue provisions for what a slower clock can't fix

These are ordered by what each buys against what it costs. Each is a recommendation; the owner decides. Each provision that changes a path would need a budget path before it is adopted.

- **P1. Give the GAL that makes FF_D's D input an RWB input.** This makes N1's fix (section 3b) a reprogram.
  - The I/O decode GAL makes that input today (design D1, D3). Its pins are tight, and design.md's fallback moves the two AND terms to a 74AC08. **That fallback would rule this fix out.**
  - If the I/O GAL has no spare input, put the clock terms (LE's D and FF_D's D, from Q1, Q2, RDY and RWB) in a small 16V8 of their own. The path "D settled before the next 32 MHz edge" keeps its 10.2 ns, because the delay is still one GAL [MC-16V8C p. 5].
  - Cost: one wire, or one 20-pin socket.
- **P2. Make the counter's edge independent of the can.**
  - (a) Buy only HCMOS cans, preferably with edges of 5 ns or less at the chosen frequency (section 6).
  - (b) Put a buffer between the can and the four '74 clock inputs: a spare channel of '244 #2 (design D1 lists spares), selected by one of two 0 Ω positions, with a direct bypass in the other. One fast output then clocks both packages. At about 2 ns into four 3 pF inputs [TI-AC74 p. 5], N3's worst-case skew drops below 1 ns [inference]. The '244's input accepts the can's edge, up to 8 ns/V [TI-AC244 p. 4]. A 74AC14 Schmitt buffer would also tolerate slow edges, but it is another package, and its datasheet isn't in the repo [inference].
  - (c) Fit a series-resistor position at the can's output: 0 Ω or 22–33 Ω.
  - (d) Wire the socket for both can sizes. In a DIP-14 socket, tie pins 4 and 7 to ground and pins 8 and 11 to the clock net. Then a full-size can (pins 1, 7, 8 and 14) and a half-size can seated at the top (its pins 1, 4, 5 and 8 land on socket pins 1, 4, 11 and 14) both work [inference; pinouts from web: CTS 008-0258-0 Rev. M p. 4; ECS-2100; Abracon ACH].
- **P3. Series-resistor positions on the CPU's D0–D7.** Put eight axial positions between the node shared by the CPU and the bank latch and the '245's A side, and fit 0 Ω links.
  - Keep the bank latch's inputs on the CPU side.
  - About 47–100 Ω would limit the current of path 1's fight and the fight at the rise toward TI's 35 mA per output [TI-ACT245 p. 10].
  - Cost: about 0.69 × R × 25 pF of delay on every read and write, 0.8–1.7 ns. At 32 MHz that thins the SRAM read (4.0 ns) and write (−1.0 ns). At 28 MHz the write keeps about 6 ns and the read about 16 ns [inference].
  - **They don't fix N1.** By the CPU's guaranteed drive [WDC-816 p. 25], the CPU wins at the latch only with 400–650 Ω, which only a much slower clock could afford [inference]. They are for stress, not timing.
  - The 6502.org forum reports this contention, and suggests a faster-disabling '245 such as the ABT245 [inference: search summary of forum.6502.org topic t=2438, not read]. ABT outputs are TTL-level, at least 2.5 V at −3 mA on the ABT573 [TI-ABT573 p. 4]. The CPU needs 0.8 × VDD on D0–D7 [WDC-816 p. 25], so an ABT245 is not a datasheet-clean swap. Its datasheet isn't in the repo.
- **P4. A delay knob on the CPU's PHI2.** Keep the CPU's PHI2 series resistor an easily changed through-hole part, and add an unfitted capacitor position to ground at the CPU's PHI2 pin.
  - **What it buys.** Delaying the CPU's clock by d adds d to path 1, N2, the VIA holds and the bank latch hold. It takes d from setups that a slower clock repays: the SRAM write, the decode before the wait-state GAL's clock, the VIA select setup and the bank byte's setup.
  - **Its limit.** The CPU needs PHI2 rise and fall times of 5 ns or less [WDC-816 p. 27], so 2.2 × R × C ≤ 5 ns, which caps d at about 1.5 ns. The VIA has the same limit [WDC-VIA p. 43].
  - This is a bench knob, not a design fix [inference].
- **P5. Optional 0 Ω positions on the VIAs' CS1, CS2B, RS0–RS3 and RWB.** A resistor there delays both edges. Each 0.7 ns or so of hold costs the same off the 12.5 ns select setup, which a slower clock repays [inference].
- **P6. Probes.** The probe header already carries LE, D0–D7, PHI2 and RDY (system-bus spec). Add:
  - the CPU '245's /OE and DIR
  - a test point on the oscillator after any buffer, and on Q2

  Then path 1, N1 and N3 can be measured in the `board-bring-up` change.
- **P7. No hardware: firmware follows the fitted can.** At boot the BIOS can time PHI2 against the DS12885's periodic-interrupt flag, which runs from its own crystal [MX-RTC pp. 15, 19; design D11]. It then scales the beep, the tick and any delay loops [inference].
- **Stock.** Buy HCMOS cans at 28 MHz and 24 MHz along with the 32 MHz and 30 MHz ones.

## 5. The spec's claim: "A slower oscillator is always safe"

`openspec/specs/system-bus/spec.md` requires that a slower oscillator lower PHI2 "with no other hardware change, and every bus timing SHALL still meet its datasheet." **That is not true as written.**
- **The direction is right.** In the budget, no path shrinks as the clock slows (section 2).
- **Some paths fail at every frequency, so "still meets" doesn't hold:**
  - path 1, −4.0 ns, pending
  - N1, −7.3 ns by absolute limits
  - N2, −0.5 ns
- **The swap itself can change the hardware:**
  - A lower-frequency can of the same family may have edges twice as slow: 10 ns against 5 ns for the Abracon ACH below 24 MHz. That shrinks the fixed holds between the '74 packages (N3).
  - A TTL-output can would fail the 74AC74's VIH (section 3a).
- **The half-speed scenario.** "16 MHz → 4 MHz passes self-test" holds for every path that the clock scales. It depends on the fixed paths passing at 32 MHz first.
- **A possible rewording, for the owner:** "A slower HCMOS oscillator, with edges no slower than the standard can's, SHALL NOT reduce any margin in the timing script, and the fixed-time paths SHALL pass at the standard clock."

**Beyond the bus,** briefly:
- **The VIA timers** (the beep and a T1 tick) scale with PHI2, as the spec says. P7 or a configuration switch corrects them.
- **VIA 2's shift register under T2** shifts at a rate set by PHI2 [WDC-VIA p. 24]. A slower clock only slows the AVR's SPI input. An SPI slave has no minimum rate [inference; the ATmega4809 datasheet isn't in the repo]. The 20 µs byte spacing comes from delay loops, which only get longer.
- **Delay loops tuned at 8 MHz** get longer. That is safe for every minimum spacing: VDP-7's 2–8 µs, the UART's 425 ns and the CF's 600 ns. The one maximum-type deadline found is reading the RTC within 244 µs of the update window [MX-RTC p. 15]. That is met easily at 4 MHz [inference]. CF timeouts just take longer to give up.
- **Own clocks.** The VDP runs from its own 10.738635 MHz crystal (VDP-3, `vdp/hardware.md`). The RTC uses a 32.768 kHz crystal [MX-RTC p. 8; design D11]. The AVR uses its internal oscillator (design D13). Rev 2's UART used its own 1.8432 MHz can (`uart/hardware.md`); PC816's UART clock isn't yet stated in design.md. None of them depends on PHI2.
- **Throughput, not correctness.** At 4 MHz, the UART at 115,200 baud leans on flow control. The AVR's 1–10 µs NMI pulse stays visible down to about 1 MHz PHI2 [inference].

**Found while checking levels (outside the brief).** The W65C22S needs VIH ≥ 0.8 × VDD on all inputs [WDC-VIA p. 38]. Its CS1, CS2B, RS0–RS3 and RWB come from GALs (design D12), which guarantee only VOH ≥ 2.4 V at −4 mA [MC-16V8C p. 4; MC-22V10 p. 4]. The design lifted RDY to CMOS levels for the same reason (D3), but not these lines. Light CMOS loads usually pull a GAL's output near VCC, but the datasheet doesn't promise it [inference]. This needs an answer before layout.

## 6. Oscillator cans: 5 V, through-hole, HCMOS

None of these datasheets is in `parts/` yet. Treat the figures as `[inference]` until they are stored and keyed. Check stock at the exact frequency.

| Can | Package | Supply | Output high | Rise and fall, 10–90% | Status | Source |
|---|---|---|---|---|---|---|
| CTS MXO45 | DIP-14, full size | 4.5–5.5 V | ≥ 0.9 VCC (CMOS load); −16 mA at 3.9 V | ≤ 10 ns at 1–20 MHz; ≤ 8 ns at 20–80 MHz (30 pF) | not recommended for new designs, still sold | web: CTS 008-0258-0 Rev. M pp. 1–2 |
| CTS MXO45HS | DIP-8, half size | as MXO45 | as MXO45 | as MXO45 | as MXO45 | same |
| ECS-2100 | DIP-8, half size | 5.0 V ± 0.25 V | ≥ 4.5 V at −16 mA | ≤ 5 ns, 1–150 MHz | some variants listed NRND by distributors | web: ECS-2100 Series datasheet |
| Abracon ACH | DIP-8, half size | 4.5–5.5 V | ≥ 0.9 Vdd | ≤ 10 ns at 2–24 MHz; ≤ 5 ns at 24.001–200 MHz (15 pF) | active at revision 09.24.15 | web: Abracon ACH, revised 09.24.15 |
| Abracon ACO | DIP-14, full size | 5 V ± 10% | ≥ 0.9 Vdd | ≤ 10 ns below 24 MHz; ≤ 5 ns from 24 MHz (levels not stated) | — | web: third-party copy of the ACO sheet; confirm with Abracon's |
| **Avoid:** ECS-100X, Fox F1100E | DIP-14 | 5 V | TTL: ≥ 2.4 V at 1 mA | ≤ 10 ns, but 0.4–2.4 V | — | web: ECS-100X datasheet; Fox F1100E search |

- **For the fallback frequencies:**
  - The **ECS-2100** keeps 5 ns edges at every frequency, so it best preserves N3's margins.
  - The **ACH and ACO** keep 5 ns edges only above 24 MHz, so a 28 MHz or 30 MHz part is fine. At 24 MHz and below, their edges are allowed 10 ns.
  - The **CTS MXO45** allows 8 ns above 20 MHz and 10 ns at 20 MHz and below.
- **Every flip-flop uses only the rising edge**, so the cans' 45–55% duty cycle doesn't matter (design D1).

## Limits of this spike

- The figures that decide path 1, N1 and N3 on a real board are the CPU's earliest bank drive, the '245's real enable time, and the thresholds of the two '74 packages. They can only be measured. The `board-bring-up` change should add them.
- The 6502.org threads weren't read, because the site didn't answer. Their practice on bus contention and series-resistor values is unconfirmed here.
- Datasheets not in the repo: SN74ABT245B, 74AC14, ATmega4809, and the oscillator cans above.
- The budget should carry N1, N2, N3's skew between the '74 packages, and the corrected write-hold paths, if the owner agrees. This spike didn't edit `checks/`.
