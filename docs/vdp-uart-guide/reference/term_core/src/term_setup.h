// The Set-Up screen (terminal-setup; rev2-terminal-setup design D4). It edits the profiles in memory,
// draws its 24 rows on demand for the board's frame copy (design D1), and asks the board, through
// SetupBoard, for the time, to set the time, and to store the record.
#pragma once

#include <stdint.h>

#include "term_clock.h"
#include "term_profiles.h"
#include "term_scan.h"
#include "term_screen.h"

namespace term {

// The board's side. The tests fake it.
class SetupBoard {
public:
    virtual bool time(DateTime& now) = 0;                       // false: the time isn't known
    virtual bool set_time(const DateTime& t) = 0;               // false: the clock didn't take it
    virtual bool save(const uint8_t record[kRecordBytes]) = 0;  // false: the store didn't take it
};

class Setup {
public:
    enum class Action : uint8_t { None, Leave };
    // The screen: the title, a row per item, a message row and three rows of key help.
    static constexpr uint8_t kTitleRow = 0, kFirstItem = 1, kMessageRow = 20, kHelpRow = 21, kValueCol = 20;
    enum Item : uint8_t {
        kRate, kDataBits, kParity, kStopBits, kFlow, kDecoding, kLnm, kCrLf, kAutowrap, kLayout, kBackspace,
        kLock, kEcho, kText, kBackdrop, kStatus, kAnswerback, kPowerUp, kClock, kItems
    };

    // Opens on the active profile. `version` is shown in the title; `recovered` says the built-in
    // profiles are in use (terminal-setup "Recovery at power-up") until S.
    void open(Profiles& p, SetupBoard& board, const char* version, bool recovered = false);
    bool up() const { return up_; }
    // A key event, and the character Terminal::typed gave for it.
    Action key(const KeyEvent& ev, char typed);
    // On leaving: the settings the terminal ran when Set-Up opened, for Terminal::apply. The new ones are
    // the profiles' current().
    const Settings& before() const { return before_; }

    // The VDP rows to draw again (bit n, row n), and their 40 glyph bytes.
    uint32_t dirty() const { return dirty_; }
    void clear_dirty() { dirty_ = 0; }
    void time_changed();  // the board's time() would now give another minute
    void row(uint8_t r, uint8_t out[kCols]) const;
    bool cursor(uint8_t& row, uint8_t& col) const;  // the line editor's cursor, while it's open
    uint8_t item() const { return item_; }

private:
    void step(bool forward);
    void edit_start();
    Action edit(const KeyEvent& ev, char typed);
    void value(uint8_t item, char out[kAnswerbackMax + 1]) const;
    void changed();
    void say(uint8_t message);
    void mark(uint8_t row) { dirty_ |= 1ul << row; }

    Profiles* p_ = nullptr;
    SetupBoard* board_ = nullptr;
    const char* version_ = "";
    Settings before_{};
    uint32_t dirty_ = 0;
    uint8_t item_ = 0, message_ = 0, len_ = 0;
    bool up_ = false, editing_ = false, recovered_ = false;
    char text_[kAnswerbackMax + 1] = {};  // the line editor's text
};

}  // namespace term
