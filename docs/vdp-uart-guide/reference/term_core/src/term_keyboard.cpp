#include "term_keyboard.h"

#include <vdp_pgm.h>

namespace term {

namespace {

constexpr char kEsc = 0x1B;

// The U.S. legends of keys 1-61, unshifted and shifted ([KBD] p. 18); 0 for keys that aren't characters.
const char kLegends[62][2] VDP_PROGMEM = {
    {0, 0},     {'`', '~'}, {'1', '!'}, {'2', '@'}, {'3', '#'},  {'4', '$'}, {'5', '%'}, {'6', '^'},  // 0-7
    {'7', '&'}, {'8', '*'}, {'9', '('}, {'0', ')'}, {'-', '_'},  {'=', '+'}, {0, 0},     {0, 0},      // 8-15
    {0, 0},     {'q', 'Q'}, {'w', 'W'}, {'e', 'E'}, {'r', 'R'},  {'t', 'T'}, {'y', 'Y'}, {'u', 'U'},  // 16-23
    {'i', 'I'}, {'o', 'O'}, {'p', 'P'}, {'[', '{'}, {']', '}'},  {'\\', '|'}, {0, 0},    {'a', 'A'},  // 24-31
    {'s', 'S'}, {'d', 'D'}, {'f', 'F'}, {'g', 'G'}, {'h', 'H'},  {'j', 'J'}, {'k', 'K'}, {'l', 'L'},  // 32-39
    {';', ':'}, {'\'', '"'}, {0, 0},    {0, 0},     {0, 0},      {0, 0},     {'z', 'Z'}, {'x', 'X'},  // 40-47
    {'c', 'C'}, {'v', 'V'}, {'b', 'B'}, {'n', 'N'}, {'m', 'M'},  {',', '<'}, {'.', '>'}, {'/', '?'},  // 48-55
    {0, 0},     {0, 0},     {0, 0},     {0, 0},     {0, 0},      {' ', ' '},                          // 56-61
};

// Ctrl with a key ([RM] Table 3-5, [PG] p. 24), from the key's unshifted legend; 0xFF if Ctrl doesn't
// change what the key sends. "/" is the DEC layout's: the xterm layout makes it US.
uint8_t control(char c, bool shifted) {
    if (c >= 'a' && c <= 'z') return static_cast<uint8_t>(c - 'a' + 1);
    switch (c) {
        case ' ':
        case '2': return 0x00;
        case '3':
        case '[': return 0x1B;
        case '4':
        case '\\': return 0x1C;  // \ isn't in DEC's table; Unix hosts expect FS (terminal-keyboard)
        case '/': return shifted ? 0x1F : 0x1C;  // "4 or /" is FS, "7 or ?" US
        case '5':
        case ']': return 0x1D;
        case '6':
        case '`': return 0x1E;  // "6 or ~": ~ is on the ` key
        case '7': return 0x1F;
        case '8': return 0x7F;
        default: return 0xFF;
    }
}

// The keypad keys' SS3 finals in application mode, and their characters in numeric mode ([RM] Table 3-3,
// [PG] p. 22).
struct Pad {
    uint8_t key;
    char numeric, application;
};
const Pad kPad[] VDP_PROGMEM = {
    {key::Kp0, '0', 'p'}, {key::Kp1, '1', 'q'}, {key::Kp2, '2', 'r'}, {key::Kp3, '3', 's'},
    {key::Kp4, '4', 't'}, {key::Kp5, '5', 'u'}, {key::Kp6, '6', 'v'}, {key::Kp7, '7', 'w'},
    {key::Kp8, '8', 'x'}, {key::Kp9, '9', 'y'}, {key::KpPeriod, '.', 'n'},
};

struct Out {
    KeyResult& r;
    void c(char ch) {
        if (r.n < sizeof r.bytes) r.bytes[r.n++] = ch;
    }
    void s(const char* text) {
        while (*text) c(*text++);
    }
    void ss3(char f) {  // SS3 as ESC O ("Cursor keys")
        c(kEsc);
        c('O');
        c(f);
    }
    void csi(const char* params, char f) {
        c(kEsc);
        c('[');
        s(params);
        c(f);
    }
};

}  // namespace

void Keyboard::apply(const Settings& old, const Settings& now) {
    if (now.lock_at_start != old.lock_at_start) lock_ = now.lock_at_start;
    layout_ = now.layout;
    bs_ = now.backspace_sends_bs;
    xonxoff_ = now.flow == Flow::XonXoff;
}

void Keyboard::reset(const Settings& s) {
    lock_ = s.lock_at_start;
    hold_ = false;
    layout_ = s.layout;
    bs_ = s.backspace_sends_bs;
    xonxoff_ = s.flow == Flow::XonXoff;
}

bool Keyboard::modifier(const KeyEvent& ev) {
    uint8_t mod = 0;
    switch (ev.key) {
        case key::LeftShift: mod = kShiftL; break;
        case key::RightShift: mod = kShiftR; break;
        case key::LeftCtrl: mod = kCtrlL; break;
        case key::RightCtrl: mod = kCtrlR; break;
        case key::LeftAlt: mod = kAltL; break;
        case key::RightAlt: mod = kAltR; break;
        default: return false;
    }
    mods_ = static_cast<uint8_t>(ev.down ? mods_ | mod : mods_ & ~mod);
    return true;
}

char Keyboard::typed(const KeyEvent& ev) {
    if (modifier(ev) || !ev.down) return 0;
    if (ev.key == key::CapsLock) {
        if (!ev.repeat) lock_ = !lock_;
        return 0;
    }
    if (ev.key > key::Space || (mods_ & (kCtrlL | kCtrlR | kAltL | kAltR))) return 0;
    const char plain = static_cast<char>(vdp_pgm_byte(&kLegends[ev.key][0]));
    const bool letter = plain >= 'a' && plain <= 'z';
    return plain ? static_cast<char>(vdp_pgm_byte(&kLegends[ev.key][(mods_ & (kShiftL | kShiftR)) || (letter && lock_) ? 1 : 0])) : 0;
}

KeyResult Keyboard::key(const KeyEvent& ev, const KeyModes& m) {
    KeyResult r;
    const uint8_t k = ev.key;
    if (modifier(ev) || !ev.down) return r;
    const bool dec = layout_ == Layout::Dec;
    const bool ctrl = mods_ & (kCtrlL | kCtrlR);

    // The keys that act here. None of them repeats ([RM] §3.3).
    if (k == key::CapsLock) {
        if (!ev.repeat) lock_ = !lock_;
        return r;
    }
    if (k == key::ScrollLock || (dec && k == key::F1)) {  // Hold Screen
        if (!ev.repeat) hold_ = !hold_;
        return r;
    }
    if (k == key::Pause || (dec && k == key::F5)) {  // Break; with Ctrl, the answerback ([UG] p. 14)
        if (ev.repeat) return r;
        if (!ctrl) r.brk = true;
        else r.answerback = !m.locked;
        return r;
    }
    // Print Screen in both layouts, and the DEC layout's Set-Up key, F3, enter Set-Up; a VT220's Print
    // Screen prints, and there's no printer. Its Print Screen (F2) and Data/Talk (F4) do nothing.
    if (k == key::PrintScreen || (dec && (k == key::F2 || k == key::F3 || k == key::F4))) {
        r.setup = !ev.repeat && (k == key::PrintScreen || k == key::F3);
        return r;
    }
    if (ev.repeat && (!m.autorepeat || k == key::Enter)) return r;  // Return doesn't repeat (§3.3)
    if (m.locked) return r;                                          // KAM
    if (xonxoff_ && ctrl && (k == key::S || k == key::Q)) {          // Hold and Release Screen
        hold_ = k == key::S;
        return r;
    }
    if (mods_ & (kAltL | kAltR)) {  // Alt sends ESC first ("Alt sends ESC first")
        r.bytes[r.n++] = kEsc;
        send(r, ev, m);
        if (r.n == 1) r.n = 0;  // the key sends nothing, so nor does Alt
        return r;
    }
    send(r, ev, m);
    return r;
}

// What the key sends without Alt.
void Keyboard::send(KeyResult& r, const KeyEvent& ev, const KeyModes& m) const {
    Out o{r};
    const uint8_t k = ev.key;
    const bool dec = layout_ == Layout::Dec;
    const bool shift = mods_ & (kShiftL | kShiftR), ctrl = mods_ & (kCtrlL | kCtrlR);

    if (k <= key::Space) {
        const char plain = static_cast<char>(vdp_pgm_byte(&kLegends[k][0]));
        if (plain) {
            if (ctrl) {
                const uint8_t c = !dec && plain == '/' ? 0x1F : control(plain, shift);
                if (c != 0xFF) {
                    o.c(static_cast<char>(c));
                    return;
                }
            }
            const bool letter = plain >= 'a' && plain <= 'z';
            o.c(static_cast<char>(vdp_pgm_byte(&kLegends[k][shift || (letter && lock_) ? 1 : 0])));
            return;
        }
    }
    switch (k) {  // [RM] §3.2.1.2 and Tables 3-1 to 3-4; [PG] pp. 21-23
        case key::Enter:
            o.c('\r');
            if (m.lnm) o.c('\n');
            return;
        case key::Backspace: o.c(bs_ ? 0x08 : 0x7F); return;
        case key::Tab: o.c('\t'); return;
        case key::Esc: o.c(kEsc); return;
        case key::Up:
        case key::Down:
        case key::Right:
        case key::Left: {
            const char f = k == key::Up ? 'A' : k == key::Down ? 'B' : k == key::Right ? 'C' : 'D';
            if (m.cursor_app) o.ss3(f);
            else o.csi("", f);
            return;
        }
        case key::Home: o.csi("1", '~'); return;      // Find
        case key::Insert: o.csi("2", '~'); return;    // Insert Here
        case key::Delete: o.csi("3", '~'); return;    // Remove
        case key::End: o.csi("4", '~'); return;       // Select
        case key::PageUp: o.csi("5", '~'); return;    // Prev Screen
        case key::PageDown: o.csi("6", '~'); return;  // Next Screen
        case key::F6: o.csi("17", '~'); return;
        case key::F7: o.csi("18", '~'); return;
        case key::F8: o.csi("19", '~'); return;
        case key::F9: o.csi("20", '~'); return;
        case key::F10: o.csi("21", '~'); return;
        case key::F11: o.csi("23", '~'); return;
        case key::F12: o.csi("24", '~'); return;
        case key::KpEnter:
            if (m.keypad_app) {
                o.ss3('M');
            } else {
                o.c('\r');
                if (m.lnm) o.c('\n');
            }
            return;
        default: break;
    }
    for (const Pad& p : kPad) {
        if (vdp_pgm_byte(&p.key) != k) continue;
        if (m.keypad_app) o.ss3(static_cast<char>(vdp_pgm_byte(&p.application)));
        else o.c(static_cast<char>(vdp_pgm_byte(&p.numeric)));
        return;
    }
    if (dec) {  // "The DEC layout's top row and keypad"
        switch (k) {
            case key::NumLock: o.ss3('P'); return;  // PF1-PF4
            case key::KpSlash: o.ss3('Q'); return;
            case key::KpStar: o.ss3('R'); return;
            case key::KpMinus: o.ss3('S'); return;
            case key::KpPlus:  // the VT220's comma key
                if (m.keypad_app) o.ss3('l');
                else o.c(',');
                return;
            default: return;
        }
    }
    switch (k) {  // "The xterm layout's top row and keypad"
        case key::F1: o.ss3('P'); return;
        case key::F2: o.ss3('Q'); return;
        case key::F3: o.ss3('R'); return;
        case key::F4: o.ss3('S'); return;
        case key::F5: o.csi("15", '~'); return;
        case key::KpSlash: m.keypad_app ? o.ss3('o') : o.c('/'); return;
        case key::KpStar: m.keypad_app ? o.ss3('j') : o.c('*'); return;
        case key::KpMinus: m.keypad_app ? o.ss3('m') : o.c('-'); return;
        case key::KpPlus: m.keypad_app ? o.ss3('k') : o.c('+'); return;
        default: return;  // Num Lock, and keys this layout gives nothing
    }
}

}  // namespace term
