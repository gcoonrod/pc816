//! Reads a galette source's pin list, as galette 0.3.0's `parser.rs` does: line 1 names the chip, line 2 is the
//! signature, and then, with `;` comments and blank lines removed, the next two lines each give half the pins,
//! in pin order. A name may start with `/`.

use std::fmt;

#[derive(Clone, Debug, PartialEq)]
pub struct Pin {
    pub number: usize,
    pub name: String,
    /// Declared with a leading `/`.
    pub negated: bool,
}

#[derive(Clone, Debug, PartialEq)]
pub struct Pld {
    pub chip: String,
    pub pins: Vec<Pin>,
}

#[derive(Debug, Clone, PartialEq)]
pub struct PldError(pub String);

impl fmt::Display for PldError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(&self.0)
    }
}

impl std::error::Error for PldError {}

pub fn parse(text: &str) -> Result<Pld, PldError> {
    let mut lines = text.lines();
    let chip = lines.next().ok_or_else(|| PldError("empty source".into()))?.trim().to_string();
    let npins = match chip.as_str() {
        "GAL22V10" => 24,
        "GAL16V8" => 20,
        other => return Err(PldError(format!("unsupported chip {other}"))),
    };
    lines.next().ok_or_else(|| PldError("no signature line".into()))?;
    let mut body = lines
        .map(|l| match l.find(';') {
            Some(i) => &l[..i],
            None => l,
        })
        .map(str::trim)
        .filter(|l| !l.is_empty());
    let mut pins = Vec::new();
    for half in 0..2 {
        let line = body.next().ok_or_else(|| PldError("the pin list is incomplete".into()))?;
        let names: Vec<&str> = line.split_whitespace().collect();
        if names.len() != npins / 2 {
            return Err(PldError(format!(
                "pin line {} has {} names, not {}",
                half + 1,
                names.len(),
                npins / 2
            )));
        }
        for n in names {
            let (negated, name) = match n.strip_prefix('/') {
                Some(rest) => (true, rest),
                None => (false, n),
            };
            pins.push(Pin { number: pins.len() + 1, name: name.to_string(), negated });
        }
    }
    Ok(Pld { chip, pins })
}

pub fn read(path: &std::path::Path) -> Result<Pld, Box<dyn std::error::Error>> {
    let text = std::fs::read_to_string(path)?;
    Ok(parse(&text).map_err(|e| format!("{}: {e}", path.display()))?)
}
