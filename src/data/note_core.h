#pragma once
// Ghi chú — XP Notepad, view only (P-2026-11-29.35, screen_specs §17 XP-Note): word wrap at 30 characters, fed one
// byte at a time so a note is never held whole in RAM; the scroll bar; the window's geometry. Pure, host-tested.
#include <stdint.h>
#include <string.h>

namespace NoteCore {

constexpr int kCols = 30, kRows = 13, kLineH = 13, kTextX = 5, kTextY = 43;
constexpr int kBarX = 222, kBarY = 40, kBarH = 173, kArrow = 16;

// The window as the user left it (main.cpp, RAM): the note shown ("" = none), its first line shown, the Mở box.
struct View {
    char file[24] = "";
    int16_t top = 0;
    bool open = false;
    int8_t sel = 0;   // the Mở box: the note picked (Notes::list order)
};

// Streaming word wrap (UTF-8, characters not bytes): push() every byte, end() once; [emit](const char* s, int len)
// gets each line (an empty line for a blank one). Words longer than a line break where they must.
template <typename Emit>
struct Wrap {
    explicit Wrap(Emit e) : emit(e) {}
    Emit emit;
    char line[4 * kCols + 4];
    char word[4 * kCols + 4];
    int lb = 0, lc = 0, wb = 0, wc = 0;   // bytes / characters in the line and the word

    void flushLine() { emit(line, lb); lb = lc = 0; }
    void putWord() {
        if (!wb) return;
        if (lc && lc + 1 + wc > kCols) flushLine();
        if (lc) { line[lb++] = ' '; lc++; }
        memcpy(line + lb, word, wb); lb += wb; lc += wc;
        wb = wc = 0;
    }
    void push(char ch) {
        const uint8_t b = (uint8_t)ch;
        if (ch == '\r') return;
        if (ch == '\n') { putWord(); flushLine(); return; }
        if (ch == ' ' || ch == '\t') { putWord(); return; }
        const bool lead = (b & 0xC0) != 0x80;
        if (lead && wc == kCols) {                       // a word as long as a line: break it here
            if (lc) flushLine();
            memcpy(line, word, wb); lb = wb; lc = wc; wb = wc = 0;
            flushLine();
        }
        if (wb < (int)sizeof(word) - 1) { word[wb++] = ch; if (lead) wc++; }
    }
    void end() { putWord(); if (lc) flushLine(); }
};
template <typename Emit> Wrap<Emit> wrap(Emit e) { return Wrap<Emit>(e); }

// Scroll bar (222, 40, 16×173): ▲ 16, track, ▼ 16; the thumb's height ∝ shown / total (≥ 10), its top for [top].
struct Thumb { int16_t y, h; };
inline Thumb thumb(int total, int top) {
    const int track = kBarH - 2 * kArrow;
    if (total <= kRows) return {(int16_t)(kBarY + kArrow), (int16_t)track};
    int h = track * kRows / total;
    if (h < 10) h = 10;
    const int range = total - kRows;
    const int y = kBarY + kArrow + (track - h) * (top > range ? range : top) / range;
    return {(int16_t)y, (int16_t)h};
}
inline int maxTop(int total) { return total > kRows ? total - kRows : 0; }
inline int clampTop(int top, int total) { return top < 0 ? 0 : top > maxTop(total) ? maxTop(total) : top; }

// What a click on the bar does to [top]: ▲ / ▼ one line, the track above / below the thumb one page.
inline int scrollClick(int x, int y, int top, int total) {
    if (x < kBarX || x >= kBarX + 16 || y < kBarY || y >= kBarY + kBarH) return top;
    if (y < kBarY + kArrow) return clampTop(top - 1, total);
    if (y >= kBarY + kBarH - kArrow) return clampTop(top + 1, total);
    const Thumb t = thumb(total, top);
    if (y < t.y) return clampTop(top - kRows, total);
    if (y >= t.y + t.h) return clampTop(top + kRows, total);
    return top;
}

// ── menu bar (2, 22, 236×18): Tệp (2, w 29) · Sửa (31, 29) · Định dạng (60, 71) · Xem (131, 29) · Trợ giúp (160, 64) ──
inline int menuAt(int x, int y) {
    if (y < 22 || y >= 39) return -1;
    static const uint8_t kX[5] = {2, 31, 60, 131, 160}, kW[5] = {29, 29, 71, 29, 64};
    for (int i = 0; i < 5; i++) if (x >= kX[i] && x < kX[i] + kW[i]) return i;
    return -1;
}

// ── the Mở box (12, 44, 216×150): list (18, 90, 204×56) rows 17 from y 92 (3 shown), Mở / Hủy ──
constexpr int kListRows = 3;
inline int listRowAt(int x, int y) {
    if (x < 19 || x >= 221 || y < 92 || y >= 92 + 17 * kListRows) return -1;
    return (y - 92) / 17;
}
inline bool inOpenBtn(int x, int y) { return x >= 104 && x < 160 && y >= 172 && y < 193; }
inline bool inCancelBtn(int x, int y) { return x >= 164 && x < 220 && y >= 172 && y < 193; }
// The first row shown so that [sel] is in sight.
inline int listTop(int sel, int n) {
    if (sel < kListRows) return 0;
    const int t = sel - kListRows + 1;
    return t > n - kListRows ? (n - kListRows > 0 ? n - kListRows : 0) : t;
}

// A project name → its file name part: [A-Za-z0-9._-] kept, others '_' (≤ 20 bytes).
inline void fileName(const char* project, char* out, size_t n) {
    size_t k = 0;
    for (const char* p = project ? project : ""; *p && k + 1 < n && k < 20; p++) {
        const char c = *p;
        const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' ||
                        c == '-' || c == '_';
        out[k++] = ok ? c : '_';
    }
    if (!k && n > 1) out[k++] = '_';
    out[k] = 0;
}

}  // namespace NoteCore
