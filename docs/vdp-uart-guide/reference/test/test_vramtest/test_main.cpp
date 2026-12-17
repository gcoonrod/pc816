// Stage 2's diagnosis against a simulated VRAM with injected faults (bring-up-console spec).
#include <string.h>
#include <unity.h>

#include <string>
#include <vector>

#include "vdp_vramtest.h"

using namespace vdp::vramtest;

void setUp() {}
void tearDown() {}

// 16 KB of VRAM behind a data bus and an address bus that can be broken on purpose.
struct Fake {
    uint8_t mem[0x4000] = {};
    uint16_t addr = 0;
    uint8_t stuck_low = 0, stuck_high = 0;
    uint16_t dead_addr = 0;  // address bits with no effect (treated as 0)
    int bridge_a = -1, bridge_b = -1;
    bool bridge_or = false;  // false: wired-AND

    uint8_t line(uint8_t v) const {
        v = static_cast<uint8_t>((v & ~stuck_low) | stuck_high);
        if (bridge_a >= 0) {
            const uint8_t a = (v >> bridge_a) & 1, b = (v >> bridge_b) & 1;
            const uint8_t m = bridge_or ? (a | b) : (a & b);
            v = static_cast<uint8_t>((v & ~((1u << bridge_a) | (1u << bridge_b))) | (m << bridge_a) | (m << bridge_b));
        }
        return v;
    }
    uint16_t cell() const { return static_cast<uint16_t>(addr & ~dead_addr & 0x3FFF); }
    void step() { addr = static_cast<uint16_t>((addr + 1) & 0x3FFF); }

    static void set_write(void* c, uint16_t a) { static_cast<Fake*>(c)->addr = a; }
    static void set_read(void* c, uint16_t a) { static_cast<Fake*>(c)->addr = a; }
    static void write(void* c, uint8_t v) {
        Fake* f = static_cast<Fake*>(c);
        f->mem[f->cell()] = f->line(v);
        f->step();
    }
    static uint8_t read(void* c) {
        Fake* f = static_cast<Fake*>(c);
        const uint8_t v = f->line(f->mem[f->cell()]);
        f->step();
        return v;
    }
};

struct Result {
    Stats stats;
    Diagnosis d;
    std::string text;
};

static Result* run_on(Fake& f, const Parts& parts = kRev1Parts) {
    static Result r;
    r = Result{};
    const Io io{&f, Fake::set_write, Fake::write, Fake::set_read, Fake::read};
    run(io, r.stats);
    r.d = diagnose(r.stats);
    report(r.stats, r.d, [](void* ctx, const char* line) {
        static_cast<std::string*>(ctx)->append(line).append("\n");
    }, &r.text, parts);
    return &r;
}

static void contains(const std::string& text, const char* needle) {
    if (text.find(needle) == std::string::npos) {
        TEST_FAIL_MESSAGE((std::string("report lacks \"") + needle + "\":\n" + text).c_str());
    }
}

static void test_clean_pass() {
    Fake f;
    Result* r = run_on(f);
    TEST_ASSERT_TRUE(r->d.pass);
    TEST_ASSERT_EQUAL_UINT32(22ul * 16384ul, r->stats.checked);
    contains(r->text, "VRAM test PASS: 360448 reads over 22 patterns");
}

static void test_rd4_stuck_low_is_bit_3_in_u4() {
    Fake f;
    f.stuck_low = 0x08;  // byte bit 3 = RD4
    Result* r = run_on(f);
    TEST_ASSERT_FALSE(r->d.pass);
    TEST_ASSERT_EQUAL_HEX8(0x08, r->d.stuck_low);
    TEST_ASSERT_EQUAL_HEX8(0x00, r->d.stuck_high);
    TEST_ASSERT_EQUAL_UINT32(0, r->d.coupled);
    TEST_ASSERT_EQUAL_HEX8(0, r->d.flaky);
    contains(r->text, "RD4 (byte bit 3, U4 DQ1) stuck low");
}

static void test_stuck_high_in_u2() {
    Fake f;
    f.stuck_high = 0x40;  // byte bit 6 = RD1, U2 DQ2
    Result* r = run_on(f);
    TEST_ASSERT_EQUAL_HEX8(0x40, r->d.stuck_high);
    contains(r->text, "RD1 (byte bit 6, U2 DQ2) stuck high");
}

static void test_rd7_rd0_bridge_is_the_5_mil_pair() {
    Fake f;
    f.bridge_a = 0;  // RD7
    f.bridge_b = 7;  // RD0
    Result* r = run_on(f);
    TEST_ASSERT_EQUAL_UINT32(1ul << pair_index(0, 7), r->d.coupled);
    TEST_ASSERT_EQUAL_HEX8(0, r->d.stuck_low | r->d.stuck_high | r->d.flaky);
    contains(r->text, "coupled: RD0 (byte bit 7, U2 DQ1) and RD7 (byte bit 0, U4 DQ4)");
    contains(r->text, "a 5 mil pair on the rev 1 layout: check for a short");
}

static void test_rd5_rd1_wired_or_bridge() {
    Fake f;
    f.bridge_a = 2;  // RD5
    f.bridge_b = 6;  // RD1
    f.bridge_or = true;
    Result* r = run_on(f);
    TEST_ASSERT_EQUAL_UINT32(1ul << pair_index(2, 6), r->d.coupled);
    contains(r->text, "a 5 mil pair");
}

static void test_dead_address_bit_is_named() {
    Fake f;
    f.dead_addr = 1u << 5;
    Result* r = run_on(f);
    TEST_ASSERT_EQUAL_HEX16(1u << 5, r->d.alias);
    TEST_ASSERT_EQUAL_HEX8(0, r->d.stuck_low | r->d.stuck_high | r->d.flaky);
    TEST_ASSERT_EQUAL_UINT32(0, r->d.coupled);
    contains(r->text, "address aliasing on VRAM address bit(s): A5");
}

static void test_dead_multiplexed_line_names_both_bits() {
    // One dead DRAM address line kills a row bit and a column bit together.
    Fake f;
    f.dead_addr = (1u << 3) | (1u << 11);
    Result* r = run_on(f);
    TEST_ASSERT_EQUAL_HEX16((1u << 3) | (1u << 11), r->d.alias);
}

static void test_failures_are_listed_but_bounded() {
    Fake f;
    f.stuck_low = 0x01;
    Result* r = run_on(f);
    TEST_ASSERT_EQUAL_UINT8(kMaxFailures, r->stats.nfirst);
    contains(r->text, "at 0x0000 pattern 1: wrote 0xFF read 0xFE");
}

static void test_bit_naming() {
    TEST_ASSERT_EQUAL_UINT8(0, rd_for_bit(7));
    TEST_ASSERT_EQUAL_STRING("U2", chip_for_bit(7));
    TEST_ASSERT_EQUAL_UINT8(1, dq_for_bit(7));
    TEST_ASSERT_EQUAL_UINT8(4, dq_for_bit(4));
    TEST_ASSERT_EQUAL_STRING("U4", chip_for_bit(3));
    TEST_ASSERT_EQUAL_UINT8(1, dq_for_bit(3));
    TEST_ASSERT_EQUAL_UINT8(4, dq_for_bit(0));
    TEST_ASSERT_TRUE(is_close_spaced(7, 0) && is_close_spaced(2, 6));
    TEST_ASSERT_FALSE(is_close_spaced(1, 6));
    for (uint8_t i = 0; i < kNumPairs; ++i) {
        uint8_t a, b;
        pair_bits(i, a, b);
        TEST_ASSERT_EQUAL_UINT8(i, pair_index(a, b));
    }
}

static void test_rev2_names() {
    // The same faults on rev 2: its own chips, and no note about rev 1's close-spaced tracks.
    Fake f;
    f.stuck_low = 0x08;  // RD4
    contains(run_on(f, kRev2Parts)->text, "RD4 (byte bit 3, U403 DQ1) stuck low");
    Fake g;
    g.stuck_low = 0x80;  // RD0
    contains(run_on(g, kRev2Parts)->text, "RD0 (byte bit 7, U402 DQ1) stuck low");
    Fake h;
    h.bridge_a = 0;
    h.bridge_b = 7;
    Result* r = run_on(h, kRev2Parts);
    contains(r->text, "coupled: RD0 (byte bit 7, U402 DQ1) and RD7 (byte bit 0, U403 DQ4)");
    TEST_ASSERT_TRUE_MESSAGE(r->text.find("rev 1") == std::string::npos, r->text.c_str());
}

static uint16_t quick_on(Fake& f) {
    const Io io{&f, Fake::set_write, Fake::write, Fake::set_read, Fake::read};
    return run_quick(io);
}

// The terminal's one-pass check (rev2-terminal-setup D8) finds every single fault the full test names.
static void test_quick_check() {
    Fake clean;
    TEST_ASSERT_EQUAL_UINT16(0, quick_on(clean));
    for (uint8_t b = 0; b < 8; ++b) {
        Fake lo, hi;
        lo.stuck_low = hi.stuck_high = static_cast<uint8_t>(1u << b);
        TEST_ASSERT_EQUAL_UINT16_MESSAGE(8192, quick_on(lo), "a data bit stuck low");
        TEST_ASSERT_EQUAL_UINT16_MESSAGE(8192, quick_on(hi), "a data bit stuck high");
    }
    for (uint8_t a = 0; a < 7; ++a)
        for (uint8_t b = static_cast<uint8_t>(a + 1); b < 8; ++b)
            for (int wired_or = 0; wired_or < 2; ++wired_or) {
                Fake f;
                f.bridge_a = a;
                f.bridge_b = b;
                f.bridge_or = wired_or;
                TEST_ASSERT_TRUE_MESSAGE(quick_on(f) >= 4096, "a bridged pair");
            }
    for (uint8_t k = 0; k < kAddrBits; ++k) {
        Fake f;
        f.dead_addr = static_cast<uint16_t>(1u << k);
        TEST_ASSERT_EQUAL_UINT16_MESSAGE(8192, quick_on(f), "a dead address bit");
    }
    // A dead DRAM line takes two address bits. A(n) and A(n+8) change the same data bit, and still half the
    // reads fail; any other pair fails three in four.
    for (uint8_t k1 = 0; k1 < kAddrBits; ++k1)
        for (uint8_t k2 = static_cast<uint8_t>(k1 + 1); k2 < kAddrBits; ++k2) {
            Fake f;
            f.dead_addr = static_cast<uint16_t>(1u << k1 | 1u << k2);
            TEST_ASSERT_EQUAL_UINT16_MESSAGE(k2 == k1 + 8 ? 8192 : 12288, quick_on(f), "two dead address bits");
        }
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_clean_pass);
    RUN_TEST(test_rd4_stuck_low_is_bit_3_in_u4);
    RUN_TEST(test_stuck_high_in_u2);
    RUN_TEST(test_rd7_rd0_bridge_is_the_5_mil_pair);
    RUN_TEST(test_rd5_rd1_wired_or_bridge);
    RUN_TEST(test_dead_address_bit_is_named);
    RUN_TEST(test_dead_multiplexed_line_names_both_bits);
    RUN_TEST(test_failures_are_listed_but_bounded);
    RUN_TEST(test_bit_naming);
    RUN_TEST(test_rev2_names);
    RUN_TEST(test_quick_check);
    return UNITY_END();
}
