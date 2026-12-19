# logic/

PC816's GAL equations (`write-gal-equations` design D9). Each GAL has a galette source, `<gal>.pld`, and its committed JEDEC file, `<gal>.jed`. The rest of this file gives each GAL's part, programmer entry and pinout, which the schematic takes from here.

Source tags follow `docs/vdp-uart-guide/README.md`. Keys are in `parts/sources.md` and the guide's `sources.md`.

## Commands

From the repository's root:

```sh
logic/build.sh            # build every .pld into its .jed, with the galette pinned in docs/tools.md
logic/build.sh --check    # fail, naming the GAL, if a committed .jed differs from what its source builds to
(cd emu && cargo test -p pc816-gal)   # evaluate every .jed against its model, the bus simulation and the pin tables
```

- `build.sh` stops, with exit status 2, if galette is missing or isn't the pinned version.
- galette's `.fus`, `.pin` and `.chp` listings are rebuilt, never committed.
- The tests in `emu/gal` read the committed `.jed` files, so run `logic/build.sh` first after editing a source.

## Bench references: `sim/`

`sim/` holds VCD files from the bus simulation, as references for the logic analyser on the bench (design D8). There is a read and a write of each I/O-bus device, the flash, and the cartridge's I/O. The interrupt status register is read-only, so it has only a read. Each run is an opcode fetch, the access, and another fetch. The RTC's two files also write the index first. The CF read and the cartridge read include extra waits from IORDY and /WAIT. Open them in any VCD viewer, such as GTKWave or Surfer.

- **Time:** a step is one 32 MHz edge, 31.25 ns. The CPU's address change is drawn 15.625 ns after the PHI2 fall that ends a cycle.
- **Signals:** every net of the GALs, both latches and the clock flip-flops, with the buses grouped as vectors: A[15:0], BB[7:0] (the CPU's D0–D7 at the bank latch), A[23:16], K[1:0], DC[2:0], FA[18:16], S[3:1], RS[3:0], LDC[2:0], LA[3:0] and IOD[7:0].
- **Data:** the device stubs drive fixed bytes, described in `emu/gal/src/sim/mod.rs`. An `x` on BB or IOD means a byte the run doesn't give. On any other net, `x` is an error, and the simulation would have failed.

After a change to a source, rebuild it, then regenerate the references from the repository's root:

```sh
logic/build.sh
(cd emu && cargo run -q -p pc816-gal --example references)   # rewrite logic/sim/*.vcd
```

`emu/gal/tests/references.rs` reruns every reference and fails if a committed file differs. The runs are listed in `emu/gal/src/sim/reference.rs`.

## Programming

The 22V10s use minipro's `ATF22V10C(UES)` entry, and the 16V8s `ATF16V8C` (`docs/tools.md`, which says why, and why the `…CEXT` entries must not be used).

```sh
minipro -p 'ATF22V10C(UES)' -w logic/<gal>.jed   # write a 22V10
minipro -p 'ATF22V10C(UES)' -m logic/<gal>.jed   # read it back and compare with the file
minipro -p ATF16V8C -w logic/<gal>.jed           # write a 16V8
minipro -p ATF16V8C -m logic/<gal>.jed           # read it back and compare
```

- The security fuse stays unprogrammed, so every part can be read back and compared with its file (design D9).
- minipro warns "JED file doesn't match the selected device!" for a 16V8 and carries on. That is expected (`docs/tools.md`).
- Label each part with its GAL's name and the short commit hash of its `.jed`.

## The GALs

Each section gives the part, its programmer entry, and its pins. In each pin table, **Signal** is the name in the source's pin list, and **Dir** is `in`, `out`, `io`, `clk`, `oe`, `power` or `nc` (a spare pin, left unconnected). A test in `emu/gal` fails if a table and its source's pin list differ.

**Conventions in the sources:**
- A pin takes its net's name without the slash, because galette's names are letters and digits only. So `RAM0OE` is the net /RAM0_OE. An active-low output's equation is written `/NAME = …`, and a term asserts an active-low input by writing `/NAME`.
- galette 0.3.0 reads each equation from one line. It has no continuation lines, so long equations are long lines.
- Each source's header names the design decisions it implements, and lists every pin with where it connects.

**Spare pins** [MC-22V10 p. 8; MC-16V8C p. 9; measured on the fuse maps by `emu/gal`]:
- Every spare pin is left unconnected. The parts' pin keepers hold a floating input at its last level.
- On a 22V10, galette leaves an unused macrocell's output off, so its pin is an input.
- On a 16V8, galette leaves an unused macrocell **driving its pin**, in simple mode and in registered mode alike. Those pins must never be tied to a supply or a signal. The tables mark them "driven".

### Address GAL: `address.pld`

Part: ATF22V10C-7PX, minipro `ATF22V10C(UES)`. Design D1, D2. All 8,192 input combinations are tested against `model::address`.

| Pin | Signal | Dir | Connects to | Notes |
|---|---|---|---|---|
| 1 | A15 | in | CPU A15 | |
| 2 | A14 | in | CPU A14 | |
| 3 | A13 | in | CPU A13 | |
| 4 | A12 | in | CPU A12 | |
| 5 | A11 | in | CPU A11 | |
| 6 | A10 | in | CPU A10 | |
| 7 | A9 | in | CPU A9 | |
| 8 | A8 | in | CPU A8 | |
| 9 | A7 | in | CPU A7 | |
| 10 | A6 | in | CPU A6 | |
| 11 | A5 | in | CPU A5 | |
| 12 | GND | power | ground | |
| 13 | VDA | in | CPU VDA | |
| 14 | CS2B | out | VIA select buffer, then both VIAs' CS2B | low for a data access to `$xx:DF00–$xx:DF1F`, any bank; one product term |
| 15 | R1 | out | memory GAL R1 | region code, high bit |
| 16 | R0 | out | memory GAL R0 | region code, low bit |
| 17 | DC2 | out | wait-state GAL DC2; I/O latch | device code, high bit |
| 18 | DC1 | out | wait-state GAL DC1; I/O latch | |
| 19 | DC0 | out | wait-state GAL DC0; I/O latch | |
| 20 | NC | nc | | spare; output off |
| 21 | NC | nc | | spare; output off |
| 22 | NC | nc | | spare; output off |
| 23 | VPA | in | CPU VPA | a macrocell pin used as an input |
| 24 | VCC | power | +5 V | |

### Memory GAL: `memory.pld`

Part: ATF22V10C-7PX, minipro `ATF22V10C(UES)`. Design D1, D2, D11. All 8,192 input combinations are tested against `model::memory`. It has no spare pin.

Every /OE carries PHI2, so a memory drives the system data bus only while PHI2 is high, and each hand-off on that bus has a gap (design D11). The flash's /OE repeats each term with /L instead of PHI2, so it stays on through the flash's wait. L falls a quarter into the access's first cycle and rises just after its last PHI2 fall, so it doesn't change at W1's rise, where PHI2 does, and the two terms hand over without a hazard. RDY would change with PHI2 there.

| Pin | Signal | Dir | Connects to | Notes |
|---|---|---|---|---|
| 1 | PHI2 | in | PHI2 from '244 #1 | gates the RAMs' /WE and every /OE |
| 2 | A16 | in | bank latch A16 | |
| 3 | A17 | in | bank latch A17 | |
| 4 | A18 | in | bank latch A18 | |
| 5 | A19 | in | bank latch A19 | |
| 6 | A20 | in | bank latch A20 | |
| 7 | A21 | in | bank latch A21 | |
| 8 | A22 | in | bank latch A22 | |
| 9 | A23 | in | bank latch A23 | |
| 10 | R1 | in | address GAL R1 | |
| 11 | R0 | in | address GAL R0 | |
| 12 | GND | power | ground | |
| 13 | RWB | in | CPU RWB | |
| 14 | RAM0OE | out | RAM 0 (banks `$00–$07`) /OE | active low; only while PHI2 is high |
| 15 | RAM0WE | out | RAM 0 /WE | active low; only while PHI2 is high |
| 16 | RAM1OE | out | RAM 1 (banks `$08–$0F`) /OE | active low; only while PHI2 is high |
| 17 | RAM1WE | out | RAM 1 /WE | active low; only while PHI2 is high |
| 18 | FLASHCE | out | flash /CE; wait-state GAL /FLASH_CE | active low; boot-window writes select nothing |
| 19 | FLASHOE | out | flash /OE | active low; while PHI2 is high, or L is low |
| 20 | ROMSEL | out | slot buffer, then the slot's /ROMSEL; wait-state GAL /ROMSEL | active low |
| 21 | BANK0 | out | wait-state GAL BANK0 | high for bank `$00` |
| 22 | BOOTWIN | out | boot GAL BOOTWIN | high for a memory cycle at `$00:E000–$00:FFFF` |
| 23 | L | in | wait-state GAL L | holds the flash's /OE through its wait |
| 24 | VCC | power | +5 V | |

### VIA GAL: `via.pld`

Part: ATF16V8C-7PU in simple mode, minipro `ATF16V8C`. Design D1; arch D12. All 64 input combinations are tested against `model::via`. Every output is one product term of one input, so each adds one `gal_tpd`, as the budget assumes.

| Pin | Signal | Dir | Connects to | Notes |
|---|---|---|---|---|
| 1 | NC | nc | | spare input |
| 2 | A0 | in | CPU A0 | |
| 3 | A1 | in | CPU A1 | |
| 4 | A2 | in | CPU A2 | |
| 5 | A3 | in | CPU A3 | |
| 6 | A4 | in | CPU A4 | chooses VIA 1 (low) or VIA 2 (high) |
| 7 | RWB | in | CPU RWB | |
| 8 | NC | nc | | spare input |
| 9 | NC | nc | | spare input |
| 10 | GND | power | ground | |
| 11 | NC | nc | | spare input |
| 12 | NC | nc | | spare macrocell, driven: leave unconnected |
| 13 | CS1V2 | out | VIA select buffer, then VIA 2's CS1 | |
| 14 | CS1V1 | out | VIA select buffer, then VIA 1's CS1 | |
| 15 | RWBV | out | VIA select buffer, then both VIAs' RWB | |
| 16 | RS3 | out | VIA select buffer, then both VIAs' RS3 | |
| 17 | RS2 | out | VIA select buffer, then both VIAs' RS2 | |
| 18 | RS1 | out | VIA select buffer, then both VIAs' RS1 | |
| 19 | RS0 | out | VIA select buffer, then both VIAs' RS0 | |
| 20 | VCC | power | +5 V | |

### Boot GAL: `boot.pld`

Part: ATF16V8C-7PU in registered mode, minipro `ATF16V8C`. Design D1. It replaces the architecture's 74HCT175 and the A16–A18 mux. Every switch setting, every later switch change and every mux input are tested against `model::Boot`.

- **The image switches** each switch to ground against a pull-up, as switches 4–8 do, so an ON switch reads low and means 1 (`boot-rom` spec) [decided: design].
- **The registers** take the switches on RSTCLK's rising edge and hold them until the next one. They power up low, so S1–S3 read high, block 7, until reset is first released [MC-16V8C p. 6].
- **FA16–FA18** carry a consensus term each, so the mux doesn't glitch when BOOTWIN changes with both inputs high.

| Pin | Signal | Dir | Connects to | Notes |
|---|---|---|---|---|
| 1 | RSTCLK | clk | /RESET, from the '14's gate 5, pin 10 (power-and-reset D6) | rises once, when reset is released |
| 2 | SW1 | in | image switch 1, with its pull-up | low when ON |
| 3 | SW2 | in | image switch 2, with its pull-up | low when ON |
| 4 | SW3 | in | image switch 3, with its pull-up | low when ON |
| 5 | BOOTWIN | in | memory GAL BOOTWIN | |
| 6 | A16 | in | bank latch A16 | |
| 7 | A17 | in | bank latch A17 | |
| 8 | A18 | in | bank latch A18 | |
| 9 | NC | nc | | spare input |
| 10 | GND | power | ground | |
| 11 | OE | oe | ground | enables the registered outputs |
| 12 | NC | nc | | spare macrocell, driven: leave unconnected |
| 13 | NC | nc | | spare macrocell, driven: leave unconnected |
| 14 | S3 | out | probe header (if the schematic change gives it a pin) | latched block number, bit 2 |
| 15 | S2 | out | probe header (likewise) | bit 1 |
| 16 | S1 | out | probe header (likewise) | bit 0 |
| 17 | FA18 | out | flash A18 | |
| 18 | FA17 | out | flash A17 | |
| 19 | FA16 | out | flash A16 | |
| 20 | VCC | power | +5 V | |

### Wait-state GAL: `waitstate.pld`

Part: ATF22V10C-7PX, minipro `ATF22V10C(UES)`. Design D6. Tested in the bus simulation (`emu/gal/src/sim.rs`) against `model::waitstate`, for every class, RWB and IORDY or /WAIT pattern, after every kind of access.

- **Q2 and IOLE** were added to design D1's list for the glitch rule [decided: owner, 2026-12-18]. Every term that turns on at a PHI2 fall also carries Q2, so none can turn on at a rise. The flash write's start term carries Q2 as well, so the flash's /WE starts at T1's Q2 rise, after /HOLD has settled [decided: owner, 2026-12-18]. IOLE replaces /HOLD as the I/O latch's LE, and opens the latch only at the Q2 rise after /HOLD rises. The slot's address latch stays on /HOLD.
- **The state.** RDY low is a wait, and K1 K0 count it: 00, 01, 11 and 10 for T1, W1, W2 and W3. RDY high is a final or unwaited cycle. K never depends on IORDY or /WAIT, so a sample taken while either changes can only lengthen the access by a cycle.
- **At power-up** the registers are low [MC-22V10 p. 7]: RDY low, K 00 and /HOLD low, until the first PHI2 rise. The CPU is held in reset then, and the RTC ignores every access while VCC is below VPF and for tRPU, 20–200 ms, after it rises [MX-RTC pp. 6, 12].
- **Each registered output is active high** in the source, so a name on an equation's right-hand side reads its pin. galette reads a registered 22V10 pin on the right-hand side as its register's Q (galette 0.3.0 `gal.rs`, `needs_flip`), and an active-low register's Q is its pin's complement.

| Pin | Signal | Dir | Connects to | Notes |
|---|---|---|---|---|
| 1 | PHI2 | clk | PHI2 from '244 #1 | the register clock, and an array input |
| 2 | Q2 | in | FF_C Q ('74 #2) | a quarter cycle behind PHI2 |
| 3 | RWB | in | CPU RWB | |
| 4 | IORDY | in | CF IORDY, 1 kΩ pull-up | sampled only at a CF access's final rise |
| 5 | WAIT | in | slot buffer, then the slot's /WAIT, pulled up | sampled only at a ROM-window or cartridge I/O access's final rise |
| 6 | FLASHCE | in | memory GAL FLASHCE | flash class |
| 7 | ROMSEL | in | memory GAL ROMSEL | ROM-window class |
| 8 | BANK0 | in | memory GAL BANK0 | qualifies every I/O class |
| 9 | DC2 | in | address GAL DC2 | |
| 10 | DC1 | in | address GAL DC1 | |
| 11 | DC0 | in | address GAL DC0 | |
| 12 | GND | power | ground | |
| 13 | NC | nc | | spare input |
| 14 | IOLE | out | I/O latch LE | high is transparent |
| 15 | RDY | out | clock and RDY buffer channel 2 and 470 Ω, then CPU RDY; clock-term GAL RDY | registered |
| 16 | IOWR | out | UART /IOW, RTC (through the I/O select GAL), clock and RDY buffer channel 5 to CF -IOWR; write-protect jumper, then flash /WE | active low |
| 17 | IORD | out | UART /IOR, RTC and VDP (through the I/O select GAL), clock and RDY buffer channel 4 to CF -IORD; interrupt GAL | active low |
| 18 | IOSEL | out | slot buffer, then the slot's /IOSEL | active low |
| 19 | SLOTBUFOE | out | slot data buffer /OE | active low |
| 20 | L | out | I/O select GAL L | |
| 21 | HOLD | out | I/O select GAL, interrupt GAL, slot address latch LE | /HOLD, registered; low through a bank-0 I/O access |
| 22 | K1 | out | probe header (if the schematic change gives it a pin) | registered |
| 23 | K0 | out | probe header (likewise) | registered |
| 24 | VCC | power | +5 V | |

### I/O select GAL: `ioselect.pld`

Part: ATF22V10C-7PX, minipro `ATF22V10C(UES)`. Design D5, D7. All 256 input combinations are tested against `model::ioselect`. Each strobe is one product term, and a three-valued test of every /IORD, /IOWR, /HOLD and L edge, from every input state, finds no glitch on any output.

| Pin | Signal | Dir | Connects to | Notes |
|---|---|---|---|---|
| 1 | LDC2 | in | I/O latch, DC2 | |
| 2 | LDC1 | in | I/O latch, DC1 | |
| 3 | LDC0 | in | I/O latch, DC0 | |
| 4 | LA0 | in | I/O latch, A0 | picks the RTC's port |
| 5 | IORD | in | wait-state GAL /IORD | |
| 6 | IOWR | in | wait-state GAL /IOWR | |
| 7 | HOLD | in | wait-state GAL /HOLD | |
| 8 | L | in | wait-state GAL L | |
| 9 | NC | nc | | spare input |
| 10 | NC | nc | | spare input |
| 11 | NC | nc | | spare input |
| 12 | GND | power | ground | |
| 13 | NC | nc | | spare input |
| 14 | UARTCS | out | UART /CS2 | active low |
| 15 | CFCS0 | out | clock and RDY buffer channel 6, then CF -CS0 | active low |
| 16 | CFCS1 | out | clock and RDY buffer channel 7, then CF -CS1 | active low |
| 17 | RTCCS | out | RTC /CS | active low |
| 18 | AS | out | RTC AS | active high: writes to `$DF60` |
| 19 | RTCDS | out | RTC DS | active low: reads of `$DF61` |
| 20 | RTCRW | out | RTC R/W | active low: writes of `$DF61` |
| 21 | CSR | out | VDP ~CSR | active low |
| 22 | CSW | out | VDP ~CSW | active low |
| 23 | IOBUFOE | out | I/O data buffer /OE | active low; ends at L |
| 24 | VCC | power | +5 V | |

### Interrupt GAL: `interrupt.pld`

Part: ATF22V10C-7PX, minipro `ATF22V10C(UES)`. Design D4; `interrupts` spec. All 4,096 input combinations are tested against `model::interrupt`.

| Pin | Signal | Dir | Connects to | Notes |
|---|---|---|---|---|
| 1 | VIA1IRQ | in | VIA 1 IRQB | low requests; status bit 0 |
| 2 | VIA2IRQ | in | VIA 2 IRQB | low requests; bit 1 |
| 3 | UARTINT | in | UART INTRPT | high requests; bit 2 |
| 4 | VDPINT | in | VDP ~INT, 4.7 kΩ pull-up | low requests; bit 3 |
| 5 | RTCIRQ | in | RTC IRQ, 4.7 kΩ pull-up | low requests; bit 4 |
| 6 | CFINTRQ | in | CF INTRQ, 10 kΩ pull-down | high requests; bit 5 |
| 7 | SLOTIRQ | in | slot buffer, then the slot's /IRQ, 4.7 kΩ pull-up | low requests; bit 6 |
| 8 | LDC2 | in | I/O latch, DC2 | |
| 9 | LDC1 | in | I/O latch, DC1 | |
| 10 | LDC0 | in | I/O latch, DC0 | |
| 11 | IORD | in | wait-state GAL /IORD | |
| 12 | GND | power | ground | |
| 13 | HOLD | in | wait-state GAL /HOLD | |
| 14 | IRQ | out | CD74HCT14 inverter, then CPU IRQB | high while any source requests |
| 15 | D0 | io | I/O bus D0 | driven only during a held read of `$DFC0` |
| 16 | D1 | io | I/O bus D1 | |
| 17 | D2 | io | I/O bus D2 | |
| 18 | D3 | io | I/O bus D3 | |
| 19 | D4 | io | I/O bus D4 | |
| 20 | D5 | io | I/O bus D5 | |
| 21 | D6 | io | I/O bus D6 | |
| 22 | D7 | io | I/O bus D7 | the OR of D0–D6 |
| 23 | NC | nc | | spare; output off |
| 24 | VCC | power | +5 V | |

#### The sources and their pulls

Design D4. Each source counts as requesting at its own active level (`interrupts` spec). Every line that floats when idle is pulled to its idle level.

| Source | Output | Active | Pull on the board |
|---|---|---|---|
| VIA 1, VIA 2 IRQB | push-pull on the W65C22S [WDC-VIA p. 25] | low | none |
| UART INTRPT | push-pull [TI-UART p. 4] | high | none |
| VDP ~INT | driven, VOH ≥ 2.4 V [TI-9118 p. 4-1; TI-DM p. 2-11] | low | 4.7 kΩ up, as on rev 2, for when the VDP is in reset |
| RTC IRQ | open drain, high-impedance when idle [MX-RTC p. 10] | low | 4.7 kΩ up |
| CF INTRQ | three-state, type OZ1 [CF-20 pp. 25, 28, 32] | high | 10 kΩ down, for an empty socket or a card with nIEN set |
| slot /IRQ | open drain (`expansion-slot` spec) | low | 4.7 kΩ up, for an empty slot |

- **The pulls beat the pin keepers.** The GAL's pin keepers are overdriven by 40 µA, typically [MC-22V10 p. 8]. That is 125 kΩ at 5 V, well above every pull here.
- **A slow edge is harmless.** IRQ may chatter while the RTC's or the slot's open-drain line rises through its pull-up. IRQB is level-sensitive, so a handler that then reads `$00` from the status register just returns (design D10's risks).

#### IRQB, NMIB and the reset tree: the CD74HCT14E

Design D4, and power-and-reset D6. One CD74HCT14E, active [TI-HCT14 p. 15], buffers both interrupt lines to the CPU, and its other three gates make the reset tree. The gate numbers below are a suggestion: the schematic may swap gates within the package.

| Gate | Input (pin) | Output (pin) | Use |
|---|---|---|---|
| 1 | IRQ, from the interrupt GAL's pin 14 (1) | IRQB, to the CPU (2) | one inversion: IRQB is low while any source requests |
| 2 | the shared /NMI line (3) | to gate 3 (4) | first of two inversions |
| 3 | gate 2's output (5) | NMIB, to the CPU (6) | NMIB follows the /NMI line |
| 4 | the supervisor's RST, with the reset button and the keyboard controller's open-drain output (9) | RST, to the UART's MR and to gates 5 and 6 (8) | high in reset: the UART's MR is active high |
| 5 | gate 4's RST (11) | /RESET, to the CPU's RESB, both VIAs' RESB, the VDP's RESET and the boot GAL's RSTCLK, pin 1 (10) | low in reset; rises once, when reset is released |
| 6 | gate 4's RST (13) | /RESET_EXT, through 33 Ω each, to the slot's /RESET and the CF's -RESET (12) | low in reset; a short on either line loads only this gate |

- **The /NMI line.** The keyboard controller and the cartridge each pull it low only through an open-drain output. The board pulls it up with 3.3 kΩ (`interrupts` spec).
- **The reset tree.** The supervisor's RST is open drain, and rises slowly through its pull-up. Gate 4 turns it into one clean edge, and gates 5 and 6 restore the polarity, as gates 2 and 3 do for NMIB. So the boot GAL's clock rises once per reset (design D1's risks). The slot and the CF card have their own gate, so a short on either leaves the on-board reset working. The supervisor and its sources are in [hw/power-and-reset.md](../hw/power-and-reset.md), and the levels are rows L26–L32 below.
- **Levels in.** The '14 switches high at VT+ ≤ 1.9 V and low at VT− ≥ 0.5 V, at 4.5 V [TI-HCT14 p. 5]. So the GAL's high of 2.4 V or more passes [MC-22V10 p. 4].
- **Levels out.** Its high is at least 3.98 V at 4 mA and 4.5 V, or 3.84 V up to 85 °C [TI-HCT14 p. 5]. The CPU's IRQB and NMIB need 0.8 × VDD, which is 3.6 V at 4.5 V [WDC-816 p. 25]. A plain HCT output, high at 2.4 V, would fail this.

#### Why NMIB falls once per pulse

NMIB is edge-sensitive. Every high-to-low transition starts an NMI, even while an earlier one is being serviced [WDC-816 p. 14]. So a pulse on the /NMI line must give exactly one fall at NMIB, and one rise.

- **The fall** is the open-drain driver's, fast and clean.
- **The rise** is the 3.3 kΩ pull-up charging the line's capacitance, slow enough that noise rides on it. A plain input would cross its threshold back and forth, and each extra crossing downward would be another NMI.
- **The hysteresis prevents it.** The '14's input switches high at VT+ and switches back only below VT−, at least 0.4 V lower, at 4.5 V [TI-HCT14 p. 5]. Once the rising line crosses VT+, noise of less than 0.4 V can't take it back across VT−. Gate 2 switches once, and gate 3 restores the polarity, so NMIB rises once.
- **Why not a spare buffer channel.** The ACT channels of the clock and RDY buffer were ruled out for NMIB. Their inputs need edges faster than 8 ns/V [TI-ACT245 p. 5], which a pull-up's rise isn't (design D4).

### Clock-term GAL: `clockterm.pld`

Part: ATF16V8C-7PU in simple mode, minipro `ATF16V8C`. Harden D1. All 16 input combinations are tested against `model::clockterm`.

| Pin | Signal | Dir | Connects to | Notes |
|---|---|---|---|---|
| 1 | Q1 | in | FF_A Q ('74 #1), before '244 #1 | PHI2 |
| 2 | Q2 | in | FF_C Q ('74 #2) | |
| 3 | RDY | in | wait-state GAL RDY, before the clock and RDY buffer | |
| 4 | RWB | in | CPU RWB | |
| 5 | NC | nc | | spare input |
| 6 | NC | nc | | spare input |
| 7 | NC | nc | | spare input |
| 8 | NC | nc | | spare input |
| 9 | NC | nc | | spare input |
| 10 | GND | power | ground | |
| 11 | NC | nc | | spare input |
| 12 | NC | nc | | spare macrocell, driven: leave unconnected |
| 13 | NC | nc | | spare macrocell, driven: leave unconnected |
| 14 | NC | nc | | spare macrocell, driven: leave unconnected |
| 15 | NC | nc | | spare macrocell, driven: leave unconnected |
| 16 | NC | nc | | spare macrocell, driven: leave unconnected |
| 17 | NC | nc | | spare macrocell, driven: leave unconnected |
| 18 | DOE | out | FF_D D ('74 #1) | FF_D's Q is the CPU '245's /OE |
| 19 | DLE | out | FF_B D ('74 #2) | FF_B's Q is the bank latch's LE |
| 20 | VCC | power | +5 V | |

## The clock and RDY buffer

An SN74ACT245N with DIR tied, which replaced '244 #2 in harden D7. It lifts GAL outputs and the can's clock to CMOS levels for receivers that need more than a GAL's 2.4 V high. Design D7 gives it its channels. Each channel delays its signal by 1–9 ns [TI-ACT245 p. 6], which the budget carries.

| Channel | In: A pin | Out: B pin | Carries | From |
|---|---|---|---|---|
| 1 | 2 | 18 | the 32 MHz can, to all four '74 clock pins. A 0 Ω link selects the buffer, and a second 0 Ω link bypasses it, for the bench only. | harden D3 |
| 2 | 3 | 17 | the wait-state GAL's RDY, then 470 Ω, to the CPU's RDY: a CMOS high for its 0.8 × VDD [WDC-816 p. 25] | arch D3; harden D7, L2 |
| 3 | 4 | 16 | PHI2, FF_A's Q, then a series resistor, to the slot's PHI2 | arch D1; harden D5 and D7 |
| 4 | 5 | 15 | the wait-state GAL's /IORD, to the CF's -IORD | harden D7, L6 |
| 5 | 6 | 14 | the wait-state GAL's /IOWR, to the CF's -IOWR | harden D7, L6 |
| 6 | 7 | 13 | the I/O select GAL's /CF_CS0, to the CF's -CS0 | design D7 |
| 7 | 8 | 12 | the I/O select GAL's /CF_CS1, to the CF's -CS1 | design D7 |
| 8 | 9 | 11 | spare: A8 tied to ground, B8 left open | |

- **Control pins.** DIR, pin 1, is tied high, which passes A to B. /OE, pin 19, is tied low [TI-ACT245 p. 9]. GND is pin 10, and VCC pin 20 [TI-ACT245 p. 3].
- **The spare input** is tied to ground, because unused inputs must be terminated [TI-ACT245 p. 11].
- **The probe header's PHI2 isn't here.** It comes from a spare output of '244 #1, within `clk_skew` of the CPU's PHI2 (harden D5).
- **Layout.** The CF's lines share the package with the 32 MHz clock. The CF's inputs are Schmitt triggers, and the layout keeps channel 1 apart from them (design risks). The schematic may swap channels for layout, as long as channel 1 stays apart from the CF's.

## Logic levels

Every net that leaves a GAL meets its receiver's VIH. Harden D7's audit, rows L1–L15, covers the nets it already had. Rows L16–L25 cover what this change adds: L16–L23 come from design D10, and L24–L25 from the wait-state GAL's final pinout (task 5.3). Rows L26–L32 cover the reset tree and the CPU's straps, from `design-power-and-reset` (its design D6 and D7). Rows L33–L37 cover VIA 1's parallel-port buffers, from `design-board-periphery` (its design D2 and D5, and [hw/board-periphery.md](../hw/board-periphery.md)). A reset line's low matters as much as its high, so those rows give both. They are checked at a 4.75 V supply, with the 74HCT14's output figures taken at its 4.5 V test point.

| # | Net | Driver: guaranteed high | Receiver: VIH needed | Margin | Result |
|---|---|---|---|---|---|
| L16 | the interrupt sources into the interrupt GAL | VIAs: VDD − 0.4 V at −3.2 mA [WDC-VIA p. 38]. UART: 2.4 V at −1 mA [TI-UART p. 6]. VDP: 2.4 V at −400 µA [TI-9118 p. 4-1]. CF INTRQ: VCC − 0.8 V at −4 mA [CF-20 p. 33]. The RTC's and the slot's open drains: their 4.7 kΩ pull-ups | GAL: 2.0 V [MC-22V10 p. 4] | +0.4 V (UART, VDP) | pass |
| L17 | the interrupt GAL's D0–D7 onto the I/O bus | GAL: 2.4 V at −4 mA [MC-22V10 p. 4] | the I/O '245's B side: 2.0 V [TI-ACT245 p. 5] | +0.4 V | pass |
| L18 | IRQ into the '14 | GAL: 2.4 V [MC-22V10 p. 4] | HCT14: VT+ ≤ 1.9 V at 4.5 V [TI-HCT14 p. 5] | +0.5 V | pass |
| L19 | the '14 into IRQB and NMIB | HCT14: 4.4 V at −20 µA and 4.5 V, VCC − 0.1 V [TI-HCT14 p. 5] | CPU: 0.8 × VDD, 3.6 V at 4.5 V [WDC-816 p. 25] | +0.8 V | pass |
| L20 | the I/O select GAL into the UART, the RTC and the VDP | GAL: 2.4 V [MC-22V10 p. 4] | UART: 2.0 V [TI-UART p. 6]. RTC: 2.2 V [MX-RTC p. 2]. VDP: 2.2 V [TI-9118 p. 4-1] | +0.4 V, +0.2 V, +0.2 V | pass |
| L21 | the I/O select GAL's -CS0 and -CS1, through the clock and RDY buffer, into the CF | GAL: 2.4 V [MC-22V10 p. 4], then the ACT245: 4.4 V at −50 µA [TI-ACT245 p. 6] | ACT245: 2.0 V [TI-ACT245 p. 5]. Then the CF's 0.9 × VCC asked of a host, 4.05 V [CF-20 p. 32, note 1] (as L6) | +0.4 V, then +0.35 V | pass |
| L22 | the latched device code into the I/O select and interrupt GALs | ACT573: 4.4 V at −50 µA [TI-ACT573 p. 6] | GAL: 2.0 V [MC-22V10 p. 4] | +2.4 V | pass |
| L23 | the boot GAL into the flash's A16–A18 | GAL: 2.4 V [MC-22V10 p. 4] | flash: 2.0 V [MC-FLASH p. 12] | +0.4 V | pass |
| L24 | IOLE into the I/O latch's LE | GAL: 2.4 V [MC-22V10 p. 4] | ACT573: 2.0 V [TI-ACT573 p. 5] | +0.4 V | pass |
| L25 | /SLOTBUF_OE into the slot data buffer's /OE | GAL: 2.4 V [MC-22V10 p. 4] | family not chosen yet (L15). As the budget, an SN74ACT245: 2.0 V [TI-ACT245 p. 5] | +0.4 V | pass, if the schematic change picks a TTL-input family, as L15 requires |
| L26 | the supervisor's RST into the '14's gate 4 | High: the DS1813's internal pull-up, 3.5–7.5 kΩ [MX-DS1813 p. 4], loaded only by the '14's ±1 µA [TI-HCT14 p. 5] and the ATmega4809 pin's 0.05 µA [MCHP-4809 p. 469]: ≥ 4.74 V. Low: ≤ 0.4 V at 10 mA [MX-DS1813 p. 4] | HCT14: above VT+, ≤ 1.9 V, to switch high; below VT−'s minimum, 0.5 V, to switch low [TI-HCT14 p. 5] | +2.8 V high, +0.1 V low | pass |
| L27 | the keyboard controller's open drain, and the reset button, into the supervisor's RST | Low only. ATmega4809: ≤ 1.0 V at 15 mA and 5 V [MCHP-4809 p. 469]. The pull-up draws at most 1.6 mA (5.5 V ÷ 3.5 kΩ), where the same output resistance gives ≤ 0.11 V [inference]. The button shorts the pin to ground | DS1813: ≤ 0.4 V for ≥ 1 µs [MX-DS1813 p. 4]. The controller holds it 10 µs (`keyboard-controller` spec) | +0.29 V | pass, by inference from the 15 mA figure |
| L28 | gate 4's RST into the UART's MR, and into gates 5 and 6 | HCT14: 4.4 V at −20 µA [TI-HCT14 p. 5], for the UART's ±10 µA [TI-UART p. 6] and two '14 inputs. Low: ≤ 0.1 V at 20 µA [TI-HCT14 p. 5] | UART: VIH 2.0 V, VIL 0.8 V [TI-UART p. 6], and MR high ≥ 1 µs [TI-UART p. 7]. HCT14: VT+ ≤ 1.9 V [TI-HCT14 p. 5] | +2.4 V high, +0.7 V low. The reset lasts ≥ 100 ms | pass |
| L29 | gate 5's /RESET into the CPU's RESB and both VIAs' RESB | HCT14: 4.4 V at −20 µA [TI-HCT14 p. 5]. The high-state load is the VDP's and the boot GAL's 10 µA each (L30). The CPU's internal pull-up [WDC-816 p. 15] and the VIAs' bus holders [WDC-VIA pp. 36, 38] source current at a high, so they add none. Low: ≤ 0.33 V at 4 mA and 85 °C [TI-HCT14 p. 5] | CPU: 0.8 × VDD, 3.8 V, and 0.2 × VDD, 0.95 V [WDC-816 p. 25]. W65C22S: the same fractions [WDC-VIA p. 38]. RESB low ≥ 2 clocks [WDC-816 p. 15] | +0.6 V high, +0.62 V low | pass |
| L30 | gate 5's /RESET into the VDP's RESET and the boot GAL's RSTCLK, pin 1 | As L29 | VDP: inactive at 3.5–6 V, active at ≤ 0.8 V [TI-9118 p. 4-1], held ≥ 3 µs [TI-DM p. 2-5]; 10 µA in [TI-9118 p. 4-1]. GAL: VIH 2.0 V, VIL 0.8 V, 10 µA in [MC-16V8C p. 4] | VDP: +0.9 V high, +0.47 V low. GAL: +2.4 V high, +0.47 V low | pass |
| L31 | gate 6's /RESET_EXT, through 33 Ω each, into the CF's -RESET and the slot's /RESET | HCT14: 3.84 V at −4 mA and 85 °C, and ≤ 0.33 V at 4 mA [TI-HCT14 p. 5], less the drop in 33 Ω. A card draws at most 150 µA high and 700 µA low [CF-20 p. 34]: ≥ 3.83 V high, ≤ 0.36 V low at its pin | CF: type I2Z [CF-20 p. 25], VIH 2.0 V and VIL 0.8 V [CF-20 p. 32]. A cartridge: the slot spec sets no threshold. An HC input's 0.7 × VCC is 3.33 V at 4.75 V [inference] | CF: +1.8 V high, +0.44 V low. A cartridge: +0.47 V | pass, if a cartridge's /RESET input draws ≤ 1 mA |
| L32 | the 10 kΩ pull-ups into the CPU's BE and ABORTB | +5 V through 10 kΩ, loaded by the CPU's ±0.2 µA [WDC-816 p. 25]: ≥ 4.748 V | CPU: 0.8 × VDD, 3.8 V [WDC-816 p. 25] | +0.95 V | pass. The leakage is given for 0.4–2.4 V. That it holds up to VDD is inference |
| L33 | VIA 1's CA2 into the data '245's DIR, with 2.2 kΩ to +5 V | Driven: VDD − 0.4 V at −3.2 mA [WDC-VIA p. 38], into the '245's ±1 µA [TI-HCT245 p. 5]: ≥ 4.35 V. Floating in reset: the pull-up against the bus holder's 9 µA at most [WDC-VIA p. 38]: ≥ 4.73 V. Low: ≤ 0.4 V at 3.2 mA [WDC-VIA p. 38], sinking the pull-up's (5.25 − 0.4) V ÷ 2.2 kΩ = 2.2 mA | '245: VIH 2.0 V, VIL 0.8 V [TI-HCT245 p. 4] | +2.35 V high (+2.73 V floating), +0.4 V low | pass |
| L34 | VIA 1's PB0–PB3 into the '125's inputs, each with 2.2 kΩ to +5 V | As L33 | '125: VIH 2.0 V, VIL 0.8 V [TI-HCT125 p. 4] | +2.35 V high (+2.73 V floating), +0.4 V low | pass. The '125's outputs, through 33 Ω to the DB-25, give ≥ 3.64 V and ≤ 0.53 V at 6 mA (`hw/board-periphery.md`) |
| L35 | the second CD74HCT14's outputs into VIA 1's PB4–PB7 and CA1 | HCT14: 4.4 V at −20 µA, ≤ 0.1 V at 20 µA [TI-HCT14 p. 5]. The load is a VIA input's bus holder, ≤ 9 µA high and ≤ 20 µA low [WDC-VIA p. 38] | W65C22S: 0.8 × VDD, 3.8 V, and 0.2 × VDD, 0.95 V [WDC-VIA p. 38] | +0.6 V high, +0.85 V low | pass |
| L36 | the data '245's B side into VIA 1's PA0–PA7, reading the cable | '245: 4.4 V at −20 µA, ≤ 0.1 V at 20 µA [TI-HCT245 p. 5]. The load as L35 | As L35 | +0.6 V high, +0.85 V low | pass |
| L37 | VIA 1's PA0–PA7 into the data '245's B side, driving the cable | VDD − 0.4 V at −3.2 mA: ≥ 4.35 V. ≤ 0.4 V at 3.2 mA [WDC-VIA p. 38]. The load is the '245's ±1 µA [TI-HCT245 p. 5] | '245: VIH 2.0 V, VIL 0.8 V [TI-HCT245 p. 4] | +2.35 V high, +0.4 V low | pass |

**How the earlier rows change:**
- **L3** now covers only /HOLD into the slot address latch's LE. IOLE drives the I/O latch's LE (L24).
- **L4** now carries the address GAL's DC2–DC0 into the I/O latch: still a 22V10 into an ACT573, so it still passes. The latch's A0–A3 come from the CPU, at CMOS levels.
- **L8 and L9** are replaced by L20. The RTC's and the VDP's strobes now come from the I/O select GAL, not the wait-state GAL.
- **L13** covers every GAL-to-GAL net: R1 and R0, DC2–DC0, /FLASH_CE, /ROMSEL, BANK0, BOOTWIN, RDY into the clock-term GAL, and /IORD, /IOWR, /HOLD and L into the I/O select and interrupt GALs.

**Nets with no row.** Some nets go only to the probe header, if the schematic change gives them pins: the boot GAL's S1–S3, and the wait-state GAL's K1 and K0. A logic analyser sets its own threshold, so there is no VIH to meet.

