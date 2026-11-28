// Ghi chú — XP Notepad, view only (P-2026-11-29.35, screen_specs §17 XP-Note, sources XP-Note|Menu|Open|Empty.dc.html).
// Skill Giải trí. Shows a note of the agents' last messages (notes.cpp, one per project); the text is streamed from
// LittleFS and wrapped at 30 characters on every paint — never held in RAM.
//
//   menu bar    (2, 22, 236×18) xpBody, white rule y 39: Tệp · Sửa · Định dạng · Xem · Trợ giúp (only Tệp opens)
//   text        (2, 40, 220×174) white, JBMono-11 TL (5, 43 + 13i), 13 lines; scroll bar (222, 40, 16×173)
//   Mở box      (12, 44, 216×150): Tìm trong: Ghi chú, the notes (3 rows of 17), Tên tệp:, Mở / Hủy
//   no note     "Không tên - Ghi chú", white page, the text caret at (5, 43)

#include "channel.h"
#include "display.h"
#include "theme.h"
#include "xp.h"
#include "xp_core.h"
#include "note_core.h"
#include "notes.h"
#include <time.h>

namespace C = Theme::XP;
using namespace NoteCore;

extern const NoteCore::View& mainNote();

namespace {

constexpr uint16_t kTrack = 0xF79D, kBtnFace = 0xC69F, kBtnEdge = 0x955C, kArrowInk = 0x4B10, kGrip = 0x7CB9;
// #F4F3EE #C3D3FD #93A9E0 #4D6185 #7F95CF

struct P { char b[32]; explicit P(PGM_P s) { strncpy_P(b, s, sizeof(b)); b[sizeof(b) - 1] = 0; } };
#define F_(s) (P(PSTR(s)).b)

void text(const char* t, int x, int y, uint16_t fg, uint16_t bg, uint8_t datum = TL_DATUM) {
    Display::useFont("JBMono-11");
    tft.setTextDatum(datum);
    tft.setTextColor(fg, bg);
    tft.drawString(t, x, y);
}

void menuBar() {
    if (!Display::clipHits(2, 22, 236, 18)) return;
    tft.fillRect(2, 22, 236, 17, C::BODY);
    tft.drawFastHLine(2, 39, 236, C::WHITE);
    text(F_("Tệp"), 6, 25, C::BLACK, C::BODY);
    text(F_("Sửa"), 35, 25, C::BLACK, C::BODY);
    text(F_("Định dạng"), 64, 25, C::BLACK, C::BODY);
    text(F_("Xem"), 135, 25, C::BLACK, C::BODY);
    text(F_("Trợ giúp"), 164, 25, C::BLACK, C::BODY);
}

// ▲ / ▼ button 16×16 at (222, y).
void arrowButton(int y, bool up) {
    tft.fillRect(kBarX, y, 16, 16, kBtnEdge);
    tft.fillRect(kBarX + 1, y + 1, 14, 14, kBtnFace);
    for (int r = 0; r < 4; r++) {   // a 7×4 triangle at (227, y + 6)
        const int w = up ? 1 + 2 * r : 7 - 2 * r;
        tft.drawFastHLine(kBarX + 8 - (w + 1) / 2, y + 6 + r, w, kArrowInk);
    }
}

void scrollBar(int total, int top) {
    if (!Display::clipHits(kBarX, kBarY, 16, kBarH)) return;
    tft.fillRect(kBarX, kBarY, 16, kBarH, kTrack);
    arrowButton(kBarY, true);
    arrowButton(kBarY + kBarH - 16, false);
    const Thumb t = thumb(total, top);
    tft.fillRect(kBarX, t.y, 16, t.h, kBtnEdge);
    tft.fillRect(kBarX + 1, t.y + 1, 14, t.h - 2, kBtnFace);
    const int mid = t.y + t.h / 2;
    for (int i = -1; i <= 1; i++) tft.drawFastHLine(kBarX + 4, mid + 3 * i, 8, kGrip);
}

void lineFn(int i, const char* s, int len, void* ctx) {
    const int top = *(const int*)ctx;
    char b[4 * kCols + 4];
    if (len >= (int)sizeof(b)) len = sizeof(b) - 1;
    memcpy(b, s, len);
    b[len] = 0;
    const int y = kTextY + kLineH * (i - top);
    if (Display::clipHits(kTextX, y, 216, kLineH)) text(b, kTextX, y, C::BLACK, C::WHITE);
}

// The text and its scroll bar; returns the note's line count.
int paintText(const View& v) {
    if (Display::clipHits(2, 40, 220, 174)) tft.fillRect(2, 40, 220, 174, C::WHITE);
    if (!v.file[0]) {   // no note: a blank page with the caret
        tft.fillRect(kTextX, 43, 1, 12, C::BLACK);
        if (Display::clipHits(kBarX, kBarY, 16, 174)) tft.fillRect(kBarX, kBarY, 16, 174, kTrack);   // no bar: the track
        return 0;
    }
    int top = v.top;
    const int total = Notes::lines(v.file, top, kRows, lineFn, &top);
    scrollBar(total, top);
    return total;
}

void when(uint32_t at, char* out, size_t n) {
    out[0] = 0;
    if (!at) return;
    const time_t now = time(nullptr), a = (time_t)at;
    struct tm tn, ta;
    localtime_r(&now, &tn);
    localtime_r(&a, &ta);
    const long dn = (long)(now / 86400), da = (long)(a / 86400);
    if (tn.tm_yday == ta.tm_yday && tn.tm_year == ta.tm_year) snprintf_P(out, n, PSTR("%02d:%02d"), ta.tm_hour, ta.tm_min);
    else if (dn - da == 1) strncpy_P(out, PSTR("hôm qua"), n);
    else snprintf_P(out, n, PSTR("%02d/%02d"), ta.tm_mday, ta.tm_mon + 1);
}

void openBox(const View& v) {
    if (!Display::clipHits(12, 44, 216, 150)) return;
    tft.fillRect(12, 44, 216, 150, C::FRAME);
    static const uint16_t kBand[4] PROGMEM = {0x3CBF, 0x2C1E, 0x1B5D, 0x0ADB};
    for (int i = 0; i < 4; i++) tft.fillRect(12, 44 + 5 * i, 216, 5, pgm_read_word(&kBand[i]));
    tft.fillRect(14, 64, 212, 128, C::BODY);
    Display::useFont("JBMono-12B");
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(C::WHITE, 0x2C1E);
    tft.drawString(F_("Mở"), 18, 47);
    tft.fillRect(210, 47, 14, 14, C::CLOSE);
    for (int i = 0; i < 8; i++) { tft.drawPixel(213 + i, 50 + i, C::WHITE); tft.drawPixel(220 - i, 50 + i, C::WHITE); }
    text(F_("Tìm trong:"), 18, 71, C::BLACK, C::BODY);
    tft.drawRect(92, 68, 128, 18, C::FIELD_BORDER);
    tft.fillRect(93, 69, 126, 16, C::WHITE);
    text(F_("Ghi chú"), 95, 71, C::BLACK, C::WHITE);
    tft.fillRect(204, 70, 14, 14, C::BTN);   // the drop button ▼
    for (int r = 0; r < 4; r++) tft.drawFastHLine(207 + r, 76 + r, 8 - 2 * r, C::WHITE);
    tft.drawRect(18, 90, 204, 56, C::FIELD_BORDER);
    tft.fillRect(19, 91, 202, 54, C::WHITE);
    Notes::Info all[Notes::kMaxFiles];
    const int n = Notes::list(all, Notes::kMaxFiles);
    const int first = listTop(v.sel, n);
    char name[32], t[12];
    for (int r = 0; r < kListRows && first + r < n; r++) {
        const int i = first + r, y = 92 + 17 * r;
        const bool lit = i == v.sel;
        const uint16_t bg = lit ? C::SELECT : C::WHITE, fg = lit ? C::WHITE : C::BLACK;
        tft.fillRect(19, y, 202, 17, bg);
        XP::drawColorIcon(XPCore::ICON_NOTE, 22, y + 1);
        snprintf_P(name, sizeof(name), PSTR("%s.txt"), all[i].name);
        text(name, 42, y + 3, fg, bg);
        when(all[i].at, t, sizeof(t));
        text(t, 216, y + 3, fg, bg, TR_DATUM);
    }
    text(F_("Tên tệp:"), 18, 155, C::BLACK, C::BODY);
    tft.drawRect(78, 152, 142, 18, C::FIELD_BORDER);
    tft.fillRect(79, 153, 140, 16, C::WHITE);
    if (v.sel >= 0 && v.sel < n) {
        snprintf_P(name, sizeof(name), PSTR("%s.txt"), all[v.sel].name);
        text(name, 81, 155, C::BLACK, C::WHITE);
    }
    XP::pushButton(104, 172, 56, 21, F_("Mở"), XP::BTN_HOT);
    XP::pushButton(164, 172, 56, 21, F_("Hủy"), XP::BTN_UP);
}

}  // namespace

bool chNoteEnabled(const ChannelCtx&) { return true; }

void chNoteDraw(const ChannelCtx&) {
    const View& v = mainNote();
    char title[48];
    if (v.file[0]) snprintf_P(title, sizeof(title), PSTR("%s - Ghi chú"), v.file);
    else strncpy_P(title, PSTR("Không tên - Ghi chú"), sizeof(title));
    XP::window(title, XPCore::ICON_NOTE, false);
    menuBar();
    paintText(v);
    if (v.open) openBox(v);
}

// Scrolled / a row picked in the Mở box (main.cpp, on screen): repaint the text or the box only.
void chNoteSet() {
    const View& v = mainNote();
    if (v.open) openBox(v);
    else paintText(v);
}
