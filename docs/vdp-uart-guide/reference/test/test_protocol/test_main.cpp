// Protocol encodings, register setups and timing (vdp-driver spec). The vectors are TI's own
// worked examples: Programmer's Guide (SPPU004) Examples 4-1, 4-2 and 4-3, pp. 4-1–4-3.
#include <unity.h>

#include "vdp_protocol.h"
#include "vdp_timing.h"

using namespace vdp;

void setUp() {}
void tearDown() {}

static void test_register_write_example_4_1() {
    // "If Hex 00 was to be written to Register 7 (R7), then the second byte ... would be Hex 87."
    TEST_ASSERT_EQUAL_HEX8(0x00, proto::reg_data(0x00).byte);
    TEST_ASSERT_TRUE(proto::reg_data(0x00).mode);
    TEST_ASSERT_EQUAL_HEX8(0x87, proto::reg_select(7).byte);
    TEST_ASSERT_TRUE(proto::reg_select(7).mode);
    TEST_ASSERT_EQUAL_HEX8(0x80, proto::reg_select(0).byte);
}

static void test_write_address_example_4_2() {
    // VRAM 0x20A0: low byte 0xA0, then 0x60 ("the two MSBs set to 0 and 1").
    TEST_ASSERT_EQUAL_HEX8(0xA0, proto::addr_low(0x20A0).byte);
    TEST_ASSERT_EQUAL_HEX8(0x60, proto::addr_high_write(0x20A0).byte);
    TEST_ASSERT_TRUE(proto::addr_low(0x20A0).mode && proto::addr_high_write(0x20A0).mode);
}

static void test_read_address_example_4_3() {
    TEST_ASSERT_EQUAL_HEX8(0xA0, proto::addr_low(0x20A0).byte);
    TEST_ASSERT_EQUAL_HEX8(0x20, proto::addr_high_read(0x20A0).byte);
}

static void test_addresses_are_14_bits() {
    TEST_ASSERT_EQUAL_HEX8(0x7F, proto::addr_high_write(0x3FFF).byte);
    TEST_ASSERT_EQUAL_HEX8(0x3F, proto::addr_high_read(0x3FFF).byte);
    TEST_ASSERT_EQUAL_HEX8(0x40, proto::addr_high_write(0xC000).byte);  // bits above A0 are dropped
}

static void test_stage1_is_graphics_i_blanked() {
    const uint8_t* r = proto::kStage1Regs;
    TEST_ASSERT_EQUAL_HEX8(0, r[0] & proto::kR0_M3);
    TEST_ASSERT_EQUAL_HEX8(0, r[1] & (proto::kR1_M1 | proto::kR1_M2));  // Graphics I
    TEST_ASSERT_EQUAL_HEX8(0, r[1] & proto::kR1_Enable);                // blanked: backdrop only
    TEST_ASSERT_EQUAL_HEX8(0, r[1] & proto::kR1_IE);
    // R2–R6 as Programmer's Guide Table 6-1 p. 6-2.
    const uint8_t table61[5] = {0x05, 0x80, 0x01, 0x20, 0x00};
    TEST_ASSERT_EQUAL_HEX8_ARRAY(table61, r + 2, 5);
}

static void test_text_mode_matches_table_6_4() {
    const uint8_t* r = proto::kTextRegs;
    TEST_ASSERT_EQUAL_HEX8(0xD0, r[1]);  // 16K, enable display, M1 (text mode)
    TEST_ASSERT_EQUAL_HEX8(0x02, r[2]);
    TEST_ASSERT_EQUAL_HEX8(0x00, r[4]);
    TEST_ASSERT_EQUAL_HEX8(0xF5, r[7]);
    TEST_ASSERT_EQUAL_HEX16(proto::kTextNameBase, r[2] * 0x400u);
    TEST_ASSERT_EQUAL_HEX16(proto::kTextPatternBase, r[4] * 0x800u);
    TEST_ASSERT_EQUAL_HEX8(0xF5, proto::r7(0xF, 0x5));
}

static void test_waits_meet_the_data_manual_at_16_mhz() {
    const uint32_t f = 16000000;
    const uint32_t ns[] = {timing::kTsuAWL_ns, timing::kThWLA_ns, timing::kTsuDWH_ns, timing::kThWHD_ns,
                           timing::kTwWL_ns,   timing::kTaCSR_ns, timing::kTdisCSR_ns};
    for (uint32_t t : ns) {
        const uint32_t c = timing::cycles_for_ns(t, f);
        TEST_ASSERT_TRUE(c * 62.5 >= t);              // long enough
        TEST_ASSERT_TRUE((c - 1) * 62.5 < t);         // and rounded up, not padded
    }
    TEST_ASSERT_EQUAL_UINT32(4, timing::cycles_for_ns(200, f));  // tw(WL)
    TEST_ASSERT_EQUAL_UINT32(3, timing::cycles_for_ns(150, f));  // ta(CSR)
    TEST_ASSERT_EQUAL_UINT32(2, timing::cycles_for_ns(100, f));  // tsu(DWH), tdis(CSR)
    TEST_ASSERT_EQUAL_UINT32(1, timing::cycles_for_ns(30, f));
}

static void test_access_spacing_is_the_worst_case() {
    TEST_ASSERT_EQUAL_UINT32(8, timing::kTcMem_us);
    TEST_ASSERT_EQUAL_UINT32(2, timing::kTcReg_us);
    TEST_ASSERT_TRUE(timing::kResetLow_us >= 3);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_register_write_example_4_1);
    RUN_TEST(test_write_address_example_4_2);
    RUN_TEST(test_read_address_example_4_3);
    RUN_TEST(test_addresses_are_14_bits);
    RUN_TEST(test_stage1_is_graphics_i_blanked);
    RUN_TEST(test_text_mode_matches_table_6_4);
    RUN_TEST(test_waits_meet_the_data_manual_at_16_mhz);
    RUN_TEST(test_access_spacing_is_the_worst_case);
    return UNITY_END();
}
