// Xếp bài — XP Solitaire, draw one, click mode (P-2026-11-29.35, screen_specs §17 XP-Sol, sources
// XP-Sol-New|Play|Win|Stuck.dc.html). Skill Giải trí. The device keeps the game (sol_core.h, main.cpp g_sol); this
// draws it and repaints only the piles that changed (chSolSet) and the status cell once a second (tick).
//
//   felt        (2, 22, 236×174) #008000; cards 30×40 at x 5 + 33k: stock, waste, —, 4 foundations (y 26);
//               tableau from y 72 (face down every 4 px, face up every 12, fewer when long)
//   card        black edge with cut corners, white; rank JBMono-12B (x+3, y), suit 7 (x+21, y+3), suit 14 (x+8, y+20);
//               selected = inverted (black, white / #00E0E0 ink); back: white 2 px, #1C4FBF core, #5A9BF6 dots
//   status      (2, 196, 236×18) xpBody: "Điểm: 35 Giờ: 1:24" TR (232, 199)
//   box         Bạn thắng! / Hết nước đi. — Chơi ván mới? Có / Không (as P-.32's box)

#include "channel.h"
#include "display.h"
#include "theme.h"
#include "xp.h"
#include "xp_core.h"
#include "sol_core.h"
#include "xp_icons.h"

namespace C = Theme::XP;
using namespace Sol;

extern Sol::Game& mainSol();

namespace {

constexpr uint16_t kFelt = 0x0400, kSlot = 0x0500, kRing = 0x0600;      // #008000 #00A000 #00C000
constexpr uint16_t kBack = 0x1A77, kDot = 0x5CDE, kRed = 0xC125, kCyan = 0x071C;   // #1C4FBF #5A9BF6 #C1272D #00E0E0

struct P { char b[32]; explicit P(PGM_P s) { strncpy_P(b, s, sizeof(b)); b[sizeof(b) - 1] = 0; } };
#define F_(s) (P(PSTR(s)).b)

// What is on screen, to repaint only what changed.
struct Seen { uint8_t size[P_COUNT]; int16_t top[P_COUNT]; uint8_t down[7]; int8_t selPile, selIdx; };
Seen s_seen;
int16_t s_score = -1;
uint16_t s_secs = 0xFFFF;
int8_t s_hot = -1;          // the box: 1 Có, 2 Không
uint32_t s_lastSec = 0;

// A suit glyph (one colour runs) in [c].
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
    switch (s) {
        case 0: MONO(Spade7, x, y, c); break;
        case 1: MONO(Heart7, x, y, c); break;
        case 2: MONO(Club7, x, y, c); break;
        default: MONO(Diamond7, x, y, c); break;
    }
}
void suitBig(int s, int x, int y, uint16_t c) {
    switch (s) {
        case 0: MONO(Spade14, x, y, c); break;
        case 1: MONO(Heart14, x, y, c); break;
        case 2: MONO(Club14, x, y, c); break;
        default: MONO(Diamond14, x, y, c); break;
    }
}

// The edge with cut corners, [h] rows tall from the top (a strip of a card under another).
void edge(int x, int y, int h, uint16_t inside) {
    tft.fillRect(x + 1, y, kCardW - 2, 1, C::BLACK);
    tft.fillRect(x, y + 1, 1, h - 1, C::BLACK);
    tft.fillRect(x + kCardW - 1, y + 1, 1, h - 1, C::BLACK);
    if (h >= kCardH) tft.fillRect(x + 1, y + kCardH - 1, kCardW - 2, 1, C::BLACK);
    tft.fillRect(x + 1, y + 1, kCardW - 2, (h >= kCardH ? kCardH - 2 : h - 1), inside);
}

// A card back, its top [h] rows (40 = whole).
void back(int x, int y, int h) {
    if (!Display::clipHits(x, y, kCardW, h)) return;
    edge(x, y, h, C::WHITE);
    const int coreH = (h >= kCardH ? 34 : h - 3);
    if (coreH <= 0) return;
    tft.fillRect(x + 3, y + 3, 24, coreH, kBack);
    for (int j = 0; j < coreH; j++)
        for (int i = (4 - j % 4) % 4; i < 24; i += 4) tft.drawPixel(x + 3 + i, y + 3 + j, kDot);
}

void face(int x, int y, uint8_t c, bool sel, int h) {
    if (!Display::clipHits(x, y, kCardW, h)) return;
    const uint16_t paper = sel ? C::BLACK : C::WHITE;
    const uint16_t ink = red(c) ? (sel ? kCyan : kRed) : (sel ? C::WHITE : C::BLACK);
    edge(x, y, h, paper);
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
    tft.drawString(r, x + 3, y + 1);
    suitSmall(suit(c), x + 21, y + 3, ink);
    if (h >= kCardH) suitBig(suit(c), x + 8, y + 20, ink);
}

void slot(int x, int y) {
    if (!Display::clipHits(x, y, kCardW, kCardH)) return;
    tft.fillRect(x, y, kCardW, kCardH, kFelt);
    tft.drawRect(x, y, kCardW, kCardH, kSlot);
}

bool selected(const Game& g, int p, int i) { return g.selPile == p && i >= g.selIdx; }

void paintTopPile(const Game& g, int p) {
    const int x = colX(pileCol(p)), y = kTopY, n = size(g, p);
    if (!Display::clipHits(x, y, kCardW, kCardH)) return;
    if (!n) {
        slot(x, y);
        if (p == P_STOCK) {   // the stock is out: the ring (a click turns the waste over)
            tft.drawFastHLine(x + 11, y + 15, 8, kRing);
            tft.drawFastHLine(x + 11, y + 20, 8, kRing);
            tft.drawFastVLine(x + 10, y + 16, 4, kRing);
            tft.drawFastVLine(x + 19, y + 16, 4, kRing);
        }
        return;
    }
    tft.fillRect(x, y, kCardW, kCardH, kFelt);
    if (p == P_STOCK) back(x, y, kCardH);
    else face(x, y, at(g, p, n - 1), selected(g, p, n - 1), kCardH);
}

void paintColumn(const Game& g, int k) {
    const int x = colX(k), p = P_TAB0 + k, n = size(g, p);
    if (!Display::clipHits(x, kTabY, kCardW, 196 - kTabY)) return;
    tft.fillRect(x, kTabY, kCardW, 196 - kTabY, kFelt);
    if (!n) { slot(x, kTabY); return; }
    for (int i = 0; i < n; i++) {
        const int y = cardY(g, k, i), h = i == n - 1 ? kCardH : cardY(g, k, i + 1) - y;
        if (i < g.down[k]) back(x, y, i == n - 1 ? kCardH : h);
        else face(x, y, at(g, p, i), selected(g, p, i), i == n - 1 ? kCardH : h);
    }
}

void paintStatus(const Game& g) {
    if (!Display::clipHits(2, 196, 236, 18)) return;
    tft.fillRect(2, 196, 236, 18, C::BODY);
    tft.drawFastHLine(2, 196, 236, C::DIM);
    char t[40];
    snprintf_P(t, sizeof(t), PSTR("Điểm: %d Giờ: %u:%02u"), g.score, g.secs / 60, g.secs % 60);
    Display::useFont("JBMono-11");
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(C::BLACK, C::BODY);
    tft.drawString(t, 232, 200);
    s_score = g.score;
    s_secs = g.secs;
}

void boxButtons() {
    XP::pushButton(58, 140, 56, 21, F_("Có"), XP::BTN_HOT);   // the default button
    XP::pushButton(126, 140, 56, 21, F_("Không"), s_hot == 2 ? XP::BTN_HOT : XP::BTN_UP);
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
    tft.drawString(F_("Xếp bài"), 24, 63);
    tft.fillRect(204, 63, 14, 14, C::CLOSE);
    for (int i = 0; i < 8; i++) {
        tft.drawPixel(207 + i, 66 + i, C::WHITE);
        tft.drawPixel(214 - i, 66 + i, C::WHITE);
    }
    XP::drawColorIcon(XPCore::ICON_SOL, 28, 90, 2);
    Display::useFont("JBMono-11");
    tft.setTextColor(C::BLACK, C::BODY);
    tft.drawString(g.box == BOX_WIN ? F_("Bạn thắng!") : F_("Hết nước đi."), 68, 89);
    tft.drawString(F_("Chơi ván mới?"), 68, 103);
    boxButtons();
}

void remember(const Game& g) {
    for (int p = 0; p < P_COUNT; p++) { s_seen.size[p] = (uint8_t)size(g, p); s_seen.top[p] = (int16_t)top(g, p); }
    memcpy(s_seen.down, g.down, 7);
    s_seen.selPile = g.selPile;
    s_seen.selIdx = g.selIdx;
}

// Pile [p] looks different from what is on screen (cards, face down, the selection over it).
bool changed(const Game& g, int p) {
    if (s_seen.size[p] != size(g, p) || s_seen.top[p] != top(g, p)) return true;
    if (isTab(p) && s_seen.down[p - P_TAB0] != g.down[p - P_TAB0]) return true;
    const bool was = s_seen.selPile == p, now = g.selPile == p;
    return was != now || (now && s_seen.selIdx != g.selIdx);
}

}  // namespace

bool chSolEnabled(const ChannelCtx&) { return true; }

const char kSolMenu[] PROGMEM = "Trò chơi|Trợ giúp";

void chSolDraw(const ChannelCtx&) {
    const Game& g = mainSol();
    XP::window(F_("Xếp bài"), XPCore::ICON_SOL, false);
    XP::menuBar(kSolMenu, kMenuChars, 2, -1);   // P-2026-11-29.36
    if (Display::clipHits(2, 40, 236, 156)) tft.fillRect(2, 40, 236, 156, kFelt);
    for (int p = P_STOCK; p < P_TAB0; p++) paintTopPile(g, p);
    for (int k = 0; k < 7; k++) paintColumn(g, k);
    paintStatus(g);
    if (g.box) box(g);
    if (!Display::repainting()) remember(g);
}

// The game changed (main.cpp, on screen): only the piles that look different repaint. False = the box opened /
// closed — the caller repaints the window.
bool chSolSet() {
    const Game& g = mainSol();
    static uint8_t boxWas = BOX_NONE;
    if (g.box != boxWas) { boxWas = g.box; s_hot = -1; return false; }
    for (int p = P_STOCK; p < P_COUNT; p++) {
        if (!changed(g, p)) continue;
        if (isTab(p)) paintColumn(g, p - P_TAB0);
        else paintTopPile(g, p);
    }
    if (g.score != s_score || g.secs != s_secs) paintStatus(g);
    remember(g);
    return true;
}

// Once a second while on screen: the clock / score cell.
void chSolTick(const ChannelCtx&) {
    Game& g = mainSol();
    const uint32_t now = millis();
    if (now - s_lastSec < 1000) return;
    s_lastSec = now;
    Sol::second(g);
    if (g.score != s_score || g.secs != s_secs) paintStatus(g);
}

// The mouse over the box's Không: XP's hot ring. x < 0 = no cursor.
bool chSolPointer(int x, int y) {
    const Game& g = mainSol();
    const int8_t hot = x < 0 || !g.box ? -1 : (x >= 126 && x < 182 && y >= 140 && y < 161) ? 2 : -1;
    if (hot == s_hot) return false;
    s_hot = hot;
    boxButtons();
    return true;
}
