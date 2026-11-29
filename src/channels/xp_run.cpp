// XP's Run box and the one-line edit box — see xp_run.h.

#include "xp_run.h"
#include "display.h"
#include "theme.h"
#include "xp.h"
#include "xp_icons.h"
#include "utf8.h"

namespace C = Theme::XP;
using namespace RunCore;

namespace {

struct P { char b[40]; explicit P(PGM_P s) { strncpy_P(b, s, sizeof(b)); b[sizeof(b) - 1] = 0; } };
#define F_(s) (P(PSTR(s)).b)

constexpr uint16_t kBand[4] = {0x3CBF, 0x2C1E, 0x1B5D, 0x0ADB};   // #3D95FF #2B80F5 #1C6BE8 #0F5BDC (as the About box)
constexpr uint16_t kDrop = 0x3C1E;                                // #3C81F3 the ▾ button

void text(const char* t, int x, int y, uint16_t fg, uint16_t bg, const char* font = "JBMono-11") {
    Display::useFont(font);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(fg, bg);
    tft.drawString(t, x, y);
}

void icon(const XpIcons::Run* r, int n, const uint16_t* pal, int x, int y) {
    for (int i = 0; i < n; i++) {
        XpIcons::Run k;
        memcpy_P(&k, &r[i], sizeof(k));
        tft.drawFastHLine(x + k.x, y + k.y, k.w, pgm_read_word(&pal[k.c]));
    }
}
#define ICON(N, X, Y) icon(XpIcons::k##N##Runs, XpIcons::k##N##RunCount, XpIcons::k##N##Pal, (X), (Y))

// A box's frame: xpFrame, the 4-band title 20 tall, its title 12B white, ×, the body.
void frame(int y, int h, const char* title) {
    tft.fillRect(kX, y, kW, h, C::FRAME);
    for (int i = 0; i < 4; i++) tft.fillRect(kX, y + 5 * i, kW, 5, kBand[i]);
    tft.fillRect(kX + 2, y + 20, kW - 4, h - 22, C::BODY);
    text(title, 14, y + 3, C::WHITE, kBand[1], "JBMono-12B");
    tft.fillRect(kCloseX, y + 3, 14, 14, C::CLOSE);
    for (int i = 0; i < 8; i++) {
        tft.drawPixel(kCloseX + 3 + i, y + 6 + i, C::WHITE);
        tft.drawPixel(kCloseX + 10 - i, y + 6 + i, C::WHITE);
    }
}

// [s] cut to [letters] letters into [out].
void letters(const char* s, int from, int to, char* out, size_t n) {
    const int k = to - from < (int)n - 1 ? to - from : (int)n - 1;
    memcpy(out, s + from, k > 0 ? k : 0);
    out[k > 0 ? k : 0] = 0;
    Utf8::trimPartial(out);
}

}  // namespace

namespace XPRun {

void textBox(int ix, int iy, int iw, const TextField::Field& f, int cols, bool caret) {
    if (!Display::clipHits(ix, iy, iw, 16)) return;
    tft.fillRect(ix, iy, iw, 16, C::WHITE);
    int from, to;
    TextField::shown(f, cols, from, to);
    char t[TextField::kBytes];
    letters(f.s, from, to, t, sizeof(t));
    if (f.all && *t) {   // XP: the text selected — xpSelect behind it, white letters
        tft.fillRect(ix + 2, iy + 1, TextField::kCharW * (int)Utf8::chars(t), 14, C::SELECT);
        text(t, ix + 2, iy + 1, C::WHITE, C::SELECT);
        return;
    }
    if (*t) text(t, ix + 2, iy + 1, C::BLACK, C::WHITE);
    const int cx = ix + 2 + TextField::caretX(f);
    if (caret && cx < ix + iw) tft.drawFastVLine(cx, iy + 2, 12, C::BLACK);
}

void textCaret(int ix, int iy, int iw, const TextField::Field& f, int cols, bool on) {
    const int cx = ix + 2 + TextField::caretX(f);
    if (f.all || cx >= ix + iw) return;
    Display::beginRepaint(cx, iy + 2, 1, 12);   // only the caret's column (no read-back: the box again, clipped)
    textBox(ix, iy, iw, f, cols, on);
    Display::endRepaint();
}

void field(const Box& b, bool caret) {
    textBox(kFieldX + 1, kFieldY + 1, kDropX - kFieldX - 1, b.f, kCols, caret);
}

void caret(const Box& b, bool on) {
    textCaret(kFieldX + 1, kFieldY + 1, kDropX - kFieldX - 1, b.f, kCols, on);
}

void list(const Box& b) {
    uint8_t r[kHist];
    const int n = rows(b, r);
    if (!n || !Display::clipHits(kFieldX, kListY, kFieldW, 4 + kRowH * n)) return;
    tft.fillRect(kFieldX, kListY, kFieldW, 4 + kRowH * n, C::BLACK);
    tft.fillRect(kFieldX + 1, kListY + 1, kFieldW - 2, 2 + kRowH * n, C::WHITE);
    for (int k = 0; k < n; k++) {
        const int y = kListY + 2 + kRowH * k;
        if (!Display::clipHits(kFieldX + 2, y, kFieldW - 4, kRowH)) continue;
        const bool lit = k == b.lit;
        if (lit) tft.fillRect(kFieldX + 2, y, kFieldW - 4, kRowH, C::SELECT);
        char t[TextField::kBytes];
        RunCore::cut(b.hist[r[k]], 24, t, sizeof(t));
        text(t, kFieldX + 5, y + 1, lit ? C::WHITE : C::BLACK, lit ? C::SELECT : C::WHITE);
    }
}

void error(const Box& b) {
    if (!Display::clipHits(kErrX, kErrY, kErrW, kErrH)) return;
    char t[TextField::kBytes + 4], a[80];
    RunCore::cut(b.f.s, 18, t, sizeof(t));
    frame(kErrY, kErrH, t);
    ICON(Err32, 18, 100);
    RunCore::cut(b.f.s, 10, t, sizeof(t));
    snprintf_P(a, sizeof(a), PSTR("Không tìm thấy '%s'."), t);
    text(a, 56, 100, C::BLACK, C::BODY);
    text(F_("Hãy kiểm tra lại tên."), 56, 114, C::BLACK, C::BODY);
    XP::pushButton(kErrOkX, kErrOkY, kErrOkW, kBtnH, F_("OK"), XP::BTN_HOT);   // the default button
}

// OK is the default (XP's orange ring) — plain while the error box is over it; dim with nothing typed (XP).
void okButton(const Box& b) {
    XP::pushButton(kOkX, kBtnY, kOkW, kBtnH, F_("OK"), RunCore::empty(b) ? XP::BTN_DIM : b.err ? XP::BTN_UP : XP::BTN_HOT);
}

void draw(const Box& b) {
    if (Display::clipHits(kX, kY, kW, kH)) {
        frame(kY, kH, F_("Chạy"));
        ICON(Run32, 16, 78);
        text(F_("Gõ tên chương trình, thư"), 56, 78, C::BLACK, C::BODY);
        text(F_("mục, tài liệu và máy sẽ"), 56, 91, C::BLACK, C::BODY);
        text(F_("mở nó cho bạn."), 56, 104, C::BLACK, C::BODY);
        text(F_("Mở:"), 16, 124, C::BLACK, C::BODY);
        tft.drawRect(kFieldX, kFieldY, kFieldW, kFieldH, C::FIELD_BORDER);
        field(b, !b.err);
        tft.fillRect(kDropX, kDropY, kDropW, kDropH, kDrop);   // ▾ (XP's combo button)
        for (int i = 0; i < 3; i++) tft.drawFastHLine(213 + i, 129 + i, 5 - 2 * i, C::WHITE);
        okButton(b);
        XP::pushButton(kCancelX, kBtnY, kCancelW, kBtnH, F_("Hủy"), XP::BTN_UP);
        XP::pushButton(kBrowseX, kBtnY, kBrowseW, kBtnH, F_("Duyệt..."), XP::BTN_DIM);
    }
    if (b.err) error(b);
    else list(b);
}

}  // namespace XPRun
