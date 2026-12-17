// The text-mode font and name-table helpers (bring-up-console spec, stage 3).
#include <unity.h>

#include "vdp_text.h"

using namespace vdp;

void setUp() {}
void tearDown() {}

static void test_font_size_and_glyph_count() {
    TEST_ASSERT_EQUAL_UINT16(128, text::kGlyphs);
    TEST_ASSERT_EQUAL_UINT32(1024, sizeof(text::kFont6x8));
}

static void test_glyphs_leave_the_two_lsbs_clear() {
    // Programmer's Guide Figure 7-5 p. 7-4: the two LSBs are not displayed; keep them 0.
    for (uint16_t i = 0; i < text::kGlyphs * text::kGlyphBytes; ++i) {
        TEST_ASSERT_EQUAL_HEX8(0, text::font_byte(i) & 0x03);
    }
}

static void test_space_is_blank_and_printables_are_not() {
    for (uint8_t r = 0; r < 8; ++r) TEST_ASSERT_EQUAL_HEX8(0, text::font_byte(0x20 * 8 + r));
    for (uint16_t c = 0x21; c < 0x7F; ++c) {
        uint8_t any = 0;
        for (uint8_t r = 0; r < 8; ++r) any |= text::font_byte(c * 8 + r);
        TEST_ASSERT_NOT_EQUAL_MESSAGE(0, any, "printable glyph is blank");
    }
}

static void test_letter_a() {
    const uint8_t want[8] = {0x20, 0x50, 0x88, 0x88, 0xF8, 0x88, 0x88, 0x00};
    for (uint8_t r = 0; r < 8; ++r) TEST_ASSERT_EQUAL_HEX8(want[r], text::font_byte('A' * 8 + r));
}

static void test_name_table_addresses() {
    TEST_ASSERT_EQUAL_HEX16(0x0800, text::name_addr(0, 0));
    TEST_ASSERT_EQUAL_HEX16(0x0800 + 40, text::name_addr(0, 1));
    TEST_ASSERT_EQUAL_HEX16(0x0800 + 959, text::name_addr(39, 23));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_font_size_and_glyph_count);
    RUN_TEST(test_glyphs_leave_the_two_lsbs_clear);
    RUN_TEST(test_space_is_blank_and_printables_are_not);
    RUN_TEST(test_letter_a);
    RUN_TEST(test_name_table_addresses);
    return UNITY_END();
}
