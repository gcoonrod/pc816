//! The wait-state GAL: its reference model's own tests (task 4.3), and the fuse map against the model from every
//! reachable state, through the bus simulation (task 4.4).

use pc816_gal::model::waitstate::{Class, Edge, Expect, class_of, expect};
use pc816_gal::sim::{self, Access, checks};

// ---- 4.3: the model ----

#[test]
fn model_classes_follow_the_memory_map() {
    let cases = [
        (0x00, 0x1000, true, true, true, Class::None),
        (0x07, 0x4000, true, false, false, Class::None),
        (0x00, 0xDF00, true, false, true, Class::None), // VIA 1: no waits
        (0xF8, 0x0000, true, false, true, Class::Flash),
        (0xF9, 0xDF20, true, false, false, Class::Flash), // a flash write at an I/O offset
        (0x00, 0xFFFC, true, false, true, Class::Flash),  // the boot window reads the flash
        (0x00, 0xFFFC, true, false, false, Class::None),  // and a write there selects nothing
        (0xF0, 0x1234, true, true, true, Class::RomWindow),
        (0x05, 0xDF60, true, false, true, Class::None), // RAM at an I/O offset in another bank
        (0x00, 0xDF20, false, false, true, Class::None), // an internal cycle at an I/O address
        (0x00, 0xDF20, true, false, true, Class::Uart),
        (0x00, 0xDF40, true, false, true, Class::Vdp),
        (0x00, 0xDF61, true, false, true, Class::Rtc),
        (0x00, 0xDF80, true, false, true, Class::Cf0),
        (0x00, 0xDFA0, true, false, true, Class::Cf1),
        (0x00, 0xDFC0, true, false, true, Class::IntStatus),
        (0x00, 0xDE00, true, false, true, Class::CartIo),
    ];
    for (bank, off, vda, vpa, rwb, want) in cases {
        assert_eq!(class_of(bank, off, vda, vpa, rwb), want, "${bank:02X}:{off:04X}");
    }
}

#[test]
fn model_wait_counts_match_the_system_bus_table() {
    // system-bus spec: SRAM and VIAs 0, flash 1, UART, RTC and the interrupt status register 2, VDP 3, CF 4;
    // expansion-slot spec: the ROM window 1 and the cartridge's I/O 2, each extended by /WAIT.
    for (c, w) in [
        (Class::None, 0),
        (Class::Flash, 1),
        (Class::RomWindow, 1),
        (Class::Uart, 2),
        (Class::Rtc, 2),
        (Class::IntStatus, 2),
        (Class::Vdp, 3),
        (Class::Cf0, 4),
        (Class::Cf1, 4),
        (Class::CartIo, 2),
    ] {
        for rwb in [true, false] {
            assert_eq!(expect(c, rwb, false, 0).waits, w, "{c:?}");
        }
        if c.extendable() {
            for extra in 1..=3 {
                assert_eq!(expect(c, true, false, extra).waits, w + extra, "{c:?} + {extra}");
            }
        }
    }
}

fn span(e: &Expect, sig: &str) -> Option<(Edge, Edge)> {
    let v: Vec<_> = e.active.iter().filter(|a| a.0 == sig).collect();
    assert!(v.len() <= 1, "{sig} has one span at most");
    v.first().map(|a| (a.1, a.2))
}

#[test]
fn model_strobe_edges() {
    use Edge as E;
    // UART, RTC data, VDP: start at W1's fall; a write ends at the final rise, a read at the final fall.
    let u = expect(Class::Uart, true, false, 0);
    assert_eq!(span(&u, "IORD"), Some((E::fall(1), E::fall(2))));
    assert_eq!(span(&u, "IOWR"), None);
    let u = expect(Class::Uart, false, false, 0);
    assert_eq!(span(&u, "IOWR"), Some((E::fall(1), E::rise(2))));
    let v = expect(Class::Vdp, true, false, 0);
    assert_eq!(span(&v, "IORD"), Some((E::fall(1), E::fall(3))));
    assert_eq!(span(&v, "CSR"), Some((E::fall(1), E::fall(3))));
    let v = expect(Class::Vdp, false, false, 0);
    assert_eq!(span(&v, "CSW"), Some((E::fall(1), E::rise(3))));
    // The RTC: AS on index writes, DS on data reads, R/W on data writes, nothing on an index read.
    assert_eq!(span(&expect(Class::Rtc, false, false, 0), "AS"), Some((E::fall(1), E::rise(2))));
    assert_eq!(span(&expect(Class::Rtc, true, true, 0), "RTCDS"), Some((E::fall(1), E::fall(2))));
    assert_eq!(span(&expect(Class::Rtc, false, true, 0), "RTCRW"), Some((E::fall(1), E::rise(2))));
    let ir = expect(Class::Rtc, true, false, 0);
    assert!(["AS", "RTCDS", "RTCRW"].iter().all(|s| span(&ir, s).is_none()));
    // The CF: starts at W1's rise; IORDY moves the end.
    assert_eq!(span(&expect(Class::Cf0, true, false, 0), "IORD"), Some((E::rise(1), E::fall(4))));
    assert_eq!(span(&expect(Class::Cf1, false, false, 3), "IOWR"), Some((E::rise(1), E::rise(7))));
    // The flash write starts at T1's Q2 rise [decided: owner, 2026-12-18], and the slot's /IOSEL at T1's rise.
    assert_eq!(span(&expect(Class::Flash, false, false, 0), "IOWR"), Some((E::q2_rise(0), E::rise(1))));
    assert_eq!(span(&expect(Class::Flash, true, false, 0), "IOWR"), None);
    assert_eq!(span(&expect(Class::CartIo, true, false, 1), "IOSEL"), Some((E::rise(0), E::fall(3))));
    assert_eq!(span(&expect(Class::CartIo, false, false, 0), "IOSEL"), Some((E::rise(0), E::rise(2))));
    // The slot data buffer: the ROM window's whole access, and cartridge I/O, to the final fall.
    assert_eq!(span(&expect(Class::RomWindow, false, false, 2), "SLOTBUFOE"), Some((E::rise(0), E::fall(3))));
    assert_eq!(span(&expect(Class::CartIo, false, false, 0), "SLOTBUFOE"), Some((E::rise(0), E::fall(2))));
}

#[test]
fn model_holds_selects_and_the_io_buffer() {
    use Edge as E;
    for (c, sel) in [(Class::Uart, "UARTCS"), (Class::Rtc, "RTCCS"), (Class::Cf0, "CFCS0"), (Class::Cf1, "CFCS1")] {
        let e = expect(c, true, false, 0);
        let n = e.waits;
        // Selects and /HOLD hold until the first rise after the access; the latch opens a quarter later.
        assert_eq!(span(&e, sel), Some((E::rise(0), E::rise(n + 1))), "{c:?}");
        assert_eq!(span(&e, "HOLD"), Some((E::rise(0), E::rise(n + 1))), "{c:?}");
        assert_eq!(span(&e, "IOLE"), Some((E::rise(0), E::q2_rise(n + 1))), "{c:?}");
        // The I/O data buffer: from L's fall at T1's Q2 rise to the final fall.
        assert_eq!(span(&e, "IOBUFOE"), Some((E::q2_rise(0), E::fall(n))), "{c:?}");
    }
    let cart = expect(Class::CartIo, true, false, 0);
    assert_eq!(span(&cart, "HOLD"), Some((E::rise(0), E::rise(3))));
    assert_eq!(span(&cart, "IOBUFOE"), None, "the cartridge isn't on the I/O bus");
    for c in [Class::None, Class::Flash, Class::RomWindow] {
        let e = expect(c, false, false, 0);
        assert!(span(&e, "HOLD").is_none() && span(&e, "IOLE").is_none() && span(&e, "IOBUFOE").is_none());
    }
}

// ---- 4.4: the fuse map against the model, from every reachable state ----

/// Every kind of access: each device's reads and writes, with IORDY and /WAIT patterns up to three extra waits
/// and both outcomes of a race.
fn variants() -> Vec<Access> {
    let mut v = vec![
        Access::fetch(0x00, 0x1000),
        Access::read(0x00, 0x2000),
        Access::write(0x00, 0x2000, 0x12),
        Access::read(0x07, 0x4000),
        Access::write(0x0F, 0x8000, 0x34),
        Access::read(0x00, 0xDF00),
        Access::write(0x00, 0xDF1F, 0x56),
        Access::read(0xF8, 0x1234),
        Access::write(0xF9, 0xDF20, 0x78),
        Access::read(0x00, 0xFFFC),
        Access::write(0x00, 0xFFFC, 0x9A),
        Access::read(0x05, 0xDF60),
        Access::internal(0x00, 0xDF20),
        Access::operand(0x00, 0xDF20),
        Access::read(0x00, 0xDF20),
        Access::write(0x00, 0xDF27, 0xBC),
        Access::read(0x00, 0xDF40),
        Access::write(0x00, 0xDF41, 0xDE),
        Access::write(0x00, 0xDF60, 0x0A),
        Access::read(0x00, 0xDF61),
        Access::write(0x00, 0xDF61, 0xF0),
        Access::read(0x00, 0xDF60),
        Access::read(0x00, 0xDFC0),
        Access::write(0x00, 0xDFC0, 0x00),
    ];
    for (bank, off) in [(0x00, 0xDF80), (0x00, 0xDFA7), (0xF0, 0x1234), (0x00, 0xDE00)] {
        for rwb in [true, false] {
            let a = if rwb { Access::read(bank, off) } else { Access::write(bank, off, 0x3C) };
            for extra in 0..=3 {
                v.push(a.extra(extra));
            }
            for extra in [0, 2] {
                v.push(a.extra(extra).race(true));
                v.push(a.extra(extra).race(false));
            }
        }
    }
    v
}

/// The accesses that can come before another: one of each kind, since IORDY and /WAIT leave no trace in the
/// state an access ends in.
fn predecessors() -> Vec<Access> {
    variants().into_iter().filter(|a| a.extra == 0 && a.race.is_none()).collect()
}

/// Two accesses that both hold /HOLD can't come in consecutive cycles: the system-bus spec's firmware rules
/// (8-bit I/O, no read-modify-write, no block moves on I/O) leave no way to make them.
fn allowed(a: &Access, b: &Access) -> bool {
    !(a.class().is_io() && b.class().is_io())
}

#[test]
fn waitstate_gal_matches_its_model_from_every_reachable_state() {
    let vars = variants();
    assert_eq!(vars.len(), 24 + 4 * 2 * 8);
    let mut runs = 0;
    let mut pairs = 0;
    let mut failures = Vec::new();
    for p in predecessors() {
        // One run per predecessor: p, then each variant, separated by p again (or a fetch, where the rule
        // forbids two held accesses in a row).
        let mut seq = vec![Access::fetch(0x00, 0x1000)];
        for c in vars.iter().filter(|c| allowed(&p, c)) {
            if seq.last().is_some_and(|l| !allowed(l, &p)) {
                seq.push(Access::fetch(0x00, 0x1000));
            }
            seq.push(p);
            seq.push(*c);
            pairs += 1;
        }
        runs += 1;
        match sim::run(&seq) {
            Ok(t) => {
                for f in checks::check(&t) {
                    failures.push(format!("after {p}: {f}"));
                }
            }
            Err(e) => failures.push(format!("after {p}: {e}")),
        }
    }
    assert!(pairs > 1500, "{pairs} pairs in {runs} runs");
    assert!(failures.is_empty(), "{} failures:\n{}", failures.len(), failures.join("\n"));
}

#[test]
fn iordy_and_wait_held_low_elsewhere_change_nothing() {
    // A card or cartridge that holds its line low outside its own accesses doesn't stretch anyone else's: RDY
    // samples IORDY only for the CF, and /WAIT only for the slot.
    let mut acc = Vec::new();
    for a in predecessors().into_iter().filter(|a| !a.class().extendable()) {
        acc.push(Access::fetch(0x00, 0x1000));
        acc.push(a);
    }
    let cfg = sim::Config::default();
    let bus = sim::Bus::with(&cfg, |_, _| {}).unwrap();
    let t = bus.run_with_lines_low(&acc).unwrap_or_else(|e| panic!("{e}"));
    let f = checks::check(&t);
    assert!(f.is_empty(), "{}", f.iter().map(|f| format!("{f}\n")).collect::<String>());
}
