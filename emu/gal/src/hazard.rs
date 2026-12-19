//! Static-hazard detection by Eichelberger's two-phase ternary simulation, run on a GAL's fuse map (design D8).
//!
//! For one event, the inputs (and register outputs) that may change within the event's window are given:
//! - **Phase A:** every one of them that changes is set to unknown, and the GAL settles in "least upper bound"
//!   mode, so that a level can only stay put or become unknown.
//! - **Phase B:** they take their new values, and the GAL settles normally.
//!
//! A watched pin that has the same level before and after, but is unknown after phase A, can glitch: a static
//! hazard. A watched pin still unknown after phase B depends on a race. A pin that changes level is not checked
//! here: a dynamic hazard (more than one edge) is ruled out by the design rule that each such edge comes from
//! one product term in which only one input changes (design D6, D7), which the tests check separately.

use crate::T;
use crate::device::Gal;

#[derive(Clone, Debug, Default, PartialEq)]
pub struct Report {
    /// Pins that hold their level across the event but can glitch.
    pub glitches: Vec<usize>,
    /// Pins left unknown after phase B.
    pub unresolved: Vec<usize>,
}

impl Report {
    pub fn is_clean(&self) -> bool {
        self.glitches.is_empty() && self.unresolved.is_empty()
    }
}

/// Runs one event on `g`, which must be settled. `inputs` are the external pins that change, with their new
/// levels; `regs` are the registers (by macrocell index) that change. Only `watch` pins are reported. `g` is
/// left in the settled state after the event.
pub fn event(g: &mut Gal, inputs: &[(usize, T)], regs: &[(usize, T)], watch: &[usize]) -> Report {
    let before = g.levels();

    for &(pin, to) in inputs {
        if g.ext(pin) != to {
            g.set(pin, T::X);
        }
    }
    for &(i, to) in regs {
        if g.q(i) != to {
            g.set_q(i, T::X);
        }
    }
    g.settle_lub();
    let mid = g.levels();

    for &(pin, to) in inputs {
        g.set(pin, to);
    }
    for &(i, to) in regs {
        g.set_q(i, to);
    }
    g.settle();
    let after = g.levels();

    let mut r = Report::default();
    for &p in watch {
        if after[p].is_x() {
            r.unresolved.push(p);
        } else if before[p] == after[p] && mid[p].is_x() {
            r.glitches.push(p);
        }
    }
    r
}
