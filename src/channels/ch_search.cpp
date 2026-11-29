// Kết quả tìm kiếm — XP's Search Results (P-2026-11-29.45, screen_specs §17 XP-Run, source/XP-Search|XP-Search-Results|
// XP-Search-None.dc.html, token themeXP.run.search; geometry in search_core.h). A system program: Start › Tìm kiếm.
// The state (field, hits) is main.cpp's, on the heap while the window is open; the search itself runs in main.cpp
// (photos, Thùng rác, notes, programs) when Tìm / Enter is pressed, never while drawing.
//
//   no tick(): only the caret blinks (main.cpp, its 1×12 column).

#include "channel.h"
#include "display.h"
#include "theme.h"
#include "utf8.h"
#include "xp.h"
#include "xp_core.h"
#include "xp_run.h"
#include "search_core.h"
#include "xp_icons.h"
#include "start_icons.h"

namespace C = Theme::XP;
using namespace SearchCore;

extern SearchCore::State* mainSearch();   // nullptr = not open
extern bool mainSearchCaret();            // the caret's blink phase (on)

namespace {

constexpr uint16_t kRule = 0xD69A;   // #D0D0BF under the column heads

struct P { char b[48]; explicit P(PGM_P s) { strncpy_P(b, s, sizeof(b)); b[sizeof(b) - 1] = 0; } };
#define F_(s) (P(PSTR(s)).b)

template <typename Run>
void runs(const Run* r, int n, const uint16_t* pal, int x0, int y0) {
    for (int k = 0; k < n; k++) {
        Run q; memcpy_P(&q, &r[k], sizeof(q));
        tft.fillRect(x0 + q.x, y0 + q.y, q.w, 1, pgm_read_word(&pal[q.c]));
    }
}
#define ICON(NS, N, X, Y) runs(NS::k##N##Runs, NS::k##N##RunCount, NS::k##N##Pal, (X), (Y))

void text(const char* t, int x, int y, uint16_t fg, uint16_t bg, uint8_t datum = TL_DATUM) {
    Display::useFont("JBMono-11");
    tft.setTextDatum(datum);
    tft.setTextColor(fg, bg);
    tft.drawString(t, x, y);
}

const State* st() { return mainSearch(); }

// The field's inside (the caret only while the field has the focus).
void fieldInside(const State& s) {
    XPRun::textBox(kFieldX + 1, kFieldY + 1, kFieldW - 2, s.f, kCols, !s.list && mainSearchCaret());
}

void findButton(const State& s) {
    // XP's default button: its orange ring once there is something to look for.
    XP::pushButton(kFindX, kFindY, kFindW, kFindH, F_("Tìm"), s.f.len || s.hot >= 0 ? XP::BTN_HOT : XP::BTN_UP);
}

// The folder a hit lives in.
PGM_P folderOf(uint8_t kind) {   // if-chain: a switch's table of pointers would sit in RAM
    if (kind == K_PHOTO) return PSTR("Ảnh của tôi");
    if (kind == K_TRASH) return PSTR("Thùng rác");
    if (kind == K_NOTE) return PSTR("Ghi chú");
    return PSTR("Chương trình");
}

void hitIcon(const Hit& h, int x, int y) {
    switch (h.kind) {
        case K_PHOTO: ICON(StartIcons, Photo, x, y + 1); break;
        case K_TRASH: ICON(XpIcons, TrashSmall, x, y); break;
        case K_NOTE:  ICON(XpIcons, Note, x, y); break;
        default: {
            const XPCore::Icon ic = XPCore::progIcon(h.idx);
            if (ic == XPCore::ICON_CLAWD) XP::drawIcon(ic, x, y + 2, 1, Display::CLAWD_ORANGE);
            else if (XPCore::colorIcon(ic)) XP::drawColorIcon(ic, x, y);
            else XP::drawIcon(ic, x + 1, y + 1, 1, C::LABEL);
        }
    }
}

// Row [r] (an index into the hits) on line [line] of the list.
void row(const State& s, int r, int line) {
    const int y = kRowY + kRowH * line;
    const int w = rowW(s);
    if (!Display::clipHits(7, y, w, kRowH)) return;
    const bool lit = r == s.sel;
    const uint16_t bg = lit ? C::SELECT : C::WHITE, fg = lit ? C::WHITE : C::BLACK;
    tft.fillRect(7, y, w, kRowH, bg);
    if (r >= s.n) return;
    const Hit& h = s.hits[r];
    hitIcon(h, 10, y + 1);
    char t[40];
    RunCore::cut(h.name, 11, t, sizeof(t));   // the Tên column x 30..111
    text(t, 30, y + 2, fg, bg);
    strncpy_P(t, folderOf(h.kind), sizeof(t));
    t[sizeof(t) - 1] = 0;
    text(t, 118, y + 2, fg, bg);
}

void listBody(const State& s) {
    if (!Display::clipHits(7, kRowY, 226, kRowH * kRows + 4)) return;
    tft.fillRect(7, 82, 226, 113, C::WHITE);
    if (s.done && !s.n) {   // XPSearchNone
        text(F_("Đã tìm xong. Không có"), 120, 100, C::LABEL, C::WHITE, TC_DATUM);
        text(F_("kết quả để hiện."), 120, 114, C::LABEL, C::WHITE, TC_DATUM);
        return;
    }
    for (int k = 0; k < kRows && s.top + k < s.n; k++) row(s, s.top + k, k);
    if (scrolls(s)) {
        int ty, th;
        thumb(s, ty, th);
        XP::vScroll(kSbX, kSbY, kSbH, ty, th);
    }
}

void statusCells(const State& s) {
    if (!Display::clipHits(2, 196, 236, 18)) return;
    tft.fillRect(2, 196, 236, 18, C::BODY);
    tft.drawFastHLine(2, 196, 236, C::DIM);
    char left[40] = "";
    if (s.done && s.n) snprintf_P(left, sizeof(left), PSTR("%u tệp được tìm thấy"), (unsigned)s.n);
    else if (s.done) strncpy_P(left, PSTR("Đã tìm xong"), sizeof(left));
    char right[16];
    strncpy_P(right, PSTR("Kết quả"), sizeof(right));
    const int xs[2] = {3, 152}, ws[2] = {148, 85};
    const char* ts[2] = {left, right};
    for (int i = 0; i < 2; i++) {
        const int x = xs[i], w = ws[i];
        tft.drawFastHLine(x, 199, w - 1, C::DIM);
        tft.drawFastVLine(x, 199, 13, C::DIM);
        tft.drawFastHLine(x, 211, w - 1, C::WHITE);
        tft.drawFastVLine(x + w - 2, 199, 13, C::WHITE);
        if (*ts[i]) text(ts[i], x + 4, 199, C::BLACK, C::BODY);
    }
}

void listFrame() {
    if (!Display::clipHits(kListX, kListY, kListW, 18)) return;
    tft.drawRect(kListX, kListY, kListW, kListH, C::FIELD_BORDER);
    tft.fillRect(7, 65, 226, 15, C::BODY);
    tft.drawFastHLine(7, 80, 226, kRule);
    tft.drawFastHLine(7, 81, 226, C::MENU_BORDER);
    tft.drawFastVLine(112, 68, 10, C::MENU_BORDER);
    text(F_("Tên"), 12, 66, C::BLACK, C::BODY);
    text(F_("Trong thư mục"), 118, 66, C::BLACK, C::BODY);
}

}  // namespace

bool chSearchEnabled(const ChannelCtx&) { return true; }

void chSearchDraw(const ChannelCtx&) {
    XP::window(F_("Kết quả tìm kiếm"), XPCore::ICON_SEARCH, true);
    const State* s = st();
    if (!s) return;
    if (Display::clipHits(8, 26, 224, 14)) text(F_("Tất cả hoặc một phần tên tệp:"), 8, 26, C::BLACK, C::BODY);
    if (Display::clipHits(kFieldX, kFieldY, kFieldW, kFieldH)) {
        tft.drawRect(kFieldX, kFieldY, kFieldW, kFieldH, C::FIELD_BORDER);
        fieldInside(*s);
    }
    findButton(*s);
    if (Display::clipHits(kListX, kListY, kListW, kListH)) {
        tft.drawRect(kListX, kListY, kListW, kListH, C::FIELD_BORDER);
        listFrame();
        listBody(*s);
    }
    statusCells(*s);
}

// What changed after a key / a click / typed text (main.cpp): the field only, or the list + the status bar too.
void chSearchField() {
    if (const State* s = st()) { fieldInside(*s); findButton(*s); }
}
void chSearchList() {
    if (const State* s = st()) { fieldInside(*s); findButton(*s); listBody(*s); statusCells(*s); }
}
// The caret's blink.
void chSearchCaret(bool on) {
    const State* s = st();
    if (!s || s->list) return;
    XPRun::textCaret(kFieldX + 1, kFieldY + 1, kFieldW - 2, s->f, kCols, on);
}
// The mouse over Tìm: XP's hot ring. True = it repainted.
bool chSearchPointer(int x, int y) {
    State* s = mainSearch();
    if (!s) return false;
    const int8_t hot = x >= 0 && SearchCore::in(x, y, kFindX, kFindY, kFindW, kFindH) ? 1 : -1;
    if (hot == s->hot) return false;
    s->hot = hot;
    findButton(*s);
    return true;
}
