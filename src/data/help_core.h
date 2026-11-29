#pragma once
// Trợ giúp và hỗ trợ — XP's Windows Help, one pane (P-2026-11-29.42, screen_specs §17 XP-Help). Pure, host-tested:
// the page layout read line by line from the pages' blob (src/ui/help_pages.h, made by tools/helppages.py), what a
// click hits, the history (Quay lại / Tiến, 4 pages each, as Explorer), the scroll.
//
//   toolbar  (2, 22, 236×24): Quay lại (6, 26) + label (24, 27) · Tiến (84, 26) · rule x 106 · Mục lục (112, 26) + (130, 27)
//   page     (2, 46, 220×168) white, content from y 50 − scroll; scroll bar (222, 46, 16×168)
//   lines    title 20 (12B #003399 + rule #B9CBF5 at +16) · paragraph 13 · blank 8 · link 15 (□ 3×3 (9, +5), text (18))
#include <stdint.h>

namespace Help {

enum Kind : uint8_t { K_TITLE = 'T', K_PARA = 'P', K_BLANK = 'B', K_LINK = 'L' };
inline int heightOf(uint8_t k) { return k == K_TITLE ? 20 : k == K_PARA ? 13 : k == K_BLANK ? 8 : 15; }
constexpr int kViewY = 46, kViewH = 168, kPad = 4, kBarX = 222, kStep = 13, kHistory = 4;

// No member defaults (RAM template on the ESP8266): `View v{};`.
struct View {
    uint8_t page;
    int16_t scroll;                 // px from the top of the page
    uint8_t back[kHistory], nBack, fwd[kHistory], nFwd;
    int8_t hot;                     // the link line under the mouse (line index), −1 none
};

// One line of [blob] from [off]: its kind, its link target, where its text starts / ends; returns the next line.
// [Rd] reads one byte of the blob (flash on the device).
struct Line { uint8_t kind, target; uint16_t text, end; };
template <typename Rd>
inline uint16_t readLine(Rd rd, uint16_t off, Line& l) {
    l.kind = rd(off);
    uint16_t p = off + 1;
    l.target = 0xFF;
    if (l.kind == K_LINK) l.target = (uint8_t)(rd(p++) - 'A');
    l.text = p;
    while (rd(p) != '\n') p++;
    l.end = p;
    return (uint16_t)(p + 1);
}
template <typename Rd>
inline int pageHeight(Rd rd, uint16_t a, uint16_t b) {
    int h = 0;
    Line l;
    for (uint16_t o = a; o < b;) { o = readLine(rd, o, l); h += heightOf(l.kind); }
    return h;
}
inline int maxScroll(int height) {
    const int m = kPad + height + kPad - kViewH;
    return m > 0 ? m : 0;
}
// The line under screen y (index in the page, −1 none) and its kind / target.
template <typename Rd>
inline int lineAt(Rd rd, uint16_t a, uint16_t b, int scroll, int y, Line* out = nullptr) {
    if (y < kViewY || y >= kViewY + kViewH) return -1;
    int top = kViewY + kPad - scroll, i = 0;
    Line l;
    for (uint16_t o = a; o < b; i++) {
        const uint16_t next = readLine(rd, o, l);
        const int h = heightOf(l.kind);
        if (y >= top && y < top + h) { if (out) *out = l; return i; }
        top += h;
        o = next;
    }
    return -1;
}
// The link line under (x, y), −1 none (the text's own width: 7 px a character, from x 18; the box from x 9).
template <typename Rd>
inline int linkAt(Rd rd, uint16_t a, uint16_t b, int scroll, int x, int y, uint8_t& target) {
    if (x < 8 || x >= kBarX) return -1;
    Line l;
    const int i = lineAt(rd, a, b, scroll, y, &l);
    if (i < 0 || l.kind != K_LINK) return -1;
    int chars = 0;
    for (uint16_t p = l.text; p < l.end; p++) if ((rd(p) & 0xC0) != 0x80) chars++;
    if (x >= 18 + 7 * chars + 2) return -1;
    target = l.target;
    return i;
}

// ── history (as Explorer's Standard Buttons) ──
inline void push(uint8_t* st, uint8_t& n, uint8_t page) {
    if (n == kHistory) { for (int i = 1; i < kHistory; i++) st[i - 1] = st[i]; n--; }
    st[n++] = page;
}
inline View at(View v, uint8_t page) { v.page = page; v.scroll = 0; v.hot = -1; return v; }
inline View go(View v, uint8_t page) {
    if (page == v.page) return at(v, page);
    push(v.back, v.nBack, v.page);
    v.nFwd = 0;
    return at(v, page);
}
inline View goBack(View v) {
    if (!v.nBack) return v;
    const uint8_t to = v.back[--v.nBack];
    push(v.fwd, v.nFwd, v.page);
    return at(v, to);
}
inline View goForward(View v) {
    if (!v.nFwd) return v;
    const uint8_t to = v.fwd[--v.nFwd];
    push(v.back, v.nBack, v.page);
    return at(v, to);
}
inline View scrollBy(View v, int d, int height) {
    int s = v.scroll + d;
    const int m = maxScroll(height);
    if (s > m) s = m;
    if (s < 0) s = 0;
    v.scroll = (int16_t)s;
    return v;
}

// ── the scroll bar (222, 46, 16×168): ▲ / ▼ 16, the thumb ∝ the share shown ──
struct Thumb { int16_t y, h; };
inline Thumb thumb(int height, int scroll) {
    const int track = kViewH - 32, y0 = kViewY + 16, total = kPad + height + kPad;
    if (total <= kViewH) return {(int16_t)y0, (int16_t)track};
    int h = track * kViewH / total;
    if (h < 10) h = 10;
    const int m = maxScroll(height);
    return {(int16_t)(y0 + (track - h) * (scroll > m ? m : scroll) / m), (int16_t)h};
}

enum HitKind : uint8_t { HIT_NONE, HIT_BACK, HIT_FORWARD, HIT_CONTENTS, HIT_SCROLL, HIT_LINK };
struct Hit { uint8_t kind; int16_t value; };   // HIT_SCROLL: px; HIT_LINK: the page
template <typename Rd>
inline Hit hitAt(Rd rd, uint16_t a, uint16_t b, const View& v, int height, int x, int y) {
    Hit h{HIT_NONE, 0};
    if (y >= 22 && y < 45) {
        if (x >= 4 && x < 80) { if (v.nBack) h.kind = HIT_BACK; }
        else if (x >= 82 && x < 102) { if (v.nFwd) h.kind = HIT_FORWARD; }
        else if (x >= 110 && x < 182) h.kind = HIT_CONTENTS;
        return h;
    }
    if (x >= kBarX && x < kBarX + 16 && y >= kViewY && y < kViewY + kViewH) {
        const Thumb t = thumb(height, v.scroll);
        h.kind = HIT_SCROLL;
        if (y < kViewY + 16) h.value = -kStep;
        else if (y >= kViewY + kViewH - 16) h.value = kStep;
        else if (y < t.y) h.value = -(kViewH - kStep);
        else if (y >= t.y + t.h) h.value = kViewH - kStep;
        else h.kind = HIT_NONE;
        return h;
    }
    uint8_t target = 0;
    if (linkAt(rd, a, b, v.scroll, x, y, target) >= 0) { h.kind = HIT_LINK; h.value = target; }
    return h;
}

}  // namespace Help
