// What the shared VDP driver uses from the Arduino core, for the host tests: the model's clock.
#pragma once

// lib/term_core must not depend on the Arduino core (firmware-build "Hardware-independent logic is testable
// on the host"). Its library.json defines this flag, so including this file from there fails the build.
#ifdef TERM_CORE_NO_HARDWARE
#error "lib/term_core includes Arduino.h: the terminal's core must build without Arduino or AVR headers"
#endif

#include <rev2_hw.h>

inline uint32_t micros() { return rev2::hw::now_us(); }
