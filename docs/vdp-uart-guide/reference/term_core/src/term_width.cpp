#include "term_width.h"

#include <vdp_pgm.h>

namespace term {

namespace {

bool in(const Range* table, uint16_t count, uint16_t v) {
    uint16_t lo = 0, hi = count;
    while (lo < hi) {
        const uint16_t mid = static_cast<uint16_t>((lo + hi) / 2);
        if (v < vdp_pgm_word(&table[mid].first)) hi = mid;
        else if (v > vdp_pgm_word(&table[mid].last)) lo = static_cast<uint16_t>(mid + 1);
        else return true;
    }
    return false;
}

}  // namespace

uint8_t width(uint32_t cp) {
    using namespace width_data;
    if (cp < 0x10000) {
        const uint16_t v = static_cast<uint16_t>(cp);
        return in(kZero0, kZero0Count, v) ? 0 : in(kWide0, kWide0Count, v) ? 2 : 1;
    }
    if (cp < 0x20000) {
        const uint16_t v = static_cast<uint16_t>(cp - 0x10000);
        return in(kZero1, kZero1Count, v) ? 0 : in(kWide1, kWide1Count, v) ? 2 : 1;
    }
    // Planes 2 and 3 are CJK ideographs; plane 14 holds the tag characters and variation selectors.
    // scripts/make_widths.py checks these rules against the data.
    if ((cp >= 0x20000 && cp <= 0x2FFFD) || (cp >= 0x30000 && cp <= 0x3FFFD)) return 2;
    if (cp == 0xE0001 || (cp >= 0xE0020 && cp <= 0xE007F) || (cp >= 0xE0100 && cp <= 0xE01EF)) return 0;
    return 1;
}

}  // namespace term
