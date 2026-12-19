//! The committed GALs (`logic/*.jed`) against their reference models (`pc816_gal::model`), on every input
//! combination, and the spec scenarios that the combinational GALs decide (write-gal-equations tasks 3.1–3.7).
//!
//! Each GAL is evaluated from its fuse map. The decode scenarios chain the GALs by copying one GAL's output
//! levels onto the next one's inputs.

use pc816_gal::device::{Config, Gal, Term};
use pc816_gal::model::{self, Boot, DC_CART, DC_CF0, DC_CF1, DC_INT, DC_NONE, DC_RTC, DC_UART, DC_VDP};
use pc816_gal::{hazard, T};

fn gal(name: &str) -> Gal {
    let mut g = Gal::load_logic(name).unwrap_or_else(|e| panic!("{name}: {e}"));
    assert!(g.warnings.is_empty(), "{name}: {:?}", g.warnings);
    g.power_up();
    g
}

fn set(g: &mut Gal, name: &str, v: bool) {
    g.set_name(name, T::from_bool(v));
}

fn get(g: &Gal, name: &str) -> bool {
    g.get_name(name).to_bool().unwrap_or_else(|| panic!("{name} is unknown"))
}

fn copy(from: &Gal, out: &str, to: &mut Gal, inp: &str) {
    to.set_name(inp, from.get_name(out));
}

/// The output pins of a GAL: every macrocell pin with a name in the source.
fn outputs(g: &Gal) -> Vec<usize> {
    g.olmcs
        .iter()
        .filter(|o| g.names[o.pin] != "NC" && matches!(o.config, Config::Combinational | Config::Registered))
        .map(|o| o.pin)
        .collect()
}

/// The sum terms of an output that can ever be true.
fn live_terms(g: &Gal, name: &str) -> Vec<Term> {
    let pin = g.pin_of(name).unwrap();
    let i = g.olmc_of(pin).unwrap();
    g.olmcs[i].sum.iter().filter(|t| **t != Term::False).cloned().collect()
}

// ---------------------------------------------------------------------------------------------------------
// 3.1 The clock-term GAL

#[test]
fn clockterm_matches_its_model_on_all_16_inputs() {
    let mut g = gal("clockterm");
    for c in 0..16u32 {
        let (q1, q2, rdy, rwb) = (c & 1 != 0, c & 2 != 0, c & 4 != 0, c & 8 != 0);
        set(&mut g, "Q1", q1);
        set(&mut g, "Q2", q2);
        set(&mut g, "RDY", rdy);
        set(&mut g, "RWB", rwb);
        g.settle();
        let m = model::clockterm(q1, q2, rdy, rwb);
        assert_eq!((get(&g, "DLE"), get(&g, "DOE")), (m.dle, m.doe), "Q1 {q1} Q2 {q2} RDY {rdy} RWB {rwb}");
    }
}

// ---------------------------------------------------------------------------------------------------------
// 3.2 The address GAL

fn drive_address(g: &mut Gal, offset: u16, vda: bool, vpa: bool) {
    for n in 5..=15 {
        set(g, &format!("A{n}"), offset & (1 << n) != 0);
    }
    set(g, "VDA", vda);
    set(g, "VPA", vpa);
    g.settle();
}

fn read_address(g: &Gal) -> (bool, u8, u8) {
    let b = |n: &str| u8::from(get(g, n));
    (get(g, "CS2B"), b("R1") << 1 | b("R0"), b("DC2") << 2 | b("DC1") << 1 | b("DC0"))
}

#[test]
fn address_gal_matches_its_model_on_all_8192_inputs() {
    let mut g = gal("address");
    for c in 0..(1u32 << 13) {
        let offset = ((c & 0x7FF) as u16) << 5;
        let (vda, vpa) = (c & 0x800 != 0, c & 0x1000 != 0);
        drive_address(&mut g, offset, vda, vpa);
        let m = model::address(offset, vda, vpa);
        assert_eq!(read_address(&g), (m.cs2b_n, m.region, m.dc), "${offset:04X} VDA {vda} VPA {vpa}");
    }
}

#[test]
fn address_gal_device_codes_page_by_page() {
    let mut g = gal("address");
    // (first address, bytes, device code, CS2B high)
    let table = [
        (0xDF00, 0x10, DC_NONE, false), // VIA 1
        (0xDF10, 0x10, DC_NONE, false), // VIA 2
        (0xDF20, 0x20, DC_UART, true),
        (0xDF40, 0x20, DC_VDP, true),
        (0xDF60, 0x20, DC_RTC, true),
        (0xDF80, 0x20, DC_CF0, true),
        (0xDFA0, 0x20, DC_CF1, true),
        (0xDFC0, 0x20, DC_INT, true),
        (0xDFE0, 0x20, DC_NONE, true), // reserved: selects nothing
        (0xDE00, 0x100, DC_CART, true),
        (0xDD00, 0x100, DC_NONE, true),
        (0xE000, 0x100, DC_NONE, true),
    ];
    for (base, len, dc, not_via) in table {
        for off in (0..len).step_by(0x08) {
            drive_address(&mut g, base + off, true, false);
            let (cs2b, _, got) = read_address(&g);
            assert_eq!((cs2b, got), (not_via, dc), "${:04X}", base + off);
        }
    }
}

#[test]
fn address_gal_vpa_only_fetch_in_the_via_range_is_region_10_without_cs2b() {
    let mut g = gal("address");
    for off in [0xDF00, 0xDF0D, 0xDF1F] {
        drive_address(&mut g, off, false, true);
        assert_eq!(read_address(&g), (true, model::REGION_IO_PAGES, DC_NONE), "${off:04X}");
    }
}

// ---------------------------------------------------------------------------------------------------------
// 3.3 The memory GAL

fn drive_memory(g: &mut Gal, bank: u8, region: u8, rwb: bool, phi2: bool) {
    drive_memory_l(g, bank, region, rwb, phi2, true);
}

fn drive_memory_l(g: &mut Gal, bank: u8, region: u8, rwb: bool, phi2: bool, l: bool) {
    for n in 16..=23 {
        set(g, &format!("A{n}"), bank & (1 << (n - 16)) != 0);
    }
    set(g, "R1", region & 2 != 0);
    set(g, "R0", region & 1 != 0);
    set(g, "RWB", rwb);
    set(g, "PHI2", phi2);
    set(g, "L", l);
    g.settle();
}

fn read_memory(g: &Gal) -> [bool; 9] {
    ["RAM0OE", "RAM0WE", "RAM1OE", "RAM1WE", "FLASHCE", "FLASHOE", "ROMSEL", "BANK0", "BOOTWIN"].map(|n| get(g, n))
}

fn model_memory(bank: u8, region: u8, rwb: bool, phi2: bool, l: bool) -> [bool; 9] {
    let m = model::memory(bank, region, rwb, phi2, l);
    [m.ram0_oe_n, m.ram0_we_n, m.ram1_oe_n, m.ram1_we_n, m.flash_ce_n, m.flash_oe_n, m.romsel_n, m.bank0, m.bootwin]
}

#[test]
fn memory_gal_matches_its_model_on_all_8192_inputs() {
    let mut g = gal("memory");
    for c in 0..(1u32 << 13) {
        let bank = (c & 0xFF) as u8;
        let region = ((c >> 8) & 3) as u8;
        let (rwb, phi2, l) = (c & 0x400 != 0, c & 0x800 != 0, c & 0x1000 != 0);
        drive_memory_l(&mut g, bank, region, rwb, phi2, l);
        assert_eq!(
            read_memory(&g),
            model_memory(bank, region, rwb, phi2, l),
            "bank ${bank:02X} region {region:02b} RWB {rwb} PHI2 {phi2} L {l}"
        );
    }
}

/// Which device a decoded memory cycle selects, read from the memory GAL's outputs during PHI2 high.
#[derive(Clone, Copy, Debug, PartialEq)]
enum Selected {
    Nothing,
    Ram0,
    Ram1,
    Flash,
    RomWindow,
}

fn selected(g: &Gal, rwb: bool) -> Selected {
    let (oe0, we0, oe1, we1) = (!get(g, "RAM0OE"), !get(g, "RAM0WE"), !get(g, "RAM1OE"), !get(g, "RAM1WE"));
    let (ce, rom) = (!get(g, "FLASHCE"), !get(g, "ROMSEL"));
    let picks = [(oe0 || we0, Selected::Ram0), (oe1 || we1, Selected::Ram1), (ce, Selected::Flash), (rom, Selected::RomWindow)];
    let mut on: Vec<Selected> = picks.into_iter().filter(|(b, _)| *b).map(|(_, s)| s).collect();
    assert!(on.len() <= 1, "two devices selected: {on:?}");
    // A read enables the output, a write the write strobe; never both.
    assert!(!(oe0 && we0) && !(oe1 && we1));
    if rwb {
        assert!(!we0 && !we1, "a read strobed a RAM's /WE");
    }
    on.pop().unwrap_or(Selected::Nothing)
}

#[test]
fn memory_gal_every_bank_class() {
    let mut g = gal("memory");
    for bank in 0..=255u8 {
        for rwb in [true, false] {
            drive_memory(&mut g, bank, model::REGION_LOW, rwb, true);
            let want = match bank {
                0x00..=0x07 => Selected::Ram0,
                0x08..=0x0F => Selected::Ram1,
                0xF0..=0xF7 => Selected::RomWindow,
                0xF8..=0xFF => Selected::Flash,
                _ => Selected::Nothing, // "Unmapped banks select nothing"
            };
            assert_eq!(selected(&g, rwb), want, "bank ${bank:02X} RWB {rwb}");
            // Region 00 selects nothing in any bank: no memory cycle, or the VIA range.
            drive_memory(&mut g, bank, model::REGION_NONE, rwb, true);
            assert_eq!(selected(&g, rwb), Selected::Nothing, "bank ${bank:02X} region 00");
        }
    }
}

#[test]
fn memory_gal_boot_window_reads_the_flash_and_writes_select_nothing() {
    let mut g = gal("memory");
    drive_memory(&mut g, 0x00, model::REGION_TOP, true, true);
    assert_eq!(selected(&g, true), Selected::Flash);
    assert!(!get(&g, "FLASHOE") && get(&g, "BOOTWIN") && get(&g, "BANK0"));
    for phi2 in [false, true] {
        drive_memory(&mut g, 0x00, model::REGION_TOP, false, phi2);
        assert_eq!(selected(&g, false), Selected::Nothing, "PHI2 {phi2}");
    }
    // The same offsets in another bank are RAM, not the boot window.
    drive_memory(&mut g, 0x01, model::REGION_TOP, true, true);
    assert_eq!(selected(&g, true), Selected::Ram0);
    assert!(!get(&g, "BOOTWIN"));
}

/// Design D11: no memory drives the system data bus while PHI2 is low, except the flash through its wait (L low).
#[test]
fn memory_gal_outputs_only_while_phi2_is_high_or_the_flash_waits() {
    let mut g = gal("memory");
    for bank in 0..=255u8 {
        for region in 0..4u8 {
            drive_memory_l(&mut g, bank, region, true, false, true);
            assert!(
                get(&g, "RAM0OE") && get(&g, "RAM1OE") && get(&g, "FLASHOE"),
                "bank ${bank:02X} region {region:02b}: an /OE with PHI2 low"
            );
            drive_memory_l(&mut g, bank, region, true, false, false);
            assert!(get(&g, "RAM0OE") && get(&g, "RAM1OE"), "bank ${bank:02X} region {region:02b}: a RAM's /OE in a wait");
            assert_eq!(get(&g, "FLASHOE"), get(&g, "FLASHCE"), "bank ${bank:02X} region {region:02b}: the flash in its wait");
        }
    }
}

#[test]
fn memory_gal_ram_we_only_while_phi2_is_high() {
    let mut g = gal("memory");
    for bank in [0x00, 0x05, 0x0A] {
        drive_memory(&mut g, bank, model::REGION_LOW, false, false);
        assert!(get(&g, "RAM0WE") && get(&g, "RAM1WE"), "bank ${bank:02X}");
    }
}

// ---------------------------------------------------------------------------------------------------------
// 3.4 The VIA GAL

#[test]
fn via_gal_matches_its_model_on_all_64_inputs() {
    let mut g = gal("via");
    for c in 0..64u32 {
        let a = (c & 0x1F) as u8;
        let rwb = c & 0x20 != 0;
        for n in 0..5 {
            set(&mut g, &format!("A{n}"), a & (1 << n) != 0);
        }
        set(&mut g, "RWB", rwb);
        g.settle();
        let m = model::via(a, rwb);
        let rs = (0..4).fold(0u8, |acc, n| acc | u8::from(get(&g, &format!("RS{n}"))) << n);
        assert_eq!(
            (rs, get(&g, "RWBV"), get(&g, "CS1V1"), get(&g, "CS1V2")),
            (m.rs, m.rwb, m.cs1_via1, m.cs1_via2),
            "A0-A4 {a:05b} RWB {rwb}"
        );
    }
}

#[test]
fn via_gal_every_output_is_one_product_term_of_one_input() {
    let g = gal("via");
    for name in ["RS0", "RS1", "RS2", "RS3", "RWBV", "CS1V1", "CS1V2"] {
        let terms = live_terms(&g, name);
        assert_eq!(terms.len(), 1, "{name}: {terms:?}");
        assert!(matches!(&terms[0], Term::And(l) if l.len() == 1), "{name}: {terms:?}");
    }
}

// ---------------------------------------------------------------------------------------------------------
// 3.5 The boot GAL

/// Sets the image switches: bit n of `on` is switch n + 1, and an ON switch pulls its input low.
fn set_switches(g: &mut Gal, on: u8) {
    for n in 0..3 {
        set(g, &format!("SW{}", n + 1), on & (1 << n) == 0);
    }
    g.settle();
}

fn release_reset(g: &mut Gal) {
    set(g, "RSTCLK", false);
    g.settle();
    let bad = g.clock();
    assert!(bad.is_empty(), "setup violation on pins {bad:?}");
}

fn boot_gal() -> Gal {
    let mut g = Gal::load_logic("boot").unwrap();
    assert!(g.warnings.is_empty(), "{:?}", g.warnings);
    set(&mut g, "OE", false); // tied to ground
    set(&mut g, "RSTCLK", false);
    set_switches(&mut g, 0);
    set(&mut g, "BOOTWIN", false);
    for n in 16..=18 {
        set(&mut g, &format!("A{n}"), false);
    }
    g.power_up();
    g
}

fn latched(g: &Gal) -> u8 {
    u8::from(get(g, "S1")) | u8::from(get(g, "S2")) << 1 | u8::from(get(g, "S3")) << 2
}

fn flash_a16_18(g: &mut Gal, bootwin: bool, a: u8) -> u8 {
    set(g, "BOOTWIN", bootwin);
    for n in 0..3 {
        set(g, &format!("A{}", 16 + n), a & (1 << n) != 0);
    }
    g.settle();
    u8::from(get(g, "FA16")) | u8::from(get(g, "FA17")) << 1 | u8::from(get(g, "FA18")) << 2
}

#[test]
fn boot_gal_powers_up_on_block_7() {
    let g = boot_gal();
    assert_eq!(latched(&g), Boot::power_up().block);
}

#[test]
fn boot_gal_spare_macrocells_drive_their_pins() {
    // galette writes unused registered-mode macrocells as registered outputs, which drive whenever OE is low.
    // logic/README.md says to leave pins 12 and 13 unconnected; this keeps that note true.
    let g = boot_gal();
    for pin in [12, 13] {
        assert!(!g.get(pin).is_x(), "pin {pin} is not driven");
    }
}

#[test]
fn boot_gal_matches_its_model_for_every_switch_setting_and_change() {
    let mut g = boot_gal();
    let mut m = Boot::power_up();
    for on in 0..8u8 {
        set_switches(&mut g, on);
        release_reset(&mut g);
        m.reset_released(on);
        assert_eq!(latched(&g), m.block, "switches {on:03b}");
        // Changing the switches while running changes nothing until the next release of reset.
        for later in 0..8u8 {
            set_switches(&mut g, later);
            assert_eq!(latched(&g), m.block, "latched {on:03b}, switches now {later:03b}");
            for bootwin in [false, true] {
                for a in 0..8u8 {
                    assert_eq!(
                        flash_a16_18(&mut g, bootwin, a),
                        m.flash_a16_18(bootwin, a),
                        "block {on} BOOTWIN {bootwin} A16-A18 {a:03b}"
                    );
                }
            }
        }
    }
}

#[test]
fn boot_gal_mux_does_not_glitch_when_bootwin_changes() {
    let mut g = boot_gal();
    set_switches(&mut g, 7);
    release_reset(&mut g);
    let bootwin = g.pin_of("BOOTWIN").unwrap();
    let watch: Vec<usize> = ["FA16", "FA17", "FA18"].iter().map(|n| g.pin_of(n).unwrap()).collect();
    for a in 0..8u8 {
        for from in [false, true] {
            flash_a16_18(&mut g, from, a);
            let r = hazard::event(&mut g, &[(bootwin, T::from_bool(!from))], &[], &watch);
            assert!(r.is_clean(), "A16-A18 {a:03b}, BOOTWIN from {from}: {r:?}");
        }
    }
}

// ---------------------------------------------------------------------------------------------------------
// 3.6 The I/O select GAL

const IOSEL_INPUTS: [&str; 8] = ["LDC2", "LDC1", "LDC0", "LA0", "IORD", "IOWR", "HOLD", "L"];

fn drive_iosel(g: &mut Gal, c: u32) {
    for (i, n) in IOSEL_INPUTS.iter().enumerate() {
        set(g, n, c & (1 << i) != 0);
    }
    g.settle();
}

fn read_iosel(g: &Gal) -> [bool; 10] {
    ["UARTCS", "CFCS0", "CFCS1", "RTCCS", "AS", "RTCDS", "RTCRW", "CSR", "CSW", "IOBUFOE"].map(|n| get(g, n))
}

fn model_iosel(c: u32) -> [bool; 10] {
    let bit = |i: u32| c & (1 << i) != 0;
    let ldc = (c & 7) as u8;
    let ldc = (ldc & 1) << 2 | (ldc & 2) | (ldc & 4) >> 2; // bit 0 is LDC2
    let m = model::ioselect(ldc, bit(3), bit(4), bit(5), bit(6), bit(7));
    [m.uart_cs_n, m.cf_cs0_n, m.cf_cs1_n, m.rtc_cs_n, m.rtc_as, m.rtc_ds_n, m.rtc_rw_n, m.csr_n, m.csw_n, m.iobuf_oe_n]
}

#[test]
fn ioselect_gal_matches_its_model_on_all_256_inputs() {
    let mut g = gal("ioselect");
    for c in 0..256u32 {
        drive_iosel(&mut g, c);
        assert_eq!(read_iosel(&g), model_iosel(c), "inputs {c:08b} ({IOSEL_INPUTS:?}, bit 0 first)");
    }
}

#[test]
fn ioselect_gal_each_strobe_is_one_product_term() {
    let g = gal("ioselect");
    for name in ["AS", "RTCDS", "RTCRW", "CSR", "CSW"] {
        assert_eq!(live_terms(&g, name).len(), 1, "{name}");
    }
}

#[test]
fn ioselect_gal_no_output_glitches_on_any_strobe_hold_or_l_edge() {
    let mut g = gal("ioselect");
    let watch = outputs(&g);
    for c in 0..256u32 {
        for edge in ["IORD", "IOWR", "HOLD", "L"] {
            drive_iosel(&mut g, c);
            let pin = g.pin_of(edge).unwrap();
            let to = !g.get(pin).to_bool().unwrap();
            let r = hazard::event(&mut g, &[(pin, T::from_bool(to))], &[], &watch);
            assert!(r.is_clean(), "{edge} edge from inputs {c:08b}: {r:?}");
        }
    }
}

#[test]
fn ioselect_gal_latched_inputs_changing_without_hold_move_no_output() {
    // While /HOLD is high the I/O latch is transparent, so LDC and LA0 change; every output must stay off.
    let mut g = gal("ioselect");
    let watch = outputs(&g);
    let latched: Vec<usize> = ["LDC2", "LDC1", "LDC0", "LA0"].iter().map(|n| g.pin_of(n).unwrap()).collect();
    for c in 0..256u32 {
        if c & (1 << 6) == 0 {
            continue; // HOLD asserted
        }
        drive_iosel(&mut g, c);
        let before = g.levels();
        let flips: Vec<(usize, T)> = latched.iter().map(|&p| (p, !g.get(p))).collect();
        let r = hazard::event(&mut g, &flips, &[], &watch);
        assert!(r.is_clean(), "inputs {c:08b}: {r:?}");
        for &p in &watch {
            assert_eq!(g.get(p), before[p], "pin {p} moved with /HOLD high, inputs {c:08b}");
        }
    }
}

// ---------------------------------------------------------------------------------------------------------
// 3.7 The interrupt GAL

const SOURCE_PINS: [&str; 7] = ["VIA1IRQ", "VIA2IRQ", "UARTINT", "VDPINT", "RTCIRQ", "CFINTRQ", "SLOTIRQ"];

fn drive_sources(g: &mut Gal, levels: [bool; 7]) {
    for (n, lv) in SOURCE_PINS.iter().zip(levels) {
        set(g, n, lv);
    }
}

fn drive_bus(g: &mut Gal, ldc: u8, iord_n: bool, hold_n: bool) {
    set(g, "LDC2", ldc & 4 != 0);
    set(g, "LDC1", ldc & 2 != 0);
    set(g, "LDC0", ldc & 1 != 0);
    set(g, "IORD", iord_n);
    set(g, "HOLD", hold_n);
    g.settle();
}

/// The byte on D0–D7, or `None` if no output drives. Panics on a partly driven bus.
fn status_bus(g: &Gal) -> Option<u8> {
    let bits: Vec<T> = (0..8).map(|n| g.get_name(&format!("D{n}"))).collect();
    if bits.iter().all(|b| b.is_x()) {
        return None;
    }
    Some(bits.iter().enumerate().fold(0u8, |acc, (n, b)| {
        acc | u8::from(b.to_bool().unwrap_or_else(|| panic!("D{n} undriven while others drive"))) << n
    }))
}

/// A held read of `$00:DFC0`, as the wait-state and I/O latch present it.
fn read_status(g: &mut Gal) -> Option<u8> {
    drive_bus(g, DC_INT, false, false);
    status_bus(g)
}

#[test]
fn interrupt_gal_matches_its_model_on_all_4096_inputs() {
    let mut g = gal("interrupt");
    for c in 0..(1u32 << 12) {
        let levels: [bool; 7] = std::array::from_fn(|i| c & (1 << i) != 0);
        let ldc = ((c >> 7) & 7) as u8;
        let (iord_n, hold_n) = (c & (1 << 10) != 0, c & (1 << 11) != 0);
        drive_sources(&mut g, levels);
        drive_bus(&mut g, ldc, iord_n, hold_n);
        let m = model::interrupt(levels, ldc, iord_n, hold_n);
        assert_eq!((get(&g, "IRQ"), status_bus(&g)), (m.irq, m.data), "inputs {c:012b}");
    }
}

#[test]
fn interrupt_gal_irq_does_not_glitch_when_sources_change() {
    let mut g = gal("interrupt");
    drive_bus(&mut g, DC_NONE, true, true);
    let irq = g.pin_of("IRQ").unwrap();
    for c in 0..128u32 {
        for s in 0..7 {
            drive_sources(&mut g, std::array::from_fn(|i| c & (1 << i) != 0));
            g.settle();
            let pin = g.pin_of(SOURCE_PINS[s]).unwrap();
            let to = !g.get(pin);
            let r = hazard::event(&mut g, &[(pin, to)], &[], &[irq]);
            assert!(r.is_clean(), "{} edge from sources {c:07b}: {r:?}", SOURCE_PINS[s]);
        }
    }
}

// interrupts spec: "Seven sources share IRQB". IRQB is the IRQ output through one CD74HCT14 inverter.

#[test]
fn interrupts_the_uarts_active_high_request() {
    let mut g = gal("interrupt");
    drive_bus(&mut g, DC_NONE, true, true);
    drive_sources(&mut g, model::idle_levels());
    g.settle();
    assert!(!get(&g, "IRQ"), "IRQB high with no request");
    set(&mut g, "UARTINT", true);
    g.settle();
    assert!(get(&g, "IRQ"), "IRQB low");
}

#[test]
fn interrupts_clearing_the_last_request() {
    let mut g = gal("interrupt");
    drive_bus(&mut g, DC_NONE, true, true);
    for s in 0..7 {
        drive_sources(&mut g, model::levels_requesting(1 << s));
        g.settle();
        assert!(get(&g, "IRQ"), "{} requesting", model::SOURCES[s]);
        drive_sources(&mut g, model::idle_levels());
        g.settle();
        assert!(!get(&g, "IRQ"), "{} cleared, IRQB high", model::SOURCES[s]);
    }
}

#[test]
fn interrupts_an_empty_cf_socket() {
    // The 10 kΩ pull-down holds INTRQ low when no card drives it.
    let mut g = gal("interrupt");
    drive_sources(&mut g, model::idle_levels());
    set(&mut g, "CFINTRQ", false);
    assert!(!get_settled(&mut g, "IRQ"));
    assert_eq!(read_status(&mut g), Some(0x00));
}

#[test]
fn interrupts_an_empty_slot() {
    // The 4.7 kΩ pull-up holds /IRQ high when no cartridge drives it.
    let mut g = gal("interrupt");
    drive_sources(&mut g, model::idle_levels());
    set(&mut g, "SLOTIRQ", true);
    assert!(!get_settled(&mut g, "IRQ"));
    assert_eq!(read_status(&mut g), Some(0x00));
}

fn get_settled(g: &mut Gal, name: &str) -> bool {
    g.settle();
    get(g, name)
}

#[test]
fn interrupts_the_vdps_frame_interrupt_found_without_touching_the_vdp() {
    // The status read is the interrupt GAL's alone: the I/O select GAL gives the VDP no strobe for code 110.
    let mut g = gal("interrupt");
    drive_sources(&mut g, model::idle_levels());
    set(&mut g, "VDPINT", false);
    assert_eq!(read_status(&mut g), Some(0x88));
    let mut s = gal("ioselect");
    for (n, v) in [("LDC2", true), ("LDC1", true), ("LDC0", false), ("LA0", false), ("IORD", false), ("IOWR", true), ("HOLD", false), ("L", false)] {
        set(&mut s, n, v);
    }
    s.settle();
    assert!(get(&s, "CSR") && get(&s, "CSW"), "the VDP saw the status read");
}

#[test]
fn interrupts_nothing_pending() {
    let mut g = gal("interrupt");
    drive_sources(&mut g, model::idle_levels());
    assert_eq!(read_status(&mut g), Some(0x00));
}

#[test]
fn interrupts_several_sources_at_once() {
    let mut g = gal("interrupt");
    drive_sources(&mut g, model::levels_requesting(0b0001_0010)); // VIA 2 and the RTC
    assert_eq!(read_status(&mut g), Some(0x92));
}

#[test]
fn interrupt_gal_drives_the_bus_only_on_a_held_status_read() {
    let mut g = gal("interrupt");
    drive_sources(&mut g, model::levels_requesting(0x7F));
    for ldc in 0..8u8 {
        for iord_n in [false, true] {
            for hold_n in [false, true] {
                drive_bus(&mut g, ldc, iord_n, hold_n);
                let want = (ldc == DC_INT && !iord_n && !hold_n).then_some(0xFF);
                assert_eq!(status_bus(&g), want, "LDC {ldc:03b} /IORD {iord_n} /HOLD {hold_n}");
            }
        }
    }
}

// ---------------------------------------------------------------------------------------------------------
// Spec scenarios decided by the decode GALs together: address → memory → boot, VIA, and I/O select.

struct Decode {
    address: Gal,
    memory: Gal,
    via: Gal,
    boot: Gal,
    iosel: Gal,
}

#[derive(Debug)]
struct Decoded {
    cs2b_n: bool,
    region: u8,
    dc: u8,
    sel: Selected,
    bank0: bool,
    flash_a16_18: u8,
    via: (u8, bool, bool),
}

impl Decode {
    fn new() -> Decode {
        Decode { address: gal("address"), memory: gal("memory"), via: gal("via"), boot: boot_gal(), iosel: gal("ioselect") }
    }

    fn reset_with_switches(&mut self, on: u8) {
        set_switches(&mut self.boot, on);
        release_reset(&mut self.boot);
    }

    /// A cycle's decode during PHI2 high, with the bank latched.
    fn cycle(&mut self, bank: u8, offset: u16, vda: bool, vpa: bool, rwb: bool) -> Decoded {
        drive_address(&mut self.address, offset, vda, vpa);
        let (cs2b_n, region, dc) = read_address(&self.address);
        for n in 16..=23 {
            set(&mut self.memory, &format!("A{n}"), bank & (1 << (n - 16)) != 0);
        }
        copy(&self.address, "R1", &mut self.memory, "R1");
        copy(&self.address, "R0", &mut self.memory, "R0");
        set(&mut self.memory, "RWB", rwb);
        set(&mut self.memory, "PHI2", true);
        self.memory.settle();
        let sel = selected(&self.memory, rwb);
        copy(&self.memory, "BOOTWIN", &mut self.boot, "BOOTWIN");
        let fa = flash_a16_18(&mut self.boot, get(&self.memory, "BOOTWIN"), bank & 7);
        for n in 0..5 {
            set(&mut self.via, &format!("A{n}"), offset & (1 << n) != 0);
        }
        set(&mut self.via, "RWB", rwb);
        self.via.settle();
        let rs = (0..4).fold(0u8, |acc, n| acc | u8::from(get(&self.via, &format!("RS{n}"))) << n);
        Decoded {
            cs2b_n,
            region,
            dc,
            sel,
            bank0: get(&self.memory, "BANK0"),
            flash_a16_18: fa,
            via: (rs, get(&self.via, "CS1V1"), get(&self.via, "CS1V2")),
        }
    }

    /// The I/O select GAL during an access's strobe, with the I/O latch holding the address GAL's code and A0
    /// and /HOLD low, as the wait-state GAL makes them for a bank-0 I/O access (task 4 tests that part).
    fn strobe(&mut self, offset: u16, rwb: bool) -> [bool; 10] {
        let (_, _, dc) = read_address(&self.address);
        set(&mut self.iosel, "LDC2", dc & 4 != 0);
        set(&mut self.iosel, "LDC1", dc & 2 != 0);
        set(&mut self.iosel, "LDC0", dc & 1 != 0);
        set(&mut self.iosel, "LA0", offset & 1 != 0);
        set(&mut self.iosel, "IORD", !rwb);
        set(&mut self.iosel, "IOWR", rwb);
        set(&mut self.iosel, "HOLD", false);
        set(&mut self.iosel, "L", false);
        self.iosel.settle();
        read_iosel(&self.iosel)
    }
}

/// Whether a decoded cycle is a bank-0 I/O access, the condition for the wait-state GAL's /HOLD.
fn io_access(d: &Decoded) -> bool {
    d.bank0 && d.dc != DC_NONE
}

#[test]
fn memory_map_a_ram_banks_via_range() {
    let mut b = Decode::new();
    let d = b.cycle(0x05, 0xDF0D, true, false, true);
    assert!(!d.cs2b_n, "VIAs not selected");
    assert_eq!(d.via, (0x0D, true, false), "VIA 1's register $D");
    assert_eq!(d.sel, Selected::Nothing, "a RAM drove the bus");
}

#[test]
fn memory_map_every_ram_bank_holds_its_own_data() {
    // Each bank $01–$0F reaches exactly one RAM at offset $1234.
    let mut b = Decode::new();
    for bank in 0x01..=0x0F {
        let d = b.cycle(bank, 0x1234, true, false, false);
        assert_eq!(d.sel, if bank < 8 { Selected::Ram0 } else { Selected::Ram1 }, "bank ${bank:02X}");
    }
}

#[test]
fn memory_map_the_top_of_bank_0_ram() {
    let mut b = Decode::new();
    for rwb in [false, true] {
        assert_eq!(b.cycle(0x00, 0xDDFF, true, false, rwb).sel, Selected::Ram0, "RWB {rwb}");
    }
}

#[test]
fn memory_map_the_io_pages_dont_reach_ram() {
    let mut b = Decode::new();
    let d = b.cycle(0x00, 0xDF80, true, false, false);
    assert_eq!(d.sel, Selected::Nothing);
    assert_eq!(d.dc, DC_CF0);
}

#[test]
fn memory_map_the_reset_vector_comes_from_the_selected_block() {
    let mut b = Decode::new();
    b.reset_with_switches(3);
    for off in [0xFFFC, 0xFFFD] {
        let d = b.cycle(0x00, off, true, false, true);
        assert_eq!(d.sel, Selected::Flash, "${off:04X}");
        assert_eq!(d.flash_a16_18, 3, "the flash's A16-A18 at ${off:04X}");
    }
    // The same bytes at $FB:FFFC–$FB:FFFD.
    let d = b.cycle(0xFB, 0xFFFC, true, false, true);
    assert_eq!((d.sel, d.flash_a16_18), (Selected::Flash, 3));
}

#[test]
fn memory_map_writes_to_the_boot_window_dont_reach_the_flash() {
    let mut b = Decode::new();
    for off in (0xE000..=0xFFFF).step_by(0x20) {
        assert_eq!(b.cycle(0x00, off, true, false, false).sel, Selected::Nothing, "${off:04X}");
    }
}

#[test]
fn memory_map_a_linear_flash_read() {
    let mut b = Decode::new();
    let d = b.cycle(0xFA, 0x1234, true, false, true);
    assert_eq!((d.sel, d.flash_a16_18), (Selected::Flash, 2), "flash offset $21234");
}

#[test]
fn memory_map_the_window_repeats_in_every_bank() {
    let mut b = Decode::new();
    for bank in [0xF3, 0xF0] {
        assert_eq!(b.cycle(bank, 0x8000, true, false, true).sel, Selected::RomWindow, "bank ${bank:02X}");
    }
}

#[test]
fn memory_map_a_cartridge_register_access() {
    let mut b = Decode::new();
    let d = b.cycle(0x00, 0xDE10, true, false, false);
    assert_eq!((d.dc, d.sel, d.cs2b_n), (DC_CART, Selected::Nothing, true));
    assert!(io_access(&d));
    // No I/O-bus device sees it.
    assert_eq!(b.strobe(0xDE10, false), [true, true, true, true, false, true, true, true, true, true]);
}

#[test]
fn memory_map_the_vias_repeat_in_every_bank() {
    let mut b = Decode::new();
    for bank in [0x00, 0x0C] {
        let d = b.cycle(bank, 0xDF1D, true, false, true);
        assert!(!d.cs2b_n, "bank ${bank:02X}");
        assert_eq!(d.via, (0x0D, false, true), "VIA 2's register $D in bank ${bank:02X}");
        assert_eq!(d.sel, Selected::Nothing, "bank ${bank:02X}");
    }
}

#[test]
fn memory_map_the_rest_of_the_io_page_doesnt_repeat() {
    let mut b = Decode::new();
    let d = b.cycle(0x01, 0xDF20, true, false, true);
    assert_eq!(d.sel, Selected::Ram0);
    assert!(d.cs2b_n && !io_access(&d), "an I/O device would see it");
}

#[test]
fn memory_map_no_repeat_of_ram_above_bank_0f() {
    let mut b = Decode::new();
    assert_eq!(b.cycle(0x10, 0x0000, true, false, false).sel, Selected::Nothing);
}

#[test]
fn memory_map_the_vdps_control_port() {
    let mut b = Decode::new();
    let d = b.cycle(0x00, 0xDF41, true, false, false);
    assert!(io_access(&d) && d.dc == DC_VDP);
    let s = b.strobe(0xDF41, false);
    assert!(!s[8] && s[7], "~CSW low, ~CSR high");
    // MODE is the I/O latch's A0, which is high.
}

#[test]
fn memory_map_the_cf_cards_alternate_status() {
    let mut b = Decode::new();
    let d = b.cycle(0x00, 0xDFA6, true, false, true);
    assert!(io_access(&d) && d.dc == DC_CF1);
    let s = b.strobe(0xDFA6, true);
    assert_eq!((s[1], s[2]), (true, false), "-CS0 high, -CS1 low");
    // A2–A0 = 110 reach the card from the I/O latch.
}

#[test]
fn memory_map_a_repeat_of_the_uart() {
    let mut b = Decode::new();
    let d = b.cycle(0x00, 0xDF28, true, false, true);
    assert!(io_access(&d) && d.dc == DC_UART);
    assert!(!b.strobe(0xDF28, true)[0], "/UART_CS");
}

#[test]
fn memory_map_the_reserved_block() {
    let mut b = Decode::new();
    let d = b.cycle(0x00, 0xDFE0, true, false, false);
    assert_eq!((d.dc, d.sel, d.cs2b_n, io_access(&d)), (DC_NONE, Selected::Nothing, true, false));
}

#[test]
fn system_bus_an_internal_cycle_at_an_io_address() {
    let mut b = Decode::new();
    for off in [0xDF00, 0xDF20, 0xDE10, 0xDFC0] {
        let d = b.cycle(0x00, off, false, false, true);
        assert_eq!((d.cs2b_n, d.region, d.dc, d.sel), (true, model::REGION_NONE, DC_NONE, Selected::Nothing), "${off:04X}");
    }
}

#[test]
fn system_bus_a_flash_write_at_an_io_offset() {
    let mut b = Decode::new();
    let d = b.cycle(0xF9, 0xDF20, true, false, false);
    assert_eq!(d.sel, Selected::Flash);
    assert!(!io_access(&d), "an I/O-bus device would be selected");
}

#[test]
fn system_bus_ram_at_an_io_offset_in_another_bank() {
    let mut b = Decode::new();
    let d = b.cycle(0x05, 0xDF60, true, false, true);
    assert_eq!(d.sel, Selected::Ram0);
    assert!(!io_access(&d), "an I/O-bus device would be selected");
}

#[test]
fn system_bus_a_uart_access_between_the_index_and_the_data() {
    // The RTC sees nothing of a UART access: no AS, DS, R/W or CS, for reads or writes at either A0.
    let mut b = Decode::new();
    for off in [0xDF20, 0xDF21] {
        b.cycle(0x00, off, true, false, true);
        for rwb in [true, false] {
            let s = b.strobe(off, rwb);
            assert_eq!((s[3], s[4], s[5], s[6]), (true, false, true, true), "${off:04X} RWB {rwb}");
        }
    }
}

#[test]
fn boot_rom_selecting_block_6() {
    let mut b = Decode::new();
    b.reset_with_switches(0b110);
    let d = b.cycle(0x00, 0xFFFC, true, false, true);
    assert_eq!((d.sel, d.flash_a16_18), (Selected::Flash, 6));
}

#[test]
fn boot_rom_flipping_a_switch_while_running() {
    let mut b = Decode::new();
    b.reset_with_switches(0b110);
    set_switches(&mut b.boot, 0b001);
    assert_eq!(b.cycle(0x00, 0xFFFC, true, false, true).flash_a16_18, 6);
    b.reset_with_switches(0b001);
    assert_eq!(b.cycle(0x00, 0xFFFC, true, false, true).flash_a16_18, 1);
}

#[test]
fn boot_rom_with_all_switches_off_block_0_boots() {
    let mut b = Decode::new();
    b.reset_with_switches(0);
    assert_eq!(b.cycle(0x00, 0xFFFC, true, false, true).flash_a16_18, 0);
}
