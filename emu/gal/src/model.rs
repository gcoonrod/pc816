//! Reference models of PC816's GALs, written from the specs and the designs, not from the equations
//! (write-gal-equations design D8). Tests compare each with the fuse map that galette built.
//!
//! Levels are electrical: `true` is high. A field whose name ends in `_n` is an active-low signal.

/// The clock-term GAL, from the table in harden-clock-and-bus-timing design D1. The counter steps
/// (Q1, Q2) = 10, 11, 01, 00; the state given is the one FF_B and FF_D sample at the next 32 MHz edge.
pub struct ClockTerm {
    /// FF_B's D input. FF_B's Q is the bank latch's LE.
    pub dle: bool,
    /// FF_D's D input. FF_D's Q is the CPU '245's /OE, so high is off.
    pub doe: bool,
}

pub fn clockterm(q1: bool, q2: bool, rdy: bool, rwb: bool) -> ClockTerm {
    let doe = match (q1, q2) {
        (true, true) => rdy,         // sampled at E2, where PHI2 falls: off, unless this is a wait
        (false, true) => rdy,        // sampled at E3: stays off
        (false, false) => rdy && rwb, // sampled at E0, where PHI2 rises: stays off on reads only
        (true, false) => false,      // sampled at E1: on
    };
    // LE opens one oscillator period after PHI2 falls, only if the PHI2-low phase isn't a wait, and closes at
    // the edge that makes PHI2 rise (define-system-architecture design D3).
    let dle = !q1 && q2 && rdy;
    ClockTerm { dle, doe }
}

/// The region code (write-gal-equations design D2).
pub const REGION_NONE: u8 = 0b00;
pub const REGION_LOW: u8 = 0b01;
pub const REGION_IO_PAGES: u8 = 0b10;
pub const REGION_TOP: u8 = 0b11;

/// The device code (write-gal-equations design D2, the memory-map spec's address table).
pub const DC_NONE: u8 = 0b000;
pub const DC_UART: u8 = 0b001;
pub const DC_VDP: u8 = 0b010;
pub const DC_RTC: u8 = 0b011;
pub const DC_CF0: u8 = 0b100;
pub const DC_CF1: u8 = 0b101;
pub const DC_INT: u8 = 0b110;
pub const DC_CART: u8 = 0b111;

/// Whether a cycle is a data access to the VIAs' range, `$xx:DF00–$xx:DF1F`, in any bank.
pub fn via_range(offset: u16, vda: bool) -> bool {
    vda && (0xDF00..=0xDF1F).contains(&offset)
}

pub struct Address {
    pub cs2b_n: bool,
    pub region: u8,
    pub dc: u8,
}

/// The address GAL. Only A5–A15 of `offset` matter.
pub fn address(offset: u16, vda: bool, vpa: bool) -> Address {
    let offset = offset & 0xFFE0;
    let mem = vda || vpa;
    let via = via_range(offset, vda);
    let region = if !mem || via {
        REGION_NONE
    } else if offset <= 0xDDFF {
        REGION_LOW
    } else if offset <= 0xDFFF {
        REGION_IO_PAGES
    } else {
        REGION_TOP
    };
    let dc = if !vda {
        DC_NONE
    } else {
        match offset {
            0xDE00..=0xDEFF => DC_CART,
            0xDF20..=0xDF3F => DC_UART,
            0xDF40..=0xDF5F => DC_VDP,
            0xDF60..=0xDF7F => DC_RTC,
            0xDF80..=0xDF9F => DC_CF0,
            0xDFA0..=0xDFBF => DC_CF1,
            0xDFC0..=0xDFDF => DC_INT,
            _ => DC_NONE, // the VIA range, $DFE0–$DFFF, and everything outside the I/O pages
        }
    };
    Address { cs2b_n: !via, region, dc }
}

pub struct Memory {
    pub ram0_oe_n: bool,
    pub ram0_we_n: bool,
    pub ram1_oe_n: bool,
    pub ram1_we_n: bool,
    pub flash_ce_n: bool,
    pub flash_oe_n: bool,
    pub romsel_n: bool,
    pub bank0: bool,
    pub bootwin: bool,
}

/// The memory GAL, from the table in write-gal-equations design D2 and the memory-map spec. A memory drives the
/// system data bus only while PHI2 is high, and the flash also while the wait-state GAL's L is low: through its
/// wait (design D11).
pub fn memory(bank: u8, region: u8, rwb: bool, phi2: bool, l: bool) -> Memory {
    let mem = region != REGION_NONE;
    let bank0 = bank == 0x00;
    let ram0 = match bank {
        0x00 => region == REGION_LOW,  // the rest of bank 0 is the I/O pages and the boot window
        0x01..=0x07 => mem,
        _ => false,
    };
    let ram1 = (0x08..=0x0F).contains(&bank) && mem;
    let bootwin = bank0 && region == REGION_TOP;
    // The boot window reads the flash; a write there selects nothing (boot-rom spec).
    let flash = (bank >= 0xF8 && mem) || (bootwin && rwb);
    let romsel = (0xF0..=0xF7).contains(&bank) && mem;
    let write_strobe = !rwb && phi2;
    let read = rwb && phi2;
    Memory {
        ram0_oe_n: !(ram0 && read),
        ram0_we_n: !(ram0 && write_strobe),
        ram1_oe_n: !(ram1 && read),
        ram1_we_n: !(ram1 && write_strobe),
        flash_ce_n: !flash,
        flash_oe_n: !(flash && rwb && (phi2 || !l)),
        romsel_n: !romsel,
        bank0,
        bootwin,
    }
}

pub struct Via {
    pub rs: u8,
    pub rwb: bool,
    pub cs1_via1: bool,
    pub cs1_via2: bool,
}

/// The VIA GAL: VIA 1 at `$DF00–$DF0F`, VIA 2 at `$DF10–$DF1F` (memory-map spec). `a` is A0–A4.
pub fn via(a: u8, rwb: bool) -> Via {
    let a = a & 0x1F;
    Via { rs: a & 0x0F, rwb, cs1_via1: a < 0x10, cs1_via2: a >= 0x10 }
}

/// The boot GAL: image switches 1–3 latched when reset is released, and the flash's A16–A18.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Boot {
    /// The latched block number, switch 1 the least significant bit, ON meaning 1 (boot-rom spec).
    pub block: u8,
}

impl Boot {
    /// The registers power up low, so their inverting outputs are high [MC-16V8C p. 6]: block 7, until the first
    /// release of reset.
    pub fn power_up() -> Boot {
        Boot { block: 7 }
    }

    /// Reset released, with `on` holding a 1 for each image switch that is ON (switch 1 in bit 0).
    pub fn reset_released(&mut self, on: u8) {
        self.block = on & 7;
    }

    /// The flash's A16–A18: the latched block in the boot window, the bank's A16–A18 elsewhere.
    pub fn flash_a16_18(&self, bootwin: bool, bank_a16_18: u8) -> u8 {
        if bootwin { self.block } else { bank_a16_18 & 7 }
    }
}

pub struct IoSelect {
    pub uart_cs_n: bool,
    pub cf_cs0_n: bool,
    pub cf_cs1_n: bool,
    pub rtc_cs_n: bool,
    pub rtc_as: bool,
    pub rtc_ds_n: bool,
    pub rtc_rw_n: bool,
    pub csr_n: bool,
    pub csw_n: bool,
    pub iobuf_oe_n: bool,
}

/// The I/O select GAL, from the table in write-gal-equations design D7 and the RTC strobes of design D5.
pub fn ioselect(ldc: u8, la0: bool, iord_n: bool, iowr_n: bool, hold_n: bool, l: bool) -> IoSelect {
    let hold = !hold_n;
    let dev = |code: u8| hold && ldc == code;
    let rd = !iord_n;
    let wr = !iowr_n;
    IoSelect {
        uart_cs_n: !dev(DC_UART),
        cf_cs0_n: !dev(DC_CF0),
        cf_cs1_n: !dev(DC_CF1),
        rtc_cs_n: !dev(DC_RTC),
        rtc_as: dev(DC_RTC) && !la0 && wr,
        rtc_ds_n: !(dev(DC_RTC) && la0 && rd),
        rtc_rw_n: !(dev(DC_RTC) && la0 && wr),
        csr_n: !(dev(DC_VDP) && rd),
        csw_n: !(dev(DC_VDP) && wr),
        iobuf_oe_n: !(hold && (DC_UART..=DC_INT).contains(&ldc) && !l),
    }
}

/// The interrupt sources in status-register bit order (interrupts spec), and the level at which each requests
/// (write-gal-equations design D4).
pub const SOURCES: [&str; 7] = ["VIA 1", "VIA 2", "UART", "VDP", "RTC", "CF", "slot"];
/// The nets that carry them, as the interrupt GAL's pins name them.
pub const SOURCE_NETS: [&str; 7] = ["VIA1IRQ", "VIA2IRQ", "UARTINT", "VDPINT", "RTCIRQ", "CFINTRQ", "SLOTIRQ"];
pub const ACTIVE_HIGH: [bool; 7] = [false, false, true, false, false, true, false];

/// The idle level of each source's pin: what its pull, or its driver, gives when it isn't requesting.
pub fn idle_levels() -> [bool; 7] {
    ACTIVE_HIGH.map(|h| !h)
}

/// Pin levels for a set of requesting sources (bit n = status bit n).
pub fn levels_requesting(requests: u8) -> [bool; 7] {
    let mut v = [false; 7];
    for (i, lv) in v.iter_mut().enumerate() {
        let req = requests & (1 << i) != 0;
        *lv = if req { ACTIVE_HIGH[i] } else { !ACTIVE_HIGH[i] };
    }
    v
}

pub struct Interrupt {
    /// High while any source requests.
    pub irq: bool,
    /// The byte driven onto the I/O bus, or `None` while the outputs are off.
    pub data: Option<u8>,
}

/// The interrupt GAL. `levels` are the sources' pin levels in status-register order.
pub fn interrupt(levels: [bool; 7], ldc: u8, iord_n: bool, hold_n: bool) -> Interrupt {
    let mut status = 0u8;
    for i in 0..7 {
        if levels[i] == ACTIVE_HIGH[i] {
            status |= 1 << i;
        }
    }
    if status != 0 {
        status |= 0x80;
    }
    let read = !hold_n && ldc == DC_INT && !iord_n;
    Interrupt { irq: status != 0, data: read.then_some(status) }
}

/// The wait-state GAL's behaviour, from the table in write-gal-equations design D6, and the I/O select GAL's
/// selects and strobes that follow it (design D7).
pub mod waitstate {
    use super::*;

    /// An access's class: which wait count and strobes it gets.
    #[derive(Clone, Copy, Debug, PartialEq, Eq)]
    pub enum Class {
        /// RAM, the VIAs, a boot-window write, unmapped space, or no memory cycle: no waits.
        None,
        Flash,
        RomWindow,
        Uart,
        Rtc,
        IntStatus,
        Vdp,
        Cf0,
        Cf1,
        CartIo,
    }

    impl Class {
        /// The wait states D6 gives the class, before any that IORDY or /WAIT add.
        pub fn waits(self) -> u32 {
            match self {
                Class::None => 0,
                Class::Flash | Class::RomWindow => 1,
                Class::Uart | Class::Rtc | Class::IntStatus | Class::CartIo => 2,
                Class::Vdp => 3,
                Class::Cf0 | Class::Cf1 => 4,
            }
        }

        /// Whether a device can add waits: the CF by IORDY, the slot by /WAIT.
        pub fn extendable(self) -> bool {
            matches!(self, Class::RomWindow | Class::Cf0 | Class::Cf1 | Class::CartIo)
        }

        /// A bank-0 I/O access, for which /HOLD is registered (arch D6).
        pub fn is_io(self) -> bool {
            matches!(self, Class::Uart | Class::Rtc | Class::IntStatus | Class::Vdp | Class::Cf0 | Class::Cf1 | Class::CartIo)
        }

        /// An access to a device on the I/O bus, behind the I/O data buffer.
        pub fn is_io_bus(self) -> bool {
            self.is_io() && self != Class::CartIo
        }
    }

    /// The class of a cycle, from the address and memory models.
    pub fn class_of(bank: u8, offset: u16, vda: bool, vpa: bool, rwb: bool) -> Class {
        let a = address(offset, vda, vpa);
        let m = memory(bank, a.region, rwb, true, true);
        if !m.flash_ce_n {
            return Class::Flash;
        }
        if !m.romsel_n {
            return Class::RomWindow;
        }
        if !m.bank0 {
            return Class::None;
        }
        match a.dc {
            DC_UART => Class::Uart,
            DC_RTC => Class::Rtc,
            DC_INT => Class::IntStatus,
            DC_VDP => Class::Vdp,
            DC_CF0 => Class::Cf0,
            DC_CF1 => Class::Cf1,
            DC_CART => Class::CartIo,
            _ => Class::None,
        }
    }

    /// A point in an access: `cycle` counts PHI2 cycles from T1 (0), and `q` is the 32 MHz edge in it:
    /// 0 PHI2 rises, 1 Q2 rises, 2 PHI2 falls, 3 Q2 falls. 4 is the CPU's address change, just after the fall.
    #[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
    pub struct Edge {
        pub cycle: u32,
        pub q: u8,
    }

    impl Edge {
        pub fn rise(cycle: u32) -> Edge {
            Edge { cycle, q: 0 }
        }
        pub fn q2_rise(cycle: u32) -> Edge {
            Edge { cycle, q: 1 }
        }
        pub fn fall(cycle: u32) -> Edge {
            Edge { cycle, q: 2 }
        }

        /// Quarters after T1's rise. The address change shares its fall's quarter.
        pub fn quarters(self) -> u64 {
            u64::from(self.cycle) * 4 + u64::from(self.q.min(3))
        }
    }

    impl std::fmt::Display for Edge {
        fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
            let c = if self.cycle == 0 { "T1".to_string() } else { format!("W{}", self.cycle) };
            match self.q {
                0 => write!(f, "{c}'s rise"),
                1 => write!(f, "{c}'s Q2 rise"),
                2 => write!(f, "{c}'s fall"),
                3 => write!(f, "{c}'s Q2 fall"),
                _ => write!(f, "{c}'s address change"),
            }
        }
    }

    /// What an access does, by the design.
    #[derive(Clone, Debug, PartialEq)]
    pub struct Expect {
        pub class: Class,
        /// Wait states: falls with RDY low.
        pub waits: u32,
        /// Each signal active in the access, with its first and last active edges: active from `start` until
        /// just before `end`. Active means low, except for AS, and for IOLE it means the latch is closed.
        pub active: Vec<(&'static str, Edge, Edge)>,
    }

    /// The access's behaviour. `la0` is A0, which picks the RTC's port; `extra` is the waits that the device
    /// adds with IORDY or /WAIT, and must be 0 for a class that can't add any.
    pub fn expect(class: Class, rwb: bool, la0: bool, extra: u32) -> Expect {
        assert!(extra == 0 || class.extendable(), "{class:?} can't add waits");
        let n = class.waits() + extra; // the final cycle
        let (rise, fall) = (Edge::rise, Edge::fall);
        let mut active = Vec::new();
        // A read strobe ends at the final fall, a write strobe at the final rise.
        let end = if rwb { fall(n) } else { rise(n) };
        let strobe = if rwb { "IORD" } else { "IOWR" };
        match class {
            Class::None => {}
            Class::Flash => {
                if !rwb {
                    // From T1's Q2 rise, once /HOLD has settled (design D6) [decided: owner, 2026-12-18].
                    active.push(("IOWR", Edge::q2_rise(0), rise(n)));
                }
            }
            Class::RomWindow => active.push(("SLOTBUFOE", rise(0), fall(n))),
            Class::Uart | Class::Rtc | Class::IntStatus | Class::Vdp => {
                active.push((strobe, fall(1), end));
                match class {
                    Class::Uart => active.push(("UARTCS", rise(0), rise(n + 1))),
                    Class::Rtc => {
                        active.push(("RTCCS", rise(0), rise(n + 1)));
                        match (la0, rwb) {
                            (false, false) => active.push(("AS", fall(1), end)),
                            (true, true) => active.push(("RTCDS", fall(1), end)),
                            (true, false) => active.push(("RTCRW", fall(1), end)),
                            (false, true) => {} // the index port is write-only
                        }
                    }
                    Class::Vdp => active.push((if rwb { "CSR" } else { "CSW" }, fall(1), end)),
                    _ => {}
                }
            }
            Class::Cf0 | Class::Cf1 => {
                active.push((strobe, rise(1), end));
                active.push((if class == Class::Cf0 { "CFCS0" } else { "CFCS1" }, rise(0), rise(n + 1)));
            }
            Class::CartIo => {
                active.push(("IOSEL", rise(0), end));
                active.push(("SLOTBUFOE", rise(0), fall(n)));
            }
        }
        if class.is_io() {
            active.push(("HOLD", rise(0), rise(n + 1)));
            active.push(("IOLE", rise(0), Edge::q2_rise(n + 1)));
        }
        if class.is_io_bus() {
            // On once L falls at Q2's rise in T1, off when L rises at the final fall.
            active.push(("IOBUFOE", Edge::q2_rise(0), fall(n)));
        }
        active.sort_by_key(|a| a.0);
        Expect { class, waits: n, active }
    }
}
