#include "term_scan.h"

#include <vdp_pgm.h>

namespace term {

namespace {

// Key numbers by set 2 code, for the codes without E0: Figure 12 ([KBD] p. 31), with 84, Print Screen
// with Alt held (Figure 15, p. 33). Generated from the figure's table and checked against it.
const uint8_t kPlain[] VDP_PROGMEM = {
      0, 120,   0, 116, 114, 112, 113, 123,   0, 121, 119, 117,  // 00
    115,  16,   1,   0,   0,  60,  44,   0,  58,  17,   2,   0,  // 0C
      0,   0,  46,  32,  31,  18,   3,   0,   0,  48,  47,  33,  // 18
     19,   5,   4,   0,   0,  61,  49,  34,  21,  20,   6,   0,  // 24
      0,  51,  50,  36,  35,  22,   7,   0,   0,   0,  52,  37,  // 30
     23,   8,   9,   0,   0,  53,  38,  24,  25,  11,  10,   0,  // 3C
      0,  54,  55,  39,  40,  26,  12,   0,   0,   0,  41,   0,  // 48
     27,  13,   0,   0,  30,  57,  43,  28,   0,  29,   0,   0,  // 54
      0,  45,   0,   0,   0,   0,  15,   0,   0,  93,   0,  92,  // 60
     91,   0,   0,   0,  99, 104,  98,  97, 102,  96, 110,  90,  // 6C
    122, 106, 103, 105, 100, 101, 125,   0,   0,   0,   0, 118,  // 78
    124,  // 84
};

// The E0 codes (Figures 12-16). E0 12 and E0 59 aren't here: they're the shift codes the keyboard wraps
// around the navigation keys, keypad / and Print Screen (Figure 13's note), and don't mean Shift moved.
const uint8_t kExtended[][2] VDP_PROGMEM = {
    {0x11, key::RightAlt}, {0x14, key::RightCtrl}, {0x4A, key::KpSlash}, {0x5A, key::KpEnter},
    {0x69, key::End},      {0x6B, key::Left},      {0x6C, key::Home},    {0x70, key::Insert},
    {0x71, key::Delete},   {0x72, key::Down},      {0x74, key::Right},   {0x75, key::Up},
    {0x7A, key::PageDown}, {0x7C, key::PrintScreen}, {0x7D, key::PageUp}, {0x7E, key::Pause},  // 7E: Ctrl+Pause
};

uint8_t extended(uint8_t code) {
    for (const auto& e : kExtended)
        if (vdp_pgm_byte(&e[0]) == code) return vdp_pgm_byte(&e[1]);
    return key::None;
}

}  // namespace

void ScanDecoder::reset() {
    e0_ = f0_ = false;
    skip_ = 0;
    for (uint8_t& d : down_) d = 0;
}

Scan ScanDecoder::feed(uint8_t byte, KeyEvent& ev) {
    if (skip_) {  // the rest of Pause's E1 14 77 E1 F0 14 F0 77 (Figure 16)
        --skip_;
        return Scan::None;
    }
    switch (byte) {  // replies and errors ([KBD] p. 26, Figure 6): no key's code holds these bytes
        case 0xAA: reset(); return Scan::BatPassed;
        case 0xFC: reset(); return Scan::BatFailed;
        case 0xFA: return Scan::Ack;
        case 0xFE: return Scan::Resend;
        case 0xEE: return Scan::None;  // the echo reply
        case 0x00:
        case 0xFF:
            e0_ = f0_ = false;
            return Scan::Overrun;
        case 0xE0: e0_ = true; return Scan::None;
        case 0xF0: f0_ = true; return Scan::None;
        case 0xE1:  // Pause sends all of its codes on the make, and nothing on the break
            e0_ = f0_ = false;
            skip_ = 7;
            ev = {key::Pause, true, false};
            return Scan::Key;
        default: break;
    }
    const uint8_t k = e0_ ? extended(byte) : byte < sizeof kPlain ? vdp_pgm_byte(&kPlain[byte]) : key::None;
    const bool down = !f0_;
    e0_ = f0_ = false;
    if (k == key::None) return Scan::None;
    uint8_t& bits = down_[k / 8];
    const uint8_t bit = static_cast<uint8_t>(1u << (k % 8));
    ev = {k, down, down && (bits & bit)};
    if (down) bits = static_cast<uint8_t>(bits | bit);
    else bits = static_cast<uint8_t>(bits & ~bit);
    return Scan::Key;
}

bool RepeatGate::pass(const KeyEvent& ev, uint32_t now_us) {
    if (!ev.down) return true;
    if (!ev.repeat) {
        last_ = ev.key;
        pressed_at_ = now_us;
        return true;
    }
    return ev.key == last_ && now_us - pressed_at_ >= kDelay_us;
}

}  // namespace term
