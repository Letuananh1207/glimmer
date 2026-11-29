#pragma once
// XP's Search Results (P-2026-11-29.45, screen_specs §17 XP-Run "Kết quả tìm kiếm", source/XP-Search|XP-Search-Results|
// XP-Search-None.dc.html, token themeXP.run.search). Pure, host-tested; drawn by ch_search.cpp, kept by main.cpp (on
// the heap only while the window is open).
//
//   "Tất cả hoặc một phần tên tệp:" (8, 26); field (8, 41, 166×18); Tìm (180, 40, 52×21) default (Enter)
//   list   field (6, 64, 228×132): head Tên (12, 66) | Trong thư mục (118, 66), rule x 112; rows 18 tall from y 83 —
//          icon 16 (10, +1), name (30, +2), folder (118, +2); lit xpSelect; > 6 rows → the scroll bar as Explorer
//   status "<N> tệp được tìm thấy" · "Kết quả"; before a search: empty; none: "Đã tìm xong" and in the list
//          "Đã tìm xong. Không có" / "kết quả để hiện." xpLabel TC (120, 100 / 114)
//
// A search: a part of the name, no case, no Vietnamese marks; in Ảnh của tôi (your photos + samples), Thùng rác,
// Ghi chú (/notes), the installed programs — in that order (main.cpp fills the hits). Double click / Enter on a row
// opens it as Explorer would.
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "textfield_core.h"
#include "utf8.h"

namespace SearchCore {

constexpr int kFieldX = 8, kFieldY = 41, kFieldW = 166, kFieldH = 18;
constexpr int kFindX = 180, kFindY = 40, kFindW = 52, kFindH = 21;
constexpr int kListX = 6, kListY = 64, kListW = 228, kListH = 132;
constexpr int kRowY = 83, kRowH = 18, kRows = 6;
constexpr int kSbX = 216, kSbY = 82, kSbH = 113;   // the scroll bar inside the list (more than 6 rows)
constexpr int kCols = (kFieldW - 6) / TextField::kCharW;   // 22 letters in view
constexpr int kMaxHits = 24;

enum Kind : uint8_t { K_PHOTO, K_TRASH, K_NOTE, K_PROG };
struct Hit { uint8_t kind, idx; char name[24]; };   // idx: photo index / bin row / program; name as shown

struct State {
    TextField::Field f;
    Hit hits[kMaxHits];
    uint8_t n;
    int8_t sel;        // the row selected (−1 none)
    uint8_t top;       // first row shown
    bool done;         // a search ran (the status bar / "Không có kết quả")
    bool list;         // the list has the focus (else the field)
    int8_t hot;        // Tìm under the mouse (XP's hot ring): 1, else −1
};

inline void reset(State& s) {
    TextField::clear(s.f);
    s.n = 0;
    s.sel = -1;
    s.top = 0;
    s.done = false;
    s.list = false;
    s.hot = -1;
}

// [name] holds [query] (a part of it, no case, no marks). An empty query takes everything (XP: all files).
inline bool matches(const char* name, const char* query) {
    char fn[48], fq[TextField::kBytes];
    Utf8::fold(name, fn, sizeof(fn));
    Utf8::fold(query, fq, sizeof(fq));
    return !*fq || strstr(fn, fq) != nullptr;
}
// A new search: the hits go.
inline void begin(State& s) { s.n = 0; s.sel = -1; s.top = 0; s.done = true; }
// One more hit (dropped when full).
inline bool add(State& s, uint8_t kind, uint8_t idx, const char* name) {
    if (s.n >= kMaxHits) return false;
    Hit& h = s.hits[s.n++];
    h.kind = kind;
    h.idx = idx;
    Utf8::copy(h.name, sizeof(h.name), name);
    return true;
}

inline bool scrolls(const State& s) { return s.n > kRows; }
inline int rowW(const State& s) { return scrolls(s) ? kSbX - 7 : 226; }   // the lit band (7, y, w, 18)
// Keep row [sel] in view.
inline void show(State& s) {
    if (s.sel < 0) return;
    if (s.sel < s.top) s.top = (uint8_t)s.sel;
    if (s.sel >= s.top + kRows) s.top = (uint8_t)(s.sel - kRows + 1);
}
inline void scrollBy(State& s, int d) {
    const int maxTop = s.n > kRows ? s.n - kRows : 0;
    int t = s.top + d;
    if (t < 0) t = 0;
    if (t > maxTop) t = maxTop;
    s.top = (uint8_t)t;
}
// The scroll bar's thumb (y, h) for the rows shown.
inline void thumb(const State& s, int& y, int& h) {
    const int track = kSbH - 32;
    h = s.n ? track * kRows / s.n : track;
    if (h < 8) h = 8;
    const int maxTop = s.n > kRows ? s.n - kRows : 1;
    y = kSbY + 16 + (track - h) * s.top / maxTop;
}

enum HitAt : int8_t { H_NONE = -1, H_FIELD, H_FIND, H_SB_UP, H_SB_DOWN, H_SB_PAGE_UP, H_SB_PAGE_DOWN, H_LIST, H_ROW = 16 };
inline bool in(int x, int y, int rx, int ry, int rw, int rh) { return x >= rx && x < rx + rw && y >= ry && y < ry + rh; }
inline int hitAt(const State& s, int x, int y) {
    if (in(x, y, kFieldX, kFieldY, kFieldW, kFieldH)) return H_FIELD;
    if (in(x, y, kFindX, kFindY, kFindW, kFindH)) return H_FIND;
    if (scrolls(s) && in(x, y, kSbX, kSbY, 16, kSbH)) {
        if (y < kSbY + 16) return H_SB_UP;
        if (y >= kSbY + kSbH - 16) return H_SB_DOWN;
        int ty, th;
        thumb(s, ty, th);
        return y < ty ? H_SB_PAGE_UP : y >= ty + th ? H_SB_PAGE_DOWN : H_LIST;
    }
    if (in(x, y, kListX + 1, kRowY, rowW(s), kRowH * kRows)) {
        const int r = s.top + (y - kRowY) / kRowH;
        return r < s.n ? H_ROW + r : H_LIST;
    }
    return in(x, y, kListX, kListY, kListW, kListH) ? H_LIST : H_NONE;
}

// What a click / key asks of main.cpp.
enum Do : uint8_t { DO_NONE, DO_FIELD, DO_LIST, DO_FIND, DO_OPEN };
inline Do click(State& s, int x, int y, bool dbl) {
    const int h = hitAt(s, x, y);
    if (h >= H_ROW) {
        const int r = h - H_ROW;
        const bool was = s.sel == r && s.list;
        s.sel = (int8_t)r;
        s.list = true;
        if (dbl) return DO_OPEN;
        return was ? DO_NONE : DO_LIST;
    }
    switch (h) {
        case H_FIELD: {
            const bool wasList = s.list;
            s.list = false;
            TextField::clickAt(s.f, x - kFieldX - 3);
            return wasList ? DO_LIST : DO_FIELD;   // the caret moves from the list to the field
        }
        case H_FIND: return DO_FIND;
        case H_SB_UP:        scrollBy(s, -1); return DO_LIST;
        case H_SB_DOWN:      scrollBy(s, 1); return DO_LIST;
        case H_SB_PAGE_UP:   scrollBy(s, -kRows); return DO_LIST;
        case H_SB_PAGE_DOWN: scrollBy(s, kRows); return DO_LIST;
        default: return DO_NONE;
    }
}
// Keys (InputCore::Key numbers, as RunCore::K).
inline Do key(State& s, uint8_t k) {
    enum { TAB = 1, ENTER, ESC, UP, DOWN, LEFT, RIGHT, F4, DEL, BACK };
    if (k == TAB) {   // XP: the focus goes between the box and the list (the list only with rows)
        if (!s.list && !s.n) return DO_NONE;
        s.list = !s.list;
        if (s.list && s.sel < 0) s.sel = 0;
        show(s);
        return DO_LIST;
    }
    if (k == ENTER) return s.list && s.sel >= 0 ? DO_OPEN : DO_FIND;
    if (s.list) {
        if (!s.n) return DO_NONE;
        if (k == DOWN) s.sel = (int8_t)(s.sel + 1 < s.n ? s.sel + 1 : s.n - 1);
        else if (k == UP) s.sel = (int8_t)(s.sel > 0 ? s.sel - 1 : 0);
        else return DO_NONE;
        show(s);
        return DO_LIST;
    }
    bool ch = false;
    if (k == LEFT) ch = TextField::left(s.f);
    else if (k == RIGHT) ch = TextField::right(s.f);
    else if (k == BACK) ch = TextField::backspace(s.f);
    else if (k == DEL) ch = TextField::del(s.f);
    else if (k == DOWN && s.n) { s.list = true; if (s.sel < 0) s.sel = 0; show(s); return DO_LIST; }
    if (!ch) return DO_NONE;
    TextField::scroll(s.f, kCols);
    return DO_FIELD;
}
inline Do text(State& s, const char* b, int n) {
    const bool was = s.list;   // XP: typing goes to the box
    s.list = false;
    const bool ch = TextField::insert(s.f, b, n);
    TextField::scroll(s.f, kCols);
    return was ? DO_LIST : ch ? DO_FIELD : DO_NONE;
}

}  // namespace SearchCore
