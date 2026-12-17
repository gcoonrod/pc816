// CRC-16/CCITT-FALSE: polynomial 0x1021, initial value 0xFFFF, no reflection, no final XOR.
//
// The console's `vcrc` command reports it over a VRAM range so a host can verify an upload in one
// reply (vdp-mode-tests design D3). Python's binascii.crc_hqx(data, 0xFFFF) computes the same value;
// the standard check value is 0x29B1 for the ASCII bytes "123456789".
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace vdp {
namespace crc {

constexpr uint16_t kInit = 0xFFFF;

constexpr uint16_t update(uint16_t crc, uint8_t byte) {
    crc = static_cast<uint16_t>(crc ^ (static_cast<uint16_t>(byte) << 8));
    for (uint8_t i = 0; i < 8; ++i) {
        crc = (crc & 0x8000) ? static_cast<uint16_t>((crc << 1) ^ 0x1021) : static_cast<uint16_t>(crc << 1);
    }
    return crc;
}

constexpr uint16_t compute(const uint8_t* data, size_t len, uint16_t crc = kInit) {
    for (size_t i = 0; i < len; ++i) crc = update(crc, data[i]);
    return crc;
}

}  // namespace crc
}  // namespace vdp
