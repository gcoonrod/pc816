#include "term_status.h"

#include <string.h>

#include "term_glyphs.h"

namespace term {

namespace {

// Columns from 0; the spec counts from 1. The port settings end by column 19 at the widest
// ("MAC 115200 8N1 RTS" from column 1), so the indicators and the time never overlap them.
constexpr uint8_t kLeftEnd = 19, kHold = 20, kXoff = 25, kKbd = 30, kTime = 35;

struct Line {
    uint8_t* out;
    uint8_t at;
    void put(char c) {
        if (at < kLeftEnd) out[at++] = static_cast<uint8_t>(c);
    }
    void put(const char* s) {
        while (*s) put(*s++);
    }
    void number(uint32_t v) {
        char digits[10];
        uint8_t n = 0;
        do digits[n++] = static_cast<char>('0' + v % 10);
        while ((v /= 10) && n < sizeof digits);
        while (n) put(digits[--n]);
    }
};

void place(uint8_t* out, uint8_t at, const char* text) { memcpy(out + at, text, strlen(text)); }

void two_digits(uint8_t v, char* to) {
    to[0] = static_cast<char>('0' + v / 10 % 10);
    to[1] = static_cast<char>('0' + v % 10);
}

}  // namespace

void status_line(uint8_t out[kCols], const Settings& s, const char* name, const Indicators& on, const DateTime* now) {
    memset(out, glyphs::kBlank, kCols);
    Line line{out, 1};
    for (uint8_t i = 0; i < 3 && name[i]; ++i) line.put(name[i]);
    line.put(' ');
    line.number(s.baud);
    line.put(' ');
    line.put(static_cast<char>('0' + s.data_bits));
    static const char kParity[] = {'N', 'E', 'O', 'M', 'S'};
    line.put(kParity[static_cast<uint8_t>(s.parity) % sizeof kParity]);
    line.put(static_cast<char>('0' + s.stop_bits));
    if (s.flow == Flow::RtsCts) line.put(" RTS");
    else if (s.flow == Flow::XonXoff) line.put(" XON");

    if (on.hold) place(out, kHold, "HOLD");
    if (on.xoff) place(out, kXoff, "XOFF");
    if (on.no_keyboard) place(out, kKbd, "KBD?");

    char time[6] = "--:--";
    if (now) {
        two_digits(now->hour, time);
        two_digits(now->minute, time + 3);
    }
    place(out, kTime, time);

    for (uint8_t c = 0; c < kCols; ++c) out[c] = static_cast<uint8_t>(out[c] | glyphs::kReverse);
}

}  // namespace term
