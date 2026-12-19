//! Reads a JEDEC fuse file (JESD3-C), as galette writes it for a 22V10 or a 16V8 (design D8).
//!
//! The file runs from STX to ETX, followed by a four-digit transmission checksum: the 16-bit sum of every byte
//! from STX to ETX inclusive. Between them are fields that each start with a letter and end with `*`:
//! - `QF<n>`: the fuse count, which must be the device's (5,892 for a 22V10, 2,194 for a 16V8);
//! - `F<0|1>`: the value of every fuse not listed in an `L` field;
//! - `L<addr> <bits>`: fuses from `addr` on;
//! - `C<hex>`: the fuse checksum, the 16-bit sum of the fuses packed eight to a byte, fuse 0 in the
//!   least-significant bit;
//! - `G<0|1>`: the security fuse.
//!
//! Other fields (`N` notes, `Q` counts other than `QF`, `J`, `V` and so on) are skipped. A file is rejected if
//! either checksum is missing or wrong, if a fuse falls outside the count, or if the count isn't a device's.

use std::fmt;

#[derive(Debug, Clone, PartialEq)]
pub struct Jedec {
    /// One entry per fuse; `false` is a 0 in the file.
    pub fuses: Vec<bool>,
    /// The security fuse, from the `G` field.
    pub security: bool,
}

#[derive(Debug, Clone, PartialEq)]
pub enum JedecError {
    NoStx,
    NoEtx,
    BadTransmissionChecksum { expected: u16, found: u16 },
    MissingTransmissionChecksum,
    NoFuseCount,
    WrongFuseCount(usize),
    BadField(String),
    FuseOutOfRange(usize),
    MissingFuseChecksum,
    BadFuseChecksum { expected: u16, found: u16 },
    UnsetFuse(usize),
}

impl fmt::Display for JedecError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            JedecError::NoStx => write!(f, "no STX at the start of the file"),
            JedecError::NoEtx => write!(f, "no ETX at the end of the fuse data"),
            JedecError::BadTransmissionChecksum { expected, found } => {
                write!(f, "transmission checksum is {found:04x}, but the file sums to {expected:04x}")
            }
            JedecError::MissingTransmissionChecksum => write!(f, "no transmission checksum after ETX"),
            JedecError::NoFuseCount => write!(f, "no QF field"),
            JedecError::WrongFuseCount(n) => {
                write!(f, "{n} fuses: not a 22V10 (5,892) or a 16V8 (2,194)")
            }
            JedecError::BadField(s) => write!(f, "malformed field: {s}"),
            JedecError::FuseOutOfRange(n) => write!(f, "fuse {n} is beyond the fuse count"),
            JedecError::MissingFuseChecksum => write!(f, "no fuse checksum (C field)"),
            JedecError::BadFuseChecksum { expected, found } => {
                write!(f, "fuse checksum is {found:04x}, but the fuses sum to {expected:04x}")
            }
            JedecError::UnsetFuse(n) => write!(f, "fuse {n} is not set, and there is no F field"),
        }
    }
}

impl std::error::Error for JedecError {}

/// The fuse counts of the devices this crate evaluates.
pub const FUSES_22V10: usize = 5892;
pub const FUSES_16V8: usize = 2194;

/// The JEDEC fuse checksum of `fuses`.
pub fn fuse_checksum(fuses: &[bool]) -> u16 {
    let mut sum: u16 = 0;
    for chunk in fuses.chunks(8) {
        let mut byte = 0u8;
        for (i, &bit) in chunk.iter().enumerate() {
            if bit {
                byte |= 1 << i;
            }
        }
        sum = sum.wrapping_add(byte as u16);
    }
    sum
}

pub fn parse(text: &[u8]) -> Result<Jedec, JedecError> {
    let stx = text.iter().position(|&b| b == 0x02).ok_or(JedecError::NoStx)?;
    let etx = text.iter().rposition(|&b| b == 0x03).ok_or(JedecError::NoEtx)?;
    if etx < stx {
        return Err(JedecError::NoEtx);
    }

    // The transmission checksum: four hex digits after ETX.
    let after: String = String::from_utf8_lossy(&text[etx + 1..]).trim().to_string();
    if after.len() < 4 {
        return Err(JedecError::MissingTransmissionChecksum);
    }
    let found = u16::from_str_radix(&after[..4], 16).map_err(|_| JedecError::MissingTransmissionChecksum)?;
    let expected = text[stx..=etx].iter().fold(0u16, |s, &b| s.wrapping_add(b as u16));
    if found != expected {
        return Err(JedecError::BadTransmissionChecksum { expected, found });
    }

    let body = String::from_utf8_lossy(&text[stx + 1..etx]).to_string();
    // The design specification runs up to the first '*'; every later field ends with '*'.
    let mut fields = body.split('*');
    fields.next();

    let mut count: Option<usize> = None;
    let mut default: Option<bool> = None;
    let mut listed: Vec<(usize, Vec<bool>)> = Vec::new();
    let mut checksum: Option<u16> = None;
    let mut security = false;

    for raw in fields {
        let field: String = raw.trim_start().to_string();
        if field.is_empty() {
            continue;
        }
        let (tag, rest) = field.split_at(1);
        match tag {
            "Q" if rest.starts_with('F') => {
                count = Some(rest[1..].trim().parse().map_err(|_| JedecError::BadField(field.clone()))?);
            }
            "F" => {
                default = Some(match rest.trim() {
                    "0" => false,
                    "1" => true,
                    _ => return Err(JedecError::BadField(field.clone())),
                });
            }
            "G" => {
                security = match rest.trim() {
                    "0" => false,
                    "1" => true,
                    _ => return Err(JedecError::BadField(field.clone())),
                };
            }
            "L" => {
                let rest = rest.trim_start();
                let digits: String = rest.chars().take_while(|c| c.is_ascii_digit()).collect();
                let addr: usize = digits.parse().map_err(|_| JedecError::BadField(field.clone()))?;
                let mut bits = Vec::new();
                for c in rest[digits.len()..].chars() {
                    match c {
                        '0' => bits.push(false),
                        '1' => bits.push(true),
                        c if c.is_whitespace() => {}
                        _ => return Err(JedecError::BadField(field.clone())),
                    }
                }
                listed.push((addr, bits));
            }
            "C" => {
                checksum = Some(
                    u16::from_str_radix(rest.trim(), 16).map_err(|_| JedecError::BadField(field.clone()))?,
                );
            }
            _ => {}
        }
    }

    let count = count.ok_or(JedecError::NoFuseCount)?;
    if count != FUSES_22V10 && count != FUSES_16V8 {
        return Err(JedecError::WrongFuseCount(count));
    }
    let mut fuses: Vec<Option<bool>> = vec![default; count];
    for (addr, bits) in listed {
        for (i, b) in bits.into_iter().enumerate() {
            let n = addr + i;
            if n >= count {
                return Err(JedecError::FuseOutOfRange(n));
            }
            fuses[n] = Some(b);
        }
    }
    let fuses: Vec<bool> = fuses
        .into_iter()
        .enumerate()
        .map(|(n, f)| f.ok_or(JedecError::UnsetFuse(n)))
        .collect::<Result<_, _>>()?;

    let found = checksum.ok_or(JedecError::MissingFuseChecksum)?;
    let expected = fuse_checksum(&fuses);
    if found != expected {
        return Err(JedecError::BadFuseChecksum { expected, found });
    }

    Ok(Jedec { fuses, security })
}

pub fn read(path: &std::path::Path) -> Result<Jedec, Box<dyn std::error::Error>> {
    let text = std::fs::read(path)?;
    Ok(parse(&text).map_err(|e| format!("{}: {e}", path.display()))?)
}
