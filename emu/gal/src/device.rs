//! The ATF22V10C's and ATF16V8C's fuse maps, and their evaluation in three-valued logic (design D8).
//!
//! # Where the layout comes from
//!
//! The fuse layout follows galette 0.3.0 (MIT licence, by Simon Frankau), whose `src/chips.rs`, `src/gal.rs`
//! and `src/writer.rs` place each row, column and architecture bit. galette in turn follows GALasm, whose
//! files have been programmed into real parts for decades. What the datasheets confirm:
//! - **22V10:** row 0 is the asynchronous reset (AR); each macrocell has an output-enable row followed by 8, 10,
//!   12, 14, 16, 16, 14, 12, 10 and 8 sum rows, from pin 23 down to pin 14; the last row is the synchronous
//!   preset (SP); 22 inputs, each as a true and a complement column [MC-22V10 pp. 2, 10]. Registers reset low at
//!   power-up [MC-22V10 p. 7].
//! - **16V8:** 8 rows per macrocell; the registered macrocell's sum passes through the XOR gate into D, Q drives
//!   the pin through an inverting buffer, and the feedback is taken from /Q [MC-16V8C p. 12]; the combinational
//!   macrocell drives the pin through the same XOR gate and inverting buffer, and feeds the pin back
//!   [MC-16V8C p. 12]; pins 1 and 11 are the clock and /OE in registered mode [MC-16V8C p. 11]; in simple mode
//!   pins 15 and 16 have no feedback, and in complex mode pins 12 and 19 have none [MC-16V8C p. 11]; registers
//!   reset low at power-up, so registered pins come up high [MC-16V8C p. 6].
//!
//! [inference] The 22V10 macrocell's S0 and S1 bits, which the Atmel datasheet doesn't tabulate: S1 = 0 is
//! registered and S1 = 1 combinational; S0 = 1 is active high (the pin is Q, or the sum) and S0 = 0 active low;
//! a registered macrocell feeds back /Q, a combinational one its pin. That is the standard GAL22V10 macrocell,
//! and the semantics galette's "registered feedback flip" (`GAL::needs_flip`) assumes. The fixtures in
//! `tests/fixtures/` pin these down against galette, and `board-bring-up` checks real parts.
//!
//! # Conventions
//!
//! - A fuse of 0 connects its literal into the row's AND; 1 leaves it out. Even columns are the true literal,
//!   odd columns the complement.
//! - A row that connects both literals of any input is constant 0. That is how galette writes unused rows (all
//!   fuses 0). Treating such a row as a steady 0, rather than as `x & !x`, is [inference]: it is the usual
//!   reading, and none of PC816's equations writes such a term.
//! - A row with no fuse at 0 is constant 1.

use crate::T;
use crate::jedec::{FUSES_16V8, FUSES_22V10, Jedec};
use std::fmt;

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum Kind {
    G22V10,
    G16V8,
}

impl Kind {
    pub fn pins(self) -> usize {
        match self {
            Kind::G22V10 => 24,
            Kind::G16V8 => 20,
        }
    }
    fn cols(self) -> usize {
        match self {
            Kind::G22V10 => 44,
            Kind::G16V8 => 32,
        }
    }
    fn olmc_pins(self) -> std::ops::RangeInclusive<usize> {
        match self {
            Kind::G22V10 => 14..=23,
            Kind::G16V8 => 12..=19,
        }
    }
}

/// The 16V8's three architectures.
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum Mode16 {
    Simple,
    Complex,
    Registered,
}

/// A product term, compiled from one row.
#[derive(Clone, PartialEq, Debug)]
pub enum Term {
    False,
    True,
    /// The AND of these (pin, complemented) literals.
    And(Vec<(usize, bool)>),
}

#[derive(Clone, PartialEq, Debug)]
pub enum Enable {
    Always,
    Never,
    Term(Term),
    /// The 16V8's pin 11, active low, in registered mode.
    Pin11,
}

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum Config {
    Combinational,
    Registered,
    /// A 16V8 macrocell in simple mode with AC1 = 1: its output is off, and its pin is an input.
    Input,
    /// A 16V8 macrocell with AC1 = 0 in complex mode, which the datasheet doesn't define. galette writes it for
    /// unused macrocells. It is evaluated as driving an unknown level.
    Undefined,
}

#[derive(Clone, Debug)]
pub struct Olmc {
    pub pin: usize,
    pub config: Config,
    /// 22V10: S0. 16V8: the XOR bit. Either way, true means the pin follows the sum (or Q) unchanged.
    pub active_high: bool,
    pub enable: Enable,
    /// The fuse row of each sum term.
    pub rows: Vec<usize>,
    pub sum: Vec<Term>,
    /// Every fuse row the macrocell owns, its output-enable row included.
    pub block: std::ops::Range<usize>,
    /// The raw architecture bits: S0 and S1 on a 22V10, XOR and AC1 on a 16V8.
    pub s0_xor: bool,
    pub s1_ac1: bool,
}

#[derive(Debug, Clone, PartialEq)]
pub enum DeviceError {
    BadMode { syn: bool, ac0: bool },
    NoInputForColumn { row: usize, column: usize },
    UnknownPinName(String),
}

impl fmt::Display for DeviceError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            DeviceError::BadMode { syn, ac0 } => write!(f, "16V8 mode bits SYN={syn} AC0={ac0} are undefined"),
            DeviceError::NoInputForColumn { row, column } => {
                write!(f, "row {row} uses column {column}, which carries no input in this mode")
            }
            DeviceError::UnknownPinName(n) => write!(f, "no pin named {n}"),
        }
    }
}

impl std::error::Error for DeviceError {}

const OLMC_ROWS_22V10: [usize; 10] = [122, 111, 98, 83, 66, 49, 34, 21, 10, 1];
const OLMC_SIZE_22V10: [usize; 10] = [9, 11, 13, 15, 17, 17, 15, 13, 11, 9];
const OLMC_ROWS_16V8: [usize; 8] = [56, 48, 40, 32, 24, 16, 8, 0];

// Pin (1-based) to true column, as galette's PIN_TO_COL tables; 0 means no column.
#[rustfmt::skip]
const COL_22V10: [usize; 24] = [
    1, 5, 9, 13, 17, 21, 25, 29, 33, 37, 41, 0,
    43, 39, 35, 31, 27, 23, 19, 15, 11, 7, 3, 0,
];
#[rustfmt::skip]
const COL_16_SIMPLE: [usize; 20] = [
    3, 1, 5, 9, 13, 17, 21, 25, 29, 0,
    31, 27, 23, 19, 0, 0, 15, 11, 7, 0,
];
#[rustfmt::skip]
const COL_16_COMPLEX: [usize; 20] = [
    3, 1, 5, 9, 13, 17, 21, 25, 29, 0,
    31, 0, 27, 23, 19, 15, 11, 7, 0, 0,
];
#[rustfmt::skip]
const COL_16_REGISTERED: [usize; 20] = [
    0, 1, 5, 9, 13, 17, 21, 25, 29, 0,
    0, 31, 27, 23, 19, 15, 11, 7, 3, 0,
];
// (The tables above hold column + 1, so that 0 can mean "none".)

/// A GAL compiled from its fuses, with its pin levels and register state.
#[derive(Clone, Debug)]
pub struct Gal {
    pub kind: Kind,
    pub mode: Option<Mode16>,
    pub olmcs: Vec<Olmc>,
    /// 22V10 only: the asynchronous reset and synchronous preset terms. `False` on a 16V8.
    pub ar: Term,
    pub sp: Term,
    /// The pin names from the source's pin list, indexed by pin number (index 0 unused).
    pub names: Vec<String>,
    /// Notes on the configuration, such as undefined macrocells.
    pub warnings: Vec<String>,
    /// What drives each pin from outside (index 0 unused). An undriven pin is `X`.
    ext: Vec<T>,
    /// The resolved level of each pin.
    level: Vec<T>,
    /// The register of each macrocell (meaningful only for registered ones).
    q: Vec<T>,
    /// The macrocell on each pin, if any (index 0 unused).
    pin_olmc: Vec<Option<usize>>,
}

fn compile_row(fuses: &[bool], kind: Kind, row: usize, col_pin: &[Option<usize>]) -> Result<Term, DeviceError> {
    let cols = kind.cols();
    let base = row * cols;
    let mut lits = Vec::new();
    let mut any = false;
    for pair in 0..cols / 2 {
        let t = !fuses[base + 2 * pair];
        let c = !fuses[base + 2 * pair + 1];
        if t && c {
            return Ok(Term::False);
        }
        if t || c {
            any = true;
            match col_pin[pair] {
                Some(pin) => lits.push((pin, c)),
                None => return Err(DeviceError::NoInputForColumn { row, column: 2 * pair + usize::from(c) }),
            }
        }
    }
    Ok(if any { Term::And(lits) } else { Term::True })
}

impl Gal {
    /// Compiles a GAL from its JEDEC fuses.
    pub fn from_jedec(jed: &Jedec) -> Result<Gal, DeviceError> {
        let f = &jed.fuses;
        let kind = match f.len() {
            FUSES_22V10 => Kind::G22V10,
            FUSES_16V8 => Kind::G16V8,
            _ => unreachable!("the JEDEC reader accepts only 22V10 and 16V8 fuse counts"),
        };
        let npins = kind.pins();
        let mut warnings = Vec::new();

        let (mode, table): (Option<Mode16>, &[usize]) = match kind {
            Kind::G22V10 => (None, &COL_22V10),
            Kind::G16V8 => {
                let (syn, ac0) = (f[2192], f[2193]);
                match (syn, ac0) {
                    (true, false) => (Some(Mode16::Simple), &COL_16_SIMPLE),
                    (true, true) => (Some(Mode16::Complex), &COL_16_COMPLEX),
                    (false, true) => (Some(Mode16::Registered), &COL_16_REGISTERED),
                    (false, false) => return Err(DeviceError::BadMode { syn, ac0 }),
                }
            }
        };
        let mut col_pin = vec![None; kind.cols() / 2];
        for (i, &c) in table.iter().enumerate() {
            if c != 0 {
                col_pin[(c - 1) / 2] = Some(i + 1);
            }
        }

        let mut olmcs = Vec::new();
        for pin in kind.olmc_pins() {
            match kind {
                Kind::G22V10 => {
                    let j = 23 - pin;
                    let s0 = f[5808 + 2 * j];
                    let s1 = f[5809 + 2 * j];
                    let start = OLMC_ROWS_22V10[pin - 14];
                    let n = OLMC_SIZE_22V10[pin - 14];
                    let enable = Enable::Term(compile_row(f, kind, start, &col_pin)?);
                    let rows: Vec<usize> = (start + 1..start + n).collect();
                    let sum = rows.iter().map(|&r| compile_row(f, kind, r, &col_pin)).collect::<Result<_, _>>()?;
                    olmcs.push(Olmc {
                        pin,
                        config: if s1 { Config::Combinational } else { Config::Registered },
                        active_high: s0,
                        enable,
                        rows,
                        sum,
                        block: start..start + n,
                        s0_xor: s0,
                        s1_ac1: s1,
                    });
                }
                Kind::G16V8 => {
                    let j = 19 - pin;
                    let xor = f[2048 + j];
                    let ac1 = f[2120 + j];
                    let start = OLMC_ROWS_16V8[pin - 12];
                    let row_term = |r: usize| -> Result<Term, DeviceError> {
                        if f[2128 + r] { compile_row(f, kind, r, &col_pin) } else { Ok(Term::False) }
                    };
                    let (config, enable, first) = match (mode.unwrap(), ac1) {
                        (Mode16::Simple, false) => (Config::Combinational, Enable::Always, start),
                        (Mode16::Simple, true) => (Config::Input, Enable::Never, start),
                        (Mode16::Complex, true) | (Mode16::Registered, true) => {
                            (Config::Combinational, Enable::Term(row_term(start)?), start + 1)
                        }
                        (Mode16::Complex, false) => {
                            warnings.push(format!("pin {pin}: AC1 = 0 in complex mode is undefined"));
                            (Config::Undefined, Enable::Always, start + 1)
                        }
                        (Mode16::Registered, false) => (Config::Registered, Enable::Pin11, start),
                    };
                    let rows: Vec<usize> = (first..start + 8).collect();
                    let sum = rows.iter().map(|&r| row_term(r)).collect::<Result<_, _>>()?;
                    olmcs.push(Olmc {
                        pin,
                        config,
                        active_high: xor,
                        enable,
                        rows,
                        sum,
                        block: start..start + 8,
                        s0_xor: xor,
                        s1_ac1: ac1,
                    });
                }
            }
        }

        let (ar, sp) = match kind {
            Kind::G22V10 => (compile_row(f, kind, 0, &col_pin)?, compile_row(f, kind, 131, &col_pin)?),
            Kind::G16V8 => (Term::False, Term::False),
        };

        let n = olmcs.len();
        let mut pin_olmc = vec![None; npins + 1];
        for (i, o) in olmcs.iter().enumerate() {
            pin_olmc[o.pin] = Some(i);
        }
        let mut gal = Gal {
            kind,
            mode,
            olmcs,
            ar,
            sp,
            names: vec![String::new(); npins + 1],
            warnings,
            ext: vec![T::X; npins + 1],
            level: vec![T::X; npins + 1],
            q: vec![T::L; n],
            pin_olmc,
        };
        gal.settle();
        Ok(gal)
    }

    /// Reads `<stem>.jed` and the pin names from `<stem>.pld`.
    pub fn load(jed: &std::path::Path, pld: &std::path::Path) -> Result<Gal, Box<dyn std::error::Error>> {
        let j = crate::jedec::read(jed)?;
        let mut g = Gal::from_jedec(&j).map_err(|e| format!("{}: {e}", jed.display()))?;
        let p = crate::pld::read(pld)?;
        for (i, pin) in p.pins.iter().enumerate() {
            g.names[i + 1] = pin.name.clone();
        }
        Ok(g)
    }

    /// Loads `logic/<name>.jed` with the pin names of `logic/<name>.pld`.
    pub fn load_logic(name: &str) -> Result<Gal, Box<dyn std::error::Error>> {
        let dir = crate::logic_dir();
        Gal::load(&dir.join(format!("{name}.jed")), &dir.join(format!("{name}.pld")))
    }

    pub fn pin_of(&self, name: &str) -> Result<usize, DeviceError> {
        self.names
            .iter()
            .position(|n| n == name)
            .filter(|&i| i != 0)
            .ok_or_else(|| DeviceError::UnknownPinName(name.to_string()))
    }

    pub fn olmc_of(&self, pin: usize) -> Option<usize> {
        self.pin_olmc.get(pin).copied().flatten()
    }

    /// The level driven onto `pin` from outside the GAL.
    pub fn set(&mut self, pin: usize, v: T) {
        self.ext[pin] = v;
    }

    pub fn set_name(&mut self, name: &str, v: T) {
        let p = self.pin_of(name).unwrap_or_else(|e| panic!("{e}"));
        self.ext[p] = v;
    }

    /// What drives `pin` from outside.
    pub fn ext(&self, pin: usize) -> T {
        self.ext[pin]
    }

    /// The resolved level on `pin`.
    pub fn get(&self, pin: usize) -> T {
        self.level[pin]
    }

    pub fn get_name(&self, name: &str) -> T {
        self.level[self.pin_of(name).unwrap_or_else(|e| panic!("{e}"))]
    }

    pub fn q(&self, olmc: usize) -> T {
        self.q[olmc]
    }

    pub fn set_q(&mut self, olmc: usize, v: T) {
        self.q[olmc] = v;
    }

    /// Resets every register low, as at power-up [MC-22V10 p. 7; MC-16V8C p. 6], and settles.
    pub fn power_up(&mut self) {
        for q in self.q.iter_mut() {
            *q = T::L;
        }
        self.settle();
    }

    fn signal_at(&self, pin: usize, level: &[T], q: &[T]) -> T {
        // A registered macrocell feeds back /Q; anything else feeds back its pin's level.
        if let Some(i) = self.olmc_of(pin) {
            if self.olmcs[i].config == Config::Registered {
                return !q[i];
            }
        }
        level[pin]
    }

    pub fn eval_term(&self, t: &Term) -> T {
        self.term_at(t, &self.level, &self.q)
    }

    /// A product term's value with the pin levels and registers given, as `levels()` and `regs()` return them.
    pub fn term_at(&self, t: &Term, level: &[T], q: &[T]) -> T {
        match t {
            Term::False => T::L,
            Term::True => T::H,
            Term::And(lits) => {
                let mut v = T::H;
                for &(pin, neg) in lits {
                    let s = self.signal_at(pin, level, q);
                    v = v & if neg { !s } else { s };
                    if v == T::L {
                        break;
                    }
                }
                v
            }
        }
    }

    /// A product term's literals by pin name, as a source would write them: `X` is true when pin X is high, and
    /// `/X` when it is low. (A 22V10 register feeds back /Q, so its literals read the other way round in the
    /// fuses.)
    pub fn literal_names(&self, t: &Term) -> Vec<String> {
        match t {
            Term::False => vec!["0".into()],
            Term::True => vec![],
            Term::And(lits) => lits
                .iter()
                .map(|&(pin, neg)| {
                    // Only a 22V10 register whose pin is Q reads its feedback (/Q) as the pin's complement.
                    let flipped = self.kind == Kind::G22V10
                        && self.olmc_of(pin).is_some_and(|i| {
                            self.olmcs[i].config == Config::Registered && self.olmcs[i].active_high
                        });
                    let high = if flipped { neg } else { !neg };
                    if high { self.names[pin].clone() } else { format!("/{}", self.names[pin]) }
                })
                .collect(),
        }
    }

    /// The value of each of macrocell `i`'s sum terms.
    pub fn terms(&self, i: usize) -> Vec<T> {
        self.olmcs[i].sum.iter().map(|t| self.eval_term(t)).collect()
    }

    /// Macrocell `i`'s output enable: high when it drives its pin.
    pub fn enable(&self, i: usize) -> T {
        match &self.olmcs[i].enable {
            Enable::Always => T::H,
            Enable::Never => T::L,
            Enable::Term(t) => self.eval_term(t),
            Enable::Pin11 => !self.level[11],
        }
    }

    /// The OR of a macrocell's sum terms.
    pub fn sum(&self, i: usize) -> T {
        self.olmcs[i].sum.iter().fold(T::L, |acc, t| acc | self.eval_term(t))
    }

    /// What macrocell `i` drives, and whether its output is enabled.
    fn drive(&self, i: usize) -> (T, T) {
        let o = &self.olmcs[i];
        let en = self.enable(i);
        let out = match o.config {
            Config::Combinational => {
                let s = self.sum(i);
                if o.active_high { s } else { !s }
            }
            Config::Registered => match self.kind {
                Kind::G22V10 => {
                    if o.active_high {
                        self.q[i]
                    } else {
                        !self.q[i]
                    }
                }
                Kind::G16V8 => !self.q[i],
            },
            Config::Input => T::X,
            Config::Undefined => T::X,
        };
        (out, en)
    }

    /// The value macrocell `i`'s register would take at a clock edge now.
    pub fn d(&self, i: usize) -> T {
        let s = self.sum(i);
        match self.kind {
            Kind::G22V10 => s,
            // D = sum XOR the XOR bit [MC-16V8C p. 12].
            Kind::G16V8 => {
                if self.olmcs[i].active_high {
                    !s
                } else {
                    s
                }
            }
        }
    }

    /// Settles the combinational logic and feedback. Returns the pins that would not settle; they are left
    /// unknown.
    pub fn settle(&mut self) -> Vec<usize> {
        self.settle_mode(false)
    }

    /// Settles in "least upper bound" mode: every level can only stay put or become unknown. This is phase A of
    /// Eichelberger's ternary simulation.
    pub fn settle_lub(&mut self) -> Vec<usize> {
        self.settle_mode(true)
    }

    fn settle_mode(&mut self, lub: bool) -> Vec<usize> {
        let npins = self.kind.pins();
        for p in 1..=npins {
            if self.olmc_of(p).is_none() {
                self.level[p] = if lub { self.level[p].lub(self.ext[p]) } else { self.ext[p] };
            }
        }
        let mut unstable = Vec::new();
        for round in 0..200 {
            // The asynchronous reset acts whenever its term is true.
            if self.kind == Kind::G22V10 {
                let ar = self.eval_term(&self.ar.clone());
                for i in 0..self.olmcs.len() {
                    if self.olmcs[i].config == Config::Registered {
                        self.q[i] = match ar {
                            T::H => T::L,
                            T::X => self.q[i].lub(T::L),
                            T::L => self.q[i],
                        };
                    }
                }
            }
            let mut next = self.level.clone();
            for i in 0..self.olmcs.len() {
                let p = self.olmcs[i].pin;
                let (out, en) = self.drive(i);
                let v = match en {
                    T::H => out,
                    T::L => self.ext[p],
                    T::X => out.lub(self.ext[p]),
                };
                next[p] = if lub { self.level[p].lub(v) } else { v };
            }
            if next == self.level {
                return unstable;
            }
            if round >= 100 {
                // Oscillating: from here on, let levels only move to unknown, which must converge.
                for p in 1..=npins {
                    if next[p] != self.level[p] {
                        next[p] = T::X;
                        if !unstable.contains(&p) {
                            unstable.push(p);
                        }
                    }
                }
            }
            self.level = next;
        }
        unstable
    }

    /// A rising edge on the clock (pin 1). Each registered macrocell takes its D input as settled before the
    /// edge, or is preset by SP on a 22V10; then the logic settles with pin 1 high. Returns the pins of the
    /// registers whose D (or SP) was unknown at the edge: a setup violation.
    pub fn clock(&mut self) -> Vec<usize> {
        let mut bad = Vec::new();
        let sp = self.eval_term(&self.sp.clone());
        let mut next = self.q.clone();
        for i in 0..self.olmcs.len() {
            if self.olmcs[i].config != Config::Registered {
                continue;
            }
            let d = self.d(i);
            let v = match sp {
                T::H => T::H,
                T::L => d,
                T::X => d.lub(T::H),
            };
            if v.is_x() {
                bad.push(self.olmcs[i].pin);
            }
            next[i] = v;
        }
        self.q = next;
        self.ext[1] = T::H;
        self.settle();
        bad
    }

    /// Every pin's level, for comparisons.
    pub fn levels(&self) -> Vec<T> {
        self.level.clone()
    }

    /// Every macrocell's register.
    pub fn regs(&self) -> Vec<T> {
        self.q.clone()
    }
}
