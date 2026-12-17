#include "term_terminal.h"

#include <string.h>

#include "term_charmap.h"
#include "term_glyphs.h"
#include "term_width.h"

namespace term {

namespace {

struct NoOutput : Output {};
NoOutput g_no_output;

}  // namespace

Terminal::Terminal() : out_(&g_no_output) {}

void Terminal::apply(const Settings& old, const Settings& now) {
    set_ = now;
    screen_.set_rows(host_rows(now));
    if (now.autowrap != old.autowrap) screen_.set_autowrap(now.autowrap);
    if (now.decoding != old.decoding) {
        seven_bit_ = now.decoding == Decoding::SevenBit;
        utf8_.reset();
    }
    if (now.lnm != old.lnm) lnm_ = now.lnm;
    if (now.local_echo != old.local_echo) srm_ = !now.local_echo;
    cr_implies_lf_ = now.cr_implies_lf;
    keyboard_.apply(old, now);
}

void Terminal::reset(const Settings& settings) {
    set_ = settings;
    screen_.set_rows(host_rows(settings));
    screen_.reset();
    screen_.set_autowrap(settings.autowrap);
    utf8_.reset();
    parser_.reset();
    seven_bit_ = settings.decoding == Decoding::SevenBit;
    lnm_ = settings.lnm;
    cr_implies_lf_ = settings.cr_implies_lf;
    sgr_ = graphics_ = gl_ = single_ = 0;
    saved_ = Saved();
    cursor_visible_ = true;
    screen_reversed_ = false;
    keyboard_.reset(settings);
    keys_ = KeyModes();
    srm_ = !settings.local_echo;
}

bool Terminal::key(const KeyEvent& ev) {
    KeyModes m = keys_;
    m.lnm = lnm_;
    const KeyResult r = keyboard_.key(ev, m);
    if (r.brk) out_->request_break();
    if (r.answerback) answerback();
    if (!r.n) return r.setup;
    out_->send(r.bytes, r.n);
    if (!srm_)
        for (uint8_t i = 0; i < r.n; ++i) receive(static_cast<uint8_t>(r.bytes[i]));
    return false;
}

void Terminal::answerback() {
    uint8_t n = 0;
    while (n < kAnswerbackMax && set_.answerback[n]) ++n;
    if (n) out_->send(set_.answerback, n);
}

void Terminal::receive_error() {
    utf8_.reset();
    parser_.reset();
    character(Utf8::kError);
}

void Terminal::receive(uint8_t b) {
    if (seven_bit_) {
        character(b & 0x7Fu);  // an Apple II's 0xC1 is "A" (terminal-emulation "Decoding received bytes")
        return;
    }
    uint32_t out[2];
    const uint8_t n = utf8_.feed(b, out);
    for (uint8_t i = 0; i < n; ++i) character(out[i]);
}

void Terminal::character(uint32_t cp) {
    switch (parser_.feed(cp)) {
        case Action::Print: print(cp); return;
        case Action::Execute: control(static_cast<uint8_t>(cp)); return;
        case Action::Error: screen_.put(glyphs::kError); return;  // SUB ended a sequence ([RM] Table 4-1)
        case Action::Esc: esc(); return;
        case Action::Csi: csi(); return;
        case Action::Ignored: ignored(); return;
        case Action::None: return;
    }
}

void Terminal::print(uint32_t cp) {
    const uint8_t set = single_ ? single_ : gl_;  // a single shift lasts for one character ([RM] §4.4.4)
    single_ = 0;
    if (cp == Utf8::kError) {
        screen_.put(glyphs::kError);  // one cell per malformed subpart ("Malformed UTF-8")
        return;
    }
    if (cp < 0x7F) {
        const uint8_t c = static_cast<uint8_t>(cp);
        screen_.put(graphics_ & 1u << set ? glyphs::dec_graphic(c) : c);  // [RM] Table 2-4
        return;
    }
    switch (width(cp)) {
        case 0: return;  // combining marks and zero-width characters
        case 2: screen_.put_wide(glyphs::kError, glyphs::kBlank); return;
        default: screen_.put(glyph_for(cp)); return;
    }
}

void Terminal::esc() {
    const uint8_t f = parser_.final_byte();
    switch (parser_.intermediate()) {
        case 0: break;
        case '(':  // SCS, [RM] Table 4-4
        case ')':
        case '*':
        case '+': designate(static_cast<uint8_t>(parser_.intermediate() - '('), f); return;
        case '#':
            if (f == '8') screen_.align();  // DECALN; the double-size lines are logged
            else ignored();
            return;
        default: ignored(); return;
    }
    switch (f) {  // [RM] §4.4.3-4, §4.7, §4.8; [PG] pp. 28, 34, 36
        case 'n': gl_ = 2; return;      // LS2
        case 'o': gl_ = 3; return;      // LS3
        case 'N': single_ = 2; return;  // SS2
        case 'O': single_ = 3; return;  // SS3
        case 'H': screen_.set_tab(); return;  // HTS
        case '7': save_cursor(); return;      // DECSC
        case '8': restore_cursor(); return;   // DECRC
        case 'Z': reply("[?62c"); return;     // DECID: as the primary DA ([PG] p. 44)
        case '=': keys_.keypad_app = true; return;   // DECKPAM ([RM] §4.6.18)
        case '>': keys_.keypad_app = false; return;  // DECKPNM
        case 'c': reset(set_); return;        // RIS: as at power-up, from the settings
        case 'D': screen_.index(); return;          // IND
        case 'M': screen_.reverse_index(); return;  // RI
        case 'E':                                   // NEL
            screen_.index();
            screen_.carriage_return();
            return;
        default: ignored(); return;
    }
}

void Terminal::csi() {
    const Parser& p = parser_;
    const uint8_t f = p.final_byte();
    if (p.intermediate()) {
        if (p.intermediate() == '!' && f == 'p' && !p.private_marker()) soft_reset();  // DECSTR
        else ignored();
        return;
    }
    if (p.private_marker()) {
        if (p.private_marker() == '>' && f == 'c' && p.param(0, 0) == 0) {  // DA2, [RM] §4.17.1.2
            char text[16] = "[>1;";
            uint8_t n = 4;
            if (version_ >= 100) text[n++] = static_cast<char>('0' + version_ / 100);
            if (version_ >= 10) text[n++] = static_cast<char>('0' + version_ / 10 % 10);
            text[n++] = static_cast<char>('0' + version_ % 10);
            memcpy(text + n, ";0c", 4);
            reply(text);
        } else if (p.private_marker() != '?') {
            ignored();
        } else if (f == 'h' || f == 'l') {
            private_modes(f == 'h');
        } else if (f == 'J' || f == 'K') {
            erase(f == 'J');  // DECSED, DECSEL: nothing is unerasable
        } else if (f == 'n') {
            report();
        } else {
            ignored();
        }
        return;
    }
    const uint16_t n = p.param(0, 1);  // a missing or 0 parameter counts as 1 ([RM] §4.7)
    Screen& s = screen_;
    switch (f) {
        // [RM] §4.7, [PG] p. 36; and ECMA-48's CHA §8.3.9, CNL and CPL §8.3.12-13, HPA §8.3.57, VPA §8.3.158
        case 'A': s.up(n); return;     // CUU
        case 'B': s.down(n); return;   // CUD
        case 'C': s.right(n); return;  // CUF
        case 'D': s.left(n); return;   // CUB
        case 'E':                      // CNL
            s.down(n);
            s.carriage_return();
            return;
        case 'F':  // CPL
            s.up(n);
            s.carriage_return();
            return;
        case 'G':  // CHA
        case '`':  // HPA
            s.set_column(static_cast<uint16_t>(n - 1));
            return;
        case 'd': s.set_row(static_cast<uint16_t>(n - 1)); return;  // VPA
        case 'H':                                                    // CUP
        case 'f':                                                    // HVP
            s.position(static_cast<uint16_t>(n - 1), static_cast<uint16_t>(p.param(1, 1) - 1));
            return;
        case 'r': {  // DECSTBM ([RM] §4.13, [PG] p. 37): an invalid pair is ignored
            const uint16_t top = p.param(0, 1), bottom = p.param(1, s.rows());
            if (top > s.rows() || bottom > s.rows() || !s.set_margins(static_cast<uint8_t>(top - 1), static_cast<uint8_t>(bottom - 1))) ignored();
            return;
        }
        // [RM] §4.11-12, [PG] pp. 36-37; ECH is ECMA-48 §8.3.38
        case '@': s.insert_chars(n); return;  // ICH
        case 'P': s.delete_chars(n); return;  // DCH
        case 'X': s.erase_chars(n); return;   // ECH
        case 'L': s.insert_lines(n); return;  // IL
        case 'M': s.delete_lines(n); return;  // DL
        case 'J':
        case 'K': erase(f == 'J'); return;
        case 'h':
        case 'l': modes(f == 'h'); return;
        case 'm': rendition(); return;  // SGR
        case 'c':
        case 'n': report(); return;
        case 'g':                       // TBC, [RM] §4.8
            if (p.param(0, 0) == 0) screen_.clear_tab();
            else if (p.raw(0) == 3) screen_.clear_tabs();
            else break;
            return;
        case 'S': s.scroll_up(static_cast<uint8_t>(n > kRows ? kRows : n)); return;  // SU, ECMA-48 §8.3.147
        case 'T':                                                                   // SD, §8.3.113
            if (p.count() > 1) break;  // xterm's mouse tracking uses CSI T with five parameters
            s.scroll_down(static_cast<uint8_t>(n > kRows ? kRows : n));
            return;
        default: break;
    }
    ignored();
}

// SGR ([RM] §4.9.1): no parameters means 0. Parameters it doesn't know, colours among them, are skipped
// without a note in the log, along with the colour values that follow xterm's 38, 48 and 58.
void Terminal::rendition() {
    const uint8_t n = parser_.count() ? parser_.count() : 1;
    for (uint8_t i = 0; i < n; ++i) {
        switch (parser_.raw(i)) {
            case 0: sgr_ = 0; break;
            case 1: sgr_ |= kBold; break;
            case 4: sgr_ |= kUnderline; break;
            case 5: sgr_ |= kBlink; break;
            case 7: sgr_ |= kInverse; break;
            case 22: sgr_ &= static_cast<uint8_t>(~kBold); break;
            case 24: sgr_ &= static_cast<uint8_t>(~kUnderline); break;
            case 25: sgr_ &= static_cast<uint8_t>(~kBlink); break;
            case 27: sgr_ &= static_cast<uint8_t>(~kInverse); break;
            case 38:  // a colour from xterm's 256 (38;5;n) or direct (38;2;r;g;b)
            case 48:
            case 58:
                if (parser_.raw(i + 1) == 5) i = static_cast<uint8_t>(i + 2);
                else if (parser_.raw(i + 1) == 2) i = static_cast<uint8_t>(i + 4);
                break;
            default: break;
        }
    }
    screen_.set_reverse(sgr_ != 0);
}

// SCS: "0" designates DEC Special Graphics; every other final, the national sets among them, ASCII.
void Terminal::designate(uint8_t g, uint8_t final_byte) {
    if (final_byte == '0') graphics_ = static_cast<uint8_t>(graphics_ | 1u << g);
    else graphics_ = static_cast<uint8_t>(graphics_ & ~(1u << g));
}

void Terminal::save_cursor() {
    const Screen& s = screen_;
    saved_.row = s.cursor_row();
    saved_.col = s.cursor_col();
    saved_.origin = s.origin();
    saved_.pending = s.wrap_pending();
    saved_.sgr = sgr_;
    saved_.graphics = graphics_;
    saved_.gl = gl_;
    saved_.single = single_;
}

void Terminal::restore_cursor() {
    screen_.restore(saved_.row, saved_.col, saved_.origin, saved_.pending);
    sgr_ = saved_.sgr;
    screen_.set_reverse(sgr_ != 0);
    graphics_ = saved_.graphics;
    gl_ = saved_.gl;
    single_ = saved_.single;
}

void Terminal::soft_reset() {
    screen_.soft_reset();
    cursor_visible_ = true;
    keys_.locked = keys_.keypad_app = keys_.cursor_app = false;  // unlocked, numeric, normal
    sgr_ = graphics_ = gl_ = single_ = 0;
    saved_ = Saved();
}

// In one send, so a board that drops what its queue can't hold drops the whole reply, never its tail.
void Terminal::reply(const char* text) {
    char line[24];
    line[0] = 0x1B;
    uint8_t n = 1;
    while (*text && n < sizeof line) line[n++] = *text++;
    out_->send(line, n);
}

// The reports of terminal-emulation "Device attributes" and "Status reports" ([RM] §4.17, [PG] pp. 41-44).
// What else is asked is logged.
void Terminal::report() {
    const Parser& p = parser_;
    const uint16_t what = p.raw(0);
    if (p.count() > 1) {
        ignored();
    } else if (p.final_byte() == 'c') {
        if (what == 0 && !p.private_marker()) reply("[?62c");  // DA1: VT220-class, no options
        else ignored();
    } else if (!p.private_marker()) {
        if (what == 5) reply("[0n");  // no malfunction
        else if (what == 6) report_position();
        else ignored();
    } else if (what == 15) {
        reply("[?13n");  // no printer
    } else if (what == 25) {
        reply("[?21n");  // user-defined keys can't be loaded
    } else if (what == 26) {
        reply("[?27;1n");  // North American keyboard
    } else {
        ignored();
    }
}

// CPR: the row counted from the top margin in origin mode ("Origin mode").
void Terminal::report_position() {
    const Screen& s = screen_;
    const uint8_t row = static_cast<uint8_t>((s.origin() ? s.cursor_row() - s.top() : s.cursor_row()) + 1);
    const uint8_t col = static_cast<uint8_t>(s.cursor_col() + 1);
    char text[10];
    uint8_t n = 0;
    text[n++] = '[';
    if (row >= 10) text[n++] = static_cast<char>('0' + row / 10);
    text[n++] = static_cast<char>('0' + row % 10);
    text[n++] = ';';
    if (col >= 10) text[n++] = static_cast<char>('0' + col / 10);
    text[n++] = static_cast<char>('0' + col % 10);
    text[n++] = 'R';
    text[n] = 0;
    reply(text);
}

// ED (display) or EL: 0 from the cursor, 1 up to it, 2 all ([RM] §4.12). The cursor doesn't move.
void Terminal::erase(bool display) {
    const uint16_t how = parser_.param(0, 0);
    if (how <= 2) {
        if (display) screen_.erase_display(static_cast<uint8_t>(how));
        else screen_.erase_line(static_cast<uint8_t>(how));
    } else if (!(display && how == 3)) {  // xterm's ED 3 erases saved lines, and there are none
        ignored();
    }
}

// Each ANSI mode the terminal has; the sequence is logged if it names any other ([RM] §4.6.1).
void Terminal::modes(bool set) {
    bool unknown = false;
    for (uint8_t i = 0; i < parser_.count(); ++i) {
        switch (parser_.raw(i)) {
            case 4: screen_.set_insert(set); break;  // IRM, [RM] §4.6.4
            case 2: keys_.locked = set; break;       // KAM, §4.6.3
            case 12: srm_ = set; break;              // SRM, §4.6.5
            case 20: lnm_ = set; break;              // LNM, §4.6.6
            default: unknown = true; break;
        }
    }
    if (unknown || !parser_.count()) ignored();
}

// Each private mode the terminal has; the sequence is logged if it names any other ([RM] §4.6).
void Terminal::private_modes(bool set) {
    bool unknown = false;
    for (uint8_t i = 0; i < parser_.count(); ++i) {
        switch (parser_.raw(i)) {
            case 1: keys_.cursor_app = set; break;     // DECCKM, [RM] §4.6.8
            case 5: screen_reversed_ = set; break;     // DECSCNM, §4.6.12
            case 6: screen_.set_origin(set); break;    // DECOM, §4.6.13
            case 7: screen_.set_autowrap(set); break;  // DECAWM, §4.6.14
            case 8: keys_.autorepeat = set; break;     // DECARM, §4.6.15
            case 25: cursor_visible_ = set; break;     // DECTCEM, §4.6.7
            default: unknown = true; break;
        }
    }
    if (unknown || !parser_.count()) ignored();
}

// The parser's text with ESC spelled out and other controls as ^X: "ESC [?1049h".
void Terminal::ignored() {
    char line[48];
    uint8_t n = 0;
    for (const char* s = parser_.text(); *s && n < sizeof line - 5; ++s) {
        const uint8_t c = static_cast<uint8_t>(*s);
        if (c == 0x1B) {
            memcpy(line + n, "ESC ", 4);
            n = static_cast<uint8_t>(n + 4);
        } else if (c < 0x20) {
            line[n++] = '^';
            line[n++] = static_cast<char>(c + 0x40);
        } else {
            line[n++] = static_cast<char>(c);
        }
    }
    line[n] = 0;
    out_->ignored(line);
}

void Terminal::line_feed() {
    screen_.index();
    if (lnm_) screen_.carriage_return();  // [RM] Table 4-7
}

void Terminal::control(uint8_t c) {
    switch (c) {  // [RM] Table 4-1, [PG] p. 25
        case 0x05: answerback(); return;  // ENQ (terminal-emulation "Answerback")
        case 0x07: out_->bell(); return;
        case 0x08: screen_.backspace(); return;
        case 0x09: screen_.tab(); return;
        case 0x0E: gl_ = 1; return;  // SO: LS1
        case 0x0F: gl_ = 0; return;  // SI: LS0
        case 0x0A:  // LF
        case 0x0B:  // VT
        case 0x0C:  // FF: all three act as LF
            line_feed();
            return;
        case 0x0D:
            screen_.carriage_return();
            if (cr_implies_lf_) line_feed();
            return;
        default: return;
    }
}

}  // namespace term
