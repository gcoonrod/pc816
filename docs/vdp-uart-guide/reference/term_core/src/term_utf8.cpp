#include "term_utf8.h"

namespace term {

// A byte with no sequence in progress ([Unicode] Table 3-7, p. 126). Returns how many results it wrote.
uint8_t Utf8::start(uint8_t b, uint32_t* out) {
    lo_ = 0x80;
    hi_ = 0xBF;
    if (b < 0x80) {
        out[0] = b;
        return 1;
    }
    if (b >= 0xC2 && b <= 0xDF) {
        need_ = 1;
        cp_ = b & 0x1Fu;
    } else if (b >= 0xE0 && b <= 0xEF) {
        need_ = 2;
        cp_ = b & 0x0Fu;
        if (b == 0xE0) lo_ = 0xA0;  // no overlong forms
        if (b == 0xED) hi_ = 0x9F;  // no surrogates
    } else if (b >= 0xF0 && b <= 0xF4) {
        need_ = 3;
        cp_ = b & 0x07u;
        if (b == 0xF0) lo_ = 0x90;  // no overlong forms
        if (b == 0xF4) hi_ = 0x8F;  // nothing above U+10FFFF
    } else {
        out[0] = kError;  // 0x80-0xC1 and 0xF5-0xFF never start a sequence
        return 1;
    }
    return 0;
}

uint8_t Utf8::feed(uint8_t b, uint32_t out[2]) {
    if (!need_) return start(b, out);
    if (b < lo_ || b > hi_) {
        need_ = 0;
        out[0] = kError;  // the sequence so far is one maximal subpart
        return static_cast<uint8_t>(1 + start(b, out + 1));
    }
    cp_ = cp_ << 6 | (b & 0x3Fu);
    lo_ = 0x80;
    hi_ = 0xBF;
    if (--need_) return 0;
    out[0] = cp_;
    return 1;
}

}  // namespace term
