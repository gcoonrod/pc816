#include "term_clock.h"

namespace term {

uint8_t days_in(uint16_t year, uint8_t month) {
    if (month == 2) return year % 4 ? 28 : 29;
    return month == 4 || month == 6 || month == 9 || month == 11 ? 30 : 31;
}

bool parse_clock(const char* s, DateTime& t) {
    const auto num = [&s](uint8_t digits, uint16_t& v) {
        v = 0;
        while (digits--) {
            if (*s < '0' || *s > '9') return false;
            v = static_cast<uint16_t>(v * 10 + (*s++ - '0'));
        }
        return true;
    };
    uint16_t y, mo, d, h, mi;
    if (!num(4, y) || *s++ != '-' || !num(2, mo) || *s++ != '-' || !num(2, d) || *s++ != ' ') return false;
    if (!num(2, h) || *s++ != ':' || !num(2, mi) || *s) return false;
    if (y < 2000 || y > 2099 || !mo || mo > 12 || !d || d > days_in(y, static_cast<uint8_t>(mo)) || h > 23 || mi > 59)
        return false;
    t = {y, static_cast<uint8_t>(mo), static_cast<uint8_t>(d), static_cast<uint8_t>(h), static_cast<uint8_t>(mi), 0};
    return true;
}

void format_clock(const DateTime& t, char out[kClockText + 1]) {
    const auto two = [](char* at, uint8_t v) {
        at[0] = static_cast<char>('0' + v / 10 % 10);
        at[1] = static_cast<char>('0' + v % 10);
    };
    two(out, static_cast<uint8_t>(t.year / 100));
    two(out + 2, static_cast<uint8_t>(t.year % 100));
    out[4] = '-';
    two(out + 5, t.month);
    out[7] = '-';
    two(out + 8, t.day);
    out[10] = ' ';
    two(out + 11, t.hour);
    out[13] = ':';
    two(out + 14, t.minute);
    out[16] = 0;
}

}  // namespace term
