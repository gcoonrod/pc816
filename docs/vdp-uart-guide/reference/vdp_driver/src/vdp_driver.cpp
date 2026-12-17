#include "vdp_driver.h"

#include <Arduino.h>  // micros()
#include <util/delay.h>

#include <vdp_timing.h>

#include <vdp_bus.h>

namespace vdp {
namespace driver {

namespace {

uint8_t g_regs[proto::kNumRegs];  // copies of the write-only registers
uint8_t g_known = 0;              // bit n set: g_regs[n] holds what the VDP has

inline void spaced() { _delay_us(timing::kTcMem_us); }

inline void put(proto::Xfer x) {
    bus::write(x.byte, x.mode);
    spaced();
}

void io_set_write(void*, uint16_t a) { set_write_addr(a); }
void io_write(void*, uint8_t v) { write_data(v); }
void io_set_read(void*, uint16_t a) { set_read_addr(a); }
uint8_t io_read(void*) { return read_data(); }

}  // namespace

void begin() { bus::init(); }

void reset() {
    bus::reset();
    // Reset clears R0 and R1 (DM §2.1.7 p. 2-5); R2-R7 keep whatever they had, which we can't read.
    g_regs[0] = g_regs[1] = 0;
    g_known = 0x03;
}

void write_reg(uint8_t reg, uint8_t value) {
    put(proto::reg_data(value));
    put(proto::reg_select(reg));
    reg &= 0x07;
    g_regs[reg] = value;
    g_known = static_cast<uint8_t>(g_known | (1u << reg));
}

uint8_t reg_copy(uint8_t reg) { return g_regs[reg & 0x07]; }

bool reg_known(uint8_t reg) { return g_known & (1u << (reg & 0x07)); }

bool int_low() { return bus::int_low(); }

bool wait_int_low(uint32_t timeout_us) {
    const uint32_t start = micros();
    while (!bus::int_low()) {
        if (micros() - start >= timeout_us) return false;
    }
    return true;
}

void load_regs(const uint8_t regs[proto::kNumRegs]) {
    for (uint8_t r = 0; r < proto::kNumRegs; ++r) write_reg(r, regs[r]);
}

uint8_t read_status() {
    const uint8_t s = bus::read(proto::kModeControl);
    spaced();
    return s;
}

void set_write_addr(uint16_t addr) {
    put(proto::addr_low(addr));
    put(proto::addr_high_write(addr));
}

void set_read_addr(uint16_t addr) {
    put(proto::addr_low(addr));
    put(proto::addr_high_read(addr));  // the VDP fetches the first byte during the wait that follows
}

void write_data(uint8_t value) { put({value, proto::kModeData}); }

uint8_t read_data() {
    const uint8_t v = bus::read(proto::kModeData);
    spaced();
    return v;
}

void fill(uint16_t addr, uint8_t value, uint16_t count) {
    set_write_addr(addr);
    while (count--) write_data(value);
}

vramtest::Io vram_io() { return {nullptr, io_set_write, io_write, io_set_read, io_read}; }

}  // namespace driver
}  // namespace vdp
