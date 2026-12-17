// Everything the terminal sends out of the core (design D3). The board implements it; the tests record
// it. Each function does nothing unless overridden.
#pragma once

#include <stdint.h>

namespace term {

class Output {
public:
    // To the host: keys, replies and the answerback. Each call is one unit, which a board may drop whole.
    virtual void send(const char* bytes, uint8_t n) {
        (void)bytes;
        (void)n;
    }
    virtual void bell() {}
    virtual void request_break() {}  // the Break key: a break on the host port (terminal-keyboard "Break")
    // A control function or string the terminal didn't act on, as its characters ("ESC [?1049h"), for
    // the J202 log (rev2-terminal "J202 is a debug log").
    virtual void ignored(const char* text) { (void)text; }

protected:
    ~Output() = default;
};

}  // namespace term
