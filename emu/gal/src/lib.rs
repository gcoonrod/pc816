//! PC816's GAL fuse-map evaluator, the reference models of its GALs, and the cycle-level bus simulation
//! (`write-gal-equations` design D8).
//!
//! Every GAL is evaluated from the JEDEC file that will be programmed, never from its source:
//! - [`jedec`] reads a JEDEC file and checks its checksums;
//! - [`device`] turns the fuses into the 22V10's or the 16V8's array and macrocells, and evaluates them in
//!   three-valued logic ([`T`]);
//! - [`hazard`] runs Eichelberger's two-phase ternary simulation on a GAL to find static hazards;
//! - [`pld`] reads a galette source's pin list, and [`pintable`] checks it against `logic/README.md`;
//! - [`model`] holds the reference models, written from the specs and the designs;
//! - [`sim`] runs bus cycles through every GAL, the clock flip-flops and the latches, checks them, and writes VCD
//!   files.

pub mod device;
pub mod hazard;
pub mod jedec;
pub mod model;
pub mod pintable;
pub mod pld;
pub mod sim;

use std::fmt;
use std::path::PathBuf;

/// A three-valued logic level: low, high, or unknown (changing, or not driven).
#[derive(Clone, Copy, PartialEq, Eq, Hash, Debug)]
pub enum T {
    L,
    H,
    X,
}

impl T {
    pub fn from_bool(b: bool) -> T {
        if b { T::H } else { T::L }
    }

    /// The level as a bool, or `None` if it is unknown.
    pub fn to_bool(self) -> Option<bool> {
        match self {
            T::L => Some(false),
            T::H => Some(true),
            T::X => None,
        }
    }

    pub fn is_x(self) -> bool {
        self == T::X
    }

    /// The least upper bound: the value itself if both agree, otherwise unknown.
    pub fn lub(self, other: T) -> T {
        if self == other { self } else { T::X }
    }
}

impl std::ops::Not for T {
    type Output = T;
    fn not(self) -> T {
        match self {
            T::L => T::H,
            T::H => T::L,
            T::X => T::X,
        }
    }
}

impl std::ops::BitAnd for T {
    type Output = T;
    fn bitand(self, rhs: T) -> T {
        match (self, rhs) {
            (T::L, _) | (_, T::L) => T::L,
            (T::H, T::H) => T::H,
            _ => T::X,
        }
    }
}

impl std::ops::BitOr for T {
    type Output = T;
    fn bitor(self, rhs: T) -> T {
        match (self, rhs) {
            (T::H, _) | (_, T::H) => T::H,
            (T::L, T::L) => T::L,
            _ => T::X,
        }
    }
}

impl fmt::Display for T {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            T::L => "0",
            T::H => "1",
            T::X => "x",
        })
    }
}

/// The repository's `logic/` directory, where the GAL sources and their committed JEDEC files live.
pub fn logic_dir() -> PathBuf {
    PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../../logic")
}
