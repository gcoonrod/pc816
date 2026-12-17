// _delay_us for the host tests: the model's clock moves on by that much.
#pragma once

#include <rev2_hw.h>

inline void _delay_us(double us) { rev2::hw::wait_us(static_cast<uint16_t>(us + 0.999)); }
