#include "term_screen.h"

#include <string.h>

#include "term_glyphs.h"

namespace term {

namespace {

inline uint8_t at_most(uint16_t v, uint8_t limit) { return v > limit ? limit : static_cast<uint8_t>(v); }

}  // namespace

void Screen::clear() {
    for (uint8_t r = 0; r < kRows; ++r) {
        order_[r] = r;
        blank(r);
    }
    row_ = col_ = 0;
    top_ = 0;
    bottom_ = last();
    pending_ = false;
    mark(0, last());
}

void Screen::reset() {
    clear();
    reverse_ = origin_ = insert_ = false;
    autowrap_ = true;
    // Stops at columns 9, 17, 25 and 33, counted from 1 ([RM] §4.8)
    memset(tabs_, 0, sizeof tabs_);
    for (uint8_t c = 8; c < kCols; c = static_cast<uint8_t>(c + 8)) tabs_[c / 8] = static_cast<uint8_t>(tabs_[c / 8] | 1u << (c % 8));
}

void Screen::set_rows(uint8_t rows) {
    rows = rows < kRows ? static_cast<uint8_t>(kRows - 1) : kRows;
    if (rows == rows_) return;
    rows_ = rows;
    clear();
}

void Screen::blank(uint8_t buffer_row) { memset(cells_[buffer_row], glyphs::kBlank, kCols); }

// The bit walks up the rows. A shift by a variable count is a loop on the AVR, one bit a turn, so shifting
// 1ul by each row in turn cost some 100 us for a whole screen, at every line feed (rev2-terminal task 7.3).
void Screen::mark(uint8_t first, uint8_t last) {
    uint32_t bit = 1ul << first;
    for (uint8_t r = first; r <= last; ++r, bit <<= 1) dirty_ |= bit;
}

void Screen::put(uint8_t glyph) {
    if (pending_) {
        pending_ = false;
        if (autowrap_) {
            col_ = 0;
            index();
        }
    }
    uint8_t* cells = at(row_);
    if (insert_) memmove(cells + col_ + 1, cells + col_, kCols - 1 - col_);  // IRM: the last cell is lost
    cells[col_] = static_cast<uint8_t>(reverse_ ? glyph | glyphs::kReverse : glyph);
    dirty_ |= 1ul << row_;
    if (col_ < kCols - 1) ++col_;
    else pending_ = autowrap_;  // without autowrap the next character overwrites this one
}

void Screen::put_wide(uint8_t left, uint8_t right) {
    if (col_ == kCols - 1 && !pending_) {
        if (!autowrap_) {
            put(left);
            return;
        }
        pending_ = true;  // the last column stays as it is
    }
    put(left);
    put(right);
}

void Screen::backspace() {
    pending_ = false;
    if (col_) --col_;
}

void Screen::carriage_return() {
    pending_ = false;
    col_ = 0;
}

void Screen::tab() {
    pending_ = false;
    while (col_ < kCols - 1) {
        ++col_;
        if (tabs_[col_ / 8] & 1u << (col_ % 8)) return;
    }
}

void Screen::set_tab() { tabs_[col_ / 8] = static_cast<uint8_t>(tabs_[col_ / 8] | 1u << (col_ % 8)); }

void Screen::clear_tab() { tabs_[col_ / 8] = static_cast<uint8_t>(tabs_[col_ / 8] & ~(1u << (col_ % 8))); }

void Screen::clear_tabs() { memset(tabs_, 0, sizeof tabs_); }

void Screen::index() {
    pending_ = false;
    if (row_ == bottom_) scroll_up(1);
    else if (row_ < last()) ++row_;
}

void Screen::reverse_index() {
    pending_ = false;
    if (row_ == top_) scroll_down(1);
    else if (row_) --row_;
}

void Screen::up(uint16_t n) {
    pending_ = false;
    const uint8_t stop = row_ >= top_ ? top_ : 0;
    row_ = row_ - stop > n ? static_cast<uint8_t>(row_ - n) : stop;
}

void Screen::down(uint16_t n) {
    pending_ = false;
    const uint8_t stop = row_ <= bottom_ ? bottom_ : last();
    row_ = stop - row_ > n ? static_cast<uint8_t>(row_ + n) : stop;
}

void Screen::left(uint16_t n) {
    pending_ = false;
    col_ = col_ > n ? static_cast<uint8_t>(col_ - n) : 0;
}

void Screen::right(uint16_t n) {
    pending_ = false;
    col_ = at_most(col_ + n, kCols - 1);
}

void Screen::set_column(uint16_t col) {
    pending_ = false;
    col_ = at_most(col, kCols - 1);
}

void Screen::set_row(uint16_t row) {
    pending_ = false;
    row_ = origin_ ? at_most(top_ + row, bottom_) : at_most(row, last());  // [RM] §4.6.13
}

void Screen::position(uint16_t row, uint16_t col) {
    set_row(row);
    set_column(col);
}

void Screen::set_origin(bool on) {
    origin_ = on;
    position(0, 0);
}

void Screen::restore(uint8_t row, uint8_t col, bool origin, bool pending) {
    row_ = at_most(row, last());
    col_ = at_most(col, kCols - 1);
    origin_ = origin;
    pending_ = pending;
}

void Screen::soft_reset() {
    insert_ = origin_ = autowrap_ = reverse_ = false;
    top_ = 0;
    bottom_ = last();
}

void Screen::align() {
    for (uint8_t r = 0; r < kRows; ++r) memset(cells_[r], 'E', kCols);
    top_ = 0;
    bottom_ = last();
    position(0, 0);
    mark(0, last());
}

bool Screen::set_margins(uint8_t top, uint8_t bottom) {
    if (top >= bottom || bottom >= rows_) return false;
    top_ = top;
    bottom_ = bottom;
    position(0, 0);  // as DEC's terminals and xterm do; [RM] §4.13 doesn't say
    return true;
}

void Screen::shift_up(uint8_t first, uint8_t last, uint8_t n) {
    const uint8_t height = static_cast<uint8_t>(last - first + 1);
    if (n > height) n = height;
    for (uint8_t k = 0; k < n; ++k) {
        const uint8_t gone = order_[first];
        memmove(&order_[first], &order_[first + 1], last - first);
        order_[last] = gone;
        blank(gone);
    }
    mark(first, last);
}

void Screen::shift_down(uint8_t first, uint8_t last, uint8_t n) {
    const uint8_t height = static_cast<uint8_t>(last - first + 1);
    if (n > height) n = height;
    for (uint8_t k = 0; k < n; ++k) {
        const uint8_t gone = order_[last];
        memmove(&order_[first + 1], &order_[first], last - first);
        order_[first] = gone;
        blank(gone);
    }
    mark(first, last);
}

void Screen::scroll_up(uint8_t n) { shift_up(top_, bottom_, n); }

void Screen::scroll_down(uint8_t n) { shift_down(top_, bottom_, n); }

void Screen::insert_chars(uint16_t n) {
    pending_ = false;
    const uint8_t k = at_most(n, static_cast<uint8_t>(kCols - col_));
    uint8_t* cells = at(row_);
    memmove(cells + col_ + k, cells + col_, kCols - col_ - k);
    memset(cells + col_, glyphs::kBlank, k);
    dirty_ |= 1ul << row_;
}

void Screen::delete_chars(uint16_t n) {
    pending_ = false;
    const uint8_t k = at_most(n, static_cast<uint8_t>(kCols - col_));
    uint8_t* cells = at(row_);
    memmove(cells + col_, cells + col_ + k, kCols - col_ - k);
    memset(cells + kCols - k, glyphs::kBlank, k);
    dirty_ |= 1ul << row_;
}

void Screen::erase_chars(uint16_t n) {
    memset(at(row_) + col_, glyphs::kBlank, at_most(n, static_cast<uint8_t>(kCols - col_)));
    dirty_ |= 1ul << row_;
}

void Screen::insert_lines(uint16_t n) {
    if (row_ < top_ || row_ > bottom_) return;  // [RM] §4.11: only inside the margins
    pending_ = false;
    shift_down(row_, bottom_, at_most(n, kRows));
    col_ = 0;
}

void Screen::delete_lines(uint16_t n) {
    if (row_ < top_ || row_ > bottom_) return;
    pending_ = false;
    shift_up(row_, bottom_, at_most(n, kRows));
    col_ = 0;
}

void Screen::erase_line(uint8_t how) {
    uint8_t* cells = at(row_);
    const uint8_t from = how == 0 ? col_ : 0, to = how == 1 ? static_cast<uint8_t>(col_ + 1) : kCols;
    memset(cells + from, glyphs::kBlank, to - from);
    dirty_ |= 1ul << row_;
}

void Screen::erase_display(uint8_t how) {
    erase_line(how);
    if (how != 1)
        for (uint8_t r = static_cast<uint8_t>(row_ + 1); r < rows_; ++r) blank(order_[r]);
    if (how != 0)
        for (uint8_t r = 0; r < row_; ++r) blank(order_[r]);
    mark(how == 0 ? row_ : 0, how == 1 ? row_ : last());
}

}  // namespace term
