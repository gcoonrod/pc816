# Design: harden the clock and bus timing

**Status:** approved by the owner on 2026-12-18 [decided: owner, 2026-12-18]. The approval covers the design, the timing budget and the `system-bus` spec delta, with the additions made while applying it. The same day the owner decided P1–P6, the level fixes (D7), the CPU '245's DIR (D2), the oscillator stock (D8) and the probe header's PHI2 (D5) [decided: owner].

Source tags follow `docs/vdp-uart-guide/README.md`. Keys are in `parts/sources.md` and the guide's `sources.md`. "Arch D*n*" means decision D*n* of the archived architecture design, [define-system-architecture/design.md](../archive/2026-12-18-define-system-architecture/design.md). "The spike" means [research/2026-12-18-slow-clock-spike.md](../../../research/2026-12-18-slow-clock-spike.md).

## Context

See [proposal.md](proposal.md) for why this change exists. What shapes the approach:

- **The clock today** (arch D1, D3):
  - A 32 MHz can clocks two 74AC74s.
  - FF_A in '74 #1 gives Q1 = PHI2. FF_C in '74 #2 gives Q2, a quarter cycle behind.
  - FF_B in '74 #2 makes LE from /Q1 · Q2 · RDY.
  - FF_D in '74 #1 makes the CPU '245's /OE from Q2 · RDY, through '244 #1.
  - The I/O decode GAL makes both AND terms.
- **The budget today:** `checks/timing.py` has 69 paths. Two are pending with negative margins.
  - The spike swept them from 32 MHz down to 16 MHz. No margin shrinks as the clock slows, and 13 stay the same at every frequency.
  - The spike also found three hazards the budget lacks: N1, N2 and N3.
- **Edge rate.** It enters the budget hidden inside datasheet figures, through test loads and reference levels (spike section 3). It enters openly in only two RC terms. A slower clock repays the setup paths, which heavy loads slow. It doesn't repay the hold paths, which light loads speed up.
- **Levels.**
  - The GALs guarantee VOH ≥ 2.4 V at −4 mA [MC-22V10 p. 4; MC-16V8C p. 4].
  - The 74AC parts need VIH ≥ 3.15 V at VCC = 4.5 V [TI-AC74 p. 4; TI-AC244 p. 4; TI-AC573 p. 4].
  - The W65C22S needs VIH ≥ 0.8 × VDD on all inputs [WDC-VIA p. 38].
  - The W65C816S needs 0.8 × VDD on RDY [WDC-816 p. 25].

## Goals / Non-Goals

**Goals:**
- **Fixed paths stand on their own.** Every path whose margin is fixed in time passes at 32 MHz by worst-case figures. Otherwise it awaits a named bench measurement, with a rescue that needs no respin and no slower oscillator.
- **A slower can never hurts.** Fitting a slower HCMOS can helps a margin or leaves it alone.
- **Levels are guaranteed.** Every input sees its driver's guaranteed level, not its typical one.
- **Nothing is left for the schematic.** Every provision is decided before the schematic change starts.

**Non-Goals:**
- changing the 8 MHz target, the Johnson counter or the wait-state scheme
- the spike's P7, in which firmware measures PHI2 at boot
- measuring anything: the `board-bring-up` change does that
- derating TI parts for light loads beyond what their datasheets give (D6)

## Decisions

### D1. The CPU '245 turns on one oscillator period late on reads

**Choice** [decided: owner, 2026-12-18]:
- FF_D's D input changes from `Q2 · RDY` to `RDY · (Q2 + /Q1 · RWB)`.
- FF_D's Q is still the '245's /OE, high for off, through '244 #1.
- With T the oscillator period, the counter steps (Q1, Q2) = 10, 11, 01, 00, at edges E0 to E3. E0 makes PHI2 rise and E2 makes it fall.

| Edge | State sampled | Today's D | New D, read | New D, write | Effect on reads |
|---|---|---|---|---|---|
| E2 (PHI2 falls) | 11 | RDY | RDY | RDY | the '245 turns off, as now |
| E3 | 01 | RDY | RDY | RDY | stays off |
| E0 (PHI2 rises) | 00 | 0 | RDY | 0 | stays off on reads |
| E1 | 10 | 0 | 0 | 0 | turns on, T after PHI2 rises |

**Effects**, from the spike's sweep:
- **N1 passes.** It is the '245 driving the CPU's side of D0–D7 only after the bank latch's hold. Its margin becomes T − 7.3 ns: +23.9 ns at 32 MHz.
- **The fight at PHI2's rise ends on reads.** The '245 turns on at least T + 5 ns after PHI2 rises, after the CPU's 10 ns bank-byte hold [WDC-816 p. 27].
- **One read path gets thinner.** "CPU '245 on before read data are due" drops from 36.5 ns to 5.2 ns at 32 MHz. It grows by one ns for every ns added to T, so a slower can repays it.
- **The VIA read** becomes limited by the enable, with the same 5.2 ns.
- **Unchanged:** the SRAM read, whose data arrive after the enable, and every write.

**Where:** a new ATF16V8C-7PU, the clock-term GAL [decided: owner, 2026-12-18].
- **Its inputs:** Q1 and Q2 straight from the '74s, RDY from the wait-state GAL, and RWB.
- **Its outputs:** the D inputs of FF_B and FF_D.
- **Delay:** it has the same 3–7.5 ns as the I/O GAL [MC-16V8C p. 5], so the path "D settled before the next 32 MHz edge" keeps its 10.2 ns.
- **What the I/O decode GAL gains:** two inputs and two outputs back.
- **What is dropped:** arch's fallback of making the AND terms with a 74AC08.
- **Its levels:** its outputs drive 74AC74 inputs, which D7 covers.

**Alternatives considered:**
- **Provision only, keeping today's equation until the bench shows N1.** Rejected by the owner: it leaves a worst-case failure on paper.
- **The terms in the I/O decode GAL.** Workable, but the owner chose a dedicated GAL that keeps the clock terms apart.
- **Delaying the enable on writes too.** That needs no RWB, but it cuts the SRAM write's data setup to T − 38 ns, which only a can of 26 MHz or less meets.

### D2. The CPU '245's DIR comes straight from RWB

**Choice** [decided: owner, 2026-12-18]: DIR comes straight from the CPU's RWB, as in WDC's reference circuit [WDC-816 p. 44].

**Why:**
- **At PHI2's rise,** RWB has settled long before the '245 turns on. D1 delays the enable on reads, and writes don't fight.
- **At PHI2's fall,** RWB may change from tAH ≥ 10 ns [WDC-816 p. 27; `cpu_t_ah`]. The '245 may still be on until 14 ns, which is path 1's window.
  - A reversal then can fight on one side or the other for up to about 4 ns.
  - LE opens no sooner than T − 15 ns, so the bank latch is shut throughout (spike section 1a). The fight is electrical stress, as path 1 is.
- **The budget:** it gains the path "DIR held until the CPU '245 is off". It is pending `board-bring-up`, as path 1 is, and its rescue is P3 (D4).

**Alternative considered:** DIR from a register that changes only while the '245 is off. It removes the window, but adds a state element to the clock path and its hazards.

### D3. A clock edge independent of the can (P2)

**Choice** [decided: owner, 2026-12-18]:
- **HCMOS cans only:**
  - output high at least 0.9 × VCC or 4.5 V
  - edges of 10 ns or less
  - 32 MHz or below

  This is the `system-bus` spec's oscillator-socket requirement. TTL-output cans guarantee only 2.4 V and won't clock the 74AC74 [TI-AC74 p. 4].
- **A buffered clock.**
  - One channel of the SN74ACT245N that replaces '244 #2 (D7) buffers the can into all four '74 clock pins. One 0 Ω link selects the buffer.
  - Another 0 Ω link bypasses it, for the bench only.
  - The buffer is fitted by default.
  - Its input accepts the can's edge: a 10 ns edge over 4 V is 2.5 ns/V, against the 8 ns/V allowed [TI-ACT245 p. 5].
- **A resistor position at the can's output:** 0 Ω by default, 22–33 Ω for ringing.
- **A DIP-14 socket that takes both can sizes.**
  - Socket pins 4 and 7 go to ground, pins 8 and 11 to the clock net, pin 14 to VCC and pin 1 to VCC.
  - A full-size can uses its pins 1, 7, 8 and 14.
  - A half-size can seated at the top lands its pins 1, 4, 5 and 8 on socket pins 1, 4, 11 and 14.
  - **The pinouts:**
    - full-size: GND on pin 7, OUT on 8 and VCC on 14 [CTS-MXO45 p. 4; AB-ACO p. 2]
    - half-size: GND on pin 4, OUT on 5 and VCC on 8 [CTS-MXO45 p. 4; AB-ACH p. 2; ECS-2100 p. 2]
  - **Pin 1.** It is either no-connect or an output enable that runs the can when high or open [CTS-MXO45 pp. 1, 3; AB-ACH pp. 1–2; AB-ACO pp. 1–2; ECS-2100 p. 2]. So tying socket pin 1 to VCC suits every variant [decided: design].
  - **Decoupling.** A 0.01 µF capacitor sits across socket pins 7 and 14, as Abracon recommends for the full-size can [AB-ACO p. 2].

**Why the buffer.** N3 is skew between the two '74 packages on one sloped edge (spike section 3a). Each package switches somewhere between VIL and VIH, so the skew is up to (VIH − VIL) × edge time / (0.8 × VCC):
- 4.5 ns for a 10 ns edge on 74AC parts, and 3.0 ns on the ACT74s that D7 fits, whose window is 0.8–2.0 V [TI-ACT74 p. 4].
- With the buffer, the edge at the '74s is the buffer's own, whatever the can's. The can's edge then enters no margin, as the spec requires.

**In the budget** (D6):
- **The edge.** The figure `clk_edge` is the edge at the '74s' clock pins. TI doesn't specify a buffer's output edge, so it is `[inference]`, pending `board-bring-up`, which measures it on the clock test point.
- **The skew.** The derived `pkg_skew` = (VIH − VIL of the '74s fitted) × `clk_edge` / (0.8 × 5 V).
- **Where it is charged:** every path that relates flip-flops in different packages. That means every path built on LE's timing against PHI2, through `le_fall_late`, `le_fall_early`, `le_open_late` and `le_open_early`, and with them the latched bank `bank_q`. It also means the Johnson counter's two stages, and the clock-term GAL's outputs. These include the four hold paths:
  - the Johnson counter's D hold
  - the bank latch's hold
  - the LE and '245-enable flip-flops' D hold
  - N1

  The setups that cross packages carry it too, 20 paths in all. With `clk_edge` = 3 ns, it is 0.9 ns on each.

**Alternatives considered:**
- **Rearranging the flip-flops so the counter sits in one package.** FF_D would have to leave PHI2's package. Then path 1 and the read-data paths would lose the tracking they rely on (arch D3).
- **A 74AC14 Schmitt buffer.** It tolerates any edge, but it is another package, and its datasheet isn't stored.

### D4. Resistor positions and the PHI2 knob (P3, P4, P5)

**Choice** [decided: owner, 2026-12-18]:
- **P3: eight positions on D0–D7.**
  - They sit between the node the CPU's D0–D7 share with the bank latch's inputs, and the CPU '245's A side. They are fitted with 0 Ω links.
  - The bank latch stays on the CPU's side.
  - Fitting 47–100 Ω limits the fight current of path 1 and of D2 toward TI's 35 mA per output [TI-ACT245 p. 10].
  - Fitted, they cost about 0.69 × R × 25 pF, or 0.8–1.7 ns, on every read and write. That cost falls on setup paths, which a slower can repays.
  - They don't fix N1 (D1 does).
- **P4: a knob on the CPU's PHI2.**
  - The CPU's PHI2 series resistor (arch D1) is an easily changed through-hole part, with an unfitted capacitor position from the CPU's PHI2 pin to ground.
  - Delaying the CPU's clock by d adds d to path 1, N2, the VIA holds and the bank latch's hold. It takes d from setups, which a slower can repays.
  - The CPU needs PHI2 edges of 5 ns or less [WDC-816 p. 27], which caps d at about 1.5 ns [inference].
- **P5: 0 Ω positions on the VIAs' CS1, CS2B, RS0–RS3 and RWB.** They sit at the outputs of the select buffer that D7 adds.

**Every position and its default part:**

| Position | Between | Default | Fitted when needed | Tag |
|---|---|---|---|---|
| The can's resistor (D3) | the can's output and the clock net | 0 Ω | 22–33 Ω, for ringing | [decided: owner, 2026-12-18] |
| The buffer link (D3) | the clock net and the clock and RDY buffer's input; the buffer's output drives the '74s | 0 Ω, fitted | — | [decided: owner, 2026-12-18] |
| The bypass link (D3) | the clock net and the '74s' clock pins, directly | unfitted | 0 Ω on the bench only, with the buffer link removed | [decided: owner, 2026-12-18] |
| P3, eight positions | the node that CPU D0–D7 share with the bank latch, and the CPU '245's A side | 0 Ω | 47–100 Ω | [decided: owner, 2026-12-18] |
| P4, the CPU's PHI2 resistor | '244 #1 and the CPU's PHI2 pin | about 33 Ω, set during layout (arch D1) | a larger value, for delay d | [decided: design]; position [decided: owner, 2026-12-18] |
| P4, the capacitor | the CPU's PHI2 pin and ground | unfitted | a small capacitor, for delay d with edges of 5 ns or less [WDC-816 p. 27] | [decided: owner, 2026-12-18] |
| P5, eight positions | the VIA select buffer's outputs and the VIAs' CS1 (one per VIA), CS2B, RS0–RS3 and RWB | 0 Ω | a resistor, for hold | [decided: owner, 2026-12-18] |

**In the budget:**
- **The figure.** P3's delay is the figure `d0_series`, 0 ns with the 0 Ω links fitted [decided: design].
- **Where it is used.** It is added to every path that carries data between the CPU's pins and the CPU '245.
- **The 100 Ω case.** `checks/README.md` records the margins with 100 Ω fitted, from a run with `--set d0_series=1.7`, and the oscillator frequency that run needs.

### D5. Probe points (P6)

**Choice** [decided: owner, 2026-12-18]:
- **The header** gains the CPU '245's /OE and DIR.
- **Test points** go on:
  - the clock at the '74s, after the buffer or its bypass
  - Q2
  - the CPU's PHI2 pin
- **The header's PHI2 comes from a spare output of '244 #1,** with its own series resistor, the distributor that clocks the CPU. Arch D1 fed it from '244 #2, now the clock and RDY buffer.
  - That buffer's PHI2 may sit up to 8 ns from the CPU's: the ACT245 is 1–9 ns [TI-ACT245 p. 6] and '244 #1 is 1–7.5 ns [TI-AC244 p. 6].
  - That is twice path 1's −4 ns, so measuring against it would mean nothing.
  - From '244 #1, the header's PHI2 is within `clk_skew` of the CPU's, and a probe on it still never loads the CPU's clock.
- **The test point at the CPU's PHI2 pin** is for `clk_skew` and the duty cycle. It loads the CPU's clock only while a probe is on it.

The `system-bus` spec's probe-header requirement is the contract. With these points, `board-bring-up` can measure every item in D9.

### D6. Budget changes

**Paths**, with the script's margins at 32 MHz as applied (`uv run checks/timing.py`, 2026-12-18):

| Path | Change | Margin at 32 MHz | Clock | Pending? | Rescue that needs no oscillator |
|---|---|---|---|---|---|
| N1: the CPU '245 drives D0–D7 only after the bank latch's hold, on reads | new, with D1 and `pkg_skew` | +22.5 ns, which is +23.4 before `pkg_skew` | grows | through `clk_edge` | n/a |
| CPU '245 on before read data are due | redefined by D1 | +5.2 ns | grows | through `ff_skew` | none: a setup path, which a slower can repays |
| VIA read: data at the CPU | redefined by D1 | +5.2 ns | grows | through `ff_skew` | none (setup) |
| N2: VIA write-data hold, with the '245 still on | replaces the floating-bus form | −0.5 ns | fixed | yes, `board-bring-up` | P4 |
| N2: SRAM write-data hold, with the '245 still on | replaces the floating-bus form | +2.0 ns | fixed | through `clk_skew` | none needed |
| N3: `pkg_skew` charged on cross-package paths | new derived term | 0.9 ns off each of 20 paths | — | through `clk_edge` | the buffer (D3), measured |
| Clock-term GAL: RWB set up before the edge at PHI2's rise | new, from D1 | +2.5 ns | grows | no | none (setup) |
| Clock-term GAL: RDY held after the edge at PHI2's rise | new, from D1: RDY now matters to FF_D at E0 | +7.2 ns | fixed | through `gal_tmin_light` | none needed |
| CPU '245 DIR held until the '245 is off | new, from D2 | −4.0 ns | fixed | yes, `board-bring-up` | P3 |
| Slot ROM-window write: data held at the slot until the slot's PHI2 falls | new: the `expansion-slot` spec promises it | +2.0 ns | fixed | no | none needed |
| VIA register-select, RWB and chip-select holds | `gal_tmin_light`, and the select buffer's 1 ns minimum | +0.7 ns each | fixed | through `gal_tmin_light` | P4, P5 |
| LE and '245-enable flip-flops: D held | `gal_tmin_light`, since the clock-term GAL drives two '74 inputs | +2.3 ns | fixed | through `gal_tmin_light` | none needed; P4 moves only the CPU's clock, so it can't help here |

**What else the decided parts cost** (D7). The ACT74's CLK to Q is up to 13 ns against the AC74's 10.5 ns [TI-ACT74 p. 6; TI-AC74 p. 6]. With `pkg_skew`, that thins every path through LE. The budget now uses each direction's own limit, tPLH or tPHL, where a path depends on one edge.
- **The thinnest paths that a slower can repays, at 32 MHz:**
  - the decode before the wait-state GAL's clock in T1: +0.6 ns
  - the SRAM read, address to data: +1.2 ns
  - the RWB setup at the clock-term GAL: +2.5 ns
  - the I/O latch's select setup: +2.6 ns
- **The thinnest paths fixed in time:**
  - the bank latch's hold: +0.8 ns, with rescue P4
  - the SRAM's A0–A15 hold: +1.0 ns
  - the Johnson counter's D hold: +1.1 ns

  These four, with N2's VIA hold, are what `board-bring-up` must check first (D9).

**The fixed paths that fail at 32 MHz** are all pending, and each has a rescue in the table:
- "CPU '245 off before the CPU drives the bank byte": −4.0 ns, P3
- the DIR path: −4.0 ns, P3
- N2's VIA hold: −0.5 ns, P4

The one setup path still short at 32 MHz, the SRAM write's data setup at −1.0 ns, is pending as arch decided, with the 30 MHz can as its fix.

**New figures:**
- `act245_ten_min` and `act245_tpd_min` [TI-ACT245 p. 6]
- `cpu_t_dhw` [WDC-816 p. 27]
- `d0_series`, 0 ns with the 0 Ω links [decided: owner, 2026-12-18]
- the '74s' VIH and VIL, `ff_vih` and `ff_vil`, now the ACT74's 2.0 V and 0.8 V [TI-ACT74 p. 4]
- `clk_edge`, 3 ns, `[inference]`, pending
- `gal16_tpd` and `gal16_tpd_min` for the clock-term and VIA GALs [MC-16V8C p. 5]
- `gal_tmin_light`, 1.2 ns
  - It takes the guaranteed 3 ns minimum [MC-22V10 p. 5] less 1.8 ns, the 0 pF end of Atmel's typical delay-against-load curve [MC-22V10 p. 12]. That step is `[inference]`, so the figure is pending `board-bring-up`.
  - It is used in the fixed hold paths only. The setup paths that use a GAL minimum have 8 ns or more, which covers the 1.8 ns.
  - TI's parts have no such curve. Their light-load minimums are measured at bring-up and named in that change.
- the part changes from D7, re-entered:
  - the ACT74's direction-split delays, setup and hold [TI-ACT74 pp. 5–6]
  - the ACT573's [TI-ACT573 pp. 6–7]
  - the SN74ACT245's delays for RDY's lift, the CF's strobes, the slot's PHI2 and the VIA selects
  - `slot_buf_tpd` at 9 ns, for the slot's TTL-input buffers (D7, L15)

**`d0_series` is charged where it hurts.** It goes on the 16 setup and access paths between the CPU's pins and the CPU '245. A hold path takes no credit for it, since a fitted link's delay may be near zero.

**Read-data hold keeps its form.** `max(act245_tdis_min - ff_skew, bus_float_hold)` is right for reads: after the '245 lets go, the bus holds the read data. Only the two write holds change.

**Two options for the script.**
- `uv run checks/timing.py --osc MHZ` sets `osc_period` = 1000 / MHZ and `phi2_period` = 4 × `osc_period`, overriding the figures file.
- `--set NAME=VALUE` overrides any other figure for one run, such as P3's series delay `d0_series` (0 by default). README's 100 Ω margins come from it.
- Tests in `checks/test_timing.py` run 32, 30, 28, 24, 20 and 16 MHz. They assert:
  - that no path's margin shrinks as the clock slows (the spec's "timing budget at slower clocks")
  - that every path whose margin is the same at all six frequencies either passes at 32 MHz or is pending (the spec's "fixed path in the budget")
- The script tags each path in its output as scaling or fixed, so each run shows which paths a slower can repays.

**Why the script, not the spike's copies:** the copies sit in a session scratchpad. The spec's scenarios need a repeatable check in the repo.

### D7. Logic levels: an audit, and a fix for each short crossing

**Method.**
- **What the table covers.** Every net where a TTL-level output drives another part's input, and every clock input's transition-rate limit.
- **The TTL-level outputs:**
  - the GALs, which guarantee VOH ≥ 2.4 V at −4 mA [MC-22V10 p. 4; MC-16V8C p. 4]
  - the ABT573, which guarantees VOH ≥ 2.5 V at −3 mA [TI-ABT573 p. 4]
- **The supply range.** Each receiver's VIH is taken at 4.5–5.5 V. A CMOS-level VIH rises with VCC, so a range is given.
- **Why a table, not a script.** The nets are few, and their levels don't change with the clock. The schematic change keeps it current.
- **CMOS-level outputs** pass every input on the board by construction:
  - the CPU: VDD − 0.4 V at −700 µA [WDC-816 p. 25]
  - the W65C22S: VDD − 0.4 V at −3.2 mA [WDC-VIA p. 38]
  - 74AC and ACT parts: ≥ 4.4 V at −50 µA at VCC = 4.5 V [TI-AC244 p. 5; TI-ACT245 p. 6; TI-ACT74 p. 5]
  - HCMOS cans: ≥ 0.9 VCC [CTS-MXO45 p. 2; AB-ACH p. 1; AB-ACO p. 1]

  They include the I/O '245 driving the CF's D0–D7, whose type 1 inputs need 4.0 V at 5 V [CF-20 pp. 24, 32].

**The audit** (2026-12-18):

| # | Net | Driver | Receiver: VIH needed | Margin | Result |
|---|---|---|---|---|---|
| L1 | D inputs of FF_B (LE) and FF_D ('245 enable) | clock-term 16V8 | 74AC74: 3.15 V at 4.5 V, 3.85 V at 5.5 V [TI-AC74 p. 4] | −0.75 to −1.45 V | **short** |
| L2 | RDY into its lift (arch D3) | wait-state 22V10 | 74AC244 #2: 3.15–3.85 V [TI-AC244 p. 4] | −0.75 to −1.45 V | **short** |
| L3 | /HOLD to the LE of the I/O latch and both slot latches | wait-state 22V10 | 74AC573: 3.15–3.85 V [TI-AC573 p. 4] | −0.75 to −1.45 V | **short** |
| L4 | UART, RTC and CF selects into the I/O latch | I/O decode 22V10 | 74AC573: 3.15–3.85 V | −0.75 to −1.45 V | **short** |
| L5 | the VIAs' CS1, RS0–RS3 and RWB, and CS2B | VIA 16V8; I/O decode 22V10 | W65C22S: 0.8 × VDD, 3.6–4.4 V [WDC-VIA p. 38] | −1.2 to −2.0 V | **short** |
| L6 | the CF's -IORD and -IOWR | wait-state 22V10 | CF type 3 Schmitt input in True IDE mode [CF-20 p. 24]: upper threshold 2.8 V typical at 5 V, with no guaranteed limit [CF-20 p. 32] | −0.4 V against the typical | **short** |
| L7 | /IORD and /IOWR to the UART | wait-state 22V10 | TL16C550A: 2.0 V [TI-UART p. 6] | +0.4 V | pass |
| L8 | /IORD, /IOWR and AS to the RTC | wait-state 22V10 | DS12885: 2.2 V [MX-RTC p. 2] | +0.2 V | pass |
| L9 | /CSR and /CSW to the VDP | wait-state 22V10 | TMS9118: 2.2 V [TI-9118 p. 4-1] | +0.2 V | pass |
| L10 | the flash's /WE (/IOWR through the jumper), and its CE, OE and A16–A18 | wait-state and memory decode 22V10s | SST39SF040: 2.0 V [MC-FLASH p. 12] | +0.4 V | pass |
| L11 | the SRAMs' /OE and /WE | memory decode 22V10 | AS6C4008: 2.4 V at 4.5–5.5 V [AM-SRAM p. 3] | 0.0 V | pass, with nothing to spare |
| L12 | A16–A18 to the SRAMs | ABT573 | AS6C4008: 2.4 V | +0.1 V | pass (arch risks) |
| L13 | A16–A23, and every GAL-to-GAL select | ABT573; GALs | ATF22V10C and ATF16V8C: 2.0 V [MC-22V10 p. 4; MC-16V8C p. 4] | +0.4 to +0.5 V | pass |
| L14 | the I/O '245's /OE and DIR | 22V10 | 74ACT245: 2.0 V [TI-ACT245 p. 5] | +0.4 V | pass |
| L15 | /ROMSEL, /IOSEL and RWB into the slot's buffers | 22V10; CPU | family not chosen yet (arch D14) | — | the schematic change picks a TTL-input family. The budget takes an SN74ACT245 with DIR tied, 9 ns, as for the clock and RDY buffer [TI-ACT245 p. 6; decided: design] |

**Clock inputs:**

| # | Net | Edge | Limit | Result |
|---|---|---|---|---|
| C1 | the can into the clock buffer (D3) | ≤ 10 ns over 4 V (10–90% of 5 V): 2.5 ns/V | ≤ 8 ns/V on AC and ACT inputs [TI-AC244 p. 4; TI-ACT244 p. 4; TI-ACT245 p. 5] | pass |
| C2 | the buffer into the four '74 clock pins | `clk_edge`, pending | ≤ 8 ns/V [TI-AC74 p. 4; TI-ACT74 p. 4] | passes for any edge up to 32 ns, so pending only as a number |
| C3 | the bench bypass: the can straight into the '74s | as C1 | as C2 | pass |

**Left to later changes.** These must meet the same rule when they are designed:
- the CPU's IRQB, NMIB, RESB, ABORTB and BE, which need 0.8 × VDD [WDC-816 p. 25]
- the CF's -RESET, a type 2 input needing 2.0 V [CF-20 pp. 24, 32]

**What the new datasheets show:**
- **The ACT parts.**
  - VIH is 2.0 V and VIL 0.8 V over the whole 4.5–5.5 V range [TI-ACT74 p. 4; TI-ACT244 p. 4; TI-ACT573 p. 5].
  - Outputs are CMOS-level, as on the AC parts [TI-ACT74 p. 5; TI-ACT573 p. 6].
  - The SN74ACT74N and SN74ACT573N are active [TI-ACT74 p. 15; TI-ACT573 p. 12].
  - **The SN74ACT244N is Last Time Buy** [TI-ACT244 p. 13]. The SN74ACT245N, already on the board twice, takes the same TTL-level inputs [TI-ACT245 p. 5].
- **The ACT74 is slower than the AC74.** Its CLK to Q is tPLH 4–13 ns and tPHL 3–11.5 ns, and its hold is 1 ns [TI-ACT74 pp. 5–6]. The AC74 is 10.5 ns at most, with a 0.5 ns hold [TI-AC74 p. 6]. Every path through the counter, LE and the '245 enable must be recomputed (task 3.8).
- **The ACT573** is 2–12 ns D to Q, with 3.5 ns of setup and 0 ns of hold [TI-ACT573 pp. 6–7]. The AC573 is 11.5 ns D to Q [TI-AC573 p. 6].

**Options for each short crossing**, for the owner (task 2.2):
- **L1, L3 and L4: ACT parts in the same sockets.** Both '74s become SN74ACT74Ns, and all three '573s become SN74ACT573Ns. The ACT74's TTL-level threshold window, 0.8–2.0 V, is also narrower than the AC74's 1.35–3.15 V, which shrinks N3's skew (D3).
- **L2 and L6: replace '244 #2 with an SN74ACT245N, with DIR tied.**
  - It carries its current loads: the slot's and the probe header's PHI2, RDY's lift and the clock buffer (D3).
  - Two of its spare channels buffer the CF's -IORD and -IOWR, which adds 1–9 ns to both edges of those strobes [TI-ACT245 p. 6]. The CF's strobe margins are 22 ns and more (arch D5). The UART, RTC and flash keep their direct GAL strobes (L7, L8, L10).
  - The alternative is to buy SN74ACT244Ns now, while they last.
- **L5: the VIAs**, in one of two ways:
  - **(a) W65C22N in place of the W65C22S.** It fixes L5 with no change to bus timing.
    - Its outputs are TTL-level. So VIA 2's CA2, CB1 and CB2, which drive the ATmega4809, become a new TTL-to-CMOS crossing unless the AVR accepts 2.4 V. The ATmega4809's datasheet isn't in the repo. A buffer on those three lines would close the question.
    - The VIA 1 parallel-port outputs drive a printer's TTL inputs, so they are fine.
  - **(b) Keep the W65C22S, and put an SN74ACT245N, with DIR tied, between the GALs and the VIAs' eight select lines** (CS1 for each VIA, CS2B, RS0–RS3 and RWB).
    - Its minimum delay of 1 ns adds to the VIA holds.
    - Its maximum of 9 ns comes off the select setup, leaving about 3.5 ns at 8 MHz, which a slower can repays.
    - P5's positions go at its outputs.

**Decisions** [decided: owner, 2026-12-18]:
- **L1, L3 and L4.** Both '74s are SN74ACT74Ns, and all three '573s are SN74ACT573Ns.
- **L2 and L6.** '244 #2 is an SN74ACT245N with DIR tied, the "clock and RDY buffer". It buffers:
  - the slot's and the probe header's PHI2
  - RDY's lift
  - the can, for the '74s (D3)
  - the CF's -IORD and -IOWR
- **L5: option (b).** The W65C22Ss stay. A second SN74ACT245N with DIR tied, the "VIA select buffer", sits between the GALs and the VIAs' eight select lines: CS1 for each VIA, CS2B, RS0–RS3 and RWB. P5's positions sit at its outputs.

**The changed rows, re-audited:**

| # | Net | Now | Margin | Result |
|---|---|---|---|---|
| L1 | the D inputs of FF_B and FF_D | 16V8 into an ACT74: 2.0 V [TI-ACT74 p. 4] | +0.4 V | pass |
| L2 | RDY into its lift | 22V10 into the ACT245: 2.0 V [TI-ACT245 p. 5]. Its output is ≥ 4.4 V at −50 µA at 4.5 V [TI-ACT245 p. 6], against the CPU's 0.8 × VDD [WDC-816 p. 25] | +0.4 V, then CMOS | pass |
| L3 | /HOLD to the three latches' LE | 22V10 into an ACT573: 2.0 V [TI-ACT573 p. 5] | +0.4 V | pass |
| L4 | the selects into the I/O latch | 22V10 into an ACT573: 2.0 V | +0.4 V | pass |
| L5 | the VIAs' eight select lines | GALs into the VIA select buffer: 2.0 V [TI-ACT245 p. 5]. Its outputs are CMOS-level [TI-ACT245 p. 6], against the W65C22S's 0.8 × VDD [WDC-VIA p. 38] | +0.4 V, then CMOS | pass |
| L6 | the CF's -IORD and -IOWR | 22V10 into the clock and RDY buffer: 2.0 V. Its outputs are ≥ 4.4 V at −50 µA [TI-ACT245 p. 6], against the 0.9 × VCC that CF asks of a host, 4.05 V [CF-20 p. 32, note 1] | +0.4 V, then +0.35 V | pass |
| C1, C2 | the can into the buffer, and the buffer into the '74s | ≤ 8 ns/V on both [TI-ACT245 p. 5; TI-ACT74 p. 4] | as before | pass |

**What the decisions cost in the budget** (tasks 3.8, 3.7):
- **The ACT74s' slower and wider CLK-to-Q** moves every path through the counter, LE and the '245 enable.
- **The VIA select buffer** adds 1–9 ns to every VIA select [TI-ACT245 p. 6]. That takes up to 9 ns from the 12.5 ns setup and adds at least 1 ns to the fixed holds.
- **The CF's strobes** move by 1–9 ns, and RDY's lift and the slot's PHI2 take the ACT245's figures.

**Facts behind option (a)**, which the owner didn't take; kept for reference:
- **Inputs:** VIH 2.0 V and VIL 0.8 V on all inputs, PHI2 included [WDC-VIA p. 38, Table 4-2a].
- **Supply:** 4.75–5.25 V, against the W65C22S's 4.5–5.5 V [WDC-VIA p. 38, Tables 4-2a and 4-2b].
- **Outputs:** TTL-level, D0–D7 included. VOH is 2.4 V at −200 µA, and VOL 0.4 V at 3.2 mA [WDC-VIA p. 38]. On the system bus, D0–D7 drive the two ACT245s' B sides and the SRAM and flash inputs, which need 2.0 V [TI-ACT245 p. 5; MC-FLASH p. 12], and the SRAMs 2.4 V [AM-SRAM p. 3]. So the SRAMs' data inputs would have nothing to spare, as L11 does.
- **Bus timing:** the 5 V processor-interface timing is the same as the W65C22S's 5 V column in every figure the budget uses [WDC-VIA p. 42, Table 4-3a; WDC-VIA p. 43, Table 4-3b]:
  - tACR, tACW, tCAR, tCAW, tDCW and tHW: 10 ns
  - tCDR: ≤ 20 ns
  - tPWH and tPWL: ≥ 35 ns
  - PHI2's transition time tR,F: ≤ 5 ns

  Only the peripheral data delay differs, tCPW ≤ 250 ns against ≤ 30 ns. That is port timing, which the budget doesn't use. So every VIA path in the budget is unchanged with a W65C22N.
- **IRQB:** open-drain, pulling down only, so the two VIAs' IRQBs can share a pull-up [WDC-VIA p. 25]. That suits the interrupt combining left to a later change.
- **Ports:** PA and PB have built-in current-limiting resistors, where the W65C22S needs external ones [WDC-VIA p. 38, note 2]. PB sources −3.0 mA at 1.5 V [WDC-VIA p. 38].
- **Package:** the W65C22N6TPG-14 is a 40-pin plastic DIP [WDC-VIA p. 52]. Mouser listed it in stock on 2026-12-18 [web: <https://www.mouser.co.uk/ProductDetail/955-W65C22N6TPG-14>, 2026-12-18].

**Not recommended:** pull-up resistors on GAL outputs. They give slow RC edges, and the GAL's output high is still guaranteed only at 2.4 V.

### D8. Oscillator stock and datasheets

**Choice** [decided: owner, 2026-12-18]:
- **The family.** Abracon HCMOS cans: the ACO in the full size, the ACH in the half size.
- **The frequencies:** 32 MHz as standard, plus fallbacks at 30 MHz (arch's decision for the SRAM write), 28 MHz and 24 MHz. 28 MHz is the spike's choice once real bus loads are counted (spike section 1b).
- **The load option.** Order the standard 15 pF load, not the 50 pF one. Their edges are then ≤ 5 ns above 24.001 MHz and ≤ 10 ns at 24 MHz and below [AB-ACH p. 1; AB-ACO p. 1]. The buffer's one input is well inside 15 pF [inference].

**Why not the others.**
- The ECS-2100 keeps 5 ns edges at every frequency [ECS-2100 p. 1], but it is marked not recommended for new designs, and ECS lists none of these frequencies except 30 MHz.
- The CTS MXO45 is also not recommended for new designs [CTS-MXO45 p. 1].
- With the buffer fitted (D3), the can's edge enters no margin, so the 24 MHz can's 10 ns edges cost nothing.

**Status.** Abracon's product pages refused automated requests on 2026-12-18, so the parts' status is unconfirmed. Check it before ordering.
- **The datasheets:** the chosen cans' datasheets are stored in `parts/` with keys, so that their levels, edges and pinouts are cited, not `[inference]`. If a maker's site refuses the download, the owner saves the file in `/inbox/`.

### D9. What `board-bring-up` must measure

Every pending figure and path in the budget is named here, with the probe points that measure it. All of them are on the probe header or the test points of D5. "PHI2" means the header's PHI2, which '244 #1 drives beside the CPU's.

**Pending figures:**

| Item | Decides | Probe points |
|---|---|---|
| `clk_skew` | every path's reserve | PHI2 against the test point at the CPU's PHI2 pin |
| `ff_skew` | path 1, the DIR path, the read-data paths | PHI2 against the CPU '245's /OE. Both come from '74 #1 through '244 #1, so the result includes `clk_skew`. |
| `phi2_duty_err` | every path that uses PHI2's rise | the CPU's PHI2 test point: its high and low times |
| `cpu_bank_drive_min` | path 1, the DIR path | D0–D7 against PHI2's fall, on a read |
| `bus_float_hold` | the read-data hold, N2 | D0–D7 after the CPU '245's /OE rises |
| `clk_edge` | N3's `pkg_skew` | the clock test point at the '74s |
| the two '74 packages' thresholds | N3's `pkg_skew` | from the clock test point's edge, two sets of points: LE and the Q2 test point from package 2, and PHI2 and the CPU '245's /OE from package 1 |
| `gal_tmin_light` | the VIA select holds; the clock-term GAL's D hold | a VIA's CS1 against PHI2's fall |

**Pending paths with negative margins:**

| Path | Margin | Probe points | Rescue |
|---|---|---|---|
| CPU '245 off before the CPU drives the bank byte | −4.0 ns | the CPU '245's /OE against PHI2 and D0–D7, on a read after a write | P3 |
| CPU '245 DIR held until the '245 is off | −4.0 ns | the CPU '245's DIR and /OE against PHI2 | P3 |
| SRAM write: data setup before WE rises | −1.0 ns | D0–D7 against the SRAM's /WE | the 30 MHz can |
| N2: VIA write: data hold after PHI2 falls | −0.5 ns | D0–D7 against PHI2's fall, on a VIA write | P4 |

**Bench tests for the `system-bus` scenarios** that only the board can show:

| Scenario | The test |
|---|---|
| Running at half speed | Fit a 16 MHz HCMOS can with edges of 10 ns or less. The self-test passes, and PHI2 at the header is 4 MHz. |
| A half-size can | Fit the stocked half-size 28 MHz can. The self-test passes, and PHI2 is 7 MHz. |
| A slow-edged can | Measure the edge at the clock test point with the stocked 28 MHz can, then with the 24 MHz can. The edges match within the scope's resolution, with the buffer fitted. |
| Watching a waited access | Capture a VDP write on the header with a logic analyser. Every cycle shows the address, the data, ~CSW and RDY. |
| A read of $FF in bank $00 | Read $00:4000, holding $FF, in a loop. The latched A16–A23 on the header read $00 throughout each access. |

The other scenarios are verified in the repo:
- The budget's two scenarios are verified by the tests in `checks/test_timing.py` (task 3.1).
- The level scenarios are verified by D7 (tasks 2.1 and 2.2).
- "A TTL-output can" is verified by D8's stock, which is all HCMOS (task 2.3).
- "No fight with the bank byte at PHI2's rise" is verified by N1 (task 3.3), and on the bench by the '245's enable time, below.

**First on the bench:**
- the CPU '245's real enable and disable times, from its /OE and DIR against D0–D7, which decide path 1, N1 and N2
- the thinnest fixed margins, from D6: the bank latch's hold (LE against PHI2's rise and D0–D7), the SRAM's A0–A15 hold, and the counter's D hold

## Risks / Trade-offs

- **[The read-data path drops to 5.2 ns at 32 MHz (D1)]** → It is a setup path, so a slower can repays it: 7.3 ns at 30 MHz and 9.7 ns at 28 MHz.
- **[ACT parts have different figures from AC parts (D7)]** → Re-enter every figure from the ACT datasheets and rerun the budget. LE's paths and the counter's paths may move.
- **[The W65C22N needs a supply of 4.75–5.25 V]** → If it is chosen, the power-supply change must hold 5 V to ±5%.
- **[TI doesn't specify the clock buffer's output edge]** → `clk_edge` is pending, and `board-bring-up` measures it on the clock test point. The bypass link is the bench fallback.
- **[More fixed paths are pending, so more risk moves to the bench]** → Each has a named rescue that needs no respin (D6 table). The spec requires that rescue.
- **[P3's fitted resistors thin the SRAM paths]** → They are fitted only with a slower can. README records the frequency their run needs.
- **[The 6502.org practice on bus contention and series resistors is unconfirmed]**
  - On 2026-12-18, forum.6502.org timed out on both HTTP and HTTPS, as it had during the spike.
  - The Wayback Machine has no copy of topic t=2438.
  - A web search found no other write-up of '245 contention with the 65C816's bank byte, or of series resistors on its data bus. The 65C816 datasheet's reference circuit enables the '245 and the bank latch from one inverter, with no resistors [WDC-816 p. 44].
  - → None of this design depends on the forum. P3's positions take resistors either way, and `board-bring-up` measures the overlap (D9). Read the threads when the site answers, and record anything that changes a decision here.
- **[A light-load derating taken from a typical curve]** → It is pending `board-bring-up` and never counted as verified.

## Migration Plan

No hardware exists yet. This change updates the budget, the parts library, the `system-bus` spec and this design. The archived architecture design isn't edited. This design supersedes these parts of it:
- **Arch D1:** the clock path and the oscillator.
- **Arch D3:** FF_D's D input, and the AND terms' GAL.
- **Arch D4:** the logic families, where D7 changes them.
- **Arch D5:** the margins that D6 changes.
- **Arch D12:** the VIA select drivers, where D7 changes them.
- **Arch's risks:** the '245 overlap, the 74AC08 fallback and the oscillator list.
- **Arch D1 and D14's probe header:** its PHI2 moves from '244 #2 to a spare output of '244 #1 (D5).

The schematic change starts after this one is archived.
