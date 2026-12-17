// The status line's 40 bytes (terminal-emulation "The status line", "The status line's columns";
// rev2-terminal-setup design D11). The board decides where it goes on the VDP and when to copy it.
#pragma once

#include <stdint.h>

#include "term_clock.h"
#include "term_screen.h"
#include "term_settings.h"

namespace term {

struct Indicators {
    bool hold;         // Hold Screen is set
    bool xoff;         // the host has stopped the terminal sending
    bool no_keyboard;  // KBD?
};

// Fills `out` with the status line's name-table bytes, every one in reverse: the profile's short name
// `name` (up to 3 characters), the port settings, the indicators that are on, and the time as HH:MM, or
// "--:--" when `now` is null.
void status_line(uint8_t out[kCols], const Settings& s, const char* name, const Indicators& on, const DateTime* now);

}  // namespace term
