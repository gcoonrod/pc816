// Rev 1 pin map: the host data bus and strobes, Nano Every header pin → ATmega4809 port pin.
//
// Source: hardware/rev1 (recovered schematic) for which Nano pin carries which signal, and the
// ABX00028 pinout p. 1 plus the Arduino megaAVR core 1.8.8 `nona4809` variant for each Nano pin's
// port (both checked 2026-11-24; docs/hardware/rev1.md › MCU ports behind the host interface).
//
// TI bit order comes from the wiring, not from software: host data bit i is on Nano pin A(i),
// which the board wires to the VDP's CD(7-i). A host byte reaches the VDP unchanged.
#pragma once

#include <stdint.h>

namespace vdp {
namespace pinmap {

enum class Port : uint8_t { A, B, C, D, F };

struct Pin {
    Port port;
    uint8_t bit;
};

// Host data bit i (i = 0 is the LSB) → MCU pin.
constexpr Pin kData[8] = {
    {Port::D, 3},  // D0 on A0
    {Port::D, 2},  // D1 on A1
    {Port::D, 1},  // D2 on A2
    {Port::D, 0},  // D3 on A3
    {Port::F, 2},  // D4 on A4 (the core's A4)
    {Port::F, 3},  // D5 on A5 (the core's A5)
    {Port::D, 4},  // D6 on A6
    {Port::D, 5},  // D7 on A7
};

// The A4/A5 header pins are each wired to a second MCU pin too: the TWI pins. Never driven; held
// as inputs with pull-ups off so they can't fight the data bus (design D3).
constexpr Pin kTwinA4{Port::A, 2};
constexpr Pin kTwinA5{Port::A, 3};

constexpr Pin kRes{Port::A, 0};   // D2: ~RES → VDP ~RESET/SYNC (3k3 pull-up R1)
constexpr Pin kMode{Port::F, 5};  // D3: MODE
constexpr Pin kInt{Port::C, 6};   // D4: ~INT ← VDP (3k3 pull-up R2), input
constexpr Pin kRd{Port::B, 2};    // D5: ~RD → VDP ~CSR
constexpr Pin kWr{Port::F, 4};    // D6: ~WR → VDP ~CSW

constexpr uint8_t bv(uint8_t bit) { return static_cast<uint8_t>(1u << bit); }

// Data-bus bits on each port, derived from kData.
constexpr uint8_t data_mask(Port p) {
    uint8_t m = 0;
    for (const Pin& pin : kData) {
        if (pin.port == p) m |= bv(pin.bit);
    }
    return m;
}

constexpr uint8_t kMaskD = data_mask(Port::D);  // PD0–PD5; PD6 unused, PD7 is VREF
constexpr uint8_t kMaskF = data_mask(Port::F);  // PF2, PF3; PF4 is ~WR and PF5 is MODE

struct PortBits {
    uint8_t d;  // bits to set on PORTD (within kMaskD)
    uint8_t f;  // bits to set on PORTF (within kMaskF)
};

// A host byte as the port bits that put it on the bus.
constexpr PortBits to_ports(uint8_t byte) {
    PortBits out{0, 0};
    for (uint8_t i = 0; i < 8; ++i) {
        if (byte & bv(i)) {
            if (kData[i].port == Port::D) out.d |= bv(kData[i].bit);
            else out.f |= bv(kData[i].bit);
        }
    }
    return out;
}

// The host byte on the bus, from PORTD and PORTF input readings.
constexpr uint8_t from_ports(uint8_t d_in, uint8_t f_in) {
    uint8_t byte = 0;
    for (uint8_t i = 0; i < 8; ++i) {
        const uint8_t in = kData[i].port == Port::D ? d_in : f_in;
        if (in & bv(kData[i].bit)) byte |= bv(i);
    }
    return byte;
}

// The same two mappings as a few shifts and masks, for the bus at run time: on the AVR, to_ports and
// from_ports loop with variable shifts and take about 20 µs a byte (measured 2026-11-24). Rev 1's
// wiring: D0-D3 reversed on PD3-PD0, D4/D5 on PF2/PF3, D6/D7 on PD4/PD5. fast_mapping_matches()
// proves them equal to the table-driven forms for every byte, so kData stays the one source.
constexpr uint8_t kRev4[16] = {0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF};

__attribute__((always_inline)) constexpr PortBits to_ports_fast(uint8_t byte) {
    return {static_cast<uint8_t>(kRev4[byte & 0x0F] | ((byte >> 2) & 0x30)), static_cast<uint8_t>((byte >> 2) & 0x0C)};
}

__attribute__((always_inline)) constexpr uint8_t from_ports_fast(uint8_t d_in, uint8_t f_in) {
    return static_cast<uint8_t>(kRev4[d_in & 0x0F] | ((d_in << 2) & 0xC0) | ((f_in << 2) & 0x30));
}

constexpr bool fast_mapping_matches() {
    for (uint16_t b = 0; b < 256; ++b) {
        const PortBits slow = to_ports(static_cast<uint8_t>(b)), fast = to_ports_fast(static_cast<uint8_t>(b));
        if (slow.d != fast.d || slow.f != fast.f) return false;
        if (from_ports_fast(fast.d, fast.f) != b) return false;
    }
    for (uint16_t d = 0; d < 256; ++d)  // every input pattern, including bits off the bus
        for (uint8_t f = 0; f < 0x40; f = static_cast<uint8_t>(f + 1))
            if (from_ports(static_cast<uint8_t>(d), f) != from_ports_fast(static_cast<uint8_t>(d), f)) return false;
    return true;
}

}  // namespace pinmap
}  // namespace vdp
