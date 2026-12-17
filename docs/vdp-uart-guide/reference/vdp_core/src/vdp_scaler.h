// Scaling 1-bit rows for the demos: a row of a source bitmap is unpacked to one byte per pixel, then
// sampled at a fixed-point step to make pattern bytes at any horizontal scale.
//
// Why unpack: picking pixel u out of a packed row costs a shift, a mask lookup and a test per pixel.
// Unpacked into a 256-byte-aligned buffer, the pixel's address is the buffer's page and u's integer
// part, so a sample is 7 cycles on the AVR (the inline assembly below; the host uses the same logic
// in C). A pattern byte's 8 samples then fit in the time the bus waits between VRAM writes anyway.
#pragma once

#include <stdint.h>
#include <string.h>

#include "vdp_pgm.h"

#define VDP_HOT inline __attribute__((always_inline))

namespace vdp {
namespace scaler {

// An unpacked row: entry x is kOn where pixel x is set, else 0. It must be 256-byte aligned (the
// sampler builds addresses from the page). A source is unpacked centred on kCentre; the entries
// either side of it stay 0, so samples past its edges come out blank.
constexpr uint16_t kBuf = 256;
constexpr uint8_t kCentre = 128;
constexpr uint8_t kMaxBytes = 32;  // widest packed row
constexpr uint8_t kOn = 0xFF;

// ORs rows first .. first+n-1 of a packed bitmap in flash (`count` rows of `bytes` each) into acc,
// skipping rows outside the bitmap. Returns false if acc is all zero (acc is then undefined).
inline bool or_rows(uint8_t* acc, const uint8_t* rows, uint8_t bytes, int16_t first, uint8_t n, uint16_t count) {
    bool loaded = false;
    uint8_t any = 0;
    for (uint8_t k = 0; k < n; ++k) {
        const int16_t r = static_cast<int16_t>(first + k);
        if (r < 0 || r >= static_cast<int16_t>(count)) continue;
        const uint8_t* p = rows + static_cast<uint16_t>(r) * bytes;
        if (!loaded) {  // the first row is copied, not ORed into zeros
            for (uint8_t i = 0; i < bytes; ++i) any |= acc[i] = vdp_pgm_byte(p + i);
            loaded = true;
        } else {
            for (uint8_t i = 0; i < bytes; ++i) {
                const uint8_t b = vdp_pgm_byte(p + i);
                acc[i] |= b;
                any |= b;
            }
        }
    }
    return any != 0;
}

// acc |= acc shifted one pixel right, across bytes: strokes get a pixel wider, so sampling at a step
// over 2 pixels can't skip a 2-pixel stroke. Nothing spills past the last byte.
inline void dilate(uint8_t* acc, uint8_t bytes) {
    uint8_t carry = 0;
    for (uint8_t i = 0; i < bytes; ++i) {
        const uint8_t b = acc[i];
        acc[i] = static_cast<uint8_t>(b | (b >> 1) | carry);
        carry = static_cast<uint8_t>(b << 7);
    }
}

// Unpacks `bytes` packed bytes into buf[x0 ..], one entry per pixel (0 or kOn), MSB first.
inline void unpack(uint8_t* buf, uint8_t x0, const uint8_t* acc, uint8_t bytes) {
    uint8_t* p = buf + x0;
    for (uint8_t i = 0; i < bytes; ++i) {
        uint8_t b = acc[i];
#if defined(__AVR__)
        // Each pixel: shift it into carry, make 0x00 or 0xFF from it, store (3 cycles).
        asm volatile(
            "lsl %[b]\n\tsbc __tmp_reg__, __tmp_reg__\n\tst %a[p]+, __tmp_reg__\n\t"
            "lsl %[b]\n\tsbc __tmp_reg__, __tmp_reg__\n\tst %a[p]+, __tmp_reg__\n\t"
            "lsl %[b]\n\tsbc __tmp_reg__, __tmp_reg__\n\tst %a[p]+, __tmp_reg__\n\t"
            "lsl %[b]\n\tsbc __tmp_reg__, __tmp_reg__\n\tst %a[p]+, __tmp_reg__\n\t"
            "lsl %[b]\n\tsbc __tmp_reg__, __tmp_reg__\n\tst %a[p]+, __tmp_reg__\n\t"
            "lsl %[b]\n\tsbc __tmp_reg__, __tmp_reg__\n\tst %a[p]+, __tmp_reg__\n\t"
            "lsl %[b]\n\tsbc __tmp_reg__, __tmp_reg__\n\tst %a[p]+, __tmp_reg__\n\t"
            "lsl %[b]\n\tsbc __tmp_reg__, __tmp_reg__\n\tst %a[p]+, __tmp_reg__\n\t"
            : [p] "+x"(p), [b] "+r"(b)
            :
            : "memory");
#else
        for (uint8_t k = 0; k < 8; ++k) {
            *p++ = (b & 0x80) ? kOn : 0;
            b = static_cast<uint8_t>(b << 1);
        }
#endif
    }
}

// unpack() straight from a packed row in flash, for rows that need no ORing or dilating.
inline void unpack_flash(uint8_t* buf, uint8_t x0, const uint8_t* src, uint8_t bytes) {
#if defined(__AVR__)
    uint8_t* p = buf + x0;
    const uint8_t* z = src;
    for (uint8_t i = 0; i < bytes; ++i) {
        uint8_t b;
        asm volatile(
            "lpm %[b], %a[z]+\n\t"
            "lsl %[b]\n\tsbc __tmp_reg__, __tmp_reg__\n\tst %a[p]+, __tmp_reg__\n\t"
            "lsl %[b]\n\tsbc __tmp_reg__, __tmp_reg__\n\tst %a[p]+, __tmp_reg__\n\t"
            "lsl %[b]\n\tsbc __tmp_reg__, __tmp_reg__\n\tst %a[p]+, __tmp_reg__\n\t"
            "lsl %[b]\n\tsbc __tmp_reg__, __tmp_reg__\n\tst %a[p]+, __tmp_reg__\n\t"
            "lsl %[b]\n\tsbc __tmp_reg__, __tmp_reg__\n\tst %a[p]+, __tmp_reg__\n\t"
            "lsl %[b]\n\tsbc __tmp_reg__, __tmp_reg__\n\tst %a[p]+, __tmp_reg__\n\t"
            "lsl %[b]\n\tsbc __tmp_reg__, __tmp_reg__\n\tst %a[p]+, __tmp_reg__\n\t"
            "lsl %[b]\n\tsbc __tmp_reg__, __tmp_reg__\n\tst %a[p]+, __tmp_reg__\n\t"
            : [p] "+x"(p), [z] "+z"(z), [b] "=&r"(b)
            :
            : "memory");
    }
#else
    unpack(buf, x0, src, bytes);
#endif
}

// Eight samples from an unpacked, 256-byte-aligned row, starting at u and stepping du (both 8.8
// fixed point; u's integer part wraps at 256): a pattern byte, leftmost sample in bit 7. Advances u
// past the last sample.
VDP_HOT uint8_t sample8(const uint8_t* buf, uint16_t& u, uint16_t du) {
    uint8_t out = 0;
#if defined(__AVR__)
    // Per sample: the address's low byte is u's integer part (the page is buf's), load, shift the
    // byte so far left and subtract the sample (0 or 0xFF = -1, so +1 for a set pixel), step u.
    uint8_t t;
    const uint8_t* z = buf;
    asm volatile(
        "mov %A[z], %B[u]\n\tld %[t], %a[z]\n\tlsl %[o]\n\tsub %[o], %[t]\n\tadd %A[u], %A[du]\n\tadc %B[u], %B[du]\n\t"
        "mov %A[z], %B[u]\n\tld %[t], %a[z]\n\tlsl %[o]\n\tsub %[o], %[t]\n\tadd %A[u], %A[du]\n\tadc %B[u], %B[du]\n\t"
        "mov %A[z], %B[u]\n\tld %[t], %a[z]\n\tlsl %[o]\n\tsub %[o], %[t]\n\tadd %A[u], %A[du]\n\tadc %B[u], %B[du]\n\t"
        "mov %A[z], %B[u]\n\tld %[t], %a[z]\n\tlsl %[o]\n\tsub %[o], %[t]\n\tadd %A[u], %A[du]\n\tadc %B[u], %B[du]\n\t"
        "mov %A[z], %B[u]\n\tld %[t], %a[z]\n\tlsl %[o]\n\tsub %[o], %[t]\n\tadd %A[u], %A[du]\n\tadc %B[u], %B[du]\n\t"
        "mov %A[z], %B[u]\n\tld %[t], %a[z]\n\tlsl %[o]\n\tsub %[o], %[t]\n\tadd %A[u], %A[du]\n\tadc %B[u], %B[du]\n\t"
        "mov %A[z], %B[u]\n\tld %[t], %a[z]\n\tlsl %[o]\n\tsub %[o], %[t]\n\tadd %A[u], %A[du]\n\tadc %B[u], %B[du]\n\t"
        "mov %A[z], %B[u]\n\tld %[t], %a[z]\n\tlsl %[o]\n\tsub %[o], %[t]\n\tadd %A[u], %A[du]\n\tadc %B[u], %B[du]\n\t"
        : [o] "+r"(out), [t] "=&r"(t), [u] "+r"(u), [z] "+z"(z)
        : [du] "r"(du));
#else
    for (uint8_t k = 0; k < 8; ++k) {
        out = static_cast<uint8_t>((out << 1) | (buf[u >> 8] & 1));
        u = static_cast<uint16_t>(u + du);
    }
#endif
    return out;
}

// Bookkeeping for one unpacked row, so a narrower row doesn't leave a wider one's pixels behind.
struct Row {
    uint8_t* buf;     // 256-byte aligned
    uint16_t lo, hi;  // entries lo..hi-1 may be non-zero; lo == hi: all zero

    void clear() {
        if (lo != hi) memset(buf + lo, 0, hi - lo);
        lo = hi = 0;
    }

    // Unpacks the packed row acc (bytes long, in RAM, or in flash if `flash`) at x0.
    void load(const uint8_t* acc, uint8_t bytes, uint8_t x0, bool flash = false) {
        const uint16_t end = static_cast<uint16_t>(x0 + bytes * 8u);
        if (lo != hi && (lo < x0 || hi > end)) clear();  // a wider row was here: clear what this one won't cover
        if (flash) unpack_flash(buf, x0, acc, bytes);
        else unpack(buf, x0, acc, bytes);
        lo = x0;
        hi = end;
    }
};

}  // namespace scaler
}  // namespace vdp
