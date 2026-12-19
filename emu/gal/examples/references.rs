//! Writes the bench's reference VCD files into `logic/sim/` (write-gal-equations design D9):
//! `cargo run -p pc816-gal --example references`. `tests/references.rs` fails until the committed files match.

use pc816_gal::sim::reference::{dir, references};
use std::fs;

fn main() {
    let dir = dir();
    fs::create_dir_all(&dir).expect("logic/sim/ can't be made");
    let names: Vec<&str> = references().iter().map(|r| r.file).collect();
    for entry in fs::read_dir(&dir).expect("logic/sim/ can't be read") {
        let path = entry.expect("logic/sim/ can't be read").path();
        let name = path.file_name().and_then(|n| n.to_str()).unwrap_or("");
        if name.ends_with(".vcd") && !names.contains(&name) {
            fs::remove_file(&path).expect("an old reference can't be removed");
            println!("removed logic/sim/{name}");
        }
    }
    for r in references() {
        let text = r.vcd().unwrap_or_else(|e| panic!("{e}"));
        fs::write(dir.join(r.file), text).expect("a reference can't be written");
        println!("wrote logic/sim/{}", r.file);
    }
}
