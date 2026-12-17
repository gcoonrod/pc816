#include "term_parser.h"

namespace term {

namespace {

constexpr uint8_t kBel = 0x07, kCan = 0x18, kSub = 0x1A, kEsc = 0x1B, kDel = 0x7F;

inline bool c1(uint32_t c) { return c >= 0x80 && c < 0xA0; }

}  // namespace

void Parser::reset() {
    state_ = State::Ground;
    after_string_ = false;
    clear();
}

void Parser::clear() {
    for (uint16_t& p : params_) p = 0;
    count_ = inter_ = private_ = final_ = 0;
    too_many_ = extra_ = false;
    text_len_ = 0;
    text_[0] = 0;
}

void Parser::keep(uint32_t c) {
    if (text_len_ >= sizeof text_ - 1) {
        text_[sizeof text_ - 2] = '~';  // cut short
        return;
    }
    text_[text_len_++] = static_cast<char>(c < 0x80 ? c : '?');
    text_[text_len_] = 0;
}

Action Parser::collect(uint8_t c) {
    if (inter_) too_many_ = true;
    else inter_ = c;
    return Action::None;
}

void Parser::param_byte(uint8_t c) {
    if (!count_) count_ = 1;
    if (c == ';') {
        if (count_ < kMaxParams) ++count_;
        else extra_ = true;
        return;
    }
    if (extra_) return;
    uint16_t& p = params_[count_ - 1];
    const uint32_t v = p * 10u + (c - '0');
    p = static_cast<uint16_t>(v > kMaxParam ? kMaxParam : v);
}

Action Parser::feed(uint32_t c) {
    // The usual case first: text in the ground state. kError is printed too, as the error glyph.
    if (state_ == State::Ground) {
        if (c >= 0x20) return c == kDel || c1(c) ? Action::None : Action::Print;
        if (c != kEsc) return c == kCan || c == kSub ? Action::None : Action::Execute;
    }
    if (c == kDel || c1(c)) return Action::None;

    // Anywhere ([RM] Table 4-1)
    if (c == kCan || c == kSub) {
        state_ = State::Ground;
        after_string_ = false;
        return c == kSub ? Action::Error : Action::None;
    }
    if (c == kEsc) {
        after_string_ = state_ == State::String;  // it may be the start of ST
        if (!after_string_) clear();
        keep(c);
        state_ = State::Escape;
        return Action::None;
    }

    switch (state_) {
        case State::Ground: return Action::None;  // not reached

        case State::String:
            if (c == kBel && osc_) {
                state_ = State::Ground;
                return Action::Ignored;
            }
            if (c >= 0x20) keep(c);  // other C0 controls are ignored in a string
            return Action::None;

        case State::Escape:
            if (after_string_) {
                after_string_ = false;
                if (c == '\\') {  // ST ends the string
                    keep(c);
                    state_ = State::Ground;
                    return Action::Ignored;
                }
                clear();  // the string is abandoned, and this ESC starts a new sequence
                keep(kEsc);
            }
            if (c < 0x20) return Action::Execute;  // C0 controls act inside a sequence
            keep(c);
            if (c >= 0x80) {
                state_ = State::Ground;
                return Action::Ignored;
            }
            if (c <= 0x2F) {
                state_ = State::EscInter;
                return collect(static_cast<uint8_t>(c));
            }
            switch (c) {
                case '[': state_ = State::CsiEntry; return Action::None;
                case ']':
                    osc_ = true;
                    state_ = State::String;
                    return Action::None;
                case 'P':  // DCS
                case 'X':  // SOS
                case '^':  // PM
                case '_':  // APC
                    osc_ = false;
                    state_ = State::String;
                    return Action::None;
                default:
                    final_ = static_cast<uint8_t>(c);
                    state_ = State::Ground;
                    return Action::Esc;
            }

        case State::EscInter:
            if (c < 0x20) return Action::Execute;
            keep(c);
            if (c >= 0x80) {
                state_ = State::Ground;
                return Action::Ignored;
            }
            if (c <= 0x2F) return collect(static_cast<uint8_t>(c));
            final_ = static_cast<uint8_t>(c);
            state_ = State::Ground;
            return too_many_ ? Action::Ignored : Action::Esc;

        case State::CsiEntry:
        case State::CsiParam:
        case State::CsiInter:
        case State::CsiIgnore: {
            if (c < 0x20) return Action::Execute;
            keep(c);
            if (c >= 0x80) {  // a character no control sequence holds (kError included)
                state_ = State::CsiIgnore;
                return Action::None;
            }
            const uint8_t b = static_cast<uint8_t>(c);
            if (b >= 0x40) {  // the final byte
                final_ = b;
                const bool ignore = state_ == State::CsiIgnore || too_many_;
                state_ = State::Ground;
                return ignore ? Action::Ignored : Action::Csi;
            }
            if (state_ == State::CsiIgnore) return Action::None;
            if (b <= 0x2F) {  // an intermediate
                state_ = State::CsiInter;
                return collect(b);
            }
            if (state_ == State::CsiInter || b == ':') {  // a parameter byte after an intermediate, or a colon
                state_ = State::CsiIgnore;
                return Action::None;
            }
            if (b >= 0x3C) {  // a private marker: only before the parameters
                if (state_ == State::CsiEntry) private_ = b;
                state_ = state_ == State::CsiEntry ? State::CsiParam : State::CsiIgnore;
                return Action::None;
            }
            param_byte(b);
            state_ = State::CsiParam;
            return Action::None;
        }
    }
    return Action::None;
}

}  // namespace term
