// Graphics II as a 256x192 bitmap, for the demos (TMS9918A Data Manual §2.4.2 pp. 2-19 to 2-20,
// Figure 2-12; Programmer's Guide Table 6-2 p. 6-3).
//
// The name table holds 0-255 in each third of the screen, so every one of the 768 tiles has its own
// pattern and colour bytes. Tile row tr (0-23), column c, line l is then pattern byte
// (tr % 8) * 32 + c of third tr / 8, line l: address tr * 256 + c * 8 + l. The bitmap is linear in
// tile order, and one tile row is 256 consecutive bytes, column by column.
#pragma once

#include <stdint.h>

#include "vdp_protocol.h"

namespace vdp {
namespace bitmap {

// PG Table 6-2 (R0-R7 = 02 C2 0E FF 03 76 03 0F) with R1 and R7 changed: patterns at 0x0000 and
// colours at 0x2000 (R4 = 03, R3 = FF: in Graphics II only their MSBs count and the other bits must
// be 1s, DM p. 2-20), names at 0x3800 (R2 = 0E), sprite attributes at 0x3B00 (R5 = 76), sprite
// patterns at 0x1800 (R6 = 03). R7 = 01: a black backdrop. R1 is written last, by the demo.
constexpr uint8_t kRegs[proto::kNumRegs] = {proto::kR0_M3, proto::kR1_16K, 0x0E, 0xFF, 0x03, 0x76, 0x03, 0x01};
constexpr uint16_t kPatterns = 0x0000;
constexpr uint16_t kColours = 0x2000;
constexpr uint16_t kNames = 0x3800;
constexpr uint16_t kSpriteAttr = 0x3B00;
constexpr uint16_t kTableBytes = 0x1800;  // 768 tiles x 8 lines

// R1 with the display on or blanked (DM §2.2.2 p. 2-5), IE on in both, so ~INT marks each frame end
// (DM §2.1.6 p. 2-5).
constexpr uint8_t kR1On = proto::kR1_16K | proto::kR1_Enable | proto::kR1_IE;
constexpr uint8_t kR1Blank = proto::kR1_16K | proto::kR1_IE;

constexpr uint8_t kSpriteEnd = 0xD0;  // Y = 208 ends sprite processing (DM p. 2-27)

constexpr uint16_t tile_offset(uint8_t tile_row, uint8_t col) {
    return static_cast<uint16_t>(tile_row * 256u + col * 8u);
}
constexpr uint16_t pattern_addr(uint8_t tile_row, uint8_t col) { return kPatterns + tile_offset(tile_row, col); }
constexpr uint16_t colour_addr(uint8_t tile_row, uint8_t col) { return kColours + tile_offset(tile_row, col); }

// The byte holding pixel (x, y), and that pixel's bit in it (bit 7 is the leftmost, DM p. 2-18).
constexpr uint16_t pixel_offset(uint8_t x, uint8_t y) {
    return static_cast<uint16_t>(tile_offset(y >> 3, x >> 3) + (y & 7));
}
constexpr uint8_t pixel_bit(uint8_t x) { return static_cast<uint8_t>(0x80u >> (x & 7)); }

// A colour-table byte: colour for 1s in the high nibble, for 0s in the low nibble (DM p. 2-20).
constexpr uint8_t colour(uint8_t fg, uint8_t bg) { return static_cast<uint8_t>((fg << 4) | (bg & 0x0F)); }

}  // namespace bitmap
}  // namespace vdp
