//! The bench's reference runs (write-gal-equations design D8 and D9): a read and a write of each I/O-bus device,
//! the flash and the cartridge's I/O, each written as a VCD file into `logic/sim/`. The interrupt status register
//! is read-only, so it has a read alone.
//!
//! `cargo run -p pc816-gal --example references` writes the files, and `tests/references.rs` regenerates each
//! and compares it with the committed file.

use super::{Access, Bus, Config, checks, vcd};
use crate::model::levels_requesting;
use std::path::PathBuf;

/// One reference run.
pub struct Reference {
    /// The file's name in `logic/sim/`.
    pub file: &'static str,
    /// What the run shows, for the file's comment.
    pub what: &'static str,
    pub cfg: Config,
    pub accesses: Vec<Access>,
}

/// Where the reference files live: `logic/sim/`.
pub fn dir() -> PathBuf {
    crate::logic_dir().join("sim")
}

fn around(a: &[Access]) -> Vec<Access> {
    let mut v = vec![Access::fetch(0x00, 0x1000)];
    v.extend_from_slice(a);
    v.push(Access::fetch(0x00, 0x1003));
    v
}

fn run(file: &'static str, what: &'static str, a: &[Access]) -> Reference {
    Reference { file, what, cfg: Config::default(), accesses: around(a) }
}

/// Every reference run, in file-name order.
pub fn references() -> Vec<Reference> {
    let index = Access::write(0x00, 0xDF60, 0x0A);
    vec![
        run("cart-io-read.vcd", "A read of the cartridge's I/O, which holds /WAIT low for one more wait.", &[
            Access::read(0x00, 0xDE00).extra(1),
        ]),
        run("cart-io-write.vcd", "A write to the cartridge's I/O.", &[Access::write(0x00, 0xDE00, 0xC3)]),
        run("cf-read.vcd", "A read of the CF card's data register, which holds IORDY low for two more waits.", &[
            Access::read(0x00, 0xDF80).extra(2),
        ]),
        run("cf-write.vcd", "A write to the CF card's sector count register.", &[Access::write(0x00, 0xDF82, 0x01)]),
        run("flash-read.vcd", "A read of the flash at $F9:0000.", &[Access::read(0xF9, 0x0000)]),
        run("flash-write.vcd", "A write to the flash at $F9:0000.", &[Access::write(0xF9, 0x0000, 0x5A)]),
        Reference {
            file: "int-status-read.vcd",
            what: "A read of the interrupt status register while the UART and the VDP request.",
            cfg: Config { irq_levels: levels_requesting(0b0000_1100), ..Config::default() },
            accesses: around(&[Access::read(0x00, 0xDFC0)]),
        },
        run("rtc-read.vcd", "A read of the RTC's register A: the index write, an opcode fetch, then the data read.", &[
            index,
            Access::fetch(0x00, 0x1003),
            Access::read(0x00, 0xDF61),
        ]),
        run("rtc-write.vcd", "A write to the RTC's register A: the index write, an opcode fetch, then the data write.", &[
            index,
            Access::fetch(0x00, 0x1003),
            Access::write(0x00, 0xDF61, 0x26),
        ]),
        run("uart-read.vcd", "A read of the UART's receive buffer.", &[Access::read(0x00, 0xDF20)]),
        run("uart-write.vcd", "A write to the UART's transmit holding register.", &[Access::write(0x00, 0xDF20, 0x55)]),
        run("vdp-read.vcd", "A read of the VDP's data port.", &[Access::read(0x00, 0xDF40)]),
        run("vdp-write.vcd", "A write to the VDP's data port.", &[Access::write(0x00, 0xDF40, 0xA5)]),
    ]
}

impl Reference {
    /// Runs it, checks it, and writes it as a VCD file's text.
    pub fn vcd(&self) -> Result<String, String> {
        let t = Bus::new(&self.cfg).map_err(|e| e.to_string())?.run(&self.accesses).map_err(|e| e.to_string())?;
        let failures = checks::check(&t);
        if let Some(f) = failures.first() {
            return Err(format!("{}: {f}", self.file));
        }
        let list: Vec<String> = self.accesses.iter().map(|a| a.to_string()).collect();
        let comment = format!(
            "PC816 bus reference: {}\nAccesses: {}.\nRegenerate with: cargo run -p pc816-gal --example references",
            self.what,
            list.join("; ")
        );
        Ok(vcd::write(&t, &comment))
    }
}
