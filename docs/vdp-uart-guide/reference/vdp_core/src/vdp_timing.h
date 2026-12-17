// CPU–VDP timing, from the TI data manuals cached in docs/datasheets/ti/ (MANIFEST.md lists them).
//
// TMS9118: TMS9118/9128/9129 Data Manual §4.4 — write cycle p. 4-3, read cycle p. 4-9, memory
// access cycle times p. 4-4. TMS9918A: TMS9918A/28A/29A Data Manual (Nov 1982) — reset p. 2-5
// (§2.1.7), memory access delays Table 2-2 p. 2-4.
#pragma once

#include <stdint.h>

namespace vdp {
namespace timing {

// Write cycle (TMS9118 manual p. 4-3).
constexpr uint32_t kTsuAWL_ns = 30;   // MODE setup before ~CSW low
constexpr uint32_t kThWLA_ns = 30;    // MODE hold after ~CSW low
constexpr uint32_t kTsuDWH_ns = 100;  // data setup before ~CSW high
constexpr uint32_t kThWHD_ns = 30;    // data hold after ~CSW high
constexpr uint32_t kTwWL_ns = 200;    // ~CSW low pulse width

// Read cycle (TMS9118 manual p. 4-9; maxima, so waiting this long is always enough).
constexpr uint32_t kTaCSR_ns = 150;    // data valid after ~CSR low
constexpr uint32_t kTdisCSR_ns = 100;  // VDP releases the bus after ~CSR high

// Access spacing (TMS9118 manual p. 4-4; TMS9918A manual Table 2-2 p. 2-4). 8 µs is the longest
// memory-window cycle (Graphics II, active area), so it is safe in every mode (design D4).
constexpr uint32_t kTcReg_us = 2;
constexpr uint32_t kTcMem_us = 8;

// Reset (TMS9918A manual §2.1.7 p. 2-5): ~RESET low for at least 3 µs.
constexpr uint32_t kResetLow_us = 3;

// The ATmega4809's input synchroniser delays a pin change by up to two cycles before VPORT.IN
// shows it; reads wait this much longer than ta(CSR).
constexpr uint32_t kInputSyncCycles = 2;

// Whole CPU cycles needed to wait at least `ns` at `f_cpu` Hz (rounded up).
constexpr uint32_t cycles_for_ns(uint32_t ns, uint32_t f_cpu) {
    return static_cast<uint32_t>((static_cast<uint64_t>(ns) * f_cpu + 999999999ull) / 1000000000ull);
}

}  // namespace timing
}  // namespace vdp
