// The control-function parser (terminal-emulation "The control-function parser" and "CAN, SUB and ESC
// inside a sequence", design D10): Paul Williams' states for DEC's ANSI-compatible terminals
// (vt100.net/emu/dec_ansi_parser), fed with characters after decoding. Changes from his diagram:
//   - C1 code points (U+0080-U+009F) are ignored everywhere, so only 7-bit introducers start sequences.
//   - DCS, OSC, SOS, PM and APC strings are all swallowed; OSC also ends on BEL, as xterm's does.
//   - At most 16 parameters, each capped at 9999; more are dropped.
//   - One intermediate byte. A sequence with more is ignored, and so is one with a colon.
//   - A character above U+007F inside an escape or control sequence spoils it, as a byte the diagram
//     doesn't expect would: an escape sequence ends there, a control sequence at its final byte.
#pragma once

#include <stdint.h>

namespace term {

// What the character just fed means.
enum class Action : uint8_t {
    None,     // part of a sequence or string, or ignored
    Print,    // show it
    Execute,  // act on this C0 control
    Esc,      // an escape sequence is complete
    Csi,      // a control sequence is complete
    Error,    // SUB ended a sequence or string: show the error glyph ([RM] Table 4-1)
    Ignored,  // a sequence or string that can't be acted on is complete: log text()
};

class Parser {
public:
    static constexpr uint8_t kMaxParams = 16;
    static constexpr uint16_t kMaxParam = 9999;

    void reset();
    Action feed(uint32_t c);  // a decoded character, or Utf8::kError

    // The sequence just completed.
    uint8_t final_byte() const { return final_; }
    uint8_t intermediate() const { return inter_; }       // 0 for none
    uint8_t private_marker() const { return private_; }  // '<', '=', '>' or '?', or 0 for none
    uint8_t count() const { return count_; }             // parameters given, empty ones included
    // Parameter i, or `otherwise` when it's missing or 0, as most functions read them ([RM] §2.5).
    uint16_t param(uint8_t i, uint16_t otherwise) const {
        return i < count_ && params_[i] ? params_[i] : otherwise;
    }
    uint16_t raw(uint8_t i) const { return i < count_ ? params_[i] : 0; }  // missing reads 0
    // The sequence's characters from its ESC, for the log, cut at 31 with a final '~' if longer.
    const char* text() const { return text_; }

private:
    enum class State : uint8_t { Ground, Escape, EscInter, CsiEntry, CsiParam, CsiInter, CsiIgnore, String };
    void clear();
    void keep(uint32_t c);
    void param_byte(uint8_t c);  // a digit or ';'
    Action collect(uint8_t c);   // an intermediate byte

    uint16_t params_[kMaxParams];
    char text_[32];
    uint8_t text_len_ = 0;
    uint8_t count_ = 0, inter_ = 0, private_ = 0, final_ = 0;
    State state_ = State::Ground;
    bool too_many_ = false;     // a second intermediate
    bool extra_ = false;        // past the 16th parameter: the rest are dropped
    bool after_string_ = false; // this ESC came inside a string: '\' makes it ST
    bool osc_ = false;          // the string is an OSC, which BEL also ends
};

}  // namespace term
