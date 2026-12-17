// vdp_driver: registers, status and VRAM on top of vdp::bus, using vdp_core's encoders. Both boards
// share it; each build links one vdp::bus (lib/vdp_bus for rev 1, lib/rev2_bus for rev 2).
//
// Every transfer is followed by the same wait: kTcMem_us (8 µs), the longest memory-window cycle
// in the data manual, which also covers the 2 µs register spacing (design D4). This is the one
// place access spacing is enforced.
#pragma once

#include <stdint.h>

#include <vdp_protocol.h>
#include <vdp_vramtest.h>

namespace vdp {
namespace driver {

void begin();  // vdp::bus::init(); call first thing in setup()
void reset();  // also sets the R0/R1 copies to 0 (reset clears them, DM p. 2-5) and R2-R7 unknown

void write_reg(uint8_t reg, uint8_t value);
void load_regs(const uint8_t regs[proto::kNumRegs]);
uint8_t read_status();

// Copies of the write-only registers: the last value written through write_reg (0 if unknown).
uint8_t reg_copy(uint8_t reg);
bool reg_known(uint8_t reg);

// The ~INT line. Low while IE = 1 and F = 1; a status read releases it (DM p. 2-5, §2.1.6).
// Neither function reads the status register.
bool int_low();
bool wait_int_low(uint32_t timeout_us);  // false if ~INT stayed high for the whole timeout

void set_write_addr(uint16_t addr);
void set_read_addr(uint16_t addr);
void write_data(uint8_t value);
uint8_t read_data();
void fill(uint16_t addr, uint8_t value, uint16_t count);

// Stage 2's view of VRAM.
vramtest::Io vram_io();

}  // namespace driver
}  // namespace vdp
