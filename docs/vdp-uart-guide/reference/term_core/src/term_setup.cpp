#include "term_setup.h"

#include <string.h>

#include <vdp_pgm.h>

#include "term_glyphs.h"

namespace term {

namespace {

// Every string here is in flash (VDP_PROGMEM), and copied a byte at a time as a row is drawn.
const char kLabels[Setup::kItems][19] VDP_PROGMEM = {
    "Rate",          "Data bits",       "Parity",      "Stop bits",       "Flow control",
    "Received data", "New line (LNM)",  "CR also LF",  "Autowrap",        "Keys",
    "Backspace sends", "Caps Lock at start", "Local echo", "Text colour", "Backdrop colour",
    "Status line",   "Answerback",      "Power-up profile", "Clock",
};
const char kParities[5][6] VDP_PROGMEM = {"none", "even", "odd", "mark", "space"};
const char kFlows[3][9] VDP_PROGMEM = {"none", "RTS/CTS", "XON/XOFF"};
const char kStatusLines[3][7] VDP_PROGMEM = {"off", "top", "bottom"};
enum Word : uint8_t { kOff, kOn, kUtf8, kSevenBit, kDec, kXterm, kDel, kBs, kNoText, kNotKnown, kSetUp, kFw, kNoTime };
const char kWords[13][10] VDP_PROGMEM = {"off", "on", "UTF-8", "7-bit", "DEC", "xterm", "DEL", "BS", "(none)", "not known",
                                         "Set-Up", "fw ", "--:--"};
// [DM] Table 2-3 p. 2-17, as vdp::proto::kColourNames, kept in flash
const char kColours[16][13] VDP_PROGMEM = {
    "transparent", "black",     "medium green", "light green", "dark blue",  "light blue", "dark red", "cyan",
    "medium red",  "light red", "dark yellow",  "light yellow", "dark green", "magenta",    "gray",     "white",
};

enum Message : uint8_t { kNone, kSaved, kSaveFailed, kNotADate, kClockSet, kClockFailed, kEditText, kEditClock, kRecovered };
const char kMessages[9][40] VDP_PROGMEM = {
    "",
    "Saved.",
    "Not saved: the store didn't take it.",
    "Not a date: YYYY-MM-DD HH:MM",
    "Clock set.",
    "Not set: the clock didn't answer.",
    "Type; Enter keeps it, Esc undoes.",
    "Type over it; Enter sets, Esc undoes.",
    "Built-in profiles in use. S saves them.",
};
// The clock editor's text while the time isn't known: the format, typed over.
const char kClockTemplate[kClockText + 1] VDP_PROGMEM = "YYYY-MM-DD HH:MM";
const char kHelp[3][40] VDP_PROGMEM = {
    "Up/Down choose   Left/Right change",
    "Enter edit   P next profile   R recall",
    "S save   Esc leave",
};

// Copies a flash string into a row from `col`, stopping at the row's end.
void put_P(uint8_t* out, uint8_t col, const char* s) {
    for (char c; col < kCols && (c = static_cast<char>(vdp_pgm_byte(s))) != 0; ++s) out[col++] = static_cast<uint8_t>(c);
}
void put(uint8_t* out, uint8_t col, const char* s) {
    while (col < kCols && *s) out[col++] = static_cast<uint8_t>(*s++);
}
void copy_P(char* out, const char* s) {
    while ((*out++ = static_cast<char>(vdp_pgm_byte(s++))) != 0) {
    }
}

// The clock editor's cursor moves a digit at a time, stepping over the separators in "YYYY-MM-DD HH:MM",
// from the first digit to just past the last.
uint8_t clock_step(uint8_t pos, bool forward) {
    if (forward ? pos >= kClockText : pos == 0) return pos;
    pos = static_cast<uint8_t>(forward ? pos + 1 : pos - 1);
    if (pos == 4 || pos == 7 || pos == 10 || pos == 13) pos = static_cast<uint8_t>(forward ? pos + 1 : pos - 1);
    return pos;
}

uint8_t wrap(uint8_t v, bool forward, uint8_t n) { return static_cast<uint8_t>(forward ? (v + 1) % n : (v + n - 1) % n); }

// The next TI colour, 1-15, skipping `other` so the text never matches its backdrop.
uint8_t next_colour(uint8_t c, bool forward, uint8_t other) {
    do c = static_cast<uint8_t>(wrap(static_cast<uint8_t>(c - 1), forward, 15) + 1);
    while (c == other);
    return c;
}

void decimal(uint32_t v, char* out) {
    char buf[11];
    uint8_t n = 0;
    do buf[n++] = static_cast<char>('0' + v % 10);
    while (v /= 10);
    while (n) *out++ = buf[--n];
    *out = 0;
}

}  // namespace

void Setup::open(Profiles& p, SetupBoard& board, const char* version, bool recovered) {
    p_ = &p;
    board_ = &board;
    version_ = version;
    before_ = p.current();
    item_ = 0;
    editing_ = false;
    recovered_ = recovered;
    message_ = kNone;
    up_ = true;
    dirty_ = 0xFFFFFF;
}

void Setup::time_changed() {
    if (!up_) return;
    mark(kTitleRow);
    mark(kFirstItem + kClock);
}

void Setup::changed() {
    p_->unsaved = true;
    mark(kTitleRow);
}

void Setup::say(uint8_t message) {
    if (message_ != message) mark(kMessageRow);
    message_ = message;
}

Setup::Action Setup::key(const KeyEvent& ev, char typed) {
    if (!up_ || !ev.down) return Action::None;
    if (editing_) return edit(ev, typed);
    const bool press = !ev.repeat;
    const uint8_t k = ev.key;
    if (k == key::Esc || k == key::PrintScreen || k == key::F3) {
        if (!press) return Action::None;  // a held Print Screen's repeats keep Set-Up up
        up_ = recovered_ = false;
        return Action::Leave;
    }
    say(kNone);
    switch (k) {
        case key::Up:
        case key::Down:
            mark(kFirstItem + item_);
            item_ = wrap(item_, k == key::Down, kItems);
            mark(kFirstItem + item_);
            return Action::None;
        case key::Left:
        case key::Right: step(k == key::Right); return Action::None;
        case key::Enter:
        case key::KpEnter:
            if (press && (item_ == kAnswerback || item_ == kClock)) edit_start();
            return Action::None;
        default: break;
    }
    if (!press) return Action::None;
    switch (typed) {
        case 'p':
        case 'P':  // terminal-setup "Three profiles": the edits stay in memory
            p_->active = wrap(p_->active, true, kProfiles);
            dirty_ = 0xFFFFFF;
            break;
        case 'r':
        case 'R':  // "Recall"
            p_->current() = builtin(p_->active);
            changed();
            dirty_ = 0xFFFFFF;
            break;
        case 's':
        case 'S': {  // "Saving"
            uint8_t record[kRecordBytes];
            store(*p_, record);
            if (board_->save(record)) {
                p_->unsaved = recovered_ = false;
                mark(kTitleRow);
                say(kSaved);
            } else {
                say(kSaveFailed);
            }
            break;
        }
        default: break;
    }
    return Action::None;
}

void Setup::step(bool forward) {
    Settings& s = p_->current();
    switch (item_) {
        case kRate: s.baud = rate_at(wrap(rate_index(s.baud), forward, kRateCount)); break;
        case kDataBits: s.data_bits = s.data_bits == 8 ? 7 : 8; break;
        case kParity: s.parity = static_cast<Parity>(wrap(static_cast<uint8_t>(s.parity), forward, 5)); break;
        case kStopBits: s.stop_bits = s.stop_bits == 2 ? 1 : 2; break;
        case kFlow: s.flow = static_cast<Flow>(wrap(static_cast<uint8_t>(s.flow), forward, 3)); break;
        case kDecoding: s.decoding = s.decoding == Decoding::Utf8 ? Decoding::SevenBit : Decoding::Utf8; break;
        case kLnm: s.lnm = !s.lnm; break;
        case kCrLf: s.cr_implies_lf = !s.cr_implies_lf; break;
        case kAutowrap: s.autowrap = !s.autowrap; break;
        case kLayout: s.layout = s.layout == Layout::Dec ? Layout::Xterm : Layout::Dec; break;
        case kBackspace: s.backspace_sends_bs = !s.backspace_sends_bs; break;
        case kLock: s.lock_at_start = !s.lock_at_start; break;
        case kEcho: s.local_echo = !s.local_echo; break;
        case kText: s.text_colour = next_colour(s.text_colour, forward, s.backdrop_colour); break;
        case kBackdrop: s.backdrop_colour = next_colour(s.backdrop_colour, forward, s.text_colour); break;
        case kStatus: s.status_line = static_cast<StatusLine>(wrap(static_cast<uint8_t>(s.status_line), forward, 3)); break;
        case kPowerUp: p_->power_up = wrap(p_->power_up, forward, kProfiles); break;
        default: return;  // the answerback and the clock are typed
    }
    changed();
    mark(kFirstItem + item_);
}

// terminal-setup "Editing the answerback", "Setting the clock". The answerback is a line: typing adds to
// its end and Backspace deletes. The clock is a fixed form, typed over: len_ is the cursor, from its first
// digit, and the text stays 16 characters.
void Setup::edit_start() {
    editing_ = true;
    if (item_ == kAnswerback) {
        strcpy(text_, p_->current().answerback);
        len_ = static_cast<uint8_t>(strlen(text_));
        say(kEditText);
    } else {
        DateTime now;
        if (board_->time(now)) {
            format_clock(now, text_);
        } else {
            copy_P(text_, kClockTemplate);
        }
        len_ = 0;
        say(kEditClock);
    }
    mark(kFirstItem + item_);
}

Setup::Action Setup::edit(const KeyEvent& ev, char typed) {
    const bool press = !ev.repeat;
    mark(kFirstItem + item_);
    switch (ev.key) {
        case key::PrintScreen:
        case key::F3:
            if (!press) return Action::None;
            editing_ = up_ = recovered_ = false;
            return Action::Leave;
        case key::Esc:
            if (press) {
                editing_ = false;
                say(kNone);
            }
            return Action::None;
        case key::Backspace:
            if (item_ == kClock) {
                len_ = clock_step(len_, false);
            } else if (len_) {
                text_[--len_] = 0;
            }
            return Action::None;
        case key::Left:
        case key::Right:
            if (item_ == kClock) len_ = clock_step(len_, ev.key == key::Right);
            return Action::None;
        case key::Enter:
        case key::KpEnter:
            if (!press) return Action::None;
            if (item_ == kAnswerback) {
                if (strcmp(text_, p_->current().answerback) != 0) {
                    strcpy(p_->current().answerback, text_);
                    changed();
                }
                editing_ = false;
                say(kNone);
                return Action::None;
            }
            {
                DateTime t;
                if (!parse_clock(text_, t)) {
                    say(kNotADate);  // the editor stays open, to correct it
                    return Action::None;
                }
                editing_ = false;
                say(board_->set_time(t) ? kClockSet : kClockFailed);
                mark(kTitleRow);
            }
            return Action::None;
        default: break;
    }
    if (item_ == kClock) {  // a digit replaces the one under the cursor; anything else, separators included, is ignored
        if (typed >= '0' && typed <= '9' && len_ < kClockText) {
            text_[len_] = typed;
            len_ = clock_step(len_, true);
        }
    } else if (typed >= 0x20 && typed <= 0x7E && len_ < kAnswerbackMax) {
        text_[len_++] = typed;
        text_[len_] = 0;
    }
    return Action::None;
}

void Setup::value(uint8_t item, char out[kAnswerbackMax + 1]) const {
    const Settings& s = p_->current();
    out[0] = 0;
    switch (item) {
        case kRate: decimal(s.baud, out); break;
        case kDataBits: decimal(s.data_bits, out); break;
        case kParity: copy_P(out, kParities[static_cast<uint8_t>(s.parity) % 5]); break;
        case kStopBits: decimal(s.stop_bits, out); break;
        case kFlow: copy_P(out, kFlows[static_cast<uint8_t>(s.flow) % 3]); break;
        case kDecoding: copy_P(out, kWords[s.decoding == Decoding::Utf8 ? kUtf8 : kSevenBit]); break;
        case kLnm: copy_P(out, kWords[s.lnm ? kOn : kOff]); break;
        case kCrLf: copy_P(out, kWords[s.cr_implies_lf ? kOn : kOff]); break;
        case kAutowrap: copy_P(out, kWords[s.autowrap ? kOn : kOff]); break;
        case kLayout: copy_P(out, kWords[s.layout == Layout::Dec ? kDec : kXterm]); break;
        case kBackspace: copy_P(out, kWords[s.backspace_sends_bs ? kBs : kDel]); break;
        case kLock: copy_P(out, kWords[s.lock_at_start ? kOn : kOff]); break;
        case kEcho: copy_P(out, kWords[s.local_echo ? kOn : kOff]); break;
        case kText:
        case kBackdrop: {
            const uint8_t c = (item == kText ? s.text_colour : s.backdrop_colour) & 15;
            decimal(c, out);
            const uint8_t n = static_cast<uint8_t>(strlen(out));
            out[n] = ' ';
            copy_P(out + n + 1, kColours[c]);
            break;
        }
        case kStatus: copy_P(out, kStatusLines[static_cast<uint8_t>(s.status_line) % 3]); break;
        case kAnswerback:
            if (s.answerback[0]) strcpy(out, s.answerback);
            else copy_P(out, kWords[kNoText]);
            break;
        case kPowerUp: strcpy(out, profile_name(p_->power_up)); break;
        case kClock: {
            DateTime now;
            if (board_->time(now)) format_clock(now, out);
            else copy_P(out, kWords[kNotKnown]);
            break;
        }
        default: break;
    }
}

void Setup::row(uint8_t r, uint8_t out[kCols]) const {
    memset(out, glyphs::kBlank, kCols);
    if (!p_) return;
    if (r == kTitleRow) {
        put_P(out, 1, kWords[kSetUp]);
        put(out, 8, profile_name(p_->active));
        if (p_->unsaved) out[12] = '*';
        put_P(out, 15, kWords[kFw]);
        put(out, 18, version_);
        DateTime now;
        if (board_->time(now)) {
            char t[kClockText + 1];
            format_clock(now, t);
            put(out, 35, t + 11);  // HH:MM
        } else {
            put_P(out, 35, kWords[kNoTime]);
        }
        for (uint8_t c = 33; c < 35; ++c) out[c] = glyphs::kBlank;  // a long version stops short of the time
        return;
    }
    if (r >= kFirstItem && r < kFirstItem + kItems) {
        const uint8_t item = static_cast<uint8_t>(r - kFirstItem);
        put_P(out, 1, kLabels[item]);
        char v[kAnswerbackMax + 1];
        if (editing_ && item == item_) put(out, kValueCol, text_);
        else {
            value(item, v);
            put(out, kValueCol, v);
        }
        if (item == item_)
            for (uint8_t c = 0; c < kCols; ++c) out[c] = static_cast<uint8_t>(out[c] | glyphs::kReverse);
        return;
    }
    if (r == kMessageRow) {
        put_P(out, 1, kMessages[message_ != kNone ? message_ : recovered_ ? kRecovered : kNone]);
        return;
    }
    if (r >= kHelpRow && r < kHelpRow + 3) put_P(out, 1, kHelp[r - kHelpRow]);
}

bool Setup::cursor(uint8_t& row, uint8_t& col) const {
    if (!up_ || !editing_) return false;
    row = static_cast<uint8_t>(kFirstItem + item_);
    col = static_cast<uint8_t>(kValueCol + len_ < kCols ? kValueCol + len_ : kCols - 1);
    return true;
}

}  // namespace term
