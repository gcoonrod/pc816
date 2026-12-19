//! The bus simulation itself (task 4.1) and its checks (task 4.2): the clock flip-flops at harden D1's edges, the
//! VCD file read back, and each check failing on a deliberately broken trace.

use pc816_gal::T;
use pc816_gal::device::Term;
use pc816_gal::model::waitstate::Edge;
use pc816_gal::sim::checks::{self, Failure};
use pc816_gal::sim::{self, Access, Bus, Config, SimError, Trace, vcd};

fn run(accesses: &[Access]) -> Trace {
    sim::run(accesses).unwrap_or_else(|e| panic!("{e}"))
}

/// Sets `name` to `v` in every snapshot of edges [from, to).
fn force(t: &mut Trace, name: &str, from: u64, to: u64, v: T) {
    let n = t.net(name);
    for s in &mut t.snaps {
        if s.edge >= from && s.edge < to {
            s.values[n] = v;
        }
    }
}

fn find(fails: &[Failure], check: &str, signal: &str) -> Failure {
    fails
        .iter()
        .find(|f| f.check == check && f.signal == signal)
        .cloned()
        .unwrap_or_else(|| panic!("no [{check}] failure on {signal}; got:\n{}", list(fails)))
}

fn list(fails: &[Failure]) -> String {
    fails.iter().map(|f| format!("  {f}\n")).collect()
}

fn clean(t: &Trace) {
    let f = checks::check(t);
    assert!(f.is_empty(), "the checks fail on a good run:\n{}", list(&f));
}

// ---- 4.1: the simulator ----

#[test]
fn sram_reads_and_writes_show_le_and_the_245_at_harden_d1s_edges() {
    let acc = [
        Access::fetch(0x00, 0x1000),
        Access::read(0x00, 0x2000),
        Access::write(0x00, 0x2001, 0x5A),
        Access::write(0x07, 0x4000, 0xA5),
        Access::read(0x07, 0x4000),
        Access::read(0x08, 0x0010),
        Access::write(0x0F, 0xFFFF, 0x11),
        Access::fetch(0x00, 0x1001),
    ];
    let t = run(&acc);
    clean(&t);
    for (i, a) in acc.iter().enumerate() {
        let c = t.spans[i].t1;
        assert_eq!(t.spans[i].last, c, "{a}: SRAM has no waits");
        let e = 4 * c;
        // LE opens at E3, when the PHI2-low phase isn't a wait, and closes at the next E0.
        assert_eq!(t.changes("LE", e + 1, e + 4), vec![(e + 3, T::H), (e + 4, T::L)], "{a}: LE");
        // The '245 turns on at E1 for a read, at E0 for a write, and off at E2 (harden D1).
        let on = if a.rwb { e + 1 } else { e };
        assert_eq!(t.changes("OE245", e, e + 3), vec![(on, T::L), (e + 2, T::H)], "{a}: the '245's /OE");
    }
}

#[test]
fn a_vcd_file_read_back_has_every_signal_at_every_edge() {
    let t = run(&[
        Access::fetch(0x00, 0x1000),
        Access::write(0x00, 0xDF61, 0x42),
        Access::fetch(0x00, 0x1001),
        Access::read(0x00, 0xDFA0).extra(1),
        Access::fetch(0x00, 0x1002),
    ]);
    let text = vcd::write(&t, "a test");
    let dump = vcd::read(&text).unwrap();
    let mut names = dump.names.clone();
    names.sort();
    let mut want = t.names.clone();
    want.sort();
    assert_eq!(names, want, "every net is in the file, once");
    let first = t.snaps[0].edge;
    for s in &t.snaps {
        let time = vcd::time(s.edge - first, s.sub);
        for (i, n) in t.names.iter().enumerate() {
            assert_eq!(dump.at(n, time), Some(s.values[i]), "{n} at edge {}.{}", s.edge, s.sub);
        }
    }
    // Every change in the trace is a change in the file: the strobe's two edges, for one.
    let iord: Vec<u64> = t.changes("IORD", 0, u64::MAX).iter().map(|c| vcd::time(c.0 - first, 0)).collect();
    assert_eq!(iord.len(), 2);
    for time in iord {
        assert_ne!(dump.at("IORD", time - 1), dump.at("IORD", time));
    }
}

#[test]
fn the_address_change_is_its_own_window_after_the_fall() {
    let t = run(&[Access::fetch(0x00, 0x1000), Access::read(0x00, 0x2000)]);
    let i = t.snap_index(4 * t.spans[0].t1 + 2).unwrap();
    let (fall, change) = (&t.snaps[i - 1], &t.snaps[i]);
    assert_eq!((fall.sub, change.sub), (0, 1));
    let a13 = t.net("A13");
    assert_eq!((fall.values[a13], change.values[a13]), (T::L, T::H), "A13 changes after PHI2 has fallen");
    assert_eq!(fall.values[t.net("PHI2")], T::L);
}

// ---- 4.2: each check fails on a broken trace, naming the check, the cycle and the signal ----

fn uart_read() -> Trace {
    run(&[Access::fetch(0x00, 0x1000), Access::read(0x00, 0xDF20), Access::fetch(0x00, 0x1001)])
}

#[test]
fn the_checks_pass_on_a_uart_read() {
    clean(&uart_read());
}

#[test]
fn wait_count_check_fails_on_an_extra_wait() {
    let mut t = uart_read();
    // RDY held low through the UART read's final cycle: three waits instead of two.
    let c = t.spans[1].last;
    force(&mut t, "RDY", 4 * c, 4 * c + 4, T::L);
    let f = checks::check(&t);
    let w = find(&f, "wait count", "RDY");
    assert!(w.at.contains("access 1 ($00:DF20 read)"), "{w}");
    assert!(w.detail.contains("3 PHI2 falls") && w.detail.contains("gives 2"), "{w}");
}

#[test]
fn one_strobe_check_fails_on_a_split_strobe() {
    let mut t = uart_read();
    let mid = t.edge_of(1, Edge::rise(2));
    force(&mut t, "IORD", mid, mid + 1, T::H);
    let f = checks::check(&t);
    let s = find(&f, "one strobe per access", "IORD");
    assert!(s.at.contains("access 1") && s.at.contains("W2's Q2 rise"), "{s}");
    assert!(s.detail.contains("2 times"), "{s}");
}

#[test]
fn strobe_edge_check_fails_on_a_late_fall() {
    let mut t = uart_read();
    let fall = t.edge_of(1, Edge::fall(1));
    force(&mut t, "IORD", fall, fall + 1, T::H);
    let s = find(&checks::check(&t), "strobe edges", "IORD");
    assert!(s.at.contains("access 1") && s.at.contains("W1's fall"), "{s}");
    assert!(s.detail.contains("inactive"), "{s}");
}

#[test]
fn rdy_check_fails_on_a_change_away_from_a_rise() {
    let mut t = uart_read();
    let rise = t.edge_of(1, Edge::rise(0));
    force(&mut t, "RDY", rise, rise + 1, T::H); // RDY falls at T1's Q2 rise instead
    let r = find(&checks::check(&t), "RDY after a rise", "RDY");
    assert!(r.at.contains("access 1") && r.at.contains("T1's Q2 rise"), "{r}");
}

#[test]
fn le_and_245_check_fails_on_a_wrong_edge() {
    let mut t = uart_read();
    let e3 = t.edge_of(0, Edge { cycle: 0, q: 3 });
    force(&mut t, "LE", e3, e3 + 1, T::L);
    let l = find(&checks::check(&t), "LE and the '245", "LE");
    assert!(l.at.contains("access 0") && l.at.contains("T1's Q2 fall"), "{l}");
    let mut t = uart_read();
    let e0 = t.edge_of(1, Edge::rise(1));
    force(&mut t, "OE245", e0, e0 + 1, T::H);
    let o = find(&checks::check(&t), "LE and the '245", "OE245");
    assert!(o.at.contains("access 1") && o.at.contains("W1's rise"), "{o}");
}

#[test]
fn hold_check_fails_on_a_long_hold() {
    let mut t = uart_read();
    let end = t.edge_of(1, Edge::rise(3));
    force(&mut t, "HOLD", end, end + 1, T::L);
    let h = find(&checks::check(&t), "/HOLD span", "HOLD");
    assert!(h.at.contains("access 2") && h.at.contains("T1's rise"), "{h}");
    assert!(h.detail.contains("active"), "{h}");
}

#[test]
fn buffer_check_fails_on_an_early_enable() {
    let mut t = uart_read();
    let rise = t.edge_of(1, Edge::rise(0));
    force(&mut t, "IOBUFOE", rise, rise + 1, T::L);
    let b = find(&checks::check(&t), "buffer window", "IOBUFOE");
    assert!(b.at.contains("access 1") && b.at.contains("T1's rise"), "{b}");
}

#[test]
fn hand_off_check_fails_on_a_memory_enabled_while_phi2_is_low() {
    let mut t = uart_read();
    let fall = t.edge_of(1, Edge::fall(2));
    force(&mut t, "RAM0OE", fall, fall + 1, T::L);
    let h = find(&checks::check(&t), "bus hand-off", "RAM0OE");
    assert!(h.at.contains("access 1") && h.detail.contains("while PHI2 is low"), "{h}");
}

#[test]
fn hand_off_check_fails_on_two_drivers_at_once() {
    let mut t = uart_read();
    let rise = t.edge_of(1, Edge::rise(1));
    force(&mut t, "RAM0OE", rise, rise + 1, T::L);
    let h = find(&checks::check(&t), "bus hand-off", "RAM0OE");
    assert!(h.at.contains("access 1") && h.detail.contains("with IOBUFOE"), "{h}");
}

#[test]
fn select_check_fails_on_a_short_select() {
    let mut t = uart_read();
    let fall = t.edge_of(1, Edge::fall(2));
    force(&mut t, "UARTCS", fall, fall + 4, T::H);
    let s = find(&checks::check(&t), "select span", "UARTCS");
    assert!(s.at.contains("access 1") && s.at.contains("W2's fall"), "{s}");
}

#[test]
fn bank_qualification_check_fails_on_a_select_outside_bank_0() {
    let mut t = run(&[Access::fetch(0x00, 0x1000), Access::read(0x05, 0xDF20), Access::fetch(0x00, 0x1001)]);
    clean(&t);
    let rise = t.edge_of(1, Edge::rise(0));
    force(&mut t, "UARTCS", rise + 1, rise + 3, T::L);
    let f = checks::check(&t);
    let b = find(&f, "bank qualification", "UARTCS");
    assert!(b.at.contains("access 1 ($05:DF20 read)") && b.at.contains("T1's Q2 rise"), "{b}");
    assert!(b.detail.contains("outside bank $00"), "{b}");
}

// ---- the hazard check ----

/// The wait-state GAL's macrocell on `signal`, and the index of the product term that holds it: the one whose
/// literals include the signal's own feedback.
fn holding_term(g: &pc816_gal::device::Gal, signal: &str) -> (usize, usize) {
    let pin = g.pin_of(signal).unwrap();
    let i = g.olmc_of(pin).unwrap();
    let k = g.olmcs[i]
        .sum
        .iter()
        .position(|t| matches!(t, Term::And(l) if l.iter().any(|&(p, _)| p == pin)))
        .expect("a holding term");
    (i, k)
}

fn break_term(signal: &'static str) -> Bus {
    Bus::with(&Config::default(), move |name, g| {
        if name == "waitstate" {
            let (i, k) = holding_term(g, signal);
            g.olmcs[i].sum[k] = Term::False;
        }
    })
    .unwrap()
}

#[test]
fn a_hazard_is_reported() {
    // The spec's scenario. Drop /IORD's holding term: the VDP read strobe, started at W1's fall by a term that
    // carries Q2, then ends a quarter cycle later, at W1's Q2 fall. That is one clean edge, so the strobe-edge
    // check is the one that fails, naming the output, the cycle and the inputs that changed.
    let t = break_term("IORD")
        .run(&[Access::fetch(0x00, 0x1000), Access::read(0x00, 0xDF40), Access::fetch(0x00, 0x1001)])
        .unwrap_or_else(|e| panic!("{e}"));
    let f = checks::check(&t);
    let s = find(&f, "strobe edges", "IORD");
    assert!(s.at.contains("access 1 ($00:DF40 read)") && s.at.contains("W1's Q2 fall"), "{s}");
    assert_eq!(s.changed, vec!["Q2".to_string()], "{s}");
}

#[test]
fn a_static_hazard_is_reported_with_its_inputs() {
    // Drop L's term L * RDY. At every Q2 fall after L is set, L is then held by /PHI2 * Q2 * RDY turning off and
    // L * /Q2 turning on: a hand-over, which may lose L, and with it the end of the next read strobe. Phase B
    // can't decide L, so the run stops at the first such edge, naming L, the edge and Q2.
    let bus = Bus::with(&Config::default(), |name, g| {
        if name == "waitstate" {
            let pin = g.pin_of("L").unwrap();
            let rdy = g.pin_of("RDY").unwrap();
            let i = g.olmc_of(pin).unwrap();
            let k = g.olmcs[i]
                .sum
                .iter()
                .position(|t| matches!(t, Term::And(l) if l.len() == 2 && l.iter().any(|&(p, _)| p == rdy)))
                .unwrap();
            g.olmcs[i].sum[k] = Term::False;
        }
    })
    .unwrap();
    let err = bus
        .run(&[Access::fetch(0x00, 0x1000), Access::read(0x00, 0xDF40), Access::fetch(0x00, 0x1001)])
        .unwrap_err();
    match &err {
        SimError::Hazard { at, gal, signal, what, changed, inputs } => {
            assert_eq!((*gal, signal.as_str()), ("waitstate", "L"), "{err}");
            assert!(what.contains("a race") && at.contains("Q2 fall"), "{err}");
            assert!(changed.iter().any(|c| c == "Q2") && inputs.iter().any(|c| c == "Q2"), "{err}");
        }
        e => panic!("expected a hazard, got {e}"),
    }
}

#[test]
fn a_dropped_write_holding_term_is_caught_by_the_strobe_edge_check() {
    let t = break_term("IOWR")
        .run(&[Access::fetch(0x00, 0x1000), Access::write(0x00, 0xDF40, 1), Access::fetch(0x00, 0x1001)])
        .unwrap_or_else(|e| panic!("{e}"));
    let s = find(&checks::check(&t), "strobe edges", "IOWR");
    assert!(s.at.contains("access 1") && s.at.contains("W1's Q2 fall"), "{s}");
}

// ---- the glitch requirement's scenarios ----

#[test]
fn a_strobe_across_a_wait() {
    // Every window is checked as the run goes, with PHI2, RDY and the count changing together at each rise; a
    // glitch on ~CSR would stop it.
    let t = run(&[Access::fetch(0x00, 0x1000), Access::read(0x00, 0xDF40), Access::fetch(0x00, 0x1001)]);
    clean(&t);
    let (from, to) = (t.edge_of(1, Edge::rise(0)), t.edge_of(2, Edge::rise(1)));
    let csr = t.changes("CSR", 0, u64::MAX);
    assert_eq!(csr, vec![(t.edge_of(1, Edge::fall(1)), T::L), (t.edge_of(1, Edge::fall(3)), T::H)]);
    // Between its edges and around them, ~CSR is never unknown, even in phase A.
    let n = t.net("CSR");
    for s in &t.snaps {
        let edge_of_csr = csr.iter().any(|c| c.0 == s.edge);
        if s.edge >= from && s.edge < to && !edge_of_csr {
            assert_ne!(s.mid[n], T::X, "~CSR unknown at {}", t.describe(s.edge));
        }
    }
}

#[test]
fn an_address_change_during_phi2_low() {
    let acc: Vec<Access> = (0..16u16).map(|k| Access::read(0x00, 0x0100 + k * 0x0F11)).collect();
    let t = run(&acc);
    clean(&t);
    let (r1, r0, oe, we) = (t.net("R1"), t.net("R0"), t.net("RAM0OE"), t.net("RAM0WE"));
    let unknown = t.snaps.iter().filter(|s| s.sub == 1 && (s.mid[r1] == T::X || s.mid[r0] == T::X)).count();
    assert!(unknown > 0, "some address change takes the region code through X, and the run still passes");
    // The RAM's enables carry PHI2, so the address change can't reach them (design D11).
    for s in t.snaps.iter().filter(|s| s.sub == 1) {
        assert_eq!((s.values[oe], s.mid[oe]), (T::H, T::H), "/RAM0_OE at {}", t.describe(s.edge));
    }
    for s in &t.snaps {
        assert_eq!((s.values[we], s.mid[we]), (T::H, T::H), "/RAM0_WE at {}", t.describe(s.edge));
    }
}
