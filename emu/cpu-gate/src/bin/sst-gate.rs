//! PC816's regression gate for its 65C816 core (design D16).
//!
//! Runs every test of SingleStepTests/65816 against the pinned `m65c816` fork and fails on any
//! difference. For each test it compares:
//! - the final registers and memory, and
//! - on every cycle: the address, the data, VDA, VPA, VPB and RWB.
//!
//! MLB, E, M and X are not compared. The core doesn't drive E, M or X, and PC816 uses none of
//! those pins, nor MLB (design D16).
//!
//! Usage: `cargo gate [SUITE_V1_DIR]`. The default directory is `emu/suite/65816/v1`, which
//! `scripts/fetch-suite.sh` fills.
//!
//! Exit status: 0 when every test passes, 1 when any fails, 2 when the suite can't be read or
//! isn't complete.

use m65c816::{Bus, Cpu};
use serde::Deserialize;
use std::collections::BTreeMap;
use std::path::{Path, PathBuf};
use std::process::ExitCode;
use std::sync::Mutex;
use std::sync::atomic::{AtomicUsize, Ordering};
use std::time::Instant;

/// One file per opcode and mode.
const EXPECTED_FILES: usize = 512;
/// 10,000 per opcode and mode, except 100 each for MVN and MVP (the suite's README).
const EXPECTED_TESTS: u64 = 5_080_400;
/// A test whose instruction hasn't produced its cycles after this many steps has failed.
const MAX_STEPS: usize = 10_000;

#[derive(Deserialize)]
struct State {
    pc: u16,
    s: u16,
    p: u8,
    a: u16,
    x: u16,
    y: u16,
    dbr: u8,
    d: u16,
    pbr: u8,
    e: u8,
    ram: Vec<(u32, u8)>,
}

/// An expected cycle: the address (if the suite gives one), the data (if it gives one) and the
/// pin string, such as `dp-remx-`: VDA, VPA, VPB, RWB, E, M, X, MLB.
type Cycle = (Option<u32>, Option<u8>, String);

#[derive(Deserialize)]
struct Test {
    name: String,
    initial: State,
    #[serde(rename = "final")]
    expected: State,
    cycles: Vec<Cycle>,
}

/// One bus cycle as the core made it.
#[derive(Clone, Copy)]
struct Access {
    addr: u32,
    data: u8,
    write: bool,
    vda: bool,
    vpa: bool,
    vpb: bool,
}

/// 16 MiB of RAM that records every cycle.
struct RecordingBus {
    ram: Vec<u8>,
    touched: Vec<u32>,
    log: Vec<Access>,
}

impl RecordingBus {
    fn new() -> Self {
        RecordingBus { ram: vec![0; 1 << 24], touched: Vec::new(), log: Vec::new() }
    }

    fn poke(&mut self, addr: u32, value: u8) {
        let addr = addr & 0xFF_FFFF;
        self.ram[addr as usize] = value;
        self.touched.push(addr);
    }

    /// Clears what the last test wrote, without clearing all 16 MiB.
    fn clear(&mut self) {
        for addr in self.touched.drain(..) {
            self.ram[addr as usize] = 0;
        }
        self.log.clear();
    }

    fn read_with(&mut self, addr: u32, vda: bool, vpa: bool, vpb: bool) -> u8 {
        let data = self.ram[(addr & 0xFF_FFFF) as usize];
        self.log.push(Access { addr, data, write: false, vda, vpa, vpb });
        data
    }

    fn write_with(&mut self, addr: u32, data: u8, vda: bool) {
        self.log.push(Access { addr, data, write: true, vda, vpa: false, vpb: false });
        if vda {
            self.poke(addr, data);
        }
    }
}

impl Bus for RecordingBus {
    fn read(&mut self, addr: u32) -> u8 {
        self.read_with(addr, true, false, false)
    }
    fn write(&mut self, addr: u32, value: u8) {
        self.write_with(addr, value, true)
    }
    fn idle(&mut self, addr: u32) {
        self.log.push(Access { addr, data: 0, write: false, vda: false, vpa: false, vpb: false });
    }
    fn read_opcode(&mut self, addr: u32) -> u8 {
        self.read_with(addr, true, true, false)
    }
    fn read_program(&mut self, addr: u32) -> u8 {
        self.read_with(addr, false, true, false)
    }
    fn read_vector(&mut self, addr: u32) -> u8 {
        self.read_with(addr, true, false, true)
    }
    fn read_locked(&mut self, addr: u32) -> u8 {
        self.read_with(addr, true, false, false)
    }
    fn write_locked(&mut self, addr: u32, value: u8) {
        self.write_with(addr, value, true)
    }
    fn idle_write_locked(&mut self, addr: u32, value: u8) {
        self.write_with(addr, value, false)
    }
}

/// Runs one test and returns each kind of difference found, with a description.
fn run_test(test: &Test, bus: &mut RecordingBus) -> Vec<(&'static str, String)> {
    let start = &test.initial;
    for &(addr, value) in &start.ram {
        bus.poke(addr, value);
    }
    let mut cpu = Cpu::new();
    cpu.regs.a = start.a;
    cpu.regs.x = start.x;
    cpu.regs.y = start.y;
    cpu.regs.s = start.s;
    cpu.regs.d = start.d;
    cpu.regs.dbr = start.dbr;
    cpu.regs.pbr = start.pbr;
    cpu.regs.pc = start.pc;
    cpu.regs.p = start.p;
    cpu.regs.e = start.e != 0;

    let wanted = test.cycles.len();
    let mut steps = 0;
    while bus.log.len() < wanted && steps < MAX_STEPS {
        cpu.step(bus);
        steps += 1;
    }

    let mut found: Vec<(&'static str, String)> = Vec::new();
    let mut note = |kind: &'static str, detail: String| {
        if !found.iter().any(|(k, _)| *k == kind) {
            found.push((kind, detail));
        }
    };
    if bus.log.len() != wanted {
        note("cycle count", format!("{}: {} cycles expected, {} made", test.name, wanted, bus.log.len()));
    }
    for (index, ((addr, data, pins), got)) in test.cycles.iter().zip(&bus.log).enumerate() {
        let pins = pins.as_bytes();
        let describe = || {
            format!(
                "{} cycle {}: expected {:?} {:?} {}, got {:06x} {:02x}",
                test.name,
                index,
                addr,
                data,
                String::from_utf8_lossy(pins),
                got.addr,
                got.data
            )
        };
        let Some(addr) = *addr else { continue };
        if addr != got.addr {
            note("address", describe());
        }
        if (pins[0] == b'd') != got.vda {
            note("VDA", describe());
        }
        if (pins[1] == b'p') != got.vpa {
            note("VPA", describe());
        }
        if (pins[2] == b'v') != got.vpb {
            note("VPB", describe());
        }
        if (pins[3] == b'w') != got.write {
            note("RWB", describe());
        }
        // Data are compared only where the address matched, so one fault isn't counted twice.
        if let Some(data) = *data {
            if data != got.data && addr == got.addr {
                note("data", describe());
            }
        }
    }

    let end = &test.expected;
    let regs = &cpu.regs;
    let pairs: [(&str, u32, u32); 10] = [
        ("PC", end.pc.into(), regs.pc.into()),
        ("S", end.s.into(), regs.s.into()),
        ("P", end.p.into(), regs.p.into()),
        ("A", end.a.into(), regs.a.into()),
        ("X", end.x.into(), regs.x.into()),
        ("Y", end.y.into(), regs.y.into()),
        ("DBR", end.dbr.into(), regs.dbr.into()),
        ("D", end.d.into(), regs.d.into()),
        ("PBR", end.pbr.into(), regs.pbr.into()),
        ("E", end.e.into(), u32::from(regs.e)),
    ];
    let mut state = String::new();
    for (name, want, got) in pairs {
        if want != got {
            state.push_str(&format!("{name} {want:x}/{got:x} "));
        }
    }
    if let Some((addr, value)) = end.ram.iter().find(|&&(addr, value)| bus.ram[(addr & 0xFF_FFFF) as usize] != value) {
        state.push_str(&format!("RAM[{addr:06x}] expected {value:02x}"));
    }
    if !state.is_empty() {
        note("final state", format!("{} expected/got: {}", test.name, state.trim_end()));
    }
    bus.clear();
    found
}

/// What one file's tests gave.
struct FileResult {
    file: String,
    tests: u64,
    passed: u64,
    /// For each kind of difference, how many tests showed it and the first example.
    faults: BTreeMap<&'static str, (u64, String)>,
}

fn run_file(path: &Path, bus: &mut RecordingBus) -> Result<FileResult, String> {
    let bytes = std::fs::read(path).map_err(|e| format!("{}: {e}", path.display()))?;
    let tests: Vec<Test> = serde_json::from_slice(&bytes).map_err(|e| format!("{}: {e}", path.display()))?;
    let mut result = FileResult {
        file: path.file_name().unwrap_or_default().to_string_lossy().into_owned(),
        tests: 0,
        passed: 0,
        faults: BTreeMap::new(),
    };
    for test in &tests {
        result.tests += 1;
        let found = run_test(test, bus);
        if found.is_empty() {
            result.passed += 1;
        }
        for (kind, detail) in found {
            result.faults.entry(kind).or_insert((0, detail)).0 += 1;
        }
    }
    Ok(result)
}

fn suite_files(dir: &Path) -> Result<Vec<PathBuf>, String> {
    let entries = std::fs::read_dir(dir)
        .map_err(|e| format!("can't read {}: {e}. Run scripts/fetch-suite.sh first.", dir.display()))?;
    let mut files: Vec<PathBuf> = entries
        .filter_map(|entry| entry.ok().map(|entry| entry.path()))
        .filter(|path| path.extension().is_some_and(|ext| ext == "json"))
        .collect();
    files.sort();
    Ok(files)
}

fn main() -> ExitCode {
    let dir = std::env::args().nth(1).map(PathBuf::from).unwrap_or_else(|| {
        Path::new(env!("CARGO_MANIFEST_DIR")).join("..").join("suite").join("65816").join("v1")
    });
    let files = match suite_files(&dir) {
        Ok(files) => files,
        Err(message) => {
            eprintln!("error: {message}");
            return ExitCode::from(2);
        }
    };
    if files.len() != EXPECTED_FILES {
        eprintln!("error: {} has {} test files, not {EXPECTED_FILES}", dir.display(), files.len());
        return ExitCode::from(2);
    }

    let started = Instant::now();
    let next = AtomicUsize::new(0);
    let results: Mutex<Vec<FileResult>> = Mutex::new(Vec::new());
    let errors: Mutex<Vec<String>> = Mutex::new(Vec::new());
    let workers = std::thread::available_parallelism().map(|n| n.get()).unwrap_or(1);
    std::thread::scope(|scope| {
        for _ in 0..workers {
            scope.spawn(|| {
                let mut bus = RecordingBus::new();
                loop {
                    let index = next.fetch_add(1, Ordering::Relaxed);
                    let Some(path) = files.get(index) else { break };
                    match run_file(path, &mut bus) {
                        Ok(result) => results.lock().unwrap().push(result),
                        Err(message) => errors.lock().unwrap().push(message),
                    }
                }
            });
        }
    });
    let errors = errors.into_inner().unwrap();
    if !errors.is_empty() {
        for message in &errors {
            eprintln!("error: {message}");
        }
        return ExitCode::from(2);
    }
    let mut results = results.into_inner().unwrap();
    results.sort_by(|a, b| a.file.cmp(&b.file));

    let total: u64 = results.iter().map(|r| r.tests).sum();
    let passed: u64 = results.iter().map(|r| r.passed).sum();
    for (mode, label) in [(".e.", "emulation"), (".n.", "native")] {
        let in_mode = results.iter().filter(|r| r.file.contains(mode));
        let (tests, ok) = in_mode.fold((0, 0), |(t, p), r| (t + r.tests, p + r.passed));
        println!("{label:<9} mode: {ok} of {tests} tests pass");
    }
    for result in results.iter().filter(|r| !r.faults.is_empty()) {
        for (kind, (count, example)) in &result.faults {
            println!("  {} {:>6} x {:<11} e.g. {}", result.file, count, kind, example);
        }
    }
    println!(
        "{passed} of {total} tests pass, comparing the final state and each cycle's address, data, VDA, VPA, VPB and RWB ({:.1} s).",
        started.elapsed().as_secs_f64()
    );
    if total != EXPECTED_TESTS {
        eprintln!("error: the suite has {total} tests, not {EXPECTED_TESTS}");
        return ExitCode::from(2);
    }
    if passed == total {
        println!("PASS");
        ExitCode::SUCCESS
    } else {
        println!("FAIL");
        ExitCode::from(1)
    }
}
