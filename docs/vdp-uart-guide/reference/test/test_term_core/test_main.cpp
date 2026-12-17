// The terminal's board-independent core (OpenSpec change rev2-terminal: terminal-emulation and
// terminal-keyboard). lib/term_core builds with TERM_CORE_NO_HARDWARE, which makes test/host's Arduino.h
// refuse to compile, so this suite building at all shows the core uses no Arduino header (firmware-build).
#include <unity.h>

#include <stdio.h>
#include <string.h>

#include <fstream>
#include <initializer_list>
#include <string>

#include <term_charmap.h>
#include <term_clock.h>
#include <term_glyphs.h>
#include <term_output.h>
#include <term_parser.h>
#include <term_profiles.h>
#include <term_scan.h>
#include <term_screen.h>
#include <term_setup.h>
#include <term_settings.h>
#include <term_status.h>
#include <term_terminal.h>
#include <term_utf8.h>
#include <term_width.h>
#include <vdp_crc.h>
#include <vdp_text.h>

using namespace term;

static uint8_t row_of(uint8_t glyph, uint8_t row) { return glyphs::pattern_byte(static_cast<uint16_t>(glyph * glyphs::kRows + row)); }

void setUp() {}
void tearDown() {}

// rev2-terminal "Shipped settings": testing from a Mac or Linux host.
static void test_shipped_settings() {
    const Settings& s = kMacLinux;
    TEST_ASSERT_EQUAL_UINT32(115200, s.baud);
    TEST_ASSERT_TRUE(s.flow == Flow::RtsCts);
    TEST_ASSERT_TRUE(s.decoding == Decoding::Utf8);
    TEST_ASSERT_FALSE(s.lnm);
    TEST_ASSERT_FALSE(s.cr_implies_lf);
    TEST_ASSERT_TRUE(s.autowrap);
    TEST_ASSERT_TRUE(s.layout == Layout::Xterm);
    TEST_ASSERT_FALSE(s.backspace_sends_bs);
    TEST_ASSERT_FALSE(s.lock_at_start);
    TEST_ASSERT_FALSE(s.local_echo);
    TEST_ASSERT_EQUAL_STRING("", s.answerback);
    TEST_ASSERT_EQUAL_UINT8(15, s.text_colour);     // white
    TEST_ASSERT_EQUAL_UINT8(4, s.backdrop_colour);  // dark blue
}

// rev2-terminal "Line-drawing glyphs join": each line glyph's arms reach the cell's edges, on row 3 and pixel
// column 2, and it has no other pixels, so neighbouring cells join with no gaps.
static void test_line_glyphs_join() {
    struct Arms {
        uint8_t code;
        bool left, right, up, down;
    };
    const Arms lines[] = {
        {0x6A, 1, 0, 1, 0}, {0x6B, 1, 0, 0, 1}, {0x6C, 0, 1, 0, 1}, {0x6D, 0, 1, 1, 0}, {0x6E, 1, 1, 1, 1},
        {0x71, 1, 1, 0, 0}, {0x74, 0, 1, 1, 1}, {0x75, 1, 0, 1, 1}, {0x76, 1, 1, 1, 0}, {0x77, 1, 1, 0, 1},
        {0x78, 0, 0, 1, 1},
    };
    const uint8_t col = glyphs::kLineColumnBit;
    for (const Arms& a : lines) {
        char what[48];
        snprintf(what, sizeof what, "DEC graphic 0x%02X", a.code);
        const uint8_t g = glyphs::dec_graphic(a.code);
        const uint8_t mid = row_of(g, glyphs::kLineRow);
        TEST_ASSERT_EQUAL_HEX8_MESSAGE(a.left ? 0xC0 : 0x00, mid & 0xC0, what);   // pixel columns 0-1
        TEST_ASSERT_EQUAL_HEX8_MESSAGE(a.right ? 0x1C : 0x00, mid & 0x1C, what);  // pixel columns 3-5
        TEST_ASSERT_EQUAL_HEX8_MESSAGE(col, mid & col, what);                     // the arms meet on column 2
        TEST_ASSERT_EQUAL_HEX8_MESSAGE(0, mid & 0x03, what);                      // text mode doesn't show these
        for (uint8_t r = 0; r < glyphs::kRows; ++r) {
            if (r == glyphs::kLineRow) continue;
            const bool want = r < glyphs::kLineRow ? a.up : a.down;
            TEST_ASSERT_EQUAL_HEX8_MESSAGE(want ? col : 0, row_of(g, r), what);
        }
    }
}

// 0x80-0xFF are 0x00-0x7F inverted in the six bits text mode shows.
static void test_upper_half_is_inverted() {
    for (uint16_t i = 0; i < glyphs::kTableBytes / 2; ++i)
        TEST_ASSERT_EQUAL_HEX8(glyphs::pattern_byte(i) ^ glyphs::kInvert, glyphs::pattern_byte(static_cast<uint16_t>(i + 1024)));
    for (uint16_t i = 0; i < glyphs::kTableBytes; ++i) TEST_ASSERT_EQUAL_HEX8(0, glyphs::pattern_byte(i) & 0x03);
}

// 0x20-0x7E are the font's ASCII.
static void test_ascii_is_the_font() {
    for (uint16_t i = 0x20 * glyphs::kRows; i < 0x7F * glyphs::kRows; ++i)
        TEST_ASSERT_EQUAL_HEX8(vdp::text::font_byte(i), glyphs::pattern_byte(i));
}

// The error glyph is the font's "?" mirrored within its five columns: DEC's reversed question mark.
static void test_error_glyph_is_a_reversed_question_mark() {
    for (uint8_t r = 0; r < glyphs::kRows; ++r) {
        const uint8_t q = vdp::text::font_byte(static_cast<uint16_t>('?' * glyphs::kRows + r));
        uint8_t m = 0;
        for (uint8_t c = 0; c < 5; ++c)
            if (q & (0x80 >> c)) m = static_cast<uint8_t>(m | (0x80 >> (4 - c)));
        TEST_ASSERT_EQUAL_HEX8(m, row_of(glyphs::kError, r));
    }
}

// DEC Special Graphics 0x5F-0x7E use patterns 0x00-0x1F; other codes keep their ASCII glyph.
static void test_dec_graphic_mapping() {
    TEST_ASSERT_EQUAL_HEX8(0x00, glyphs::dec_graphic(0x5F));
    TEST_ASSERT_EQUAL_HEX8(0x12, glyphs::dec_graphic(0x71));  // q: the horizontal line
    TEST_ASSERT_EQUAL_HEX8(0x1F, glyphs::dec_graphic(0x7E));
    TEST_ASSERT_EQUAL_HEX8(0x5E, glyphs::dec_graphic(0x5E));  // ^ is still ^
    TEST_ASSERT_EQUAL_HEX8(0x41, glyphs::dec_graphic(0x41));
    for (uint8_t r = 0; r < glyphs::kRows; ++r) TEST_ASSERT_EQUAL_HEX8(0, row_of(0x00, r));  // 0x5F is blank
}

static Terminal g_term;

// What the terminal sends out of the core.
struct Recorder : Output {
    std::string sent, log;
    int bells = 0, breaks = 0;
    void send(const char* bytes, uint8_t n) override { sent.append(bytes, n); }
    void bell() override { ++bells; }
    void request_break() override { ++breaks; }
    void ignored(const char* text) override { log += std::string(text) + "\n"; }
};
static Recorder g_out;

static Terminal& fresh(bool autowrap = true) {
    Settings s = kMacLinux;
    s.autowrap = autowrap;
    g_term.reset(s);
    g_out = Recorder();
    g_term.set_output(g_out);
    return g_term;
}

static void send(Terminal& t, const char* text) {
    while (*text) t.receive(static_cast<uint8_t>(*text++));
}

static void send_n(Terminal& t, char c, uint16_t n) {
    while (n--) t.receive(static_cast<uint8_t>(c));
}

// Moves the cursor to a row (0-based) with LFs from home.
static void to_row(Terminal& t, uint8_t r) {
    while (t.screen().cursor_row() < r) t.receive('\n');
}

// terminal-emulation "The screen's size": power-up state.
static void test_power_up_state() {
    Terminal& t = fresh();
    for (uint8_t r = 0; r < kRows; ++r)
        for (uint8_t c = 0; c < kCols; ++c) TEST_ASSERT_EQUAL_HEX8(glyphs::kBlank, t.screen().cell(r, c));
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().cursor_row());
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().cursor_col());
    TEST_ASSERT_EQUAL_HEX32(0x00FFFFFF, t.screen().dirty());  // the whole screen needs drawing
}

// "Writing a character": wrap at the last column.
static void test_wrap_at_last_column() {
    Terminal& t = fresh(true);
    send_n(t, 'X', 39);
    TEST_ASSERT_EQUAL_UINT8(39, t.screen().cursor_col());
    TEST_ASSERT_FALSE(t.screen().wrap_pending());
    t.receive('X');  // the 40th: the cursor stays in the last column
    TEST_ASSERT_EQUAL_UINT8(39, t.screen().cursor_col());
    TEST_ASSERT_TRUE(t.screen().wrap_pending());
    t.receive('Y');  // the 41st
    for (uint8_t c = 0; c < kCols; ++c) TEST_ASSERT_EQUAL_HEX8('X', t.screen().cell(0, c));
    TEST_ASSERT_EQUAL_HEX8('Y', t.screen().cell(1, 0));
    TEST_ASSERT_EQUAL_UINT8(1, t.screen().cursor_row());
    TEST_ASSERT_EQUAL_UINT8(1, t.screen().cursor_col());
}

// "Writing a character": no wrap.
static void test_no_wrap() {
    Terminal& t = fresh(false);
    send_n(t, 'X', 40);
    t.receive('Y');
    TEST_ASSERT_EQUAL_HEX8('Y', t.screen().cell(0, 39));
    TEST_ASSERT_EQUAL_HEX8('X', t.screen().cell(0, 38));
    for (uint8_t c = 0; c < kCols; ++c) TEST_ASSERT_EQUAL_HEX8(glyphs::kBlank, t.screen().cell(1, c));
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().cursor_row());
    TEST_ASSERT_EQUAL_UINT8(39, t.screen().cursor_col());
}

// A CR in the last column cancels the pending wrap, so CR LF after exactly 40 characters gives one line
// break, not two.
static void test_cr_cancels_pending_wrap() {
    Terminal& t = fresh(true);
    send_n(t, 'X', 40);
    send(t, "\r\nZ");
    TEST_ASSERT_EQUAL_HEX8('Z', t.screen().cell(1, 0));
    TEST_ASSERT_EQUAL_UINT8(1, t.screen().cursor_row());
}

// "C0 controls": backspace at the left margin.
static void test_backspace_at_left_margin() {
    Terminal& t = fresh();
    t.receive('\b');
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().cursor_col());
    send(t, "AB\b");
    TEST_ASSERT_EQUAL_UINT8(1, t.screen().cursor_col());
}

// "C0 controls": LF, VT and FF all act as LF, and FF doesn't clear the screen.
static void test_form_feed() {
    const uint8_t controls[] = {'\n', 0x0B, 0x0C};
    for (uint8_t k : controls) {
        Terminal& t = fresh();
        send(t, "AB");
        to_row(t, 2);
        t.receive(k);
        TEST_ASSERT_EQUAL_UINT8(3, t.screen().cursor_row());
        TEST_ASSERT_EQUAL_UINT8(2, t.screen().cursor_col());  // LF keeps the column (LNM is off)
        TEST_ASSERT_EQUAL_HEX8('A', t.screen().cell(0, 0));
    }
}

// "Tab stops": the stops at power-up, and the last column with none left.
static void test_tab() {
    Terminal& t = fresh();
    t.receive('\t');
    TEST_ASSERT_EQUAL_UINT8(8, t.screen().cursor_col());  // column 9
    const uint8_t stops[] = {16, 24, 32, 39, 39};
    for (uint8_t s : stops) {
        t.receive('\t');
        TEST_ASSERT_EQUAL_UINT8(s, t.screen().cursor_col());
        TEST_ASSERT_EQUAL_UINT8(0, t.screen().cursor_row());  // no wrap
    }
}

// LF on the last row scrolls the whole screen: every row moves up, the bottom row is blank, and every
// row is dirty.
static void test_scroll_full_screen() {
    Terminal& t = fresh();
    for (uint8_t r = 0; r < kRows; ++r) {
        t.receive(static_cast<uint8_t>('A' + r));
        if (r < kRows - 1) send(t, "\r\n");
    }
    t.screen().clear_dirty();
    t.receive('\n');
    TEST_ASSERT_EQUAL_UINT8(kRows - 1, t.screen().cursor_row());
    for (uint8_t r = 0; r < kRows - 1; ++r) TEST_ASSERT_EQUAL_HEX8('B' + r, t.screen().cell(r, 0));
    for (uint8_t c = 0; c < kCols; ++c) TEST_ASSERT_EQUAL_HEX8(glyphs::kBlank, t.screen().cell(kRows - 1, c));
    TEST_ASSERT_EQUAL_HEX32(0x00FFFFFF, t.screen().dirty());
}

// Wrapping off the last row scrolls too; a flood of 40-column lines keeps the right text on screen.
static void test_wrap_scrolls() {
    Terminal& t = fresh();
    for (uint16_t line = 0; line < 100; ++line) send_n(t, static_cast<char>('0' + line % 10), kCols);
    // 100 lines of 40: the last 24 are lines 76-99, but the 100th's wrap is still pending, so the top row
    // shows line 76.
    for (uint8_t r = 0; r < kRows; ++r) TEST_ASSERT_EQUAL_HEX8('0' + (76 + r) % 10, t.screen().cell(r, 0));
    TEST_ASSERT_TRUE(t.screen().wrap_pending());
}

// Writing marks only its row dirty, and reverse adds 0x80 to the name-table byte.
static void test_dirty_rows_and_reverse() {
    Terminal& t = fresh();
    to_row(t, 5);
    t.screen().clear_dirty();
    t.receive('A');
    TEST_ASSERT_EQUAL_HEX32(1ul << 5, t.screen().dirty());
    t.screen().set_reverse(true);
    t.receive('B');
    TEST_ASSERT_EQUAL_HEX8('B' | glyphs::kReverse, t.screen().cell(5, 1));
    TEST_ASSERT_EQUAL_HEX8('A', t.screen().cell(5, 0));
}

// Controls this stage doesn't act on, and DEL, change nothing on screen.
static void test_other_bytes_ignored() {
    Terminal& t = fresh();
    const uint8_t bytes[] = {0x00, 0x07, 0x7F};
    for (uint8_t b : bytes) t.receive(b);
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().cursor_col());
    TEST_ASSERT_EQUAL_HEX8(glyphs::kBlank, t.screen().cell(0, 0));
}

static Terminal& fresh_7bit() {
    Settings s = kMacLinux;
    s.decoding = Decoding::SevenBit;
    g_term.reset(s);
    g_out = Recorder();
    g_term.set_output(g_out);
    return g_term;
}

static void send_bytes(Terminal& t, std::initializer_list<uint8_t> bytes) {
    for (uint8_t b : bytes) t.receive(b);
}

// Row 0's first n cells as a string, with the error glyph as '?' and DEC graphics as their final
// characters in braces, e.g. "{l}".
static std::string row0(Terminal& t, uint8_t n) {
    std::string s;
    for (uint8_t c = 0; c < n; ++c) {
        const uint8_t g = t.screen().cell(0, c);
        if (g == glyphs::kError) s += '?';
        else if (g < 0x20) s += std::string("{") + static_cast<char>(g + 0x5F) + "}";
        else s += static_cast<char>(g);
    }
    return s;
}

// terminal-emulation "Decoding received bytes": 7-bit decoding.
static void test_seven_bit_decoding() {
    Terminal& t = fresh_7bit();
    send(t, "XY");
    send_bytes(t, {0xC8, 0xC9, 0x8D});
    TEST_ASSERT_EQUAL_STRING("XYHI", row0(t, 4).c_str());
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().cursor_col());
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().cursor_row());
}

// "Decoding received bytes": UTF-8 decoding.
static void test_utf8_decoding() {
    Terminal& t = fresh();
    send_bytes(t, {0xE2, 0x94, 0x80});  // U+2500
    TEST_ASSERT_EQUAL_STRING("{q} ", row0(t, 2).c_str());
    TEST_ASSERT_EQUAL_UINT8(1, t.screen().cursor_col());
}

// "Characters shown on the glyph set": box drawing, and a character with no glyph.
static void test_glyph_set() {
    Terminal& t = fresh();
    send(t, "\xE2\x94\x8C\xE2\x94\x80\xE2\x94\x90");  // ┌─┐
    TEST_ASSERT_EQUAL_STRING("{l}{q}{k}", row0(t, 3).c_str());
    send(t, "\xC3\xA9");  // é
    TEST_ASSERT_EQUAL_STRING("{l}{q}{k}?", row0(t, 4).c_str());
    TEST_ASSERT_EQUAL_UINT8(4, t.screen().cursor_col());
}

// Every box-drawing shape, and its heavy, double, dashed and rounded forms, takes the light glyph.
static void test_box_drawing_shapes() {
    struct Pair {
        uint32_t cp;
        char dec;
    };
    const Pair pairs[] = {
        {0x2500, 'q'}, {0x2501, 'q'}, {0x2550, 'q'}, {0x254C, 'q'}, {0x2502, 'x'}, {0x2503, 'x'}, {0x2551, 'x'},
        {0x250C, 'l'}, {0x250F, 'l'}, {0x2554, 'l'}, {0x256D, 'l'}, {0x2510, 'k'}, {0x2557, 'k'}, {0x256E, 'k'},
        {0x2514, 'm'}, {0x255A, 'm'}, {0x2570, 'm'}, {0x2518, 'j'}, {0x255D, 'j'}, {0x256F, 'j'}, {0x251C, 't'},
        {0x2560, 't'}, {0x2524, 'u'}, {0x2563, 'u'}, {0x252C, 'w'}, {0x2566, 'w'}, {0x2534, 'v'}, {0x2569, 'v'},
        {0x253C, 'n'}, {0x254B, 'n'}, {0x256C, 'n'},
    };
    for (const Pair& p : pairs) {
        char what[16];
        snprintf(what, sizeof what, "U+%04X", static_cast<unsigned>(p.cp));
        TEST_ASSERT_EQUAL_HEX8_MESSAGE(glyphs::dec_graphic(static_cast<uint8_t>(p.dec)), glyph_for(p.cp), what);
    }
    const uint32_t none[] = {0x2571, 0x2573, 0x2574, 0x257F};  // diagonals and half-lines
    for (uint32_t cp : none) TEST_ASSERT_EQUAL_HEX8(glyphs::kError, glyph_for(cp));
}

// The rest of the map: DEC's symbols, ncurses' scan lines and control pictures, and ASCII punctuation.
static void test_other_glyphs() {
    TEST_ASSERT_EQUAL_HEX8(glyphs::dec_graphic('}'), glyph_for(0x00A3));
    TEST_ASSERT_EQUAL_HEX8(glyphs::dec_graphic('f'), glyph_for(0x00B0));
    TEST_ASSERT_EQUAL_HEX8(glyphs::dec_graphic('~'), glyph_for(0x00B7));
    TEST_ASSERT_EQUAL_HEX8(glyphs::dec_graphic('{'), glyph_for(0x03C0));
    TEST_ASSERT_EQUAL_HEX8(glyphs::dec_graphic('|'), glyph_for(0x2260));
    TEST_ASSERT_EQUAL_HEX8(glyphs::dec_graphic('o'), glyph_for(0x23BA));
    TEST_ASSERT_EQUAL_HEX8(glyphs::dec_graphic('s'), glyph_for(0x23BD));
    TEST_ASSERT_EQUAL_HEX8(glyphs::dec_graphic('h'), glyph_for(0x2424));
    TEST_ASSERT_EQUAL_HEX8(glyphs::dec_graphic('a'), glyph_for(0x2592));
    TEST_ASSERT_EQUAL_HEX8(glyphs::dec_graphic('`'), glyph_for(0x25C6));
    TEST_ASSERT_EQUAL_HEX8(' ', glyph_for(0x00A0));
    TEST_ASSERT_EQUAL_HEX8('\'', glyph_for(0x2019));
    TEST_ASSERT_EQUAL_HEX8('"', glyph_for(0x201C));
    TEST_ASSERT_EQUAL_HEX8('-', glyph_for(0x2014));
    TEST_ASSERT_EQUAL_HEX8('-', glyph_for(0x2212));
    TEST_ASSERT_EQUAL_HEX8('.', glyph_for(0x2026));
    const uint32_t none[] = {0x00A1, 0x00E9, 0x2016, 0x2027, 0x25C7, 0xFFFD, 0x1F600};
    for (uint32_t cp : none) TEST_ASSERT_EQUAL_HEX8(glyphs::kError, glyph_for(cp));
}

// "Character width follows the host": a wide character and a combining mark.
static void test_wide_and_combining() {
    Terminal& t = fresh();
    send(t, "\xE4\xB8\xAD");  // 中
    TEST_ASSERT_EQUAL_STRING("? ", row0(t, 2).c_str());
    TEST_ASSERT_EQUAL_UINT8(2, t.screen().cursor_col());
    fresh();
    send(t, "e\xCC\x81");  // e, U+0301
    TEST_ASSERT_EQUAL_STRING("e ", row0(t, 2).c_str());
    TEST_ASSERT_EQUAL_UINT8(1, t.screen().cursor_col());
}

// A wide character with one column left goes on the next row, leaving the last column as it was.
static void test_wide_at_the_last_column() {
    Terminal& t = fresh();
    send_n(t, '.', 39);
    send(t, "\xE4\xB8\xAD");
    TEST_ASSERT_EQUAL_HEX8(glyphs::kBlank, t.screen().cell(0, 39));
    TEST_ASSERT_EQUAL_HEX8(glyphs::kError, t.screen().cell(1, 0));
    TEST_ASSERT_EQUAL_HEX8(glyphs::kBlank, t.screen().cell(1, 1));
    TEST_ASSERT_EQUAL_UINT8(1, t.screen().cursor_row());
    TEST_ASSERT_EQUAL_UINT8(2, t.screen().cursor_col());
}

static void test_widths() {
    struct W {
        uint32_t cp;
        uint8_t w;
    };
    const W ws[] = {
        {0x00A0, 1}, {0x00AD, 1}, {0x00E9, 1}, {0x0301, 0}, {0x1100, 2}, {0x1160, 0}, {0x200B, 0}, {0x200D, 0},
        {0x2500, 1}, {0x3000, 2}, {0x4E2D, 2}, {0xAC00, 2}, {0xFE0F, 0}, {0xFEFF, 0}, {0xFF21, 2}, {0xFF61, 1},
        {0x1F600, 2}, {0x1F680, 2}, {0x1F3FB, 2}, {0x10000, 1}, {0x20000, 2}, {0x2FFFD, 2}, {0x2FFFE, 1},
        {0xE0001, 0}, {0xE0100, 0}, {0xE01F0, 1}, {0x10FFFD, 1},
    };
    for (const W& w : ws) {
        char what[16];
        snprintf(what, sizeof what, "U+%04X", static_cast<unsigned>(w.cp));
        TEST_ASSERT_EQUAL_UINT8_MESSAGE(w.w, width(w.cp), what);
    }
}

// Decodes bytes into a string: code points below 0x80 as themselves, others as <hex>, errors as '?'.
static std::string decode(std::initializer_list<uint8_t> bytes) {
    Utf8 d;
    std::string s;
    for (uint8_t b : bytes) {
        uint32_t out[2];
        const uint8_t n = d.feed(b, out);
        for (uint8_t i = 0; i < n; ++i) {
            char tmp[16];
            if (out[i] == Utf8::kError) s += '?';
            else if (out[i] < 0x80) s += static_cast<char>(out[i]);
            else {
                snprintf(tmp, sizeof tmp, "<%X>", static_cast<unsigned>(out[i]));
                s += tmp;
            }
        }
    }
    return s;
}

// "Malformed UTF-8", and the maximal-subpart rule with [Unicode]'s examples (Tables 3-8 to 3-11, p. 129).
static void test_malformed_utf8() {
    TEST_ASSERT_EQUAL_STRING("A?B", decode({0x41, 0x80, 0x42}).c_str());  // a stray continuation byte
    TEST_ASSERT_EQUAL_STRING("????????A", decode({0xC0, 0xAF, 0xE0, 0x80, 0xBF, 0xF0, 0x81, 0x82, 0x41}).c_str());  // Table 3-8
    TEST_ASSERT_EQUAL_STRING("????????A", decode({0xED, 0xA0, 0x80, 0xED, 0xBF, 0xBF, 0xED, 0xAF, 0x41}).c_str());  // Table 3-9
    TEST_ASSERT_EQUAL_STRING("?????A??B", decode({0xF4, 0x91, 0x92, 0x93, 0xFF, 0x41, 0x80, 0xBF, 0x42}).c_str());  // Table 3-10
    TEST_ASSERT_EQUAL_STRING("????A", decode({0xE1, 0x80, 0xE2, 0xF0, 0x91, 0x92, 0xF1, 0xBF, 0x41}).c_str());      // Table 3-11
    TEST_ASSERT_EQUAL_STRING("??", decode({0xC0, 0x80}).c_str());              // overlong, 2 bytes
    TEST_ASSERT_EQUAL_STRING("???", decode({0xE0, 0x80, 0x80}).c_str());       // overlong, 3 bytes
    TEST_ASSERT_EQUAL_STRING("????", decode({0xF0, 0x80, 0x80, 0x80}).c_str()); // overlong, 4 bytes
    TEST_ASSERT_EQUAL_STRING("???", decode({0xED, 0xA0, 0x80}).c_str());       // a surrogate
    TEST_ASSERT_EQUAL_STRING("????", decode({0xF4, 0x90, 0x80, 0x80}).c_str()); // above U+10FFFF
    TEST_ASSERT_EQUAL_STRING("??", decode({0xF5, 0xFF}).c_str());
    TEST_ASSERT_EQUAL_STRING("?A", decode({0xE2, 0x94, 0x41}).c_str());        // cut short
    TEST_ASSERT_EQUAL_STRING("<7FF><800><FFFF><10000><10FFFF><D7FF><E000>",
                             decode({0xDF, 0xBF, 0xE0, 0xA0, 0x80, 0xEF, 0xBF, 0xBF, 0xF0, 0x90, 0x80, 0x80, 0xF4, 0x8F, 0xBF, 0xBF,
                                     0xED, 0x9F, 0xBF, 0xEE, 0x80, 0x80}).c_str());  // the edges that are allowed
}

// On screen: each malformed subpart is one error glyph, and C1 code points show nothing.
static void test_malformed_on_screen() {
    Terminal& t = fresh();
    send_bytes(t, {0x41, 0x80, 0x42});
    TEST_ASSERT_EQUAL_STRING("A?B", row0(t, 3).c_str());
    fresh();
    send_bytes(t, {0xC2, 0x80, 0xC2, 0x9F, 0xC2, 0x9B});  // U+0080, U+009F and CSI as a C1 code point
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().cursor_col());
    TEST_ASSERT_EQUAL_HEX8(glyphs::kBlank, t.screen().cell(0, 0));
}

// Feeds a string to a parser, character by character, and returns the actions as letters:
// '.' None, 'p' Print, 'x' Execute, 'E' Esc, 'C' Csi, '!' Error, 'i' Ignored.
static std::string actions(Parser& p, const char* s) {
    std::string out;
    p.reset();
    for (; *s; ++s) {
        switch (p.feed(static_cast<uint8_t>(*s))) {
            case Action::None: out += '.'; break;
            case Action::Print: out += 'p'; break;
            case Action::Execute: out += 'x'; break;
            case Action::Esc: out += 'E'; break;
            case Action::Csi: out += 'C'; break;
            case Action::Error: out += '!'; break;
            case Action::Ignored: out += 'i'; break;
        }
    }
    return out;
}

// The actions for a sequence where only the last character does anything: "....C".
static std::string last(const char* s, char action) { return std::string(strlen(s) - 1, '.') + action; }

#define LAST_IS(action, s) TEST_ASSERT_EQUAL_STRING(last(s, action).c_str(), actions(p, s).c_str())

// The structure of escape and control sequences ([RM] §2.5).
static void test_parser_sequences() {
    Parser p;
    TEST_ASSERT_EQUAL_STRING("....C", actions(p, "\x1b[12H").c_str());
    TEST_ASSERT_EQUAL_UINT8(1, p.count());
    TEST_ASSERT_EQUAL_UINT16(12, p.param(0, 1));
    TEST_ASSERT_EQUAL_HEX8('H', p.final_byte());
    TEST_ASSERT_EQUAL_STRING("..C", actions(p, "\x1b[m").c_str());  // no parameters
    TEST_ASSERT_EQUAL_UINT8(0, p.count());
    TEST_ASSERT_EQUAL_UINT16(1, p.param(0, 1));
    actions(p, "\x1b[1;;3;9999999H");  // empty, and capped at 9999
    TEST_ASSERT_EQUAL_UINT8(4, p.count());
    TEST_ASSERT_EQUAL_UINT16(1, p.raw(0));
    TEST_ASSERT_EQUAL_UINT16(0, p.raw(1));
    TEST_ASSERT_EQUAL_UINT16(7, p.param(1, 7));
    TEST_ASSERT_EQUAL_UINT16(3, p.raw(2));
    TEST_ASSERT_EQUAL_UINT16(9999, p.raw(3));
    actions(p, "\x1b[;5H");
    TEST_ASSERT_EQUAL_UINT8(2, p.count());
    TEST_ASSERT_EQUAL_UINT16(5, p.raw(1));
    actions(p, "\x1b[1;2;3;4;5;6;7;8;9;10;11;12;13;14;15;16;17;18m");  // the 17th and 18th are dropped
    TEST_ASSERT_EQUAL_UINT8(16, p.count());
    TEST_ASSERT_EQUAL_UINT16(16, p.raw(15));
    LAST_IS('C', "\x1b[>c");
    TEST_ASSERT_EQUAL_HEX8('>', p.private_marker());
    actions(p, "\x1b[?25l");
    TEST_ASSERT_EQUAL_HEX8('?', p.private_marker());
    TEST_ASSERT_EQUAL_UINT16(25, p.raw(0));
    TEST_ASSERT_EQUAL_STRING("...C", actions(p, "\x1b[!p").c_str());  // DECSTR's intermediate
    TEST_ASSERT_EQUAL_HEX8('!', p.intermediate());
    TEST_ASSERT_EQUAL_STRING("..E", actions(p, "\x1b(0").c_str());   // a designation
    TEST_ASSERT_EQUAL_HEX8('(', p.intermediate());
    TEST_ASSERT_EQUAL_HEX8('0', p.final_byte());
    TEST_ASSERT_EQUAL_STRING(".E", actions(p, "\x1b" "7").c_str());  // DECSC
    TEST_ASSERT_EQUAL_HEX8('7', p.final_byte());
    TEST_ASSERT_EQUAL_HEX8(0, p.intermediate());
}

// Sequences the parser can't take are consumed whole and reported, never shown.
static void test_parser_ignores() {
    Parser p;
    LAST_IS('i', "\x1b[1$$p");       // two intermediates
    LAST_IS('i', "\x1b(%5");         // two in an escape sequence
    LAST_IS('i', "\x1b[38:2:1:2m");  // a colon
    LAST_IS('i', "\x1b[1?h");        // a late private marker
    LAST_IS('i', "\x1b[!1p");        // a parameter after an intermediate
    TEST_ASSERT_EQUAL_STRING("\x1b[!1p", p.text());
    // Strings: DCS, SOS, PM and APC end at ST; OSC at ST or BEL
    LAST_IS('i', "\x1bP1$qm\x1b\\");
    LAST_IS('i', "\x1b]0;title\x07");
    TEST_ASSERT_EQUAL_STRING("\x1b]0;title", p.text());
    LAST_IS('i', "\x1bX\x1b\\");
    LAST_IS('i', "\x1b^\x1b\\");
    LAST_IS('i', "\x1b_\x1b\\");
    TEST_ASSERT_EQUAL_STRING("....", actions(p, "\x1bP\x07\x0d").c_str());  // BEL doesn't end a DCS; C0 is ignored
    // A long string's text is cut at 31 characters
    std::string osc = "\x1b]2;";
    osc.append(60, 'x');
    osc += '\x07';
    actions(p, osc.c_str());
    TEST_ASSERT_EQUAL_size_t(31, strlen(p.text()));
    TEST_ASSERT_EQUAL_HEX8('~', p.text()[30]);
}

// "CAN, SUB and ESC inside a sequence" ([RM] Table 4-1), and C0 controls acting inside one.
static void test_parser_can_sub_esc() {
    Parser p;
    TEST_ASSERT_EQUAL_STRING("....p", actions(p, "\x1b[5\x18" "A").c_str());  // CAN: cancelled
    TEST_ASSERT_EQUAL_STRING("...!p", actions(p, "\x1b[5\x1a" "A").c_str());  // SUB: the error glyph
    TEST_ASSERT_EQUAL_STRING("....!", actions(p, "\x1b]0;\x1a").c_str());      // SUB in a string
    TEST_ASSERT_EQUAL_STRING("...p", actions(p, "\x1bP\x18" "A").c_str());    // CAN in a DCS
    TEST_ASSERT_EQUAL_STRING(".....C", actions(p, "\x1b[5\x1b[H").c_str());    // ESC starts again
    TEST_ASSERT_EQUAL_UINT8(0, p.count());
    TEST_ASSERT_EQUAL_STRING("....E", actions(p, "\x1b]0\x1b" "7").c_str());  // ESC ends a string without ST
    TEST_ASSERT_EQUAL_HEX8('7', p.final_byte());
    TEST_ASSERT_EQUAL_STRING("..x.C", actions(p, "\x1b[\n2A").c_str());       // LF acts inside a sequence
    TEST_ASSERT_EQUAL_UINT16(2, p.raw(0));
    TEST_ASSERT_EQUAL_STRING("...", actions(p, "\x18\x1a\x7f").c_str());  // CAN, SUB and DEL are ignored in ground
}

// Characters above U+007F: C1 is ignored everywhere; others spoil an escape or control sequence.
static void test_parser_non_ascii() {
    Parser p;
    p.reset();
    TEST_ASSERT_TRUE(p.feed(0x9B) == Action::None);  // CSI as a C1 code point doesn't start a sequence
    TEST_ASSERT_TRUE(p.feed('A') == Action::Print);
    TEST_ASSERT_TRUE(p.feed(0xE9) == Action::Print);
    TEST_ASSERT_TRUE(p.feed(Utf8::kError) == Action::Print);
    p.feed(0x1B);
    p.feed('[');
    TEST_ASSERT_TRUE(p.feed(0xE9) == Action::None);
    TEST_ASSERT_TRUE(p.feed('H') == Action::Ignored);
    p.feed(0x1B);
    TEST_ASSERT_TRUE(p.feed(0xE9) == Action::Ignored);
    TEST_ASSERT_TRUE(p.feed('A') == Action::Print);
    p.feed(0x1B);
    p.feed(']');
    TEST_ASSERT_TRUE(p.feed(0xE9) == Action::None);  // a title may hold any character
    TEST_ASSERT_TRUE(p.feed(0x07) == Action::Ignored);
}

// terminal-emulation "The control-function parser": the spec's scenarios, on the terminal.
static void test_unsupported_sequences_on_screen() {
    Terminal& t = fresh();
    send(t, "\x1b[?1049hA");
    TEST_ASSERT_EQUAL_STRING("A ", row0(t, 2).c_str());
    TEST_ASSERT_EQUAL_STRING("ESC [?1049h\n", g_out.log.c_str());
    fresh();
    send(t, "\x1b]0;title\x07" "A");
    TEST_ASSERT_EQUAL_STRING("A ", row0(t, 2).c_str());
    TEST_ASSERT_EQUAL_STRING("ESC ]0;title\n", g_out.log.c_str());
    fresh();
    send(t, "\x1b]0;title\x1b\\A");
    TEST_ASSERT_EQUAL_STRING("A ", row0(t, 2).c_str());
    TEST_ASSERT_EQUAL_STRING("ESC ]0;titleESC \\\n", g_out.log.c_str());
}

// "CAN, SUB and ESC inside a sequence": a cancelled sequence, and SUB's error glyph, on the terminal.
static void test_cancelled_sequences_on_screen() {
    Terminal& t = fresh();
    send(t, "\x1b[5\x18" "A");
    TEST_ASSERT_EQUAL_STRING("A ", row0(t, 2).c_str());
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().cursor_row());
    TEST_ASSERT_EQUAL_STRING("", g_out.log.c_str());  // a cancelled sequence isn't logged
    fresh();
    send(t, "\x1b[5\x1a" "A");
    TEST_ASSERT_EQUAL_STRING("?A", row0(t, 2).c_str());
}

static Terminal& with(void (*change)(Settings&)) {
    Settings s = kMacLinux;
    change(s);
    g_term.reset(s);
    g_out = Recorder();
    g_term.set_output(g_out);
    return g_term;
}

// "Newline mode": LF, VT and FF also return to column 1 while LNM is set.
static void test_newline_mode() {
    const char* lfs[] = {"\n", "\v", "\f"};
    for (const char* lf : lfs) {
        Terminal& t = with([](Settings& s) { s.lnm = true; });
        send(t, "AB");
        send(t, lf);
        TEST_ASSERT_EQUAL_UINT8(1, t.screen().cursor_row());
        TEST_ASSERT_EQUAL_UINT8(0, t.screen().cursor_col());
    }
}

// "CR implies LF": on, and off.
static void test_cr_implies_lf() {
    Terminal& t = with([](Settings& s) { s.cr_implies_lf = true; });
    send(t, "AB\r");
    TEST_ASSERT_EQUAL_UINT8(1, t.screen().cursor_row());
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().cursor_col());
    send(t, "CD\r\n");  // a CR LF host then gets a blank line between lines
    TEST_ASSERT_EQUAL_UINT8(3, t.screen().cursor_row());
    fresh();
    send(t, "AB\r");
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().cursor_row());
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().cursor_col());
}

// "Answerback": empty sends nothing; otherwise the message, up to 20 characters.
static void test_answerback() {
    Terminal& t = fresh();
    t.receive(0x05);
    TEST_ASSERT_EQUAL_STRING("", g_out.sent.c_str());
    with([](Settings& s) { strcpy(s.answerback, "rev2 terminal"); });
    t.receive(0x05);
    TEST_ASSERT_EQUAL_STRING("rev2 terminal", g_out.sent.c_str());
    with([](Settings& s) { memset(s.answerback, 'x', kAnswerbackMax); s.answerback[kAnswerbackMax] = 0; });
    t.receive(0x05);
    TEST_ASSERT_EQUAL_size_t(kAnswerbackMax, g_out.sent.size());
    TEST_ASSERT_EQUAL_HEX8(glyphs::kBlank, t.screen().cell(0, 0));
}

// "Bell": rings once, and the screen doesn't change.
static void test_bell() {
    Terminal& t = fresh();
    send(t, "A\a");
    TEST_ASSERT_EQUAL_INT(1, g_out.bells);
    TEST_ASSERT_EQUAL_STRING("A ", row0(t, 2).c_str());
    TEST_ASSERT_EQUAL_UINT8(1, t.screen().cursor_col());
}

// "C0 controls": the rest are ignored.
static void test_other_c0_ignored() {
    Terminal& t = fresh();
    for (uint8_t c = 0; c < 0x20; ++c) {
        if (c == 0x05 || c == 0x07 || (c >= 0x08 && c <= 0x0D) || c == 0x0E || c == 0x0F || c == 0x1B) continue;
        t.receive(c);
    }
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().cursor_row());
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().cursor_col());
    TEST_ASSERT_EQUAL_STRING("", g_out.sent.c_str());
    TEST_ASSERT_EQUAL_INT(0, g_out.bells);
    TEST_ASSERT_EQUAL_STRING("", g_out.log.c_str());
}

// Writes 'A' + r in column 1 of each row r, then homes the cursor.
static void label_rows(Terminal& t) {
    char seq[16];
    for (uint8_t r = 0; r < kRows; ++r) {
        snprintf(seq, sizeof seq, "\x1b[%u;1H%c", r + 1, 'A' + r);
        send(t, seq);
    }
    send(t, "\x1b[H");
}

// Column 1 of every row, top to bottom: "ABC...X" for labelled rows, ' ' for blank ones.
static std::string column1(Terminal& t) {
    std::string s;
    for (uint8_t r = 0; r < kRows; ++r) s += static_cast<char>(t.screen().cell(r, 0));
    return s;
}

#define AT(row, col)                                                    \
    do {                                                                \
        TEST_ASSERT_EQUAL_UINT8_MESSAGE(row, t.screen().cursor_row(), "row"); \
        TEST_ASSERT_EQUAL_UINT8_MESSAGE(col, t.screen().cursor_col(), "col"); \
    } while (0)

// terminal-emulation "Cursor movement": the scenarios, the defaults, and the edges.
static void test_cursor_movement() {
    Terminal& t = fresh();
    send(t, "\x1b[5;1H\x1b[99A");  // move past the edge
    AT(0, 0);
    send(t, "\x1b[3;7H\x1b[10G");  // absolute column
    AT(2, 9);
    send(t, "\x1b[H");
    AT(0, 0);
    send(t, "\x1b[B\x1b[0B\x1b[2B");  // missing and 0 count as 1
    AT(4, 0);
    send(t, "\x1b[C\x1b[3C\x1b[99C");
    AT(4, 39);
    send(t, "\x1b[2D\x1b[D\x1b[9999D");
    AT(4, 0);
    send(t, "\x1b[99B");
    AT(23, 0);
    send(t, "\x1b[12;30f");  // HVP
    AT(11, 29);
    send(t, "\x1b[3`");  // HPA
    AT(11, 2);
    send(t, "\x1b[20d");  // VPA
    AT(19, 2);
    send(t, "\x1b[2E");  // CNL
    AT(21, 0);
    send(t, "\x1b[5C\x1b[3F");  // CPL
    AT(18, 0);
    send(t, "\x1b[99;99H");
    AT(23, 39);
    send(t, "\x1b[;5H");
    AT(0, 4);
    TEST_ASSERT_EQUAL_STRING("", g_out.log.c_str());
}

// Moving clears a pending wrap, so the next character lands where the cursor was put.
static void test_movement_cancels_pending_wrap() {
    Terminal& t = fresh();
    send_n(t, 'X', 40);
    TEST_ASSERT_TRUE(t.screen().wrap_pending());
    send(t, "\x1b[D" "Y");
    TEST_ASSERT_EQUAL_HEX8('Y', t.screen().cell(0, 38));
    AT(0, 39);
}

// "Scrolling margins": scroll inside a region, and moves stop at the margins.
static void test_scrolling_margins() {
    Terminal& t = fresh();
    label_rows(t);
    send(t, "\x1b[2;23r");
    AT(0, 0);  // DECSTBM homes the cursor
    send(t, "\x1b[23;1H\n");
    TEST_ASSERT_EQUAL_STRING("ACDEFGHIJKLMNOPQRSTUVW X", column1(t).c_str());
    AT(22, 0);
    send(t, "\x1b[5;1H\x1b[99A");  // from inside, CUU stops at the top margin
    AT(1, 0);
    send(t, "\x1b[99B");  // and CUD at the bottom one
    AT(22, 0);
    send(t, "\x1b[1;1H\x1b[99B");  // from above the region, CUD also stops at the bottom margin
    AT(22, 0);
    send(t, "\x1b[24;1H\x1b[99A");  // from below the region, CUU stops at the top margin once inside
    AT(1, 0);
    send(t, "\x1b[24;1H\n");  // LF on the last row, below the region, doesn't scroll
    AT(23, 0);
    TEST_ASSERT_EQUAL_STRING("ACDEFGHIJKLMNOPQRSTUVW X", column1(t).c_str());
}

// An invalid DECSTBM changes nothing and is logged; a missing parameter means the screen's edge.
static void test_invalid_margins() {
    const char* bad[] = {"\x1b[5;5r", "\x1b[10;5r", "\x1b[1;25r", "\x1b[30r", "\x1b[24r"};
    for (const char* seq : bad) {
        Terminal& t = fresh();
        send(t, "\x1b[3;4H");
        send(t, seq);
        AT(2, 3);  // not homed
        TEST_ASSERT_EQUAL_UINT8(0, t.screen().top());
        TEST_ASSERT_EQUAL_UINT8(23, t.screen().bottom());
        TEST_ASSERT_FALSE(g_out.log.empty());
    }
    Terminal& t = fresh();
    send(t, "\x1b[5r");
    TEST_ASSERT_EQUAL_UINT8(4, t.screen().top());
    TEST_ASSERT_EQUAL_UINT8(23, t.screen().bottom());
    send(t, "\x1b[;10r");
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().top());
    TEST_ASSERT_EQUAL_UINT8(9, t.screen().bottom());
    send(t, "\x1b[r");
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().top());
    TEST_ASSERT_EQUAL_UINT8(23, t.screen().bottom());
}

// "Origin mode": positions count from the top margin, the cursor stays inside, and setting it homes.
static void test_origin_mode() {
    Terminal& t = fresh();
    send(t, "\x1b[5;10r\x1b[?6h");
    AT(4, 0);  // home is the top margin
    send(t, "\x1b[1;1H");
    AT(4, 0);
    send(t, "\x1b[3;7H");
    AT(6, 6);
    send(t, "\x1b[99;1H");
    AT(9, 0);  // stays inside the margins
    send(t, "\x1b[2d");  // VPA counts from the margin too
    AT(5, 0);
    send(t, "\x1b[99A");
    AT(4, 0);
    send(t, "\x1b[?6l");
    AT(0, 0);  // resetting homes to the screen's corner
    send(t, "\x1b[1;1H");
    AT(0, 0);
    TEST_ASSERT_EQUAL_STRING("", g_out.log.c_str());
}

// "Index, reverse index and next line": RI at the top scrolls down; IND and NEL scroll up at the bottom.
static void test_index_reverse_index_next_line() {
    Terminal& t = fresh();
    label_rows(t);
    send(t, "\x1bM");  // RI on row 1
    TEST_ASSERT_EQUAL_STRING(" ABCDEFGHIJKLMNOPQRSTUVW", column1(t).c_str());
    AT(0, 0);
    send(t, "\x1b[24;5H\x1b" "D");  // IND on the last row
    TEST_ASSERT_EQUAL_STRING("ABCDEFGHIJKLMNOPQRSTUVW ", column1(t).c_str());
    AT(23, 4);
    send(t, "\x1b[10;5H\x1b" "E");  // NEL
    AT(10, 0);
    send(t, "\x1b" "D\x1bM\x1bM");
    AT(9, 0);
}

// "Scroll up and down": SU and SD move the region, and the cursor stays.
static void test_scroll_up_and_down() {
    Terminal& t = fresh();
    label_rows(t);
    send(t, "\x1b[7;9H\x1b[2S");
    TEST_ASSERT_EQUAL_STRING("CDEFGHIJKLMNOPQRSTUVWX  ", column1(t).c_str());
    AT(6, 8);
    send(t, "\x1b[T");
    TEST_ASSERT_EQUAL_STRING(" CDEFGHIJKLMNOPQRSTUVWX ", column1(t).c_str());
    send(t, "\x1b[3;5r\x1b[S");  // inside margins: only rows 3-5 move
    TEST_ASSERT_EQUAL_STRING(" CEF GHIJKLMNOPQRSTUVWX ", column1(t).c_str());
    send(t, "\x1b[r\x1b[99S");
    TEST_ASSERT_EQUAL_STRING("                        ", column1(t).c_str());
    send(t, "\x1b[1;2;3;4;5T");  // xterm's mouse highlight, not SD
    TEST_ASSERT_FALSE(g_out.log.empty());
}

// Row r's cells as text: '_' marks a reversed cell's character, so "_A" is a reversed A.
static std::string cells(Terminal& t, uint8_t r, uint8_t n) {
    std::string s;
    for (uint8_t c = 0; c < n; ++c) {
        const uint8_t v = t.screen().cell(r, c);
        if (v & glyphs::kReverse) s += '_';
        s += static_cast<char>(v & 0x7F);
    }
    return s;
}

// "Insert and delete": ICH, DCH and ECH on the cursor's row; the cursor stays.
static void test_insert_delete_characters() {
    Terminal& t = fresh();
    send(t, "ABCD\x1b[2G\x1b[P");  // the spec's scenario
    TEST_ASSERT_EQUAL_STRING("ACD  ", cells(t, 0, 5).c_str());
    AT(0, 1);
    send(t, "\x1b[2@");
    TEST_ASSERT_EQUAL_STRING("A  CD ", cells(t, 0, 6).c_str());
    AT(0, 1);
    send(t, "\x1b[1;1HABCDEF\x1b[2G\x1b[2X");
    TEST_ASSERT_EQUAL_STRING("A  DEF", cells(t, 0, 6).c_str());
    AT(0, 1);
    send(t, "\x1b[99P");  // more than the row holds
    TEST_ASSERT_EQUAL_STRING("A     ", cells(t, 0, 6).c_str());
    // Insert pushes characters off the row's end
    send(t, "\x1b[2;1H");
    send_n(t, 'x', 39);
    send(t, "Z\x1b[2;1H\x1b[@");
    TEST_ASSERT_EQUAL_HEX8('x', t.screen().cell(1, 39));
    TEST_ASSERT_EQUAL_HEX8(' ', t.screen().cell(1, 0));
    send(t, "\x1b[2;40H\x1b[5@");  // at the last column
    TEST_ASSERT_EQUAL_HEX8(' ', t.screen().cell(1, 39));
    TEST_ASSERT_EQUAL_HEX8('x', t.screen().cell(1, 38));
}

// Inserted and moved-in cells are blank and not reverse.
static void test_inserted_cells_not_reverse() {
    Terminal& t = fresh();
    t.screen().set_reverse(true);
    send(t, "ABCD\x1b[1G\x1b[@");  // ICH: a plain blank goes in at column 1
    TEST_ASSERT_EQUAL_STRING(" _A_B_C_D", cells(t, 0, 5).c_str());
    send(t, "\x1b[3G\x1b[P");  // DCH: a plain blank comes in at the row's end
    TEST_ASSERT_EQUAL_STRING(" _A_C_D ", cells(t, 0, 5).c_str());
    TEST_ASSERT_EQUAL_HEX8(' ', t.screen().cell(0, 39));
    send(t, "\x1b[4G\x1b[X");  // ECH
    TEST_ASSERT_EQUAL_STRING(" _A_C  ", cells(t, 0, 5).c_str());
}

// IL and DL move the rows from the cursor to the bottom margin, home the column, and do nothing
// outside the margins.
static void test_insert_delete_lines() {
    Terminal& t = fresh();
    label_rows(t);
    send(t, "\x1b[5;20r\x1b[2;3H\x1b[L");  // the spec's scenario: outside the margins
    TEST_ASSERT_EQUAL_STRING("ABCDEFGHIJKLMNOPQRSTUVWX", column1(t).c_str());
    AT(1, 2);
    send(t, "\x1b[7;3H\x1b[2L");
    TEST_ASSERT_EQUAL_STRING("ABCDEF  GHIJKLMNOPQRUVWX", column1(t).c_str());
    AT(6, 0);
    send(t, "\x1b[3M");
    TEST_ASSERT_EQUAL_STRING("ABCDEFHIJKLMNOPQR   UVWX", column1(t).c_str());
    send(t, "\x1b[18;1H\x1b[99L");
    TEST_ASSERT_EQUAL_STRING("ABCDEFHIJKLMNOPQR   UVWX", column1(t).c_str());
    send(t, "\x1b[5;1H\x1b[99M");
    TEST_ASSERT_EQUAL_STRING("ABCD                UVWX", column1(t).c_str());
}

// "Insert mode": the scenario, the row's last character lost, and resetting it.
static void test_insert_mode() {
    Terminal& t = fresh();
    send(t, "AC\x1b[2G\x1b[4hB");
    TEST_ASSERT_EQUAL_STRING("ABC", cells(t, 0, 3).c_str());
    AT(0, 2);
    send(t, "\x1b[2;1H");
    send_n(t, 'x', 39);
    send(t, "Z\x1b[2;1HY");
    TEST_ASSERT_EQUAL_HEX8('Y', t.screen().cell(1, 0));
    TEST_ASSERT_EQUAL_HEX8('x', t.screen().cell(1, 39));  // Z is lost
    send(t, "\x1b[4lQ");
    TEST_ASSERT_EQUAL_HEX8('Q', t.screen().cell(1, 1));
    TEST_ASSERT_EQUAL_HEX8('x', t.screen().cell(1, 2));
    TEST_ASSERT_EQUAL_STRING("", g_out.log.c_str());
}

// "Erasing": ED and EL with 0, 1 and 2; the cursor stays; DECSED and DECSEL act alike.
static void test_erasing() {
    Terminal& t = fresh();
    t.screen().set_reverse(true);
    send(t, "ABCD\x1b[3G");
    t.screen().set_reverse(false);
    send(t, "\x1b[K");  // the spec's scenario
    TEST_ASSERT_EQUAL_STRING("_A_B  ", cells(t, 0, 4).c_str());
    AT(0, 2);
    const char* forms[] = {"\x1b[%sK", "\x1b[?%sK"};
    for (const char* form : forms) {
        char seq[16];
        fresh();
        send(t, "ABCDEF\x1b[3G");
        snprintf(seq, sizeof seq, form, "1");
        send(t, seq);
        TEST_ASSERT_EQUAL_STRING("   DEF", cells(t, 0, 6).c_str());
        snprintf(seq, sizeof seq, form, "2");
        send(t, seq);
        TEST_ASSERT_EQUAL_STRING("      ", cells(t, 0, 6).c_str());
        AT(0, 2);
    }
    const char* displays[] = {"\x1b[%sJ", "\x1b[?%sJ"};
    for (const char* form : displays) {
        char seq[16];
        fresh();
        label_rows(t);
        send(t, "\x1b[10;1H\x1b[2C");
        snprintf(seq, sizeof seq, form, "");
        send(t, seq);
        TEST_ASSERT_EQUAL_STRING("ABCDEFGHIJ              ", column1(t).c_str());
        send(t, "\x1b[5;1H");
        snprintf(seq, sizeof seq, form, "1");
        send(t, seq);
        TEST_ASSERT_EQUAL_STRING("     FGHIJ              ", column1(t).c_str());
        snprintf(seq, sizeof seq, form, "2");
        send(t, seq);
        TEST_ASSERT_EQUAL_STRING("                        ", column1(t).c_str());
        AT(4, 0);
        TEST_ASSERT_EQUAL_STRING("", g_out.log.c_str());
    }
    fresh();
    send(t, "\x1b[3J\x1b[4J");  // xterm's ED 3 needs nothing done; 4 is unknown
    TEST_ASSERT_EQUAL_STRING("ESC [4J\n", g_out.log.c_str());
}

// Erasing and editing mark the rows they change for the next copy to VRAM.
static void test_editing_marks_rows() {
    Terminal& t = fresh();
    send(t, "\x1b[5;1H");
    t.screen().clear_dirty();
    send(t, "\x1b[K");
    TEST_ASSERT_EQUAL_HEX32(1ul << 4, t.screen().dirty());
    t.screen().clear_dirty();
    send(t, "\x1b[J");
    TEST_ASSERT_EQUAL_HEX32(0xFFFFF0ul, t.screen().dirty());
    t.screen().clear_dirty();
    send(t, "\x1b[1J");
    TEST_ASSERT_EQUAL_HEX32(0x1Ful, t.screen().dirty());
    t.screen().clear_dirty();
    send(t, "\x1b[3;8r\x1b[5;1H\x1b[L");
    TEST_ASSERT_EQUAL_HEX32(0xF0ul, t.screen().dirty());
    t.screen().clear_dirty();
    send(t, "\x1b[P");
    TEST_ASSERT_EQUAL_HEX32(1ul << 4, t.screen().dirty());
}

// "Tab stops": the defaults, HTS, TBC, and no wrap at the end.
static void test_tab_stops() {
    Terminal& t = fresh();
    send(t, "\t");  // the spec's scenario
    AT(0, 8);
    send(t, "\t\t\t");
    AT(0, 32);
    send(t, "\x1b[35G\t");  // no stops left
    AT(0, 39);
    send(t, "\t");
    AT(0, 39);
    send(t, "\x1b[5G\x1bH\x1b[1G\t");  // HTS
    AT(0, 4);
    send(t, "\t");
    AT(0, 8);
    send(t, "\x1b[g\x1b[5G\x1b[0g\x1b[1G\t");  // TBC 0 at columns 9 and 5
    AT(0, 16);
    send(t, "\x1b[3g\x1b[1G\t");
    AT(0, 39);
    send(t, "\x1b[2g");  // not a TBC the VT220 has
    TEST_ASSERT_EQUAL_STRING("ESC [2g\n", g_out.log.c_str());
}

// "Renditions shown as reverse": each one, its reset, and SGR 0.
static void test_renditions() {
    Terminal& t = fresh();
    send(t, "\x1b[4mA\x1b[24mB");  // the spec's scenario
    TEST_ASSERT_EQUAL_STRING("_AB", cells(t, 0, 2).c_str());
    fresh();
    send(t, "\x1b[1mA\x1b[22mB\x1b[5mC\x1b[25mD\x1b[7mE\x1b[27mF\x1b[1;4;5;7mG\x1b[mH\x1b[7mI\x1b[0mJ");
    TEST_ASSERT_EQUAL_STRING("_AB_CD_EF_GH_IJ", cells(t, 0, 10).c_str());
    fresh();
    send(t, "\x1b[1;7mA\x1b[22mB\x1b[27mC");  // reverse while any is set
    TEST_ASSERT_EQUAL_STRING("_A_BC", cells(t, 0, 3).c_str());
    TEST_ASSERT_EQUAL_STRING("", g_out.log.c_str());
}

// "Colour is ignored", including xterm's colour forms, whose numbers mustn't be read as renditions.
static void test_colour_ignored() {
    Terminal& t = fresh();
    send(t, "\x1b[31mA\x1b[44;93mB\x1b[38;5;5mC\x1b[48;5;1mD\x1b[38;2;5;7;4mE\x1b[39;49mF\x1b[2;3;9mG");
    TEST_ASSERT_EQUAL_STRING("ABCDEFG", cells(t, 0, 7).c_str());
    send(t, "\x1b[38;5;1;7mH");  // a rendition after a colour still counts
    TEST_ASSERT_EQUAL_STRING("_H", cells(t, 0, 8).substr(7).c_str());
    TEST_ASSERT_EQUAL_STRING("", g_out.log.c_str());
}

// Row 1's glyphs as text, DEC graphics as {x} by the ASCII character that names them in Table 2-4.
static std::string graphics_row(Terminal& t, uint8_t n) {
    std::string s;
    for (uint8_t c = 0; c < n; ++c) {
        const uint8_t v = t.screen().cell(0, c) & 0x7F;
        if (v < 0x20) s += std::string("{") + static_cast<char>(v + 0x5F) + "}";
        else s += static_cast<char>(v);
    }
    return s;
}

// "Character sets": designations, the national set, and DEC graphics only over 0x5F-0x7E.
static void test_character_sets() {
    Terminal& t = fresh();
    send(t, "\x1b(0lqk\x1b(Bq");  // the spec's scenario
    TEST_ASSERT_EQUAL_STRING("{l}{q}{k}q", graphics_row(t, 4).c_str());
    fresh();
    send(t, "\x1b(A#");  // British: shown as ASCII
    TEST_ASSERT_EQUAL_STRING("#", graphics_row(t, 1).c_str());
    fresh();
    send(t, "\x1b(0A^_`~\x1b(B");  // below 0x5F is unchanged
    TEST_ASSERT_EQUAL_STRING("A^{_}{`}{~}", graphics_row(t, 5).c_str());
    fresh();
    send(t, "\x1b(0\xc3\xa9q");  // a character from UTF-8 isn't mapped
    TEST_ASSERT_EQUAL_HEX8(glyph_for(0xE9), t.screen().cell(0, 0));
    TEST_ASSERT_EQUAL_STRING("", g_out.log.c_str());
}

// Locking shifts SO, SI, LS2 and LS3, and single shifts SS2 and SS3, with G1-G3 designated.
static void test_shifts() {
    Terminal& t = fresh();
    send(t, "\x1b)0q\x0eq\x0fq");  // G1 graphics; SO, SI
    TEST_ASSERT_EQUAL_STRING("q{q}q", graphics_row(t, 3).c_str());
    fresh();
    send(t, "\x1b*0\x1bnq\x1b(0\x1b+B\x1boq\x0fq");  // LS2 to G2 graphics, LS3 to G3 ASCII, LS0 to G0 graphics
    TEST_ASSERT_EQUAL_STRING("{q}q{q}", graphics_row(t, 3).c_str());
    fresh();
    send(t, "\x1b*0\x1bNqq");  // SS2: one character from G2
    TEST_ASSERT_EQUAL_STRING("{q}q", graphics_row(t, 2).c_str());
    send(t, "\x1b+0\x1bO\nqq");  // SS3, waiting through a control
    TEST_ASSERT_EQUAL_HEX8(glyphs::dec_graphic('q'), t.screen().cell(1, 2));
    TEST_ASSERT_EQUAL_HEX8('q', t.screen().cell(1, 3));
    TEST_ASSERT_EQUAL_STRING("", g_out.log.c_str());
}

// "Save and restore the cursor": the scenario, and each saved item.
static void test_save_restore_cursor() {
    Terminal& t = fresh();
    send(t, "\x1b[3;4H\x1b[7m\x1b" "7\x1b[H\x1b[m\x1b" "8A");  // the spec's scenario
    TEST_ASSERT_EQUAL_HEX8('A' | glyphs::kReverse, t.screen().cell(2, 3));
    fresh();
    send(t, "\x1b[5;10r\x1b[?6h\x1b[2;3H\x1b(0\x1b)B\x0e\x1bN\x1b" "7");  // origin, sets, shift, single shift
    send(t, "\x1b[?6l\x1b(B\x0f\x1b[20;20H\x1b" "8");  // the margins aren't saved, so they stay
    AT(5, 2);
    TEST_ASSERT_TRUE(t.screen().origin());
    send(t, "q\x0fq\x1b[99;1H");  // SS2 was saved (G2 is ASCII), and G0 graphics
    TEST_ASSERT_EQUAL_HEX8('q', t.screen().cell(5, 2));
    TEST_ASSERT_EQUAL_HEX8(glyphs::dec_graphic('q'), t.screen().cell(5, 3));
    AT(9, 0);  // still in origin mode, so the cursor stops at the bottom margin
    TEST_ASSERT_EQUAL_STRING("", g_out.log.c_str());
}

// The pending wrap at the last column is saved and restored.
static void test_save_restore_pending_wrap() {
    Terminal& t = fresh();
    send_n(t, 'X', 40);
    send(t, "\x1b" "7\x1b[5;5H\x1b" "8Y");
    TEST_ASSERT_EQUAL_HEX8('Y', t.screen().cell(1, 0));
}

// DECRC with nothing saved homes the cursor and resets what DECSC would have saved.
static void test_restore_with_nothing_saved() {
    Terminal& t = fresh();
    send(t, "\x1b[5;10r\x1b[?6h\x1b[3;3H\x1b[7m\x1b(0\x1b" "8q");
    TEST_ASSERT_FALSE(t.screen().origin());
    TEST_ASSERT_EQUAL_HEX8('q', t.screen().cell(0, 0));
}

// "Screen modes": each mode the terminal has, set and reset, and the others logged.
static void test_screen_modes() {
    Terminal& t = fresh();
    TEST_ASSERT_TRUE(t.cursor_visible());
    send(t, "\x1b[?25l");  // the spec's scenario
    TEST_ASSERT_FALSE(t.cursor_visible());
    send(t, "\x1b[?25h");
    TEST_ASSERT_TRUE(t.cursor_visible());
    send(t, "\x1b[?5h");
    TEST_ASSERT_TRUE(t.screen_reversed());
    send(t, "\x1b[?5l\x1b[?7l");
    TEST_ASSERT_FALSE(t.screen_reversed());
    TEST_ASSERT_FALSE(t.screen().autowrap());
    send(t, "\x1b[?7h\x1b[20h");
    TEST_ASSERT_TRUE(t.screen().autowrap());
    send(t, "A\n");  // LNM set
    AT(1, 0);
    send(t, "\x1b[20lB\n");
    AT(2, 1);
    send(t, "\x1b[?6;7;25l");  // several at once
    TEST_ASSERT_FALSE(t.cursor_visible());
    TEST_ASSERT_FALSE(t.screen().autowrap());
    TEST_ASSERT_EQUAL_STRING("", g_out.log.c_str());
}

// "132 columns asked for": nothing changes, and the log says so.
static void test_unsupported_modes() {
    Terminal& t = fresh();
    send(t, "\x1b[5;10r\x1b[7;3H");
    send(t, "\x1b[?3h\x1b[?4h\x1b[?2l\x1b[3h");
    AT(6, 2);
    TEST_ASSERT_EQUAL_UINT8(4, t.screen().top());
    TEST_ASSERT_EQUAL_UINT8(9, t.screen().bottom());
    TEST_ASSERT_EQUAL_STRING("ESC [?3h\nESC [?4h\nESC [?2l\nESC [3h\n", g_out.log.c_str());
}

// "Device attributes": primary, DECID and secondary.
static void test_device_attributes() {
    Terminal& t = fresh();
    send(t, "\x1b[c");
    TEST_ASSERT_EQUAL_STRING("\x1b[?62c", g_out.sent.c_str());
    fresh();
    send(t, "\x1b[0c\x1bZ");
    TEST_ASSERT_EQUAL_STRING("\x1b[?62c\x1b[?62c", g_out.sent.c_str());
    const struct {
        uint8_t version;
        const char* reply;
    } da2[] = {{10, "\x1b[>1;10;0c"}, {2, "\x1b[>1;2;0c"}, {123, "\x1b[>1;123;0c"}};
    for (const auto& c : da2) {
        fresh();
        t.set_version(c.version);
        send(t, "\x1b[>c");
        TEST_ASSERT_EQUAL_STRING(c.reply, g_out.sent.c_str());
    }
    fresh();
    send(t, "\x1b[1c\x1b[?1c\x1b[=c");  // not DA
    TEST_ASSERT_EQUAL_STRING("", g_out.sent.c_str());
    TEST_ASSERT_EQUAL_STRING("ESC [1c\nESC [?1c\nESC [=c\n", g_out.log.c_str());
}

// "Status reports": each one, and CPR's two scenarios.
static void test_status_reports() {
    Terminal& t = fresh();
    send(t, "\x1b[5n\x1b[?15n\x1b[?25n\x1b[?26n");
    TEST_ASSERT_EQUAL_STRING("\x1b[0n\x1b[?13n\x1b[?21n\x1b[?27;1n", g_out.sent.c_str());
    fresh();
    send(t, "\x1b[24;40H\x1b[6n");  // "Where is the cursor"
    TEST_ASSERT_EQUAL_STRING("\x1b[24;40R", g_out.sent.c_str());
    fresh();
    send(t, "\x1b[999;999H\x1b[6n");  // "The size probe hosts use"
    TEST_ASSERT_EQUAL_STRING("\x1b[24;40R", g_out.sent.c_str());
    fresh();
    send(t, "\x1b[6n");
    TEST_ASSERT_EQUAL_STRING("\x1b[1;1R", g_out.sent.c_str());
    fresh();
    send_n(t, 'x', 40);  // with a wrap pending
    send(t, "\x1b[6n");
    TEST_ASSERT_EQUAL_STRING("\x1b[1;40R", g_out.sent.c_str());
    fresh();
    send(t, "\x1b[5;10r\x1b[?6h\x1b[3;7H\x1b[6n");  // counted from the margin in origin mode
    TEST_ASSERT_EQUAL_STRING("\x1b[3;7R", g_out.sent.c_str());
    fresh();
    send(t, "\x1b[7n\x1b[?6n\x1b[5;6n");
    TEST_ASSERT_EQUAL_STRING("", g_out.sent.c_str());
    TEST_ASSERT_EQUAL_STRING("ESC [7n\nESC [?6n\nESC [5;6n\n", g_out.log.c_str());
}

// "Screen alignment pattern", and the double-size lines ignored.
static void test_alignment_pattern() {
    Terminal& t = fresh();
    send(t, "\x1b[5;10r\x1b[7m\x1b[8;5H\x1b#8");
    for (uint8_t r = 0; r < kRows; ++r)
        for (uint8_t c = 0; c < kCols; ++c) TEST_ASSERT_EQUAL_HEX8('E', t.screen().cell(r, c));
    AT(0, 0);
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().top());
    TEST_ASSERT_EQUAL_UINT8(23, t.screen().bottom());
    TEST_ASSERT_EQUAL_HEX32(0xFFFFFFul, t.screen().dirty());
    send(t, "\x1b#3\x1b#6");
    TEST_ASSERT_EQUAL_STRING("ESC #3\nESC #6\n", g_out.log.c_str());
}

// "Soft reset keeps the text", and each state of Table 4-10.
static void test_soft_reset() {
    Terminal& t = fresh();
    label_rows(t);
    send(t, "\x1b[5;10r\x1b[?6h\x1b[4h\x1b[?25l\x1b[7m\x1b(0\x0e\x1b[3;3H\x1b" "7\x1b[2;2H");
    send(t, "\x1b[!p");
    TEST_ASSERT_EQUAL_STRING("ABCDEFGHIJKLMNOPQRSTUVWX", column1(t).c_str());
    AT(5, 1);  // the cursor stays
    TEST_ASSERT_TRUE(t.cursor_visible());
    TEST_ASSERT_FALSE(t.screen().origin());
    TEST_ASSERT_FALSE(t.screen().insert());
    TEST_ASSERT_FALSE(t.screen().autowrap());  // off, whatever the setting
    send(t, "\x1b[24;1H\n");  // the spec's scenario: the whole screen scrolls
    TEST_ASSERT_EQUAL_STRING("BCDEFGHIJKLMNOPQRSTUVWX ", column1(t).c_str());
    send(t, "\x1b[1;2Hq");  // normal rendition, ASCII in GL
    TEST_ASSERT_EQUAL_HEX8('q', t.screen().cell(0, 1));
    send(t, "\x1b" "8");  // the saved cursor is home
    AT(0, 0);
    send(t, "\x1b[!q\x1b[!m");  // other finals with "!" aren't DECSTR or SGR
    TEST_ASSERT_EQUAL_STRING("ESC [!q\nESC [!m\n", g_out.log.c_str());
}

// rev2-terminal-setup: the host's screen is 23 rows while the status line is on.
static void status_on(Settings& s) { s.status_line = StatusLine::Bottom; }

// terminal-emulation "The screen's size": 24 rows with the status line off, 23 with it on.
static void test_screen_size() {
    Terminal& t = fresh();
    TEST_ASSERT_EQUAL_UINT8(24, t.screen().rows());
    send(t, "\x1b[99B\x1b[6n");
    TEST_ASSERT_EQUAL_STRING("\x1b[24;1R", g_out.sent.c_str());
    with(status_on);
    TEST_ASSERT_EQUAL_UINT8(23, t.screen().rows());
    send(t, "\x1b[99B\x1b[6n");  // the scenario "With the status line on"
    TEST_ASSERT_EQUAL_STRING("\x1b[23;1R", g_out.sent.c_str());
    with([](Settings& s) { s.status_line = StatusLine::Top; });
    TEST_ASSERT_EQUAL_UINT8(23, t.screen().rows());
    // The last row scrolls: LF there moves the region, not the cursor, and the cell model's 24th row is
    // never touched.
    send(t, "\x1b[23;1HZ\n\x1b[6n");
    TEST_ASSERT_EQUAL_STRING("\x1b[23;2R", g_out.sent.c_str());
    TEST_ASSERT_EQUAL_HEX8('Z', t.screen().cell(21, 0));
    // ED 2 erases to row 23 and marks only the host's rows.
    t.screen().clear_dirty();
    send(t, "\x1b[1;1HA\x1b[2J");
    TEST_ASSERT_EQUAL_HEX32(0x7FFFFFul, t.screen().dirty() & 0xFFFFFFul);
}

// terminal-emulation "A change of size clears the screen": cells, margins and cursor; nothing else.
static void test_change_of_size_clears() {
    Terminal& t = fresh();
    label_rows(t);
    send(t, "\x1b[5;10r\x1b[4h\x1b[?7l\x1b[7m\x1b[8;5H\x1b[3g");
    t.screen().clear_dirty();
    t.set_rows(23);  // the scenario "Status line turned on"
    for (uint8_t r = 0; r < 23; ++r)
        for (uint8_t c = 0; c < kCols; ++c) TEST_ASSERT_EQUAL_HEX8(glyphs::kBlank, t.screen().cell(r, c));
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().top());
    TEST_ASSERT_EQUAL_UINT8(22, t.screen().bottom());
    AT(0, 0);
    TEST_ASSERT_EQUAL_HEX32(0x7FFFFFul, t.screen().dirty());
    TEST_ASSERT_TRUE(t.screen().insert());     // modes stay
    TEST_ASSERT_FALSE(t.screen().autowrap());
    send(t, "q\tq");                           // the rendition stays, and so do the cleared tab stops
    TEST_ASSERT_EQUAL_HEX8('q' | glyphs::kReverse, t.screen().cell(0, 0));
    AT(0, 39);
    // The same count again changes nothing.
    t.set_rows(23);
    TEST_ASSERT_EQUAL_HEX8('q' | glyphs::kReverse, t.screen().cell(0, 0));
    // And back to 24, clearing again.
    t.set_rows(24);
    TEST_ASSERT_EQUAL_HEX8(glyphs::kBlank, t.screen().cell(0, 0));
    TEST_ASSERT_EQUAL_UINT8(23, t.screen().bottom());
}

// "Status reports", "Screen alignment pattern", "Soft reset" and DECSTBM at 23 rows.
static void test_23_rows() {
    Terminal& t = with(status_on);
    send(t, "\x1b[999;999H\x1b[6n");  // "The size probe with the status line on"
    TEST_ASSERT_EQUAL_STRING("\x1b[23;40R", g_out.sent.c_str());
    t.screen().clear_dirty();
    send(t, "\x1b#8");  // "Alignment pattern with the status line on"
    for (uint8_t r = 0; r < 23; ++r)
        for (uint8_t c = 0; c < kCols; ++c) TEST_ASSERT_EQUAL_HEX8('E', t.screen().cell(r, c));
    TEST_ASSERT_EQUAL_UINT8(22, t.screen().bottom());
    TEST_ASSERT_EQUAL_HEX32(0x7FFFFFul, t.screen().dirty() & 0xFFFFFFul);
    with(status_on);
    send(t, "\x1b[5;10r\x1b[!p");  // "Soft reset with the status line on"
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().top());
    TEST_ASSERT_EQUAL_UINT8(22, t.screen().bottom());
    with(status_on);
    send(t, "\x1b[1;24r");  // row 24 doesn't exist: ignored
    TEST_ASSERT_EQUAL_STRING("ESC [1;24r\n", g_out.log.c_str());
    send(t, "\x1b[2;23r");
    TEST_ASSERT_EQUAL_UINT8(22, t.screen().bottom());
    send(t, "\x1b[3r");  // a missing bottom is the screen's edge
    TEST_ASSERT_EQUAL_UINT8(2, t.screen().top());
    TEST_ASSERT_EQUAL_UINT8(22, t.screen().bottom());
    // RIS keeps the row count the settings give.
    send(t, "\x1b" "c");
    TEST_ASSERT_EQUAL_UINT8(23, t.screen().rows());
}

// rev2-terminal "Received bytes with errors": the error glyph, ending a control sequence or a UTF-8
// sequence in progress, as SUB does inside a sequence.
static void test_receive_error() {
    Terminal& t = fresh();
    send(t, "A");
    t.receive_error();
    TEST_ASSERT_EQUAL_HEX8(glyphs::kError, t.screen().cell(0, 1));
    send(t, "\x1b[5");  // CSI 5 ... then a bad byte: the sequence ends, so "B" doesn't finish it
    t.receive_error();
    send(t, "B");
    AT(0, 4);
    TEST_ASSERT_EQUAL_HEX8(glyphs::kError, t.screen().cell(0, 2));
    TEST_ASSERT_EQUAL_HEX8('B', t.screen().cell(0, 3));
    send(t, "\xc3");  // the first byte of "é", then a bad byte
    t.receive_error();
    send(t, "C");
    TEST_ASSERT_EQUAL_HEX8(glyphs::kError, t.screen().cell(0, 4));
    TEST_ASSERT_EQUAL_HEX8('C', t.screen().cell(0, 5));
    TEST_ASSERT_EQUAL_STRING("", g_out.log.c_str());
}

// terminal-setup "Built-in profiles": each profile's scenario, and the values they share.
static void test_builtin_profiles() {
    const Settings mac = builtin(kMac), sbc = builtin(kSbc), a2 = builtin(kA2);
    TEST_ASSERT_EQUAL_STRING("MAC", profile_name(kMac));
    TEST_ASSERT_EQUAL_STRING("SBC", profile_name(kSbc));
    TEST_ASSERT_EQUAL_STRING("A2", profile_name(kA2));
    // MAC: 115200 8N1, RTS/CTS, UTF-8, new line off, CR also LF off, xterm keys, Backspace DEL, Lock off
    TEST_ASSERT_EQUAL_UINT32(115200, mac.baud);
    TEST_ASSERT_TRUE(mac.flow == Flow::RtsCts && mac.decoding == Decoding::Utf8 && mac.layout == Layout::Xterm);
    TEST_ASSERT_FALSE(mac.lnm || mac.cr_implies_lf || mac.backspace_sends_bs || mac.lock_at_start);
    TEST_ASSERT_EQUAL_UINT8(15, mac.text_colour);     // white
    TEST_ASSERT_EQUAL_UINT8(4, mac.backdrop_colour);  // dark blue
    // SBC: 19200 8N1, no flow, 7-bit, new line off, CR also LF off, DEC keys, Backspace BS, Lock off
    TEST_ASSERT_EQUAL_UINT32(19200, sbc.baud);
    TEST_ASSERT_TRUE(sbc.flow == Flow::None && sbc.decoding == Decoding::SevenBit && sbc.layout == Layout::Dec);
    TEST_ASSERT_FALSE(sbc.lnm || sbc.cr_implies_lf || sbc.lock_at_start);
    TEST_ASSERT_TRUE(sbc.backspace_sends_bs);
    TEST_ASSERT_EQUAL_UINT8(15, sbc.text_colour);     // white
    TEST_ASSERT_EQUAL_UINT8(4, sbc.backdrop_colour);  // dark blue
    // A2: 9600 8N1, no flow, 7-bit, new line off, CR also LF on, DEC keys, Backspace BS, Lock on
    TEST_ASSERT_EQUAL_UINT32(9600, a2.baud);
    TEST_ASSERT_TRUE(a2.flow == Flow::None && a2.decoding == Decoding::SevenBit && a2.layout == Layout::Dec);
    TEST_ASSERT_FALSE(a2.lnm);
    TEST_ASSERT_TRUE(a2.cr_implies_lf && a2.backspace_sends_bs && a2.lock_at_start);
    TEST_ASSERT_EQUAL_UINT8(3, a2.text_colour);      // light green, an Apple II's green monitor
    TEST_ASSERT_EQUAL_UINT8(1, a2.backdrop_colour);  // black
    // All three: 8N1, autowrap on, local echo off, the status line at the bottom, no answerback
    for (const Settings* s : {&mac, &sbc, &a2}) {
        TEST_ASSERT_TRUE(s->data_bits == 8 && s->parity == Parity::None && s->stop_bits == 1);
        TEST_ASSERT_TRUE(s->autowrap);
        TEST_ASSERT_FALSE(s->local_echo);
        TEST_ASSERT_TRUE(s->status_line == StatusLine::Bottom);
        TEST_ASSERT_EQUAL_STRING("", s->answerback);
    }
    // "A blank store": the built-ins, with MAC active and at power-up
    Profiles p;
    p.use_builtins();
    TEST_ASSERT_EQUAL_UINT8(kMac, p.active);
    TEST_ASSERT_EQUAL_UINT8(kMac, p.power_up);
    TEST_ASSERT_EQUAL_UINT32(19200, p.set[kSbc].baud);
    TEST_ASSERT_EQUAL_UINT32(9, kRateCount);
    TEST_ASSERT_EQUAL_UINT32(300, rate_at(0));
    TEST_ASSERT_EQUAL_UINT32(115200, rate_at(8));
    TEST_ASSERT_EQUAL_UINT8(4, rate_index(9600));
}

static bool same(const Settings& a, const Settings& b) {
    return a.baud == b.baud && a.data_bits == b.data_bits && a.parity == b.parity && a.stop_bits == b.stop_bits &&
           a.flow == b.flow && a.decoding == b.decoding && a.lnm == b.lnm && a.cr_implies_lf == b.cr_implies_lf &&
           a.autowrap == b.autowrap && a.layout == b.layout && a.backspace_sends_bs == b.backspace_sends_bs &&
           a.lock_at_start == b.lock_at_start && a.local_echo == b.local_echo && a.text_colour == b.text_colour &&
           a.backdrop_colour == b.backdrop_colour && strcmp(a.answerback, b.answerback) == 0 && a.status_line == b.status_line;
}

// Three profiles, each changed in every field from its built-ins.
static Profiles changed_profiles() {
    Profiles p;
    p.use_builtins();
    Settings& m = p.set[kMac];
    m.baud = 57600;
    m.data_bits = 7;
    m.parity = Parity::Space;
    m.stop_bits = 2;
    m.flow = Flow::XonXoff;
    m.decoding = Decoding::SevenBit;
    m.lnm = m.cr_implies_lf = m.backspace_sends_bs = m.lock_at_start = m.local_echo = true;
    m.autowrap = false;
    m.layout = Layout::Dec;
    m.text_colour = 2;
    m.backdrop_colour = 1;
    m.status_line = StatusLine::Top;
    strcpy(m.answerback, "rev 2 terminal ~ 20!");  // all 20 characters, ending in "!"
    p.set[kSbc].baud = 300;
    p.set[kSbc].parity = Parity::Odd;
    p.set[kSbc].status_line = StatusLine::Off;
    strcpy(p.set[kSbc].answerback, "SBC");
    p.set[kA2].parity = Parity::Mark;
    p.set[kA2].text_colour = 11;
    p.power_up = p.active = kA2;
    return p;
}

// terminal-setup "The stored record"; rev2-terminal-setup design D3.
static void test_profile_record() {
    // The CRC the record uses is CRC-16/CCITT-FALSE: "123456789" gives 0x29B1.
    TEST_ASSERT_EQUAL_HEX16(0x29B1, vdp::crc::compute(reinterpret_cast<const uint8_t*>("123456789"), 9));
    TEST_ASSERT_EQUAL_UINT8(102, kRecordBytes);

    // A round trip of three changed profiles and the power-up profile
    const Profiles saved = changed_profiles();
    uint8_t rec[kRecordBytes];
    store(saved, rec);
    TEST_ASSERT_EQUAL_HEX8('T', rec[0]);
    TEST_ASSERT_EQUAL_HEX8('S', rec[1]);
    TEST_ASSERT_EQUAL_UINT8(kLayoutVersion, rec[2]);
    Profiles p;
    Loaded r = load(p, rec);
    TEST_ASSERT_FALSE(r.blank || r.other_layout);
    TEST_ASSERT_EQUAL_HEX8(0, r.fell_back);
    TEST_ASSERT_EQUAL_UINT8(kA2, p.power_up);
    TEST_ASSERT_EQUAL_UINT8(kA2, p.active);
    for (uint8_t i = 0; i < kProfiles; ++i) TEST_ASSERT_TRUE_MESSAGE(same(saved.set[i], p.set[i]), profile_name(i));

    // "One profile damaged": a changed byte in A2 gives A2's built-ins and keeps MAC and SBC
    uint8_t bad[kRecordBytes];
    memcpy(bad, rec, sizeof bad);
    bad[kHeaderBytes + 2 * kProfileBytes] ^= 0x01;  // A2's rate: 9600 to 19200, a value only the CRC can catch
    r = load(p, bad);
    TEST_ASSERT_EQUAL_HEX8(1u << kA2, r.fell_back);
    TEST_ASSERT_TRUE(same(builtin(kA2), p.set[kA2]));
    TEST_ASSERT_TRUE(same(saved.set[kMac], p.set[kMac]));
    TEST_ASSERT_TRUE(same(saved.set[kSbc], p.set[kSbc]));
    TEST_ASSERT_EQUAL_UINT8(kA2, p.active);  // the header is good, so the power-up profile stands

    // A damaged CRC byte counts the same
    memcpy(bad, rec, sizeof bad);
    bad[kHeaderBytes + kProfileBytes - 1] ^= 0x80;  // MAC's CRC
    TEST_ASSERT_EQUAL_HEX8(1u << kMac, load(p, bad).fell_back);

    // A good CRC around a value this firmware never writes still falls back: parity 7 in SBC
    memcpy(bad, rec, sizeof bad);
    uint8_t* sbc = bad + kHeaderBytes + kProfileBytes;
    sbc[1] = static_cast<uint8_t>(sbc[1] | 7 << 2);
    const uint16_t c = vdp::crc::compute(sbc, kProfileBytes - 2);
    sbc[kProfileBytes - 2] = static_cast<uint8_t>(c >> 8);
    sbc[kProfileBytes - 1] = static_cast<uint8_t>(c);
    TEST_ASSERT_EQUAL_HEX8(1u << kSbc, load(p, bad).fell_back);

    // "A blank store": all 0xFF
    memset(bad, 0xFF, sizeof bad);
    r = load(p, bad);
    TEST_ASSERT_TRUE(r.blank);
    TEST_ASSERT_EQUAL_HEX8(7, r.fell_back);
    TEST_ASSERT_EQUAL_UINT8(kMac, p.active);
    TEST_ASSERT_EQUAL_UINT8(kMac, p.power_up);
    for (uint8_t i = 0; i < kProfiles; ++i) TEST_ASSERT_TRUE(same(builtin(i), p.set[i]));

    // "An older layout": a good header of another version
    memcpy(bad, rec, sizeof bad);
    bad[2] = kLayoutVersion + 1;
    const uint16_t h = vdp::crc::compute(bad, 4);
    bad[4] = static_cast<uint8_t>(h >> 8);
    bad[5] = static_cast<uint8_t>(h);
    r = load(p, bad);
    TEST_ASSERT_FALSE(r.blank);
    TEST_ASSERT_TRUE(r.other_layout);
    TEST_ASSERT_EQUAL_HEX8(7, r.fell_back);
    TEST_ASSERT_EQUAL_UINT8(kMac, p.active);
    TEST_ASSERT_TRUE(same(builtin(kSbc), p.set[kSbc]));

    // A damaged header byte reads as blank
    memcpy(bad, rec, sizeof bad);
    bad[3] ^= 0x02;
    TEST_ASSERT_TRUE(load(p, bad).blank);
}

// The status line as text: each byte must have its reverse bit, and the text is the low 7 bits.
static std::string status_text(const Settings& s, const char* name, Indicators on, const DateTime* now) {
    uint8_t line[kCols];
    status_line(line, s, name, on, now);
    std::string text;
    for (uint8_t c = 0; c < kCols; ++c) {
        TEST_ASSERT_TRUE_MESSAGE(line[c] & glyphs::kReverse, "every column in reverse");
        text += static_cast<char>(line[c] & 0x7F);
    }
    return text;
}

// terminal-emulation "The status line" and "The status line's columns": the scenarios, the widest line,
// framing letters, and an unknown time.
static void test_status_line() {
    Settings s = kMacLinux;
    s.baud = 19200;
    s.flow = Flow::None;
    const DateTime noon{2026, 12, 15, 12, 4, 0};
    //                                          1234567890123456789012345678901234567890
    TEST_ASSERT_EQUAL_STRING(" SBC 19200 8N1                     12:04", status_text(s, "SBC", {}, &noon).c_str());
    s = kMacLinux;  // "Held, under RTS/CTS"
    TEST_ASSERT_EQUAL_STRING(" MAC 115200 8N1 RTS HOLD           12:04", status_text(s, "MAC", {true, false, false}, &noon).c_str());
    // The widest: every indicator at once, which still leaves column 35 blank.
    TEST_ASSERT_EQUAL_STRING(" MAC 115200 8N1 RTS HOLD XOFF KBD? 12:04", status_text(s, "MAC", {true, true, true}, &noon).c_str());
    // Each indicator in its own columns, whatever else is on.
    TEST_ASSERT_EQUAL_STRING(" MAC 115200 8N1 RTS      XOFF      12:04", status_text(s, "MAC", {false, true, false}, &noon).c_str());
    TEST_ASSERT_EQUAL_STRING(" MAC 115200 8N1 RTS           KBD? 12:04", status_text(s, "MAC", {false, false, true}, &noon).c_str());
    // Framing letters and XON; a two-letter name; "Time unknown".
    s.baud = 9600;
    s.data_bits = 7;
    s.stop_bits = 2;
    s.flow = Flow::XonXoff;
    const char* letters = "NEOMS";
    for (uint8_t p = 0; p < 5; ++p) {
        s.parity = static_cast<Parity>(p);
        std::string want = " A2 9600 7?2 XON                   --:--";
        want[10] = letters[p];
        TEST_ASSERT_EQUAL_STRING(want.c_str(), status_text(s, "A2", {}, nullptr).c_str());
    }
    const DateTime late{2026, 12, 31, 23, 59, 59};
    s.baud = 300;
    TEST_ASSERT_EQUAL_STRING("23:59", status_text(s, "A2", {}, &late).substr(35).c_str());
}

// "Full reset": everything as at power-up.
static void test_full_reset() {
    Terminal& t = fresh();
    label_rows(t);
    send(t, "\x1b[5;10r\x1b[?6h\x1b[4h\x1b[20h\x1b[?25l\x1b[?5h\x1b[?7l\x1b[7m\x1b(0\x0e\x1b[3g\x1bN");
    send(t, "\x1b" "c");
    TEST_ASSERT_EQUAL_STRING("                        ", column1(t).c_str());
    AT(0, 0);
    TEST_ASSERT_EQUAL_UINT8(0, t.screen().top());
    TEST_ASSERT_EQUAL_UINT8(23, t.screen().bottom());
    TEST_ASSERT_FALSE(t.screen().origin());
    TEST_ASSERT_FALSE(t.screen().insert());
    TEST_ASSERT_TRUE(t.screen().autowrap());
    TEST_ASSERT_TRUE(t.cursor_visible());
    TEST_ASSERT_FALSE(t.screen_reversed());
    send(t, "q\t\n");
    TEST_ASSERT_EQUAL_HEX8('q', t.screen().cell(0, 0));
    AT(1, 8);  // default tabs, and LNM from the settings (off)
    TEST_ASSERT_EQUAL_STRING("", g_out.log.c_str());
}

// "Settings apply at reset": autowrap returns to its setting at RIS.
static void test_settings_apply_at_reset() {
    Terminal& t = with([](Settings& s) { s.autowrap = false; });
    TEST_ASSERT_FALSE(t.screen().autowrap());
    send(t, "\x1b[?7h");
    TEST_ASSERT_TRUE(t.screen().autowrap());
    send(t, "\x1b" "c");
    TEST_ASSERT_FALSE(t.screen().autowrap());
    with([](Settings& s) { s.lnm = true; strcpy(s.answerback, "ab"); });
    send(t, "\x1b[20l\x1b" "c\x05");
    TEST_ASSERT_EQUAL_STRING("ab", g_out.sent.c_str());
    send(t, "x\n");
    AT(1, 0);  // LNM back from the settings
}

// Feeds scan codes and returns the key events as text: "+83" a press of key 83, "-83" its release, "*83"
// a repeat; replies as "AA", "FA", "FE", "FC" and "00".
static std::string scan(ScanDecoder& d, std::initializer_list<uint8_t> bytes) {
    std::string out;
    char buf[8];
    for (uint8_t b : bytes) {
        KeyEvent ev{};
        switch (d.feed(b, ev)) {
            case Scan::None: continue;
            case Scan::Key:
                snprintf(buf, sizeof buf, "%c%u ", ev.repeat ? '*' : ev.down ? '+' : '-', ev.key);
                break;
            case Scan::BatPassed: snprintf(buf, sizeof buf, "AA "); break;
            case Scan::BatFailed: snprintf(buf, sizeof buf, "FC "); break;
            case Scan::Ack: snprintf(buf, sizeof buf, "FA "); break;
            case Scan::Resend: snprintf(buf, sizeof buf, "FE "); break;
            case Scan::Overrun: snprintf(buf, sizeof buf, "00 "); break;
        }
        out += buf;
    }
    return out;
}

// "Scan codes to keys": the spec's two scenarios.
static void test_scan_scenarios() {
    ScanDecoder d;
    d.reset();
    TEST_ASSERT_EQUAL_STRING("+83 -83 ", scan(d, {0xE0, 0x75, 0xE0, 0xF0, 0x75}).c_str());  // Up
    TEST_ASSERT_EQUAL_STRING("+126 ", scan(d, {0xE1, 0x14, 0x77, 0xE1, 0xF0, 0x14, 0xF0, 0x77}).c_str());
    TEST_ASSERT_EQUAL_STRING("+31 -31 ", scan(d, {0x1C, 0xF0, 0x1C}).c_str());  // and nothing left over
}

// Keys from each part of Figure 12, checked by hand against [KBD] p. 31.
static void test_scan_plain_keys() {
    ScanDecoder d;
    d.reset();
    const struct {
        uint8_t code, key;
    } keys[] = {{0x0E, key::Grave},  {0x16, key::D1},       {0x45, key::D0},       {0x66, key::Backspace},
                {0x0D, key::Tab},    {0x15, key::Q},        {0x5B, key::RightBracket}, {0x5D, key::Backslash},
                {0x58, key::CapsLock}, {0x1C, key::A},      {0x52, key::Quote},    {0x5A, key::Enter},
                {0x12, key::LeftShift}, {0x1A, key::Z},     {0x4A, key::Slash},    {0x59, key::RightShift},
                {0x14, key::LeftCtrl}, {0x11, key::LeftAlt}, {0x29, key::Space},   {0x77, key::NumLock},
                {0x70, key::Kp0},    {0x7D, key::Kp9},      {0x71, key::KpPeriod}, {0x7B, key::KpMinus},
                {0x79, key::KpPlus}, {0x7C, key::KpStar},   {0x76, key::Esc},      {0x05, key::F1},
                {0x83, key::F7},     {0x07, key::F12},      {0x7E, key::ScrollLock}};
    char want[16];
    for (const auto& k : keys) {
        snprintf(want, sizeof want, "+%u -%u ", k.key, k.key);
        TEST_ASSERT_EQUAL_STRING_MESSAGE(want, scan(d, {k.code, 0xF0, k.code}).c_str(), want);
    }
}

// The E0 keys, and the shift codes the keyboard wraps around them (Figures 13-15).
static void test_scan_extended_keys() {
    ScanDecoder d;
    d.reset();
    TEST_ASSERT_EQUAL_STRING("+62 -62 +64 -64 +108 -108 +95 -95 ",
                             scan(d, {0xE0, 0x11, 0xE0, 0xF0, 0x11, 0xE0, 0x14, 0xE0, 0xF0, 0x14, 0xE0, 0x5A, 0xE0, 0xF0,
                                      0x5A, 0xE0, 0x4A, 0xE0, 0xF0, 0x4A})
                                 .c_str());
    // Num Lock on: E0 12 before the key, E0 F0 12 after (Figure 13)
    TEST_ASSERT_EQUAL_STRING("+75 -75 ", scan(d, {0xE0, 0x12, 0xE0, 0x70, 0xE0, 0xF0, 0x70, 0xE0, 0xF0, 0x12}).c_str());
    // Shift held: the keyboard "releases" it around the key, but the real Shift stays down
    TEST_ASSERT_EQUAL_STRING("+44 +76 -76 -44 ",
                             scan(d, {0x12, 0xE0, 0xF0, 0x12, 0xE0, 0x71, 0xE0, 0xF0, 0x71, 0xE0, 0x12, 0xF0, 0x12}).c_str());
    TEST_ASSERT_EQUAL_STRING("+57 +95 -95 -57 ",
                             scan(d, {0x59, 0xE0, 0xF0, 0x59, 0xE0, 0x4A, 0xE0, 0xF0, 0x4A, 0xE0, 0x59, 0xF0, 0x59}).c_str());
    // Print Screen alone, with Ctrl, and with Alt (Figure 15)
    TEST_ASSERT_EQUAL_STRING("+124 -124 ", scan(d, {0xE0, 0x12, 0xE0, 0x7C, 0xE0, 0xF0, 0x7C, 0xE0, 0xF0, 0x12}).c_str());
    TEST_ASSERT_EQUAL_STRING("+60 +124 -124 -60 ", scan(d, {0x11, 0x84, 0xF0, 0x84, 0xF0, 0x11}).c_str());
    // Ctrl+Pause: E0 7E (Figure 16)
    TEST_ASSERT_EQUAL_STRING("+58 +126 -126 -58 ", scan(d, {0x14, 0xE0, 0x7E, 0xE0, 0xF0, 0x7E, 0xF0, 0x14}).c_str());
    // Each arrow and editing key
    TEST_ASSERT_EQUAL_STRING("+79 +80 +81 +84 +85 +86 +89 ",
                             scan(d, {0xE0, 0x6B, 0xE0, 0x6C, 0xE0, 0x69, 0xE0, 0x72, 0xE0, 0x7D, 0xE0, 0x7A, 0xE0, 0x74}).c_str());
    // A key not on IBM's keyboard (the left Windows key) is dropped whole
    TEST_ASSERT_EQUAL_STRING("+31 ", scan(d, {0xE0, 0x1F, 0xE0, 0xF0, 0x1F, 0x1C}).c_str());
}

// Typematic repeats, and the keyboard's replies.
static void test_scan_repeats_and_replies() {
    ScanDecoder d;
    d.reset();
    TEST_ASSERT_EQUAL_STRING("+31 *31 *31 -31 +31 ", scan(d, {0x1C, 0x1C, 0x1C, 0xF0, 0x1C, 0x1C}).c_str());
    TEST_ASSERT_TRUE(d.is_down(key::A));
    TEST_ASSERT_EQUAL_STRING("AA +31 ", scan(d, {0xAA, 0x1C}).c_str());  // a reset keyboard has nothing down
    TEST_ASSERT_EQUAL_STRING("FA FE FC 00 00 ", scan(d, {0xFA, 0xFE, 0xFC, 0x00, 0xFF}).c_str());
    TEST_ASSERT_EQUAL_STRING("00 +31 ", scan(d, {0xE0, 0xF0, 0x00, 0x1C}).c_str());  // an overrun ends a code
    TEST_ASSERT_EQUAL_STRING("", scan(d, {0xEE}).c_str());
}

// RepeatGate: only the last key pressed repeats, and not before 400 ms ([KBD] p. 19).
static void test_repeat_gate() {
    RepeatGate g;
    g.reset();
    const auto ms = [](uint32_t m) { return m * 1000ul; };
    // The owner's Perixx on 2026-12-15, as J202 logged it: Shift held until it repeated, then 9 pressed,
    // and 9 again 47 ms later with no release between.
    TEST_ASSERT_TRUE(g.pass({key::LeftShift, true, false}, ms(30795)));
    TEST_ASSERT_TRUE(g.pass({key::LeftShift, true, true}, ms(31312)));   // 517 ms: Shift's own repeat
    TEST_ASSERT_TRUE(g.pass({key::LeftShift, true, true}, ms(31504)));
    TEST_ASSERT_TRUE(g.pass({key::D9, true, false}, ms(31555)));
    TEST_ASSERT_FALSE(g.pass({key::D9, true, true}, ms(31602)));         // 47 ms after its press
    TEST_ASSERT_TRUE(g.pass({key::D9, false, false}, ms(31636)));
    TEST_ASSERT_FALSE(g.pass({key::LeftShift, true, true}, ms(31650)));  // not the last key pressed
    TEST_ASSERT_TRUE(g.pass({key::LeftShift, false, false}, ms(31699)));
    // A key held past the delay repeats, as 'a' did: 516 ms, then every 96.
    TEST_ASSERT_TRUE(g.pass({key::A, true, false}, ms(47625)));
    TEST_ASSERT_FALSE(g.pass({key::A, true, true}, ms(47625 + 399)));
    TEST_ASSERT_TRUE(g.pass({key::A, true, true}, ms(48141)));
    TEST_ASSERT_TRUE(g.pass({key::A, true, true}, ms(48237)));
    // The clock wraps every 71 minutes; the gate measures across it.
    TEST_ASSERT_TRUE(g.pass({key::B, true, false}, 0xFFFFFFFFul - ms(100)));
    TEST_ASSERT_FALSE(g.pass({key::B, true, true}, ms(100)));
    TEST_ASSERT_TRUE(g.pass({key::B, true, true}, ms(400)));
}

// Presses and releases k with the modifiers held, and returns what was sent since the last call.
static std::string press(Terminal& t, uint8_t k, std::initializer_list<uint8_t> held = {}) {
    for (uint8_t m : held) t.key({m, true, false});
    t.key({k, true, false});
    t.key({k, false, false});
    for (uint8_t m : held) t.key({m, false, false});
    std::string sent = g_out.sent;
    g_out.sent.clear();
    return sent;
}

static Terminal& dec() {
    return with([](Settings& s) { s.layout = Layout::Dec; });
}

// "Character keys": the scenarios, and every legend.
static void test_character_keys() {
    Terminal& t = fresh();
    TEST_ASSERT_EQUAL_STRING("@", press(t, key::D2, {key::LeftShift}).c_str());
    press(t, key::CapsLock);
    TEST_ASSERT_TRUE(t.leds() & 0x04);  // "Caps Lock LED"
    TEST_ASSERT_EQUAL_STRING("A1", (press(t, key::A) + press(t, key::D1)).c_str());
    TEST_ASSERT_EQUAL_STRING("A", press(t, key::A, {key::RightShift}).c_str());  // Lock with Shift is still upper case
    press(t, key::CapsLock);
    TEST_ASSERT_EQUAL_HEX8(0, t.leds());
    std::string plain, shifted;
    const uint8_t keys[] = {key::Grave, key::D1, key::D2, key::D3, key::D4, key::D5, key::D6, key::D7, key::D8,
                            key::D9, key::D0, key::Minus, key::Equals, key::Q, key::W, key::E, key::R, key::T,
                            key::Y, key::U, key::I, key::O, key::P, key::LeftBracket, key::RightBracket,
                            key::Backslash, key::A, key::S, key::D, key::F, key::G, key::H, key::J, key::K,
                            key::L, key::Semicolon, key::Quote, key::Z, key::X, key::C, key::V, key::B, key::N,
                            key::M, key::Comma, key::Period, key::Slash, key::Space};
    for (uint8_t k : keys) {
        plain += press(t, k);
        shifted += press(t, k, {key::LeftShift});
    }
    TEST_ASSERT_EQUAL_STRING("`1234567890-=qwertyuiop[]\\asdfghjkl;'zxcvbnm,./ ", plain.c_str());
    TEST_ASSERT_EQUAL_STRING("~!@#$%^&*()_+QWERTYUIOP{}|ASDFGHJKL:\"ZXCVBNM<>? ", shifted.c_str());
    TEST_ASSERT_EQUAL_STRING("", press(t, key::Iso).c_str());  // the 102-key keyboard's extra key
}

// terminal-setup "Changes take effect on leaving": only what changed takes effect, as at RIS.
static void test_apply_settings() {
    // "Autowrap changed": the host set DECAWM; autowrap turned off in Set-Up. The text and cursor stay.
    Terminal& t = fresh();
    send(t, "\x1b[?7hhello\x1b[3;5H");
    Settings old = kMacLinux, now = kMacLinux;
    now.autowrap = false;
    t.apply(old, now);
    TEST_ASSERT_FALSE(t.screen().autowrap());
    TEST_ASSERT_EQUAL_STRING("hello", row0(t, 5).c_str());
    AT(2, 4);

    // An unchanged setting leaves a mode the host set: the host reset DECAWM and set LNM, then only
    // the rate changed.
    fresh();
    send(t, "\x1b[?7l\x1b[20h");
    now = kMacLinux;
    now.baud = 9600;
    t.apply(kMacLinux, now);
    TEST_ASSERT_FALSE(t.screen().autowrap());
    send(t, "x\n");
    AT(1, 0);  // LNM still set
    // ... while a changed one takes its value, and RIS then returns to the new settings
    old = now;
    now.lnm = true;
    now.autowrap = true;
    send(t, "\x1b[20l");
    t.apply(old, now);
    send(t, "y\n");
    AT(2, 0);
    send(t, "\x1b[?7l\x1b" "c");
    TEST_ASSERT_TRUE(t.screen().autowrap());

    // Keys: the layout and Backspace as now set; Lock only when its setting changed; Hold kept
    fresh();
    press(t, key::ScrollLock);
    TEST_ASSERT_TRUE(t.held());
    now = kMacLinux;
    now.backspace_sends_bs = true;
    t.apply(kMacLinux, now);
    TEST_ASSERT_TRUE(t.held());
    TEST_ASSERT_EQUAL_STRING("\x08", press(t, key::Backspace).c_str());
    press(t, key::CapsLock);  // Lock on by hand; an unchanged Lock setting leaves it
    t.apply(now, now);
    TEST_ASSERT_EQUAL_HEX8(0x04, t.leds() & 0x04);
    old = now;
    now.lock_at_start = true;
    press(t, key::CapsLock);  // off by hand, then the setting turns on
    t.apply(old, now);
    TEST_ASSERT_EQUAL_HEX8(0x04, t.leds() & 0x04);

    // Local echo, and 7-bit decoding, change only when their settings do
    fresh();
    now = kMacLinux;
    now.local_echo = true;
    now.decoding = Decoding::SevenBit;
    t.apply(kMacLinux, now);
    press(t, key::Q);
    TEST_ASSERT_EQUAL_HEX8('q', t.screen().cell(0, 0));
    t.receive(0xC1);  // an Apple II's "A"
    TEST_ASSERT_EQUAL_HEX8('A', t.screen().cell(0, 1));

    // The status line turned on: 23 rows, and the screen cleared
    fresh();
    send(t, "text");
    now = kMacLinux;
    now.status_line = StatusLine::Bottom;
    t.apply(kMacLinux, now);
    TEST_ASSERT_EQUAL_UINT8(23, t.screen().rows());
    TEST_ASSERT_EQUAL_HEX8(' ', t.screen().cell(0, 0));
    AT(0, 0);
    TEST_ASSERT_EQUAL_STRING("", g_out.log.c_str());
}

// ---------------------------------------------------------------- Set-Up (terminal-setup)

// The board's side of Set-Up, faked: a clock and a store.
struct FakeBoard : SetupBoard {
    bool known = true, clock_ok = true, store_ok = true;
    DateTime now{2026, 12, 16, 14, 5, 0};
    uint8_t stored[kRecordBytes] = {};
    int saves = 0;
    bool time(DateTime& t) override {
        if (known) t = now;
        return known;
    }
    bool set_time(const DateTime& t) override {
        if (!clock_ok) return false;
        now = t;
        known = true;
        return true;
    }
    bool save(const uint8_t r[kRecordBytes]) override {
        if (!store_ok) return false;
        memcpy(stored, r, kRecordBytes);
        ++saves;
        return true;
    }
};

// A Set-Up row as text, without its reverse bits.
static std::string setup_row(const Setup& s, uint8_t r) {
    uint8_t out[kCols];
    s.row(r, out);
    std::string text;
    for (uint8_t c : out) text += static_cast<char>(c & 0x7F);
    while (!text.empty() && text.back() == ' ') text.pop_back();
    return text;
}

static bool setup_reversed(const Setup& s, uint8_t r) {
    uint8_t out[kCols];
    s.row(r, out);
    for (uint8_t c : out)
        if (!(c & 0x80)) return false;
    return true;
}

static std::string item_row(const Setup& s, uint8_t item) { return setup_row(s, Setup::kFirstItem + item); }
static std::string value_of(const Setup& s, uint8_t item) {
    const std::string row = item_row(s, item);  // trimmed, so an empty value leaves it short
    return row.size() > Setup::kValueCol ? row.substr(Setup::kValueCol) : "";
}

static Setup::Action skey(Setup& s, uint8_t k, char typed = 0) { return s.key({k, true, false}, typed); }
static void choose(Setup& s, uint8_t item) {
    while (s.item() != item) skey(s, key::Down);
}
static void type_text(Setup& s, const char* text) {
    while (*text) skey(s, key::A, *text++);
}

static Profiles g_profiles;
static FakeBoard g_board;
static Setup g_setup;

static Setup& open_setup(uint8_t active = kMac) {
    g_profiles.use_builtins();
    g_profiles.active = active;
    g_board = FakeBoard();
    g_setup = Setup();
    g_setup.open(g_profiles, g_board, "0.4.0");
    return g_setup;
}

// "The Set-Up screen", "Port settings in Set-Up", "Terminal settings in Set-Up"
static void test_setup_screen() {
    Setup& s = open_setup(kSbc);  // "Set-Up shows the active profile"
    TEST_ASSERT_TRUE(s.up());
    TEST_ASSERT_EQUAL_HEX32(0xFFFFFF, s.dirty());
    TEST_ASSERT_EQUAL_STRING(" Set-Up SBC    fw 0.4.0            14:05", setup_row(s, 0).c_str());
    TEST_ASSERT_EQUAL_STRING(" Rate               19200", item_row(s, Setup::kRate).c_str());
    const char* rows[] = {
        " Rate               19200",       " Data bits          8",
        " Parity             none",        " Stop bits          1",
        " Flow control       none",        " Received data      7-bit",
        " New line (LNM)     off",         " CR also LF         off",
        " Autowrap           on",          " Keys               DEC",
        " Backspace sends    BS",          " Caps Lock at start off",
        " Local echo         off",         " Text colour        15 white",
        " Backdrop colour    4 dark blue", " Status line        bottom",
        " Answerback         (none)",      " Power-up profile   MAC",
        " Clock              2026-12-16 14:05",
    };
    for (uint8_t i = 0; i < Setup::kItems; ++i) TEST_ASSERT_EQUAL_STRING(rows[i], item_row(s, i).c_str());
    TEST_ASSERT_EQUAL_STRING("", setup_row(s, Setup::kMessageRow).c_str());
    TEST_ASSERT_EQUAL_STRING(" Up/Down choose   Left/Right change", setup_row(s, 21).c_str());
    TEST_ASSERT_EQUAL_STRING(" Enter edit   P next profile   R recall", setup_row(s, 22).c_str());
    TEST_ASSERT_EQUAL_STRING(" S save   Esc leave", setup_row(s, 23).c_str());
    // The chosen row is in reverse, and only it
    TEST_ASSERT_TRUE(setup_reversed(s, Setup::kFirstItem));
    for (uint8_t r = 0; r < kRows; ++r)
        if (r != Setup::kFirstItem) TEST_ASSERT_FALSE(setup_reversed(s, r));
    // Up and Down choose, and wrap; a move marks the two rows
    s.clear_dirty();
    skey(s, key::Down);
    TEST_ASSERT_EQUAL_UINT8(Setup::kDataBits, s.item());
    TEST_ASSERT_EQUAL_HEX32(0x6, s.dirty());
    TEST_ASSERT_TRUE(setup_reversed(s, 2));
    TEST_ASSERT_FALSE(setup_reversed(s, 1));
    skey(s, key::Up);
    skey(s, key::Up);
    TEST_ASSERT_EQUAL_UINT8(Setup::kClock, s.item());
    s.key({key::Down, true, true}, 0);  // a repeat moves too
    TEST_ASSERT_EQUAL_UINT8(Setup::kRate, s.item());
    // The unknown time
    g_board.known = false;
    TEST_ASSERT_EQUAL_STRING(" Set-Up SBC    fw 0.4.0            --:--", setup_row(s, 0).c_str());
    TEST_ASSERT_EQUAL_STRING("not known", value_of(s, Setup::kClock).c_str());
    s.clear_dirty();
    s.time_changed();
    TEST_ASSERT_EQUAL_HEX32(1ul | 1ul << (Setup::kFirstItem + Setup::kClock), s.dirty());
}

// "Changing a setting"
static void test_setup_changes() {
    Setup& s = open_setup(kSbc);
    skey(s, key::Right);  // "Step the rate"
    TEST_ASSERT_EQUAL_STRING("38400", value_of(s, Setup::kRate).c_str());
    TEST_ASSERT_TRUE(g_profiles.unsaved);
    TEST_ASSERT_EQUAL_STRING(" Set-Up SBC *  fw 0.4.0            14:05", setup_row(s, 0).c_str());
    skey(s, key::Right);
    skey(s, key::Right);
    skey(s, key::Right);  // "Wrap"
    TEST_ASSERT_EQUAL_STRING("300", value_of(s, Setup::kRate).c_str());
    skey(s, key::Left);
    TEST_ASSERT_EQUAL_STRING("115200", value_of(s, Setup::kRate).c_str());
    // Every stepped setting, forward through its values and back to where it began
    const struct {
        uint8_t item;
        const char* values;
    } steps[] = {
        {Setup::kDataBits, "8|7|8"},
        {Setup::kParity, "none|even|odd|mark|space|none"},
        {Setup::kStopBits, "1|2|1"},
        {Setup::kFlow, "none|RTS/CTS|XON/XOFF|none"},
        {Setup::kDecoding, "7-bit|UTF-8|7-bit"},
        {Setup::kLnm, "off|on|off"},
        {Setup::kCrLf, "off|on|off"},
        {Setup::kAutowrap, "on|off|on"},
        {Setup::kLayout, "DEC|xterm|DEC"},
        {Setup::kBackspace, "BS|DEL|BS"},
        {Setup::kLock, "off|on|off"},
        {Setup::kEcho, "off|on|off"},
        {Setup::kStatus, "bottom|off|top|bottom"},
        {Setup::kPowerUp, "MAC|SBC|A2|MAC"},
    };
    for (const auto& st : steps) {
        choose(s, st.item);
        std::string seen = value_of(s, st.item);
        const std::string want = st.values;
        while (seen.size() < want.size()) {
            skey(s, key::Right);
            seen += "|" + value_of(s, st.item);
        }
        TEST_ASSERT_EQUAL_STRING(want.c_str(), seen.c_str());
    }
    // "Colours never match": backdrop 4, text 5, Left on the text colour gives 3
    choose(s, Setup::kText);
    g_profiles.current().text_colour = 5;
    skey(s, key::Left);
    TEST_ASSERT_EQUAL_STRING("3 light green", value_of(s, Setup::kText).c_str());
    skey(s, key::Right);
    TEST_ASSERT_EQUAL_STRING("5 light blue", value_of(s, Setup::kText).c_str());
    g_profiles.current().text_colour = 15;
    skey(s, key::Right);  // wraps past 15 to 1
    TEST_ASSERT_EQUAL_STRING("1 black", value_of(s, Setup::kText).c_str());
    choose(s, Setup::kBackdrop);
    skey(s, key::Left);
    skey(s, key::Left);
    skey(s, key::Left);  // 4, 3, 2, then 1 is the text's: 15
    TEST_ASSERT_EQUAL_STRING("15 white", value_of(s, Setup::kBackdrop).c_str());
    // Left and Right on the typed rows change nothing
    choose(s, Setup::kAnswerback);
    skey(s, key::Right);
    TEST_ASSERT_EQUAL_STRING("(none)", value_of(s, Setup::kAnswerback).c_str());
}

// "Entering and leaving Set-Up" in Set-Up; "Set-Up keeps the host waiting": keys reach only Set-Up.
static void test_setup_leaving() {
    Setup& s = open_setup();
    // "Print Screen held down": its repeats keep Set-Up up
    TEST_ASSERT_TRUE(s.key({key::PrintScreen, true, true}, 0) == Setup::Action::None);
    TEST_ASSERT_TRUE(s.up());
    TEST_ASSERT_TRUE(s.key({key::PrintScreen, false, false}, 0) == Setup::Action::None);  // its release
    TEST_ASSERT_TRUE(s.up());
    for (uint8_t k : {key::Esc, key::PrintScreen, key::F3}) {
        open_setup();
        skey(s, key::Right);  // MAC's rate wraps to 300
        TEST_ASSERT_TRUE(skey(s, k) == Setup::Action::Leave);
        TEST_ASSERT_FALSE(s.up());
        TEST_ASSERT_EQUAL_UINT32(115200, s.before().baud);
        TEST_ASSERT_EQUAL_UINT32(300, g_profiles.current().baud);
        TEST_ASSERT_TRUE(skey(s, key::Right) == Setup::Action::None);  // nothing acts once it's down
        TEST_ASSERT_EQUAL_UINT32(300, g_profiles.current().baud);
    }
}

// "Three profiles", "Recall", "Saving", "The power-up profile", "The stored record"
static void test_setup_profiles() {
    Setup& s = open_setup();
    skey(s, key::A, 'p');  // "Switch to SBC"
    TEST_ASSERT_EQUAL_UINT8(kSbc, g_profiles.active);
    TEST_ASSERT_EQUAL_STRING(" Set-Up SBC    fw 0.4.0            14:05", setup_row(s, 0).c_str());
    TEST_ASSERT_EQUAL_STRING("19200", value_of(s, Setup::kRate).c_str());
    TEST_ASSERT_FALSE(g_profiles.unsaved);  // which profile is active isn't stored
    TEST_ASSERT_TRUE(skey(s, key::Esc) == Setup::Action::Leave);
    TEST_ASSERT_EQUAL_UINT32(115200, s.before().baud);
    TEST_ASSERT_EQUAL_UINT32(19200, g_profiles.current().baud);

    open_setup();  // "Unsaved edits survive a switch"
    skey(s, key::Left);
    skey(s, key::A, 'P');
    skey(s, key::A, 'p');
    skey(s, key::A, 'p');
    TEST_ASSERT_EQUAL_UINT8(kMac, g_profiles.active);
    TEST_ASSERT_EQUAL_STRING("57600", value_of(s, Setup::kRate).c_str());
    TEST_ASSERT_EQUAL_STRING(" Set-Up MAC *  fw 0.4.0            14:05", setup_row(s, 0).c_str());

    open_setup(kSbc);  // "Recall SBC"
    skey(s, key::Left);
    TEST_ASSERT_EQUAL_STRING("9600", value_of(s, Setup::kRate).c_str());
    skey(s, key::A, 'r');
    TEST_ASSERT_EQUAL_STRING("19200", value_of(s, Setup::kRate).c_str());
    TEST_ASSERT_TRUE(g_profiles.unsaved);
    s.key({key::A, true, true}, 'r');  // a repeat of R does nothing more

    open_setup(kSbc);  // "Saved over a power cycle": the record holds SBC's 9600
    skey(s, key::Left);
    TEST_ASSERT_EQUAL_INT(0, g_board.saves);  // "Not saved": nothing is stored until S
    skey(s, key::A, 's');
    TEST_ASSERT_EQUAL_INT(1, g_board.saves);
    TEST_ASSERT_FALSE(g_profiles.unsaved);
    TEST_ASSERT_EQUAL_STRING(" Saved.", setup_row(s, Setup::kMessageRow).c_str());
    skey(s, key::Down);  // the message goes with the next key
    TEST_ASSERT_EQUAL_STRING("", setup_row(s, Setup::kMessageRow).c_str());
    Profiles after;
    TEST_ASSERT_EQUAL_HEX8(0, load(after, g_board.stored).fell_back);
    TEST_ASSERT_EQUAL_UINT32(9600, after.set[kSbc].baud);
    TEST_ASSERT_EQUAL_UINT8(kMac, after.active);  // the power-up profile, not the one that was active

    open_setup();  // a store that fails keeps the mark
    g_board.store_ok = false;
    skey(s, key::Right);
    skey(s, key::A, 's');
    TEST_ASSERT_TRUE(g_profiles.unsaved);
    TEST_ASSERT_EQUAL_STRING(" Not saved: the store didn't take it.", setup_row(s, Setup::kMessageRow).c_str());

    open_setup();  // "Start on SBC"
    choose(s, Setup::kPowerUp);
    skey(s, key::Right);
    TEST_ASSERT_EQUAL_STRING("SBC", value_of(s, Setup::kPowerUp).c_str());
    TEST_ASSERT_TRUE(g_profiles.unsaved);
    skey(s, key::A, 'S');
    TEST_ASSERT_EQUAL_HEX8(0, load(after, g_board.stored).fell_back);
    TEST_ASSERT_EQUAL_UINT8(kSbc, after.active);
    TEST_ASSERT_EQUAL_UINT8(kSbc, after.power_up);

    // "RIS keeps the profile": A2 made active without saving, then ESC c
    open_setup();
    skey(s, key::A, 'p');
    skey(s, key::A, 'p');
    skey(s, key::Esc);
    Terminal& t = fresh();
    t.apply(s.before(), g_profiles.current());
    send(t, "\x1b" "c");
    t.receive(0xC1);  // 7-bit: an Apple II's "A"
    send(t, "\r");    // CR also LF
    TEST_ASSERT_EQUAL_HEX8('A', t.screen().cell(0, 0));
    AT(1, 0);
    TEST_ASSERT_EQUAL_HEX8(0x04, t.leds() & 0x04);  // Caps Lock at start

    // Recovery: Set-Up says so until S
    g_profiles.use_builtins();
    g_profiles.unsaved = true;
    g_board = FakeBoard();
    g_setup = Setup();
    g_setup.open(g_profiles, g_board, "0.4.0", true);
    TEST_ASSERT_EQUAL_STRING(" Built-in profiles in use. S saves them.", setup_row(s, Setup::kMessageRow).c_str());
    skey(s, key::Down);
    TEST_ASSERT_EQUAL_STRING(" Built-in profiles in use. S saves them.", setup_row(s, Setup::kMessageRow).c_str());
    TEST_ASSERT_EQUAL_STRING(" Set-Up MAC *  fw 0.4.0            14:05", setup_row(s, 0).c_str());
    skey(s, key::A, 's');
    TEST_ASSERT_EQUAL_STRING(" Saved.", setup_row(s, Setup::kMessageRow).c_str());
    skey(s, key::Down);
    TEST_ASSERT_EQUAL_STRING("", setup_row(s, Setup::kMessageRow).c_str());
}

// "Editing the answerback", "Setting the clock"
static void test_setup_editor() {
    Setup& s = open_setup();
    choose(s, Setup::kAnswerback);
    uint8_t row, col;
    TEST_ASSERT_FALSE(s.cursor(row, col));
    skey(s, key::Enter);  // "New answerback"
    TEST_ASSERT_TRUE(s.cursor(row, col));
    TEST_ASSERT_EQUAL_UINT8(Setup::kFirstItem + Setup::kAnswerback, row);
    TEST_ASSERT_EQUAL_UINT8(Setup::kValueCol, col);
    TEST_ASSERT_EQUAL_STRING(" Type; Enter keeps it, Esc undoes.", setup_row(s, Setup::kMessageRow).c_str());
    type_text(s, "SBC1");
    TEST_ASSERT_TRUE(s.cursor(row, col));
    TEST_ASSERT_EQUAL_UINT8(Setup::kValueCol + 4, col);
    TEST_ASSERT_FALSE(g_profiles.unsaved);  // not until Enter
    skey(s, key::Enter);
    TEST_ASSERT_EQUAL_STRING("SBC1", value_of(s, Setup::kAnswerback).c_str());
    TEST_ASSERT_EQUAL_STRING("SBC1", g_profiles.current().answerback);
    TEST_ASSERT_TRUE(g_profiles.unsaved);
    TEST_ASSERT_FALSE(s.cursor(row, col));
    // Backspace, a limit of 20, characters that aren't printable, and Esc restoring the old text
    skey(s, key::Enter);
    skey(s, key::Backspace);
    s.key({key::Backspace, true, true}, 0);  // Backspace repeats
    type_text(s, "\x01");
    TEST_ASSERT_EQUAL_STRING("SB", value_of(s, Setup::kAnswerback).c_str());
    type_text(s, "abcdefghijklmnopqrstuvwxyz");
    TEST_ASSERT_EQUAL_STRING("SBabcdefghijklmnopqr", value_of(s, Setup::kAnswerback).c_str());
    TEST_ASSERT_TRUE(s.cursor(row, col));
    TEST_ASSERT_EQUAL_UINT8(kCols - 1, col);
    TEST_ASSERT_TRUE(skey(s, key::Esc) == Setup::Action::None);  // Esc leaves the editor, not Set-Up
    TEST_ASSERT_TRUE(s.up());
    TEST_ASSERT_EQUAL_STRING("SBC1", value_of(s, Setup::kAnswerback).c_str());
    skey(s, key::Enter);  // all 20, kept
    type_text(s, "abcdefghijklmnopq");
    skey(s, key::Enter);
    TEST_ASSERT_EQUAL_STRING("SBC1abcdefghijklmnop", g_profiles.current().answerback);
    TEST_ASSERT_EQUAL_STRING(" Answerback         SBC1abcdefghijklmnop", item_row(s, Setup::kAnswerback).c_str());

    // "Set the time": the editor starts with the time and the cursor on its first digit. Typing it in full
    // replaces it; the separators typed are stepped over. (On the board on 2026-12-16 the editor started
    // full and dropped every digit, so Enter set the old time.)
    choose(s, Setup::kClock);
    skey(s, key::Enter);
    TEST_ASSERT_EQUAL_STRING("2026-12-16 14:05", value_of(s, Setup::kClock).c_str());
    TEST_ASSERT_EQUAL_STRING(" Type over it; Enter sets, Esc undoes.", setup_row(s, Setup::kMessageRow).c_str());
    TEST_ASSERT_TRUE(s.cursor(row, col));
    TEST_ASSERT_EQUAL_UINT8(Setup::kValueCol, col);
    type_text(s, "2027-01-02 03:04");
    TEST_ASSERT_EQUAL_STRING("2027-01-02 03:04", value_of(s, Setup::kClock).c_str());
    TEST_ASSERT_TRUE(s.cursor(row, col));
    TEST_ASSERT_EQUAL_UINT8(Setup::kValueCol + 16, col);  // past the last digit
    type_text(s, "9x");  // nothing more fits
    TEST_ASSERT_EQUAL_STRING("2027-01-02 03:04", value_of(s, Setup::kClock).c_str());
    // Backspace and Left move back a digit at a time, over the separators, and stop at the first;
    // Right moves on. Digits alone are enough: the cursor steps over the separators.
    skey(s, key::Backspace);
    s.key({key::Backspace, true, true}, 0);  // it repeats
    skey(s, key::Left);
    TEST_ASSERT_TRUE(s.cursor(row, col));
    TEST_ASSERT_EQUAL_UINT8(Setup::kValueCol + 12, col);  // 16, 15, 14, then over ':' to 12
    for (int i = 0; i < 20; ++i) skey(s, key::Left);
    TEST_ASSERT_TRUE(s.cursor(row, col));
    TEST_ASSERT_EQUAL_UINT8(Setup::kValueCol, col);
    for (int i = 0; i < 8; ++i) skey(s, key::Right);
    TEST_ASSERT_TRUE(s.cursor(row, col));
    TEST_ASSERT_EQUAL_UINT8(Setup::kValueCol + 11, col);  // the hour's first digit
    type_text(s, "2030");
    TEST_ASSERT_EQUAL_STRING("2027-01-02 20:30", value_of(s, Setup::kClock).c_str());
    skey(s, key::Right);  // stays past the last digit
    TEST_ASSERT_TRUE(s.cursor(row, col));
    TEST_ASSERT_EQUAL_UINT8(Setup::kValueCol + 16, col);
    skey(s, key::Enter);
    TEST_ASSERT_EQUAL_UINT16(2027, g_board.now.year);
    TEST_ASSERT_EQUAL_UINT8(20, g_board.now.hour);
    TEST_ASSERT_EQUAL_UINT8(30, g_board.now.minute);
    TEST_ASSERT_EQUAL_UINT8(0, g_board.now.second);
    TEST_ASSERT_EQUAL_STRING(" Clock set.", setup_row(s, Setup::kMessageRow).c_str());
    TEST_ASSERT_EQUAL_STRING(" Set-Up MAC *  fw 0.4.0            20:30", setup_row(s, 0).c_str());

    // "Not a date": refused, the clock unchanged, and the editor still open
    skey(s, key::Enter);
    type_text(s, "2026-02-30 10:00");
    skey(s, key::Enter);
    TEST_ASSERT_EQUAL_STRING(" Not a date: YYYY-MM-DD HH:MM", setup_row(s, Setup::kMessageRow).c_str());
    TEST_ASSERT_EQUAL_UINT8(1, g_board.now.month);
    TEST_ASSERT_TRUE(s.cursor(row, col));
    skey(s, key::Esc);
    TEST_ASSERT_EQUAL_STRING("2027-01-02 20:30", value_of(s, Setup::kClock).c_str());

    // An unknown time starts the editor on the format, which Enter refuses until it's typed over; a clock
    // that doesn't answer is reported
    g_board.known = false;
    g_board.clock_ok = false;
    skey(s, key::Enter);
    TEST_ASSERT_EQUAL_STRING("YYYY-MM-DD HH:MM", value_of(s, Setup::kClock).c_str());
    skey(s, key::Enter);
    TEST_ASSERT_EQUAL_STRING(" Not a date: YYYY-MM-DD HH:MM", setup_row(s, Setup::kMessageRow).c_str());
    type_text(s, "2028-02-29 00:00");
    skey(s, key::Enter);
    TEST_ASSERT_EQUAL_STRING(" Not set: the clock didn't answer.", setup_row(s, Setup::kMessageRow).c_str());
    TEST_ASSERT_FALSE(s.cursor(row, col));

    // Print Screen leaves even from the editor, dropping the edit
    choose(s, Setup::kAnswerback);
    skey(s, key::Enter);
    type_text(s, "zz");
    TEST_ASSERT_TRUE(skey(s, key::PrintScreen) == Setup::Action::Leave);
    TEST_ASSERT_EQUAL_STRING("SBC1abcdefghijklmnop", g_profiles.current().answerback);
}

// The clock's text: "Setting the clock", with 29 February in a leap year and in another year.
static void test_parse_clock() {
    DateTime t{};
    TEST_ASSERT_TRUE(parse_clock("2026-12-15 20:30", t));
    TEST_ASSERT_TRUE(t.year == 2026 && t.month == 12 && t.day == 15 && t.hour == 20 && t.minute == 30 && t.second == 0);
    TEST_ASSERT_TRUE(parse_clock("2028-02-29 23:59", t));
    const char* bad[] = {"2027-02-29 00:00", "2026-02-30 10:00", "2026-04-31 10:00", "2026-13-01 00:00",
                         "2026-00-10 00:00", "2026-01-00 00:00", "2026-12-15 24:00", "2026-12-15 20:60",
                         "1999-12-31 23:59", "2100-01-01 00:00", "2026-12-15 20:30:00", "2026-12-15 20:3",
                         "2026-12-15  20:30", "2026/12/15 20:30", "", "2026-12-15 2O:30"};
    for (const char* b : bad) {
        t = DateTime{1, 2, 3, 4, 5, 6};
        TEST_ASSERT_FALSE_MESSAGE(parse_clock(b, t), b);
        TEST_ASSERT_EQUAL_UINT16(1, t.year);  // unchanged
    }
    char text[kClockText + 1];
    format_clock({2026, 1, 2, 3, 4, 5}, text);
    TEST_ASSERT_EQUAL_STRING("2026-01-02 03:04", text);
    TEST_ASSERT_EQUAL_UINT8(29, days_in(2000, 2));
    TEST_ASSERT_EQUAL_UINT8(28, days_in(2026, 2));
}

// The keys that enter Set-Up: terminal-keyboard "Print Screen enters Set-Up", "F3 is Set-Up"; and
// "Typing in Set-Up".
static void test_setup_keys() {
    Terminal& t = fresh();  // xterm
    TEST_ASSERT_TRUE(t.key({key::PrintScreen, true, false}));
    TEST_ASSERT_FALSE(t.key({key::PrintScreen, true, true}));  // a repeat isn't a press
    TEST_ASSERT_FALSE(t.key({key::PrintScreen, false, false}));
    TEST_ASSERT_EQUAL_STRING("", g_out.sent.c_str());
    TEST_ASSERT_FALSE(t.key({key::F3, true, false}));  // the xterm layout's F3 is a function key
    TEST_ASSERT_EQUAL_STRING("\x1bOR", g_out.sent.c_str());
    Terminal& d = with([](Settings& s) { s.layout = Layout::Dec; });
    TEST_ASSERT_TRUE(d.key({key::F3, true, false}));
    TEST_ASSERT_TRUE(d.key({key::PrintScreen, true, false}));
    TEST_ASSERT_FALSE(d.key({key::F2, true, false}));
    TEST_ASSERT_FALSE(d.key({key::F4, true, false}));
    TEST_ASSERT_EQUAL_STRING("", g_out.sent.c_str());

    // "Typing in Set-Up": characters come back for Set-Up, and nothing reaches the host or the screen
    t = fresh();
    TEST_ASSERT_EQUAL_HEX8('a', t.typed({key::A, true, false}));
    TEST_ASSERT_EQUAL_HEX8(0, t.typed({key::A, false, false}));
    t.typed({key::LeftShift, true, false});
    TEST_ASSERT_EQUAL_HEX8('A', t.typed({key::A, true, false}));
    TEST_ASSERT_EQUAL_HEX8('@', t.typed({key::D2, true, true}));  // repeats type
    t.typed({key::LeftShift, false, false});
    t.typed({key::CapsLock, true, false});
    TEST_ASSERT_EQUAL_HEX8('Q', t.typed({key::Q, true, false}));
    TEST_ASSERT_EQUAL_HEX8('1', t.typed({key::D1, true, false}));
    t.typed({key::CapsLock, true, false});
    t.typed({key::LeftCtrl, true, false});
    TEST_ASSERT_EQUAL_HEX8(0, t.typed({key::C, true, false}));
    t.typed({key::LeftCtrl, false, false});
    TEST_ASSERT_EQUAL_HEX8(0, t.typed({key::Up, true, false}));
    TEST_ASSERT_EQUAL_HEX8(0, t.typed({key::Pause, true, false}));      // no Break
    TEST_ASSERT_EQUAL_HEX8(0, t.typed({key::ScrollLock, true, false}));  // no Hold Screen
    TEST_ASSERT_EQUAL_HEX8(' ', t.typed({key::Space, true, false}));
    TEST_ASSERT_EQUAL_STRING("", g_out.sent.c_str());
    TEST_ASSERT_EQUAL_INT(0, g_out.breaks);
    TEST_ASSERT_FALSE(t.held());
    TEST_ASSERT_EQUAL_HEX8(' ', t.screen().cell(0, 0));
    // A Shift pressed in Set-Up and released after it is still tracked
    t.typed({key::RightShift, true, false});
    TEST_ASSERT_EQUAL_STRING("B", press(t, key::B).c_str());
    t.key({key::RightShift, false, false});
    TEST_ASSERT_EQUAL_STRING("b", press(t, key::B).c_str());
}

// Lock at power-up is a setting.
static void test_lock_at_start() {
    Terminal& t = with([](Settings& s) { s.lock_at_start = true; });
    TEST_ASSERT_EQUAL_STRING("A", press(t, key::A).c_str());
    TEST_ASSERT_EQUAL_HEX8(0x04, t.leds());
}

// "Control characters": Table 3-5, and the scenarios.
static void test_control_characters() {
    Terminal& t = fresh();
    TEST_ASSERT_EQUAL_STRING("\x03", press(t, key::C, {key::LeftCtrl}).c_str());
    TEST_ASSERT_EQUAL_STRING("\x01\x1a", (press(t, key::A, {key::RightCtrl}) + press(t, key::Z, {key::LeftCtrl, key::LeftShift})).c_str());
    const struct {
        uint8_t key;
        char code;
    } table[] = {{key::Space, 0x00}, {key::D2, 0x00}, {key::D3, 0x1B}, {key::LeftBracket, 0x1B}, {key::D4, 0x1C},
                 {key::Backslash, 0x1C}, {key::D5, 0x1D}, {key::RightBracket, 0x1D}, {key::D6, 0x1E},
                 {key::Grave, 0x1E}, {key::D7, 0x1F}, {key::D8, 0x7F}};
    for (const auto& c : table) {
        const std::string sent = press(t, c.key, {key::LeftCtrl});
        TEST_ASSERT_EQUAL_size_t(1, sent.size());
        TEST_ASSERT_EQUAL_HEX8(c.code, sent[0]);
    }
    TEST_ASSERT_EQUAL_STRING("\x1f", press(t, key::Slash, {key::LeftCtrl}).c_str());  // xterm: US
    TEST_ASSERT_EQUAL_STRING("1", press(t, key::D1, {key::LeftCtrl}).c_str());       // not in the table
    dec();
    TEST_ASSERT_EQUAL_STRING("\x1c", press(t, key::Slash, {key::LeftCtrl}).c_str());  // "4 or /"
    TEST_ASSERT_EQUAL_STRING("\x1f", press(t, key::Slash, {key::LeftCtrl, key::LeftShift}).c_str());  // "7 or ?"
    TEST_ASSERT_EQUAL_STRING("\x1c", press(t, key::Backslash, {key::LeftCtrl}).c_str());
}

// "Alt sends ESC first".
static void test_alt_sends_esc() {
    Terminal& t = fresh();
    TEST_ASSERT_EQUAL_STRING("\x1b" "f", press(t, key::F, {key::LeftAlt}).c_str());
    TEST_ASSERT_EQUAL_STRING("\x1b" "F", press(t, key::F, {key::RightAlt, key::LeftShift}).c_str());
    TEST_ASSERT_EQUAL_STRING("\x1b\x03", press(t, key::C, {key::LeftAlt, key::LeftCtrl}).c_str());
    TEST_ASSERT_EQUAL_STRING("\x1b\x1b[A", press(t, key::Up, {key::LeftAlt}).c_str());
    TEST_ASSERT_EQUAL_STRING("", press(t, key::PrintScreen, {key::LeftAlt}).c_str());  // nothing, not a lone ESC
}

// "Return, Backspace, Tab and Esc".
static void test_return_backspace_tab_esc() {
    Terminal& t = fresh();
    TEST_ASSERT_EQUAL_STRING("\r", press(t, key::Enter).c_str());
    TEST_ASSERT_EQUAL_STRING("\x7f", press(t, key::Backspace).c_str());
    TEST_ASSERT_EQUAL_STRING("\t", press(t, key::Tab).c_str());
    TEST_ASSERT_EQUAL_STRING("\x1b", press(t, key::Esc).c_str());
    send(t, "\x1b[20h");  // "Return in newline mode"
    TEST_ASSERT_EQUAL_STRING("\r\n", press(t, key::Enter).c_str());
    with([](Settings& s) { s.backspace_sends_bs = true; });  // "Backspace for a 6502 monitor"
    TEST_ASSERT_EQUAL_STRING("\x08", press(t, key::Backspace).c_str());
}

// "Cursor keys", "Editing keys" and "Function keys F6-F12".
static void test_cursor_editing_function_keys() {
    for (int layout = 0; layout < 2; ++layout) {
        Terminal& t = layout ? dec() : fresh();
        TEST_ASSERT_EQUAL_STRING("\x1b[A\x1b[B\x1b[C\x1b[D",
                                 (press(t, key::Up) + press(t, key::Down) + press(t, key::Right) + press(t, key::Left)).c_str());
        send(t, "\x1b[?1h");  // "Application cursor keys"
        TEST_ASSERT_EQUAL_STRING("\x1bOA\x1bOB\x1bOC\x1bOD",
                                 (press(t, key::Up) + press(t, key::Down) + press(t, key::Right) + press(t, key::Left)).c_str());
        TEST_ASSERT_EQUAL_STRING("\x1b[1~\x1b[2~\x1b[3~\x1b[4~\x1b[5~\x1b[6~",
                                 (press(t, key::Home) + press(t, key::Insert) + press(t, key::Delete) + press(t, key::End) +
                                  press(t, key::PageUp) + press(t, key::PageDown))
                                     .c_str());
        std::string f;
        for (uint8_t k = key::F6; k <= key::F12; ++k) f += press(t, k);
        TEST_ASSERT_EQUAL_STRING("\x1b[17~\x1b[18~\x1b[19~\x1b[20~\x1b[21~\x1b[23~\x1b[24~", f.c_str());
    }
}

// "The DEC layout's top row and keypad".
static void test_dec_layout() {
    Terminal& t = dec();
    TEST_ASSERT_EQUAL_STRING("\x1bOP\x1bOQ\x1bOR\x1bOS",
                             (press(t, key::NumLock) + press(t, key::KpSlash) + press(t, key::KpStar) + press(t, key::KpMinus)).c_str());
    TEST_ASSERT_EQUAL_HEX8(0, t.leds());  // "PF1": the Num Lock LED doesn't change
    std::string pad;
    const uint8_t keys[] = {key::Kp0, key::Kp1, key::Kp2, key::Kp3, key::Kp4, key::Kp5, key::Kp6,
                            key::Kp7, key::Kp8, key::Kp9, key::KpPeriod, key::KpPlus, key::KpEnter};
    for (uint8_t k : keys) pad += press(t, k);
    TEST_ASSERT_EQUAL_STRING("0123456789.,\r", pad.c_str());
    send(t, "\x1b=");  // "Application keypad"
    TEST_ASSERT_EQUAL_STRING("\x1bOu", press(t, key::Kp5).c_str());
    pad.clear();
    for (uint8_t k : keys) pad += press(t, k);
    TEST_ASSERT_EQUAL_STRING("\x1bOp\x1bOq\x1bOr\x1bOs\x1bOt\x1bOu\x1bOv\x1bOw\x1bOx\x1bOy\x1bOn\x1bOl\x1bOM", pad.c_str());
    send(t, "\x1b>");
    TEST_ASSERT_EQUAL_STRING("5", press(t, key::Kp5).c_str());
    // F1-F5 are local keys
    TEST_ASSERT_EQUAL_STRING("", (press(t, key::F2) + press(t, key::F3) + press(t, key::F4)).c_str());  // "F2 sends nothing"
    TEST_ASSERT_EQUAL_STRING("", press(t, key::F1).c_str());
    TEST_ASSERT_TRUE(t.held());
    TEST_ASSERT_EQUAL_HEX8(0x01, t.leds());
    press(t, key::F1);
    TEST_ASSERT_FALSE(t.held());
    TEST_ASSERT_EQUAL_STRING("", press(t, key::F5).c_str());
    TEST_ASSERT_EQUAL_INT(1, g_out.breaks);
    TEST_ASSERT_EQUAL_STRING("", g_out.log.c_str());
}

// "The xterm layout's top row and keypad".
static void test_xterm_layout() {
    Terminal& t = fresh();
    std::string f;
    for (uint8_t k = key::F1; k <= key::F5; ++k) f += press(t, k);
    TEST_ASSERT_EQUAL_STRING("\x1bOP\x1bOQ\x1bOR\x1bOS\x1b[15~", f.c_str());  // "F1 in the xterm layout"
    TEST_ASSERT_EQUAL_STRING("/*-+", (press(t, key::KpSlash) + press(t, key::KpStar) + press(t, key::KpMinus) + press(t, key::KpPlus)).c_str());
    TEST_ASSERT_EQUAL_STRING("", press(t, key::NumLock).c_str());
    TEST_ASSERT_EQUAL_STRING("7.\r", (press(t, key::Kp7) + press(t, key::KpPeriod) + press(t, key::KpEnter)).c_str());
    send(t, "\x1b=");
    TEST_ASSERT_EQUAL_STRING("\x1bOo\x1bOj\x1bOm\x1bOk",
                             (press(t, key::KpSlash) + press(t, key::KpStar) + press(t, key::KpMinus) + press(t, key::KpPlus)).c_str());
    TEST_ASSERT_EQUAL_STRING("\x1bOw\x1bOn\x1bOM", (press(t, key::Kp7) + press(t, key::KpPeriod) + press(t, key::KpEnter)).c_str());
    TEST_ASSERT_FALSE(t.held());
    TEST_ASSERT_EQUAL_INT(0, g_out.breaks);
}

// "Hold Screen": Scroll Lock in both layouts, and Ctrl+S and Ctrl+Q only under XON/XOFF.
static void test_hold_screen() {
    Terminal& t = fresh();
    TEST_ASSERT_EQUAL_STRING("", press(t, key::ScrollLock).c_str());
    TEST_ASSERT_TRUE(t.held());
    TEST_ASSERT_EQUAL_HEX8(0x01, t.leds());
    press(t, key::ScrollLock);
    TEST_ASSERT_FALSE(t.held());
    TEST_ASSERT_EQUAL_STRING("\x13", press(t, key::S, {key::LeftCtrl}).c_str());  // RTS/CTS: Ctrl+S is a key
    TEST_ASSERT_FALSE(t.held());
    with([](Settings& s) { s.flow = Flow::XonXoff; });
    TEST_ASSERT_EQUAL_STRING("", press(t, key::S, {key::LeftCtrl}).c_str());
    TEST_ASSERT_TRUE(t.held());
    TEST_ASSERT_EQUAL_STRING("", press(t, key::Q, {key::RightCtrl}).c_str());
    TEST_ASSERT_FALSE(t.held());
    TEST_ASSERT_EQUAL_STRING("s", press(t, key::S).c_str());
}

// "Break": Pause, and Ctrl+Pause's answerback.
static void test_break_key() {
    Terminal& t = with([](Settings& s) { strcpy(s.answerback, "SBC"); });
    TEST_ASSERT_EQUAL_STRING("", press(t, key::Pause).c_str());
    TEST_ASSERT_EQUAL_INT(1, g_out.breaks);
    TEST_ASSERT_EQUAL_STRING("SBC", press(t, key::Pause, {key::LeftCtrl}).c_str());
    TEST_ASSERT_EQUAL_INT(1, g_out.breaks);
    with([](Settings& s) { s.layout = Layout::Dec; strcpy(s.answerback, "SBC"); });
    TEST_ASSERT_EQUAL_STRING("SBC", press(t, key::F5, {key::RightCtrl}).c_str());
    TEST_ASSERT_EQUAL_INT(0, g_out.breaks);
}

// "Keyboard modes": KAM, DECARM and SRM, and the keys that never repeat.
static void test_keyboard_modes() {
    Terminal& t = fresh();
    send(t, "\x1b[2h");  // "Keyboard locked"
    TEST_ASSERT_EQUAL_STRING("", (press(t, key::A) + press(t, key::Enter)).c_str());
    press(t, key::ScrollLock);  // local keys still act
    TEST_ASSERT_TRUE(t.held());
    press(t, key::ScrollLock);
    send(t, "\x1b[2l");
    TEST_ASSERT_EQUAL_STRING("a", press(t, key::A).c_str());
    // Repeats: sent while DECARM is set, but not for Return, Lock or Hold
    t.key({key::A, true, false});
    t.key({key::A, true, true});
    t.key({key::A, true, true});
    t.key({key::A, false, false});
    t.key({key::Enter, true, false});
    t.key({key::Enter, true, true});
    t.key({key::Enter, false, false});
    TEST_ASSERT_EQUAL_STRING("aaa\r", g_out.sent.c_str());
    g_out.sent.clear();
    t.key({key::CapsLock, true, false});
    t.key({key::CapsLock, true, true});
    t.key({key::ScrollLock, true, false});
    t.key({key::ScrollLock, true, true});
    TEST_ASSERT_EQUAL_HEX8(0x05, t.leds());
    press(t, key::CapsLock);
    press(t, key::ScrollLock);
    send(t, "\x1b[?8l");  // "No auto-repeat"
    t.key({key::A, true, false});
    t.key({key::A, true, true});
    t.key({key::A, true, true});
    TEST_ASSERT_EQUAL_STRING("a", g_out.sent.c_str());
    g_out.sent.clear();
    TEST_ASSERT_EQUAL_HEX8(' ', t.screen().cell(0, 0));  // SRM set: no echo
    send(t, "\x1b[12l");  // "Local echo"
    TEST_ASSERT_EQUAL_STRING("a", press(t, key::A).c_str());
    TEST_ASSERT_EQUAL_HEX8('a', t.screen().cell(0, 0));
    press(t, key::Up);  // an echoed sequence is acted on, not shown
    AT(0, 1);
    TEST_ASSERT_EQUAL_HEX8(' ', t.screen().cell(0, 1));
    TEST_ASSERT_EQUAL_STRING("", g_out.log.c_str());
}

// Local echo's power-up value is the setting, and RIS and DECSTR reset the keyboard's modes.
static void test_keyboard_mode_resets() {
    Terminal& t = with([](Settings& s) { s.local_echo = true; });
    press(t, key::B);
    TEST_ASSERT_EQUAL_HEX8('b', t.screen().cell(0, 0));
    send(t, "\x1b[2h\x1b[?1h\x1b=\x1b[?8l\x1b[!p");  // DECSTR: unlocked, normal cursor keys, numeric keypad
    TEST_ASSERT_EQUAL_STRING("\x1b[A5", (press(t, key::Up) + press(t, key::Kp5)).c_str());
    send(t, "\x1b[2h\x1b[?1h\x1b=\x1b[?8l\x1b[12h\x1b" "c");  // RIS: all from power-up
    TEST_ASSERT_EQUAL_STRING("\x1b[A5", (press(t, key::Up) + press(t, key::Kp5)).c_str());
    t.key({key::A, true, false});
    t.key({key::A, true, true});
    TEST_ASSERT_EQUAL_STRING("aa", g_out.sent.c_str());
    TEST_ASSERT_EQUAL_HEX8('a', t.screen().cell(0, 1));  // echo is back from the setting
}

// The built-in profiles' port settings for the bench (rev2-terminal-setup D13): `vdp-bench term check
// --profile` keeps a table of them, and bench/tests/test_term_check.py checks it against this file, so the
// two can't drift. The file is committed, and every native run writes it again.
static void test_export_builtins_for_the_bench() {
    static const char* const kParity[] = {"none", "even", "odd", "mark", "space"};
    static const char* const kFlow[] = {"none", "rtscts", "xonxoff"};
    std::string json = "{\n";
    for (uint8_t i = 0; i < kProfiles; ++i) {
        const Settings s = builtin(i);
        std::string name = profile_name(i);
        for (char& c : name) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
        char line[160];
        snprintf(line, sizeof line, "  \"%s\": {\"baud\": %lu, \"data_bits\": %u, \"parity\": \"%s\", \"stop_bits\": %u, \"flow\": \"%s\"}%s\n",
                 name.c_str(), static_cast<unsigned long>(s.baud), s.data_bits, kParity[static_cast<uint8_t>(s.parity)], s.stop_bits,
                 kFlow[static_cast<uint8_t>(s.flow)], i + 1 < kProfiles ? "," : "");
        json += line;
    }
    json += "}\n";
    const std::string here = __FILE__;
    const std::string bench = here.substr(0, here.rfind("test/test_term_core")) + "../bench/";
    // A copy of these tests outside this repo (the development guide's bundle) has no bench to export to.
    if (!std::ifstream(bench + "pyproject.toml").good()) TEST_IGNORE_MESSAGE("no bench/ beside the firmware");
    const std::string path = bench + "tests/term_profiles.json";
    std::ofstream out(path, std::ios::binary);
    TEST_ASSERT_TRUE_MESSAGE(out.good(), path.c_str());
    out << json;
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_shipped_settings);
    RUN_TEST(test_line_glyphs_join);
    RUN_TEST(test_upper_half_is_inverted);
    RUN_TEST(test_ascii_is_the_font);
    RUN_TEST(test_error_glyph_is_a_reversed_question_mark);
    RUN_TEST(test_dec_graphic_mapping);
    RUN_TEST(test_power_up_state);
    RUN_TEST(test_wrap_at_last_column);
    RUN_TEST(test_no_wrap);
    RUN_TEST(test_cr_cancels_pending_wrap);
    RUN_TEST(test_backspace_at_left_margin);
    RUN_TEST(test_form_feed);
    RUN_TEST(test_tab);
    RUN_TEST(test_scroll_full_screen);
    RUN_TEST(test_wrap_scrolls);
    RUN_TEST(test_dirty_rows_and_reverse);
    RUN_TEST(test_other_bytes_ignored);
    RUN_TEST(test_seven_bit_decoding);
    RUN_TEST(test_utf8_decoding);
    RUN_TEST(test_glyph_set);
    RUN_TEST(test_box_drawing_shapes);
    RUN_TEST(test_other_glyphs);
    RUN_TEST(test_wide_and_combining);
    RUN_TEST(test_wide_at_the_last_column);
    RUN_TEST(test_widths);
    RUN_TEST(test_malformed_utf8);
    RUN_TEST(test_malformed_on_screen);
    RUN_TEST(test_parser_sequences);
    RUN_TEST(test_parser_ignores);
    RUN_TEST(test_parser_can_sub_esc);
    RUN_TEST(test_parser_non_ascii);
    RUN_TEST(test_unsupported_sequences_on_screen);
    RUN_TEST(test_cancelled_sequences_on_screen);
    RUN_TEST(test_newline_mode);
    RUN_TEST(test_cr_implies_lf);
    RUN_TEST(test_answerback);
    RUN_TEST(test_bell);
    RUN_TEST(test_other_c0_ignored);
    RUN_TEST(test_cursor_movement);
    RUN_TEST(test_movement_cancels_pending_wrap);
    RUN_TEST(test_scrolling_margins);
    RUN_TEST(test_invalid_margins);
    RUN_TEST(test_origin_mode);
    RUN_TEST(test_index_reverse_index_next_line);
    RUN_TEST(test_scroll_up_and_down);
    RUN_TEST(test_insert_delete_characters);
    RUN_TEST(test_inserted_cells_not_reverse);
    RUN_TEST(test_insert_delete_lines);
    RUN_TEST(test_insert_mode);
    RUN_TEST(test_erasing);
    RUN_TEST(test_editing_marks_rows);
    RUN_TEST(test_tab_stops);
    RUN_TEST(test_renditions);
    RUN_TEST(test_colour_ignored);
    RUN_TEST(test_character_sets);
    RUN_TEST(test_shifts);
    RUN_TEST(test_save_restore_cursor);
    RUN_TEST(test_save_restore_pending_wrap);
    RUN_TEST(test_restore_with_nothing_saved);
    RUN_TEST(test_screen_modes);
    RUN_TEST(test_unsupported_modes);
    RUN_TEST(test_device_attributes);
    RUN_TEST(test_status_reports);
    RUN_TEST(test_alignment_pattern);
    RUN_TEST(test_soft_reset);
    RUN_TEST(test_screen_size);
    RUN_TEST(test_change_of_size_clears);
    RUN_TEST(test_23_rows);
    RUN_TEST(test_status_line);
    RUN_TEST(test_receive_error);
    RUN_TEST(test_builtin_profiles);
    RUN_TEST(test_profile_record);
    RUN_TEST(test_full_reset);
    RUN_TEST(test_settings_apply_at_reset);
    RUN_TEST(test_scan_scenarios);
    RUN_TEST(test_scan_plain_keys);
    RUN_TEST(test_scan_extended_keys);
    RUN_TEST(test_scan_repeats_and_replies);
    RUN_TEST(test_repeat_gate);
    RUN_TEST(test_character_keys);
    RUN_TEST(test_lock_at_start);
    RUN_TEST(test_apply_settings);
    RUN_TEST(test_setup_screen);
    RUN_TEST(test_setup_changes);
    RUN_TEST(test_setup_leaving);
    RUN_TEST(test_setup_profiles);
    RUN_TEST(test_setup_editor);
    RUN_TEST(test_parse_clock);
    RUN_TEST(test_setup_keys);
    RUN_TEST(test_export_builtins_for_the_bench);
    RUN_TEST(test_control_characters);
    RUN_TEST(test_alt_sends_esc);
    RUN_TEST(test_return_backspace_tab_esc);
    RUN_TEST(test_cursor_editing_function_keys);
    RUN_TEST(test_dec_layout);
    RUN_TEST(test_xterm_layout);
    RUN_TEST(test_hold_screen);
    RUN_TEST(test_break_key);
    RUN_TEST(test_keyboard_modes);
    RUN_TEST(test_keyboard_mode_resets);
    return UNITY_END();
}
