// The terminal: what it does with the bytes the host sends (terminal-emulation). It owns the screen.
// Bytes are decoded (UTF-8 or 7-bit) into characters, which go through the control-function parser.
// Text is shown through the glyph map at the width hosts give it; controls act on the screen, and what
// leaves the core goes through an Output.
#pragma once

#include <stdint.h>

#include "term_keyboard.h"
#include "term_output.h"
#include "term_parser.h"
#include "term_screen.h"
#include "term_settings.h"
#include "term_utf8.h"

namespace term {

class Terminal {
public:
    Terminal();
    // Power-up and RIS: the screen and modes from the settings.
    void reset(const Settings& settings);
    // On leaving Set-Up (terminal-setup "Changes take effect on leaving"): each setting that changed
    // takes effect as at RIS, and nothing else is reset. A mode the host set is kept unless its own
    // setting changed. A change of the status line changes the size, which clears the screen. `old` is
    // what the terminal ran before Set-Up; RIS returns to `now`.
    void apply(const Settings& old, const Settings& now);
    // One byte from the host.
    void receive(uint8_t b);
    // A byte the UART received with a parity or framing error: the error glyph, ending any UTF-8 or
    // control sequence in progress, as a SUB does inside one (rev2-terminal "Received bytes with errors").
    void receive_error();
    // Where replies, the bell and the log's notes go. Until it's called they go nowhere.
    void set_output(Output& out) { out_ = &out; }
    // The firmware's version for the secondary DA: major x 10 + minor. RIS keeps it.
    void set_version(uint8_t version) { version_ = version; }

    // A key from the keyboard (terminal-keyboard): its bytes go to the host, and while SRM is reset they
    // are also processed as if received.
    // True when the key asks for Set-Up (terminal-setup "Entering and leaving Set-Up"): nothing was sent.
    bool key(const KeyEvent& ev);
    // A key while Set-Up is up: see Keyboard::typed. Nothing reaches the host or the screen.
    char typed(const KeyEvent& ev) { return keyboard_.typed(ev); }
    // The host's screen: 24 rows, or 23 with the status line on. A change clears it (Screen::set_rows).
    void set_rows(uint8_t rows) { screen_.set_rows(rows); }
    bool held() const { return keyboard_.hold(); }  // Hold Screen: the board stops reading the host
    uint8_t leds() const { return keyboard_.leds(); }

    bool cursor_visible() const { return cursor_visible_; }  // DECTCEM
    bool screen_reversed() const { return screen_reversed_; }  // DECSCNM: the two colours swapped

    Screen& screen() { return screen_; }
    const Screen& screen() const { return screen_; }

private:
    void character(uint32_t cp);  // a decoded character, or Utf8::kError
    void print(uint32_t cp);
    void control(uint8_t c);      // a C0 control
    void esc();                   // the parser has a complete escape sequence
    void csi();                   // the parser has a complete control sequence
    void ignored();               // log the parser's sequence as not acted on
    void private_modes(bool set); // CSI ? Pm h and l
    void modes(bool set);         // CSI Pm h and l
    void erase(bool display);     // ED and EL, and DECSED and DECSEL
    void rendition();             // SGR
    void designate(uint8_t g, uint8_t final_byte);  // SCS: G0-G3
    void save_cursor();           // DECSC
    void restore_cursor();        // DECRC
    void soft_reset();            // DECSTR
    void reply(const char* text); // a reply to the host: ESC, then the rest
    void report();                // DSR and DA, CSI n and CSI c
    void report_position();       // CPR
    void answerback();            // ENQ, and Ctrl+Break
    void line_feed();

    // SGR's renditions; any of them shows as reverse (terminal-emulation "Renditions shown as reverse").
    enum : uint8_t { kBold = 1, kUnderline = 2, kBlink = 4, kInverse = 8 };
    // What DECSC saves ([RM] §4.7), at its reset values: what DECRC restores with nothing saved. The
    // "wrap flag" is read as the pending wrap at the last column: DECAWM is a mode, and [RM] names the
    // one mode it saves, origin mode, on its own.
    struct Saved {
        uint8_t row = 0, col = 0, sgr = 0, graphics = 0, gl = 0, single = 0;
        bool origin = false, pending = false;
    };

    Screen screen_;
    Settings set_;  // as given at the last reset: RIS returns to them
    Utf8 utf8_;
    Parser parser_;
    Output* out_;
    bool seven_bit_ = false, lnm_ = false, cr_implies_lf_ = false;
    bool cursor_visible_ = true, screen_reversed_ = false;
    uint8_t version_ = 0;
    Keyboard keyboard_;
    KeyModes keys_;    // the modes that decide what keys send
    bool srm_ = true;  // SRM: set means no local echo
    uint8_t sgr_ = 0;
    // Character sets ([RM] §4.4): bit n set when Gn is DEC Special Graphics, else ASCII; the set
    // invoked into GL by a locking shift (0-3); a single shift waiting (2, 3, or 0 for none).
    uint8_t graphics_ = 0, gl_ = 0, single_ = 0;
    Saved saved_;
};

}  // namespace term
