// A strict UTF-8 decoder (terminal-emulation "Decoding received bytes" and "Malformed UTF-8", design D9).
// Well-formed sequences are those of [Unicode] Table 3-7 (p. 126), so overlong forms, surrogates and
// values above U+10FFFF are malformed. Each maximal subpart of a malformed sequence gives one error
// ([Unicode] D93b, "U+FFFD Substitution of Maximal Subparts", p. 128): a byte that can't start a sequence
// gives one, and so does a sequence cut short, and decoding starts again at the byte that cut it.
#pragma once

#include <stdint.h>

namespace term {

class Utf8 {
public:
    static constexpr uint32_t kError = 0xFFFFFFFFul;

    // Feeds one byte. Writes 0, 1 or 2 results to out, each a code point or kError, and returns how many.
    uint8_t feed(uint8_t b, uint32_t out[2]);
    void reset() { need_ = 0; }

private:
    uint8_t start(uint8_t b, uint32_t* out);
    uint32_t cp_ = 0;
    uint8_t need_ = 0, lo_ = 0x80, hi_ = 0xBF;
};

}  // namespace term
