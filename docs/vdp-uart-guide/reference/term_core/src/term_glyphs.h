// The terminal's 256 text-mode patterns (rev2-terminal "Text mode with the terminal's glyphs", design D2):
//   0x00-0x1F  DEC Special Graphics, the glyphs for 0x5F-0x7E ([RM] Table 2-4, [PG] p. 6), in order
//   0x20-0x7E  ASCII, from vdp_core's kFont6x8
//   0x7F       the error glyph: a reversed question mark, as DEC shows for SUB ([RM] Table 4-1)
//   0x80-0xFF  the same 128 glyphs inverted, for reverse video and the cursor
// A cell's name-table byte is its glyph, plus 0x80 when it shows in reverse. Text mode shows a pattern
// byte's top 6 bits ([DM] §2.4.4 pp. 2-23-2-24), so inverting is XOR 0xFC.
#pragma once

#include <stdint.h>

namespace term {
namespace glyphs {

constexpr uint8_t kRows = 8;                // pattern bytes per glyph
constexpr uint16_t kTableBytes = 256 * kRows;
constexpr uint8_t kReverse = 0x80;          // added to a glyph to show it in reverse
constexpr uint8_t kInvert = 0xFC;           // the six bits text mode shows
constexpr uint8_t kError = 0x7F;            // the error glyph
constexpr uint8_t kBlank = 0x20;

// Box lines run along this row and column, as the font's "-" and "|" do, so that neighbours join.
constexpr uint8_t kLineRow = 3;
constexpr uint8_t kLineColumnBit = 0x20;    // pixel column 2 of 0-5 (bit 7 is the leftmost)

// The glyph for a character in DEC Special Graphics: 0x5F-0x7E have their own; the rest are ASCII's.
constexpr uint8_t dec_graphic(uint8_t c) { return c >= 0x5F && c <= 0x7E ? static_cast<uint8_t>(c - 0x5F) : c; }

// Byte `i` (0-2047) of the pattern table.
uint8_t pattern_byte(uint16_t i);

}  // namespace glyphs
}  // namespace term
