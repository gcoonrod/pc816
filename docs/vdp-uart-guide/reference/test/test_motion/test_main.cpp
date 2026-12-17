// The motion reel on the host (OpenSpec change demo-motion): determinism, the frame budget, and what
// each scene must show, checked against a model of the VDP's VRAM and registers.
#include <unity.h>

#include <stdio.h>
#include <string.h>

#include "vdp_demo_motion.h"

using namespace vdp;
using namespace vdp::demo::motion;

void setUp() {}
void tearDown() {}

// A model of the VDP as the reel drives it, which also counts the work of each update.
struct ModelPort {
    uint8_t vram[0x4000] = {};
    uint8_t regs[8] = {};
    uint16_t ptr = 0;
    uint8_t status = 0x80;  // what frame() returns: F, and nothing else (the host can't see 5S or C)
    // Counts since reset().
    uint32_t vram_bytes = 0, blank_bytes = 0, ctrl_bytes = 0;
    uint32_t reg_mask = 0;  // bit r: register r was written
    uint16_t lo = 0xFFFF, hi = 0;  // VRAM address range written
    uint32_t frames = 0;

    void reset() {
        vram_bytes = blank_bytes = ctrl_bytes = 0;
        reg_mask = 0;
        lo = 0xFFFF;
        hi = 0;
    }
    bool blanked() const { return !(regs[1] & proto::kR1_Enable); }
    void reg(uint8_t r, uint8_t v) {
        regs[r & 7] = v;
        reg_mask |= 1u << (r & 7);
        ctrl_bytes += 2;
    }
    void addr(uint16_t a) {
        ptr = a & 0x3FFF;
        ctrl_bytes += 2;
    }
    void data(uint8_t b) {
        if (ptr < lo) lo = ptr;
        if (ptr > hi) hi = ptr;
        vram[ptr] = b;
        ptr = (ptr + 1) & 0x3FFF;
        if (blanked()) ++blank_bytes;
        else ++vram_bytes;
    }
    uint8_t frame() {
        // Regression (bench, 2026-11-24): without IE the VDP never drives ~INT, so on the board every
        // frame() waited out its 50 ms timeout and the reel ran three times too slowly.
        TEST_ASSERT_TRUE_MESSAGE(regs[1] & proto::kR1_IE, "frame() with IE clear: ~INT never comes");
        ++frames;
        return status;
    }
    uint32_t now_us() const { return 0; }
    bool stop() const { return false; }

    // Modelled time (design D6): 2 µs per control byte and per byte while blanked; with the display on,
    // 2 µs for the first 2,000 VRAM bytes after a frame end (the retrace window) and 9.3 µs after that.
    double model_us() const {
        const uint32_t fast = vram_bytes < 2000 ? vram_bytes : 2000;
        return 2.0 * (ctrl_bytes + blank_bytes + fast) + 9.3 * (vram_bytes - fast);
    }
    uint32_t hash() const {
        uint32_t h = 2166136261u;
        for (uint8_t r : regs) h = (h ^ r) * 16777619u;
        for (uint16_t i = 0; i < 0x4000; ++i) h = (h ^ vram[i]) * 16777619u;
        return h;
    }
};

// Runs scene i the way Reel::play does, calling `check` after each update (before its frame ends).
template <class F>
static void run_scene(Reel<ModelPort>& reel, ModelPort& port, uint8_t i, F check) {
    const SceneInfo s = scene_info(i);
    port.reset();
    reel.setup(i);
    char msg[64];
    snprintf(msg, sizeof msg, "%s.%s setup %.0f us", s.part, s.name, port.model_us());
    TEST_ASSERT_TRUE_MESSAGE(port.model_us() <= 100000, msg);
    for (uint16_t n = 0; n < s.frames; n = static_cast<uint16_t>(n + s.cadence)) {
        port.reset();
        reel.update(i, n);
        check(n);
        for (uint8_t c = 0; c < s.cadence; ++c) port.frame();
    }
}

static ModelPort g_port;  // 32 KB: too big for the stack

static void test_scene_table() {
    uint32_t total = 0;
    for (uint8_t i = 0; i < kSceneCount; ++i) {
        const SceneInfo s = scene_info(i);
        TEST_ASSERT_TRUE(s.frames <= 900);  // 15 s or less: inside the 30 s GIF limit for clips
        TEST_ASSERT_TRUE(s.cadence == 1 || s.cadence == 2);
        TEST_ASSERT_EQUAL(0, s.frames % s.cadence);
        total += s.frames;
    }
    TEST_ASSERT_TRUE(total <= 3 * 60 * 60);  // one pass, at most 3 minutes
    // Each part opens with its caption.
    TEST_ASSERT_EQUAL_STRING("caption", scene_info(kSpritesCap).name);
    TEST_ASSERT_EQUAL_STRING("caption", scene_info(kMultiCap).name);
    TEST_ASSERT_EQUAL_STRING("caption", scene_info(kTilesCap).name);
}

static void test_every_update_fits_its_budget() {
    Reel<ModelPort> reel(g_port);
    for (uint8_t i = 0; i < kSceneCount; ++i) {
        const SceneInfo s = scene_info(i);
        double worst = 0;
        run_scene(reel, g_port, i, [&](uint16_t) {
            if (g_port.model_us() > worst) worst = g_port.model_us();
        });
        char msg[80];
        snprintf(msg, sizeof msg, "%s.%s: worst update %.0f us, budget %.0f us", s.part, s.name, worst,
                 0.9 * s.cadence * kFrameUs);
        TEST_ASSERT_TRUE_MESSAGE(worst <= 0.9 * s.cadence * kFrameUs, msg);
    }
}

static void test_the_reel_is_deterministic() {
    static uint32_t first[8000];
    uint16_t count = 0;
    for (int pass = 0; pass < 2; ++pass) {
        memset(&g_port, 0, sizeof g_port);
        g_port.status = 0x80;
        Reel<ModelPort> reel(g_port);
        uint16_t k = 0;
        for (uint8_t i = 0; i < kSceneCount; ++i)
            run_scene(reel, g_port, i, [&](uint16_t) {
                const uint32_t h = g_port.hash();
                if (pass == 0) first[k] = h;
                else TEST_ASSERT_EQUAL_HEX32(first[k], h);
                ++k;
            });
        if (pass == 0) count = k;
        else TEST_ASSERT_EQUAL(count, k);
    }
    TEST_ASSERT_TRUE(count > 4000);
}

static void test_play_draws_every_scene_and_markers() {
    memset(&g_port, 0, sizeof g_port);
    g_port.status = 0x80;
    Reel<ModelPort> reel(g_port);
    static uint8_t seen[kSceneCount];
    memset(seen, 0, sizeof seen);
    const Stats st = reel.play(0, kSceneCount - 1, [](void*, uint8_t s) { ++seen[s]; }, nullptr);
    for (uint8_t i = 0; i < kSceneCount; ++i) TEST_ASSERT_EQUAL(1, seen[i]);
    TEST_ASSERT_FALSE(st.stopped);
    uint32_t frames = 0;
    for (uint8_t i = 0; i < kSceneCount; ++i) frames += scene_info(i).frames;
    TEST_ASSERT_EQUAL(frames, g_port.frames);
}

// Sprite helpers: decode the attribute table (DM Figure 2-19).
struct Spr {
    int16_t x, y;
    uint8_t name, colour;
};
static uint8_t sprites(const ModelPort& p, Spr* out) {
    const uint16_t sa = static_cast<uint16_t>((p.regs[5] & 0x7F) * 0x80);
    uint8_t n = 0;
    for (uint8_t i = 0; i < 32; ++i) {
        const uint8_t* a = p.vram + sa + i * 4;
        if (a[0] == 0xD0) break;
        const int16_t y = a[0] >= 0xE1 ? a[0] - 255 : a[0] + 1;
        const int16_t x = (a[3] & 0x80) ? a[1] - 32 : a[1];
        out[n++] = {x, y, a[2], static_cast<uint8_t>(a[3] & 15)};
    }
    return n;
}
static uint8_t sprite_size(const ModelPort& p) {
    return static_cast<uint8_t>(((p.regs[1] & proto::kR1_Size) ? 16 : 8) * ((p.regs[1] & proto::kR1_Mag) ? 2 : 1));
}

static void test_orbit_never_puts_five_on_a_line() {
    Reel<ModelPort> reel(g_port);
    run_scene(reel, g_port, kOrbit, [&](uint16_t n) {
        Spr s[32];
        TEST_ASSERT_EQUAL(32, sprites(g_port, s));
        const uint8_t size = sprite_size(g_port);
        for (int16_t line = 0; line < 192; ++line) {
            uint8_t on = 0;
            for (const Spr& sp : s)
                if (sp.y <= line && line < sp.y + size) ++on;
            char msg[48];
            snprintf(msg, sizeof msg, "frame %u line %d: %u sprites", n, line, on);
            TEST_ASSERT_TRUE_MESSAGE(on <= 4, msg);
        }
    });
}

static void test_five_shows_every_sprite_four_frames_in_eight() {
    Reel<ModelPort> reel(g_port);
    static uint8_t shown[480][8];  // [frame][sprite id]: among the first 4 in table order
    run_scene(reel, g_port, kFive, [&](uint16_t n) {
        Spr s[8];
        TEST_ASSERT_EQUAL(8, sprites(g_port, s));
        for (uint8_t slot = 0; slot < 8; ++slot) {
            const uint8_t id = static_cast<uint8_t>((s[slot].x - 12) / 30);
            shown[n][id] = slot < 4;
        }
    });
    for (uint16_t n = 0; n + 8 <= 480; ++n)
        for (uint8_t id = 0; id < 8; ++id) {
            uint8_t count = 0;
            for (uint8_t k = 0; k < 8; ++k) count += shown[n + k][id];
            TEST_ASSERT_EQUAL(4, count);  // and never shown only on alternate frames:
            TEST_ASSERT_FALSE(shown[n][id] != shown[n + 1][id] && shown[n + 1][id] != shown[n + 2][id] &&
                              shown[n + 2][id] != shown[n + 3][id]);
        }
}

static void test_the_transparent_sprite_crosses_the_others() {
    Reel<ModelPort> reel(g_port);
    bool overlapped = false;
    run_scene(reel, g_port, kPriority, [&](uint16_t n) {
        if (n < 240) return;
        Spr s[4];
        sprites(g_port, s);
        TEST_ASSERT_EQUAL(0, s[0].colour);  // sprite 0 is transparent in the second half
        const int16_t size = sprite_size(g_port);
        for (uint8_t k = 1; k < 4; ++k)
            if (s[0].x < s[k].x + size && s[k].x < s[0].x + size && s[0].y < s[k].y + size && s[k].y < s[0].y + size)
                overlapped = true;
    });
    TEST_ASSERT_TRUE(overlapped);
}

static void test_multicolor_scenes_write_the_whole_screen() {
    Reel<ModelPort> reel(g_port);
    static const uint8_t kMulti[] = {kFire, kPlasma, kLife};
    for (uint8_t i : kMulti)
        run_scene(reel, g_port, i, [&](uint16_t) {
            TEST_ASSERT_EQUAL(1536, g_port.vram_bytes);
            TEST_ASSERT_EQUAL_HEX16(0x0000, g_port.lo);
            TEST_ASSERT_EQUAL_HEX16(0x05FF, g_port.hi);
            for (uint16_t k = 0; k < 1536; ++k) {  // no transparent blocks: every colour is drawn
                TEST_ASSERT_NOT_EQUAL(0, g_port.vram[k] >> 4);
                TEST_ASSERT_NOT_EQUAL(0, g_port.vram[k] & 15);
            }
        });
}

static void set_cell(uint8_t* g, uint8_t x, uint8_t y) { g[y * 8 + (x >> 3)] |= static_cast<uint8_t>(0x80 >> (x & 7)); }
static uint16_t population(const uint8_t* g) {
    uint16_t n = 0;
    for (uint16_t i = 0; i < 384; ++i)
        for (uint8_t b = 0; b < 8; ++b) n += (g[i] >> b) & 1;
    return n;
}

static void test_life_follows_conways_rules() {
    uint8_t a[384] = {}, b[384] = {};
    set_cell(a, 10, 10), set_cell(a, 11, 10), set_cell(a, 12, 10);  // a blinker
    life_step(a, b);
    TEST_ASSERT_EQUAL(3, population(b));
    TEST_ASSERT_TRUE(life_get(b, 11, 9) && life_get(b, 11, 10) && life_get(b, 11, 11));
    life_step(b, a);
    TEST_ASSERT_TRUE(life_get(a, 10, 10) && life_get(a, 11, 10) && life_get(a, 12, 10));
    memset(a, 0, sizeof a);  // a glider, across the wrap: back where it started, moved (1, 1), after 4
    set_cell(a, 63, 46), set_cell(a, 0, 47), set_cell(a, 62, 0), set_cell(a, 63, 0), set_cell(a, 0, 0);
    uint8_t c[384];
    memcpy(c, a, sizeof c);
    for (int g = 0; g < 2; ++g) {
        life_step(c, b);
        life_step(b, c);
    }
    TEST_ASSERT_EQUAL(5, population(c));
    for (int8_t y = 0; y < 48; ++y)
        for (int8_t x = 0; x < 64; ++x)
            TEST_ASSERT_EQUAL(life_get(a, x, y), life_get(c, static_cast<int8_t>(x + 1), static_cast<int8_t>(y + 1)));
}

static void test_flip_writes_only_r4_and_cycle_only_the_colour_table() {
    Reel<ModelPort> reel(g_port);
    run_scene(reel, g_port, kFlip, [&](uint16_t) {
        TEST_ASSERT_EQUAL(0, g_port.vram_bytes + g_port.blank_bytes);
        TEST_ASSERT_TRUE(g_port.reg_mask == 0 || g_port.reg_mask == (1u << 4));
    });
    run_scene(reel, g_port, kCycle, [&](uint16_t) {
        TEST_ASSERT_EQUAL(32, g_port.vram_bytes);
        TEST_ASSERT_EQUAL_HEX16(kTileColours, g_port.lo);
        TEST_ASSERT_EQUAL_HEX16(kTileColours + 31, g_port.hi);
        TEST_ASSERT_EQUAL(0, g_port.reg_mask);
    });
}

// The near band's pixels in one tile row (Graphics I: names at R2 x 400, patterns at R4 x 800).
static void row_pixels(const ModelPort& p, uint8_t tile_row, uint8_t line, uint8_t* px) {
    const uint16_t nb = static_cast<uint16_t>((p.regs[2] & 15) * 0x400), pb = static_cast<uint16_t>((p.regs[4] & 7) * 0x800);
    for (uint8_t c = 0; c < 32; ++c) {
        const uint8_t bits = p.vram[pb + p.vram[nb + tile_row * 32 + c] * 8 + line];
        for (uint8_t b = 0; b < 8; ++b) px[c * 8 + b] = (bits >> (7 - b)) & 1;
    }
}

static void test_scroll_moves_one_pixel_a_frame() {
    Reel<ModelPort> reel(g_port);
    static uint8_t prev[12][8][256];
    bool have = false;
    uint16_t checked = 0;
    run_scene(reel, g_port, kScroll, [&](uint16_t n) {
        uint8_t now[12][8][256];
        for (uint8_t r = 0; r < 12; ++r)
            for (uint8_t l = 0; l < 8; ++l) row_pixels(g_port, static_cast<uint8_t>(12 + r), l, now[r][l]);
        if (have && n < 40) {
            for (uint8_t r = 0; r < 12; ++r)
                for (uint8_t l = 0; l < 8; ++l)
                    for (uint16_t x = 0; x < 255; ++x) TEST_ASSERT_EQUAL(prev[r][l][x + 1], now[r][l][x]);
            ++checked;
        }
        memcpy(prev, now, sizeof prev);
        have = true;
    });
    TEST_ASSERT_TRUE(checked > 30);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_scene_table);
    RUN_TEST(test_every_update_fits_its_budget);
    RUN_TEST(test_the_reel_is_deterministic);
    RUN_TEST(test_play_draws_every_scene_and_markers);
    RUN_TEST(test_orbit_never_puts_five_on_a_line);
    RUN_TEST(test_five_shows_every_sprite_four_frames_in_eight);
    RUN_TEST(test_the_transparent_sprite_crosses_the_others);
    RUN_TEST(test_multicolor_scenes_write_the_whole_screen);
    RUN_TEST(test_life_follows_conways_rules);
    RUN_TEST(test_flip_writes_only_r4_and_cycle_only_the_colour_table);
    RUN_TEST(test_scroll_moves_one_pixel_a_frame);
    return UNITY_END();
}
