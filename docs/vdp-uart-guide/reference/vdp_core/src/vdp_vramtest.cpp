#include "vdp_vramtest.h"

#include "vdp_protocol.h"

namespace vdp {
namespace vramtest {

namespace {

constexpr uint8_t kConsts[4] = {0x00, 0xFF, 0x55, 0xAA};

inline uint8_t bit(uint8_t v, uint8_t b) { return static_cast<uint8_t>((v >> b) & 1u); }

// A tiny line builder: no printf, so it costs little flash on the AVR.
struct Line {
    char buf[128];
    uint8_t n = 0;
    Line& s(const char* t) {
        while (*t && n < sizeof(buf) - 1) buf[n++] = *t++;
        buf[n] = 0;
        return *this;
    }
    Line& u(uint32_t v) {
        char tmp[11];
        uint8_t k = 0;
        do {
            tmp[k++] = static_cast<char>('0' + v % 10);
            v /= 10;
        } while (v && k < sizeof(tmp));
        while (k && n < sizeof(buf) - 1) buf[n++] = tmp[--k];
        buf[n] = 0;
        return *this;
    }
    Line& x(uint32_t v, uint8_t digits) {
        static const char hex[] = "0123456789ABCDEF";
        s("0x");
        for (int8_t i = static_cast<int8_t>(digits - 1); i >= 0 && n < sizeof(buf) - 1; --i) {
            buf[n++] = hex[(v >> (4 * i)) & 0xF];
        }
        buf[n] = 0;
        return *this;
    }
    // "RD4 (byte bit 3, U4 DQ1)"
    Line& line_name(uint8_t b, const Parts& p) {
        return s("RD").u(rd_for_bit(b)).s(" (byte bit ").u(b).s(", ").s(chip_for_bit(b, p)).s(" DQ").u(dq_for_bit(b)).s(")");
    }
    void emit(LineSink sink, void* ctx) {
        sink(ctx, buf);
        n = 0;
        buf[0] = 0;
    }
};

}  // namespace

Pattern pattern(uint8_t index) {
    if (index < 4) return {Kind::Const, kConsts[index]};
    if (index < 12) return {Kind::WalkOne, static_cast<uint8_t>(index - 4)};
    if (index < 20) return {Kind::WalkZero, static_cast<uint8_t>(index - 12)};
    return {index == 20 ? Kind::AddrLow : Kind::AddrHigh, 0};
}

uint8_t expected(Pattern p, uint16_t addr) {
    switch (p.kind) {
        case Kind::Const: return p.arg;
        case Kind::WalkOne: return static_cast<uint8_t>(1u << p.arg);
        case Kind::WalkZero: return static_cast<uint8_t>(~(1u << p.arg));
        case Kind::AddrLow: return static_cast<uint8_t>(addr & 0xFFu);
        case Kind::AddrHigh: return static_cast<uint8_t>((addr >> 8) & 0x3Fu);
    }
    return 0;
}

bool is_data_pattern(Pattern p) { return p.kind == Kind::Const || p.kind == Kind::WalkOne || p.kind == Kind::WalkZero; }

uint8_t pair_index(uint8_t a, uint8_t b) {
    if (a > b) {
        const uint8_t t = a;
        a = b;
        b = t;
    }
    uint8_t idx = 0;
    for (uint8_t i = 0; i < a; ++i) idx = static_cast<uint8_t>(idx + (7 - i));
    return static_cast<uint8_t>(idx + (b - a - 1));
}

void pair_bits(uint8_t index, uint8_t& a, uint8_t& b) {
    for (a = 0; a < 7; ++a) {
        for (b = static_cast<uint8_t>(a + 1); b < 8; ++b) {
            if (pair_index(a, b) == index) return;
        }
    }
}

bool is_close_spaced(uint8_t a, uint8_t b) {
    const uint8_t lo = a < b ? a : b, hi = a < b ? b : a;
    return (lo == 0 && hi == 7) || (lo == 2 && hi == 6);
}

void account_pass(Stats& s, Pattern p, uint32_t reads) {
    s.checked += reads;
    if (is_data_pattern(p)) {
        const uint8_t v = expected(p, 0);
        for (uint8_t b = 0; b < 8; ++b) {
            if (bit(v, b)) s.exp1[b] += reads;
            else s.exp0[b] += reads;
        }
        for (uint8_t a = 0; a < 7; ++a) {
            for (uint8_t b = static_cast<uint8_t>(a + 1); b < 8; ++b) {
                if (bit(v, a) != bit(v, b)) s.pair_diff[pair_index(a, b)] += reads;
            }
        }
    } else {
        const uint8_t from = p.kind == Kind::AddrLow ? 0 : 8;
        const uint8_t to = p.kind == Kind::AddrLow ? 8 : kAddrBits;
        for (uint8_t k = from; k < to; ++k) s.alias_tests[k] += reads;
    }
}

void account_read(Stats& s, uint8_t index, Pattern p, uint16_t addr, uint8_t got) {
    const uint8_t want = expected(p, addr);
    if (got == want) return;
    ++s.failed;
    if (s.nfirst < kMaxFailures) s.first[s.nfirst++] = {addr, index, want, got};
    if (is_data_pattern(p)) {
        ++s.data_failed;
        for (uint8_t b = 0; b < 8; ++b) {
            if (bit(want, b) && !bit(got, b)) ++s.exp1_read0[b];
            if (!bit(want, b) && bit(got, b)) ++s.exp0_read1[b];
        }
        for (uint8_t a = 0; a < 7; ++a) {
            for (uint8_t b = static_cast<uint8_t>(a + 1); b < 8; ++b) {
                if (bit(want, a) != bit(want, b) && bit(got, a) == bit(got, b)) ++s.pair_equal[pair_index(a, b)];
            }
        }
    } else {
        const uint8_t from = p.kind == Kind::AddrLow ? 0 : 8;
        const uint8_t to = p.kind == Kind::AddrLow ? 8 : kAddrBits;
        for (uint8_t k = from; k < to; ++k) {
            const uint16_t other = static_cast<uint16_t>((addr ^ (1u << k)) & (proto::kVramSize - 1));
            if (got == expected(p, other)) ++s.alias_hits[k];
        }
    }
}

void run(const Io& io, Stats& s, void (*progress)(void*, uint8_t), void* pctx) {
    for (uint8_t i = 0; i < kNumPatterns; ++i) {
        const Pattern p = pattern(i);
        if (progress) progress(pctx, i);
        io.set_write(io.ctx, 0);
        for (uint32_t a = 0; a < proto::kVramSize; ++a) io.write(io.ctx, expected(p, static_cast<uint16_t>(a)));
        io.set_read(io.ctx, 0);
        account_pass(s, p, proto::kVramSize);
        for (uint32_t a = 0; a < proto::kVramSize; ++a) {
            account_read(s, i, p, static_cast<uint16_t>(a), io.read(io.ctx));
        }
    }
}

uint16_t run_quick(const Io& io, void (*every_kb)()) {
    io.set_write(io.ctx, 0);
    for (uint16_t a = 0; a < proto::kVramSize; ++a) {
        io.write(io.ctx, quick_value(a));
        if (every_kb && (a & 0x3FF) == 0x3FF) every_kb();
    }
    io.set_read(io.ctx, 0);
    uint16_t wrong = 0;
    for (uint16_t a = 0; a < proto::kVramSize; ++a) {
        if (io.read(io.ctx) != quick_value(a)) ++wrong;
        if (every_kb && (a & 0x3FF) == 0x3FF) every_kb();
    }
    return wrong;
}

Diagnosis diagnose(const Stats& s) {
    Diagnosis d;
    d.pass = s.failed == 0;
    for (uint8_t b = 0; b < 8; ++b) {
        const uint8_t m = static_cast<uint8_t>(1u << b);
        if (s.exp1[b] && s.exp1_read0[b] == s.exp1[b]) d.stuck_low |= m;
        if (s.exp0[b] && s.exp0_read1[b] == s.exp0[b]) d.stuck_high |= m;
    }
    const uint8_t stuck = d.stuck_low | d.stuck_high;
    uint8_t coupled_bits = 0;
    for (uint8_t i = 0; i < kNumPairs; ++i) {
        uint8_t a, b;
        pair_bits(i, a, b);
        if ((stuck >> a) & 1u || (stuck >> b) & 1u) continue;
        // Bits that read equal on at least 90% of the reads where they were written different.
        if (s.pair_diff[i] && static_cast<uint64_t>(s.pair_equal[i]) * 10 >= static_cast<uint64_t>(s.pair_diff[i]) * 9) {
            d.coupled |= (1ul << i);
            coupled_bits |= static_cast<uint8_t>((1u << a) | (1u << b));
        }
    }
    for (uint8_t b = 0; b < 8; ++b) {
        const uint8_t m = static_cast<uint8_t>(1u << b);
        if ((s.exp1_read0[b] || s.exp0_read1[b]) && !((stuck | coupled_bits) & m)) d.flaky |= m;
    }
    if (s.data_failed) {
        d.alias_inconclusive = s.failed > s.data_failed;
    } else {
        for (uint8_t k = 0; k < kAddrBits; ++k) {
            // A dead address bit makes half the addresses read their partner's value. The DRAM
            // address lines are multiplexed (a row bit and a column bit share each line), so one
            // dead line can disable two address bits at once, leaving each about a quarter of the
            // reads; 20% catches that. With the data patterns clean, nothing else matches a partner.
            if (s.alias_tests[k] && static_cast<uint64_t>(s.alias_hits[k]) * 5 >= static_cast<uint64_t>(s.alias_tests[k])) {
                d.alias |= static_cast<uint16_t>(1u << k);
            }
        }
    }
    return d;
}

void report(const Stats& s, const Diagnosis& d, LineSink sink, void* ctx, const Parts& parts) {
    Line l;
    if (d.pass) {
        l.s("VRAM test PASS: ").u(s.checked).s(" reads over ").u(kNumPatterns).s(" patterns, all 16 KB").emit(sink, ctx);
        return;
    }
    l.s("VRAM test FAIL: ").u(s.failed).s(" of ").u(s.checked).s(" reads wrong").emit(sink, ctx);
    for (uint8_t b = 8; b-- > 0;) {
        const uint8_t m = static_cast<uint8_t>(1u << b);
        if (d.stuck_low & m) l.s("  ").line_name(b, parts).s(" stuck low").emit(sink, ctx);
        if (d.stuck_high & m) l.s("  ").line_name(b, parts).s(" stuck high").emit(sink, ctx);
        if (d.flaky & m) {
            l.s("  ").line_name(b, parts).s(" intermittent: ").u(s.exp1_read0[b]).s(" ones read 0, ").u(s.exp0_read1[b])
                .s(" zeros read 1")
                .emit(sink, ctx);
        }
    }
    for (uint8_t i = 0; i < kNumPairs; ++i) {
        if (!(d.coupled & (1ul << i))) continue;
        uint8_t a, b;
        pair_bits(i, a, b);
        l.s("  coupled: ").line_name(b, parts).s(" and ").line_name(a, parts).s(" read equal when written different")
            .emit(sink, ctx);
        if (parts.close_pairs && is_close_spaced(a, b)) l.s("    a 5 mil pair on the rev 1 layout: check for a short").emit(sink, ctx);
    }
    if (d.alias) {
        l.s("  address aliasing on VRAM address bit(s):");
        for (uint8_t k = 0; k < kAddrBits; ++k) {
            if (d.alias & (1u << k)) l.s(" A").u(k);
        }
        l.emit(sink, ctx);
    }
    if (d.alias_inconclusive) l.s("  address patterns also failed; fix the data faults, then re-run").emit(sink, ctx);
    for (uint8_t i = 0; i < s.nfirst; ++i) {
        const Failure& f = s.first[i];
        l.s("  at ").x(f.addr, 4).s(" pattern ").u(f.pattern).s(": wrote ").x(f.expected, 2).s(" read ").x(f.got, 2)
            .emit(sink, ctx);
    }
}

}  // namespace vramtest
}  // namespace vdp
