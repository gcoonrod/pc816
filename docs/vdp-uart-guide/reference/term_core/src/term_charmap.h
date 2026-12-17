// The glyph for a character above U+009F in UTF-8 decoding (terminal-emulation "Characters shown on the
// glyph set", design D9): DEC Special Graphics where there's an equivalent, the nearest ASCII for a few
// punctuation marks, and otherwise the error glyph.
#pragma once

#include <stdint.h>

namespace term {

uint8_t glyph_for(uint32_t cp);

}  // namespace term
