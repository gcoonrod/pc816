//! The cycle-level bus simulation (write-gal-equations design D8): every GAL's JEDEC file, the clock flip-flops,
//! the bank latch and the I/O latch, stepped at each edge of the 32 MHz oscillator.
//!
//! # The edges
//!
//! The Johnson counter steps (Q1, Q2) = 10, 11, 01, 00 at edges E0 to E3 of each PHI2 cycle (harden D1): E0 makes
//! PHI2 (Q1) rise, E1 makes Q2 rise, E2 makes PHI2 fall and E3 makes Q2 fall. Each edge is one window, in which:
//! - every flip-flop takes the D input it had before the edge: FF_A and FF_C (the counter), FF_B (LE), FF_D (the
//!   CPU '245's /OE), and at E0 the wait-state GAL's registers;
//! - at E2, if RDY was high, the CPU ends its cycle. It holds its address, VDA, VPA and RWB for at least 10 ns
//!   after PHI2 falls, and drives the next cycle's within 30 ns, with its bank byte [WDC-816 p. 27]. The GALs take
//!   PHI2 from the same '244 as the CPU, so they see PHI2 fall before the address changes, and the change is a
//!   second window, between E2 and E3. Its snapshot has `sub` = 1;
//! - the device stubs change IORDY and /WAIT at E1, or at E0 to race RDY's register.
//!
//! Everything else follows combinationally: the GALs, and the bank and I/O latches while they are open.
//!
//! # The hazard check
//!
//! Each window runs Eichelberger's two-phase ternary simulation over the whole network (design D8). Phase A takes
//! every signal the edge changes to unknown (X), and settles the GALs and the latches so that a level can only
//! stay or become unknown. Phase B gives the changed signals their new values and settles again. Then, for every
//! GAL output:
//! - unknown after phase B is a race, and fails;
//! - the same before and after, but unknown after phase A, is a static hazard, and fails;
//! - changed, with a product term that is 0 before and after but unknown after phase A, is a dynamic hazard, and
//!   fails: that term can pulse while the output changes.
//!
//! A register whose D input is unknown at its clock edge is a setup violation, and fails. The exception is RDY's
//! register when the IORDY or /WAIT stub races it: the run then takes the outcome the access names.
//!
//! What isn't checked:
//! - the outputs of the address, VIA, memory and boot GALs, other than the memories' /OE and /WE, in a window where
//!   the CPU's address, VDA, VPA or RWB, or the latched bank, changes [decided: owner, 2026-12-18; design D8];
//! - the interrupt GAL's D0–D7, which are data. Their output enable is checked;
//! - the clock-term GAL's outputs, which feed only flip-flop D inputs, sampled at the next edge. A D input still
//!   unknown at that edge fails as a setup violation.
//!
//! # The data path
//!
//! The simulation follows a byte on the I/O bus as far as the scenarios need. The CPU's write data reaches it
//! while the CPU drives it, the CPU '245 and the I/O data buffer are on, and RWB is low. The device stubs drive it
//! while their select and read strobe are low: the UART with `$20` plus its register number, the VDP with `$40`
//! plus its mode bit, CF -CS0 with `$80` and -CS1 with `$A0` plus the register number (unknown while the card
//! holds IORDY low), the RTC with its indexed register, and the interrupt GAL with the status byte. Two drivers at
//! once fail as contention. The byte the CPU reads is the I/O bus's at the PHI2 fall that ends the access.
//!
//! The RTC stub follows its datasheet [MX-RTC p. 8]: AS's fall latches the index from the I/O bus whether or not
//! /CS is low; a /DS or R/W strobe with /CS high loses the index; R/W's rise with /CS low writes the indexed
//! register.

use crate::T;
use crate::device::{Config as Olmc, Enable, Gal, Term};
use crate::model::waitstate::{self as ws, Class, Edge};
use std::collections::HashMap;
use std::fmt;

pub mod checks;
pub mod reference;
pub mod vcd;

/// One 32 MHz oscillator period, a quarter of a PHI2 cycle, in picoseconds.
pub const QUARTER_PS: u64 = 31_250;

/// One bus cycle the CPU makes, with what the devices do in it.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Access {
    pub bank: u8,
    pub offset: u16,
    pub vda: bool,
    pub vpa: bool,
    pub rwb: bool,
    /// The data the CPU writes. Ignored for a read.
    pub data: u8,
    /// On a read, the byte the '245 passes to the CPU's D0–D7 from the system data bus: unknown unless given.
    pub returns: Option<u8>,
    /// The wait states the device adds by holding IORDY (the CF card) or /WAIT (the slot) low.
    pub extra: u32,
    /// The device releases IORDY or /WAIT at the PHI2 rise where it would otherwise be sampled high, racing RDY's
    /// register. `Some(true)` is the outcome where the register sees it high; `Some(false)`, still low, which adds
    /// one more wait state.
    pub race: Option<bool>,
    /// The interrupt sources' levels change to these at Q2's rise in T1.
    pub irq: Option<[bool; 7]>,
}

impl Access {
    fn new(bank: u8, offset: u16, vda: bool, vpa: bool, rwb: bool, data: u8) -> Access {
        Access { bank, offset, vda, vpa, rwb, data, returns: None, extra: 0, race: None, irq: None }
    }

    /// A data read: VDA high, VPA low.
    pub fn read(bank: u8, offset: u16) -> Access {
        Access::new(bank, offset, true, false, true, 0)
    }

    /// A data write: VDA high, VPA low.
    pub fn write(bank: u8, offset: u16, data: u8) -> Access {
        Access::new(bank, offset, true, false, false, data)
    }

    /// An opcode fetch: VDA and VPA high.
    pub fn fetch(bank: u8, offset: u16) -> Access {
        Access::new(bank, offset, true, true, true, 0)
    }

    /// An operand fetch: VPA high, VDA low.
    pub fn operand(bank: u8, offset: u16) -> Access {
        Access::new(bank, offset, false, true, true, 0)
    }

    /// An internal operation: VDA and VPA low.
    pub fn internal(bank: u8, offset: u16) -> Access {
        Access::new(bank, offset, false, false, true, 0)
    }

    pub fn extra(mut self, waits: u32) -> Access {
        self.extra = waits;
        self
    }

    pub fn race(mut self, seen_high: bool) -> Access {
        self.race = Some(seen_high);
        self
    }

    /// A read whose device returns `byte`.
    pub fn returning(mut self, byte: u8) -> Access {
        self.returns = Some(byte);
        self
    }

    pub fn irq(mut self, levels: [bool; 7]) -> Access {
        self.irq = Some(levels);
        self
    }

    pub fn class(&self) -> Class {
        ws::class_of(self.bank, self.offset, self.vda, self.vpa, self.rwb)
    }

    /// The wait states the device adds, a lost race included.
    pub fn device_waits(&self) -> u32 {
        self.extra + u32::from(self.race == Some(false))
    }

    /// What the design says the access does.
    pub fn expect(&self) -> ws::Expect {
        ws::expect(self.class(), self.rwb, self.offset & 1 == 1, self.device_waits())
    }
}

impl fmt::Display for Access {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        let kind = match (self.vda, self.vpa, self.rwb) {
            (false, false, _) => "internal cycle",
            (true, true, _) => "opcode fetch",
            (false, true, _) => "operand fetch",
            (true, false, true) => "read",
            (true, false, false) => "write",
        };
        write!(f, "${:02X}:{:04X} {kind}", self.bank, self.offset)?;
        if !self.rwb {
            write!(f, " of ${:02X}", self.data)?;
        }
        if self.extra > 0 {
            write!(f, ", {} extra waits", self.extra)?;
        }
        if let Some(seen) = self.race {
            write!(f, ", racing ({})", if seen { "seen ready" } else { "seen not ready" })?;
        }
        Ok(())
    }
}

/// The board's static settings for a run.
#[derive(Clone, Debug)]
pub struct Config {
    /// The image switches that are ON, switch 1 in bit 0.
    pub switches_on: u8,
    /// The interrupt sources' electrical levels, in `model::SOURCES` order.
    pub irq_levels: [bool; 7],
}

impl Default for Config {
    fn default() -> Config {
        Config { switches_on: 0, irq_levels: crate::model::idle_levels() }
    }
}

/// The RTC stub's registers at the start of a run: register `k` holds `rtc_initial(k)`.
pub fn rtc_initial(k: u8) -> u8 {
    k.wrapping_mul(7) ^ 0xA5
}

/// Why a run stopped.
#[derive(Clone, Debug, PartialEq)]
pub enum SimError {
    /// A GAL output can glitch, or is left unknown.
    Hazard { at: String, gal: &'static str, signal: String, what: String, changed: Vec<String>, inputs: Vec<String> },
    /// A register's or flip-flop's D input is unknown at its clock edge.
    Setup { at: String, gal: &'static str, signal: String },
    /// Two drivers on the I/O bus at once.
    Contention { at: String, drivers: Vec<&'static str> },
    /// An access lasted more than 64 cycles.
    Hang { at: String },
    /// Signals still unknown after the power-up cycles.
    Unknown { nets: Vec<String> },
}

impl fmt::Display for SimError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            SimError::Hazard { at, gal, signal, what, changed, inputs } => write!(
                f,
                "{at}: the {gal} GAL's {signal} {what}; the edge changed {}; the GAL's inputs that changed: {}",
                changed.join(", "),
                inputs.join(", ")
            ),
            SimError::Setup { at, gal, signal } => {
                write!(f, "{at}: the {gal}'s {signal} samples an unknown D input (setup)")
            }
            SimError::Contention { at, drivers } => write!(f, "{at}: the I/O bus has two drivers: {}", drivers.join(", ")),
            SimError::Hang { at } => write!(f, "{at}: the access hasn't ended after 64 cycles"),
            SimError::Unknown { nets } => write!(f, "still unknown after power-up: {}", nets.join(", ")),
        }
    }
}

impl std::error::Error for SimError {}

/// The GALs, in the order the network is settled.
const GALS: [&str; 8] = ["address", "via", "memory", "boot", "waitstate", "ioselect", "interrupt", "clockterm"];
/// The GALs decoded only from the CPU's address, the bank, VDA, VPA and RWB (design D8's exemption).
const DECODERS: [&str; 4] = ["address", "via", "memory", "boot"];
/// Their outputs that are checked in every window: the memories' enables, which carry PHI2 (design D11).
const DECODER_CHECKED: [&str; 5] = ["RAM0OE", "RAM0WE", "RAM1OE", "RAM1WE", "FLASHOE"];
/// The nets that decide the decoders' outputs. While one changes, those outputs aren't checked.
fn is_address_net(name: &str) -> bool {
    matches!(name, "VDA" | "VPA" | "RWB")
        || name.strip_prefix('A').and_then(|n| n.parse::<u32>().ok()).is_some_and(|n| n <= 23)
}

/// Every net, in the order traces and VCD files list them.
pub fn net_order() -> Vec<String> {
    let mut v: Vec<String> = ["PHI2", "Q2", "DLE", "LE", "DOE", "OE245", "RDY", "K1", "K0", "HOLD", "L", "IOLE"]
        .iter()
        .map(|s| s.to_string())
        .collect();
    v.extend(["VDA", "VPA", "RWB"].iter().map(|s| s.to_string()));
    v.extend((0..16).rev().map(|i| format!("A{i}")));
    v.extend((0..8).rev().map(|i| format!("BB{i}")));
    v.extend((16..24).rev().map(|i| format!("A{i}")));
    v.extend(
        [
            "CS2B", "R1", "R0", "DC2", "DC1", "DC0", "RAM0OE", "RAM0WE", "RAM1OE", "RAM1WE", "FLASHCE", "FLASHOE",
            "ROMSEL", "BANK0", "BOOTWIN", "FA18", "FA17", "FA16", "S3", "S2", "S1", "CS1V1", "CS1V2", "RWBV", "RS3",
            "RS2", "RS1", "RS0", "IORD", "IOWR", "IOSEL", "SLOTBUFOE", "LDC2", "LDC1", "LDC0", "LA3", "LA2", "LA1",
            "LA0", "UARTCS", "CFCS0", "CFCS1", "RTCCS", "AS", "RTCDS", "RTCRW", "CSR", "CSW", "IOBUFOE",
        ]
        .iter()
        .map(|s| s.to_string()),
    );
    v.extend((0..8).rev().map(|i| format!("IOD{i}")));
    v.extend(
        [
            "IRQ", "VIA1IRQ", "VIA2IRQ", "UARTINT", "VDPINT", "RTCIRQ", "CFINTRQ", "SLOTIRQ", "IORDY", "WAIT", "SW1",
            "SW2", "SW3", "RSTCLK", "OE",
        ]
        .iter()
        .map(|s| s.to_string()),
    );
    v
}

/// The nets an edge changes directly: the clock, the flip-flops and registers, the CPU, the latches and the
/// device stubs' control lines. A check names these as the inputs that changed. The I/O bus's data isn't one.
/// The data buses: the I/O bus, and the CPU's D0–D7 while a device drives them with a byte the run doesn't give.
/// An unknown there is a value, not a race; the bank latch's outputs, which follow D0–D7, are checked instead.
fn may_be_unknown(name: &str) -> bool {
    name.starts_with("IOD") || name.starts_with("BB")
}

pub fn is_primary(name: &str) -> bool {
    (sim_driven(name) && !name.starts_with("IOD")) || matches!(name, "RDY" | "K1" | "K0" | "HOLD") || is_address_net(name)
}

/// The nets the simulation drives itself: the clock, the CPU, the latches and the device stubs.
fn sim_driven(name: &str) -> bool {
    matches!(
        name,
        "PHI2" | "Q2" | "LE" | "OE245" | "VDA" | "VPA" | "RWB" | "IORDY" | "WAIT" | "SW1" | "SW2" | "SW3" | "RSTCLK"
            | "OE" | "LDC2" | "LDC1" | "LDC0"
    ) || crate::model::SOURCE_NETS.contains(&name)
        || ["A", "BB", "LA", "IOD"].iter().any(|p| name.strip_prefix(p).is_some_and(|n| n.parse::<u32>().is_ok()))
}

/// One snapshot of every net, taken after an edge's window has settled.
#[derive(Clone, Debug, PartialEq)]
pub struct Snap {
    /// The edge, counted from the start of the run: edge `4c + q` is edge Eq of cycle `c`.
    pub edge: u64,
    /// 0 for the edge's own window; 1 for the CPU's address change after a PHI2 fall that ends a cycle.
    pub sub: u8,
    pub values: Vec<T>,
    /// Every net after phase A of the window: unknown where it may be changing.
    pub mid: Vec<T>,
}

/// An access's cycles, as the simulated CPU saw them.
#[derive(Clone, Debug, PartialEq)]
pub struct Span {
    /// The cycle of T1 and of the final cycle, counted from the start of the run.
    pub t1: u64,
    pub last: u64,
    /// For a read of an I/O-bus device, the byte on the I/O bus as PHI2 fell at the end.
    pub read: Option<u8>,
}

/// A run's record: a snapshot after every edge, from the window where the first access's address appears.
#[derive(Clone, Debug, PartialEq)]
pub struct Trace {
    pub names: Vec<String>,
    pub snaps: Vec<Snap>,
    /// The accesses, followed by the two opcode fetches the simulation adds so that each access's trailing edges
    /// are recorded.
    pub accesses: Vec<Access>,
    pub spans: Vec<Span>,
    /// The cycle of the first access's T1, counted from the start of the run.
    pub first_t1: u64,
}

impl Trace {
    pub fn net(&self, name: &str) -> usize {
        self.names.iter().position(|n| n == name).unwrap_or_else(|| panic!("no net named {name}"))
    }

    /// The level of `name` once edge `edge`'s windows have settled.
    pub fn at(&self, name: &str, edge: u64) -> T {
        let i = self.net(name);
        let s = self.snap_index(edge).unwrap_or_else(|| panic!("edge {edge} is outside the trace"));
        self.snaps[s].values[i]
    }

    /// The last snapshot of edge `edge`.
    pub fn snap_index(&self, edge: u64) -> Option<usize> {
        let k = self.snaps.partition_point(|s| s.edge <= edge).checked_sub(1)?;
        (self.snaps[k].edge == edge).then_some(k)
    }

    /// The edge `e` of access `i`, counted from the start of the run.
    pub fn edge_of(&self, i: usize, e: Edge) -> u64 {
        4 * (self.spans[i].t1 + u64::from(e.cycle)) + u64::from(e.q.min(3))
    }

    /// The edges at which `name` changes, with its new level, between `from` and `to` inclusive.
    pub fn changes(&self, name: &str, from: u64, to: u64) -> Vec<(u64, T)> {
        let i = self.net(name);
        let mut out = Vec::new();
        for w in self.snaps.windows(2) {
            if w[1].edge >= from && w[1].edge <= to && w[0].values[i] != w[1].values[i] {
                out.push((w[1].edge, w[1].values[i]));
            }
        }
        out
    }

    /// Names edge `edge` by the access whose cycle it falls in.
    pub fn describe(&self, edge: u64) -> String {
        let c = edge / 4;
        let q = (edge % 4) as u8;
        for (i, s) in self.spans.iter().enumerate() {
            if c >= s.t1 && c <= s.last {
                let e = Edge { cycle: (c - s.t1) as u32, q };
                return format!("edge {edge}: access {i} ({}), {e}", self.accesses[i]);
            }
        }
        format!("edge {edge}: before the first access")
    }
}

struct Inst {
    name: &'static str,
    gal: Gal,
    /// (pin, net) for each pin the GAL reads, and for each pin it drives.
    inputs: Vec<(usize, usize)>,
    outputs: Vec<(usize, usize)>,
    /// The macrocells of the interrupt GAL's data pins.
    data_olmcs: Vec<usize>,
    dirty: bool,
}

#[derive(Clone)]
struct GalSnap {
    levels: Vec<T>,
    regs: Vec<T>,
}

struct Cpu {
    queue: Vec<Access>,
    /// The access whose address is on the bus.
    bus: usize,
    /// The access whose cycle this is, and the cycles since its T1.
    owner: usize,
    cycle: u32,
    /// The CPU ended `owner`'s last cycle at the latest PHI2 fall.
    ended: bool,
}

/// What an IORDY or /WAIT stub does in the current access.
#[derive(Clone, Copy)]
struct Stub {
    net: usize,
    /// It falls at Q2's rise in T1, and rises at Q2's rise in cycle `rise`, or with the race at that cycle's
    /// PHI2 rise.
    rise: u32,
    race: Option<bool>,
}

/// The cycle-level simulation of PC816's bus logic.
pub struct Bus {
    names: Vec<String>,
    nets: Vec<T>,
    insts: Vec<Inst>,
    edge: u64,
    cpu: Cpu,
    stub: Option<Stub>,
    rtc_index: Option<u8>,
    rtc: [u8; 128],
    /// What the CPU drives on D0–D7, or leaves there: the bank byte from just after a PHI2 fall that ends a cycle,
    /// and a write's data from Q2's rise until then.
    cpu_d: [T; 8],
    /// The byte the '245 passes to the CPU's side on the access's read.
    read_byte: Option<u8>,
    /// 1 while the CPU's address change after a PHI2 fall is being simulated.
    sub: u8,
    prelude: usize,
    recording: bool,
    trace: Trace,
    done: bool,
    n: Nets,
}

/// The nets the simulation touches by index.
struct Nets {
    phi2: usize,
    q2: usize,
    le: usize,
    oe245: usize,
    dle: usize,
    doe: usize,
    rdy: usize,
    rwb: usize,
    vda: usize,
    vpa: usize,
    iordy: usize,
    wait: usize,
    a: [usize; 16],
    bb: [usize; 8],
    ba: [usize; 8],
    io_d: [usize; 7],
    io_q: [usize; 7],
    iole: usize,
    iobufoe: usize,
    rtccs: usize,
    rtcds: usize,
    rtcrw: usize,
    as_: usize,
    uartcs: usize,
    cfcs: [usize; 2],
    csr: usize,
    iord: usize,
    la: [usize; 3],
    iod: [usize; 8],
    sources: [usize; 7],
}

const PRELUDE: usize = 3;
/// The opcode fetch the simulation runs before and after the accesses.
pub const IDLE: Access = Access {
    bank: 0x00,
    offset: 0x0200,
    vda: true,
    vpa: true,
    rwb: true,
    data: 0,
    returns: None,
    extra: 0,
    race: None,
    irq: None,
};

impl Bus {
    /// A simulation of the committed JEDEC files in `logic/`.
    pub fn new(cfg: &Config) -> Result<Bus, Box<dyn std::error::Error>> {
        Bus::with(cfg, |_, _| {})
    }

    /// As `new`, but each GAL passes through `edit` first: a test can break an equation without a rebuild.
    pub fn with(cfg: &Config, mut edit: impl FnMut(&str, &mut Gal)) -> Result<Bus, Box<dyn std::error::Error>> {
        let mut names = net_order();
        let mut index: HashMap<String, usize> = names.iter().enumerate().map(|(i, n)| (n.clone(), i)).collect();
        let mut net = |name: &str, names: &mut Vec<String>| -> usize {
            if let Some(&i) = index.get(name) {
                return i;
            }
            names.push(name.to_string());
            index.insert(name.to_string(), names.len() - 1);
            names.len() - 1
        };
        let mut insts = Vec::new();
        let mut driver: HashMap<usize, &'static str> = HashMap::new();
        for name in GALS {
            let mut gal = Gal::load_logic(name)?;
            edit(name, &mut gal);
            let mut inputs = Vec::new();
            let mut outputs = Vec::new();
            let mut data_olmcs = Vec::new();
            for pin in 1..=gal.kind.pins() {
                let pname = gal.names[pin].clone();
                if matches!(pname.as_str(), "NC" | "GND" | "VCC" | "") {
                    continue;
                }
                let olmc = gal.olmc_of(pin);
                // A macrocell drives its pin unless it is configured off: a 22V10 output enable that is always false
                // makes its pin an input.
                let drives = olmc.is_some_and(|i| {
                    matches!(gal.olmcs[i].config, Olmc::Combinational | Olmc::Registered)
                        && !matches!(gal.olmcs[i].enable, Enable::Never | Enable::Term(Term::False))
                });
                if name == "interrupt" && pname.starts_with('D') {
                    data_olmcs.push(olmc.expect("the interrupt GAL's data pins are outputs"));
                    continue;
                }
                let nname = if name == "clockterm" && pname == "Q1" { "PHI2" } else { pname.as_str() };
                let id = net(nname, &mut names);
                if drives {
                    if let Some(other) = driver.insert(id, name) {
                        return Err(format!("net {nname} is driven by the {other} and {name} GALs").into());
                    }
                    outputs.push((pin, id));
                } else {
                    inputs.push((pin, id));
                }
            }
            insts.push(Inst { name, gal, inputs, outputs, data_olmcs, dirty: true });
        }
        for inst in &insts {
            for &(_, id) in &inst.inputs {
                if !driver.contains_key(&id) && !sim_driven(&names[id]) {
                    return Err(format!("the {} GAL reads {}, which nothing drives", inst.name, names[id]).into());
                }
            }
        }
        let ix = |n: &str| names.iter().position(|x| x == n).unwrap_or_else(|| panic!("no net {n}"));
        let n = Nets {
            phi2: ix("PHI2"),
            q2: ix("Q2"),
            le: ix("LE"),
            oe245: ix("OE245"),
            dle: ix("DLE"),
            doe: ix("DOE"),
            rdy: ix("RDY"),
            rwb: ix("RWB"),
            vda: ix("VDA"),
            vpa: ix("VPA"),
            iordy: ix("IORDY"),
            wait: ix("WAIT"),
            a: std::array::from_fn(|i| ix(&format!("A{i}"))),
            bb: std::array::from_fn(|i| ix(&format!("BB{i}"))),
            ba: std::array::from_fn(|i| ix(&format!("A{}", 16 + i))),
            io_d: [ix("DC2"), ix("DC1"), ix("DC0"), ix("A0"), ix("A1"), ix("A2"), ix("A3")],
            io_q: [ix("LDC2"), ix("LDC1"), ix("LDC0"), ix("LA0"), ix("LA1"), ix("LA2"), ix("LA3")],
            iole: ix("IOLE"),
            iobufoe: ix("IOBUFOE"),
            rtccs: ix("RTCCS"),
            rtcds: ix("RTCDS"),
            rtcrw: ix("RTCRW"),
            as_: ix("AS"),
            uartcs: ix("UARTCS"),
            cfcs: [ix("CFCS0"), ix("CFCS1")],
            csr: ix("CSR"),
            iord: ix("IORD"),
            la: [ix("LA0"), ix("LA1"), ix("LA2")],
            iod: std::array::from_fn(|i| ix(&format!("IOD{i}"))),
            sources: std::array::from_fn(|i| ix(crate::model::SOURCE_NETS[i])),
        };
        let nets = vec![T::X; names.len()];
        let mut bus = Bus {
            trace: Trace { names: names.clone(), snaps: Vec::new(), accesses: Vec::new(), spans: Vec::new(), first_t1: 0 },
            names,
            nets,
            insts,
            edge: 0,
            cpu: Cpu { queue: Vec::new(), bus: 0, owner: 0, cycle: 0, ended: true },
            stub: None,
            rtc_index: None,
            rtc: std::array::from_fn(|k| rtc_initial(k as u8)),
            cpu_d: [T::X; 8],
            read_byte: None,
            sub: 0,
            prelude: PRELUDE,
            recording: false,
            done: false,
            n,
        };
        bus.power_up(cfg);
        Ok(bus)
    }

    fn set(&mut self, name: &str, v: T) {
        let i = self.names.iter().position(|n| n == name).unwrap_or_else(|| panic!("no net {name}"));
        self.nets[i] = v;
    }

    /// Powers up: every GAL register low [MC-22V10 p. 7; MC-16V8C p. 6], the counter at (Q1, Q2) = 00, the CPU on
    /// the first prelude fetch, and the boot GAL clocked once with the image switches.
    fn power_up(&mut self, cfg: &Config) {
        for k in 0..3 {
            // A switch that is ON pulls its input low (logic/README.md).
            self.set(&format!("SW{}", k + 1), T::from_bool(cfg.switches_on & (1 << k) == 0));
        }
        self.set("RSTCLK", T::L);
        self.set("OE", T::L);
        for (i, &l) in cfg.irq_levels.iter().enumerate() {
            self.nets[self.n.sources[i]] = T::from_bool(l);
        }
        self.nets[self.n.iordy] = T::H;
        self.nets[self.n.wait] = T::H;
        self.nets[self.n.phi2] = T::L;
        self.nets[self.n.q2] = T::L;
        self.nets[self.n.le] = T::L;
        self.nets[self.n.oe245] = T::H;
        self.drive_cpu(IDLE);
        // The latches start holding the first fetch's bank and I/O address.
        for k in 0..8 {
            self.nets[self.n.bb[k]] = self.cpu_d[k];
            self.nets[self.n.ba[k]] = self.cpu_d[k];
        }
        for inst in &mut self.insts {
            inst.gal.power_up();
            inst.dirty = true;
        }
        let _ = self.settle(false);
        for k in 0..7 {
            self.nets[self.n.io_q[k]] = self.nets[self.n.io_d[k]];
        }
        let _ = self.settle(false);
        // Reset released: the boot GAL's RSTCLK rises once.
        let boot = self.insts.iter().position(|i| i.name == "boot").unwrap();
        self.insts[boot].gal.clock();
        self.set("RSTCLK", T::H);
        self.insts[boot].dirty = true;
        let _ = self.settle(false);
    }

    fn drive_cpu(&mut self, a: Access) {
        for k in 0..16 {
            self.nets[self.n.a[k]] = T::from_bool(a.offset & (1 << k) != 0);
        }
        for k in 0..8 {
            self.cpu_d[k] = T::from_bool(a.bank & (1 << k) != 0);
        }
        self.nets[self.n.vda] = T::from_bool(a.vda);
        self.nets[self.n.vpa] = T::from_bool(a.vpa);
        self.nets[self.n.rwb] = T::from_bool(a.rwb);
    }

    fn cpu_changes(&self, a: Access) -> Vec<(usize, T)> {
        let mut v = Vec::new();
        for k in 0..16 {
            v.push((self.n.a[k], T::from_bool(a.offset & (1 << k) != 0)));
        }
        for k in 0..8 {
            v.push((self.n.bb[k], T::from_bool(a.bank & (1 << k) != 0)));
        }
        v.push((self.n.vda, T::from_bool(a.vda)));
        v.push((self.n.vpa, T::from_bool(a.vpa)));
        v.push((self.n.rwb, T::from_bool(a.rwb)));
        v
    }

    /// Runs the accesses after three opcode fetches from SRAM, which bring the logic out of its power-up state,
    /// and before two more, which record each access's trailing edges.
    pub fn run(mut self, accesses: &[Access]) -> Result<Trace, SimError> {
        for a in accesses {
            assert!(
                (a.extra == 0 && a.race.is_none()) || a.class().extendable(),
                "{a}: only the CF card and the slot can add waits"
            );
        }
        let mut queue = vec![IDLE; PRELUDE];
        queue.extend_from_slice(accesses);
        queue.extend_from_slice(&[IDLE, IDLE]);
        self.cpu.queue = queue;
        self.trace.accesses = self.cpu.queue[PRELUDE..].to_vec();
        while !self.done {
            self.step()?;
        }
        self.trace.first_t1 = self.trace.spans[0].t1;
        Ok(self.trace)
    }

    /// As `run`, with IORDY and /WAIT held low throughout, as a card or cartridge might hold them outside its
    /// own accesses. The accesses must not be ones those lines extend.
    pub fn run_with_lines_low(mut self, accesses: &[Access]) -> Result<Trace, SimError> {
        assert!(accesses.iter().all(|a| !a.class().extendable()), "these accesses would never end");
        self.nets[self.n.iordy] = T::L;
        self.nets[self.n.wait] = T::L;
        let _ = self.settle(false);
        self.run(accesses)
    }

    fn at(&self) -> String {
        let q = if self.sub == 1 { 4 } else { (self.edge % 4) as u8 };
        let e = Edge { cycle: self.cpu.cycle, q };
        let i = self.cpu.owner;
        if i < self.prelude {
            return format!("edge {}: power-up cycle {i}, {e}", self.edge);
        }
        format!("edge {}: access {} ({}), {e}", self.edge, i - self.prelude, self.cpu.queue[i])
    }

    fn checking(&self) -> bool {
        self.recording
    }

    /// Simulates one edge.
    fn step(&mut self) -> Result<(), SimError> {
        let q = (self.edge % 4) as u8;
        let mut changes: Vec<(usize, T)> = Vec::new();
        let mut regs: Vec<(usize, usize, T)> = Vec::new();

        // The cycle bookkeeping happens at the edge, so that `at()` names the cycle the edge belongs to.
        if q == 0 {
            if self.cpu.ended {
                self.cpu.owner = self.cpu.bus;
                self.cpu.cycle = 0;
                self.cpu.ended = false;
                self.start_access();
            } else {
                self.cpu.cycle += 1;
                if self.cpu.cycle > 64 {
                    return Err(SimError::Hang { at: self.at() });
                }
            }
        }

        // The counter.
        match q {
            0 => changes.push((self.n.phi2, T::H)),
            1 => changes.push((self.n.q2, T::H)),
            2 => changes.push((self.n.phi2, T::L)),
            _ => changes.push((self.n.q2, T::L)),
        }
        // FF_B and FF_D.
        for (d, qn, name) in [(self.n.dle, self.n.le, "FF_B (LE)"), (self.n.doe, self.n.oe245, "FF_D ('245 /OE)")] {
            let v = self.nets[d];
            if v.is_x() && self.checking() {
                return Err(SimError::Setup { at: self.at(), gal: "clock flip-flops", signal: name.to_string() });
            }
            changes.push((qn, v));
        }
        // The device stubs.
        let mut racing = Vec::new();
        if let Some(s) = self.stub {
            let c = self.cpu.cycle;
            if q == 1 && c == 0 {
                changes.push((s.net, T::L));
            }
            if s.race.is_none() && q == 1 && c == s.rise {
                changes.push((s.net, T::H));
            }
            if s.race.is_some() && q == 0 && c == s.rise {
                changes.push((s.net, T::H));
                racing.push(s.net);
            }
        }
        // The CPU drives a write's data from Q2's rise, within tMDS 30 ns of PHI2's [WDC-816 p. 27], and holds it
        // through waits [WDC-816 p. 51].
        if q == 1 && !self.cpu.ended {
            let a = self.cpu.queue[self.cpu.owner];
            if !a.rwb {
                for k in 0..8 {
                    changes.push((self.n.bb[k], T::from_bool(a.data & (1 << k) != 0)));
                }
            }
        }
        if q == 1 && self.cpu.cycle == 0 {
            if let Some(levels) = self.cpu.queue[self.cpu.owner].irq {
                for (i, &l) in levels.iter().enumerate() {
                    changes.push((self.n.sources[i], T::from_bool(l)));
                }
            }
        }
        // The wait-state GAL's registers, at PHI2's rise.
        if q == 0 {
            let w = self.insts.iter().position(|i| i.name == "waitstate").unwrap();
            let mut g = self.insts[w].gal.clone();
            for &net in &racing {
                for &(pin, id) in &self.insts[w].inputs {
                    if id == net {
                        g.set(pin, T::X);
                    }
                }
            }
            g.settle();
            for i in 0..g.olmcs.len() {
                if g.olmcs[i].config != Olmc::Registered {
                    continue;
                }
                let mut d = g.d(i);
                let pin = g.olmcs[i].pin;
                let sig = g.names[pin].clone();
                if d.is_x() {
                    match (self.stub.and_then(|s| s.race), racing.is_empty(), sig.as_str()) {
                        (Some(seen), false, "RDY") => d = T::from_bool(seen),
                        _ if self.checking() => {
                            return Err(SimError::Setup { at: self.at(), gal: "wait-state GAL", signal: sig });
                        }
                        _ => {}
                    }
                }
                regs.push((w, i, d));
            }
        }
        // The CPU, at PHI2's fall: it samples RDY, and if the cycle ends, changes its address in a second window.
        let mut next: Option<Vec<(usize, T)>> = None;
        let mut read = None;
        if q == 2 {
            match self.nets[self.n.rdy] {
                T::H => {
                    read = Some(self.io_byte());
                    if self.cpu.bus + 1 < self.cpu.queue.len() {
                        next = Some(self.cpu_changes(self.cpu.queue[self.cpu.bus + 1]));
                        if self.cpu.bus + 1 == self.prelude {
                            self.check_known()?;
                            self.recording = true;
                        }
                    }
                }
                T::L => {}
                T::X => {
                    if self.checking() {
                        return Err(SimError::Setup { at: self.at(), gal: "CPU", signal: "RDY".into() });
                    }
                }
            }
        }
        self.window(&changes, &regs)?;
        if let Some(r) = read {
            self.end_access(r);
            self.cpu.ended = true;
            match next {
                Some(c) => {
                    self.cpu.bus += 1;
                    self.sub = 1;
                    let r = self.window(&c, &[]);
                    self.sub = 0;
                    r?;
                }
                None => self.done = true,
            }
        }
        self.edge += 1;
        Ok(())
    }

    fn start_access(&mut self) {
        let i = self.cpu.owner;
        let a = self.cpu.queue[i];
        if i >= self.prelude {
            self.trace.spans.push(Span { t1: self.edge / 4, last: 0, read: None });
        }
        let c = a.class();
        self.read_byte = if a.rwb { a.returns } else { None };
        self.stub = None;
        if a.extra > 0 || a.race.is_some() {
            let net = if matches!(c, Class::Cf0 | Class::Cf1) { self.n.iordy } else { self.n.wait };
            let b = c.waits();
            let rise = if a.race.is_some() { b + a.extra } else { b + a.extra - 1 };
            self.stub = Some(Stub { net, rise, race: a.race });
        }
    }

    fn end_access(&mut self, read: Option<u8>) {
        let i = self.cpu.owner;
        if i >= self.prelude {
            let s = self.trace.spans.last_mut().unwrap();
            s.last = self.edge / 4;
            let a = self.cpu.queue[i];
            if a.rwb && a.class().is_io_bus() {
                s.read = read;
            }
        }
        self.stub = None;
    }

    fn io_byte(&self) -> Option<u8> {
        let mut b = 0u8;
        for k in 0..8 {
            match self.nets[self.n.iod[k]] {
                T::H => b |= 1 << k,
                T::L => {}
                T::X => return None,
            }
        }
        Some(b)
    }

    fn check_known(&self) -> Result<(), SimError> {
        let unknown: Vec<String> = self
            .names
            .iter()
            .zip(&self.nets)
            .filter(|(n, v)| v.is_x() && !may_be_unknown(n))
            .map(|(n, _)| n.clone())
            .collect();
        if unknown.is_empty() { Ok(()) } else { Err(SimError::Unknown { nets: unknown }) }
    }

    fn snap_gals(&self) -> Vec<GalSnap> {
        self.insts
            .iter()
            .map(|inst| GalSnap { levels: inst.gal.levels(), regs: inst.gal.regs() })
            .collect()
    }

    /// Settles the network: each GAL, then each latch, until nothing changes. With `lub`, levels can only stay or
    /// become unknown (phase A).
    fn settle(&mut self, lub: bool) -> Result<(), String> {
        for _ in 0..64 {
            let mut changed = self.cpu_data_bus(lub);
            changed |= self.latch(self.n.le, self.n.bb, self.n.ba, lub);
            changed |= self.latch(self.n.iole, self.n.io_d, self.n.io_q, lub);
            for inst in &mut self.insts {
                let mut dirty = inst.dirty;
                inst.dirty = false;
                for &(pin, id) in &inst.inputs {
                    let v = self.nets[id];
                    if inst.gal.ext(pin) != v {
                        inst.gal.set(pin, v);
                        dirty = true;
                    }
                }
                if !dirty {
                    continue;
                }
                if lub {
                    inst.gal.settle_lub();
                } else {
                    inst.gal.settle();
                }
                for &(pin, id) in &inst.outputs {
                    let mut v = inst.gal.get(pin);
                    if lub {
                        v = self.nets[id].lub(v);
                    }
                    if self.nets[id] != v {
                        self.nets[id] = v;
                        changed = true;
                    }
                }
            }
            if !changed {
                return Ok(());
            }
        }
        Err("the network doesn't settle".into())
    }

    /// The CPU's D0–D7, which the bank latch takes: the '245 drives them with the read byte on a read (RWB high)
    /// while its /OE is low; otherwise they carry what the CPU drives or left there.
    fn cpu_data_bus(&mut self, lub: bool) -> bool {
        let (rwb, oe) = (self.nets[self.n.rwb], self.nets[self.n.oe245]);
        let mut changed = false;
        for k in 0..8 {
            let cpu = self.cpu_d[k];
            let dev = self.read_byte.map_or(T::X, |b| T::from_bool(b & (1 << k) != 0));
            let mut v = match (rwb, oe) {
                (T::H, T::L) => dev,
                (T::L, _) | (_, T::H) => cpu,
                _ => cpu.lub(dev),
            };
            let id = self.n.bb[k];
            if lub {
                v = self.nets[id].lub(v);
            }
            if v != self.nets[id] {
                self.nets[id] = v;
                changed = true;
            }
        }
        changed
    }

    /// A transparent latch: Q follows D while LE is high, and holds while it is low.
    fn latch<const N: usize>(&mut self, le: usize, d: [usize; N], q: [usize; N], lub: bool) -> bool {
        let e = self.nets[le];
        let mut changed = false;
        for k in 0..N {
            let (dv, qv) = (self.nets[d[k]], self.nets[q[k]]);
            let mut v = match e {
                T::H => dv,
                T::L => qv,
                T::X => qv.lub(dv),
            };
            if lub {
                v = qv.lub(v);
            }
            if v != qv {
                self.nets[q[k]] = v;
                changed = true;
            }
        }
        changed
    }

    /// One window: phase A, phase B, the hazard check, the data path, and the snapshot.
    fn window(&mut self, changes: &[(usize, T)], regs: &[(usize, usize, T)]) -> Result<(), SimError> {
        let before_nets = self.nets.clone();
        let before = self.snap_gals();
        let reg_before: Vec<T> = regs.iter().map(|&(g, i, _)| self.insts[g].gal.q(i)).collect();

        for &(id, v) in changes {
            match self.n.bb.iter().position(|&b| b == id) {
                Some(k) => self.cpu_d[k] = self.cpu_d[k].lub(v),
                None => self.nets[id] = self.nets[id].lub(v),
            }
        }
        for &(g, i, v) in regs {
            let old = self.insts[g].gal.q(i);
            self.insts[g].gal.set_q(i, old.lub(v));
            self.insts[g].dirty = true;
        }
        let at = self.at();
        self.settle(true).map_err(|e| SimError::Hang { at: format!("{at}: {e}") })?;
        let mid_nets = self.nets.clone();
        let mid = self.snap_gals();

        for &(id, v) in changes {
            match self.n.bb.iter().position(|&b| b == id) {
                Some(k) => self.cpu_d[k] = v,
                None => self.nets[id] = v,
            }
        }
        for &(g, i, v) in regs {
            self.insts[g].gal.set_q(i, v);
            self.insts[g].dirty = true;
        }
        self.settle(false).map_err(|e| SimError::Hang { at: format!("{at}: {e}") })?;
        let after = self.snap_gals();

        if self.checking() {
            let exempt = mid_nets.iter().zip(&self.names).any(|(v, n)| v.is_x() && is_address_net(n));
            let changed: Vec<String> = changes
                .iter()
                .filter(|&&(id, v)| before_nets[id] != v)
                .map(|&(id, _)| self.names[id].clone())
                .chain(
                    regs.iter()
                        .zip(&reg_before)
                        .filter(|&(&(_, _, v), &old)| old != v)
                        .map(|(&(g, i, _), _)| self.insts[g].gal.names[self.insts[g].gal.olmcs[i].pin].clone()),
                )
                .collect();
            self.check_window(&before, &mid, &after, exempt, &changed)?;
            for (id, v) in self.nets.iter().enumerate() {
                if v.is_x() && !may_be_unknown(&self.names[id]) {
                    return Err(SimError::Hazard {
                        at,
                        gal: "latch",
                        signal: self.names[id].clone(),
                        what: "is left unknown: a race".into(),
                        changed,
                        inputs: Vec::new(),
                    });
                }
            }
        }

        self.rtc_stub(&before_nets);
        self.drive_io_bus()?;
        if self.recording {
            self.trace.snaps.push(Snap { edge: self.edge, sub: self.sub, values: self.nets.clone(), mid: mid_nets });
        }
        Ok(())
    }

    fn check_window(
        &self,
        before: &[GalSnap],
        mid: &[GalSnap],
        after: &[GalSnap],
        exempt: bool,
        changed: &[String],
    ) -> Result<(), SimError> {
        for (gi, inst) in self.insts.iter().enumerate() {
            let g = &inst.gal;
            let decoder = DECODERS.contains(&inst.name);
            let fail = |signal: &str, what: String| {
                let inputs = (1..=g.kind.pins())
                    .filter(|&p| {
                        mid[gi].levels[p].is_x() && !before[gi].levels[p].is_x() && g.names[p] != signal
                    })
                    .map(|p| g.names[p].clone())
                    .collect();
                Err(SimError::Hazard {
                    at: self.at(),
                    gal: inst.name,
                    signal: signal.to_string(),
                    what,
                    changed: changed.to_vec(),
                    inputs,
                })
            };
            for &(pin, _) in &inst.outputs {
                let sig = g.names[pin].as_str();
                let (b, m, a) = (before[gi].levels[pin], mid[gi].levels[pin], after[gi].levels[pin]);
                if a.is_x() {
                    return fail(sig, "is left unknown: a race".into());
                }
                if inst.name == "clockterm" || (decoder && exempt && !DECODER_CHECKED.contains(&sig)) {
                    continue;
                }
                if b == a && m.is_x() {
                    return fail(sig, "can glitch (a static hazard)".into());
                }
                let i = g.olmc_of(pin).unwrap();
                if b != a && g.olmcs[i].config == Olmc::Combinational {
                    for (k, t) in g.olmcs[i].sum.iter().enumerate() {
                        let at = |s: &GalSnap| g.term_at(t, &s.levels, &s.regs);
                        let (tb, tm, ta) = (at(&before[gi]), at(&mid[gi]), at(&after[gi]));
                        if tb == T::L && tm.is_x() && ta == T::L {
                            return fail(
                                sig,
                                format!("can glitch as it changes (a dynamic hazard): product term {} can pulse", k + 1),
                            );
                        }
                    }
                }
            }
            for &i in &inst.data_olmcs {
                let Enable::Term(t) = &g.olmcs[i].enable else { continue };
                let at = |s: &GalSnap| g.term_at(t, &s.levels, &s.regs);
                let (b, m, a) = (at(&before[gi]), at(&mid[gi]), at(&after[gi]));
                let sig = format!("{} output enable", g.names[g.olmcs[i].pin]);
                if a.is_x() {
                    return fail(&sig, "is left unknown: a race".into());
                }
                if b == a && m.is_x() {
                    return fail(&sig, "can glitch (a static hazard)".into());
                }
            }
        }
        Ok(())
    }

    /// The RTC stub [MX-RTC p. 8]: AS's fall latches the index from the I/O bus whether or not /CS is low; a /DS
    /// or R/W strobe with /CS high loses it; R/W's rise with /CS low writes the indexed register.
    fn rtc_stub(&mut self, before: &[T]) {
        let byte = || -> Option<u8> {
            let mut b = 0u8;
            for k in 0..8 {
                match before[self.n.iod[k]] {
                    T::H => b |= 1 << k,
                    T::L => {}
                    T::X => return None,
                }
            }
            Some(b)
        };
        let cs = before[self.n.rtccs] == T::L && self.nets[self.n.rtccs] == T::L;
        if before[self.n.as_] == T::H && self.nets[self.n.as_] == T::L {
            self.rtc_index = byte().map(|b| b & 0x7F);
        }
        let strobe = self.nets[self.n.rtcds] == T::L || self.nets[self.n.rtcrw] == T::L;
        if strobe && self.nets[self.n.rtccs] != T::L {
            self.rtc_index = None;
        }
        if cs && before[self.n.rtcrw] == T::L && self.nets[self.n.rtcrw] == T::H {
            if let (Some(i), Some(b)) = (self.rtc_index, byte()) {
                self.rtc[usize::from(i)] = b;
            }
        }
    }

    /// The RTC stub's register `k`, as the run left it.
    pub fn rtc(&self, k: u8) -> u8 {
        self.rtc[usize::from(k & 0x7F)]
    }

    fn drive_io_bus(&mut self) -> Result<(), SimError> {
        let mut drivers: Vec<(&'static str, Option<u8>)> = Vec::new();
        let q = (self.edge % 4) as u8;
        let a = self.cpu.queue.get(self.cpu.owner).copied().unwrap_or(IDLE);
        let cpu_drives = !self.cpu.ended && !a.rwb && !(self.cpu.cycle == 0 && q == 0);
        if cpu_drives
            && self.nets[self.n.rwb] == T::L
            && self.nets[self.n.oe245] == T::L
            && self.nets[self.n.iobufoe] == T::L
        {
            drivers.push(("the CPU, through the '245 and the I/O data buffer", Some(a.data)));
        }
        if self.nets[self.n.rtccs] == T::L && self.nets[self.n.rtcds] == T::L {
            drivers.push(("the RTC", self.rtc_index.map(|i| self.rtc[usize::from(i)])));
        }
        let mut reg = Some(0u8);
        for k in 0..3 {
            match self.nets[self.n.la[k]] {
                T::H => reg = reg.map(|r| r | (1 << k)),
                T::L => {}
                T::X => reg = None,
            }
        }
        let reading = self.nets[self.n.iord] == T::L;
        if reading && self.nets[self.n.uartcs] == T::L {
            drivers.push(("the UART", reg.map(|r| 0x20 | r)));
        }
        if self.nets[self.n.csr] == T::L {
            drivers.push(("the VDP", reg.map(|r| 0x40 | (r & 1))));
        }
        for (k, base) in [(0, 0x80u8), (1, 0xA0)] {
            if reading && self.nets[self.n.cfcs[k]] == T::L {
                let ready = self.nets[self.n.iordy] == T::H;
                drivers.push(("the CF card", reg.filter(|_| ready).map(|r| base | r)));
            }
        }
        let int = self.insts.iter().find(|i| i.name == "interrupt").unwrap();
        let en: Vec<T> = int.data_olmcs.iter().map(|&i| int.gal.enable(i)).collect();
        if en.iter().any(|&e| e != T::L) {
            let mut b = Some(0u8);
            for (k, &i) in int.data_olmcs.iter().enumerate() {
                let bit = int.gal.olmcs[i].pin;
                let name = &int.gal.names[bit];
                let n: usize = name[1..].parse().unwrap();
                let _ = k;
                match (en[k], int.gal.get(bit)) {
                    (T::H, T::H) => b = b.map(|v| v | (1 << n)),
                    (T::H, T::L) => {}
                    _ => b = None,
                }
            }
            drivers.push(("the interrupt GAL", b));
        }
        if drivers.len() > 1 && self.checking() {
            return Err(SimError::Contention { at: self.at(), drivers: drivers.iter().map(|d| d.0).collect() });
        }
        let byte = drivers.first().and_then(|d| d.1);
        for k in 0..8 {
            self.nets[self.n.iod[k]] = match byte {
                Some(b) => T::from_bool(b & (1 << k) != 0),
                None => T::X,
            };
        }
        Ok(())
    }
}

/// Runs `accesses` on the committed GALs with the default configuration.
pub fn run(accesses: &[Access]) -> Result<Trace, SimError> {
    Bus::new(&Config::default()).expect("the committed JEDEC files load").run(accesses)
}
