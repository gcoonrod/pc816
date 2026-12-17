// The motion reel (OpenSpec change demo-motion): sprites, Multicolor and Graphics I tricks, each part
// opened by a text caption, paced by frame number so the board and the host preview draw identical
// frames. Portable: written against the demos' Port (vdp_demo_crawl.h), whose frame() here returns the
// status flags seen since the previous call (demo-motion design D4).
//
// References: DM = TMS9918A data manual (Nov 1982); PG = Programmer's Guide (SPPU004).
#pragma once

#include <stdint.h>
#include <string.h>

#include "vdp_pgm.h"
#include "vdp_protocol.h"
#include "vdp_text.h"

namespace vdp {
namespace demo {
namespace motion {

constexpr uint32_t kFrameUs = 16688;  // 342 x 262 pixel clocks at XTAL/2 (DM Table 3-3 p. 3-8, §3.6)

// ------------------------------------------------------------------------------------- the scenes

enum : uint8_t {
    kTitle, kSpritesCap, kOrbit, kSizes, kPriority, kEarlyClock, kFive,
    kMultiCap, kFire, kPlasma, kLife,
    kTilesCap, kCycle, kWater, kFlip, kScroll,
    kEnd, kSceneCount
};  // fmt: skip

struct SceneInfo {
    char part[11];
    char name[12];
    uint16_t frames;  // length in frames (60 a second); every scene is 15 s or less
    uint8_t cadence;  // frames per update
};

constexpr SceneInfo kScenes[kSceneCount] VDP_PROGMEM = {
    {"title", "card", 180, 1},
    {"sprites", "caption", 180, 1},
    {"sprites", "orbit", 600, 1},
    {"sprites", "sizes", 480, 1},
    {"sprites", "priority", 480, 1},
    {"sprites", "early-clock", 360, 1},
    {"sprites", "five", 480, 1},
    {"multicolor", "caption", 180, 1},
    {"multicolor", "fire", 600, 2},
    {"multicolor", "plasma", 600, 2},
    {"multicolor", "life", 600, 2},
    {"tiles", "caption", 180, 1},
    {"tiles", "cycle", 480, 1},
    {"tiles", "water", 480, 1},
    {"tiles", "flip", 480, 1},
    {"tiles", "scroll", 600, 1},
    {"end", "card", 180, 1},
};

inline SceneInfo scene_info(uint8_t i) {
    SceneInfo s;
    vdp_pgm_copy(&s, &kScenes[i], sizeof s);
    return s;
}

// The scenes `which` names: "" all, "<part>", or "<part>.<scene>" (the console's `demo motion` and the
// host preview). False if none match.
inline bool find_scenes(const char* which, uint8_t& first, uint8_t& last) {
    if (!*which) {
        first = 0;
        last = kSceneCount - 1;
        return true;
    }
    bool found = false;
    for (uint8_t i = 0; i < kSceneCount; ++i) {
        const SceneInfo s = scene_info(i);
        const size_t lp = strlen(s.part);
        const bool part_only = !strcmp(which, s.part);
        const bool exact = !strncmp(which, s.part, lp) && which[lp] == '.' && !strcmp(which + lp + 1, s.name);
        if (part_only || exact) {
            if (!found) first = i;
            last = i;
            found = true;
        }
    }
    return found;
}

// 128 + 127.5 sin(2 pi i / 256), rounded (generated with Python's math.sin).
constexpr uint8_t kSin[256] VDP_PROGMEM = {
    128, 131, 134, 137, 140, 143, 146, 149, 152, 155, 158, 162, 165, 167, 170, 173,
    176, 179, 182, 185, 188, 190, 193, 196, 198, 201, 203, 206, 208, 211, 213, 215,
    218, 220, 222, 224, 226, 228, 230, 232, 234, 235, 237, 238, 240, 241, 243, 244,
    245, 246, 248, 249, 250, 250, 251, 252, 253, 253, 254, 254, 254, 255, 255, 255,
    255, 255, 255, 255, 254, 254, 254, 253, 253, 252, 251, 250, 250, 249, 248, 246,
    245, 244, 243, 241, 240, 238, 237, 235, 234, 232, 230, 228, 226, 224, 222, 220,
    218, 215, 213, 211, 208, 206, 203, 201, 198, 196, 193, 190, 188, 185, 182, 179,
    176, 173, 170, 167, 165, 162, 158, 155, 152, 149, 146, 143, 140, 137, 134, 131,
    128, 124, 121, 118, 115, 112, 109, 106, 103, 100,  97,  93,  90,  88,  85,  82,
     79,  76,  73,  70,  67,  65,  62,  59,  57,  54,  52,  49,  47,  44,  42,  40,
     37,  35,  33,  31,  29,  27,  25,  23,  21,  20,  18,  17,  15,  14,  12,  11,
     10,   9,   7,   6,   5,   5,   4,   3,   2,   2,   1,   1,   1,   0,   0,   0,
      0,   0,   0,   0,   1,   1,   1,   2,   2,   3,   4,   5,   5,   6,   7,   9,
     10,  11,  12,  14,  15,  17,  18,  20,  21,  23,  25,  27,  29,  31,  33,  35,
     37,  40,  42,  44,  47,  49,  52,  54,  57,  59,  62,  65,  67,  70,  73,  76,
     79,  82,  85,  88,  90,  93,  97, 100, 103, 106, 109, 112, 115, 118, 121, 124
};

inline uint8_t sin8(uint8_t i) { return vdp_pgm_byte(&kSin[i]); }

// A small deterministic generator (xorshift16): every scene's randomness comes from fixed seeds.
struct Rng {
    uint16_t s;
    explicit Rng(uint16_t seed) : s(seed ? seed : 1) {}
    uint16_t next() {
        s ^= static_cast<uint16_t>(s << 7);
        s ^= static_cast<uint16_t>(s >> 9);
        s ^= static_cast<uint16_t>(s << 8);
        return s;
    }
};

// Shared work memory: sprite attributes, the fire's heat field, Life's cells. One scene at a time.
constexpr uint16_t kWorkBytes = 64 * 50;
inline uint8_t g_work[kWorkBytes];

// --------------------------------------------------------------------------------------- captions

// Each part opens with one (text mode, white on dark blue: R7 = F4, 0.60 apart in TI luminance,
// DM Table 2-3 p. 2-17). Lines are separated by '\n'; the first is the title.
constexpr char kCapTitle[] VDP_PROGMEM =
    "TMS9118 VDP DEV KIT\n\nrev 1.0: the motion reel\n\nsprites - multicolor - tiles";
constexpr char kCapSprites[] VDP_PROGMEM =
    "SPRITES\n\n32 hardware sprites, 4 to a line\nsizes 8 and 16, magnified x2\npriority, early clock, collision";
constexpr char kCapMulti[] VDP_PROGMEM =
    "MULTICOLOR\n\n64 x 48 blocks, 15 colours\nthe whole screen redrawn\n30 times a second";
constexpr char kCapTiles[] VDP_PROGMEM =
    "TILES AND TABLES\n\nGraphics I: 32 colour groups\ncolour table, pattern and\nregister tricks";
constexpr char kCapEnd[] VDP_PROGMEM =
    "TMS9118\n\n16 KB of VRAM, 15 colours, 32 sprites\ndriven by an Arduino Nano Every\n\n(the reel starts again)";

// Register sets (DM pp. 2-5 to 2-7; PG Tables 6-1, 6-3, 6-4). R1 is written last, by show().
// IE must stay set: Port::frame() waits for ~INT, which the VDP only drives with IE = 1 (DM §2.1.6 p. 2-5).
constexpr uint8_t kR1Base = proto::kR1_16K | proto::kR1_Enable | proto::kR1_IE;
constexpr uint8_t kTextRegs[8] = {0x00, kR1Base | proto::kR1_M1, 0x02, 0x00, 0x00, 0x36, 0x00, 0xF4};
// Graphics I for the sprites: names 1800, colours 2000, patterns 0000, sprite attributes 1B00, sprite
// patterns 3800.
constexpr uint8_t kSpriteRegs[8] = {0x00, kR1Base, 0x06, 0x80, 0x00, 0x36, 0x07, 0x01};
// Multicolor: names 0800, patterns 0000 (192 names x 8 bytes), sprite attributes 1B00.
constexpr uint8_t kMultiRegs[8] = {0x00, kR1Base | proto::kR1_M2, 0x02, 0x00, 0x00, 0x36, 0x00, 0x01};
// Graphics I for the tiles: names 3800, colours 3FC0, patterns at R4 x 800 (4 tables for the
// flip-book), sprite attributes 3B00.
constexpr uint8_t kTileRegs[8] = {0x00, kR1Base, 0x0E, 0xFF, 0x00, 0x76, 0x00, 0x01};

constexpr uint16_t kSpriteNames = 0x1800, kSpriteColours = 0x2000, kSpritePatterns = 0x0000;
constexpr uint16_t kSpriteAttr = 0x1B00, kSpriteGen = 0x3800;
constexpr uint16_t kMultiNames = 0x0800, kMultiPatterns = 0x0000, kMultiAttr = 0x1B00;
constexpr uint16_t kTileNames = 0x3800, kTileColours = 0x3FC0, kTileAttr = 0x3B00;
constexpr uint8_t kSpriteEnd = 0xD0;  // Y = 208 ends sprite processing (DM p. 2-27)

// Multicolor: block (bx, by), bx 0-63 and by 0-47, is in pattern byte (by / 8) * 256 + (bx / 2) * 8 +
// by % 8, high nibble for even bx, with names (row / 4) * 32 + column (DM pp. 2-21 to 2-23).
inline uint16_t mc_offset(uint8_t bx, uint8_t by) {
    return static_cast<uint16_t>((by >> 3) * 256u + (bx >> 1) * 8u + (by & 7u));
}

// Conway's Life on a 64 x 48 torus: 8 bytes a row, bit 7 of byte 0 is column 0.
constexpr uint8_t kLifeW = 64, kLifeH = 48;
inline bool life_get(const uint8_t* g, int8_t x, int8_t y) {
    x = static_cast<int8_t>((x + kLifeW) % kLifeW);
    y = static_cast<int8_t>((y + kLifeH) % kLifeH);
    return g[y * 8 + (x >> 3)] & (0x80 >> (x & 7));
}
// The AVR shifts one bit per cycle, so these loops walk masks rather than shifting by a variable
// count (bench, 2026-11-24: Life took 51 ms an update that way).
inline void life_unpack(const uint8_t* g, int8_t y, uint8_t* row) {  // row[0..65]: wrap at both ends
    y = static_cast<int8_t>((y + kLifeH) % kLifeH);
    const uint8_t* src = g + y * 8;
    uint8_t* out = row + 1;
    for (uint8_t i = 0; i < 8; ++i) {
        uint8_t b = src[i];
        for (uint8_t k = 0; k < 8; ++k) {
            *out++ = b >> 7;
            b = static_cast<uint8_t>(b << 1);
        }
    }
    row[0] = row[kLifeW];
    row[kLifeW + 1] = row[1];
}
inline void life_step(const uint8_t* cur, uint8_t* next) {
    uint8_t rows[3][kLifeW + 2];
    life_unpack(cur, -1, rows[0]);
    life_unpack(cur, 0, rows[1]);
    for (int8_t y = 0; y < kLifeH; ++y) {
        uint8_t* up = rows[(y + 0) % 3];
        uint8_t* mid = rows[(y + 1) % 3];
        uint8_t* down = rows[(y + 2) % 3];
        life_unpack(cur, static_cast<int8_t>(y + 1), down);
        uint8_t* out = next + y * 8;
        // Column sums: each cell's 3 x 3 total (itself included) is three of them. A total of 3 means
        // alive next (3 neighbours, or alive with 2); a total of 4 keeps the cell as it is (bench: the
        // eight-read form took 35 ms an update on the AVR).
        uint8_t cs[kLifeW + 2];
        for (uint8_t x = 0; x < kLifeW + 2; ++x) cs[x] = static_cast<uint8_t>(up[x] + mid[x] + down[x]);
        const uint8_t* c = cs;
        const uint8_t* m = mid + 1;
        for (uint8_t xb = 0; xb < 8; ++xb) {
            uint8_t bits = 0;
            for (uint8_t mask = 0x80; mask; mask = static_cast<uint8_t>(mask >> 1), ++c, ++m) {
                const uint8_t t = static_cast<uint8_t>(c[0] + c[1] + c[2]);
                if (t == 3 || (t == 4 && *m)) bits |= mask;
            }
            out[xb] = bits;
        }
    }
}

struct Stats {
    uint16_t updates = 0;
    uint32_t busy_sum = 0;  // µs drawing, from frame() returning to the next frame() call
    uint32_t busy_max = 0;
    uint32_t elapsed_us = 0;
    bool stopped = false;
};

using Marker = void (*)(void* ctx, uint8_t scene);

// --------------------------------------------------------------------------------------- the reel

template <class Port>
class Reel {
   public:
    explicit Reel(Port& p) : p_(p) {}

    // Scenes first..last in order. A scene's setup (display blanked) is followed by its updates, each
    // drawing frame n of the scene and then waiting `cadence` frame ends.
    Stats play(uint8_t first = 0, uint8_t last = kSceneCount - 1, Marker marker = nullptr, void* ctx = nullptr) {
        Stats st;
        const uint32_t t0 = p_.now_us();
        for (uint8_t i = first; i <= last; ++i) {
            const SceneInfo s = scene_info(i);
            if (marker) marker(ctx, i);
            setup(i);
            status_ = 0;
            for (uint16_t n = 0; n < s.frames; n = static_cast<uint16_t>(n + s.cadence)) {
                if (p_.stop()) {
                    st.stopped = true;
                    st.elapsed_us = p_.now_us() - t0;
                    return st;
                }
                const uint32_t b0 = p_.now_us();
                update(i, n);
                const uint32_t busy = p_.now_us() - b0;
                ++st.updates;
                st.busy_sum += busy;
                if (busy > st.busy_max) st.busy_max = busy;
                status_ = 0;
                for (uint8_t c = 0; c < s.cadence; ++c) status_ |= p_.frame();
            }
        }
        st.elapsed_us = p_.now_us() - t0;
        return st;
    }

    // The longest of a scene's first `updates` updates, in µs (for `demo motion time`).
    uint32_t time_scene(uint8_t i, uint16_t updates) {
        const SceneInfo s = scene_info(i);
        setup(i);
        status_ = 0;
        uint32_t worst = 0;
        uint16_t done = 0;
        for (uint16_t n = 0; n < s.frames && done < updates; n = static_cast<uint16_t>(n + s.cadence), ++done) {
            const uint32_t b0 = p_.now_us();
            update(i, n);
            const uint32_t busy = p_.now_us() - b0;
            if (busy > worst) worst = busy;
            status_ = 0;
            for (uint8_t c = 0; c < s.cadence; ++c) status_ |= p_.frame();
        }
        return worst;
    }

    void setup(uint8_t i) {
        switch (i) {
            case kTitle: caption(kCapTitle); break;
            case kSpritesCap: caption(kCapSprites); break;
            case kMultiCap: caption(kCapMulti); break;
            case kTilesCap: caption(kCapTiles); break;
            case kEnd: caption(kCapEnd); break;
            case kOrbit: case kSizes: case kPriority: case kEarlyClock: case kFive: sprites_setup(); break;
            case kFire: case kPlasma: case kLife: multi_setup(i); break;
            case kCycle: case kWater: case kFlip: case kScroll: tiles_setup(i); break;
            default: break;
        }  // fmt: skip
    }

    void update(uint8_t i, uint16_t n) {
        switch (i) {
            case kOrbit: orbit(n); break;
            case kSizes: sizes(n); break;
            case kPriority: priority(n); break;
            case kEarlyClock: early_clock(n); break;
            case kFive: five(n); break;
            case kFire: fire(n); break;
            case kPlasma: plasma(n); break;
            case kLife: life(n); break;
            case kCycle: cycle(n); break;
            case kWater: water(n); break;
            case kFlip: flip(n); break;
            case kScroll: scroll(n); break;
            default: break;  // captions don't change after setup
        }  // fmt: skip
    }

   private:
    Port& p_;
    uint8_t status_ = 0;  // flags of the frames since the previous update
    uint8_t r1_ = 0;      // R1 as last written

    // -- helpers

    void reg(uint8_t r, uint8_t v) {
        if (r == 1) r1_ = v;
        p_.reg(r, v);
    }

    // Registers for a new screen: blank first, the rest, then R1 (display on) once the tables are in.
    void begin(const uint8_t (&regs)[8]) {
        reg(1, static_cast<uint8_t>(regs[1] & ~proto::kR1_Enable));
        for (uint8_t r = 0; r < 8; ++r)
            if (r != 1) reg(r, regs[r]);
    }
    void show(uint8_t r1) { reg(1, r1); }

    void fill(uint16_t addr, uint8_t value, uint16_t n) {
        p_.addr(addr);
        while (n--) p_.data(value);
    }

    void caption(const char* text) {
        begin(kTextRegs);
        p_.addr(0x0000);  // patterns: the font, glyphs 0-127 (PG p. 7-1: left-justified, 6 of 8 bits)
        for (uint16_t i = 0; i < text::kGlyphs * text::kGlyphBytes; ++i) p_.data(text::font_byte(i));
        fill(0x0800, ' ', 960);
        // Count the lines, then centre the block vertically and each line across the 40 columns.
        uint8_t lines = 1;
        for (const char* c = text; vdp_pgm_byte(c); ++c)
            if (vdp_pgm_byte(c) == '\n') ++lines;
        uint8_t row = static_cast<uint8_t>((24 - lines) / 2);
        const char* line = text;
        while (true) {
            uint8_t len = 0;
            while (vdp_pgm_byte(line + len) && vdp_pgm_byte(line + len) != '\n') ++len;
            if (len > 40) len = 40;
            p_.addr(static_cast<uint16_t>(0x0800 + row * 40 + (40 - len) / 2));
            for (uint8_t k = 0; k < len; ++k) p_.data(static_cast<uint8_t>(vdp_pgm_byte(line + k)));
            if (!vdp_pgm_byte(line + len)) break;
            line += len + 1;
            ++row;
        }
        show(kTextRegs[1]);
    }

    // -- sprites (Graphics I, black backdrop over a dark blue grid)

    // Sprite shapes, drawn in code into the sprite pattern table (DM p. 2-26, Figure 2-21):
    //   0 ball, 1 diamond, 2 ring (8 x 8); 4 disc and 8 ring (16 x 16: 32 bytes, quadrants A B C D).
    static uint8_t disc_row(uint8_t r, bool left, uint8_t outer2, uint8_t inner2) {
        uint8_t bits = 0;
        for (uint8_t x = 0; x < 8; ++x) {
            const int16_t dx = static_cast<int16_t>(2 * (left ? x : x + 8) - 15), dy = static_cast<int16_t>(2 * r - 15);
            const int16_t d2 = static_cast<int16_t>(dx * dx + dy * dy);
            if (d2 <= outer2 * 4 && d2 >= inner2 * 4) bits |= static_cast<uint8_t>(0x80 >> x);
        }
        return bits;
    }

    void sprites_setup() {
        begin(kSpriteRegs);
        p_.addr(kSpritePatterns);  // pattern 0 blank, pattern 1 a grid cell
        for (uint8_t i = 0; i < 8; ++i) p_.data(0);
        p_.data(0xFF);
        for (uint8_t i = 1; i < 8; ++i) p_.data(0x80);
        fill(kSpriteNames, 1, 768);
        fill(kSpriteColours, 0x41, 32);  // dark blue grid on the backdrop (DM Table 2-3)
        static constexpr uint8_t kSmall[24] VDP_PROGMEM = {
            0x3C, 0x7E, 0xFF, 0xFF, 0xFF, 0xFF, 0x7E, 0x3C,  // ball
            0x18, 0x3C, 0x7E, 0xFF, 0xFF, 0x7E, 0x3C, 0x18,  // diamond
            0x3C, 0x42, 0x81, 0x81, 0x81, 0x81, 0x42, 0x3C,  // ring
        };
        p_.addr(kSpriteGen);
        for (uint8_t i = 0; i < 24; ++i) p_.data(vdp_pgm_byte(&kSmall[i]));
        p_.addr(kSpriteGen + 4 * 8);
        for (uint8_t shape = 0; shape < 2; ++shape) {  // name 4: disc; name 8: ring
            const uint8_t outer = 56, inner = shape ? 25 : 0;  // radius^2 in quarter-pixel units / 4
            for (uint8_t half = 0; half < 2; ++half)        // left half (A, B) then right (C, D)
                for (uint8_t r = 0; r < 16; ++r) p_.data(disc_row(r, half == 0, outer, inner));
        }
        p_.addr(kSpriteAttr);
        p_.data(kSpriteEnd);
        show(kSpriteRegs[1]);
    }

    // One attribute entry. x may be -32..-1: the early-clock bit shifts the sprite 32 pixels left
    // (DM p. 2-26); y is the top line (the table holds y - 1: Y = -1 butts the top edge).
    static void put(uint8_t* a, int16_t x, int16_t y, uint8_t name, uint8_t colour) {
        a[0] = static_cast<uint8_t>(y - 1);
        a[1] = static_cast<uint8_t>(x < 0 ? x + 32 : x);
        a[2] = name;
        a[3] = static_cast<uint8_t>((x < 0 ? 0x80 : 0) | (colour & 0x0F));
    }

    void write_attrs(uint8_t count, bool terminate) {
        p_.addr(kSpriteAttr);
        for (uint8_t i = 0; i < count * 4; ++i) p_.data(g_work[i]);
        if (terminate) p_.data(kSpriteEnd);
    }

    static int8_t wave(uint8_t phase, uint8_t amp) {  // -amp..amp
        return static_cast<int8_t>((static_cast<int16_t>(sin8(phase)) - 128) * amp / 128);
    }

    // 32 sprites on 8 lanes 23 lines apart, bobbing at most 3 lines: never more than 4 on a line.
    void orbit(uint16_t n) {
        if (n == 0) reg(1, kSpriteRegs[1]);
        for (uint8_t lane = 0; lane < 8; ++lane)
            for (uint8_t k = 0; k < 4; ++k) {
                const uint8_t i = static_cast<uint8_t>(lane * 4 + k);
                const uint8_t speed = static_cast<uint8_t>(1 + lane % 3);
                const int16_t x = static_cast<uint8_t>(k * 64 + lane * 23 + n * speed);
                const int16_t y = static_cast<int16_t>(8 + lane * 23 + wave(static_cast<uint8_t>(n * 4 + k * 64 + lane * 32), 3));
                put(g_work + i * 4, x, y, static_cast<uint8_t>((lane + k) % 3), static_cast<uint8_t>(2 + (lane * 4 + k) % 14));
            }
        write_attrs(32, false);
    }

    // 8 sprites in two rows of 4, stepping through the four SIZE/MAG formats every 2 s (DM Table 2-5).
    void sizes(uint16_t n) {
        static constexpr uint8_t kFormats[4] = {0, proto::kR1_Mag, proto::kR1_Size, proto::kR1_Size | proto::kR1_Mag};
        const uint8_t f = static_cast<uint8_t>((n / 120) % 4);
        if (n % 120 == 0) reg(1, static_cast<uint8_t>(kSpriteRegs[1] | kFormats[f]));
        const bool big = kFormats[f] & proto::kR1_Size;
        for (uint8_t i = 0; i < 8; ++i) {
            const int16_t x = static_cast<int16_t>(24 + (i % 4) * 60 + wave(static_cast<uint8_t>(n * 2 + i * 32), 8));
            const int16_t y = static_cast<int16_t>(i < 4 ? 32 : 112);
            const uint8_t name = big ? static_cast<uint8_t>(i % 2 ? 8 : 4) : static_cast<uint8_t>(i % 3);
            put(g_work + i * 4, x, y, name, static_cast<uint8_t>(i < 4 ? 15 - i : 2 + i));
        }
        write_attrs(8, true);
    }

    // Big sprites crossing: lower numbers in front (DM p. 2-25). The backdrop is dark red in frames
    // where the coincidence flag was set (DM §2.3.2 p. 2-11). In the second half a colour-0 sprite,
    // invisible, crosses two parked ones: only the backdrop shows where it touches them.
    void priority(uint16_t n) {
        if (n == 0) reg(1, static_cast<uint8_t>(kSpriteRegs[1] | proto::kR1_Size | proto::kR1_Mag));
        reg(7, (status_ & proto::kStatusC) ? 0x06 : 0x01);
        if (n < 240) {
            put(g_work + 0, 0, 196, 4, 1);  // parked below the screen, away from the others
            put(g_work + 4, static_cast<int16_t>(16 + wave(static_cast<uint8_t>(n * 2), 96) + 96), 80, 4, 15);
            put(g_work + 8, static_cast<int16_t>(112 + wave(static_cast<uint8_t>(n * 3 + 64), 96)), 88, 8, 9);
            put(g_work + 12, static_cast<int16_t>(112 + wave(static_cast<uint8_t>(n * 5 + 128), 100)), 96, 4, 7);
        } else {
            const uint16_t m = static_cast<uint16_t>(n - 240);
            put(g_work + 0, static_cast<int16_t>(m % 240), 84, 4, 0);  // transparent: shows only as C
            put(g_work + 4, 60, 80, 8, 15);
            put(g_work + 8, 160, 80, 8, 7);
            put(g_work + 12, 0, 196, 4, 1);
        }
        write_attrs(4, true);
    }

    // Sprites gliding in from the left edge: x below 0 uses the early-clock bit (DM p. 2-26).
    void early_clock(uint16_t n) {
        if (n == 0) reg(1, static_cast<uint8_t>(kSpriteRegs[1] | proto::kR1_Size));
        for (uint8_t i = 0; i < 4; ++i) {
            const uint16_t travel = static_cast<uint16_t>((n * (i + 1) + i * 70) % 288);  // x -32..255
            put(g_work + i * 4, static_cast<int16_t>(travel - 32), static_cast<int16_t>(36 + i * 40),
                static_cast<uint8_t>(i % 2 ? 8 : 4), static_cast<uint8_t>(11 - i));  // fmt: skip
        }
        write_attrs(4, true);
    }

    // 8 sprites gathering onto one line and spreading out again. On one line only the first 4 in table
    // order show (DM p. 2-26), so the order is rotated by one each frame: every sprite shows for 4
    // frames in each 8, which a 30 fps recording still sees. The backdrop is dark blue in frames where
    // the fifth-sprite flag was set (DM §2.3.3 p. 2-11).
    void five(uint16_t n) {
        if (n == 0) reg(1, static_cast<uint8_t>(kSpriteRegs[1] | proto::kR1_Mag));
        reg(7, (status_ & proto::kStatus5S) ? 0x04 : 0x01);
        const uint8_t spread = static_cast<uint8_t>(sin8(static_cast<uint8_t>(n + 64)) / 32);  // 0..7, period 256
        for (uint8_t slot = 0; slot < 8; ++slot) {
            const uint8_t id = static_cast<uint8_t>((slot + n) % 8);
            const int16_t x = static_cast<int16_t>(12 + id * 30);
            const int16_t y = static_cast<int16_t>(88 + spread * (2 * id - 7));
            put(g_work + slot * 4, x, y, static_cast<uint8_t>(id % 3), static_cast<uint8_t>(2 + id + (id > 3)));
        }
        write_attrs(8, true);
    }

    // -- Multicolor (DM pp. 2-21 to 2-23): 64 x 48 blocks, each screen written in full every update.

    void multi_setup(uint8_t i) {
        begin(kMultiRegs);
        p_.addr(kMultiNames);
        for (uint8_t row = 0; row < 24; ++row)
            for (uint8_t c = 0; c < 32; ++c) p_.data(static_cast<uint8_t>((row / 4) * 32 + c));
        fill(kMultiPatterns, 0x11, 1536);  // black
        p_.addr(kMultiAttr);
        p_.data(kSpriteEnd);
        memset(g_work, 0, kWorkBytes);
        if (i == kLife) life_seed(0x5EED);
        show(kMultiRegs[1]);
    }

    // The fire: heat 0-15 per block in g_work (64 x 50: rows 48 and 49 are the source below the
    // screen), drawn through a colour ramp. Each update writes the field, then works out the next one.
    static constexpr uint8_t kFireRamp[16] VDP_PROGMEM = {1, 1, 6, 6, 6, 8, 8, 9, 9, 10, 10, 11, 11, 15, 15, 15};

    void fire(uint16_t n) {
        p_.addr(kMultiPatterns);
        for (uint8_t g = 0; g < 6; ++g)
            for (uint8_t c = 0; c < 32; ++c)
                for (uint8_t k = 0; k < 8; ++k) {
                    const uint8_t* h = g_work + (g * 8 + k) * 64 + c * 2;
                    p_.data(static_cast<uint8_t>(vdp_pgm_byte(&kFireRamp[h[0]]) << 4 | vdp_pgm_byte(&kFireRamp[h[1]])));
                }
        Rng r(static_cast<uint16_t>(0xF1E0 + n));
        const bool dying = n >= 480;  // the source goes out for the last 2 s
        for (uint8_t y = 48; y < 50; ++y)
            for (uint8_t x = 0; x < 64; ++x) g_work[y * 64 + x] = dying ? 0 : ((r.next() & 3) ? 15 : 6);
        for (uint8_t y = 0; y < 48; ++y) {  // top down: rows y+1 and y+2 still hold the old field
            uint8_t* row = g_work + y * 64;
            const uint8_t* b1 = row + 64;
            const uint8_t* b2 = row + 128;
            for (uint8_t x = 0; x < 64; ++x) {
                const uint8_t l = x ? b1[x - 1] : b1[x], rr = x < 63 ? b1[x + 1] : b1[x];
                uint8_t v = static_cast<uint8_t>((l + b1[x] + rr + b2[x]) >> 2);
                if (v && !(r.next() & 3)) --v;  // a mask, not % 3: the AVR has no divide (bench: 43 ms an update)
                row[x] = v;
            }
        }
    }

    // The plasma: three sine waves summed per block, mapped round all 15 colours, drawn as it's worked out.
    static constexpr uint8_t kPlasmaPal[16] VDP_PROGMEM = {1, 4, 5, 7, 3, 2, 12, 10, 11, 15, 14, 9, 8, 6, 13, 4};

    void plasma(uint16_t n) {
        uint8_t col[64];
        for (uint8_t x = 0; x < 64; ++x) col[x] = sin8(static_cast<uint8_t>(x * 6 + n * 2));
        p_.addr(kMultiPatterns);
        for (uint8_t g = 0; g < 6; ++g)
            for (uint8_t c = 0; c < 32; ++c)
                for (uint8_t k = 0; k < 8; ++k) {
                    const uint8_t y = static_cast<uint8_t>(g * 8 + k);
                    const uint16_t ry = sin8(static_cast<uint8_t>(y * 8 - n * 3));
                    uint8_t out = 0;
                    for (uint8_t h = 0; h < 2; ++h) {
                        const uint8_t x = static_cast<uint8_t>(c * 2 + h);
                        const uint16_t v = static_cast<uint16_t>(col[x] + ry + sin8(static_cast<uint8_t>((x + y) * 5 + n * 4)));
                        out = static_cast<uint8_t>(out << 4 | vdp_pgm_byte(&kPlasmaPal[((v >> 4) + n / 2) & 15]));
                    }
                    p_.data(out);
                }
    }

    // Life: the cells in g_work (384 bytes), the next generation after them; reseeded every 5 s.
    void life_seed(uint16_t seed) {
        Rng r(seed);
        for (uint16_t i = 0; i < 384; ++i) g_work[i] = static_cast<uint8_t>(r.next() & r.next());  // ~25 % alive
    }

    void life(uint16_t n) {
        if (n && n % 300 == 0) life_seed(static_cast<uint16_t>(0x5EED + n));
        // Two cells a byte, light green (3) on black (1): the pair's two bits pick one of four bytes.
        static constexpr uint8_t kPair[4] = {0x11, 0x13, 0x31, 0x33};
        p_.addr(kMultiPatterns);
        for (uint8_t g = 0; g < 6; ++g)
            for (uint8_t c = 0; c < 32; ++c) {
                const uint8_t* src = g_work + g * 64 + (c >> 2);
                const uint8_t sh = static_cast<uint8_t>(6 - (c & 3) * 2);  // cells 2c and 2c+1
                for (uint8_t k = 0; k < 8; ++k) p_.data(kPair[(src[k * 8] >> sh) & 3]);
            }
        life_step(g_work, g_work + 384);
        memcpy(g_work, g_work + 384, 384);
    }

    // -- Tiles (Graphics I, DM pp. 2-17 to 2-19): little VRAM traffic, a lot of picture.

    static uint8_t isqrt(uint16_t v) {
        uint8_t r = 0;
        while (static_cast<uint16_t>((r + 1) * (r + 1)) <= v) ++r;
        return r;
    }

    static constexpr uint8_t kCyclePal[14] VDP_PROGMEM = {4, 5, 7, 3, 2, 12, 10, 11, 15, 14, 9, 8, 6, 13};

    // Tile textures for the scroll: 0 sky, 1 roof, 2 wall with windows; far buildings are solid.
    static uint8_t near_row(uint8_t t, uint8_t j) {
        if (t == 0) return 0x00;
        if (t == 1 && j < 2) return 0xFF;
        return (j % 4 == 1 || j % 4 == 2) ? 0x99 : 0xFF;
    }
    static uint8_t far_row(uint8_t t, uint8_t) { return t ? 0xFF : 0x00; }
    static uint8_t hash8(uint8_t w) { return static_cast<uint8_t>((w * 73u) ^ (w >> 2) ^ 0x5A) * 37u >> 2; }
    static uint8_t tile_type(uint8_t row, uint8_t band_rows, uint8_t height) {
        const uint8_t top = static_cast<uint8_t>(band_rows - height);
        return row < top ? 0 : row == top ? 1 : 2;
    }
    static uint8_t near_height(uint8_t w) { return static_cast<uint8_t>(3 + hash8(w) % 8); }
    static uint8_t far_height(uint8_t w) { return static_cast<uint8_t>(2 + hash8(static_cast<uint8_t>(w * 7 + 3)) % 4); }

    void tiles_setup(uint8_t i) {
        begin(kTileRegs);
        p_.addr(kTileAttr);
        p_.data(kSpriteEnd);
        if (i == kCycle) {
            // Concentric rings of solid tiles; ring k uses name 8k, the first of colour group k.
            for (uint8_t k = 0; k < 32; ++k) fill(static_cast<uint16_t>(k * 64), 0xFF, 8);
            p_.addr(kTileNames);
            for (uint8_t r = 0; r < 24; ++r)
                for (uint8_t c = 0; c < 32; ++c) {
                    const int16_t dx = static_cast<int16_t>(2 * c - 31), dy = static_cast<int16_t>(2 * r - 23);
                    p_.data(static_cast<uint8_t>((isqrt(static_cast<uint16_t>(dx * dx + dy * dy)) / 2 % 32) * 8));
                }
            cycle(0);
        } else if (i == kWater) {
            p_.addr(kTileNames);
            for (uint8_t r = 0; r < 24; ++r)
                for (uint8_t c = 0; c < 32; ++c) p_.data(static_cast<uint8_t>((r & 1) << 1 | (c & 1)));
            fill(kTileColours, 0x74, 32);  // cyan on dark blue
            water(0);
        } else if (i == kFlip) {
            // Four pattern tables, R4 = 0-3: in table k, pattern p is a bar at (p + k) x 45 degrees.
            for (uint8_t k = 0; k < 4; ++k) {
                p_.addr(static_cast<uint16_t>(k * 0x800));
                for (uint8_t pat = 0; pat < 4; ++pat)
                    for (uint8_t j = 0; j < 8; ++j) p_.data(bar_row(static_cast<uint8_t>((pat + k) % 4), j));
            }
            p_.addr(kTileNames);
            for (uint8_t r = 0; r < 24; ++r)
                for (uint8_t c = 0; c < 32; ++c) p_.data(static_cast<uint8_t>((r + c) % 4));
            fill(kTileColours, 0x71, 32);  // cyan on black
        } else if (i == kScroll) {
            // Pre-shifted pairs: name base + (left type x 3 + right type) x 8 + shift, for the near band
            // (base 32) and the far band (base 128); a star at name 1 for the sky.
            p_.addr(0x0000);
            for (uint8_t j = 0; j < 8; ++j) p_.data(0);
            static constexpr uint8_t kStar[8] VDP_PROGMEM = {0, 0, 0, 0x10, 0, 0, 0, 0};
            for (uint8_t j = 0; j < 8; ++j) p_.data(vdp_pgm_byte(&kStar[j]));
            for (uint8_t band = 0; band < 2; ++band) {
                p_.addr(static_cast<uint16_t>((band ? 128 : 32) * 8));
                for (uint8_t a = 0; a < 3; ++a)
                    for (uint8_t b = 0; b < 3; ++b)
                        for (uint8_t sh = 0; sh < 8; ++sh)
                            for (uint8_t j = 0; j < 8; ++j) {
                                const uint8_t l = band ? far_row(a, j) : near_row(a, j);
                                const uint8_t rt = band ? far_row(b, j) : near_row(b, j);
                                p_.data(static_cast<uint8_t>(l << sh | (sh ? rt >> (8 - sh) : 0)));
                            }
            }
            p_.addr(kTileColours);
            for (uint8_t g = 0; g < 32; ++g)
                p_.data(g == 0 ? 0xF1 : (g >= 4 && g <= 12) ? 0xE1 : (g >= 16 && g <= 24) ? 0x41 : 0x11);
            p_.addr(kTileNames);
            for (uint8_t r = 0; r < 6; ++r)
                for (uint8_t c = 0; c < 32; ++c) p_.data((hash8(static_cast<uint8_t>(r * 32 + c)) & 15) == 0 ? 1 : 0);
            scroll(0);
        }
        show(kTileRegs[1]);
    }

    static uint8_t bar_row(uint8_t angle, uint8_t j) {  // a 2-pixel bar through the middle
        switch (angle) {
            case 0: return (j == 3 || j == 4) ? 0xFF : 0x00;
            case 1: return static_cast<uint8_t>((0x80 >> (7 - j)) | (j < 7 ? 0x80 >> (6 - j) : 0));
            case 2: return 0x18;
            default: return static_cast<uint8_t>((0x80 >> j) | (j < 7 ? 0x80 >> (j + 1) : 0));
        }
    }

    // Colour cycling: only the 32-byte colour table changes.
    void cycle(uint16_t n) {
        const uint8_t t = static_cast<uint8_t>(n / 3);
        p_.addr(kTileColours);
        for (uint8_t g = 0; g < 32; ++g) p_.data(static_cast<uint8_t>(vdp_pgm_byte(&kCyclePal[(g + 200 - t % 200) % 14]) << 4 | 1));
    }

    // Animated tiles: 4 patterns (a 16 x 16 texture) rewritten, the whole screen moves.
    void water(uint16_t n) {
        p_.addr(0x0000);
        for (uint8_t q = 0; q < 4; ++q)
            for (uint8_t j = 0; j < 8; ++j) {
                const uint8_t y = static_cast<uint8_t>((q >> 1) * 8 + j);
                uint8_t bits = 0;
                for (uint8_t b = 0; b < 8; ++b) {
                    const uint8_t x = static_cast<uint8_t>((q & 1) * 8 + b);
                    const uint16_t v = static_cast<uint16_t>(sin8(static_cast<uint8_t>(x * 16 + y * 8 + n * 3)) +
                                                             sin8(static_cast<uint8_t>(y * 16 - x * 8 + n * 5)));
                    if (v > 330) bits |= static_cast<uint8_t>(0x80 >> b);
                }
                p_.data(bits);
            }
    }

    // The flip-book: one register write, R4, every fourth frame.
    void flip(uint16_t n) {
        if (n % 4 == 0) reg(4, static_cast<uint8_t>((n / 4) % 4));
    }

    // Parallax scrolling: the near band 1 px a frame, the far band 1 px every 2, from pre-shifted pairs.
    void scroll(uint16_t n) {
        band(12, 12, 32, n, true);
        band(6, 6, 128, static_cast<uint16_t>(n / 2), false);
    }
    void band(uint8_t row0, uint8_t rows, uint8_t base, uint16_t x, bool near) {
        const uint8_t coarse = static_cast<uint8_t>(x >> 3), fine = static_cast<uint8_t>(x & 7);
        p_.addr(static_cast<uint16_t>(kTileNames + row0 * 32));
        for (uint8_t r = 0; r < rows; ++r)
            for (uint8_t c = 0; c < 32; ++c) {
                const uint8_t w0 = static_cast<uint8_t>(coarse + c), w1 = static_cast<uint8_t>(w0 + 1);
                const uint8_t h0 = near ? near_height(w0) : far_height(w0), h1 = near ? near_height(w1) : far_height(w1);
                const uint8_t a = tile_type(r, rows, h0), b = tile_type(r, rows, h1);
                p_.data(static_cast<uint8_t>(base + (a * 3 + b) * 8 + fine));
            }
    }

};

}  // namespace motion
}  // namespace demo
}  // namespace vdp
