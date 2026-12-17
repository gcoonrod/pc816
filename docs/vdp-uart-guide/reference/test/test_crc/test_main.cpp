// CRC-16/CCITT-FALSE for the console's `vcrc` command (vdp-mode-tests task 2.1).
#include <unity.h>

#include "vdp_crc.h"

using namespace vdp;

void setUp() {}
void tearDown() {}

static const uint8_t kCheck[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};

static void test_standard_check_value() {
    // The catalogued check value for CRC-16/CCITT-FALSE; Python's binascii.crc_hqx(b"123456789", 0xFFFF) agrees.
    TEST_ASSERT_EQUAL_HEX16(0x29B1, crc::compute(kCheck, sizeof kCheck));
}

static void test_empty_input_is_the_initial_value() {
    TEST_ASSERT_EQUAL_HEX16(0xFFFF, crc::compute(kCheck, 0));
}

static void test_pieces_equal_one_pass() {
    uint16_t c = crc::kInit;
    c = crc::compute(kCheck, 4, c);
    c = crc::compute(kCheck + 4, 5, c);
    TEST_ASSERT_EQUAL_HEX16(crc::compute(kCheck, sizeof kCheck), c);
    uint16_t b = crc::kInit;
    for (uint8_t v : kCheck) b = crc::update(b, v);
    TEST_ASSERT_EQUAL_HEX16(0x29B1, b);
}

static void test_known_vram_fills() {
    // 16 KB of zeros and of 0xFF: values the host test suite can reproduce with crc_hqx.
    uint16_t z = crc::kInit, f = crc::kInit;
    for (uint16_t i = 0; i < 0x4000; ++i) {
        z = crc::update(z, 0x00);
        f = crc::update(f, 0xFF);
    }
    TEST_ASSERT_NOT_EQUAL(z, f);
    static_assert(crc::update(crc::kInit, 0x00) == 0xE1F0, "single zero byte");
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_standard_check_value);
    RUN_TEST(test_empty_input_is_the_initial_value);
    RUN_TEST(test_pieces_equal_one_pass);
    RUN_TEST(test_known_vram_fills);
    return UNITY_END();
}
