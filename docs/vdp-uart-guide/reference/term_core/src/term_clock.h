// The date and time as the terminal shows and sets them (terminal-setup "Setting the clock"). The board
// reads and writes the MCP7940N; this is the board-free part.
#pragma once

#include <stdint.h>

namespace term {

struct DateTime {
    uint16_t year;  // 2000-2099, as rev2_core's rtc_chip::Time keeps it
    uint8_t month, day, hour, minute, second;
};

uint8_t days_in(uint16_t year, uint8_t month);  // for 2000-2099, which has no century exception

// "YYYY-MM-DD HH:MM", exactly, naming a date and time that exist: rev2_test's `rtc set` rules
// (rtc_chip::parse) without the seconds, which are set to 0. False changes nothing.
constexpr uint8_t kClockText = 16;
bool parse_clock(const char* text, DateTime& t);
void format_clock(const DateTime& t, char out[kClockText + 1]);

}  // namespace term
