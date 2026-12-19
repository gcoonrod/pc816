//! A test for each `system-bus` scenario the bus simulation decides, in the change's delta and in the main spec,
//! and the `programmable-logic` spec's two bus scenarios, named after them (task 4.6). Each scenario runs on the
//! committed GALs, and again with the equation that decides it broken, where it must fail.
//!
//! The simulation's edges are a quarter of a PHI2 cycle apart, 31.25 ns. A setup or hold here is counted in
//! those quarters; the gate delays inside each quarter are the timing budget's (`checks/timing-figures.toml`).

#[macro_use]
mod harness;

use harness::{Edit, Scenario, drop_literals, drop_term, drop_terms_with, go, go_with};
use pc816_gal::T;
use pc816_gal::model::waitstate::Edge;
use pc816_gal::sim::{Access, Config, Trace, checks, rtc_initial};

const QUARTER_NS: u64 = 31_250; // in picoseconds

/// Picoseconds between two edges.
fn ps(from: u64, to: u64) -> u64 {
    (to - from) * QUARTER_NS
}

/// The edges at which `name` changes, over the whole run.
fn edges(t: &Trace, name: &str) -> Vec<(u64, T)> {
    t.changes(name, 0, u64::MAX)
}

fn active_in(t: &Trace, names: &[&str], from: u64, to: u64) -> Option<(String, u64)> {
    for s in t.snaps.iter().filter(|s| s.edge >= from && s.edge < to) {
        for &n in names {
            if s.values[t.net(n)] == checks::active_level(n) {
                return Some((n.to_string(), s.edge));
            }
        }
    }
    None
}

const IO_SELECTS: [&str; 9] = ["UARTCS", "CFCS0", "CFCS1", "RTCCS", "CSR", "CSW", "AS", "RTCDS", "RTCRW"];

// ---- the scenarios ----

/// system-bus, "Wait states per device": A UART read takes three cycles.
fn a_uart_read_takes_three_cycles(edit: Edit) -> Result<(), String> {
    let t = go(edit, &[Access::fetch(0x00, 0x1000), Access::read(0x00, 0xDF20), Access::fetch(0x00, 0x1003)])?;
    let s = &t.spans[1];
    let cycles = s.last - s.t1 + 1;
    ensure!(cycles == 3, "the data cycle lasts {cycles} PHI2 periods, {} ns", cycles * 125);
    Ok(())
}

/// system-bus, "Wait states per device": The CF card extends an access.
fn the_cf_card_extends_an_access(edit: Edit) -> Result<(), String> {
    for (a, seen_late) in [
        (Access::read(0x00, 0xDF80).extra(2), false),
        (Access::read(0x00, 0xDF80).extra(1).race(true), false),
        (Access::read(0x00, 0xDF80).extra(1).race(false), true),
    ] {
        let t = go(edit, &[Access::fetch(0x00, 0x1000), a, Access::fetch(0x00, 0x1003)])?;
        let s = &t.spans[1];
        let rise = edges(&t, "IORDY").iter().find(|c| c.1 == T::H).map(|c| c.0).ok_or("IORDY never rises")?;
        // The access ends at the first PHI2 rise that sees IORDY high: the next rise, or, in a race the register
        // loses, the one after.
        let first = rise.div_ceil(4) + u64::from(seen_late);
        ensure!(s.last == first, "{a}: the access ends in cycle {}, but IORDY is seen high in cycle {first}", s.last);
        ensure!(s.read == Some(0x80), "{a}: the CPU reads {:?}, not the card's $80", s.read);
    }
    Ok(())
}

/// system-bus, "Wait states per device": Reading the interrupt status register.
fn reading_the_interrupt_status_register(edit: Edit) -> Result<(), String> {
    let t = go(edit, &[Access::fetch(0x00, 0x1000), Access::read(0x00, 0xDFC0), Access::fetch(0x00, 0x1003)])?;
    let s = &t.spans[1];
    ensure!(s.last - s.t1 + 1 == 3, "the data cycle lasts {} PHI2 periods", s.last - s.t1 + 1);
    ensure!(s.read == Some(0x00), "with no source requesting, the CPU reads {:?}", s.read);
    Ok(())
}

/// programmable-logic, "Bus cycles are simulated through all the logic": A UART read.
fn a_uart_read(edit: Edit) -> Result<(), String> {
    let t = go(edit, &[Access::fetch(0x00, 0x1000), Access::read(0x00, 0xDF20), Access::fetch(0x00, 0x1003)])?;
    let s = &t.spans[1];
    let low = (s.t1..=s.last).filter(|&c| t.at("RDY", 4 * c + 1) == T::L).count();
    ensure!(low == 2, "RDY is low at {low} PHI2 falls");
    let iord = edges(&t, "IORD");
    ensure!(
        iord == vec![(t.edge_of(1, Edge::fall(1)), T::L), (t.edge_of(1, Edge::fall(2)), T::H)],
        "/IORD changes at {iord:?}"
    );
    let cs = edges(&t, "UARTCS");
    ensure!(cs == vec![(4 * s.t1, T::L), (4 * (s.last + 1), T::H)], "the UART's select changes at {cs:?}");
    Ok(())
}

/// programmable-logic, "Bus cycles are simulated through all the logic": A CF read extended by IORDY.
fn a_cf_read_extended_by_iordy(edit: Edit) -> Result<(), String> {
    let t = go(edit, &[Access::fetch(0x00, 0x1000), Access::read(0x00, 0xDF80).extra(3), Access::fetch(0x00, 0x1003)])?;
    let s = &t.spans[1];
    ensure!(s.last - s.t1 + 1 == 8, "the access lasts {} PHI2 cycles", s.last - s.t1 + 1);
    let iord = edges(&t, "IORD");
    ensure!(iord.len() == 2 && iord[0].1 == T::L && iord[1].1 == T::H, "-IORD changes at {iord:?}");
    Ok(())
}

/// system-bus, "I/O-bus addresses and selects are held after each access": A UART FIFO read followed by an opcode
/// fetch.
fn a_uart_fifo_read_followed_by_an_opcode_fetch(edit: Edit) -> Result<(), String> {
    let t = go(edit, &[Access::fetch(0x00, 0x1000), Access::read(0x00, 0xDF20), Access::fetch(0x00, 0x1003)])?;
    let r = edges(&t, "IORD").iter().find(|c| c.1 == T::H).ok_or("/IORD never rises")?.0;
    let mut held = edges(&t, "UARTCS").iter().map(|c| c.0).filter(|&e| e >= r).min().unwrap_or(u64::MAX);
    for la in ["LA0", "LA1", "LA2"] {
        held = held.min(edges(&t, la).iter().map(|c| c.0).filter(|&e| e >= r).min().unwrap_or(u64::MAX));
    }
    ensure!(held != u64::MAX && ps(r, held) >= 20_000, "the select and A0-A2 hold {} ps after /IORD rises", ps(r, held));
    let a: Vec<usize> = (0..16).map(|k| t.net(&format!("A{k}"))).collect();
    let fetch_seen = t.snaps.iter().any(|s| {
        s.values[t.net("UARTCS")] == T::L
            && (0..16).all(|k| s.values[a[k]] == T::from_bool(0x1003 & (1 << k) != 0))
    });
    ensure!(fetch_seen, "the CPU's address lines never carry the fetch's address while the select is held");
    Ok(())
}

/// system-bus, "I/O-bus addresses and selects are held after each access": A CF register write.
fn a_cf_register_write(edit: Edit) -> Result<(), String> {
    let t = go(edit, &[Access::fetch(0x00, 0x1000), Access::write(0x00, 0xDF82, 0x01), Access::fetch(0x00, 0x1003)])?;
    let w = edges(&t, "IOWR");
    ensure!(w.len() == 2, "-IOWR changes at {w:?}");
    let (f, r) = (w[0].0, w[1].0);
    let cs = edges(&t, "CFCS0");
    ensure!(cs.len() == 2, "-CS0 changes at {cs:?}");
    let (mut valid, mut until) = (cs[0].0, cs[1].0);
    for la in ["LA0", "LA1", "LA2"] {
        for (e, _) in edges(&t, la) {
            if e <= f {
                valid = valid.max(e);
            } else if e > r {
                until = until.min(e);
            } else {
                return Err(format!("{la} changes during the strobe, at {e}"));
            }
        }
    }
    ensure!(ps(valid, f) >= 70_000, "-CS0 and A0-A2 are valid {} ps before -IOWR falls", ps(valid, f));
    ensure!(ps(r, until) >= 20_000, "-CS0 and A0-A2 stay valid {} ps after -IOWR rises", ps(r, until));
    Ok(())
}

/// system-bus, "Access qualification": A flash write at an I/O offset.
fn a_flash_write_at_an_io_offset(edit: Edit) -> Result<(), String> {
    let t = go(edit, &[Access::fetch(0x00, 0x1000), Access::write(0xF9, 0xDF20, 0x5A), Access::fetch(0x00, 0x1003)])?;
    let s = &t.spans[1];
    let w = edges(&t, "IOWR");
    ensure!(w.len() == 2, "the flash's /WE changes at {w:?}");
    let r = w[1].0;
    let before = t.snaps[t.snap_index(r).unwrap() - 1].values[t.net("FLASHCE")];
    ensure!(before == T::L, "/FLASH_CE is {before} as /WE rises: the flash isn't written");
    let sel = active_in(&t, &IO_SELECTS, 4 * s.t1, 4 * (s.last + 2));
    ensure!(sel.is_none(), "{sel:?} is active during the flash write");
    Ok(())
}

/// system-bus, "Access qualification": RAM at an I/O offset in another bank.
fn ram_at_an_io_offset_in_another_bank(edit: Edit) -> Result<(), String> {
    let t = go(edit, &[Access::fetch(0x00, 0x1000), Access::read(0x05, 0xDF60), Access::fetch(0x00, 0x1003)])?;
    let s = &t.spans[1];
    ensure!(s.last == s.t1, "the access has {} wait states", s.last - s.t1);
    ensure!(t.at("RAM0OE", 4 * s.t1 + 1) == T::L, "/RAM0_OE isn't active");
    let mut names = IO_SELECTS.to_vec();
    names.extend(["IORD", "IOWR", "IOSEL", "HOLD"]);
    let sel = active_in(&t, &names, 4 * s.t1, 4 * (s.last + 1));
    ensure!(sel.is_none(), "{sel:?} is active");
    Ok(())
}

/// system-bus, "Access qualification": An internal cycle at an I/O address.
fn an_internal_cycle_at_an_io_address(edit: Edit) -> Result<(), String> {
    let t = go(edit, &[Access::fetch(0x00, 0x1000), Access::internal(0x00, 0xDF20), Access::fetch(0x00, 0x1003)])?;
    let s = &t.spans[1];
    ensure!(s.last == s.t1, "the cycle has {} wait states", s.last - s.t1);
    let mut io = IO_SELECTS.to_vec();
    io.extend(["IORD", "IOWR", "IOSEL", "HOLD"]);
    let sel = active_in(&t, &io, 4 * s.t1, 4 * (s.last + 1));
    ensure!(sel.is_none(), "{sel:?} is selected");
    // The memory enables follow the CPU's address, which moves on to the next fetch just after the fall.
    let mem = ["RAM0OE", "RAM0WE", "RAM1OE", "RAM1WE", "FLASHCE", "ROMSEL"];
    for x in t.snaps.iter().filter(|x| x.edge >= 4 * s.t1 && (x.edge, x.sub) <= (4 * s.last + 2, 0)) {
        for n in mem {
            ensure!(x.values[t.net(n)] == T::H, "{n} is selected at {}", t.describe(x.edge));
        }
    }
    Ok(())
}

/// system-bus, "The I/O bus is isolated from the bank byte and slow drivers": A VDP read followed by an opcode
/// fetch.
fn a_vdp_read_followed_by_an_opcode_fetch(edit: Edit) -> Result<(), String> {
    let t = go(edit, &[Access::fetch(0x00, 0x1000), Access::read(0x00, 0xDF40), Access::fetch(0x00, 0x1003)])?;
    let (v, f) = (&t.spans[1], &t.spans[2]);
    ensure!(v.read == Some(0x40), "the VDP read returns {:?}", v.read);
    // The VDP may drive its pins for 100 ns after ~CSR rises [TI-9118 p. 4-9]; the I/O data buffer is off from
    // that same fall until after the fetch, so only the SRAM drives the CPU's data bus during the fetch.
    let on = active_in(&t, &["IOBUFOE"], 4 * v.last + 2, 4 * (f.last + 1));
    ensure!(on.is_none(), "the I/O data buffer is on at {on:?}");
    ensure!(t.at("RAM0OE", 4 * f.t1 + 1) == T::L, "the fetch doesn't read SRAM");
    Ok(())
}

/// system-bus, "The I/O bus is isolated from the bank byte and slow drivers": A UART write's data hold.
fn a_uart_writes_data_hold(edit: Edit) -> Result<(), String> {
    let t = go(edit, &[Access::fetch(0x00, 0x1000), Access::write(0x00, 0xDF20, 0xA5), Access::fetch(0x00, 0x1003)])?;
    let w = edges(&t, "IOWR");
    ensure!(w.len() == 2, "/IOWR changes at {w:?}");
    let (f, r) = (w[0].0, w[1].0);
    let iod: Vec<usize> = (0..8).map(|k| t.net(&format!("IOD{k}"))).collect();
    let carries = |e: u64| {
        let s = &t.snaps[t.snap_index(e).unwrap()];
        (0..8).all(|k| s.values[iod[k]] == T::from_bool(0xA5 & (1 << k) != 0))
    };
    ensure!((f - 1..=r).all(carries), "the I/O bus doesn't carry the data through the strobe");
    let hold = (r..).take_while(|&e| carries(e)).count() as u64;
    ensure!(hold * QUARTER_NS >= 15_000, "the data is held {} ps after /IOWR rises", hold * QUARTER_NS);
    Ok(())
}

fn bank(t: &Trace, s: &pc816_gal::sim::Snap) -> u8 {
    (0..8).filter(|&k| s.values[t.net(&format!("A{}", 16 + k))] == T::H).map(|k| 1u8 << k).sum()
}

/// system-bus, "The bank address outlasts every select": The end of an SRAM write.
fn the_end_of_an_sram_write(edit: Edit) -> Result<(), String> {
    let t = go(edit, &[Access::fetch(0x00, 0x1000), Access::write(0x07, 0x4000, 0x33), Access::read(0x00, 0x1003)])?;
    let we = edges(&t, "RAM0WE");
    ensure!(we.len() == 2 && we[1].1 == T::H, "/WE changes at {we:?}");
    let k = t.snaps.iter().position(|s| s.edge == we[1].0 && s.values[t.net("RAM0WE")] == T::H).unwrap();
    ensure!(bank(&t, &t.snaps[k]) & 7 == 7, "A16-A18 read {} as /WE rises", bank(&t, &t.snaps[k]) & 7);
    let change = t.snaps[k..].iter().find(|s| bank(&t, s) != 0x07).ok_or("the bank never changes")?;
    ensure!(change.edge > we[1].0, "the bank latch changes at the same edge as /WE rises");
    Ok(())
}

/// system-bus, "The bank address outlasts every select": The end of a flash read in the boot window.
fn the_end_of_a_flash_read_in_the_boot_window(edit: Edit) -> Result<(), String> {
    let cfg = Config { switches_on: 0b101, ..Config::default() };
    let t = go_with(&cfg, edit, &[Access::fetch(0x00, 0x1000), Access::read(0x00, 0xFFFC), Access::read(0x05, 0x1234)])?;
    let s = &t.spans[1];
    let fa = |x: &pc816_gal::sim::Snap| -> u8 {
        (0..3).filter(|&k| x.values[t.net(&format!("FA{}", 16 + k))] == T::H).map(|k| 1u8 << k).sum()
    };
    // Until the CPU has taken the data, at the final fall, the flash's A16-A18 select block 5.
    let taken = t.snaps.iter().position(|x| x.edge == 4 * s.last + 2).unwrap();
    for x in t.snaps.iter().filter(|x| x.edge >= 4 * s.t1).take_while(|x| x.edge < 4 * s.last + 2) {
        ensure!(fa(x) == 5, "the flash's A16-A18 read {} at {}", fa(x), t.describe(x.edge));
    }
    ensure!(fa(&t.snaps[taken]) == 5, "the flash's A16-A18 change as PHI2 falls");
    // The bank byte $05 reaches them only when the bank latch opens, a quarter later.
    let b = t.snaps.iter().find(|x| bank(&t, x) == 0x05).ok_or("the bank never changes")?;
    ensure!(b.edge == 4 * s.last + 3, "the bank latch changes at {}", t.describe(b.edge));
    Ok(())
}

/// system-bus, "The RTC sees only its own accesses": A UART access between the index and the data.
fn a_uart_access_between_the_index_and_the_data(edit: Edit) -> Result<(), String> {
    let t = go(
        edit,
        &[
            Access::fetch(0x00, 0x1000),
            Access::write(0x00, 0xDF60, 0x0A),
            Access::fetch(0x00, 0x1003),
            Access::read(0x00, 0xDF21),
            Access::fetch(0x00, 0x1006),
            Access::read(0x00, 0xDF61),
            Access::fetch(0x00, 0x1009),
        ],
    )?;
    let want = rtc_initial(0x0A);
    ensure!(t.spans[5].read == Some(want), "the read returns {:?}, not register A's ${want:02X}", t.spans[5].read);
    Ok(())
}

/// The latched A16-A23, if every bit is known.
fn latched(t: &Trace, s: &pc816_gal::sim::Snap) -> Option<u8> {
    byte(t, s, "A", 16)
}

fn byte(t: &Trace, s: &pc816_gal::sim::Snap, prefix: &str, first: usize) -> Option<u8> {
    let mut b = 0u8;
    for k in 0..8 {
        match s.values[t.net(&format!("{prefix}{}", first + k))] {
            T::H => b |= 1 << k,
            T::L => {}
            T::X => return None,
        }
    }
    Some(b)
}

/// The snapshots from the access's first PHI2 rise to its final fall, before the CPU's address changes.
fn through<'a>(t: &'a Trace, s: &pc816_gal::sim::Span) -> impl Iterator<Item = &'a pc816_gal::sim::Snap> {
    let (from, to) = (4 * s.t1, 4 * s.last + 2);
    t.snaps.iter().filter(move |x| x.edge >= from && (x.edge, x.sub) <= (to, 0))
}

/// system-bus, "One strobe per access": A waited VDP read advances the address once.
fn a_waited_vdp_read_advances_the_address_once(edit: Edit) -> Result<(), String> {
    let t = go(edit, &[Access::fetch(0x00, 0x1000), Access::read(0x00, 0xDF40), Access::fetch(0x00, 0x1003)])?;
    let s = &t.spans[1];
    ensure!(s.last - s.t1 == 3, "the read has {} wait states", s.last - s.t1);
    // The VDP's address register increments after every data access [TI-DM p. 2-3]: once for each ~CSR pulse.
    let falls = edges(&t, "CSR").iter().filter(|c| c.1 == T::L).count();
    ensure!(falls == 1, "~CSR falls {falls} times, so the VDP's address advances by {falls}");
    Ok(())
}

/// system-bus, "The bank address is held through waits": A waited access in bank $F9.
fn a_waited_access_in_bank_f9(edit: Edit) -> Result<(), String> {
    let read = Access::read(0xF9, 0x0000).returning(0x12);
    let t = go(edit, &[Access::fetch(0x00, 0x1000), read, Access::fetch(0x00, 0x1003)])?;
    let s = &t.spans[1];
    ensure!(s.last > s.t1, "the read isn't waited");
    for x in through(&t, s) {
        let b = latched(&t, x);
        ensure!(b == Some(0xF9), "the latched A16-A23 read {b:02X?} at {}", t.describe(x.edge));
    }
    Ok(())
}

/// system-bus, "RDY is driven by the wait-state logic alone": The CPU and the bank latch agree about waits.
fn the_cpu_and_the_bank_latch_agree_about_waits(edit: Edit) -> Result<(), String> {
    for a in [
        Access::read(0x00, 0xDF80).extra(1).returning(0x34),
        Access::read(0x00, 0xDF80).extra(3).returning(0x34),
        Access::read(0x00, 0xDF80).extra(1).race(true).returning(0x34),
        Access::read(0x00, 0xDF80).extra(2).race(false).returning(0x34),
        Access::write(0x00, 0xDF80, 0x5A).extra(2),
    ] {
        let t = go(edit, &[Access::fetch(0x00, 0x1000), a, Access::fetch(0x00, 0x1003)])?;
        let s = &t.spans[1];
        let rdy = edges(&t, "RDY");
        for &(e, _) in &rdy {
            ensure!(e % 4 == 0, "{a}: RDY changes at {}, away from a PHI2 rise", t.describe(e));
        }
        // RDY rises at the first PHI2 rise after IORDY's, or, in a race the register loses, the one after.
        let iordy = edges(&t, "IORDY").iter().find(|c| c.1 == T::H).map(|c| c.0).ok_or("IORDY never rises")?;
        let want = 4 * (iordy.div_ceil(4) + u64::from(a.race == Some(false)));
        ensure!(rdy.contains(&(want, T::H)), "{a}: RDY changes at {rdy:?}; IORDY rises at {iordy}");
        // The latch is closed through each PHI2-low phase in which the CPU waits, and opens in the final one.
        for c in s.t1..s.last {
            for e in [4 * c + 2, 4 * c + 3] {
                ensure!(t.at("LE", e) == T::L, "{a}: LE is {} at {}, while the CPU waits", t.at("LE", e), t.describe(e));
            }
        }
        ensure!(t.at("LE", 4 * s.last + 3) == T::H, "{a}: LE doesn't open after the CPU takes the data");
        for x in through(&t, s) {
            let b = latched(&t, x);
            ensure!(b == Some(0x00), "{a}: the latched A16-A23 read {b:02X?} at {}", t.describe(x.edge));
        }
    }
    Ok(())
}

/// system-bus, "The bank latch captures only the CPU's bank byte": A read of $FF in bank $00.
fn a_read_of_ff_in_bank_00(edit: Edit) -> Result<(), String> {
    let read = Access::read(0x00, 0x4000).returning(0xFF);
    let t = go(edit, &[Access::fetch(0x00, 0x1000), read, Access::fetch(0x00, 0x1003)])?;
    let s = &t.spans[1];
    for x in through(&t, s) {
        let b = latched(&t, x);
        ensure!(b == Some(0x00), "the latched A16-A23 read {b:02X?} at {}", t.describe(x.edge));
    }
    let passed = through(&t, s).any(|x| byte(&t, x, "BB", 0) == Some(0xFF));
    ensure!(passed, "the '245 never passes the $FF to the CPU's D0-D7");
    Ok(())
}

// ---- breaking the equations ----

/// system-bus, "The system data bus changes hands with a gap": An I/O read followed by an opcode fetch from RAM.
fn an_io_read_followed_by_an_opcode_fetch_from_ram(edit: Edit) -> Result<(), String> {
    let t = go(edit, &[Access::fetch(0x00, 0x1000), Access::read(0x00, 0xDF20), Access::fetch(0x00, 0x1003)])?;
    let (u, f) = (&t.spans[1], &t.spans[2]);
    // From the UART read's final fall to the fetch's PHI2 rise, nothing turns on to drive the system data bus.
    let on = active_in(&t, &["RAM0OE", "RAM1OE", "FLASHOE"], 4 * u.last + 2, 4 * f.t1);
    ensure!(on.is_none(), "a memory's /OE is low at {on:?}, while PHI2 is low");
    ensure!(t.at("IOBUFOE", 4 * u.last + 2) == T::H, "the I/O data buffer is still on after the final fall");
    ensure!(t.at("RAM0OE", 4 * f.t1) == T::L, "the fetch's RAM doesn't drive at its PHI2 rise");
    Ok(())
}

/// system-bus, "The system data bus changes hands with a gap": A flash read followed by a RAM read.
fn a_flash_read_followed_by_a_ram_read(edit: Edit) -> Result<(), String> {
    let t = go(edit, &[Access::fetch(0x00, 0x1000), Access::read(0xF9, 0x0000), Access::read(0x00, 0x2000)])?;
    let (fl, r) = (&t.spans[1], &t.spans[2]);
    ensure!(fl.last > fl.t1, "the flash read isn't waited");
    // The flash drives from T1's PHI2 rise through its wait to the final fall, and not while PHI2 is low before it.
    let early = active_in(&t, &["FLASHOE"], 4 * fl.t1 - 2, 4 * fl.t1);
    ensure!(early.is_none(), "the flash's /OE is low at {early:?}, before T1's PHI2 rise");
    for s in t.snaps.iter().filter(|s| s.edge >= 4 * fl.t1 && s.edge < 4 * fl.last + 2) {
        ensure!(s.values[t.net("FLASHOE")] == T::L, "the flash's /OE is high at {}, inside the access", t.describe(s.edge));
    }
    ensure!(t.at("FLASHOE", 4 * fl.last + 2) == T::H, "the flash's /OE is still low after the final fall");
    let on = active_in(&t, &["RAM0OE", "RAM1OE"], 4 * fl.last + 2, 4 * r.t1);
    ensure!(on.is_none(), "a RAM's /OE is low at {on:?}, while PHI2 is low");
    Ok(())
}

const SCENARIOS: [(&str, Scenario, Edit); 21] = [
    ("a_uart_read_takes_three_cycles", a_uart_read_takes_three_cycles, |n, g| {
        if n == "waitstate" {
            drop_term(g, "RDY", &["/RDY", "/K1", "K0", "BANK0", "/DC2", "DC0"]);
        }
    }),
    ("the_cf_card_extends_an_access", the_cf_card_extends_an_access, |n, g| {
        if n == "waitstate" {
            drop_literals(g, "RDY", Some(&["/RDY", "K1", "/K0", "BANK0", "DC2", "/DC1", "IORDY"]), &["IORDY"]);
        }
    }),
    ("reading_the_interrupt_status_register", reading_the_interrupt_status_register, |n, g| {
        if n == "waitstate" {
            drop_term(g, "RDY", &["/RDY", "/K1", "K0", "BANK0", "DC2", "DC1", "/DC0"]);
        }
    }),
    ("a_uart_read", a_uart_read, |n, g| {
        if n == "waitstate" {
            drop_term(g, "IORD", &["/IORD", "/L"]);
        }
    }),
    ("a_cf_read_extended_by_iordy", a_cf_read_extended_by_iordy, |n, g| {
        if n == "waitstate" {
            drop_literals(g, "RDY", Some(&["/RDY", "K1", "/K0", "BANK0", "DC2", "/DC1", "IORDY"]), &["IORDY"]);
        }
    }),
    ("a_uart_fifo_read_followed_by_an_opcode_fetch", a_uart_fifo_read_followed_by_an_opcode_fetch, |n, g| {
        if n == "ioselect" {
            drop_literals(g, "UARTCS", None, &["/HOLD"]);
        }
    }),
    ("a_cf_register_write", a_cf_register_write, |n, g| {
        if n == "waitstate" {
            drop_literals(g, "IOWR", Some(&["/RDY", "/K1", "K0", "/RWB", "BANK0", "DC2", "/DC1"]), &["K0"]);
        }
    }),
    ("a_flash_write_at_an_io_offset", a_flash_write_at_an_io_offset, |n, g| {
        if n == "waitstate" {
            drop_term(g, "HOLD", &["/BANK0"]);
        }
    }),
    ("ram_at_an_io_offset_in_another_bank", ram_at_an_io_offset_in_another_bank, |n, g| {
        if n == "waitstate" {
            drop_term(g, "RDY", &["FLASHCE", "ROMSEL", "/BANK0"]);
        }
    }),
    ("an_internal_cycle_at_an_io_address", an_internal_cycle_at_an_io_address, |n, g| {
        if n == "address" {
            for dc in ["DC2", "DC1", "DC0"] {
                drop_literals(g, dc, None, &["VDA"]);
            }
        }
    }),
    ("a_vdp_read_followed_by_an_opcode_fetch", a_vdp_read_followed_by_an_opcode_fetch, |n, g| {
        if n == "ioselect" {
            drop_literals(g, "IOBUFOE", None, &["/L"]);
        }
    }),
    ("a_uart_writes_data_hold", a_uart_writes_data_hold, |n, g| {
        if n == "waitstate" {
            drop_term(g, "IOWR", &["/IOWR", "/RDY"]);
        }
    }),
    ("the_end_of_an_sram_write", the_end_of_an_sram_write, |n, g| {
        if n == "clockterm" {
            drop_literals(g, "DLE", None, &["/Q1"]);
        }
    }),
    ("the_end_of_a_flash_read_in_the_boot_window", the_end_of_a_flash_read_in_the_boot_window, |n, g| {
        if n == "boot" {
            drop_term(g, "FA16", &["BOOTWIN", "S1"]);
        }
    }),
    ("a_uart_access_between_the_index_and_the_data", a_uart_access_between_the_index_and_the_data, |n, g| {
        if n == "ioselect" {
            drop_literals(g, "RTCDS", None, &["/LDC2", "LDC1", "LDC0"]);
        }
    }),
    ("a_waited_vdp_read_advances_the_address_once", a_waited_vdp_read_advances_the_address_once, |n, g| {
        // A strobe made from PHI2 alone, as the checklist warns: one pulse on every waited clock.
        if n == "waitstate" {
            let start = ["/PHI2", "Q2", "/RDY", "/K1", "K0", "RWB", "BANK0", "/DC2", "DC1"];
            drop_literals(g, "IORD", Some(&start), &["/K1", "K0"]);
            drop_term(g, "IORD", &["/IORD", "/L"]);
        }
    }),
    ("a_waited_access_in_bank_f9", a_waited_access_in_bank_f9, |n, g| {
        if n == "clockterm" {
            drop_literals(g, "DLE", None, &["RDY"]);
        }
    }),
    ("the_cpu_and_the_bank_latch_agree_about_waits", the_cpu_and_the_bank_latch_agree_about_waits, |n, g| {
        if n == "clockterm" {
            drop_literals(g, "DLE", None, &["RDY"]);
        }
    }),
    ("a_read_of_ff_in_bank_00", a_read_of_ff_in_bank_00, |n, g| {
        if n == "clockterm" {
            drop_literals(g, "DLE", None, &["Q2"]);
        }
    }),
    ("an_io_read_followed_by_an_opcode_fetch_from_ram", an_io_read_followed_by_an_opcode_fetch_from_ram, |n, g| {
        if n == "memory" {
            drop_literals(g, "RAM0OE", None, &["PHI2"]);
        }
    }),
    ("a_flash_read_followed_by_a_ram_read", a_flash_read_followed_by_a_ram_read, |n, g| {
        if n == "memory" {
            drop_terms_with(g, "FLASHOE", "/L");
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
        a_uart_read_takes_three_cycles,
        the_cf_card_extends_an_access,
        reading_the_interrupt_status_register,
        a_uart_read,
        a_cf_read_extended_by_iordy,
        a_uart_fifo_read_followed_by_an_opcode_fetch,
        a_cf_register_write,
        a_flash_write_at_an_io_offset,
        ram_at_an_io_offset_in_another_bank,
        an_internal_cycle_at_an_io_address,
        a_vdp_read_followed_by_an_opcode_fetch,
        a_uart_writes_data_hold,
        the_end_of_an_sram_write,
        the_end_of_a_flash_read_in_the_boot_window,
        a_uart_access_between_the_index_and_the_data,
        a_waited_vdp_read_advances_the_address_once,
        a_waited_access_in_bank_f9,
        the_cpu_and_the_bank_latch_agree_about_waits,
        a_read_of_ff_in_bank_00,
        an_io_read_followed_by_an_opcode_fetch_from_ram,
        a_flash_read_followed_by_a_ram_read,
    );
}

#[test]
fn each_scenario_fails_when_its_gal_equation_is_broken() {
    harness::each_fails_when_broken(&SCENARIOS);
}
