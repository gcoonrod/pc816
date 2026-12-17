// Every behaviour of the terminal that a later Set-Up screen can change, kept together (terminal-emulation
// "Settings", design D11). The terminal reads them at power-up and at RIS. This change ships one set.
#pragma once

#include <stdint.h>

namespace term {

enum class Decoding : uint8_t { Utf8, SevenBit };  // "Decoding received bytes"
enum class Layout : uint8_t { Dec, Xterm };         // terminal-keyboard's two layouts
enum class Flow : uint8_t { None, RtsCts, XonXoff };
enum class Parity : uint8_t { None, Even, Odd, Mark, Space };  // [UART] LCR bits 3-5, pp. 24-25
enum class StatusLine : uint8_t { Off, Top, Bottom };  // terminal-emulation "The status line"

constexpr uint8_t kAnswerbackMax = 20;

struct Settings {
    // The host port (rev2-terminal "The host port", "Flow control")
    uint32_t baud;
    uint8_t data_bits;  // 7 or 8
    Parity parity;
    uint8_t stop_bits;  // 1 or 2; the receiver checks only the first ([UART] p. 24)
    Flow flow;
    // Received data
    Decoding decoding;
    bool lnm;            // LNM's power-up value: LF also returns to column 1
    bool cr_implies_lf;  // a received CR also acts as LF, for CR-only hosts
    bool autowrap;       // DECAWM's power-up value
    // The keyboard
    Layout layout;
    bool backspace_sends_bs;  // Backspace sends BS rather than DEL
    bool lock_at_start;       // Caps Lock on at power-up
    bool local_echo;          // SRM reset at power-up
    // The screen: TI colour numbers ([DM] Table 2-3 p. 2-17)
    uint8_t text_colour, backdrop_colour;
    char answerback[kAnswerbackMax + 1];
    // The status line takes one of the VDP's 24 rows, leaving the host 23 (rev2-terminal-setup design D1)
    StatusLine status_line;
};

// The host's rows under these settings: 24, or 23 with the status line on.
inline uint8_t host_rows(const Settings& s) { return s.status_line == StatusLine::Off ? 24 : 23; }

// The set this change ships, for testing from a Mac or Linux host (rev2-terminal "Shipped settings").
extern const Settings kMacLinux;

}  // namespace term
