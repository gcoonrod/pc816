// Keys to the codes a VT220 sends, in the DEC or the xterm layout (terminal-keyboard). Keys come from the
// scan decoder (term_scan.h); the modes the host sets come from the terminal.
#pragma once

#include <stdint.h>

#include "term_scan.h"
#include "term_settings.h"

namespace term {

// The modes that decide what keys send ([RM] Tables 4-7 and 4-8), set by the host.
struct KeyModes {
    bool cursor_app = false;  // DECCKM: the arrows send SS3, not CSI
    bool keypad_app = false;  // DECKPAM: the keypad sends SS3 codes, not characters
    bool locked = false;      // KAM: keys send nothing
    bool autorepeat = true;   // DECARM
    bool lnm = false;         // LNM: Return sends CR LF
};

// What a key did: bytes for the host, and the requests that aren't bytes.
struct KeyResult {
    char bytes[8];
    uint8_t n = 0;
    bool answerback = false;  // Ctrl+Break: send the answerback message
    bool brk = false;         // Break: ask the host port for a break
    bool setup = false;       // a press of Print Screen, or of F3 in the DEC layout: enter Set-Up
};

class Keyboard {
public:
    // At power-up and RIS: Lock from the settings, Hold off. The modifiers stay as the keys are.
    void reset(const Settings& s);
    // On leaving Set-Up: the layout, Backspace and flow control as set now; Lock only if its setting
    // changed; Hold kept (terminal-setup "Changes take effect on leaving").
    void apply(const Settings& old, const Settings& now);
    KeyResult key(const KeyEvent& ev, const KeyModes& m);
    // In Set-Up (terminal-setup "Set-Up keeps the host waiting"): the modifiers and Caps Lock follow the
    // keys, and a character key gives its character, with Shift and Lock as usual; 0 for any other key,
    // or with Ctrl or Alt. Nothing else acts: Hold Screen and Break don't, and nothing is sent.
    char typed(const KeyEvent& ev);

    bool lock() const { return lock_; }
    bool hold() const { return hold_; }
    // The lock LEDs as Set LEDs wants them ([KBD] p. 24, Figure 4): Caps for Lock, Scroll for Hold
    // Screen, and Num always off (terminal-keyboard "Lock LEDs").
    uint8_t leds() const { return static_cast<uint8_t>((lock_ ? 0x04 : 0) | (hold_ ? 0x01 : 0)); }

private:
    enum : uint8_t { kShiftL = 1, kShiftR = 2, kCtrlL = 4, kCtrlR = 8, kAltL = 16, kAltR = 32 };
    void send(KeyResult& r, const KeyEvent& ev, const KeyModes& m) const;
    bool modifier(const KeyEvent& ev);  // true for Shift, Ctrl and Alt, which it tracks

    uint8_t mods_ = 0;
    bool lock_ = false, hold_ = false;
    Layout layout_ = Layout::Xterm;
    bool bs_ = false, xonxoff_ = false;
};

}  // namespace term
