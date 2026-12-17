#include "term_charmap.h"

#include <vdp_pgm.h>

#include "term_glyphs.h"

namespace term {

namespace {

using glyphs::dec_graphic;

// U+2500-U+257F, by shape, as DEC Special Graphics' final characters ([RM] Table 2-4): light, heavy,
// double, dashed and rounded forms all take the light glyph of the same shape. '?' is the error glyph:
// the diagonals and the half-lines have no DEC glyph.
const char kBox[128 + 1] VDP_PROGMEM =
    "qqxxqqxxqqxxllll"   // 2500: ─━│┃┄┅┆┇┈┉┊┋┌┍┎┏
    "kkkkmmmmjjjjtttt"   // 2510: ┐┑┒┓└┕┖┗┘┙┚┛├┝┞┟
    "ttttuuuuuuuuwwww"   // 2520: ┠┡┢┣┤┥┦┧┨┩┪┫┬┭┮┯
    "wwwwvvvvvvvvnnnn"   // 2530: ┰┱┲┳┴┵┶┷┸┹┺┻┼┽┾┿
    "nnnnnnnnnnnnqqxx"   // 2540: ╀╁╂╃╄╅╆╇╈╉╊╋╌╍╎╏
    "qxlllkkkmmmjjjtt"   // 2550: ═║╒╓╔╕╖╗╘╙╚╛╜╝╞╟
    "tuuuwwwvvvnnnlkj"   // 2560: ╠╡╢╣╤╥╦╧╨╩╪╫╬╭╮╯
    "m???????????????";  // 2570: ╰╱╲╳╴╵╶╷╸╹╺╻╼╽╾╿

struct Entry {
    uint16_t cp;
    uint8_t glyph;
};

// Everything else with a glyph, sorted by code point.
const Entry kOthers[] VDP_PROGMEM = {
    {0x00A0, ' '},                 // no-break space
    {0x00A3, dec_graphic('}')},    // £
    {0x00B0, dec_graphic('f')},    // °
    {0x00B1, dec_graphic('g')},    // ±
    {0x00B7, dec_graphic('~')},    // ·
    {0x03C0, dec_graphic('{')},    // π
    {0x2010, '-'}, {0x2011, '-'}, {0x2012, '-'}, {0x2013, '-'}, {0x2014, '-'}, {0x2015, '-'},  // hyphens and dashes
    {0x2018, '\''}, {0x2019, '\''}, {0x201A, '\''},  // single quotation marks
    {0x201C, '"'}, {0x201D, '"'}, {0x201E, '"'},     // double quotation marks
    {0x2026, '.'},                 // …
    {0x2212, '-'},                 // minus sign
    {0x2260, dec_graphic('|')},    // ≠
    {0x2264, dec_graphic('y')},    // ≤
    {0x2265, dec_graphic('z')},    // ≥
    {0x23BA, dec_graphic('o')},    // ⎺ scan line 1: ncurses' ACS_S1 in UTF-8
    {0x23BB, dec_graphic('p')},    // ⎻ scan line 3
    {0x23BC, dec_graphic('r')},    // ⎼ scan line 7
    {0x23BD, dec_graphic('s')},    // ⎽ scan line 9
    {0x2409, dec_graphic('b')},    // ␉
    {0x240A, dec_graphic('e')},    // ␊
    {0x240B, dec_graphic('i')},    // ␋
    {0x240C, dec_graphic('c')},    // ␌
    {0x240D, dec_graphic('d')},    // ␍
    {0x2424, dec_graphic('h')},    // ␤
    {0x2592, dec_graphic('a')},    // ▒
    {0x25C6, dec_graphic('`')},    // ◆
};
constexpr uint8_t kOtherCount = sizeof kOthers / sizeof kOthers[0];

}  // namespace

uint8_t glyph_for(uint32_t cp) {
    if (cp >= 0x2500 && cp <= 0x257F) {
        const char c = static_cast<char>(vdp_pgm_byte(&kBox[cp - 0x2500]));
        return c == '?' ? glyphs::kError : dec_graphic(static_cast<uint8_t>(c));
    }
    if (cp > 0xFFFF) return glyphs::kError;
    uint8_t lo = 0, hi = kOtherCount;
    while (lo < hi) {
        const uint8_t mid = static_cast<uint8_t>((lo + hi) / 2);
        const uint16_t at = vdp_pgm_word(&kOthers[mid].cp);
        if (cp < at) hi = mid;
        else if (cp > at) lo = static_cast<uint8_t>(mid + 1);
        else return vdp_pgm_byte(&kOthers[mid].glyph);
    }
    return glyphs::kError;
}

}  // namespace term
