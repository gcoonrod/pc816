//! Helpers shared by the integration tests: building fixtures with galette, and reading its `.fus` listing.
#![allow(dead_code)]

use std::path::{Path, PathBuf};
use std::process::Command;
use std::sync::atomic::{AtomicUsize, Ordering};

pub fn fixtures() -> PathBuf {
    PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("tests/fixtures")
}

/// A fresh scratch directory for one test.
pub fn scratch(tag: &str) -> PathBuf {
    static N: AtomicUsize = AtomicUsize::new(0);
    let d = std::env::temp_dir().join(format!(
        "pc816-gal-{}-{}-{}",
        tag,
        std::process::id(),
        N.fetch_add(1, Ordering::SeqCst)
    ));
    let _ = std::fs::remove_dir_all(&d);
    std::fs::create_dir_all(&d).unwrap();
    d
}

/// Builds `tests/fixtures/<name>.pld` with galette in a scratch directory, and returns that directory, which
/// then holds `<name>.jed` and `<name>.fus`.
pub fn build_fixture(name: &str) -> PathBuf {
    let d = scratch(name);
    std::fs::copy(fixtures().join(format!("{name}.pld")), d.join(format!("{name}.pld"))).unwrap();
    galette(&d, name);
    d
}

/// Runs galette on `<dir>/<name>.pld`.
pub fn galette(dir: &Path, name: &str) {
    let out = Command::new("galette")
        .arg(format!("{name}.pld"))
        .current_dir(dir)
        .output()
        .expect("galette must be installed (docs/tools.md)");
    assert!(
        out.status.success(),
        "galette failed on {name}.pld: {}{}",
        String::from_utf8_lossy(&out.stdout),
        String::from_utf8_lossy(&out.stderr)
    );
}

/// One block of galette's `.fus` listing: a pin's macrocell, or AR or SP.
#[derive(Debug)]
pub struct FusBlock {
    /// `Some(pin)` for a macrocell; `None` for AR or SP.
    pub pin: Option<usize>,
    pub label: String,
    /// S0 and S1 (22V10), or XOR and AC1 (16V8).
    pub bits: Option<(bool, bool)>,
    /// (row, pattern): `x` is a fuse at 0, `-` a fuse at 1.
    pub rows: Vec<(usize, String)>,
}

pub fn read_fus(path: &Path) -> Vec<FusBlock> {
    let text = std::fs::read_to_string(path).unwrap();
    let mut blocks: Vec<FusBlock> = Vec::new();
    for line in text.lines() {
        let t = line.trim();
        if t.is_empty() {
            continue;
        }
        if t == "AR" || t == "SP" {
            blocks.push(FusBlock { pin: None, label: t.to_string(), bits: None, rows: vec![] });
        } else if let Some(rest) = t.strip_prefix("Pin") {
            let words: Vec<&str> = rest.split_whitespace().collect();
            let pin: usize = words[0].parse().unwrap();
            // "... S0 = 1   S1 = 0" or "... XOR = 1   AC1 = 0"
            let n = words.len();
            let a = words[n - 4] == "1";
            let b = words[n - 1] == "1";
            blocks.push(FusBlock { pin: Some(pin), label: words[2].to_string(), bits: Some((a, b)), rows: vec![] });
        } else {
            let mut it = t.splitn(2, char::is_whitespace);
            let row: usize = it.next().unwrap().parse().unwrap();
            let pat: String = it.next().unwrap().chars().filter(|c| !c.is_whitespace()).collect();
            blocks.last_mut().unwrap().rows.push((row, pat));
        }
    }
    blocks
}
