//! What the scenario tests share: running the bus simulation with its checks, and breaking a GAL's equation in
//! memory to show that a scenario's test fails without it.

#![allow(dead_code)]

use pc816_gal::device::{Gal, Term};
use pc816_gal::sim::{Access, Bus, Config, Trace, checks};

pub type Edit = fn(&str, &mut Gal);
pub type Scenario = fn(Edit) -> Result<(), String>;

/// No change: the committed GALs.
pub const NONE: Edit = |_, _| {};

macro_rules! ensure {
    ($c:expr, $($m:tt)*) => {
        if !$c {
            return Err(format!($($m)*));
        }
    };
}

/// Runs the accesses on the GALs as `edit` leaves them, and fails on any simulation error or check failure.
pub fn go_with(cfg: &Config, edit: Edit, acc: &[Access]) -> Result<Trace, String> {
    let t = Bus::with(cfg, edit).unwrap().run(acc).map_err(|e| e.to_string())?;
    let f = checks::check(&t);
    ensure!(f.is_empty(), "{}", f.iter().map(|f| f.to_string()).collect::<Vec<_>>().join("\n"));
    Ok(t)
}

pub fn go(edit: Edit, acc: &[Access]) -> Result<Trace, String> {
    go_with(&Config::default(), edit, acc)
}

/// Runs the scenario `name` on the committed GALs.
pub fn ok(scenarios: &[(&str, Scenario, Edit)], name: &str) {
    let (_, s, _) = scenarios.iter().find(|x| x.0 == name).unwrap();
    s(NONE).unwrap_or_else(|e| panic!("{name}: {e}"));
}

/// Runs every scenario with its equation broken, and fails naming any that still passes.
pub fn each_fails_when_broken(scenarios: &[(&str, Scenario, Edit)]) {
    let mut passed = Vec::new();
    for &(name, scenario, edit) in scenarios {
        match scenario(edit) {
            Ok(()) => passed.push(name),
            Err(e) => println!("{name}, broken: {}", e.lines().next().unwrap_or("")),
        }
    }
    assert!(passed.is_empty(), "these scenarios still pass with their equation broken: {passed:?}");
}

fn term(g: &Gal, signal: &str, lits: &[&str]) -> (usize, usize) {
    let i = g.olmc_of(g.pin_of(signal).unwrap()).unwrap();
    let mut want: Vec<String> = lits.iter().map(|s| s.to_string()).collect();
    want.sort();
    for (k, t) in g.olmcs[i].sum.iter().enumerate() {
        let mut have = g.literal_names(t);
        have.sort();
        if have == want {
            return (i, k);
        }
    }
    let all: Vec<_> = g.olmcs[i].sum.iter().map(|t| g.literal_names(t)).filter(|l| l != &["0"]).collect();
    panic!("{signal} has no term {lits:?}; its terms are {all:?}");
}

/// Makes `signal`'s term `lits` false.
pub fn drop_term(g: &mut Gal, signal: &str, lits: &[&str]) {
    let (i, k) = term(g, signal, lits);
    g.olmcs[i].sum[k] = Term::False;
}

/// Makes every term of `signal` that has the literal `lit` false.
pub fn drop_terms_with(g: &mut Gal, signal: &str, lit: &str) {
    let i = g.olmc_of(g.pin_of(signal).unwrap()).unwrap();
    let mut found = false;
    for k in 0..g.olmcs[i].sum.len() {
        if g.literal_names(&g.olmcs[i].sum[k]).iter().any(|n| n == lit) {
            g.olmcs[i].sum[k] = Term::False;
            found = true;
        }
    }
    assert!(found, "{signal} has no term with {lit}");
}

/// Removes the literals `drop` from every term of `signal` (only from the term `lits`, if given).
pub fn drop_literals(g: &mut Gal, signal: &str, lits: Option<&[&str]>, drop: &[&str]) {
    let i = g.olmc_of(g.pin_of(signal).unwrap()).unwrap();
    let only = lits.map(|l| term(g, signal, l).1);
    for k in 0..g.olmcs[i].sum.len() {
        if only.is_some_and(|o| o != k) {
            continue;
        }
        let names = g.literal_names(&g.olmcs[i].sum[k]);
        if let Term::And(l) = &mut g.olmcs[i].sum[k] {
            let mut j = 0;
            l.retain(|_| {
                j += 1;
                !drop.contains(&names[j - 1].as_str())
            });
        }
    }
}


/// Inverts every literal of the input `pin` in `signal`'s terms: the GAL then reads that input at the other
/// polarity.
pub fn invert_input(g: &mut Gal, signal: &str, pin: &str) {
    let i = g.olmc_of(g.pin_of(signal).unwrap()).unwrap();
    let p = g.pin_of(pin).unwrap();
    let mut found = false;
    for t in g.olmcs[i].sum.iter_mut() {
        if let Term::And(l) = t {
            for lit in l.iter_mut().filter(|lit| lit.0 == p) {
                lit.1 = !lit.1;
                found = true;
            }
        }
    }
    assert!(found, "{signal} has no literal of {pin}");
}
