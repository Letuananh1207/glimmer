// Help — Trợ giúp và hỗ trợ, XP's Windows Help in one pane (P-2026-11-29.42, screen_specs §17 XP-Help; sources
// XP-Help-Contents|Mines|Input.dc.html). A system program: one window, the page main.cpp keeps (mainHelp).
//
//   toolbar  (2, 22, 236×24) xpBody, rule xpDim y 45: Quay lại / Tiến (grey with no history) · Mục lục
//   page     (2, 46, 220×168) white, its lines read from flash (help_pages.h) as they are drawn, clipped to the page
//            through a viewport (Display::beginOffset); scroll bar (222, 46, 16×168)
//   link     □ 3×3 #0046D5 (9, +5) + text #0046D5 (18); under the mouse: underlined (and the hand cursor)
//
// Repaint-safe: no caches but the link lit; a new link under the mouse repaints only its line.

#include "channel.h"
#include "display.h"
#include "theme.h"
#include "xp.h"
#include "xp_core.h"
#include "help_core.h"
#include "help_pages.h"
#include "xp_icons.h"

namespace C = Theme::XP;
using namespace Help;

extern Help::View& mainHelp();

namespace {

constexpr uint16_t kTitle = 0x0193, kLink = 0x023A;   // #003399 #0046D5

struct P { char b[40]; explicit P(PGM_P s) { strncpy_P(b, s, sizeof(b)); b[sizeof(b) - 1] = 0; } };
#define F_(s) (P(PSTR(s)).b)

struct Rd { uint8_t operator()(uint16_t o) const { return pgm_read_byte(&kHelpText[o]); } };
uint16_t pageA(int p) { return pgm_read_word(&kHelpStart[p]); }
uint16_t pageB(int p) { return pgm_read_word(&kHelpStart[p + 1]); }

template <typename Run>
void runs(const Run* r, int n, const uint16_t* pal, int x0, int y0) {
    for (int k = 0; k < n; k++) {
        Run q; memcpy_P(&q, &r[k], sizeof(q));
        tft.fillRect(x0 + q.x, y0 + q.y, q.w, 1, pgm_read_word(&pal[q.c]));
    }
}
template <typename Run>
void runsFlip(const Run* r, int n, const uint16_t* pal, int x0, int y0, int w) {
    for (int k = 0; k < n; k++) {
        Run q; memcpy_P(&q, &r[k], sizeof(q));
        tft.fillRect(x0 + w - q.x - q.w, y0 + q.y, q.w, 1, pgm_read_word(&pal[q.c]));
    }
}
#define ICON(N, X, Y) runs(XpIcons::k##N##Runs, XpIcons::k##N##RunCount, XpIcons::k##N##Pal, (X), (Y))
#define ICON_FLIP(N, X, Y) runsFlip(XpIcons::k##N##Runs, XpIcons::k##N##RunCount, XpIcons::k##N##Pal, (X), (Y), 16)

void text(const char* t, int x, int y, uint16_t fg, uint16_t bg, const char* font = "JBMono-11") {
    Display::useFont(font);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(fg, bg);
    tft.drawString(t, x, y);
}

void toolbar(const View& v) {
    if (!Display::clipHits(2, 22, 236, 24)) return;
    tft.fillRect(2, 22, 236, 23, C::BODY);
    tft.drawFastHLine(2, 45, 236, C::DIM);
    const bool back = v.nBack > 0, fwd = v.nFwd > 0;
    if (back) ICON(ExpBack, 6, 26); else ICON_FLIP(ExpFwdOff, 6, 26);
    text(F_("Quay lại"), 24, 27, back ? C::BLACK : C::DIM, C::BODY);
    if (fwd) ICON_FLIP(ExpBack, 84, 26); else ICON(ExpFwdOff, 84, 26);
    tft.drawFastVLine(106, 25, 18, C::DIM);
    tft.drawFastVLine(107, 25, 18, C::WHITE);
    ICON(HelpHome, 112, 26);
    text(F_("Mục lục"), 130, 27, C::BLACK, C::BODY);
}

// One line at page y [y] (the viewport's coordinates: the page's top = 0).
void line(const Line& l, int y, bool hot) {
    char t[100];   // ≤ 30 characters, up to 3 bytes each
    int n = 0;
    for (uint16_t p = l.text; p < l.end && n < (int)sizeof(t) - 1; p++) t[n++] = (char)pgm_read_byte(&kHelpText[p]);
    t[n] = 0;
    if (l.kind == K_TITLE) {
        text(t, 8, y, kTitle, C::WHITE, "JBMono-12B");
        tft.drawFastHLine(8, y + 16, 206, C::DIVIDER);
    } else if (l.kind == K_PARA) {
        text(t, 8, y, C::BLACK, C::WHITE);
    } else if (l.kind == K_LINK) {
        tft.fillRect(8, y, 212, 15, C::WHITE);
        tft.fillRect(9, y + 5, 3, 3, kLink);
        text(t, 18, y, kLink, C::WHITE);
        if (hot) {
            int chars = 0;
            for (int i = 0; t[i]; i++) if ((t[i] & 0xC0) != 0x80) chars++;
            tft.drawFastHLine(18, y + 13, 7 * chars, kLink);
        }
    }
}

// The page's lines through a viewport clipped to (2, 46, 220×168); [only] = one line index (−1 = all).
void page(const View& v, int only) {
    if (!Display::clipHits(2, kViewY, 220, kViewH)) return;
    const Rd rd;
    const uint16_t a = pageA(v.page), b = pageB(v.page);
    Display::beginOffset(2, kViewY, 220, kViewH);
    if (only < 0) tft.fillRect(0, 0, 220, kViewH, C::WHITE);
    int y = kPad - v.scroll, i = 0;
    Line l;
    for (uint16_t o = a; o < b && y < kViewH; i++) {
        o = readLine(rd, o, l);
        const int h = heightOf(l.kind);
        // Only a line the clip touches (a cursor repaint: one or two lines — no font switch for the others).
        if (y + h > 0 && (only < 0 || only == i) && Display::clipHits(2, kViewY + y, 220, h)) line(l, y, i == v.hot);
        y += h;
    }
    Display::endOffset();
}

void scrollBar(const View& v) {
    const int h = pageHeight(Rd(), pageA(v.page), pageB(v.page));
    const Thumb t = thumb(h, v.scroll);
    XP::vScroll(kBarX, kViewY, kViewH, t.y, t.h);
}

}  // namespace

bool chHelpEnabled(const ChannelCtx&) { return true; }

void chHelpDraw(const ChannelCtx&) {
    const View& v = mainHelp();
    XP::window(F_("Trợ giúp và hỗ trợ"), XPCore::ICON_HELP, false);
    toolbar(v);
    page(v, -1);
    scrollBar(v);
}

// The page scrolled / another page: the page + its bar + the toolbar (no frame).
void chHelpPage() {
    const View& v = mainHelp();
    toolbar(v);
    page(v, -1);
    scrollBar(v);
}

// The mouse over a link: underline it (only its line repaints), XP's hand cursor (InputCore via mainHelpHand).
bool chHelpPointer(int x, int y) {
    View& v = mainHelp();
    uint8_t target = 0;
    const int8_t hot = x < 0 ? -1 : (int8_t)linkAt(Rd(), pageA(v.page), pageB(v.page), v.scroll, x, y, target);
    if (hot == v.hot) return false;
    const int8_t was = v.hot;
    v.hot = hot;
    if (was >= 0) page(v, was);
    if (hot >= 0) page(v, hot);
    return true;
}

// The pointer is on a link (the hand cursor).
bool chHelpOnLink(int x, int y) {
    const View& v = mainHelp();
    uint8_t target = 0;
    return linkAt(Rd(), pageA(v.page), pageB(v.page), v.scroll, x, y, target) >= 0;
}

int chHelpHeight() { const View& v = mainHelp(); return pageHeight(Rd(), pageA(v.page), pageB(v.page)); }
Help::Hit chHelpHit(int x, int y) {
    const View& v = mainHelp();
    return hitAt(Rd(), pageA(v.page), pageB(v.page), v, chHelpHeight(), x, y);
}
