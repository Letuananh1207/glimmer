#pragma once
// XP's one-line edit box (P-2026-11-29.45, screen_specs §17 XP-Run "Ô chữ"): the text typed on the app's keyboard
// (text datagram 'G' 'T', R-DK-34) goes into the box that has the caret. Pure, host-tested; drawn by xp_run.cpp /
// ch_search.cpp.
//
//   ≤ 32 letters (UTF-8, never a letter cut); the caret sits between letters; ← → move it, Backspace / Delete drop the
//   letter before / after it. All selected (the Run box opens so, XP): typing replaces it, Backspace / Delete clear it,
//   ← → only drop the selection (caret at the start / end, as XP).
//   The box shows [cols] letters from [off]: it scrolls sideways so the caret is always in view.
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "utf8.h"

namespace TextField {

constexpr int kMaxChars = 32;
constexpr int kBytes = 3 * kMaxChars + 1;   // every letter up to 3 bytes (Vietnamese) + NUL
constexpr int kCharW = 7;                   // JBMono-11's advance (monospace)

struct Field {
    char s[kBytes];
    uint8_t len;        // bytes
    uint8_t cur;        // caret, a byte index on a letter boundary
    uint8_t off;        // first letter shown
    bool all;           // everything selected
};

inline void clear(Field& f) { f.s[0] = 0; f.len = f.cur = f.off = 0; f.all = false; }

// [t] in the box (cut to kMaxChars letters), the caret at its end; [select] = all selected.
inline void set(Field& f, const char* t, bool select) {
    clear(f);
    size_t n = 0, chars = 0;
    while (t && t[n] && (int)n < kBytes - 1) {
        size_t k = 1;
        while (t[n + k] && Utf8::isCont(t[n + k])) k++;
        if ((int)chars >= kMaxChars || (int)(n + k) > kBytes - 1) break;
        n += k;
        chars++;
    }
    memcpy(f.s, t, n);
    f.s[n] = 0;
    f.len = (uint8_t)n;
    f.cur = (uint8_t)n;
    f.all = select && n > 0;
}

// Letters before byte [b].
inline int charsBefore(const Field& f, int b) {
    int n = 0;
    for (int i = 0; i < b && i < f.len; i++) if (!Utf8::isCont(f.s[i])) n++;
    return n;
}
inline int chars(const Field& f) { return charsBefore(f, f.len); }
// Byte index of letter [c] (clamped to the end).
inline int byteOf(const Field& f, int c) {
    int i = 0;
    for (int n = 0; i < f.len; i++) {
        if (Utf8::isCont(f.s[i])) continue;
        if (n++ == c) return i;
    }
    return f.len;
}

// Keep the caret in view of a box [cols] letters wide.
inline void scroll(Field& f, int cols) {
    if (cols < 1) cols = 1;
    const int c = charsBefore(f, f.cur);
    if (c < f.off) f.off = (uint8_t)c;
    if (c > f.off + cols) f.off = (uint8_t)(c - cols);
    const int total = chars(f);
    if (f.off > 0 && total - f.off < cols) f.off = (uint8_t)(total > cols ? total - cols : 0);
}

inline void dropAll(Field& f) {
    if (!f.all) return;
    clear(f);
}

// Typed [b] ([n] bytes, whole letters): in at the caret; letters past kMaxChars are dropped (XP beeps). True = changed.
inline bool insert(Field& f, const char* b, int n) {
    bool changed = f.all;
    dropAll(f);
    int have = chars(f);
    for (int i = 0; i < n;) {
        int k = 1;
        while (i + k < n && Utf8::isCont(b[i + k])) k++;
        if (have >= kMaxChars || f.len + k > kBytes - 1) break;
        memmove(f.s + f.cur + k, f.s + f.cur, (size_t)(f.len - f.cur + 1));
        memcpy(f.s + f.cur, b + i, (size_t)k);
        f.len = (uint8_t)(f.len + k);
        f.cur = (uint8_t)(f.cur + k);
        have++;
        i += k;
        changed = true;
    }
    return changed;
}

inline bool backspace(Field& f) {
    if (f.all) { clear(f); return true; }
    if (!f.cur) return false;
    const int p = (int)Utf8::prevChar(f.s, f.cur);
    memmove(f.s + p, f.s + f.cur, (size_t)(f.len - f.cur + 1));
    f.len = (uint8_t)(f.len - (f.cur - p));
    f.cur = (uint8_t)p;
    return true;
}

inline bool del(Field& f) {
    if (f.all) { clear(f); return true; }
    if (f.cur >= f.len) return false;
    int k = 1;
    while (f.cur + k < f.len && Utf8::isCont(f.s[f.cur + k])) k++;
    memmove(f.s + f.cur, f.s + f.cur + k, (size_t)(f.len - f.cur - k + 1));
    f.len = (uint8_t)(f.len - k);
    return true;
}

// ← / → (XP: with everything selected the selection goes, the caret to that end).
inline bool left(Field& f) {
    if (f.all) { f.all = false; f.cur = 0; return true; }
    if (!f.cur) return false;
    f.cur = (uint8_t)Utf8::prevChar(f.s, f.cur);
    return true;
}
inline bool right(Field& f) {
    if (f.all) { f.all = false; f.cur = f.len; return true; }
    if (f.cur >= f.len) return false;
    f.cur++;
    while (f.cur < f.len && Utf8::isCont(f.s[f.cur])) f.cur++;
    return true;
}

// A click at [px] px from the text's left edge: the caret to the nearest letter boundary, the selection goes.
inline void clickAt(Field& f, int px) {
    f.all = false;
    int c = f.off + (px + kCharW / 2) / kCharW;
    if (c < f.off) c = f.off;
    f.cur = (uint8_t)byteOf(f, c);
}

// The bytes shown in a box [cols] letters wide: [from, to).
inline void shown(const Field& f, int cols, int& from, int& to) {
    from = byteOf(f, f.off);
    to = byteOf(f, f.off + cols);
}
// The caret's x from the text's left edge.
inline int caretX(const Field& f) { return (charsBefore(f, f.cur) - f.off) * kCharW; }

}  // namespace TextField
