// The `demo crawl` drawing code and its generated tables (OpenSpec change vdp-demos).
//
// The demo draws through a fake Port into a model VRAM. Every crawl byte is checked against a
// reference written straight from the tables, pixel by pixel, without the scaler or the row cache.
#include <stdio.h>
#include <string.h>
#include <unity.h>

#include "vdp_demo_crawl.h"

using namespace vdp;

void setUp() {}
void tearDown() {}

namespace {

struct FakePort {
    uint8_t vram[0x4000];
    uint8_t regs[8];
    uint16_t ptr = 0;
    uint32_t t = 0;
    uint32_t frames = 0;
    uint32_t writes = 0;

    FakePort() {
        memset(vram, 0xA5, sizeof vram);  // not what the demo writes, so missed bytes show
        memset(regs, 0, sizeof regs);
    }
    void reg(uint8_t r, uint8_t v) { regs[r & 7] = v; }
    void addr(uint16_t a) { ptr = a & 0x3FFF; }
    void data(uint8_t b) {
        vram[ptr] = b;
        ptr = (ptr + 1) & 0x3FFF;
        ++writes;
    }
    void frame() {
        t += 16688;
        ++frames;
    }
    uint32_t now_us() const { return t; }
    bool stop() const { return false; }
};

bool src_pixel(int16_t row, int16_t col) {
    if (row < 0 || row >= crawl::kSrcRows || col < 0 || col >= crawl::kSrcWidth) return false;
    return crawl::kSrc[row * crawl::kSrcBytes + col / 8] & (0x80 >> (col % 8));
}

bool star_at(uint8_t x, uint8_t y) {
    for (uint8_t i = 0; i < crawl::kStars; ++i)
        if (crawl::kStarX[i] == x && crawl::kStarY[i] == y) return true;
    return false;
}

// The crawl row y's pattern bit at screen x, from the tables alone.
bool crawl_pixel(int32_t scroll_q8, uint8_t y, uint8_t x, uint8_t c0) {
    const uint8_t i = y - crawl::kTop;
    const int16_t first = static_cast<int16_t>((scroll_q8 - crawl::kDepth[i]) >> 8);
    const uint8_t n = crawl::kFlags[i] & crawl::kOrMask;
    const bool dilate = crawl::kFlags[i] & crawl::kDilate;
    const uint16_t u = static_cast<uint16_t>(crawl::kU0[i] + (x - c0 * 8) * crawl::kDu[i]);
    const int16_t col = static_cast<int16_t>((u >> 8) - (scaler::kCentre - crawl::kSrcWidth / 2));
    bool on = false;
    for (uint8_t k = 0; k < n; ++k) {
        // Dilation widens strokes within the source's width: it doesn't spill past its right edge.
        on = on || src_pixel(first + k, col) || (dilate && col < crawl::kSrcWidth && src_pixel(first + k, col - 1));
    }
    const bool masked = crawl::kMask[i] & (0x80 >> (x % 8));
    return (on && masked) || star_at(x, y);
}

}  // namespace

static void test_tables_fit_the_screen() {
    TEST_ASSERT_EQUAL_UINT8(192 - crawl::kTop, crawl::kRows);
    TEST_ASSERT_EQUAL_UINT8(crawl::kTop / 8, crawl::kTileRow0);
    TEST_ASSERT_EQUAL_UINT8(24 - crawl::kTileRow0, crawl::kTileRows);
    TEST_ASSERT_EQUAL_UINT16(crawl::kSrcBytes * 8, crawl::kSrcWidth);
    for (uint8_t t = 0; t < crawl::kTileRows; ++t) {
        TEST_ASSERT_TRUE(crawl::kSpanC0[t] <= crawl::kSpanC1[t]);
        TEST_ASSERT_TRUE(crawl::kSpanC1[t] <= 31);
    }
    for (uint8_t i = 0; i < crawl::kRows; ++i) {
        const uint8_t n = crawl::kFlags[i] & crawl::kOrMask;
        TEST_ASSERT_TRUE(n >= 1 && n <= 4);
        // Every sample of the span stays inside the 256-entry row, so none wraps round.
        const uint8_t t = (crawl::kTop + i) / 8 - crawl::kTileRow0;
        const uint32_t last = crawl::kU0[i] + ((crawl::kSpanC1[t] - crawl::kSpanC0[t] + 1u) * 8 - 1) * crawl::kDu[i];
        TEST_ASSERT_TRUE(last < 256u * 256u);
    }
}

static void test_perspective_recedes() {
    // Further up the screen: further into the text, smaller across, and never brighter.
    for (uint8_t i = 1; i < crawl::kRows; ++i) {
        TEST_ASSERT_TRUE(crawl::kDepth[i] < crawl::kDepth[i - 1]);
        TEST_ASSERT_TRUE(crawl::kDu[i] <= crawl::kDu[i - 1]);
    }
    TEST_ASSERT_EQUAL_UINT16(0, crawl::kDepth[crawl::kRows - 1]);  // the bottom row shows the scroll row
}

static void test_stars_one_per_byte_and_sorted() {
    // Drawing order: tile row, then column, then line (TileStars relies on it).
    auto order = [](uint8_t i) { return (crawl::kStarY[i] / 8) * 256 + (crawl::kStarX[i] / 8) * 8 + crawl::kStarY[i] % 8; };
    uint8_t per_row[24] = {};
    for (uint8_t i = 0; i < crawl::kStars; ++i) {
        TEST_ASSERT_TRUE(crawl::kStarY[i] < 192);
        if (i) TEST_ASSERT_TRUE(order(i - 1) < order(i));
        TEST_ASSERT_TRUE(++per_row[crawl::kStarY[i] / 8] <= crawl::kMaxStarsPerTileRow);
        for (uint8_t j = 0; j < i; ++j)
            TEST_ASSERT_FALSE(crawl::kStarY[i] == crawl::kStarY[j] && crawl::kStarX[i] / 8 == crawl::kStarX[j] / 8);
    }
}

static void test_sample8_steps_through_an_unpacked_row() {
    static uint8_t buf[scaler::kBuf];
    memset(buf, 0, sizeof buf);
    const uint8_t packed[2] = {0xA5, 0x0F};
    scaler::unpack(buf, 100, packed, 2);
    uint16_t u = 100 * 256;
    TEST_ASSERT_EQUAL_HEX8(0xA5, scaler::sample8(buf, u, 256));  // 1:1
    TEST_ASSERT_EQUAL_HEX8(0x0F, scaler::sample8(buf, u, 256));
    TEST_ASSERT_EQUAL_UINT16(116 * 256, u);
    u = 100 * 256;
    TEST_ASSERT_EQUAL_HEX8(0xCC, scaler::sample8(buf, u, 128));  // 2x: each pixel twice (1010 -> 11001100)
    u = 100 * 256;
    TEST_ASSERT_EQUAL_HEX8(0xC3, scaler::sample8(buf, u, 512));  // 1/2: pixels 0, 2, .. 14 of A5 0F
}

static void test_dilate_and_or_rows() {
    uint8_t acc[3] = {0x81, 0x00, 0x01};
    scaler::dilate(acc, 3);
    TEST_ASSERT_EQUAL_HEX8(0xC1, acc[0]);
    TEST_ASSERT_EQUAL_HEX8(0x80, acc[1]);  // carried across the byte boundary
    TEST_ASSERT_EQUAL_HEX8(0x01, acc[2]);
    static const uint8_t rows[3 * 2] = {0x01, 0x00, 0x10, 0x00, 0x00, 0x80};
    uint8_t out[2];
    TEST_ASSERT_TRUE(scaler::or_rows(out, rows, 2, 0, 2, 3));
    TEST_ASSERT_EQUAL_HEX8(0x11, out[0]);
    TEST_ASSERT_TRUE(scaler::or_rows(out, rows, 2, -1, 2, 3));  // row -1 doesn't exist: just row 0
    TEST_ASSERT_EQUAL_HEX8(0x01, out[0]);
    TEST_ASSERT_FALSE(scaler::or_rows(out, rows, 2, 3, 2, 3));  // past the end: blank
}

static void check_still(int32_t scroll_q8) {
    static FakePort port;
    port = FakePort();
    demo::Crawl<FakePort> crawl(port);
    crawl.still(scroll_q8);
    TEST_ASSERT_EQUAL_HEX8(bitmap::kR1On, port.regs[1]);
    for (uint8_t t = 0; t < crawl::kTileRows; ++t) {
        const uint8_t tr = crawl::kTileRow0 + t, c0 = crawl::kSpanC0[t], c1 = crawl::kSpanC1[t];
        for (uint8_t c = c0; c <= c1; ++c) {
            for (uint8_t l = 0; l < 8; ++l) {
                const uint8_t y = tr * 8 + l;
                uint8_t want = 0;
                for (uint8_t b = 0; b < 8; ++b)
                    if (crawl_pixel(scroll_q8, y, c * 8 + b, c0)) want |= 0x80 >> b;
                char msg[64];
                snprintf(msg, sizeof msg, "scroll %ld, row %u, column %u", static_cast<long>(scroll_q8 >> 8), y, c);
                TEST_ASSERT_EQUAL_HEX8_MESSAGE(want, port.vram[bitmap::kPatterns + bitmap::tile_offset(tr, c) + l], msg);
                TEST_ASSERT_EQUAL_HEX8_MESSAGE(crawl::kColour[y - crawl::kTop],
                                               port.vram[bitmap::kColours + bitmap::tile_offset(tr, c) + l], msg);
            }
        }
    }
}

static void test_crawl_matches_the_reference() {
    static const int32_t kScrolls[] = {-2, 0, 37, 150, 299, 420, 510};
    for (int32_t s : kScrolls) check_still(s * 256 + 77);
}

static void test_screen_setup() {
    static FakePort port;
    port = FakePort();
    demo::Crawl<FakePort> crawl(port);
    crawl.still(0);
    for (uint8_t r = 0; r < 8; ++r)
        if (r != 1) TEST_ASSERT_EQUAL_HEX8(bitmap::kRegs[r], port.regs[r]);
    for (uint16_t i = 0; i < 768; ++i) TEST_ASSERT_EQUAL_HEX8(i & 0xFF, port.vram[bitmap::kNames + i]);
    TEST_ASSERT_EQUAL_HEX8(bitmap::kSpriteEnd, port.vram[bitmap::kSpriteAttr]);
    // Stars outside the crawl keep their own colour; every star pixel is set.
    for (uint8_t i = 0; i < crawl::kStars; ++i) {
        const uint8_t x = crawl::kStarX[i], y = crawl::kStarY[i];
        TEST_ASSERT_TRUE(port.vram[bitmap::kPatterns + bitmap::pixel_offset(x, y)] & bitmap::pixel_bit(x));
        const uint8_t tr = y / 8, c = x / 8;
        const bool in_crawl = tr >= crawl::kTileRow0 && c >= crawl::kSpanC0[tr - crawl::kTileRow0] &&
                              c <= crawl::kSpanC1[tr - crawl::kTileRow0];
        if (!in_crawl) TEST_ASSERT_EQUAL_HEX8(crawl::kStarColour[i], port.vram[bitmap::kColours + bitmap::pixel_offset(x, y)]);
    }
}

static void test_whole_demo_runs_to_the_end() {
    static FakePort port;
    port = FakePort();
    demo::Crawl<FakePort> crawl(port);
    const demo::Stats s = crawl.run();
    TEST_ASSERT_FALSE(s.stopped);
    TEST_ASSERT_TRUE(s.updates > 100);
    // At the end the crawl has passed: its tiles hold nothing but stars.
    for (uint8_t t = 0; t < crawl::kTileRows; ++t) {
        const uint8_t tr = crawl::kTileRow0 + t;
        for (uint8_t c = crawl::kSpanC0[t]; c <= crawl::kSpanC1[t]; ++c)
            for (uint8_t l = 0; l < 8; ++l) {
                const uint8_t v = port.vram[bitmap::kPatterns + bitmap::tile_offset(tr, c) + l];
                for (uint8_t b = 0; b < 8; ++b)
                    if (v & (0x80 >> b)) TEST_ASSERT_TRUE(star_at(c * 8 + b, tr * 8 + l));
            }
    }
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_tables_fit_the_screen);
    RUN_TEST(test_perspective_recedes);
    RUN_TEST(test_stars_one_per_byte_and_sorted);
    RUN_TEST(test_sample8_steps_through_an_unpacked_row);
    RUN_TEST(test_dilate_and_or_rows);
    RUN_TEST(test_crawl_matches_the_reference);
    RUN_TEST(test_screen_setup);
    RUN_TEST(test_whole_demo_runs_to_the_end);
    return UNITY_END();
}
