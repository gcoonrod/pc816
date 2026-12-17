// The rev 1 data-bus mapping (vdp-driver spec: "Rev 1 pin map in one place").
#include <unity.h>

#include "vdp_pinmap.h"

using namespace vdp::pinmap;

void setUp() {}
void tearDown() {}

// The expectation, written out independently from docs/hardware/rev1.md: host bit i → port pin.
struct Want {
    Port port;
    uint8_t bit;
};
static const Want kWant[8] = {{Port::D, 3}, {Port::D, 2}, {Port::D, 1}, {Port::D, 0},
                              {Port::F, 2}, {Port::F, 3}, {Port::D, 4}, {Port::D, 5}};

static void test_single_bits_reach_the_right_pins() {
    for (uint8_t i = 0; i < 8; ++i) {
        const PortBits pb = to_ports(static_cast<uint8_t>(1u << i));
        const uint8_t want = static_cast<uint8_t>(1u << kWant[i].bit);
        TEST_ASSERT_EQUAL_HEX8_MESSAGE(kWant[i].port == Port::D ? want : 0, pb.d, "PORTD bits");
        TEST_ASSERT_EQUAL_HEX8_MESSAGE(kWant[i].port == Port::F ? want : 0, pb.f, "PORTF bits");
    }
}

static void test_every_byte_round_trips() {
    for (uint16_t v = 0; v < 256; ++v) {
        const PortBits pb = to_ports(static_cast<uint8_t>(v));
        TEST_ASSERT_EQUAL_HEX8(v, from_ports(pb.d, pb.f));
    }
}

static void test_masks_stay_off_the_strobes() {
    TEST_ASSERT_EQUAL_HEX8(0x3F, kMaskD);  // PD0–PD5 only: PD6 unused, PD7 VREF
    TEST_ASSERT_EQUAL_HEX8(0x0C, kMaskF);  // PF2, PF3 only
    TEST_ASSERT_EQUAL_HEX8(0, kMaskF & bv(kWr.bit));    // ~WR is PF4
    TEST_ASSERT_EQUAL_HEX8(0, kMaskF & bv(kMode.bit));  // MODE is PF5
    for (uint16_t v = 0; v < 256; ++v) {
        const PortBits pb = to_ports(static_cast<uint8_t>(v));
        TEST_ASSERT_EQUAL_HEX8(0, pb.d & static_cast<uint8_t>(~kMaskD));
        TEST_ASSERT_EQUAL_HEX8(0, pb.f & static_cast<uint8_t>(~kMaskF));
    }
}

static void test_reading_ignores_other_port_bits() {
    // ~WR and MODE high on PORTF, PD6/PD7 high: the byte read is unchanged.
    const PortBits pb = to_ports(0xA5);
    TEST_ASSERT_EQUAL_HEX8(0xA5, from_ports(pb.d | 0xC0, pb.f | 0x30));
}

static void test_fast_mapping_equals_the_table() {
    // The bus uses the shift-and-mask forms (vdp-demos); they must agree with kData for every byte,
    // and reading must ignore the strobe and spare bits just the same.
    TEST_ASSERT_TRUE(fast_mapping_matches());
    for (uint16_t v = 0; v < 256; ++v) {
        const PortBits slow = to_ports(static_cast<uint8_t>(v)), fast = to_ports_fast(static_cast<uint8_t>(v));
        TEST_ASSERT_EQUAL_HEX8(slow.d, fast.d);
        TEST_ASSERT_EQUAL_HEX8(slow.f, fast.f);
        TEST_ASSERT_EQUAL_HEX8(v, from_ports_fast(fast.d | 0xC0, fast.f | 0x30));
    }
}

static void test_twins_and_strobes_are_not_data_pins() {
    const Pin others[] = {kTwinA4, kTwinA5, kRes, kMode, kInt, kRd, kWr};
    for (const Pin& o : others) {
        for (const Pin& d : kData) TEST_ASSERT_FALSE(o.port == d.port && o.bit == d.bit);
    }
    TEST_ASSERT_TRUE(kTwinA4.port == Port::A && kTwinA4.bit == 2);
    TEST_ASSERT_TRUE(kTwinA5.port == Port::A && kTwinA5.bit == 3);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_single_bits_reach_the_right_pins);
    RUN_TEST(test_every_byte_round_trips);
    RUN_TEST(test_masks_stay_off_the_strobes);
    RUN_TEST(test_reading_ignores_other_port_bits);
    RUN_TEST(test_fast_mapping_equals_the_table);
    RUN_TEST(test_twins_and_strobes_are_not_data_pins);
    return UNITY_END();
}
