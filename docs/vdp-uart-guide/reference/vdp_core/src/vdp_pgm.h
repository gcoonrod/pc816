// Constant tables live in flash on the AVR and in ordinary memory on the host.
#pragma once

#include <string.h>

#if defined(__AVR__)
#include <avr/pgmspace.h>
#define VDP_PROGMEM PROGMEM
#define vdp_pgm_byte(p) pgm_read_byte(p)
#define vdp_pgm_word(p) pgm_read_word(p)
#define vdp_pgm_copy(dst, src, n) memcpy_P((dst), (src), (n))
#else
#define VDP_PROGMEM
#define vdp_pgm_byte(p) (*(p))
#define vdp_pgm_word(p) (*(p))
#define vdp_pgm_copy(dst, src, n) memcpy((dst), (src), (n))
#endif
