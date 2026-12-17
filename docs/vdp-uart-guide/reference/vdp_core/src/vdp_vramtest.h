// Stage 2: a 16 KB VRAM write/read-back test, and the diagnosis of what any failure means.
//
// Statistics are gathered as reads come in (no per-address log fits in 6 KB of RAM). Data patterns
// write one value everywhere, so only failing reads need per-bit work; address patterns write a
// function of the address, which exposes address lines that have no effect (aliasing).
//
// Bit naming follows TI numbering: VRAM byte bit 7 (the MSB) is RD0. One TMS4416 holds RD0–RD3 (byte
// bits 7–4) on DQ1–DQ4 and the other holds RD4–RD7 (byte bits 3–0) on DQ1–DQ4, on both boards; only
// their reference designators differ (Parts).
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace vdp {
namespace vramtest {

enum class Kind : uint8_t { Const, WalkOne, WalkZero, AddrLow, AddrHigh };

struct Pattern {
    Kind kind;
    uint8_t arg;  // the constant, or the walking bit
};

// 0x00, 0xFF, 0x55, 0xAA, walking one in bits 0–7, walking zero in bits 0–7, address low byte,
// address high bits.
constexpr uint8_t kNumPatterns = 22;
Pattern pattern(uint8_t index);
uint8_t expected(Pattern p, uint16_t addr);
bool is_data_pattern(Pattern p);  // Const, WalkOne, WalkZero: the same value at every address

// How the test reaches VRAM; the VDP auto-increments its address after each data access.
struct Io {
    void* ctx;
    void (*set_write)(void* ctx, uint16_t addr);
    void (*write)(void* ctx, uint8_t value);
    void (*set_read)(void* ctx, uint16_t addr);
    uint8_t (*read)(void* ctx);
};

constexpr uint8_t kNumPairs = 28;  // pairs of the 8 data bits
constexpr uint8_t kAddrBits = 14;
constexpr uint8_t kMaxFailures = 8;

struct Failure {
    uint16_t addr;
    uint8_t pattern;
    uint8_t expected;
    uint8_t got;
};

struct Stats {
    uint32_t checked = 0;  // reads compared
    uint32_t failed = 0;   // reads that differed
    uint32_t data_failed = 0;
    // Per data bit, over the data patterns: samples written 1 / 0, and how many read wrong.
    uint32_t exp1[8] = {}, exp1_read0[8] = {};
    uint32_t exp0[8] = {}, exp0_read1[8] = {};
    // Per pair of bits, over the data patterns: samples written different, and how many read equal.
    uint32_t pair_diff[kNumPairs] = {}, pair_equal[kNumPairs] = {};
    // Per VRAM address bit, over the address patterns: reads that could show aliasing on it, and
    // failing reads that hold exactly what was written at the address with that bit flipped.
    uint32_t alias_tests[kAddrBits] = {}, alias_hits[kAddrBits] = {};
    Failure first[kMaxFailures] = {};
    uint8_t nfirst = 0;
};

// The terminal's power-up check (rev2-terminal-setup D8): one pass of low8(a) XOR high6(a), written to all
// 16 KB and read back. Two addresses that differ in one address bit hold different bytes, so a dead address
// line shows; and every data bit is 0 and 1 beside every other, so a stuck or bridged data line shows. It
// finds a fault without naming it: A(n) and A(n+8) change the same data bit. run() and diagnose() name it.
constexpr uint8_t quick_value(uint16_t addr) { return static_cast<uint8_t>(addr ^ (addr >> 8 & 0x3Fu)); }
// The reads that came back wrong. `every_kb`, if given, is called after each kilobyte written or read.
uint16_t run_quick(const Io& io, void (*every_kb)() = nullptr);

// Run every pattern over all 16 KB. `progress`, if given, is called before each pattern.
void run(const Io& io, Stats& s, void (*progress)(void* ctx, uint8_t index) = nullptr, void* pctx = nullptr);

// The bookkeeping `run` does for one pattern's reads (exposed for the host tests).
void account_pass(Stats& s, Pattern p, uint32_t reads);
void account_read(Stats& s, uint8_t index, Pattern p, uint16_t addr, uint8_t got);

struct Diagnosis {
    bool pass = false;
    uint8_t stuck_low = 0;   // byte bits that never read 1
    uint8_t stuck_high = 0;  // byte bits that never read 0
    uint8_t flaky = 0;       // byte bits with errors not explained by the above or by coupling
    uint32_t coupled = 0;    // pair indices whose bits read equal when written different
    uint16_t alias = 0;      // VRAM address bits that have no effect
    bool alias_inconclusive = false;  // data faults make the address passes unreliable
};

Diagnosis diagnose(const Stats& s);

// Pair index for bits a != b, and back.
uint8_t pair_index(uint8_t a, uint8_t b);
void pair_bits(uint8_t index, uint8_t& a, uint8_t& b);

// What the report needs to know about the board it runs on.
struct Parts {
    const char* high;       // the 4416 holding RD0-RD3 (byte bits 7-4)
    const char* low;        // the 4416 holding RD4-RD7 (byte bits 3-0)
    bool close_pairs;       // rev 1's two 5 mil data-line pairs (is_close_spaced)
};
constexpr Parts kRev1Parts{"U2", "U4", true};       // hardware/rev1 schematic
constexpr Parts kRev2Parts{"U402", "U403", false};  // hardware/rev2 schematic

constexpr uint8_t rd_for_bit(uint8_t bit) { return static_cast<uint8_t>(7 - bit); }
constexpr const char* chip_for_bit(uint8_t bit, const Parts& parts = kRev1Parts) {
    return bit >= 4 ? parts.high : parts.low;
}
constexpr uint8_t dq_for_bit(uint8_t bit) {
    return bit >= 4 ? static_cast<uint8_t>(rd_for_bit(bit) + 1) : static_cast<uint8_t>(rd_for_bit(bit) - 3);
}

// The two data-line pairs the rev 1 layout runs 5 mil apart: RD7/RD0 (bits 0, 7), RD5/RD1 (bits 2, 6).
bool is_close_spaced(uint8_t a, uint8_t b);

// The report, one line at a time, for the console (and the host tests).
using LineSink = void (*)(void* ctx, const char* line);
void report(const Stats& s, const Diagnosis& d, LineSink sink, void* ctx, const Parts& parts = kRev1Parts);

}  // namespace vramtest
}  // namespace vdp
