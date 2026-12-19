//! The core's throughput on a flat-RAM instruction mix, against real time at 8 MHz (design D16).
//!
//! The mix, from the spike, runs in native mode with 16-bit registers: an indexed load, an
//! add, a direct-page store, an absolute increment, an absolute load, a subroutine call with an
//! 8-bit load inside, and a counted loop.
//!
//! Usage: `cargo throughput [CYCLES]`. The default is 400 million cycles.

use m65c816::{Cpu, RamBus};
use std::time::Instant;

const PHI2_HZ: f64 = 8e6;

fn main() {
    let cycles: u64 = std::env::args().nth(1).map(|s| s.parse().expect("CYCLES must be a number")).unwrap_or(400_000_000);

    let mut code = vec![
        0x18, 0xFB, // 8000: CLC; XCE           native mode
        0xC2, 0x30, // 8002: REP #$30           16-bit A, X and Y
        0xA2, 0x00, 0x00, // 8004: LDX #$0000
        0xA0, 0x10, 0x00, // 8007: LDY #$0010
        0xBD, 0x00, 0x20, // 800A: LDA $2000,X
        0x69, 0x34, 0x12, // 800D: ADC #$1234
        0x85, 0x10, // 8010: STA $10
        0xEE, 0x00, 0x30, // 8012: INC $3000
        0xAD, 0x00, 0x7F, // 8015: LDA $7F00
        0x20, 0x00, 0x90, // 8018: JSR $9000
        0xE8, // 801B: INX
        0x88, // 801C: DEY
        0xD0, 0x00, // 801D: BNE $800A       (offset set below)
        0x80, 0x00, // 801F: BRA $8004       (offset set below)
    ];
    code[0x1E] = (0x800A_i32 - (0x801D + 2)) as i8 as u8;
    code[0x20] = (0x8004_i32 - (0x801F + 2)) as i8 as u8;
    let subroutine = [
        0xE2, 0x20, // 9000: SEP #$20           8-bit A
        0xA5, 0x10, // 9002: LDA $10
        0xC2, 0x20, // 9004: REP #$20
        0x60, // 9006: RTS
    ];

    let mut bus = RamBus::new();
    bus.memory[0x8000..0x8000 + code.len()].copy_from_slice(&code);
    bus.memory[0x9000..0x9000 + subroutine.len()].copy_from_slice(&subroutine);
    bus.memory[0xFFFC] = 0x00;
    bus.memory[0xFFFD] = 0x80;

    let mut cpu = Cpu::new();
    cpu.reset(&mut bus);
    let first = cpu.cycles;
    let started = Instant::now();
    while cpu.cycles - first < cycles {
        cpu.step(std::hint::black_box(&mut bus));
    }
    let seconds = started.elapsed().as_secs_f64();
    let ran = (cpu.cycles - first) as f64;
    println!(
        "{ran} cycles in {seconds:.3} s: {:.1} million cycles a second, {:.1} times real time at 8 MHz",
        ran / seconds / 1e6,
        ran / seconds / PHI2_HZ
    );
}
