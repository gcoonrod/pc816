// The host's screen: 40 columns of 24 rows, or 23 while the status line is on (terminal-emulation "The
// screen's size"; rev2-terminal design D2, rev2-terminal-setup design D2). Each cell's byte is its
// name-table byte: a glyph from term_glyphs.h, plus 0x80 when it shows in reverse, so the copy to VRAM
// needs no translation. Rows and columns count from 0 here; the control functions count from 1.
#pragma once

#include <stdint.h>

namespace term {

constexpr uint8_t kRows = 24, kCols = 40;  // kRows: the most rows there can be, and the cells kept

class Screen {
public:
    // Every cell blank and not reverse, the cursor home, full-screen margins, tab stops every 8th
    // column, autowrap on, the rendition normal, and every row dirty. The row count stays.
    void reset();

    // 23 or 24 rows. A change clears every cell, sets the margins to the whole screen and homes the
    // cursor, as DECCOLM does on a VT220 ([RM] §4.6.10); nothing else changes (terminal-emulation "A
    // change of size clears the screen"). Setting the count it already has changes nothing.
    void set_rows(uint8_t rows);
    uint8_t rows() const { return rows_; }

    const uint8_t* row(uint8_t r) const { return cells_[order_[r]]; }
    uint8_t cell(uint8_t r, uint8_t c) const { return row(r)[c]; }
    uint8_t cursor_row() const { return row_; }
    uint8_t cursor_col() const { return col_; }
    // The cursor is in the last column and the next character wraps first ([RM] §4.6).
    bool wrap_pending() const { return pending_; }

    // Rows whose cells changed since clear_dirty(): bit r for row r.
    uint32_t dirty() const { return dirty_; }
    void clear_dirty() { dirty_ = 0; }

    void set_autowrap(bool on) { autowrap_ = on; }
    bool autowrap() const { return autowrap_; }
    void set_reverse(bool on) { reverse_ = on; }  // characters written from now on show in reverse

    // Writes a glyph at the cursor in the current rendition and moves the cursor right (terminal-emulation
    // "Writing a character").
    void put(uint8_t glyph);
    // A character two cells wide (terminal-emulation "Character width follows the host"). If only the
    // last column is left, it goes on the next row with autowrap, as hosts expect, and without autowrap
    // only its left cell is written.
    void put_wide(uint8_t left, uint8_t right);

    void backspace();        // BS: left a column, stopping at column 0
    void carriage_return();  // CR
    void tab();              // HT: to the next tab stop, or the last column, without wrapping
    void set_tab();          // HTS: a stop at the cursor's column
    void clear_tab();        // TBC 0: the stop at the cursor's column
    void clear_tabs();       // TBC 3: every stop
    void index();            // IND and LF: down a row, scrolling the region at its bottom margin
    void reverse_index();    // RI: up a row, scrolling the region down at its top margin

    // Cursor movement (terminal-emulation "Cursor movement", "Origin mode"). Counts come from parameters,
    // which may be up to 9999, and a move stops at the screen's edge, or at a margin when the cursor
    // starts inside the margins.
    void up(uint16_t n);
    void down(uint16_t n);
    void left(uint16_t n);
    void right(uint16_t n);
    // CUP and HVP: row and column from 0, the row counted from the top margin in origin mode.
    void position(uint16_t row, uint16_t col);
    void set_column(uint16_t col);  // CHA, HPA
    void set_row(uint16_t row);     // VPA, counted as in position()
    void set_origin(bool on);       // DECOM; homes the cursor
    bool origin() const { return origin_; }
    // DECRC: the position, origin mode and pending wrap exactly as DECSC saw them.
    void restore(uint8_t row, uint8_t col, bool origin, bool pending);
    // DECSTBM, from 0: false, changing nothing, unless top < bottom < rows(). Homes the cursor.
    bool set_margins(uint8_t top, uint8_t bottom);
    // DECSTR's part ([RM] Table 4-10): replace mode, absolute origin, no autowrap, the full screen as the
    // region, normal rendition. The cursor and the text stay.
    void soft_reset();
    // DECALN ([RM] §4.19): every cell "E", not reverse; the full screen as the region; the cursor home.
    void align();

    // Moves the region between the margins up (or down) n rows, blanking the rows that come in. The
    // cursor doesn't move.
    void scroll_up(uint8_t n);
    void scroll_down(uint8_t n);
    uint8_t top() const { return top_; }
    uint8_t bottom() const { return bottom_; }

    // Editing and erasing (terminal-emulation "Insert and delete", "Insert mode", "Erasing"). Cells that
    // are inserted, erased or moved in are blank and not reverse.
    void insert_chars(uint16_t n);  // ICH
    void delete_chars(uint16_t n);  // DCH
    void erase_chars(uint16_t n);   // ECH
    void insert_lines(uint16_t n);  // IL: only inside the margins; homes the column
    void delete_lines(uint16_t n);  // DL: the same
    void erase_display(uint8_t how);  // ED: 0 from the cursor, 1 up to it, 2 all
    void erase_line(uint8_t how);     // EL: the same, on the cursor's row
    void set_insert(bool on) { insert_ = on; }  // IRM
    bool insert() const { return insert_; }

private:
    void blank(uint8_t buffer_row);
    void mark(uint8_t first, uint8_t last);
    // Moves rows first..last up (or down) n, blanking the rows that come in.
    void shift_up(uint8_t first, uint8_t last, uint8_t n);
    void shift_down(uint8_t first, uint8_t last, uint8_t n);
    uint8_t* at(uint8_t r) { return cells_[order_[r]]; }
    uint8_t last() const { return static_cast<uint8_t>(rows_ - 1); }
    void clear();  // every cell blank, rows in order, every row dirty

    uint8_t cells_[kRows][kCols];
    uint8_t order_[kRows];  // the cells_ row shown on each screen row: scrolling rotates this, not the cells
    uint32_t dirty_ = 0;
    uint8_t rows_ = kRows;
    uint8_t row_ = 0, col_ = 0;
    uint8_t top_ = 0, bottom_ = kRows - 1;
    uint8_t tabs_[(kCols + 7) / 8];  // bit c % 8 of byte c / 8: a stop at column c
    bool pending_ = false, autowrap_ = true, reverse_ = false, origin_ = false, insert_ = false;
};

}  // namespace term
