// `demo crawl`: a perspective title crawl on a Graphics II bitmap (OpenSpec change vdp-demos).
//
// 1. Intro: two lines of small cyan text on black.
// 2. Title: the stars appear, and "TMS9118" starts large and recedes into the distance.
// 3. Crawl: the text from demos/crawl.txt scrolls up and away on a plane tilted back from the viewer,
//    fading as it goes. Each update redraws every crawl row from the tables vdp_crawl_data.h holds.
//
// The demo talks to the VDP through a Port, a template parameter, so the same code runs on the board
// (src/demo_port.h) and on the host (tools/demo_preview.cpp, test/test_crawl):
//   void reg(uint8_t r, uint8_t v)   write a register
//   void addr(uint16_t a)            set the VRAM write address
//   void data(uint8_t b)             write a byte there; the address increments
//   void frame()                     wait for the next frame end (~INT), then release ~INT
//   uint32_t now_us()                a microsecond clock
//   bool stop()                      the user asked to stop
// Port spaces the accesses as the data manual requires; the demo just says what to write.
//
// On the board an update takes about 45 ms, so the crawl moves every third frame (20 times a second):
// the 3,184 crawl bytes alone need 25 ms at Graphics II's 8 µs memory window (TMS9118 manual p. 4-4).
// Its position follows the clock, so the speed holds whatever the update rate.
#pragma once

#include <stdint.h>
#include <string.h>

#include "vdp_bitmap.h"
#include "vdp_crawl_data.h"
#include "vdp_scaler.h"

namespace vdp {
namespace demo {

struct Stats {
    uint16_t updates = 0;   // crawl updates drawn
    uint32_t busy_sum = 0;  // µs spent drawing them, from frame() returning to the next frame() call
    uint32_t busy_max = 0;
    uint32_t crawl_us = 0;  // the crawl's duration, so updates / crawl_us is its update rate
    bool stopped = false;   // stop() ended it early
};

namespace crawl_cfg {
// Timing.
constexpr uint32_t kIntroUs = 4500000;
constexpr uint32_t kHoldUs = 3000000;    // stars only, after the crawl
constexpr uint32_t kTitleTauMs = 420;    // the title's scale halves after this long, and so on (1/z)
constexpr uint16_t kTitleStartQ8 = 1152; // 4.5x: 216 px across
constexpr uint16_t kTitleEndQ8 = 56;     // 0.22x: gone, after about 8 s
constexpr uint16_t kCrawlRowsPerSecQ8 = 8 * 256;  // about 1 px per update at the bottom
constexpr int16_t kStartScroll = -2;     // start with the text just below the bottom edge
// Picture.
constexpr uint8_t kCentreY = 96;
constexpr uint8_t kIntroColour = bitmap::colour(7, 1);   // cyan on black (DM Table 2-3 p. 2-17)
constexpr uint8_t kTitleColour = bitmap::colour(10, 1);  // dark yellow on black
constexpr uint8_t kBlack = bitmap::colour(1, 1);
}  // namespace crawl_cfg

// The 8 lines of the tile row being drawn: each samples an unpacked row from u, stepping du, and its
// bytes are ANDed with mask (the fade's dither).
struct CrawlLine {
    const uint8_t* buf;
    uint16_t u, du;
    uint8_t mask;
};
inline CrawlLine g_crawl_lines[8];

// The unpacked rows, 256-byte aligned for the sampler; the last is all zeros, for blank lines.
alignas(256) inline uint8_t g_row_bufs[9][scaler::kBuf];
inline uint8_t* const g_zero_row = g_row_bufs[8];

// Unpacked rows for the lines, about 2 KB. Consecutive lines that show the same source rows share
// one (near the bottom of the crawl a source row covers up to 2.4 screen rows), and blank lines
// share g_zero_row, so a row is only unpacked when it is new. Rows are handed out round-robin: a
// tile row's 8 lines use at most 8, and the only one carried over from the tile row before is the
// most recent, so none is overwritten while a line still samples it.
struct RowCache {
    scaler::Row rows[8];
    uint8_t next;
    bool have;  // key and buf describe the last line
    int16_t key;
    uint8_t key_flags;
    const uint8_t* buf;

    // Starts a drawing pass. Rows keep their contents: Row::load clears whatever a new row won't cover.
    void reset() {
        for (uint8_t i = 0; i < 8; ++i)
            if (!rows[i].buf) rows[i] = scaler::Row{g_row_bufs[i], 0, 0};
        next = 0;
        have = false;
    }

    // Whether rows first..first+n-1 are all blank or outside the bitmap, by its kBlank-style bitmap.
    static bool all_blank(const uint8_t* blank, uint16_t count, int16_t first, uint8_t n) {
        for (uint8_t k = 0; k < n; ++k) {
            const int16_t r = static_cast<int16_t>(first + k);
            if (r < 0 || r >= static_cast<int16_t>(count)) continue;
            if (!(vdp_pgm_byte(&blank[r >> 3]) & (0x80 >> (r & 7)))) return false;
        }
        return true;
    }

    scaler::Row& take() {
        scaler::Row& r = rows[next];
        next = (next + 1) & 7;
        return r;
    }

    // The unpacked form of source rows first..first+n-1 (`flags`: n, and kDilate) of a packed
    // bitmap in flash, placed at x0. `blank`, if given, marks the bitmap's blank rows.
    const uint8_t* get(const uint8_t* src, uint8_t bytes, uint16_t count, int16_t first, uint8_t flags, uint8_t x0,
                       const uint8_t* blank = nullptr) {
        if (have && key == first && key_flags == flags) return buf;
        const uint8_t n = flags & crawl::kOrMask;
        if (blank && all_blank(blank, count, first, n)) {
            buf = g_zero_row;
        } else if (blank && n == 1 && !(flags & crawl::kDilate)) {
            scaler::Row& r = take();  // one row as it is: unpacked straight from flash
            r.load(src + static_cast<uint16_t>(first) * bytes, bytes, x0, true);
            buf = r.buf;
        } else {
            uint8_t acc[scaler::kMaxBytes];
            if (!scaler::or_rows(acc, src, bytes, first, n, count)) {
                buf = g_zero_row;
            } else {
                if (flags & crawl::kDilate) scaler::dilate(acc, bytes);
                scaler::Row& r = take();
                r.load(acc, bytes, x0);
                buf = r.buf;
            }
        }
        have = true;
        key = first;
        key_flags = flags;
        return buf;
    }
};
inline RowCache g_row_cache;

// The stars of one tile row, in column order: generated that way (vdp_crawl_data.h).
struct TileStars {
    uint8_t n;
    uint8_t col[crawl::kMaxStarsPerTileRow], line[crawl::kMaxStarsPerTileRow], bit[crawl::kMaxStarsPerTileRow];

    // Tile row tr's stars in columns c0..c1. `next` is the first star not on an earlier tile row, and
    // is left at the first one on a later row.
    void load(uint8_t tr, uint8_t c0, uint8_t c1, uint8_t& next) {
        n = 0;
        for (; next < crawl::kStars; ++next) {
            const uint8_t y = vdp_pgm_byte(&crawl::kStarY[next]);
            if ((y >> 3) < tr) continue;
            if ((y >> 3) > tr) break;
            const uint8_t x = vdp_pgm_byte(&crawl::kStarX[next]), c = x >> 3;
            if (c < c0 || c > c1) continue;
            col[n] = c;
            line[n] = y & 7;
            bit[n] = bitmap::pixel_bit(x);
            ++n;
        }
    }
};

template <class Port>
class Crawl {
public:
    explicit Crawl(Port& p) : p_(p) {}

    Stats run() {
        setup();
        if (hold(crawl_cfg::kIntroUs)) return finish();
        cut_to_title();
        if (title()) return finish();
        begin_crawl();
        if (crawl()) return finish();
        hold(crawl_cfg::kHoldUs);
        return finish();
    }

    // One crawl frame at a scroll position (source rows, 8.8), for stills: sets up the screen with
    // the stars and draws the crawl there without the intro or title.
    void still(int32_t scroll_q8) {
        setup();
        p_.reg(1, bitmap::kR1Blank);
        clear_intro();
        draw_stars(false);
        begin_crawl();
        draw_crawl(scroll_q8);
        p_.reg(1, bitmap::kR1On);
    }

    // One crawl update at a scroll position, on whatever the screen holds (for timing it).
    void draw(int32_t scroll_q8) { draw_crawl(scroll_q8); }

private:
    Port& p_;
    Stats stats_;

    struct Box {
        uint8_t tr0, tr1, c0, c1;  // tile rows and columns, inclusive; tr0 > tr1: empty
    };

    Stats finish() {
        stats_.stopped = p_.stop();
        return stats_;
    }

    void fill(uint16_t addr, uint8_t value, uint16_t n) {
        p_.addr(addr);
        while (n--) p_.data(value);
    }

    // Graphics II, blanked, everything black; the intro drawn; then the display on.
    void setup() {
        p_.reg(1, bitmap::kR1Blank);
        for (uint8_t r = 0; r < proto::kNumRegs; ++r)
            if (r != 1) p_.reg(r, bitmap::kRegs[r]);
        p_.addr(bitmap::kNames);
        for (uint16_t i = 0; i < 768; ++i) p_.data(static_cast<uint8_t>(i));
        fill(bitmap::kPatterns, 0x00, bitmap::kTableBytes);
        fill(bitmap::kColours, crawl_cfg::kBlack, bitmap::kTableBytes);
        p_.addr(bitmap::kSpriteAttr);
        p_.data(bitmap::kSpriteEnd);
        const uint8_t tr0 = crawl::kIntroTileRow;
        p_.addr(bitmap::pattern_addr(tr0, 0));
        for (uint8_t t = 0; t < crawl::kIntroTileRows; ++t)
            for (uint8_t c = 0; c < 32; ++c)
                for (uint8_t l = 0; l < 8; ++l) p_.data(vdp_pgm_byte(&crawl::kIntro[(t * 8u + l) * 32u + c]));
        fill(bitmap::colour_addr(tr0, 0), crawl_cfg::kIntroColour, crawl::kIntroTileRows * 256u);
        p_.reg(1, bitmap::kR1On);
    }

    // Waits out `us`, frame by frame. True if stopped.
    bool hold(uint32_t us) {
        const uint32_t t0 = p_.now_us();
        while (p_.now_us() - t0 < us) {
            if (p_.stop()) return true;
            p_.frame();
        }
        return p_.stop();
    }

    void clear_intro() { fill(bitmap::pattern_addr(crawl::kIntroTileRow, 0), 0x00, crawl::kIntroTileRows * 256u); }

    static bool in_crawl(uint8_t tr, uint8_t c) {
        if (tr < crawl::kTileRow0) return false;
        const uint8_t t = tr - crawl::kTileRow0;
        return c >= vdp_pgm_byte(&crawl::kSpanC0[t]) && c <= vdp_pgm_byte(&crawl::kSpanC1[t]);
    }

    // Star pixels, and their colours unless they fall inside `box` (the title's, which is yellow).
    void draw_stars(bool skip_box, const Box& box = Box{1, 0, 0, 0}) {
        for (uint8_t i = 0; i < crawl::kStars; ++i) {
            const uint8_t x = vdp_pgm_byte(&crawl::kStarX[i]), y = vdp_pgm_byte(&crawl::kStarY[i]);
            p_.addr(bitmap::kPatterns + bitmap::pixel_offset(x, y));
            p_.data(bitmap::pixel_bit(x));
            const uint8_t tr = y >> 3, c = x >> 3;
            if (skip_box && tr >= box.tr0 && tr <= box.tr1 && c >= box.c0 && c <= box.c1) continue;
            p_.addr(bitmap::kColours + bitmap::pixel_offset(x, y));
            p_.data(vdp_pgm_byte(&crawl::kStarColour[i]));
        }
    }

    // The stars' own colours, except inside the crawl, where the text's colour is theirs too.
    void star_colours() {
        for (uint8_t i = 0; i < crawl::kStars; ++i) {
            const uint8_t x = vdp_pgm_byte(&crawl::kStarX[i]), y = vdp_pgm_byte(&crawl::kStarY[i]);
            if (in_crawl(y >> 3, x >> 3)) continue;
            p_.addr(bitmap::kColours + bitmap::pixel_offset(x, y));
            p_.data(vdp_pgm_byte(&crawl::kStarColour[i]));
        }
    }

    // Writes tile columns c0..c1 of tile row tr from g_crawl_lines, with the stars ORed in.
    void emit_columns(uint8_t tr, uint8_t c0, uint8_t c1, const TileStars& stars) {
        p_.addr(bitmap::pattern_addr(tr, c0));
        uint8_t s = 0;
        for (uint8_t c = c0; c <= c1; ++c) {
            if (s < stars.n && stars.col[s] == c) {
                uint8_t bits[8] = {};
                for (; s < stars.n && stars.col[s] == c; ++s) bits[stars.line[s]] |= stars.bit[s];
                for (uint8_t l = 0; l < 8; ++l) {
                    CrawlLine& cl = g_crawl_lines[l];
                    p_.data(static_cast<uint8_t>((scaler::sample8(cl.buf, cl.u, cl.du) & cl.mask) | bits[l]));
                }
            } else {
                for (uint8_t l = 0; l < 8; ++l) {
                    CrawlLine& cl = g_crawl_lines[l];
                    p_.data(static_cast<uint8_t>(scaler::sample8(cl.buf, cl.u, cl.du) & cl.mask));
                }
            }
        }
    }

    // ------------------------------------------------------------ title

    // The tiles the title covers at scale s (8.8).
    static Box title_box(uint16_t s_q8) {
        const int32_t half_w = (static_cast<int32_t>(crawl::kTitleWidth) * s_q8) >> 9;  // width * s / 2
        const int32_t half_h = (4L * s_q8) >> 8;
        const int32_t x0 = scaler::kCentre - half_w - 1, x1 = scaler::kCentre + half_w + 1;
        const int32_t y0 = crawl_cfg::kCentreY - half_h - 1, y1 = crawl_cfg::kCentreY + half_h + 1;
        Box b;
        b.c0 = static_cast<uint8_t>(x0 < 0 ? 0 : x0 / 8);
        b.c1 = static_cast<uint8_t>(x1 > 255 ? 31 : x1 / 8);
        b.tr0 = static_cast<uint8_t>(y0 < 0 ? 0 : y0 / 8);
        b.tr1 = static_cast<uint8_t>(y1 > 191 ? 23 : y1 / 8);
        return b;
    }

    // Draws the tiles in `box`: the title at scale s (8.8), or nothing where s is 0, plus the stars.
    void draw_title(const Box& box, uint16_t s_q8) {
        const uint16_t du = s_q8 ? static_cast<uint16_t>(65536UL / s_q8) : 0;  // source pixels per screen pixel
        uint8_t n_or = static_cast<uint8_t>((du + 255) >> 8);
        if (n_or < 1) n_or = 1;
        if (n_or > 4) n_or = 4;
        const uint8_t flags = static_cast<uint8_t>(n_or | (du > 512 ? crawl::kDilate : 0));
        const uint8_t x0 = static_cast<uint8_t>(scaler::kCentre - crawl::kTitleWidth / 2);
        const uint16_t u0 = static_cast<uint16_t>((static_cast<int32_t>(box.c0) * 8 - scaler::kCentre) * du + du / 2 +
                                                  scaler::kCentre * 256L);
        g_row_cache.reset();
        TileStars stars;
        uint8_t star = 0;
        for (uint8_t tr = box.tr0; tr <= box.tr1; ++tr) {
            stars.load(tr, box.c0, box.c1, star);
            for (uint8_t l = 0; l < 8; ++l) {
                CrawlLine& cl = g_crawl_lines[l];
                cl.buf = g_zero_row;
                if (s_q8) {
                    // Source row at this line's centre: (y + 0.5 - centre) / s + 4.
                    const int32_t y2 = 2L * (tr * 8 + l) + 1 - 2L * crawl_cfg::kCentreY;
                    const int32_t v = (y2 * du / 2 + 4L * 256) >> 8;
                    if (v > -4 && v < 8)
                        cl.buf = g_row_cache.get(crawl::kTitle, crawl::kTitleBytes, 8, static_cast<int16_t>(v), flags, x0);
                }
                cl.u = u0;
                cl.du = du;
                cl.mask = 0xFF;
            }
            emit_columns(tr, box.c0, box.c1, stars);
        }
    }

    static uint16_t title_scale(uint32_t t_us) {
        const uint32_t t_ms = t_us / 1000;
        return static_cast<uint16_t>(static_cast<uint32_t>(crawl_cfg::kTitleStartQ8) * crawl_cfg::kTitleTauMs /
                                     (crawl_cfg::kTitleTauMs + t_ms));
    }

    // Blanked: the intro goes, the stars and the first title frame are drawn, then the display comes back.
    void cut_to_title() {
        p_.frame();
        p_.reg(1, bitmap::kR1Blank);
        clear_intro();
        const Box box = title_box(crawl_cfg::kTitleStartQ8);
        for (uint8_t tr = box.tr0; tr <= box.tr1; ++tr)
            fill(bitmap::colour_addr(tr, box.c0), crawl_cfg::kTitleColour, (box.c1 - box.c0 + 1u) * 8u);
        draw_stars(true, box);
        draw_title(box, crawl_cfg::kTitleStartQ8);
        p_.reg(1, bitmap::kR1On);
    }

    // The title recedes until it is gone. True if stopped.
    bool title() {
        Box prev = title_box(crawl_cfg::kTitleStartQ8);
        const uint32_t t0 = p_.now_us();
        for (;;) {
            if (p_.stop()) return true;
            p_.frame();
            const uint16_t s = title_scale(p_.now_us() - t0);
            const bool done = s < crawl_cfg::kTitleEndQ8;
            draw_title(prev, done ? 0 : s);  // the old box covers the new one: the title only shrinks
            if (done) return false;
            prev = title_box(s);
        }
    }

    // ------------------------------------------------------------ crawl

    // Colours for the crawl's tiles, and the stars' own colours back where the title made them yellow.
    void begin_crawl() {
        for (uint8_t t = 0; t < crawl::kTileRows; ++t) {
            const uint8_t tr = crawl::kTileRow0 + t;
            const uint8_t c0 = vdp_pgm_byte(&crawl::kSpanC0[t]), c1 = vdp_pgm_byte(&crawl::kSpanC1[t]);
            p_.addr(bitmap::colour_addr(tr, c0));
            for (uint8_t c = c0; c <= c1; ++c)
                for (uint8_t l = 0; l < 8; ++l) p_.data(vdp_pgm_byte(&crawl::kColour[tr * 8u + l - crawl::kTop]));
        }
        star_colours();
    }

    void draw_crawl(int32_t scroll_q8) {
        const uint8_t x0 = static_cast<uint8_t>(scaler::kCentre - crawl::kSrcWidth / 2);
        g_row_cache.reset();
        TileStars stars;
        uint8_t star = 0;
        for (uint8_t t = 0; t < crawl::kTileRows; ++t) {
            const uint8_t tr = crawl::kTileRow0 + t;
            const uint8_t c0 = vdp_pgm_byte(&crawl::kSpanC0[t]), c1 = vdp_pgm_byte(&crawl::kSpanC1[t]);
            stars.load(tr, c0, c1, star);
            for (uint8_t l = 0; l < 8; ++l) {
                const uint8_t i = static_cast<uint8_t>(tr * 8 + l - crawl::kTop);
                CrawlLine& cl = g_crawl_lines[l];
                const int16_t first = static_cast<int16_t>((scroll_q8 - vdp_pgm_word(&crawl::kDepth[i])) >> 8);
                const uint8_t flags = vdp_pgm_byte(&crawl::kFlags[i]);
                cl.buf = g_row_cache.get(crawl::kSrc, crawl::kSrcBytes, crawl::kSrcRows, first, flags, x0, crawl::kBlank);
                cl.u = vdp_pgm_word(&crawl::kU0[i]);
                cl.du = vdp_pgm_word(&crawl::kDu[i]);
                cl.mask = vdp_pgm_byte(&crawl::kMask[i]);
            }
            emit_columns(tr, c0, c1, stars);
        }
    }

    // Scrolls the crawl, its position set by the clock. True if stopped.
    bool crawl() {
        const uint32_t t0 = p_.now_us();
        for (;;) {
            if (p_.stop()) return true;
            p_.frame();
            const uint32_t start = p_.now_us();
            const uint32_t ms = (start - t0) / 1000;
            const int32_t scroll = crawl_cfg::kStartScroll * 256L +
                                   static_cast<int32_t>(ms * crawl_cfg::kCrawlRowsPerSecQ8 / 1000);
            draw_crawl(scroll);
            const uint32_t busy = p_.now_us() - start;
            ++stats_.updates;
            stats_.busy_sum += busy;
            if (busy > stats_.busy_max) stats_.busy_max = busy;
            stats_.crawl_us = p_.now_us() - t0;
            if (scroll >= crawl::kEndScroll * 256L) return false;
        }
    }
};

}  // namespace demo
}  // namespace vdp
