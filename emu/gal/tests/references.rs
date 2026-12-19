//! The bench's reference VCD files in `logic/sim/` (task 4.7): every one is current, and together they cover a
//! read and a write of each I/O-bus device, the flash and the cartridge's I/O.

use pc816_gal::model::waitstate::Class;
use pc816_gal::sim::reference::{dir, references};
use pc816_gal::sim::vcd;
use std::fs;

const REGENERATE: &str = "regenerate them with `cargo run -p pc816-gal --example references`";

#[test]
fn the_committed_references_match_a_fresh_run() {
    let mut wrong = Vec::new();
    let names: Vec<&str> = references().iter().map(|r| r.file).collect();
    for r in references() {
        let want = r.vcd().unwrap_or_else(|e| panic!("{e}"));
        match fs::read_to_string(dir().join(r.file)) {
            Ok(have) if have == want => {}
            Ok(_) => wrong.push(format!("logic/sim/{} differs from a fresh run", r.file)),
            Err(e) => wrong.push(format!("logic/sim/{}: {e}", r.file)),
        }
    }
    for entry in fs::read_dir(dir()).expect("logic/sim/ is missing") {
        let name = entry.unwrap().file_name().into_string().unwrap();
        if name.ends_with(".vcd") && !names.contains(&name.as_str()) {
            wrong.push(format!("logic/sim/{name} isn't a reference run"));
        }
    }
    assert!(wrong.is_empty(), "{}; {REGENERATE}", wrong.join("; "));
}

#[test]
fn the_references_cover_every_io_device_the_flash_and_the_cartridge() {
    let mut want = vec![(Class::IntStatus, true)];
    for c in [Class::Uart, Class::Vdp, Class::Rtc, Class::Cf0, Class::Flash, Class::CartIo] {
        want.extend([(c, true), (c, false)]);
    }
    for (class, rwb) in want {
        let found = references().iter().any(|r| r.accesses.iter().any(|a| a.class() == class && a.rwb == rwb));
        let kind = if rwb { "read" } else { "write" };
        assert!(found, "no reference has a {kind} of {class:?}");
    }
}

#[test]
fn each_reference_reads_back() {
    for r in references() {
        let text = r.vcd().unwrap_or_else(|e| panic!("{e}"));
        let d = vcd::read(&text).unwrap_or_else(|e| panic!("{}: {e}", r.file));
        for name in ["PHI2", "RDY", "IORD", "IOWR", "A16", "IOD0"] {
            assert!(d.names.iter().any(|n| n == name), "{} has no {name}", r.file);
        }
    }
}
