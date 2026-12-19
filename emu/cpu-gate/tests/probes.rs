//! Behaviour probes for the 65C816 core: what SingleStepTests/65816 doesn't cover, because each
//! of its tests is one instruction with no interrupt lines (design D16). Ported from the spike.

use m65c816::{Bus, Cpu, flags, vectors};

/// What kind of cycle the core made.
#[derive(Clone, Copy, Debug, PartialEq)]
enum Kind {
    Opcode,
    Program,
    Data,
    Vector,
    Idle,
    Write,
}

/// 16 MiB of RAM filled with NOP ($EA), interrupt lines the test drives, and a log of cycles.
struct ProbeBus {
    ram: Vec<u8>,
    irq: bool,
    nmi_edge: bool,
    log: Vec<(u32, Kind, u8)>,
}

impl ProbeBus {
    fn new() -> Self {
        ProbeBus { ram: vec![0xEA; 1 << 24], irq: false, nmi_edge: false, log: Vec::new() }
    }

    fn put(&mut self, addr: u32, bytes: &[u8]) {
        let start = addr as usize;
        self.ram[start..start + bytes.len()].copy_from_slice(bytes);
    }

    /// Points each interrupt vector at its own handler, so a test can see which one ran.
    fn set_vectors(&mut self) {
        self.put(vectors::IRQ_NATIVE, &NATIVE_IRQ_HANDLER.to_le_bytes());
        self.put(vectors::NMI_NATIVE, &NATIVE_NMI_HANDLER.to_le_bytes());
        self.put(vectors::IRQ_EMULATION, &EMULATION_IRQ_HANDLER.to_le_bytes());
        self.put(vectors::NMI_EMULATION, &EMULATION_NMI_HANDLER.to_le_bytes());
    }

    fn logged(&mut self, addr: u32, kind: Kind) -> u8 {
        let data = self.ram[(addr & 0xFF_FFFF) as usize];
        self.log.push((addr, kind, data));
        data
    }

    /// The bytes written, in order.
    fn writes(&self) -> Vec<(u32, u8)> {
        self.log.iter().filter(|e| e.1 == Kind::Write).map(|e| (e.0, e.2)).collect()
    }
}

impl Bus for ProbeBus {
    fn read(&mut self, addr: u32) -> u8 {
        self.logged(addr, Kind::Data)
    }
    fn write(&mut self, addr: u32, value: u8) {
        self.log.push((addr, Kind::Write, value));
        self.ram[(addr & 0xFF_FFFF) as usize] = value;
    }
    fn idle(&mut self, addr: u32) {
        self.log.push((addr, Kind::Idle, 0));
    }
    fn read_opcode(&mut self, addr: u32) -> u8 {
        self.logged(addr, Kind::Opcode)
    }
    fn read_program(&mut self, addr: u32) -> u8 {
        self.logged(addr, Kind::Program)
    }
    fn read_vector(&mut self, addr: u32) -> u8 {
        self.logged(addr, Kind::Vector)
    }
    fn irq_asserted(&mut self) -> bool {
        self.irq
    }
    fn take_nmi_edge(&mut self) -> bool {
        std::mem::take(&mut self.nmi_edge)
    }
}

const NATIVE_IRQ_HANDLER: u16 = 0xA000;
const NATIVE_NMI_HANDLER: u16 = 0xA100;
const EMULATION_IRQ_HANDLER: u16 = 0xA300;
const EMULATION_NMI_HANDLER: u16 = 0xA400;

/// Resets the CPU with the reset vector pointing at `start`, then clears the log.
fn boot(bus: &mut ProbeBus, start: u16) -> Cpu {
    bus.put(vectors::RESET, &start.to_le_bytes());
    let mut cpu = Cpu::new();
    cpu.reset(bus);
    bus.log.clear();
    cpu
}

/// Steps until an opcode is fetched from `addr`, for at most `max_steps` steps. Returns the
/// cycles taken, or None if it never was.
fn until_fetch(cpu: &mut Cpu, bus: &mut ProbeBus, addr: u32, max_steps: u32) -> Option<u64> {
    let first = cpu.cycles;
    for _ in 0..max_steps {
        let seen = bus.log.len();
        cpu.step(bus);
        if bus.log[seen..].iter().any(|e| e.1 == Kind::Opcode && e.0 == addr) {
            return Some(cpu.cycles - first);
        }
    }
    None
}

// --- IRQ masked by the I flag ---

/// With I set, a low IRQB starts no interrupt sequence [WDC-816 p. 13].
#[test]
fn irq_is_ignored_while_i_is_set_in_native_mode() {
    let mut bus = ProbeBus::new();
    bus.set_vectors();
    bus.put(0x8000, &[0x18, 0xFB, 0x78]); // CLC; XCE (native); SEI
    let mut cpu = boot(&mut bus, 0x8000);
    for _ in 0..3 {
        cpu.step(&mut bus);
    }
    bus.irq = true;
    assert_eq!(until_fetch(&mut cpu, &mut bus, NATIVE_IRQ_HANDLER.into(), 100), None);
}

/// Reset leaves I set [WDC-816 p. 15], so IRQB is ignored straight after reset.
#[test]
fn irq_is_ignored_while_i_is_set_in_emulation_mode() {
    let mut bus = ProbeBus::new();
    bus.set_vectors();
    let mut cpu = boot(&mut bus, 0x8000);
    bus.irq = true;
    assert_eq!(until_fetch(&mut cpu, &mut bus, EMULATION_IRQ_HANDLER.into(), 100), None);
}

// --- D cleared on interrupt entry ---

/// A native IRQ pushes PBR, PCH, PCL and P [WDC-816 p. 13], sets PBR to 0, sets I, and clears
/// D [WDC-816 p. 52]. The P pushed still has D set.
#[test]
fn native_irq_pushes_four_bytes_and_clears_d() {
    let mut bus = ProbeBus::new();
    bus.set_vectors();
    bus.put(0x8000, &[0x18, 0xFB, 0x5C, 0x56, 0x34, 0x12]); // CLC; XCE; JML $12:3456
    bus.put(0x12_3456, &[0x58, 0xF8]); // CLI; SED
    let mut cpu = boot(&mut bus, 0x8000);
    until_fetch(&mut cpu, &mut bus, 0x12_3456, 10).expect("JML reached $12:3456");
    cpu.step(&mut bus); // CLI
    cpu.step(&mut bus); // SED
    let s_before = cpu.regs.s;
    bus.irq = true;
    bus.log.clear();
    let taken = until_fetch(&mut cpu, &mut bus, NATIVE_IRQ_HANDLER.into(), 5);
    bus.irq = false;

    assert!(taken.is_some(), "the IRQ handler never ran");
    let pushes = bus.writes();
    assert_eq!(pushes.len(), 4, "pushes: {pushes:x?}");
    assert_eq!(pushes[0].1, 0x12, "PBR is pushed first");
    assert_ne!(pushes[3].1 & flags::DECIMAL, 0, "the P pushed keeps D");
    assert_eq!(s_before.wrapping_sub(cpu.regs.s), 4);
    assert_eq!(cpu.regs.pbr, 0);
    assert_eq!(cpu.regs.p & flags::DECIMAL, 0, "D is cleared on entry");
    assert_ne!(cpu.regs.p & flags::IRQ_DISABLE, 0, "I is set on entry");
}

/// An emulation-mode IRQ doesn't push PBR [WDC-816 p. 49], so it pushes PCH, PCL and P, with B
/// clear in the P pushed. It still clears D [WDC-816 p. 52].
#[test]
fn emulation_irq_pushes_three_bytes_and_clears_d() {
    let mut bus = ProbeBus::new();
    bus.set_vectors();
    bus.put(0x8000, &[0x5C, 0x00, 0x20, 0x01]); // JML $01:2000
    bus.put(0x01_2000, &[0x58, 0xF8]); // CLI; SED
    let mut cpu = boot(&mut bus, 0x8000);
    until_fetch(&mut cpu, &mut bus, 0x01_2000, 10).expect("JML reached $01:2000");
    cpu.step(&mut bus); // CLI
    cpu.step(&mut bus); // SED
    let s_before = cpu.regs.s;
    bus.irq = true;
    bus.log.clear();
    let mut steps = 0;
    while !cpu.took_interrupt() && steps < 10 {
        cpu.step(&mut bus);
        steps += 1;
    }
    bus.irq = false;

    assert!(cpu.took_interrupt(), "no interrupt was taken");
    let pushes = bus.writes();
    assert_eq!(pushes.len(), 3, "pushes: {pushes:x?}");
    assert_eq!(pushes[2].1 & flags::BREAK, 0, "B is clear in the P pushed by an IRQ");
    assert_eq!(s_before.wrapping_sub(cpu.regs.s), 3);
    assert_eq!(cpu.regs.pbr, 0);
    assert_eq!(cpu.regs.p & flags::DECIMAL, 0, "D is cleared on entry");
}

// --- RTI in emulation mode taking 6 cycles ---

/// In emulation mode RTI takes 6 cycles and doesn't pull PBR: the native form's seventh cycle
/// pulls it [WDC-816 p. 42; WDC-816 p. 49]. Code interrupted in bank 1 resumes in bank 0.
#[test]
fn emulation_rti_takes_six_cycles_and_pulls_no_pbr() {
    let mut bus = ProbeBus::new();
    bus.set_vectors();
    bus.put(0x8000, &[0x5C, 0x00, 0x20, 0x01]); // JML $01:2000
    bus.put(0x01_2000, &[0x58]); // CLI
    bus.put(EMULATION_IRQ_HANDLER.into(), &[0x40]); // RTI
    let mut cpu = boot(&mut bus, 0x8000);
    until_fetch(&mut cpu, &mut bus, 0x01_2000, 10).expect("JML reached $01:2000");
    bus.irq = true;
    bus.log.clear();
    let mut steps = 0;
    while !cpu.took_interrupt() && steps < 10 {
        cpu.step(&mut bus);
        steps += 1;
    }
    bus.irq = false;
    assert!(cpu.took_interrupt(), "no interrupt was taken");
    let pushes = bus.writes(); // PCH, PCL, P
    assert_eq!(pushes.len(), 3, "pushes: {pushes:x?}");
    let pushed_pc = u16::from_be_bytes([pushes[0].1, pushes[1].1]);

    let s_before = cpu.regs.s;
    let cycles = cpu.step(&mut bus); // RTI
    assert_eq!(cycles, 6);
    assert_eq!(cpu.regs.s, s_before.wrapping_add(3));
    assert_eq!(cpu.regs.pc, pushed_pc, "RTI pulls the PC the interrupt pushed");
    assert_eq!(cpu.regs.pbr, 0, "PBR isn't pulled, so the bank-1 code resumes in bank 0");
}

// --- An interruptible MVN ---

/// An IRQ is taken between the bytes of a block move, and the move then finishes. The datasheet
/// doesn't state this; the core moves one byte per step and leaves PC on the MVN until the count
/// runs out [inference].
#[test]
fn mvn_takes_an_irq_mid_move_and_then_finishes() {
    let mut bus = ProbeBus::new();
    bus.set_vectors();
    bus.put(
        0x8000,
        &[
            0x18, 0xFB, // 8000: CLC; XCE           native mode
            0xC2, 0x30, // 8002: REP #$30           16-bit A, X and Y
            0xA9, 0xFF, 0x00, // 8004: LDA #$00FF   256 bytes
            0xA2, 0x00, 0x10, // 8007: LDX #$1000   from $00:1000
            0xA0, 0x00, 0x30, // 800A: LDY #$3000   to $00:3000
            0x58, // 800D: CLI
            0x54, 0x00, 0x00, // 800E: MVN $00,$00
            0xEA, // 8011: NOP
        ],
    );
    bus.put(NATIVE_IRQ_HANDLER.into(), &[0x40]); // RTI
    let source: Vec<u8> = (0..=255).collect();
    bus.put(0x1000, &source);
    let mut cpu = boot(&mut bus, 0x8000);
    until_fetch(&mut cpu, &mut bus, 0x800E, 20).expect("reached the MVN");
    for _ in 0..4 {
        cpu.step(&mut bus); // four bytes moved
    }
    bus.irq = true;
    let taken = until_fetch(&mut cpu, &mut bus, NATIVE_IRQ_HANDLER.into(), 400);
    bus.irq = false;

    let cycles = taken.expect("the IRQ was never taken");
    assert!(cycles < 30, "the IRQ waited {cycles} cycles, as if for the whole move");
    let remaining = cpu.regs.a;
    assert!(remaining < 0x00FF && remaining != 0xFFFF, "the move wasn't in progress: C = {remaining:04x}");

    until_fetch(&mut cpu, &mut bus, 0x8011, 2000).expect("the move finished after the RTI");
    assert_eq!(cpu.regs.a, 0xFFFF, "the count ran out");
    assert_eq!(&bus.ram[0x3000..0x3100], &source[..], "every byte arrived");
}

// --- The page wrap in emulation mode with the direct page at $00 ---

/// In emulation mode with D = $0000, a direct-page pointer at $FF takes its high byte from $00,
/// as on a 6502, except in the 65816's own [dp] mode, which reads $FF, $100 and $101. The
/// datasheet doesn't state this [inference]; the spike found the core matches it.
fn pointer_reads(instruction: &[u8], x: u8) -> Vec<u32> {
    let mut bus = ProbeBus::new();
    let mut code = vec![0xA2, x]; // LDX #x
    code.extend_from_slice(instruction);
    bus.put(0x8000, &code);
    let mut cpu = boot(&mut bus, 0x8000);
    cpu.step(&mut bus); // LDX
    bus.log.clear();
    cpu.step(&mut bus); // the load
    bus.log.iter().filter(|e| e.1 == Kind::Data && e.0 < 0x200).map(|e| e.0).collect()
}

#[test]
fn emulation_dp_indirect_wraps_in_page_zero() {
    let reads = pointer_reads(&[0xB2, 0xFF], 0); // LDA ($FF)
    assert_eq!(reads, vec![0x0000FF, 0x000000]);
}

#[test]
fn emulation_dp_indirect_indexed_wraps_in_page_zero() {
    let reads = pointer_reads(&[0xB1, 0xFF], 0); // LDA ($FF),Y
    assert_eq!(reads, vec![0x0000FF, 0x000000]);
}

#[test]
fn emulation_dp_indexed_indirect_wraps_in_page_zero() {
    let reads = pointer_reads(&[0xA1, 0xF0], 0x0F); // LDA ($F0,X), X = $0F
    assert_eq!(reads, vec![0x0000FF, 0x000000]);
}

#[test]
fn emulation_dp_indirect_long_does_not_wrap() {
    let reads = pointer_reads(&[0xA7, 0xFF], 0); // LDA [$FF]
    assert_eq!(reads, vec![0x0000FF, 0x000100, 0x000101]);
}

// --- WAI and STP ---

/// With I set, an IRQ ends WAI and the next instruction runs, without the handler [WDC-816 p. 52].
#[test]
fn wai_with_i_set_resumes_at_the_next_instruction() {
    let mut bus = ProbeBus::new();
    bus.set_vectors();
    bus.put(0x8000, &[0x78, 0xCB, 0xA9, 0x42]); // SEI; WAI; LDA #$42
    let mut cpu = boot(&mut bus, 0x8000);
    cpu.step(&mut bus); // SEI
    cpu.step(&mut bus); // WAI
    for _ in 0..10 {
        cpu.step(&mut bus);
    }
    assert!(cpu.is_waiting(), "WAI should still be waiting with no interrupt");
    bus.irq = true;
    cpu.step(&mut bus); // wakes
    cpu.step(&mut bus); // LDA #$42
    bus.irq = false;

    assert!(!cpu.is_waiting());
    assert_eq!(cpu.regs.a & 0xFF, 0x42);
    assert!(!bus.log.iter().any(|e| e.1 == Kind::Vector), "no vector is fetched");
}

/// After STP only RESB restarts the processor: neither IRQB nor NMIB does [WDC-816 p. 52].
#[test]
fn stp_stays_stopped_under_irq_and_nmi() {
    let mut bus = ProbeBus::new();
    bus.set_vectors();
    bus.put(0x8000, &[0x58, 0xDB]); // CLI; STP
    let mut cpu = boot(&mut bus, 0x8000);
    for _ in 0..4 {
        cpu.step(&mut bus);
    }
    assert!(cpu.is_stopped());
    bus.irq = true;
    bus.nmi_edge = true;
    bus.log.clear();
    for _ in 0..20 {
        cpu.step(&mut bus);
    }
    assert!(cpu.is_stopped());
    assert!(!bus.log.iter().any(|e| e.1 == Kind::Vector), "no vector is fetched");

    cpu.reset(&mut bus);
    assert!(!cpu.is_stopped(), "reset restarts it");
}
