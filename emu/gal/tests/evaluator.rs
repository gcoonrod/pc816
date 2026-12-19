//! Tests of the JEDEC reader, the fuse-map evaluator and the hazard check (tasks 2.1 to 2.4), on fixture
//! sources built by the pinned galette.

mod common;

use common::*;
use pc816_gal::T::{self, H, L, X};
use pc816_gal::device::{Config, Gal, Kind, Mode16};
use pc816_gal::hazard;
use pc816_gal::jedec::{self, JedecError};

fn load(name: &str) -> (Gal, std::path::PathBuf) {
    let d = build_fixture(name);
    let g = Gal::load(&d.join(format!("{name}.jed")), &d.join(format!("{name}.pld"))).unwrap();
    (g, d)
}

fn b(v: bool) -> T {
    T::from_bool(v)
}

// ---------------------------------------------------------------- 2.1 the JEDEC reader

#[test]
fn jedec_reads_galette_files() {
    for (name, n) in [("comb22", 5892), ("reg22", 5892), ("simple16", 2194), ("reg16", 2194)] {
        let d = build_fixture(name);
        let j = jedec::read(&d.join(format!("{name}.jed"))).unwrap();
        assert_eq!(j.fuses.len(), n, "{name}");
        assert!(!j.security, "{name}: the security fuse must stay unprogrammed (design D9)");
    }
}

fn jed_text(name: &str) -> Vec<u8> {
    let d = build_fixture(name);
    std::fs::read(d.join(format!("{name}.jed"))).unwrap()
}

/// Rewrites the transmission checksum after an edit, so that only the fuse checksum can catch it.
fn fix_transmission(mut t: Vec<u8>) -> Vec<u8> {
    let etx = t.iter().rposition(|&b| b == 3).unwrap();
    let sum = t[..=etx].iter().fold(0u16, |s, &b| s.wrapping_add(b as u16));
    t.truncate(etx + 1);
    t.extend(format!("{sum:04x}\n").bytes());
    t
}

#[test]
fn jedec_rejects_a_flipped_fuse() {
    let t = String::from_utf8(jed_text("comb22")).unwrap();
    // Flip the first bit of the first L field.
    let i = t.find("*L").unwrap();
    let j = i + t[i..].find(' ').unwrap() + 1;
    let mut bytes = t.into_bytes();
    bytes[j] = if bytes[j] == b'0' { b'1' } else { b'0' };
    let bytes = fix_transmission(bytes);
    assert!(matches!(jedec::parse(&bytes), Err(JedecError::BadFuseChecksum { .. })));
}

#[test]
fn jedec_rejects_a_wrong_fuse_checksum() {
    let t = String::from_utf8(jed_text("comb22")).unwrap();
    let i = t.find("*C").unwrap();
    let bad = format!("{}*C0000{}", &t[..i], &t[i + 6..]);
    let bytes = fix_transmission(bad.into_bytes());
    assert!(matches!(jedec::parse(&bytes), Err(JedecError::BadFuseChecksum { .. })));
}

#[test]
fn jedec_rejects_a_wrong_transmission_checksum() {
    let mut t = jed_text("comb22");
    let n = t.len();
    t[n - 2] = if t[n - 2] == b'0' { b'1' } else { b'0' };
    assert!(matches!(jedec::parse(&t), Err(JedecError::BadTransmissionChecksum { .. })));
}

#[test]
fn jedec_rejects_a_truncated_list() {
    // Without its F field, a file must list every fuse; galette's files list only the rows in use.
    let t = String::from_utf8(jed_text("comb22")).unwrap().replace("*F0\n", "");
    let bytes = fix_transmission(t.into_bytes());
    assert!(matches!(jedec::parse(&bytes), Err(JedecError::UnsetFuse(_))));
    // And a file cut short loses its ETX.
    let t = jed_text("comb22");
    assert!(jedec::parse(&t[..t.len() / 2]).is_err());
}

#[test]
fn jedec_rejects_a_wrong_fuse_count() {
    let t = String::from_utf8(jed_text("comb22")).unwrap().replace("*QF5892", "*QF5828");
    let bytes = fix_transmission(t.into_bytes());
    assert!(matches!(jedec::parse(&bytes), Err(JedecError::WrongFuseCount(5828))));
}

// ---------------------------------------------------------------- the .fus cross-check (2.2, 2.3)

/// The evaluator's reading of every fuse row, and of each macrocell's rows and architecture bits, must match
/// galette's `.fus` listing, which galette prints from its own fuse array in row order.
fn check_against_fus(name: &str) {
    let d = build_fixture(name);
    let j = jedec::read(&d.join(format!("{name}.jed"))).unwrap();
    let g = Gal::from_jedec(&j).unwrap();
    let cols = if g.kind == Kind::G22V10 { 44 } else { 32 };
    for blk in read_fus(&d.join(format!("{name}.fus"))) {
        // Every row's fuses.
        for (row, pat) in &blk.rows {
            assert_eq!(pat.len(), cols, "{name} row {row}");
            for (c, ch) in pat.chars().enumerate() {
                let fuse = j.fuses[row * cols + c];
                assert_eq!(ch == '-', fuse, "{name}: row {row} column {c}");
            }
        }
        let rows: Vec<usize> = blk.rows.iter().map(|r| r.0).collect();
        match blk.pin {
            None => {
                let want = if blk.label == "AR" { 0 } else { 131 };
                assert_eq!(rows, vec![want], "{name}: {}", blk.label);
            }
            Some(pin) => {
                let o = &g.olmcs[g.olmc_of(pin).unwrap()];
                assert_eq!(rows, o.block.clone().collect::<Vec<_>>(), "{name}: rows of pin {pin}");
                assert_eq!(blk.bits, Some((o.s0_xor, o.s1_ac1)), "{name}: architecture bits of pin {pin}");
            }
        }
    }
}

#[test]
fn fuse_rows_match_galettes_listing() {
    for name in ["comb22", "reg22", "simple16", "complex16", "reg16", "hazard22"] {
        check_against_fus(name);
    }
}

// ---------------------------------------------------------------- 2.2 the 22V10

#[test]
fn g22v10_combinational_truth_tables() {
    let (mut g, _) = load("comb22");
    assert_eq!(g.kind, Kind::G22V10);
    for n in 0..16u32 {
        let (a, bb, c, d) = (n & 1 != 0, n & 2 != 0, n & 4 != 0, n & 8 != 0);
        g.set_name("A", b(a));
        g.set_name("B", b(bb));
        g.set_name("C", b(c));
        g.set_name("D", b(d));
        g.set_name("YT", L); // a weak pull-down outside, seen only while YT is off
        g.settle();
        assert_eq!(g.get_name("YAND"), b(a && bb), "AND {n}");
        assert_eq!(g.get_name("YOR"), b(a || bb), "OR {n}");
        assert_eq!(g.get_name("YXOR"), b(a ^ bb), "XOR {n}");
        assert_eq!(g.get_name("YNAND"), b(!(a && bb)), "active-low output {n}");
        assert_eq!(g.get_name("YT"), if d { b(c) } else { L }, "output enable {n}");
        assert_eq!(g.get_name("YFB"), b(a && bb && c), "feedback from a combinational output {n}");
    }
    // An output that is off, with nothing driving its pin, is unknown.
    g.set_name("D", L);
    g.set_name("YT", X);
    g.settle();
    assert_eq!(g.get_name("YT"), X);
}

#[test]
fn g22v10_registers_ar_and_sp() {
    let (mut g, _) = load("reg22");
    for name in ["A", "B", "C"] {
        g.set_name(name, L);
    }
    g.set_name("D", H);
    g.set(1, L);
    g.power_up();
    // Power-up: every register low [MC-22V10 p. 7]. The active-high pins are low, the active-low pin high.
    assert_eq!((g.get_name("Q1"), g.get_name("Q0")), (L, L));
    assert_eq!(g.get_name("QN"), H);
    assert_eq!(g.get_name("QE"), L);

    // The 2-bit counter, which depends on the registers' feedback.
    for want in [(L, H), (H, L), (H, H), (L, L), (L, H)] {
        g.set(1, L);
        g.settle();
        assert!(g.clock().is_empty());
        assert_eq!((g.get_name("Q1"), g.get_name("Q0")), want);
    }

    // An active-low register: the pin is the complement of what it latched.
    g.set_name("A", H);
    g.set(1, L);
    g.settle();
    g.clock();
    assert_eq!(g.get_name("QN"), L);
    assert_eq!(g.get_name("QE"), H);

    // A product-term output enable on a register.
    g.set_name("D", L);
    g.set_name("QE", L);
    g.settle();
    assert_eq!(g.get_name("QE"), L);
    g.set_name("QE", X);
    g.settle();
    assert_eq!(g.get_name("QE"), X);
    g.set_name("D", H);

    // SP presets every register at the clock.
    g.set_name("C", H);
    g.set(1, L);
    g.settle();
    g.clock();
    assert_eq!((g.get_name("Q1"), g.get_name("Q0"), g.get_name("QN"), g.get_name("QE")), (H, H, L, H));
    g.set_name("C", L);

    // AR resets every register at once, without a clock.
    g.set_name("B", H);
    g.settle();
    assert_eq!((g.get_name("Q1"), g.get_name("Q0"), g.get_name("QN"), g.get_name("QE")), (L, L, H, L));
}

#[test]
fn a_register_that_samples_an_unknown_reports_it() {
    let (mut g, _) = load("reg22");
    for name in ["B", "C"] {
        g.set_name(name, L);
    }
    g.set_name("D", H);
    g.set_name("A", X);
    g.set(1, L);
    g.power_up();
    let pins = g.clock();
    let qn = g.pin_of("QN").unwrap();
    let qe = g.pin_of("QE").unwrap();
    assert!(pins.contains(&qn) && pins.contains(&qe), "{pins:?}");
}

// ---------------------------------------------------------------- 2.3 the 16V8

#[test]
fn g16v8_simple_mode() {
    let (mut g, _) = load("simple16");
    assert_eq!(g.mode, Some(Mode16::Simple));
    assert_eq!(g.olmcs[g.olmc_of(12).unwrap()].config, Config::Input);
    for n in 0..8u32 {
        let (a, bb, i12) = (n & 1 != 0, n & 2 != 0, n & 4 != 0);
        g.set_name("A", b(a));
        g.set_name("B", b(bb));
        g.set_name("I12", b(i12));
        g.settle();
        assert_eq!(g.get_name("YAND"), b(a && bb), "{n}");
        assert_eq!(g.get_name("YOR"), b(a || i12), "an OLMC pin as an input {n}");
        assert_eq!(g.get_name("YXOR"), b(a ^ bb), "{n}");
        assert_eq!(g.get_name("YNAND"), b(!(a && bb)), "{n}");
    }
}

#[test]
fn g16v8_complex_mode() {
    let (mut g, _) = load("complex16");
    assert_eq!(g.mode, Some(Mode16::Complex));
    for n in 0..8u32 {
        let (p1, bb, p11) = (n & 1 != 0, n & 2 != 0, n & 4 != 0);
        g.set_name("P1", b(p1));
        g.set_name("B", b(bb));
        g.set_name("P11", b(p11));
        g.set_name("YT", L);
        g.set_name("YFB", H);
        g.settle();
        let yt = if p11 { p1 && bb } else { false };
        assert_eq!(g.get_name("YT"), b(yt), "pins 1 and 11 as inputs, and a three-state output {n}");
        assert_eq!(g.get_name("YFB"), if bb { b(yt || p11) } else { H }, "feedback from a three-state output {n}");
    }
}

#[test]
fn g16v8_registered_mode() {
    let (mut g, _) = load("reg16");
    assert_eq!(g.mode, Some(Mode16::Registered));
    g.set_name("A", L);
    g.set_name("B", H);
    g.set_name("C", H);
    g.set_name("OE", L);
    g.set(1, L);
    g.power_up();
    // Registers reset low, so registered pins come up high [MC-16V8C p. 6].
    assert_eq!((g.get_name("Q1"), g.get_name("Q0"), g.get_name("QN")), (H, H, H));
    // The unused macrocells are registered too, so they drive their pins while /OE is low: leave such pins
    // unconnected.
    for p in 12..=15 {
        assert_eq!(g.get(p), H, "unused pin {p}");
    }
    for want in [(L, L), (L, H), (H, L), (H, H), (L, L)] {
        g.set(1, L);
        g.settle();
        assert!(g.clock().is_empty());
        assert_eq!((g.get_name("Q1"), g.get_name("Q0")), want);
    }
    // An active-low register.
    g.set_name("A", H);
    g.set(1, L);
    g.settle();
    g.clock();
    assert_eq!(g.get_name("QN"), L);
    // A combinational output in registered mode, with its own enable: YC = Q0 * B, enabled by C.
    assert_eq!(g.get_name("YC"), g.get_name("Q0"));
    g.set_name("C", L);
    g.set_name("YC", X);
    g.settle();
    assert_eq!(g.get_name("YC"), X);
    // Pin 11 high turns the registered outputs off.
    g.set_name("OE", H);
    g.set_name("Q0", X);
    g.settle();
    assert_eq!(g.get_name("Q0"), X);
}

// ---------------------------------------------------------------- 2.4 the hazard check

#[test]
fn hazard_check_finds_a_static_hazard_and_its_cure() {
    let (mut g, _) = load("hazard22");
    let (a, y, z) = (g.pin_of("A").unwrap(), g.pin_of("Y").unwrap(), g.pin_of("Z").unwrap());
    g.set_name("A", L);
    g.set_name("B", H);
    g.set_name("C", H);
    g.settle();
    assert_eq!((g.get(y), g.get(z)), (H, H));
    let r = hazard::event(&mut g, &[(a, H)], &[], &[y, z]);
    assert_eq!(r.glitches, vec![y], "Y = A*B + /A*C glitches when A changes with B = C = 1; Z doesn't");
    assert!(r.unresolved.is_empty());
    assert_eq!((g.get(y), g.get(z)), (H, H));
    // With B = 0, there is nothing to hold: Y changes, and isn't a static hazard.
    g.set_name("B", L);
    g.settle();
    let r = hazard::event(&mut g, &[(a, L)], &[], &[y, z]);
    assert!(r.is_clean(), "{r:?}");
}
