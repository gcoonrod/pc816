//! Value-change dump files of a run, for a waveform viewer such as GTKWave, and a reader for them.
//!
//! Each step is one 32 MHz edge, 31.25 ns, so a PHI2 cycle is four steps. The signals carry the nets' names, as
//! `logic/README.md` gives them: a net's name without its slash, so `IORD` is /IORD, low when active. The
//! address, bank and latch buses are vectors, most significant bit first. A level the simulation doesn't know,
//! such as a floating I/O bus, is `x`.

use super::{QUARTER_PS, Trace};
use crate::T;
use std::collections::BTreeMap;

/// The vectors: a prefix and its bits, most significant first.
const VECTORS: [(&str, u32, u32); 11] = [
    ("A", 15, 0),
    ("BB", 7, 0),
    ("A", 23, 16),
    ("K", 1, 0),
    ("DC", 2, 0),
    ("FA", 18, 16),
    ("S", 3, 1),
    ("RS", 3, 0),
    ("LDC", 2, 0),
    ("LA", 3, 0),
    ("IOD", 7, 0),
];

fn vector_of(name: &str) -> Option<usize> {
    VECTORS.iter().position(|&(p, msb, lsb)| {
        name.strip_prefix(p).and_then(|n| n.parse::<u32>().ok()).is_some_and(|n| n >= lsb && n <= msb)
            && !(p == "A" && name.starts_with("AS"))
    })
}

fn id(mut k: usize) -> String {
    let mut s = String::new();
    loop {
        s.push((b'!' + (k % 94) as u8) as char);
        k /= 94;
        if k == 0 {
            return s;
        }
        k -= 1;
    }
}

fn level(v: T) -> char {
    match v {
        T::L => '0',
        T::H => '1',
        T::X => 'x',
    }
}

/// A variable in the file: its name, and the nets it carries, most significant first.
struct Var {
    name: String,
    nets: Vec<usize>,
}

fn vars(trace: &Trace) -> Vec<Var> {
    let mut out = Vec::new();
    let mut done = vec![false; VECTORS.len()];
    for (i, n) in trace.names.iter().enumerate() {
        match vector_of(n) {
            Some(v) if !done[v] => {
                done[v] = true;
                let (p, msb, lsb) = VECTORS[v];
                let nets = (lsb..=msb).rev().map(|b| trace.net(&format!("{p}{b}"))).collect();
                out.push(Var { name: format!("{p}[{msb}:{lsb}]"), nets });
            }
            Some(_) => {}
            None => out.push(Var { name: n.clone(), nets: vec![i] }),
        }
    }
    out
}

/// The time of a snapshot: its edge, or for the CPU's address change, half a quarter after the PHI2 fall, inside
/// the 10–30 ns the CPU allows [WDC-816 p. 27].
pub fn time(edge: u64, sub: u8) -> u64 {
    edge * QUARTER_PS + u64::from(sub) * QUARTER_PS / 2
}

/// Writes the trace as a VCD file. The output depends only on the trace, so committed files can be compared.
pub fn write(trace: &Trace, comment: &str) -> String {
    let vars = vars(trace);
    let mut s = String::new();
    s.push_str("$comment\n");
    for line in comment.lines() {
        s.push_str(&format!("  {line}\n"));
    }
    s.push_str("  Written by emu/gal's bus simulation (write-gal-equations design D8). One step is one 32 MHz edge, 31.25 ns;\n  the CPU's address change is drawn 15.625 ns after the PHI2 fall that ends a cycle.\n");
    s.push_str("$end\n$timescale 1ps $end\n$scope module pc816 $end\n");
    for (k, v) in vars.iter().enumerate() {
        s.push_str(&format!("$var wire {} {} {} $end\n", v.nets.len(), id(k), v.name));
    }
    s.push_str("$upscope $end\n$enddefinitions $end\n");
    let first = trace.snaps.first().map_or(0, |x| x.edge);
    let mut last: Option<&Vec<T>> = None;
    for snap in &trace.snaps {
        let mut lines = String::new();
        for (k, v) in vars.iter().enumerate() {
            if last.is_some_and(|l| v.nets.iter().all(|&n| l[n] == snap.values[n])) {
                continue;
            }
            if v.nets.len() == 1 {
                lines.push_str(&format!("{}{}\n", level(snap.values[v.nets[0]]), id(k)));
            } else {
                let bits: String = v.nets.iter().map(|&n| level(snap.values[n])).collect();
                lines.push_str(&format!("b{bits} {}\n", id(k)));
            }
        }
        if last.is_none() || !lines.is_empty() {
            s.push_str(&format!("#{}\n", time(snap.edge - first, snap.sub)));
            if last.is_none() {
                s.push_str("$dumpvars\n");
                s.push_str(&lines);
                s.push_str("$end\n");
            } else {
                s.push_str(&lines);
            }
        }
        last = Some(&snap.values);
    }
    if let Some(snap) = trace.snaps.last() {
        s.push_str(&format!("#{}\n", (snap.edge - first + 1) * QUARTER_PS));
    }
    s
}

/// A VCD file read back: every one-bit signal's level at each time, a vector's bits named as the nets.
#[derive(Debug, PartialEq)]
pub struct Dump {
    pub names: Vec<String>,
    /// The times at which anything changed, in picoseconds, and every signal's level from then on.
    pub times: Vec<u64>,
    pub values: Vec<Vec<T>>,
}

impl Dump {
    /// The level of `name` at time `t`.
    pub fn at(&self, name: &str, t: u64) -> Option<T> {
        let i = self.names.iter().position(|n| n == name)?;
        let k = self.times.partition_point(|&x| x <= t).checked_sub(1)?;
        Some(self.values[k][i])
    }
}

/// Reads a VCD file this module wrote, or any with only wires and binary vectors.
pub fn read(text: &str) -> Result<Dump, String> {
    let mut names = Vec::new();
    let mut by_id: BTreeMap<String, Vec<usize>> = BTreeMap::new();
    let mut tokens = text.split_whitespace();
    while let Some(t) = tokens.next() {
        match t {
            "$var" => {
                let _kind = tokens.next();
                let width: usize = tokens.next().and_then(|w| w.parse().ok()).ok_or("bad $var width")?;
                let code = tokens.next().ok_or("$var without an id")?.to_string();
                let name = tokens.next().ok_or("$var without a name")?.to_string();
                let bits: Vec<String> = match name.split_once('[') {
                    Some((p, range)) => {
                        let (msb, lsb) = range.trim_end_matches(']').split_once(':').ok_or("bad vector range")?;
                        let (msb, lsb): (u32, u32) =
                            (msb.parse().map_err(|_| "bad msb")?, lsb.parse().map_err(|_| "bad lsb")?);
                        (lsb..=msb).rev().map(|b| format!("{p}{b}")).collect()
                    }
                    None => vec![name.clone()],
                };
                if bits.len() != width {
                    return Err(format!("{name}: width {width} doesn't match its range"));
                }
                let idx = bits
                    .into_iter()
                    .map(|b| {
                        names.push(b);
                        names.len() - 1
                    })
                    .collect();
                by_id.insert(code, idx);
                for t in tokens.by_ref() {
                    if t == "$end" {
                        break;
                    }
                }
            }
            "$enddefinitions" => break,
            _ => {}
        }
    }
    let parse = |c: char| match c {
        '0' => Ok(T::L),
        '1' => Ok(T::H),
        'x' | 'X' | 'z' | 'Z' => Ok(T::X),
        _ => Err(format!("bad level {c}")),
    };
    let mut times = Vec::new();
    let mut values: Vec<Vec<T>> = Vec::new();
    let mut cur = vec![T::X; names.len()];
    let mut started = false;
    let mut pending_vector: Option<Vec<T>> = None;
    for t in tokens {
        if let Some(bits) = pending_vector.take() {
            let idx = by_id.get(t).ok_or_else(|| format!("unknown id {t}"))?;
            if idx.len() != bits.len() {
                return Err(format!("vector of {} bits for a {}-bit variable", bits.len(), idx.len()));
            }
            for (k, &n) in idx.iter().enumerate() {
                cur[n] = bits[k];
            }
            continue;
        }
        if let Some(time) = t.strip_prefix('#') {
            if started {
                values.push(cur.clone());
            }
            times.push(time.parse().map_err(|_| format!("bad time {t}"))?);
            started = true;
        } else if let Some(bits) = t.strip_prefix('b') {
            pending_vector = Some(bits.chars().map(parse).collect::<Result<_, _>>()?);
        } else if t.starts_with('$') {
            continue;
        } else {
            let mut cs = t.chars();
            let c = cs.next().ok_or("empty token")?;
            let code: String = cs.collect();
            let idx = by_id.get(&code).ok_or_else(|| format!("unknown id {code}"))?;
            cur[idx[0]] = parse(c)?;
        }
    }
    if started {
        values.push(cur);
    }
    Ok(Dump { names, times, values })
}
