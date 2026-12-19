# checks/

Host-side checks, run with [uv](https://docs.astral.sh/uv/) from the repository root.

## The timing budget (design D17)

```
uv run checks/timing.py                     # print every path's margin; exit 1 on a failing or unverified path
uv run checks/timing.py --osc 28            # the same at another oscillator frequency, in MHz
uv run checks/timing.py --set d0_series=1.7 # with one figure changed for this run
uv run pytest checks/                       # the script's own tests
```

**Files:**
- `timing.py` computes each path's margin.
- `timing-figures.toml` holds:
  - **Figures:** one value each, with its source tag.
  - **Derived quantities:** arithmetic on the figures.
  - **Paths:** each compares a `have` expression with a `need` expression. Its `kind` is `at_least` or `at_most`.

**How a run fails.** `[global]` lists two kinds of reserve to take from margins:
- **`subtract_from_every_margin`:** currently the clock distributor's skew. A path worked from the parts' absolute limits, with no distributor output in it, sets `skew_reserve = false` to skip that charge.
- **`subtract_when_using`:** a name mapped to terms. They are taken from every path that uses that name, directly or through derived quantities, even one with `skew_reserve = false`. Currently `rise` maps to `phi2_duty_err`, so every path that places PHI2's rise is charged for PHI2's duty-cycle error.

The run fails when:
- any margin is negative, unless the path is marked pending, or
- a path uses a figure that isn't verified, unless the figure is marked pending.

**Pending.** Some figures can only be measured on a board, in a later change. Such a figure keeps its `[inference]` tag and adds `pending = "<change>"`, naming that change. A path that uses it, and no other unverified figure, is reported PENDING. A path may carry `pending` too, which lets it show a negative margin as PENDING instead of FAIL. Two rules stop pending from hiding anything:
- A pending path must use at least one pending figure.
- A verified figure can't be pending. When the measurement arrives, change the tag to `[measured: ...]` and remove `pending`.

Currently seven figures and four paths await `board-bring-up`. Each run lists them at its end.

**What counts as verified.** A figure is verified when each part of its tag is one of:
- a citation `[KEY p. N]` whose key is defined in `parts/sources.md` or the guide's `sources.md`
- `[decided: ...]`
- `[measured: ...]`

`[inference]`, a missing tag or an unknown key is unverified.

**Options** (design D6 of `harden-clock-and-bus-timing`):
- **`--osc MHZ`** sets `osc_period` to 1000 / MHZ and `phi2_period` to four times that, overriding the file. Use it to see what a slower oscillator can buys.
- **`--set NAME=VALUE`** overrides one figure for one run. It may be given more than once. NAME must be a figure; a derived quantity or an unknown name is an error. `--osc` is applied after `--set`, so it wins over a `--set` of either clock figure. A figure keeps its source tag when it is set, so a run with `--set` is a what-if, not a new verified figure.

Both options are echoed at the top of the run.

**How each margin moves with the clock.** The column after the margin is:
- `grows` when a slower oscillator increases the margin
- `fixed` when no oscillator changes it
- `SHRINKS` when a slower oscillator reduces it, which the `system-bus` spec forbids

The script decides by evaluating every path again with both clock figures doubled. The tests run the real budget at 32, 30, 28, 24, 20 and 16 MHz. They check that no margin shrinks as the clock slows, and that every fixed path passes at 32 MHz or is pending.

**Conventions.** Times are in nanoseconds, from the PHI2 fall that starts an access. Each figure is worst case for the path that uses it.

## Results (2026-12-19)

These come from the figures file as `design-board-periphery` leaves it. That change and `design-power-and-reset` changed only the CF paths and IORDY, at the end of this section. Rerun the commands after any change to the figures.

**The standard board, 32 MHz.**
- **The command:** `uv run checks/timing.py`
- **The result:** 82 paths: 0 failing, 0 unverified, 80 pending, and 15 of them fixed in time.
- **Four pending paths have negative margins:**

  | Path | Margin | What rescues it |
  |---|---|---|
  | CPU '245 off before the CPU drives the bank byte | −4.0 ns | P3 |
  | CPU '245 DIR held until the '245 is off | −4.0 ns | P3 |
  | SRAM write: data setup before WE rises | −1.0 ns | the 30 MHz can |
  | VIA write: data hold after PHI2 falls | −0.5 ns | P4 |

**With P3's 100 Ω fitted on D0–D7.**
- **The command:** `uv run checks/timing.py --set d0_series=1.7`
- **The cost:** 1.7 ns on each of the 24 setup and access paths between the CPU and its '245.
- **At 32 MHz:**
  - "SRAM read: address to data at the CPU" fails at −0.5 ns.
  - "SRAM write: data setup before WE rises" falls to −2.7 ns.
  - Every fixed path is unchanged.

**The highest oscillator frequency** at which every path that a slower can repays has a margin of 0 or more:

| Links on D0–D7 | Highest frequency | Binding path |
|---|---|---|
| 0 Ω, as built | 31.50 MHz | SRAM write: data setup before WE rises |
| 100 Ω | 30.67 MHz | the same |

So the stocked 30 MHz can covers both cases: `uv run checks/timing.py --osc 30 --set d0_series=1.7` reports 0 failing, 0 unverified and 80 pending.

**What no can fixes.** Three negative margins are fixed in time:
- the CPU '245 off before the bank byte
- its DIR held
- the VIA write-data hold

They stay pending at every frequency. Their rescues are P3 and P4, and `board-bring-up` measures them.

**What `write-gal-equations` changed.** The I/O paths now follow the final GAL equations (its design D10). The memory GAL's /OE terms carry PHI2, and the flash's also /L, so every hand-off on the system data bus has a gap [decided: owner, 2026-12-18; design D11]. The CF read's data are counted from -IORD's fall [decided: owner, 2026-12-18].

| Path | Before | After | Why |
|---|---|---|---|
| SRAM read: OE to data at the CPU | 18.7 ns | 3.5 ns | /OE waits for PHI2's rise (D11) |
| Flash write: WE pulse width | 79.0 ns | 38.8 ns | /WE starts at T1's Q2 rise (D6) |
| VDP write: data hold after ~CSW rises | 22.0 ns | 12.0 ns | a second GAL level, and `gal_tcf` |
| RTC index held after AS falls | 42.0 ns | 32.0 ns | the same |
| Slot I/O write: data hold after /IOSEL rises | 3.0 ns | 0.5 ns | `gal_tcf` on the write end; still positive, so /IOSEL keeps one latch (D10) |
| CF address and -CE set up before the strobe | 51.2 ns | 34.5 ns | the selects pass the I/O select GAL and the buffer (D7) |
| I/O latch: device code and A0–A3 set up before IOLE closes it | 2.6 ns | 24.0 ns | no bank in the code, and IOLE a level after /HOLD (D6) |
| CF read: data at the CPU | 4.0 ns | 148.0 ns | counted from -IORD's fall; the old count would be −3.5 ns with the read end through L |

New paths, each at 32 MHz:

| Path | Margin |
|---|---|
| Interrupt status read: data at the CPU | 204.5 ns |
| I/O buffer off before the next cycle drives the system bus | 34.0 ns |
| Memory off before the next cycle drives the system bus | 20.0 ns |
| CPU '245 off after a write before the next cycle drives the system bus | 47.5 ns |
| Flash read: OE to data at the CPU | 123.5 ns |
| CF IORDY low before its first sample | 316.0 ns |
| CF IORDY released: read data at the CPU | 32.0 ns |
| CF IORDY risen through its pull-up within a cycle | 103.6 ns |

The VIAs give no maximum time to stop driving D0–D7 after PHI2 falls [WDC-VIA p. 43], so no hand-off path covers them.

**What `design-power-and-reset` changed.** The CF socket's 16 driven lines pass through 33 Ω (its design D8). `cf_series`, 3.2 ns, is that resistor charging a card's 50 pF to its 4.05 V input threshold, from 4.75 V [CF-20 pp. 32, 34]. Every CF setup, access and width path is charged it. Each hold path charges it to the strobe and gives the data no credit. The read data pay it twice, for the strobe out and the data back. No other path moved, and the totals above are unchanged.

| Path | Before | After |
|---|---|---|
| CF strobe width, 8-bit write | 67.5 ns | 64.3 ns |
| CF address and -CE set up before the strobe | 34.5 ns | 31.3 ns |
| CF write: data setup before -IOWR rises | 393.5 ns | 390.3 ns |
| CF write: data hold after -IOWR rises | 10.5 ns | 7.3 ns |
| CF write: address hold after -IOWR rises | 89.5 ns | 86.3 ns |
| CF read: address hold after -IORD rises | 22.0 ns | 18.8 ns |
| CF read: data at the CPU | 148.0 ns | 141.7 ns |
| CF IORDY low before its first sample | 316.0 ns | 312.8 ns |
| CF IORDY released: read data at the CPU | 32.0 ns | 28.8 ns |

The write data hold is still the tightest CF margin, now 7.3 ns. The IORDY pull-up path and the cycle time don't pass through a resistor.

**What `design-board-periphery` changed.** The CF card now sits in the owner's unterminated CF-to-IDE adapter, on an IDE cable of 15 cm or less, with the 33 Ω at the board's header (its design D13). `cf_cable_pf`, 20 pF a line, budgets the cable and the adapter. 15 cm of 3M 3365 ribbon at 47.5 pF/m is about 7 pF [3M-3365 p. 1], and the rest covers the headers, the adapter's traces and its socket [decided: design]. It joins the card's 50 pF in `cf_series`, which rises from 3.16 ns to 4.42 ns. It also joins IORDY's 30 pF in the pull-up path. No other path moved, and the totals above are unchanged: 82 paths, 0 failing. Every CF path's margin, before and after:

| Path | Before | After |
|---|---|---|
| CF strobe width, 8-bit write | 64.3 ns | 63.1 ns |
| CF address and -CE set up before the strobe | 31.3 ns | 30.1 ns |
| CF write: data setup before -IOWR rises | 390.3 ns | 389.1 ns |
| CF write: data hold after -IOWR rises | 7.3 ns | 6.1 ns |
| CF write: address hold after -IOWR rises | 86.3 ns | 85.1 ns |
| CF read: address hold after -IORD rises | 18.8 ns | 17.6 ns |
| CF read: data at the CPU | 141.7 ns | 139.2 ns |
| CF IORDY low before its first sample | 312.8 ns | 311.6 ns |
| CF IORDY released: read data at the CPU | 28.8 ns | 27.6 ns |
| CF IORDY risen through its pull-up within a cycle | 103.6 ns | 92.7 ns |
| CF cycle time, two back-to-back loads | 398.5 ns | 398.5 ns |

The write data hold is still the tightest CF margin, now 6.1 ns. The model has no term for an AC terminator, which is why the adapter must be unterminated (`ide-port`).

**Adding a path.** Add a `[[path]]` table to the figures file. Any new figure needs its source tag, and the run should show the new path's margin.
