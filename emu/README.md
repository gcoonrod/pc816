# emu/

PC816's emulator workspace (design D16). For now it holds only the regression gate for the 65C816 core. The bus, the device models and the rule checker come in a later change.

| Path | What it is |
|---|---|
| `Cargo.toml` | The workspace. It depends on the project's fork of `m65c816`, pinned to one commit. |
| `rust-toolchain.toml` | Rust 1.100.1, as pinned in `docs/tools.md` |
| `cpu-gate/src/bin/sst-gate.rs` | The gate: every SingleStepTests/65816 test against the core |
| `cpu-gate/tests/probes.rs` | The behaviour probes, run by `cargo test` |
| `cpu-gate/src/bin/throughput.rs` | The core's speed on an instruction mix |
| `scripts/fetch-suite.sh` | Fetches the suite at its pinned commit into `suite/` |
| `suite/` | The fetched suite. Git ignores it, so it's never committed. |

## Running the gate

From `emu/`:

```sh
scripts/fetch-suite.sh   # once
cargo gate               # all 5,080,400 SingleStepTests
cargo test               # the behaviour probes
```

- **`scripts/fetch-suite.sh`** fetches SingleStepTests/65816 at commit `307c63f5673c8c6b861c52f71ddb89212a227480` (2026-10-16). That is about 460 MB to download and 2.6 GB on disk. Run it again and it only checks the commit. It fails if `suite/65816` holds anything else.
- **`cargo gate`** prints a pass count for each mode, then `PASS` and exits 0, or lists each kind of difference with an example, prints `FAIL` and exits 1. It exits 2 if the suite is missing or incomplete. A different suite directory can be given as an argument.
- **`cargo test`** runs the probes (below).

**What the gate compares,** for every test:
- the final registers and memory;
- on every cycle: the address, the data, VDA, VPA, VPB and RWB.

**What it doesn't compare:**
- **E, M and X.** The core doesn't drive those pins, and PC816 doesn't use them (design D16).
- **MLB.** PC816 doesn't use it. The core's MLB differs from the suite on the internal cycles of 28 native-mode read-modify-write opcodes [measured: spike, 2026-12-17].

## The rule for upstream changes

The core is the project's fork, `gcoonrod/m65c816`. `Cargo.toml` pins it to commit `88c99b904b6d3520b51b91d96e0229a1c9e0803e`, which is upstream's version 0.2.4 and the head of the fork's `pc816` branch. **A change from upstream (`harrowm/m65c816`) is merged into `pc816` only after `cargo gate` and `cargo test` both pass on it:**

1. In the fork, merge upstream into a new branch and push it.
2. Here, set `rev` in `Cargo.toml` to that branch's head.
3. Run `cargo gate` and `cargo test`.
4. If both pass, merge the branch into `pc816` and keep the new `rev`. If either fails, put `rev` back.

## Measured throughput

`cargo throughput` runs 400 million cycles of an instruction mix from the spike: native mode, 16-bit registers, an indexed load, an add, a store, an increment, a subroutine call and a counted loop.

**Result:** 1,332 to 1,429 million cycles a second over three runs, which is 167 to 179 times real time at 8 MHz [measured: owner's Mac (Apple M5 Pro), 2026-12-18]. The target is at least 10 times real time.

A full `cargo gate` run takes about 0.6 s once the suite is in the file cache [measured: owner's Mac, 2026-12-18].

## The probes

These cover what the suite doesn't: each of its tests is one instruction with the interrupt lines idle.

| Probe | Source |
|---|---|
| IRQ ignored while I is set, in native mode and after reset | [WDC-816 p. 13; WDC-816 p. 15] |
| A native IRQ pushes PBR, PCH, PCL and P, then clears D and sets I | [WDC-816 p. 13; WDC-816 p. 52] |
| An emulation-mode IRQ pushes three bytes, with B clear, and clears D | [WDC-816 p. 49; WDC-816 p. 52] |
| An emulation-mode RTI takes 6 cycles and doesn't pull PBR | [WDC-816 p. 42; WDC-816 p. 49] |
| MVN takes an IRQ between bytes, then finishes the move | [inference]: the datasheet doesn't say |
| In emulation mode with D = $0000, (dp), (dp),Y and (dp,X) take a pointer at $FF from $FF and $00; [dp] doesn't wrap | [inference]: the datasheet doesn't say |
| WAI with I set: an IRQ resumes the next instruction without the handler | [WDC-816 p. 52] |
| STP: IRQ and NMI don't restart it; reset does | [WDC-816 p. 52] |

## The suite and the datasheet disagree on one internal cycle

On the internal cycle of a read-modify-write instruction with M = 1, the suite puts the operand's address on the bus, and the datasheet's cycle tables put that address plus one [WDC-816 pp. 36–42]. The core follows the suite, so the gate passes, and an emulator bus trace shows the suite's address. VDA and VPA are both low on that cycle, so PC816's decode, which is qualified by VDA, never acts on it (design D16, risks).
