//! Checks the pin tables in `logic/README.md` against the galette sources' pin lists (the `programmable-logic`
//! spec's pinout requirement; design D9).
//!
//! Each GAL's section in the README has a heading that ends with its source's file name in backquotes, such as
//! ``### Address GAL: `address.pld` ``, and a table whose first two columns are **Pin** and **Signal**:
//!
//! ```text
//! | Pin | Signal | Dir | Connects to | Notes |
//! |---|---|---|---|---|
//! | 1 | PHI2 | clk | '244 #1 | ... |
//! ```
//!
//! The table must list every pin of the part once, in any order, with the name the source gives it (including a
//! leading `/`). `Dir` must be one of `in`, `out`, `io`, `clk`, `oe`, `power` or `nc`.

use crate::pld::Pld;
use std::collections::BTreeMap;

#[derive(Clone, Debug, PartialEq)]
pub struct Row {
    pub pin: usize,
    pub signal: String,
    pub dir: String,
    pub connects: String,
}

const DIRS: [&str; 7] = ["in", "out", "io", "clk", "oe", "power", "nc"];

/// The pin tables in a README, keyed by the source file named in each section's heading.
pub fn tables(readme: &str) -> BTreeMap<String, Vec<Row>> {
    let mut out: BTreeMap<String, Vec<Row>> = BTreeMap::new();
    let mut current: Option<String> = None;
    for line in readme.lines() {
        let t = line.trim();
        if t.starts_with('#') {
            // The last backquoted word ending in .pld names the section's source.
            current = t
                .split('`')
                .skip(1)
                .step_by(2)
                .filter(|w| w.ends_with(".pld"))
                .last()
                .map(str::to_string);
            if let Some(c) = &current {
                out.entry(c.clone()).or_default();
            }
            continue;
        }
        let Some(file) = &current else { continue };
        if !t.starts_with('|') {
            continue;
        }
        let cells: Vec<String> = t.trim_matches('|').split('|').map(|c| c.trim().to_string()).collect();
        if cells.len() < 3 {
            continue;
        }
        let Ok(pin) = cells[0].parse::<usize>() else { continue }; // header and rule rows
        out.get_mut(file).unwrap().push(Row {
            pin,
            signal: cells[1].trim_matches('`').to_string(),
            dir: cells[2].to_string(),
            connects: cells.get(3).cloned().unwrap_or_default(),
        });
    }
    out
}

/// Compares one source's pin list with its table. Every message names the GAL and the pin.
pub fn check(file: &str, pld: &Pld, rows: Option<&Vec<Row>>) -> Vec<String> {
    let mut errs = Vec::new();
    let Some(rows) = rows else {
        return vec![format!("{file}: no section in logic/README.md")];
    };
    if rows.is_empty() {
        return vec![format!("{file}: its section in logic/README.md has no pin table")];
    }
    for p in &pld.pins {
        let want = if p.negated { format!("/{}", p.name) } else { p.name.clone() };
        let found: Vec<&Row> = rows.iter().filter(|r| r.pin == p.number).collect();
        match found.as_slice() {
            [] => errs.push(format!("{file}: pin {} ({want}) is missing from the table", p.number)),
            [r] => {
                if r.signal != want {
                    errs.push(format!(
                        "{file}: pin {}: the source names it {want}, the table {}",
                        p.number, r.signal
                    ));
                }
                if !DIRS.contains(&r.dir.as_str()) {
                    errs.push(format!("{file}: pin {}: Dir '{}' is not one of {:?}", p.number, r.dir, DIRS));
                }
                let power = want == "VCC" || want == "GND";
                if power != (r.dir == "power") {
                    errs.push(format!("{file}: pin {}: Dir '{}' doesn't match {want}", p.number, r.dir));
                }
                if (want == "NC") != (r.dir == "nc") {
                    errs.push(format!("{file}: pin {}: Dir '{}' doesn't match {want}", p.number, r.dir));
                }
            }
            _ => errs.push(format!("{file}: pin {} is listed more than once", p.number)),
        }
    }
    for r in rows {
        if r.pin == 0 || r.pin > pld.pins.len() {
            errs.push(format!("{file}: pin {} is not a pin of a {}", r.pin, pld.chip));
        }
    }
    errs
}

/// Checks every `logic/*.pld` against `logic/README.md`.
pub fn check_logic() -> Vec<String> {
    let dir = crate::logic_dir();
    let readme = match std::fs::read_to_string(dir.join("README.md")) {
        Ok(s) => s,
        Err(e) => return vec![format!("logic/README.md: {e}")],
    };
    let t = tables(&readme);
    let mut errs = Vec::new();
    let mut files: Vec<_> = std::fs::read_dir(&dir)
        .map(|d| d.filter_map(|e| e.ok()).map(|e| e.path()).collect())
        .unwrap_or_default();
    files.sort();
    for path in files {
        if path.extension().and_then(|e| e.to_str()) != Some("pld") {
            continue;
        }
        let file = path.file_name().unwrap().to_string_lossy().to_string();
        match crate::pld::read(&path) {
            Ok(p) => errs.extend(check(&file, &p, t.get(&file))),
            Err(e) => errs.push(e.to_string()),
        }
    }
    errs
}
