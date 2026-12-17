// Scan code set 2 to key presses and releases (terminal-keyboard "Scan codes to keys"). Keys are named by
// IBM's key numbers ([KBD] p. 2, the 101-key keyboard; p. 18, the U.S. English legends), and the codes
// are [KBD]'s set 2 tables: Figure 12 (p. 31), Figures 13 (p. 32) and 14-16 (p. 33).
#pragma once

#include <stdint.h>

namespace term {

namespace key {
enum : uint8_t {
    None = 0,
    Grave = 1, D1 = 2, D2, D3, D4, D5, D6, D7, D8, D9, D0 = 11, Minus = 12, Equals = 13, Backspace = 15,
    Tab = 16, Q = 17, W, E, R, T, Y, U, I, O, P, LeftBracket = 27, RightBracket = 28, Backslash = 29,
    CapsLock = 30, A = 31, S, D, F, G, H, J, K, L, Semicolon = 40, Quote = 41, Enter = 43,
    LeftShift = 44, Iso = 45, Z = 46, X, C, V, B, N, M, Comma = 53, Period = 54, Slash = 55, RightShift = 57,
    LeftCtrl = 58, LeftAlt = 60, Space = 61, RightAlt = 62, RightCtrl = 64,
    Insert = 75, Delete = 76, Left = 79, Home = 80, End = 81, Up = 83, Down = 84, PageUp = 85, PageDown = 86,
    Right = 89,
    NumLock = 90, Kp7 = 91, Kp4 = 92, Kp1 = 93, KpSlash = 95, Kp8 = 96, Kp5 = 97, Kp2 = 98, Kp0 = 99,
    KpStar = 100, Kp9 = 101, Kp6 = 102, Kp3 = 103, KpPeriod = 104, KpMinus = 105, KpPlus = 106, KpEnter = 108,
    Esc = 110, F1 = 112, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12 = 123,
    PrintScreen = 124, ScrollLock = 125, Pause = 126,
};
}  // namespace key

struct KeyEvent {
    uint8_t key;  // a key:: number
    bool down;    // a press; else a release
    bool repeat;  // a press of a key already down: the keyboard's typematic repeat
};

// What a byte from the keyboard completed.
enum class Scan : uint8_t {
    None,       // part of a sequence, or a code no key here sends
    Key,        // a KeyEvent
    BatPassed,  // AA: the keyboard has reset, as after it's plugged in ([KBD] p. 26, Figure 6)
    BatFailed,  // FC
    Ack,        // FA
    Resend,     // FE
    Overrun,    // 00 or FF: its buffer overflowed, or a key detection error ([KBD] p. 26)
};

class ScanDecoder {
public:
    void reset();
    Scan feed(uint8_t byte, KeyEvent& ev);
    bool is_down(uint8_t k) const { return k < 128 && (down_[k / 8] >> (k % 8) & 1); }

private:
    bool e0_ = false, f0_ = false;
    uint8_t skip_ = 0;     // bytes left of Pause's sequence
    uint8_t down_[16] = {};  // a bit per key number: down
};

// The keyboard's repeat as IBM specifies it: only the last key pressed repeats, and only once the delay,
// 500 ms +-20%, has passed since its press ([KBD] p. 19). The terminal never changes the delay (pp. 24-25),
// so a repeat sooner than 400 ms, or of any other key, is dropped. The owner's Perixx breaks the rule:
// with Shift held long enough to repeat, the next key pressed took over Shift's running repeat and came
// again 47 ms after its press, so a slowly typed "(" arrived as "((" (rev2-terminal task 7.3).
class RepeatGate {
public:
    static constexpr uint32_t kDelay_us = 400000;  // 500 ms less 20%
    void reset() { last_ = key::None; }
    bool pass(const KeyEvent& ev, uint32_t now_us);

private:
    uint8_t last_ = key::None;
    uint32_t pressed_at_ = 0;
};

}  // namespace term
