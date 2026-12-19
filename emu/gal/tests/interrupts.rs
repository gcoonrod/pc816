//! A test for each `interrupts` scenario the bus simulation decides, named after it (task 5.1). IRQB is the
//! interrupt GAL's IRQ through one CD74HCT14 inverter (design D4), so IRQB low is IRQ high. Each scenario runs on
//! the committed GALs, and again with its source read at the wrong polarity in the interrupt GAL, where it must
//! fail.

#[macro_use]
mod harness;

use harness::{Edit, Scenario, go_with, invert_input};
use pc816_gal::T;
use pc816_gal::device::Gal;
use pc816_gal::model::waitstate::Edge;
use pc816_gal::model::{SOURCE_NETS, SOURCES, idle_levels, levels_requesting};
use pc816_gal::sim::{Access, Config, Trace};

/// The interrupt GAL's outputs that read the sources.
const READERS: [&str; 9] = ["IRQ", "D0", "D1", "D2", "D3", "D4", "D5", "D6", "D7"];

/// Reads source `k` at the wrong polarity, wherever the interrupt GAL reads it.
fn invert(g: &mut Gal, k: usize) {
    for out in READERS {
        let i = g.olmc_of(g.pin_of(out).unwrap()).unwrap();
        let p = g.pin_of(SOURCE_NETS[k]).unwrap();
        let reads = g.olmcs[i].sum.iter().any(|t| matches!(t, pc816_gal::device::Term::And(l) if l.iter().any(|x| x.0 == p)));
        if reads {
            invert_input(g, out, SOURCE_NETS[k]);
        }
    }
}

fn irqb(t: &Trace, edge: u64) -> &'static str {
    if t.at("IRQ", edge) == T::H { "low" } else { "high" }
}

/// IRQB's level throughout the snapshots from `from` to `to`, if it doesn't change.
fn irqb_steady(t: &Trace, from: u64, to: u64) -> Option<&'static str> {
    let from = from.max(t.snaps[0].edge);
    let first = irqb(t, from);
    t.snaps.iter().filter(|x| x.edge >= from && x.edge <= to).all(|x| {
        (x.values[t.net("IRQ")] == T::H) == (first == "low")
    }).then_some(first)
}

fn status_read(cfg: &Config, edit: Edit, before: &[Access]) -> Result<(Trace, Option<u8>), String> {
    let mut acc = before.to_vec();
    acc.push(Access::read(0x00, 0xDFC0));
    acc.push(Access::fetch(0x00, 0x1003));
    let t = go_with(cfg, edit, &acc)?;
    let read = t.spans[before.len()].read;
    Ok((t, read))
}

// ---- the scenarios ----

/// "Seven sources share IRQB": The UART's active-high request.
fn the_uarts_active_high_request(edit: Edit) -> Result<(), String> {
    let raise = Access::fetch(0x00, 0x1001).irq(levels_requesting(1 << 2));
    let (t, read) = status_read(&Config::default(), edit, &[Access::fetch(0x00, 0x1000), raise])?;
    let at = t.edge_of(1, Edge::q2_rise(0));
    ensure!(irqb_steady(&t, 0, at - 1) == Some("high"), "IRQB isn't high before the UART requests");
    ensure!(irqb(&t, at) == "low", "IRQB is {} after the UART raises INTRPT", irqb(&t, at));
    ensure!(read == Some(0x84), "the status register reads {read:02X?}");
    Ok(())
}

/// "Seven sources share IRQB": Clearing the last request.
fn clearing_the_last_request(edit: Edit) -> Result<(), String> {
    for k in 0..7 {
        let cfg = Config { irq_levels: levels_requesting(1 << k), ..Config::default() };
        let clear = Access::fetch(0x00, 0x1001).irq(idle_levels());
        let (t, read) = status_read(&cfg, edit, &[Access::fetch(0x00, 0x1000), clear])?;
        let at = t.edge_of(1, Edge::q2_rise(0));
        let who = SOURCES[k];
        ensure!(irqb_steady(&t, 0, at - 1) == Some("low"), "IRQB isn't low while {who} requests");
        ensure!(irqb_steady(&t, at, u64::MAX) == Some("high"), "IRQB doesn't return high when {who} is cleared");
        ensure!(read == Some(0x00), "after {who} is cleared, the status register reads {read:02X?}");
    }
    Ok(())
}

/// "Each source is read at its own polarity": An empty CF socket. The 10 kΩ pull-down holds INTRQ low (design D4).
fn an_empty_cf_socket(edit: Edit) -> Result<(), String> {
    let mut levels = idle_levels();
    levels[5] = false;
    let cfg = Config { irq_levels: levels, ..Config::default() };
    let (t, read) = status_read(&cfg, edit, &[Access::fetch(0x00, 0x1000)])?;
    ensure!(irqb_steady(&t, 0, u64::MAX) == Some("high"), "IRQB doesn't stay high with the socket empty");
    ensure!(read == Some(0x00), "the status register reads {read:02X?}");
    Ok(())
}

/// "Each source is read at its own polarity": An empty slot. The 4.7 kΩ pull-up holds /IRQ high (design D4).
fn an_empty_slot(edit: Edit) -> Result<(), String> {
    let mut levels = idle_levels();
    levels[6] = true;
    let cfg = Config { irq_levels: levels, ..Config::default() };
    let (t, read) = status_read(&cfg, edit, &[Access::fetch(0x00, 0x1000)])?;
    ensure!(irqb_steady(&t, 0, u64::MAX) == Some("high"), "IRQB doesn't stay high with the slot empty");
    ensure!(read == Some(0x00), "the status register reads {read:02X?}");
    Ok(())
}

/// "The interrupt status register": The VDP's frame interrupt, found without touching the VDP.
fn the_vdps_frame_interrupt_found_without_touching_the_vdp(edit: Edit) -> Result<(), String> {
    let cfg = Config { irq_levels: levels_requesting(1 << 3), ..Config::default() };
    let (t, read) = status_read(&cfg, edit, &[Access::fetch(0x00, 0x1000)])?;
    ensure!(read == Some(0x88), "the status register reads {read:02X?}");
    // The VDP's status register and address latch change only on its own strobes [TI-DM p. 2-2].
    for n in ["CSR", "CSW"] {
        ensure!(t.changes(n, 0, u64::MAX).is_empty(), "~{n} changes during the run");
    }
    Ok(())
}

/// "The interrupt status register": Nothing pending.
fn nothing_pending(edit: Edit) -> Result<(), String> {
    let (_, read) = status_read(&Config::default(), edit, &[Access::fetch(0x00, 0x1000)])?;
    ensure!(read == Some(0x00), "the status register reads {read:02X?}");
    Ok(())
}

/// "The interrupt status register": Several sources at once.
fn several_sources_at_once(edit: Edit) -> Result<(), String> {
    let cfg = Config { irq_levels: levels_requesting(0b0001_0010), ..Config::default() };
    let (_, read) = status_read(&cfg, edit, &[Access::fetch(0x00, 0x1000)])?;
    ensure!(read == Some(0x92), "with VIA 2 and the RTC requesting, the status register reads {read:02X?}");
    Ok(())
}

// ---- breaking the polarities ----

const SCENARIOS: [(&str, Scenario, Edit); 7] = [
    ("the_uarts_active_high_request", the_uarts_active_high_request, |n, g| {
        if n == "interrupt" {
            invert(g, 2);
        }
    }),
    ("clearing_the_last_request", clearing_the_last_request, |n, g| {
        if n == "interrupt" {
            invert(g, 3);
        }
    }),
    ("an_empty_cf_socket", an_empty_cf_socket, |n, g| {
        if n == "interrupt" {
            invert(g, 5);
        }
    }),
    ("an_empty_slot", an_empty_slot, |n, g| {
        if n == "interrupt" {
            invert(g, 6);
        }
    }),
    ("the_vdps_frame_interrupt_found_without_touching_the_vdp", the_vdps_frame_interrupt_found_without_touching_the_vdp, |n, g| {
        if n == "interrupt" {
            invert(g, 3);
        }
    }),
    ("nothing_pending", nothing_pending, |n, g| {
        if n == "interrupt" {
            invert(g, 0);
        }
    }),
    ("several_sources_at_once", several_sources_at_once, |n, g| {
        if n == "interrupt" {
            invert(g, 4);
        }
    }),
];

fn ok(name: &str) {
    harness::ok(&SCENARIOS, name);
}

/// One test per scenario, named after it.
mod scenario {
    macro_rules! tests {
        ($($name:ident),* $(,)?) => {
            $(
                #[test]
                fn $name() {
                    super::ok(stringify!($name));
                }
            )*
            #[test]
            fn every_scenario_has_a_test() {
                let named = [$(stringify!($name)),*];
                for (n, _, _) in super::SCENARIOS {
                    assert!(named.contains(&n), "{n} has no test");
                }
            }
        };
    }
    tests!(
        the_uarts_active_high_request,
        clearing_the_last_request,
        an_empty_cf_socket,
        an_empty_slot,
        the_vdps_frame_interrupt_found_without_touching_the_vdp,
        nothing_pending,
        several_sources_at_once,
    );
}

#[test]
fn each_scenario_fails_when_its_source_is_read_at_the_wrong_polarity() {
    harness::each_fails_when_broken(&SCENARIOS);
}

#[test]
fn every_source_inverted_fails_some_scenario() {
    // Clearing the last request, and Nothing pending, each catch an inversion of any of the seven sources.
    for k in 0..7 {
        let fails = |s: Scenario, e: Edit| s(e).is_err();
        let caught = [
            fails(clearing_the_last_request, INVERT[k]),
            fails(nothing_pending, INVERT[k]),
        ];
        assert!(caught.iter().all(|&c| c), "{} inverted: {caught:?}", SOURCES[k]);
    }
}

const INVERT: [Edit; 7] = [
    |n, g| if n == "interrupt" { invert(g, 0) },
    |n, g| if n == "interrupt" { invert(g, 1) },
    |n, g| if n == "interrupt" { invert(g, 2) },
    |n, g| if n == "interrupt" { invert(g, 3) },
    |n, g| if n == "interrupt" { invert(g, 4) },
    |n, g| if n == "interrupt" { invert(g, 5) },
    |n, g| if n == "interrupt" { invert(g, 6) },
];
