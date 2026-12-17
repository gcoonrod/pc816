// The CPU–VDP protocol: byte sequences, register bits and the two mode setups the bring-up uses.
//
// Sources (docs/datasheets/ti/, MANIFEST.md):
//   [DM] TMS9918A/28A/29A Data Manual, Nov 1982
//   [PG] Video Display Processors Programmer's Guide, SPPU004 (1984; written for the TMS9118/28/29)
// TI numbers bits MSB-first (bit 0 = MSB); the constants below are ordinary C masks.
#pragma once

#include <stdint.h>

namespace vdp {
namespace proto {

// One transfer on the CPU port: the byte and the MODE level it goes with.
struct Xfer {
    uint8_t byte;
    bool mode;  // true = MODE high (register/address/status), false = MODE low (VRAM data)
};

// Register write ([DM] Table 2-1 p. 2-3; [PG] Table 4-1 p. 4-1): the data, then 1 0 0 0 0 RS0 RS1 RS2.
constexpr Xfer reg_data(uint8_t value) { return {value, true}; }
constexpr Xfer reg_select(uint8_t reg) { return {static_cast<uint8_t>(0x80u | (reg & 0x07u)), true}; }

// VRAM address setup ([DM] Table 2-1; [PG] Tables 4-3, 4-4 p. 4-2): A6–A13 (the low byte), then
// 0 1 A0–A5 to write or 0 0 A0–A5 to read. Addresses are 14 bits.
constexpr uint16_t kVramSize = 0x4000;
__attribute__((always_inline)) constexpr Xfer addr_low(uint16_t addr) { return {static_cast<uint8_t>(addr & 0xFFu), true}; }
__attribute__((always_inline)) constexpr Xfer addr_high_write(uint16_t addr) {
    return {static_cast<uint8_t>(0x40u | ((addr >> 8) & 0x3Fu)), true};
}
constexpr Xfer addr_high_read(uint16_t addr) { return {static_cast<uint8_t>((addr >> 8) & 0x3Fu), true}; }

// VRAM data is MODE low; the status register is read with MODE high ([DM] Table 2-1).
constexpr bool kModeData = false;
constexpr bool kModeControl = true;

// Status register ([DM] Figure 2-3 p. 2-6, §2.3 p. 2-11). F is set at the end of the active display
// and cleared by reading the status register.
constexpr uint8_t kStatusF = 0x80;
constexpr uint8_t kStatus5S = 0x40;
constexpr uint8_t kStatusC = 0x20;
constexpr uint8_t kStatusFifthMask = 0x1F;

// Register 0 and 1 bits ([DM] §2.2.1–2.2.2 pp. 2-5–2-6; [PG] pp. 5-1–5-2).
constexpr uint8_t kR0_M3 = 0x02;
constexpr uint8_t kR0_ExtVideo = 0x01;
constexpr uint8_t kR1_16K = 0x80;    // "Don't Care" on the TMS9118, which assumes 16K ([PG] p. 5-2)
constexpr uint8_t kR1_Enable = 0x40;  // BLANK bit: 1 = active display, 0 = backdrop colour only
constexpr uint8_t kR1_IE = 0x20;
constexpr uint8_t kR1_M1 = 0x10;
constexpr uint8_t kR1_M2 = 0x08;
constexpr uint8_t kR1_Size = 0x02;
constexpr uint8_t kR1_Mag = 0x01;

constexpr uint8_t kNumRegs = 8;

// Stage 1: Graphics I per [PG] Table 6-1 p. 6-2 (00 C0 05 80 01 20 00 01), but with the display
// blanked, R1 = 16K only, so the whole screen is the backdrop colour in R7 and nothing is read
// from VRAM ([DM] §2.2.2 p. 2-5: blanking "causes the display to show border color only").
constexpr uint8_t kStage1Regs[kNumRegs] = {0x00, kR1_16K, 0x05, 0x80, 0x01, 0x20, 0x00, 0x01};

// Stage 3: text mode per [PG] Table 6-4 p. 6-5 (00 D0 02 xx 00 20 00 F5): patterns at 0x0000,
// names at 0x0800, white text (F) on light blue (5). R3 is unused in text mode and set to 0.
constexpr uint8_t kTextRegs[kNumRegs] = {0x00, kR1_16K | kR1_Enable | kR1_M1, 0x02, 0x00, 0x00, 0x20, 0x00, 0xF5};
constexpr uint16_t kTextPatternBase = 0x0000;  // R4 × 0x800
constexpr uint16_t kTextNameBase = 0x0800;     // R2 × 0x400
constexpr uint8_t kTextCols = 40;
constexpr uint8_t kTextRows = 24;

// R7 = text colour 1 (high nibble) and text colour 0 / backdrop (low nibble) ([DM] §2.2.8 p. 2-7).
constexpr uint8_t r7(uint8_t fg, uint8_t bg) { return static_cast<uint8_t>(((fg & 0x0Fu) << 4) | (bg & 0x0Fu)); }

// Colour names ([DM] Table 2-3 p. 2-17).
constexpr const char* kColourNames[16] = {
    "transparent", "black",        "medium green", "light green", "dark blue",  "light blue",
    "dark red",    "cyan",         "medium red",   "light red",   "dark yellow", "light yellow",
    "dark green",  "magenta",      "gray",         "white",
};

}  // namespace proto
}  // namespace vdp
