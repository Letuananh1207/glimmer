// FreeCell — XP's FreeCell (P-2026-11-29.41, screen_specs §17 XP-FreeCell; sources XP-FC-New|Play|EmptyCol|Win|Lost|
// Menu.dc.html; skill Giải trí `fun`). The device keeps the game (freecell_core.h, main.cpp g_fc); this draws it.
//
//   window      "FreeCell #<ván>", XP's menu bar Trò chơi · Trợ giúp + "Còn lại: N" TR (232, 24); felt #008000
//               (2, 40, 236×174), no status bar
//   top row     y 44: free cells k 0–3, foundations k 4–7 at x 4 + 29k (empty = a #004000 outline)
//   columns     from y 90, 12 px apart (a long column closer); cards 28×38 as Xếp bài's, selected = inverted
//   boxes       XP's box (18, 60, 204×110): Chuyển tới cột trống (Cả dãy / Một lá), win, no move left (Có / Không)
//
// A move repaints only the piles that changed (+ Còn lại); repaint-safe (clipped).

#include "channel.h"
#include "display.h"
#include "theme.h"
#include "xp.h"
#include "xp_core.h"
#include "drop_core.h"
#include "freecell_core.h"
#include "xp_icons.h"

namespace C = Theme::XP;
using namespace FreeCell;

extern FreeCell::Game& mainFreeCell();

namespace {

constexpr uint16_t kFelt = 0x0400, kEmpty = 0x0200;                    // #008000 #004000
constexpr uint16_t kRed = 0xC125, kCyan = 0x071C;                      // #C1272D #00E0E0
const char kBar[] PROGMEM = "Trò chơi|Trợ giúp";

struct P { char b[40]; explicit P(PGM_P s) { strncpy_P(b, s, sizeof(b)); b[sizeof(b) - 1] = 0; } };
#define F_(s) (P(PSTR(s)).b)

struct Seen { uint8_t size[P_COUNT]; int8_t top[P_COUNT]; int8_t sel; int8_t left; };   // top: a card 0..51 or −1
Seen s_seen;
int8_t s_hot = -1;   // the box's second button under the mouse

template <typename Run>
void mono(const Run* r, int n, int x0, int y0, uint16_t c) {
    for (int k = 0; k < n; k++) {
        Run q;
        memcpy_P(&q, &r[k], sizeof(q));
        tft.fillRect(x0 + q.x, y0 + q.y, q.w, 1, c);
    }
}
#define MONO(N, X, Y, C) mono(XpIcons::k##N##Runs, XpIcons::k##N##RunCount, (X), (Y), (C))

void suitSmall(int s, int x, int y, uint16_t c) {
    if (s == 0) MONO(Spade7, x, y, c);
    else if (s == 1) MONO(Heart7, x, y, c);
    else if (s == 2) MONO(Club7, x, y, c);
    else MONO(Diamond7, x, y, c);
}
void suitBig(int s, int x, int y, uint16_t c) {
    if (s == 0) MONO(Spade14, x, y, c);
    else if (s == 1) MONO(Heart14, x, y, c);
    else if (s == 2) MONO(Club14, x, y, c);
    else MONO(Diamond14, x, y, c);
}

// A card's top [h] rows (38 = whole): black edge with cut corners, white (black when selected).
void face(int x, int y, uint8_t c, bool sel, int h) {
    if (!Display::clipHits(x, y, kCardW, h)) return;
    const uint16_t paper = sel ? C::BLACK : C::WHITE;
    const uint16_t ink = red(c) ? (sel ? kCyan : kRed) : (sel ? C::WHITE : C::BLACK);
    tft.fillRect(x + 1, y, kCardW - 2, 1, C::BLACK);
    tft.fillRect(x, y + 1, 1, h - 1, C::BLACK);
    tft.fillRect(x + kCardW - 1, y + 1, 1, h - 1, C::BLACK);
    if (h >= kCardH) tft.fillRect(x + 1, y + kCardH - 1, kCardW - 2, 1, C::BLACK);
    tft.fillRect(x + 1, y + 1, kCardW - 2, h >= kCardH ? kCardH - 2 : h - 1, paper);
    char r[3];
    const int k = rank(c);
    if (k == 1) strcpy(r, "A");
    else if (k == 11) strcpy(r, "J");
    else if (k == 12) strcpy(r, "Q");
    else if (k == 13) strcpy(r, "K");
    else snprintf(r, sizeof(r), "%d", k);
    Display::useFont("JBMono-12B");
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(ink, paper);
    tft.drawString(r, x + 2, y + 1);
    suitSmall(suit(c), x + 20, y + 3, ink);
    if (h >= kCardH) suitBig(suit(c), x + 7, y + 19, ink);
}

void emptySlot(int x, int y) {
    tft.fillRect(x, y, kCardW, kCardH, kFelt);
    tft.drawRect(x, y, kCardW, kCardH, kEmpty);
}

void paintTop(const Game& g, int p) {   // a free cell / foundation
    const int x = pileX(p);
    if (!Display::clipHits(x, kTopY, kCardW, kCardH)) return;
    if (!size(g, p)) { emptySlot(x, kTopY); return; }
    face(x, kTopY, (uint8_t)top(g, p), g.sel == p, kCardH);
}

void paintColumn(const Game& g, int p) {
    const int x = pileX(p), n = size(g, p);
    if (!Display::clipHits(x, kColY, kCardW, 214 - kColY)) return;
    tft.fillRect(x, kColY, kCardW, 214 - kColY, kFelt);
    if (!n) { tft.drawRect(x, kColY, kCardW, kCardH, kEmpty); return; }
    for (int i = 0; i < n; i++) {
        const int y = cardY(g, p, i), h = i == n - 1 ? kCardH : cardY(g, p, i + 1) - y;
        face(x, y, at(g.t, p, i), g.sel == p && i == n - 1, h);
    }
}

void paintPile(const Game& g, int p) {
    if (isCol(p)) paintColumn(g, p);
    else paintTop(g, p);
}

// "Còn lại: N" right of the menu bar.
void paintLeft(const Game& g) {
    if (!Display::clipHits(140, 22, 98, 17)) return;
    tft.fillRect(140, 22, 98, 17, C::BODY);
    char t[20];
    snprintf_P(t, sizeof(t), PSTR("Còn lại: %d"), left(g));
    Display::useFont("JBMono-11");
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(C::BLACK, C::BODY);
    tft.drawString(t, 232, 24);
}

void boxButtons(const Game& g) {
    const bool empty = g.box == BOX_EMPTY_COL;
    XP::pushButton(58, 140, 56, 21, empty ? F_("Cả dãy") : F_("Có"), XP::BTN_HOT);   // the default button
    XP::pushButton(126, 140, 56, 21, empty ? F_("Một lá") : F_("Không"), s_hot == 2 ? XP::BTN_HOT : XP::BTN_UP);
}

void box(const Game& g) {
    if (!Display::clipHits(18, 60, 204, 110)) return;
    tft.fillRect(18, 60, 204, 110, C::FRAME);
    static const uint16_t kBand[4] PROGMEM = {0x3CBF, 0x2C1E, 0x1B5D, 0x0ADB};
    for (int i = 0; i < 4; i++) tft.fillRect(18, 60 + 5 * i, 204, 5, pgm_read_word(&kBand[i]));
    tft.fillRect(20, 80, 200, 88, C::BODY);
    Display::useFont("JBMono-12B");
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(C::WHITE, 0x2C1E);
    tft.drawString(g.box == BOX_EMPTY_COL ? F_("Chuyển tới cột trống") : F_("FreeCell"), 24, 63);
    tft.fillRect(204, 63, 14, 14, C::CLOSE);
    for (int i = 0; i < 8; i++) {
        tft.drawPixel(207 + i, 66 + i, C::WHITE);
        tft.drawPixel(214 - i, 66 + i, C::WHITE);
    }
    XP::drawColorIcon(XPCore::ICON_FREECELL, 28, 90, 2);
    Display::useFont("JBMono-11");
    tft.setTextColor(C::BLACK, C::BODY);
    if (g.box == BOX_EMPTY_COL) {
        tft.drawString(F_("Chuyển cả dãy"), 68, 89);
        tft.drawString(F_("hay chỉ một lá?"), 68, 103);
    } else if (g.box == BOX_WIN) {
        tft.drawString(F_("Chúc mừng, bạn thắng!"), 68, 89);
        tft.drawString(F_("Chơi ván khác?"), 68, 103);
    } else {
        tft.drawString(F_("Hết nước đi."), 68, 89);
        tft.drawString(F_("Chơi lại ván này?"), 68, 103);
    }
    boxButtons(g);
}

void remember(const Game& g) {
    for (int p = 0; p < P_COUNT; p++) { s_seen.size[p] = (uint8_t)size(g, p); s_seen.top[p] = (int8_t)top(g, p); }
    s_seen.sel = g.sel;
    s_seen.left = (int8_t)left(g);
}

}  // namespace

bool chFreeCellEnabled(const ChannelCtx&) { return true; }

void chFreeCellDraw(const ChannelCtx&) {
    const Game& g = mainFreeCell();
    snprintf_P(XPCore::freecellTitle(), 20, PSTR("FreeCell #%u"), (unsigned)g.number);
    XP::window(XPCore::freecellTitle(), XPCore::ICON_FREECELL, false);
    const Drop::Bar bar = Drop::barOf(XPCore::PROG_FREECELL);
    XP::menuBar(kBar, bar.chars, bar.n, -1);
    paintLeft(g);
    if (Display::clipHits(2, 40, 236, 174)) tft.fillRect(2, 40, 236, 174, kFelt);
    for (int p = 0; p < P_COUNT; p++) paintPile(g, p);
    if (g.box) box(g);
    if (!Display::repainting()) remember(g);
}

// The game changed: on screen only the piles that look different (+ Còn lại) repaint. False = repaint all (a box).
bool chFreeCellSet() {
    const Game& g = mainFreeCell();
    if (g.box) return false;
    for (int p = 0; p < P_COUNT; p++)
        if (s_seen.size[p] != size(g, p) || s_seen.top[p] != top(g, p) || (s_seen.sel == p) != (g.sel == p))
            paintPile(g, p);
    if (s_seen.left != left(g)) paintLeft(g);
    remember(g);
    return true;
}

// The box's second button under the mouse: XP's hot ring.
bool chFreeCellPointer(int x, int y) {
    const Game& g = mainFreeCell();
    const int8_t hot = g.box && x >= 126 && x < 182 && y >= 140 && y < 161 ? 2 : -1;
    if (hot == s_hot) return false;
    s_hot = hot;
    if (g.box) boxButtons(g);
    return true;
}
