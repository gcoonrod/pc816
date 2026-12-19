//! The `programmable-logic` spec's checks on a run (task 4.2): the wait counts, one strobe per access, the strobe
//! edges, RDY changing only after a PHI2 rise, LE and the CPU '245's enable, /HOLD's span, the buffer windows, bank
//! qualification, and the system data bus's hand-offs (design D11).
//!
//! Each check compares a trace with the designs: the strobes, selects, /HOLD, the I/O latch's enable and the
//! buffers with `model::waitstate::expect` (write-gal-equations design D6 and D7), and LE and the '245's /OE with
//! harden-clock-and-bus-timing design D1's table. The checks read the access boundaries from the trace's own RDY,
//! not from the simulation's record. Every difference names the check, the access, the edge and the signal.

use super::Trace;
use crate::T;
use crate::model::waitstate::{Class, Edge};
use std::collections::HashMap;
use std::fmt;

#[derive(Clone, Debug, PartialEq)]
pub struct Failure {
    pub check: &'static str,
    /// The edge, counted from the start of the run, and where it falls.
    pub edge: u64,
    pub at: String,
    pub signal: String,
    pub detail: String,
    /// The inputs the edge changed: the clock, registers, CPU, latches and stubs that differ from the snapshot
    /// before.
    pub changed: Vec<String>,
}

impl fmt::Display for Failure {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(f, "[{}] {}: {} {}", self.check, self.at, self.signal, self.detail)?;
        if !self.changed.is_empty() {
            write!(f, " (the edge changed {})", self.changed.join(", "))?;
        }
        Ok(())
    }
}

/// The strobes: one active span per access at most.
pub const STROBES: [&str; 8] = ["IORD", "IOWR", "IOSEL", "AS", "RTCDS", "RTCRW", "CSR", "CSW"];
/// The I/O-bus chip selects, which the I/O latch holds after the access.
pub const SELECTS: [&str; 4] = ["UARTCS", "CFCS0", "CFCS1", "RTCCS"];
/// /HOLD, and the I/O latch's enable (active meaning the latch is closed).
pub const HOLDS: [&str; 2] = ["HOLD", "IOLE"];
pub const BUFFERS: [&str; 2] = ["IOBUFOE", "SLOTBUFOE"];
/// The signals that must stay inactive in an access outside bank $00, or with VDA low.
const BANK0_ONLY: [&str; 13] =
    ["UARTCS", "CFCS0", "CFCS1", "RTCCS", "AS", "RTCDS", "RTCRW", "CSR", "CSW", "IOSEL", "IORD", "HOLD", "IOBUFOE"];

/// The level at which a signal is active: AS is active high, and everything else listed here active low.
pub fn active_level(signal: &str) -> T {
    if signal == "AS" { T::H } else { T::L }
}

/// An access's T1 and final cycle, counted from the start of the run.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Cycles {
    pub t1: u64,
    pub last: u64,
}

struct Ctx<'a> {
    trace: &'a Trace,
    cycles: Vec<Cycles>,
}

impl Ctx<'_> {
    fn at(&self, edge: u64) -> String {
        let c = edge / 4;
        let q = (edge % 4) as u8;
        for (i, s) in self.cycles.iter().enumerate() {
            if c >= s.t1 && c <= s.last {
                let e = Edge { cycle: (c - s.t1) as u32, q };
                return format!("edge {edge}: access {i} ({}), {e}", self.trace.accesses[i]);
            }
        }
        format!("edge {edge}: outside the accesses")
    }

    fn edge(&self, i: usize, e: Edge) -> u64 {
        4 * (self.cycles[i].t1 + u64::from(e.cycle)) + u64::from(e.q.min(3))
    }

    fn fail(&self, check: &'static str, edge: u64, signal: &str, detail: String) -> Failure {
        let t = self.trace;
        let mut changed = Vec::new();
        if let Some(k) = t.snaps.iter().position(|s| s.edge == edge) {
            if k > 0 {
                // Across every window of the edge.
                let last = t.snap_index(edge).unwrap();
                for (i, n) in t.names.iter().enumerate() {
                    if super::is_primary(n) && t.snaps[k - 1].values[i] != t.snaps[last].values[i] {
                        changed.push(n.clone());
                    }
                }
            }
        }
        Failure { check, edge, at: self.at(edge), signal: signal.to_string(), detail, changed }
    }
}

/// Each access's cycles, as the trace's RDY shows them: an access ends at the first PHI2 fall with RDY high.
pub fn cycles(trace: &Trace) -> Result<Vec<Cycles>, Failure> {
    let mut out = Vec::new();
    let mut t1 = trace.first_t1;
    let rdy = trace.net("RDY");
    for _ in &trace.accesses {
        let mut c = t1;
        loop {
            // RDY as the CPU samples it at the fall: its level after Q2's rise.
            let Some(s) = trace.snap_index(4 * c + 1) else { return Ok(out) };
            match trace.snaps[s].values[rdy] {
                T::H => break,
                T::L => c += 1,
                T::X => {
                    return Err(Failure {
                        check: "wait count",
                        edge: 4 * c + 1,
                        at: format!("edge {}", 4 * c + 1),
                        signal: "RDY".into(),
                        detail: "is unknown where the CPU samples it".into(),
                        changed: Vec::new(),
                    });
                }
            }
        }
        out.push(Cycles { t1, last: c });
        t1 = c + 1;
    }
    Ok(out)
}

/// Runs every check, and returns every difference.
pub fn check(trace: &Trace) -> Vec<Failure> {
    let cycles = match cycles(trace) {
        Ok(c) => c,
        Err(f) => return vec![f],
    };
    let cx = Ctx { trace, cycles };
    let mut out = Vec::new();
    wait_counts(&cx, &mut out);
    let expected = expected(&cx);
    for (check, group) in [
        ("strobe edges", &STROBES[..]),
        ("select span", &SELECTS[..]),
        ("/HOLD span", &HOLDS[..]),
        ("buffer window", &BUFFERS[..]),
    ] {
        for &sig in group {
            compare(&cx, check, sig, expected.get(sig).map_or(&[][..], |v| &v[..]), &mut out);
        }
    }
    one_strobe(&cx, &expected, &mut out);
    rdy_after_rise(&cx, &mut out);
    le_and_245(&cx, &mut out);
    bank_qualification(&cx, &mut out);
    bus_hand_off(&cx, &mut out);
    out
}

fn wait_counts(cx: &Ctx, out: &mut Vec<Failure>) {
    for (i, c) in cx.cycles.iter().enumerate() {
        let want = cx.trace.accesses[i].expect().waits;
        let got = (c.last - c.t1) as u32;
        if got != want {
            out.push(cx.fail(
                "wait count",
                4 * c.last + 2,
                "RDY",
                format!("is low at {got} PHI2 falls in the access; the design gives {want}"),
            ));
        }
    }
}

/// Each signal's expected active spans, [start, end) in edges, with the access each belongs to.
fn expected(cx: &Ctx) -> HashMap<&'static str, Vec<(u64, u64, usize)>> {
    let mut m: HashMap<&'static str, Vec<(u64, u64, usize)>> = HashMap::new();
    for i in 0..cx.cycles.len() {
        for (sig, s, e) in cx.trace.accesses[i].expect().active {
            m.entry(sig).or_default().push((cx.edge(i, s), cx.edge(i, e), i));
        }
    }
    m
}

fn compare(cx: &Ctx, check: &'static str, sig: &str, spans: &[(u64, u64, usize)], out: &mut Vec<Failure>) {
    let n = cx.trace.net(sig);
    let act = active_level(sig);
    let end = cx.cycles.last().map_or(0, |c| 4 * (c.last + 1));
    let mut agreeing = true;
    for s in &cx.trace.snaps {
        if s.edge >= end {
            break;
        }
        let want = spans.iter().find(|&&(a, b, _)| s.edge >= a && s.edge < b);
        let v = s.values[n];
        let ok = !v.is_x() && (v == act) == want.is_some();
        if !ok && agreeing {
            let detail = if v.is_x() {
                "is unknown".to_string()
            } else if let Some(&(a, b, _)) = want {
                format!("is inactive, but the design has it active from {} until {}", cx.at(a), cx.at(b))
            } else {
                "is active, but the design has it inactive here".to_string()
            };
            out.push(cx.fail(check, s.edge, sig, detail));
        }
        agreeing = ok;
    }
}

/// The active spans of `sig` that start within [from, to).
fn starts(cx: &Ctx, sig: &str, from: u64, to: u64) -> Vec<u64> {
    let n = cx.trace.net(sig);
    let act = active_level(sig);
    let mut out = Vec::new();
    for w in cx.trace.snaps.windows(2) {
        let e = w[1].edge;
        if e >= from && e < to && w[0].values[n] != act && w[1].values[n] == act {
            out.push(e);
        }
    }
    out
}

fn one_strobe(cx: &Ctx, expected: &HashMap<&'static str, Vec<(u64, u64, usize)>>, out: &mut Vec<Failure>) {
    for (i, c) in cx.cycles.iter().enumerate() {
        let (from, to) = (4 * c.t1, 4 * (c.last + 1));
        for sig in STROBES {
            let mine: Vec<u64> = expected.get(sig).map_or(Vec::new(), |v| v.iter().filter(|x| x.2 == i).map(|x| x.0).collect());
            let got = starts(cx, sig, from, to);
            if got.len() != mine.len() {
                let edge = if got.len() > mine.len() { got[mine.len()] } else { mine[got.len()] };
                out.push(cx.fail(
                    "one strobe per access",
                    edge,
                    sig,
                    format!("becomes active {} times in the access; the design gives {}", got.len(), mine.len()),
                ));
            }
        }
    }
}

fn rdy_after_rise(cx: &Ctx, out: &mut Vec<Failure>) {
    let n = cx.trace.net("RDY");
    for w in cx.trace.snaps.windows(2) {
        if w[0].values[n] != w[1].values[n] && w[1].edge % 4 != 0 {
            out.push(cx.fail("RDY after a rise", w[1].edge, "RDY", "changes away from a PHI2 rise".into()));
        }
    }
}

/// harden-clock-and-bus-timing design D1: FF_B and FF_D take, at each edge, what the clock-term GAL made from the
/// counter's state, RDY and RWB before it.
fn le_and_245(cx: &Ctx, out: &mut Vec<Failure>) {
    let t = cx.trace;
    let (rdy, rwb, le, oe) = (t.net("RDY"), t.net("RWB"), t.net("LE"), t.net("OE245"));
    for w in t.snaps.windows(2) {
        if w[1].sub != 0 {
            continue; // the CPU's address change: no clock edge
        }
        let (b, a) = (&w[0].values, &w[1].values);
        let q = w[1].edge % 4;
        let r = b[rdy];
        let want_le = if q == 3 { r } else { T::L };
        let want_oe = match q {
            2 | 3 => r,
            0 => r & b[rwb],
            _ => T::L,
        };
        if a[le] != want_le || want_le.is_x() {
            out.push(cx.fail("LE and the '245", w[1].edge, "LE", format!("is {}, but D1's table gives {want_le}", a[le])));
        }
        if a[oe] != want_oe || want_oe.is_x() {
            out.push(cx.fail(
                "LE and the '245",
                w[1].edge,
                "OE245",
                format!("is {}, but D1's table gives {want_oe}", a[oe]),
            ));
        }
    }
}

fn bank_qualification(cx: &Ctx, out: &mut Vec<Failure>) {
    for (i, c) in cx.cycles.iter().enumerate() {
        let a = &cx.trace.accesses[i];
        if a.bank == 0x00 && a.vda {
            continue;
        }
        let flash_write = a.class() == Class::Flash && !a.rwb;
        let mut sigs: Vec<&str> = BANK0_ONLY.to_vec();
        if !flash_write {
            sigs.push("IOWR");
        }
        for sig in sigs {
            let n = cx.trace.net(sig);
            let act = active_level(sig);
            if let Some(s) = cx
                .trace
                .snaps
                .iter()
                .find(|s| s.edge >= 4 * c.t1 && s.edge < 4 * (c.last + 1) && s.values[n] == act)
            {
                out.push(cx.fail(
                    "bank qualification",
                    s.edge,
                    sig,
                    format!("is active in an access {}", if a.vda { "outside bank $00" } else { "with VDA low" }),
                ));
            }
        }
    }
}

/// The drivers of the system data bus, each with its enable as a level: H while it may drive.
fn system_bus_drivers(t: &Trace, v: &[T]) -> [(&'static str, T); 6] {
    let n = |name: &str| v[t.net(name)];
    let (read, write) = (n("RWB"), !n("RWB"));
    [
        ("RAM0OE", !n("RAM0OE")),
        ("RAM1OE", !n("RAM1OE")),
        ("FLASHOE", !n("FLASHOE") & !n("FLASHCE")),
        ("IOBUFOE", !n("IOBUFOE") & read),
        ("SLOTBUFOE", !n("SLOTBUFOE") & read),
        ("OE245", !n("OE245") & write),
    ]
}

/// Design D11: a driver of the system data bus turns on only at a PHI2 rise or the Q2 rise after it, never while
/// PHI2 is low, where the last one is still turning off; and no two are on at once. The budget checks the gap the
/// low phase leaves.
fn bus_hand_off(cx: &Ctx, out: &mut Vec<Failure>) {
    let t = cx.trace;
    for w in t.snaps.windows(2) {
        let before = system_bus_drivers(t, &w[0].values);
        let mid = system_bus_drivers(t, &w[1].mid);
        let after = system_bus_drivers(t, &w[1].values);
        let low = matches!(w[1].edge % 4, 2 | 3);
        for k in 0..before.len() {
            let turning_on = before[k].1 == T::L && (mid[k].1 != T::L || after[k].1 != T::L);
            if low && turning_on {
                out.push(cx.fail(
                    "bus hand-off",
                    w[1].edge,
                    before[k].0,
                    "may start driving the system data bus while PHI2 is low".into(),
                ));
            }
        }
        let on: Vec<&str> = after.iter().filter(|d| d.1 != T::L).map(|d| d.0).collect();
        if on.len() > 1 {
            out.push(cx.fail("bus hand-off", w[1].edge, on[0], format!("drives the system data bus with {}", on[1..].join(", "))));
        }
    }
}
