#include "term_profiles.h"

#include <string.h>

#include <vdp_crc.h>
#include <vdp_pgm.h>

namespace term {

namespace {

const uint32_t kRates[kRateCount] VDP_PROGMEM = {300, 1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200};
constexpr uint8_t kMagic0 = 'T', kMagic1 = 'S';
constexpr uint8_t kPacked = kProfileBytes - 2;  // a profile's bytes before its CRC

void put_crc(uint8_t* at, const uint8_t* data, uint8_t n) {
    const uint16_t c = vdp::crc::compute(data, n);
    at[0] = static_cast<uint8_t>(c >> 8);
    at[1] = static_cast<uint8_t>(c);
}

bool crc_ok(const uint8_t* data, uint8_t n) {
    const uint16_t c = vdp::crc::compute(data, n);
    return data[n] == static_cast<uint8_t>(c >> 8) && data[n + 1] == static_cast<uint8_t>(c);
}

// A profile's 30 bytes:
//   0  the rate's index in kRates
//   1  bit 0 eight data bits, bit 1 two stop bits, bits 2-4 the parity
//   2  bits 0-1 flow, bit 2 7-bit decoding, bit 3 the xterm layout, bits 4-5 the status line
//   3  bit 0 LNM, 1 CR implies LF, 2 autowrap, 3 Backspace sends BS, 4 Lock at start, 5 local echo
//   4  the text colour in the high nibble, the backdrop in the low
//   5-24  the answerback, padded with zeros; 25-29 zero
void pack(const Settings& s, uint8_t* out) {
    memset(out, 0, kPacked);
    out[0] = rate_index(s.baud);
    out[1] = static_cast<uint8_t>((s.data_bits == 8 ? 1 : 0) | (s.stop_bits == 2 ? 2 : 0) | static_cast<uint8_t>(s.parity) << 2);
    out[2] = static_cast<uint8_t>(static_cast<uint8_t>(s.flow) | (s.decoding == Decoding::SevenBit ? 4 : 0) |
                                  (s.layout == Layout::Xterm ? 8 : 0) | static_cast<uint8_t>(s.status_line) << 4);
    out[3] = static_cast<uint8_t>(s.lnm | s.cr_implies_lf << 1 | s.autowrap << 2 | s.backspace_sends_bs << 3 |
                                  s.lock_at_start << 4 | s.local_echo << 5);
    out[4] = static_cast<uint8_t>(s.text_colour << 4 | (s.backdrop_colour & 15));
    for (uint8_t i = 0; i < kAnswerbackMax && s.answerback[i]; ++i) out[5 + i] = static_cast<uint8_t>(s.answerback[i]);
}

// False, changing nothing, if a field is out of range: a record can pass its CRC and still not be one
// this firmware wrote.
bool unpack(const uint8_t* in, Settings& s) {
    const uint8_t parity = in[1] >> 2 & 7, flow = in[2] & 3, status = in[2] >> 4 & 3;
    const uint8_t text = in[4] >> 4, back = in[4] & 15;
    if (in[0] >= kRateCount || parity > 4 || flow > 2 || status > 2 || !text || !back || text == back) return false;
    for (uint8_t i = 0; i < kAnswerbackMax; ++i)
        if (in[5 + i] && (in[5 + i] < 0x20 || in[5 + i] > 0x7E)) return false;
    Settings v{};
    v.baud = rate_at(in[0]);
    v.data_bits = in[1] & 1 ? 8 : 7;
    v.stop_bits = in[1] & 2 ? 2 : 1;
    v.parity = static_cast<Parity>(parity);
    v.flow = static_cast<Flow>(flow);
    v.decoding = in[2] & 4 ? Decoding::SevenBit : Decoding::Utf8;
    v.layout = in[2] & 8 ? Layout::Xterm : Layout::Dec;
    v.status_line = static_cast<StatusLine>(status);
    v.lnm = in[3] & 1;
    v.cr_implies_lf = in[3] & 2;
    v.autowrap = in[3] & 4;
    v.backspace_sends_bs = in[3] & 8;
    v.lock_at_start = in[3] & 16;
    v.local_echo = in[3] & 32;
    v.text_colour = text;
    v.backdrop_colour = back;
    memcpy(v.answerback, in + 5, kAnswerbackMax);
    v.answerback[kAnswerbackMax] = 0;
    s = v;
    return true;
}

}  // namespace

uint32_t rate_at(uint8_t i) {
    uint32_t r;
    vdp_pgm_copy(&r, &kRates[i < kRateCount ? i : kRateCount - 1], sizeof r);
    return r;
}

uint8_t rate_index(uint32_t baud) {
    for (uint8_t i = 0; i < kRateCount; ++i)
        if (rate_at(i) == baud) return i;
    return kRateCount - 1;
}

const char* profile_name(uint8_t id) {
    static const char* const kNames[kProfiles] = {"MAC", "SBC", "A2"};
    return kNames[id < kProfiles ? id : 0];
}

// terminal-setup "Built-in profiles". MAC is what rev2-terminal shipped, with the status line added. SBC
// suits the owner's 6502 SBCs: WDC 6551s at up to 19200 with no flow control. A2 suits an Apple II's
// Super Serial Card in an emulator: lines end with CR alone, it expects capitals, and it is light green
// on black like an Apple II's green monitor, 0.67 apart in luminance against white on dark blue's 0.60
// ([DM] Table 2-3; rev2-terminal "Colours, reverse screen and bell").
Settings builtin(uint8_t id) {
    Settings s = kMacLinux;
    s.status_line = StatusLine::Bottom;
    if (id == kSbc || id == kA2) {
        s.baud = id == kSbc ? 19200 : 9600;
        s.flow = Flow::None;
        s.decoding = Decoding::SevenBit;
        s.layout = Layout::Dec;
        s.backspace_sends_bs = true;
        s.cr_implies_lf = s.lock_at_start = id == kA2;
    }
    if (id == kA2) {
        s.text_colour = 3;      // light green
        s.backdrop_colour = 1;  // black
    }
    return s;
}

void Profiles::use_builtins() {
    for (uint8_t i = 0; i < kProfiles; ++i) set[i] = builtin(i);
    active = power_up = kMac;
    unsaved = false;
}

void store(const Profiles& p, uint8_t out[kRecordBytes]) {
    out[0] = kMagic0;
    out[1] = kMagic1;
    out[2] = kLayoutVersion;
    out[3] = p.power_up;
    put_crc(out + 4, out, 4);
    for (uint8_t i = 0; i < kProfiles; ++i) {
        uint8_t* at = out + kHeaderBytes + i * kProfileBytes;
        pack(p.set[i], at);
        put_crc(at + kPacked, at, kPacked);
    }
}

Loaded load(Profiles& p, const uint8_t in[kRecordBytes]) {
    Loaded r{false, false, 0};
    p.use_builtins();
    if (in[0] != kMagic0 || in[1] != kMagic1 || !crc_ok(in, 4)) {
        r.blank = true;
        r.fell_back = 7;
        return r;
    }
    if (in[2] != kLayoutVersion || in[3] >= kProfiles) {
        r.other_layout = true;
        r.fell_back = 7;
        return r;
    }
    p.active = p.power_up = in[3];
    for (uint8_t i = 0; i < kProfiles; ++i) {
        const uint8_t* at = in + kHeaderBytes + i * kProfileBytes;
        if (!crc_ok(at, kPacked) || !unpack(at, p.set[i])) r.fell_back = static_cast<uint8_t>(r.fell_back | 1u << i);
    }
    return r;
}

}  // namespace term
