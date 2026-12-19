# Tools

The tools PC816 is built with, the versions it is pinned to, and how to install them. Design D15 chose them. Recorded on the owner's Mac (Apple Silicon, macOS 27.2) on 2026-12-18.

## The device programmer

- **Programmer:** the owner's XGecu TL866II Plus [decided: owner].
- **Software:** `minipro` 0.7.4 on macOS, installed with `brew install minipro` [decided: owner]. `minipro --version` prints `minipro version 0.7.4`, from commit 3808aecb of 2025-08-02 [measured: owner's Mac, 2026-12-18].
- **Device entries,** each found in minipro's TL866II database with `minipro -q tl866ii -L <name>` [measured: owner's Mac, 2026-12-18]:

| Part | minipro entry | Why this entry |
|---|---|---|
| SST39SF040 (flash) | `SST39SF040` | the DIP-32 entry |
| ATF22V10C-7PX (wait-state and decode GALs) | `ATF22V10C(UES)` | It takes galette's 5,892-fuse "GAL mode" file as it is, and minipro always disables power-down for it, so pin 4 stays a logic input [MC-22V10 p. 9]. |
| ATF16V8C-7PU (VIA select GAL) | `ATF16V8C` | It takes a standard 16V8 file, and minipro always disables power-down for it [MC-16V8C p. 7]. |

**Entries to avoid:**
- **The `…CEXT` entries.** They take the power-down setting from the file's last fuse. galette writes no such fuse, so pin 4 could become a power-down input. PC816 never uses power-down.
- **The `…CQ`, `…CQZ` and `…CZ` entries.** These are other parts.
- **The plain `ATF22V10C` entry.** It expects the 5,828-fuse "PAL mode" file and skips the signature fuses.

**An expected warning.** galette writes 2,194 fuses for a 16V8, and minipro's `ATF16V8C` entry counts 2,195, the extra one being the power-down fuse. minipro then warns "JED file doesn't match the selected device!" but carries on, and it still disables power-down. That comes from minipro's source at the installed commit (`write_jedec` in `src/main.c`) and its database flags.

**Programming:**

```sh
minipro -p 'ATF22V10C(UES)' -w file.jed   # a 22V10
minipro -p ATF16V8C -w file.jed           # a 16V8
minipro -p SST39SF040 -w image.bin        # the flash
```

**Building the GALs** with the pinned galette (`logic/README.md`):

```sh
logic/build.sh            # build every logic/*.pld into its .jed
logic/build.sh --check    # fail, naming the GAL, if a committed .jed is stale
```

## Pinned toolchain

Each version below is the one installed and checked on 2026-12-18. The "prints" column is the exact output of the version command [measured: owner's Mac, 2026-12-18].

| Tool | Used for | Pinned | Version command | Prints |
|---|---|---|---|---|
| Calypsi for 65816 | firmware in C, and its assembler and linker | 5.19 | `cc65816 --version` | `Calypsi ISO C compiler for 65816 version 5.19` |
| cc65 (ca65) | the fallback assembler for the assembly edges (D15) | Homebrew formula 2.19 | `ca65 --version` | `ca65 V2.18 - N/A` |
| galette | GAL equations to JEDEC | 0.3.0 | `galette --version` | `Galette 0.3.0` |
| PlatformIO Core | the keyboard controller's AVR firmware | 6.2.0 | `pio --version` | `PlatformIO Core, version 6.2.0` |
| KiCad | schematic and layout | 10.0.6 | `/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli version` | `10.0.6` |
| Rust | the emulator | 1.100.1, with rustup 1.29.3 | `rustc --version` | `rustc 1.100.1 (20ddd0171 2026-11-25)` |

Notes:
- **cc65's version string.** Homebrew's cc65 2.19 formula builds programs that call themselves V2.18. The pin is the formula; `brew pin cc65` stops upgrades.
- **Rust is pinned per project.** `emu/rust-toolchain.toml` names 1.100.1, so rustup installs and selects it inside `emu/` (task 5.2).
- **KiCad's command-line tool** isn't on the PATH. Use its full path, as above.
- **Calypsi's licence** allows personal use. Copies may be passed on only as downloaded from calypsi.cc, so the repo pins the version and never carries the compiler.

## Installing

```sh
# Calypsi 5.19 for the 65816. The package is unsigned and its programs are Intel-only,
# so Apple Silicon needs Rosetta 2. The package's SHA-256 is
# a3c544e30ba5ece3f8a8c39410ab2fa63162a87c98688b2a1e8bc3794ed31772.
softwareupdate --install-rosetta --agree-to-license
gh release download 5.19 -R hth313/Calypsi-tool-chains -p 'calypsi-65816-5.19.pkg'
shasum -a 256 calypsi-65816-5.19.pkg
sudo installer -pkg calypsi-65816-5.19.pkg -target /

# cc65, from Homebrew
brew install cc65
brew pin cc65

# galette
cargo install galette --version 0.3.0 --locked

# PlatformIO Core, as a uv tool
uv tool install platformio==6.2.0

# Rust, through rustup
curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh
rustup toolchain install 1.100.1
```

**KiCad 10.0.6:** install the disk image from <https://www.kicad.org/download/macos/>. Homebrew's `brew install --cask kicad` installs whatever version is current, so check the version afterwards.

**Calypsi's layout:**
- It installs to `/usr/local/lib/calypsi-65816-5.19`.
- Its post-install script links `cc65816`, `as65816`, `ln65816`, `db65816` and `nlib` into `/usr/local/bin`.
- To remove it, run that directory's `uninstall` script.
- Its manual is `doc/pdf/Calypsi65816Guide.pdf` there.

## Smoke test (task 4.3)

[measured: owner's Mac, 2026-12-18]

- **galette:** passed. A one-gate source assembled without errors for the GAL22V10 (5,892 fuses) and the GAL16V8 (2,194 fuses).
- **Calypsi:** passed. Its `example/minimal` program built into a 65816 ELF file with `cc65816` and `ln65816`.
- **Loading each `.jed` into minipro, without programming a chip:** run with the TL866II connected and its socket empty. `-m` only verifies, so nothing is written: minipro parses the file and prints its checksums before it reads the socket. A file passes if minipro prints "JED file parsed OK" with both checksums OK. The verify that follows then fails against the empty socket, as expected.
  - **ATF22V10C: passed.** `minipro -p 'ATF22V10C(UES)' -m smoke22.jed` found the programmer as a TL866II+ with firmware 04.2.132. Both checksums were OK, "JED file parsed OK" was printed, and there was no size warning, so the file's 5,892 fuses match the entry.
  - **ATF16V8C: passed.** `minipro -p ATF16V8C -m smoke16.jed` printed the expected size warning, "JED file doesn't match the selected device!", then both checksums OK and "JED file parsed OK".
  - **An empty socket reads as all ones**, exactly like an erased chip, and minipro reports the read as OK. The verify failed at fuse 0 with "File=0x00, Device=0x01". So a blank check can't distinguish a missing or misseated GAL from an erased one.
