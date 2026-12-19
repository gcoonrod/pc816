# Proposal: harden the clock and bus timing before the schematic

Source tags follow `docs/vdp-uart-guide/README.md`. Citation keys are defined in `parts/sources.md` and the guide's `sources.md`.

## Why

The owner's fallback for a timing failure on the first board is a slower oscillator in the clock socket. The slow-clock spike ([research/2026-12-18-slow-clock-spike.md](../../../../research/2026-12-18-slow-clock-spike.md)) found three problems with relying on it:
- **Some paths are fixed in time.** Four paths have the same margin at every clock speed. One of them, N1, is a timing failure by the parts' limits that the budget doesn't model.
- **A slower can can make things worse.** Lower-frequency cans are specified with slower edges, which widens the skew between the two '74 packages.
- **Some logic levels are short.** The GALs guarantee only 2.4 V high [MC-22V10 p. 4; MC-16V8C p. 4], but they drive inputs that need more:
  - the W65C22S needs 0.8 × VDD [WDC-VIA p. 38]
  - 74AC parts need 3.15 V [TI-AC74 p. 4; TI-AC244 p. 4; TI-AC573 p. 4]

  Among those inputs is the 74AC244 that was meant to lift RDY to CMOS levels.

Each fix is cheap at the schematic stage, and a respin afterwards. So they're settled before the schematic change starts.

## What Changes

- **The timing budget** (`checks/timing-figures.toml`):
  - **Add N1.** On a read, the CPU '245 can start driving D0–D7 before the bank latch's hold has passed: −7.3 ns by the parts' absolute limits.
  - **Correct the SRAM and VIA write-data holds, and add N2.** Their worst case is the '245 still on when the CPU's pins change, not the bus floating. The VIA's hold is then −0.5 ns.
  - **Add N3.** Skew between the two '74 packages, set by the oscillator's edge rate, is charged against the Johnson counter's hold and the bank latch's hold.
  - **Add the missing slot path.** The expansion-slot spec promises cartridge RAM written under the slot's PHI2, so the budget carries that write.
  - **Add an oscillator option** to `checks/timing.py`. The run can then be repeated at a slower oscillator, and a test can prove that no margin shrinks as the clock slows.
- **Board provisions.** These are the spike's P1–P6, decided by the owner on 2026-12-18 [decided: owner]:
  - **P1, adopted as a fix.** On reads, the CPU '245 turns on one oscillator period after PHI2 rises. A new ATF16V8C makes the D inputs of the LE and '245-enable flip-flops from Q1, Q2, RDY and RWB. Those terms leave the I/O decode GAL, and the design's fallback of moving them to a 74AC08 is dropped.
  - **P2.** Make the counter's clock independent of the can:
    - HCMOS-output cans only
    - a buffered-clock option
    - a resistor position at the can
    - a socket that takes both can sizes
  - **P3.** 0 Ω positions on the CPU's D0–D7.
  - **P4.** A changeable series resistor on the CPU's PHI2, with an unfitted capacitor position.
  - **P5.** 0 Ω positions on the VIAs' selects.
  - **P6.** Probe points for the CPU '245's /OE and DIR, the counter's clock and Q2.
- **Questions this change settled with the owner on 2026-12-18:**
  - the fix for each short logic level (below)
  - where the CPU '245's DIR comes from: straight from RWB
  - which fallback oscillators to stock
- **Logic levels.** Audit every net where a TTL-level output drives a CMOS-level input, and give each short one a fix. The TTL-level outputs are the GALs and the ABT573. The CMOS-level inputs are on the W65C22S, the W65C816S and 74AC parts. These are already known to be short:
  - the VIAs' CS1, CS2B, RS0–RS3 and RWB
  - the 74AC74 D inputs of the LE and '245-enable flip-flops
  - the 74AC244 channel that lifts RDY
  - the 74AC573 I/O and slot latches' LE (/HOLD), and the I/O latch's chip-select inputs
- **The `system-bus` spec:**
  - "A slower oscillator is always safe" becomes "A slower oscillator never reduces a margin".
  - New requirement: the oscillator socket takes any 5 V HCMOS can of either size, at 32 MHz or below with edges of 10 ns or less, and no margin depends on the can's edge.
  - New requirement: a margin fixed in time passes at 32 MHz, or awaits a named measurement with a rescue that needs no slower oscillator.
  - New requirement: the bank latch captures only the CPU's bank byte.
  - New requirement: logic levels meet each receiver's datasheet.
  - The probe header gains the CPU '245's /OE and DIR, plus test points on the counter's clock, Q2 and the CPU's PHI2 pin. Its PHI2 moves to a spare output of '244 #1, the CPU's distributor [decided: owner, 2026-12-18].
- **`parts/`.** Store, with keys, the datasheets of the oscillator cans and of any replacement logic part.

**Out of scope:**
- The spike's P7, in which firmware times PHI2 against the RTC at boot and scales its timers. That belongs to a later firmware change.
- The measurements themselves, which belong to the `board-bring-up` change. This change only names what it must measure.
- The schematic.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `system-bus`:
  - The slower-oscillator requirement is renamed and reworded.
  - Four requirements are added: the oscillator socket, margins fixed in time, the bank latch capturing only the bank byte, and logic levels.
  - The probe header requirement gains the CPU '245's /OE and DIR, test points on the counter's clock, Q2 and the CPU's PHI2 pin, and a PHI2 taken from the CPU's distributor.

## Impact

- **Checks:** `checks/timing-figures.toml`, `checks/timing.py`, `checks/test_timing.py` and `checks/README.md`.
- **Parts:** new datasheets in `parts/`, keyed in `parts/sources.md`. The parts list:
  - **Gains** an ATF16V8C for the clock terms, resistor and 0 Ω positions, and Abracon oscillator cans at 32, 30, 28 and 24 MHz [decided: owner, 2026-12-18].
  - **The level fixes** [decided: owner, 2026-12-18]:
    - SN74ACT74Ns and SN74ACT573Ns replace the 74AC74s and 74AC573s.
    - An SN74ACT245N with DIR tied replaces '244 #2.
    - A second SN74ACT245N buffers the VIAs' selects. The W65C22Ss stay.
- **Design:** this change's design supersedes parts of define-system-architecture's D1, D3, D5 and D12, and of its risk list.
- **Other changes:**
  - The `board-bring-up` change gains measurements: the CPU '245's real enable and disable times, the two '74 packages' thresholds and the CPU's earliest bank drive.
  - The schematic change waits for this one.
