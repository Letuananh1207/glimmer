// Photo — XP's Windows Picture and Fax Viewer (P-2026-11-29.36, screen_specs §17 XP-Fix; sources XP-Photo-Viewer,
// XP-Photo-Slideshow.dc.html). Skill `photo`. The window does NOT step by itself: Ảnh trước / Ảnh sau move, Trình
// chiếu opens the slide show (its own screen, "Slideshow": black, the photo, a small bar while the mouse moves; it
// steps every channelSec), Xoá asks then moves the photo to Thùng rác.
//
//   title       "<file> - Xem ảnh" (p3.jpg / mau2.jpg; the app's photo: "3/40")
//   body        white (2, 22, 236×192); the photo's rows 12…175 at (26, 24); rule #D6D0C5 y 189
//   buttons     flat 22×22 at y 191: Ảnh trước (70) · Ảnh sau (94) | Trình chiếu (124) | Xoá (154; dim for the
//               app's photo — it lives in the app); the one under the pointer raised
//
// A step (chPhotoStep: −1 / +1) moves to the photo before / after: from the app's library when it is here (photos.h
// fetchNext — the device points at it), else the cache (the user's photos, then the samples). Any other draw() shows
// the photo on screen again. None at all → "Chưa có ảnh".

#include "channel.h"
#include "display.h"
#include "theme.h"
#include "config.h"
#include "layout.h"
#include "photos.h"
#include "xp.h"
#include "xp_icons.h"
#include "explorer_core.h"
#include "cursor.h"

namespace C = Theme::XP;
using namespace PhotoView;

namespace {

constexpr uint16_t kRule = 0xD69A, kFace = 0xF79D;   // #D6D0C5, #F4F3EE

bool s_empty = false;
int8_t s_step = 0;          // the next draw() moves: −1 before, +1 after
bool s_shown = false;       // a photo is on the panel
bool s_confirm = false;     // the "Xác nhận xoá tệp" box is up
int8_t s_hot = B_NONE;      // the button under the pointer (window) / S_* (slide show)
bool s_paused = false;      // the slide show is paused
bool s_bar = false;         // the slide show's bar is shown

struct P { char b[40]; explicit P(PGM_P s) { strncpy_P(b, s, sizeof(b)); b[sizeof(b) - 1] = 0; } };
#define F_(s) (P(PSTR(s)).b)

template <typename Run>
void runs(const Run* r, int n, const uint16_t* pal, int x0, int y0) {
    for (int k = 0; k < n; k++) {
        Run q;
        memcpy_P(&q, &r[k], sizeof(q));
        tft.fillRect(x0 + q.x, y0 + q.y, q.w, 1, pgm_read_word(&pal[q.c]));
    }
}
#define ICON(N, X, Y) runs(XpIcons::k##N##Runs, XpIcons::k##N##RunCount, XpIcons::k##N##Pal, (X), (Y))

bool remote() { return Photos::source().remote; }

// The file name shown for the cache photo [i] ("p3.jpg" / "mau2.jpg").
void fileOf(int i, char* out, size_t n) {
    char f[16];
    Photos::name(i, f, sizeof(f));
    ExplorerCore::shownName(f, out, n);
}

void title(char* out, size_t n) {
    const PhotoSource::Source& s = Photos::source();
    if (s_empty) { strncpy_P(out, PSTR("Xem ảnh"), n); return; }
    if (s.remote) { snprintf_P(out, n, PSTR("%u/%u - Xem ảnh"), s.index, s.count); return; }
    char f[20];
    fileOf(Photos::current(), f, sizeof(f));
    snprintf_P(out, n, PSTR("%s - Xem ảnh"), f);
}

// Move one photo [dir] (the app's library first; away / empty → the cache). False = nothing to show.
bool step(int dir) {
    PhotoSource::Source& src = Photos::source();
    if (PhotoSource::wantRemote(src, millis())) {
        if (s_shown && !Cursor::showBusyNow(millis())) XP::waitCursor(0, true);
        const Photos::Fetch r = Photos::fetchNext(millis(), dir < 0);
        if (r == Photos::FETCH_OK) return true;
        if (r == Photos::FETCH_SKIP && src.remote) return true;   // no prev on this app: stay
    }
    PhotoSource::showingCache(src);
    if (!Photos::total()) return false;
    if (dir < 0) Photos::retreat(); else Photos::advance();
    return true;
}

// The photo on screen, rows [top, top + rows) at (x, y + top). False = none readable.
bool showPhoto(int x, int y, int top, int rows) {
    const int n = Photos::total();
    if (remote() && Photos::drawCurrent(x, y, top, rows)) return true;
    for (int tries = 0; tries <= n; tries++) {
        const int i = Photos::current();
        if (!remote() && i >= 0 && Photos::draw(i, x, y, top, rows)) return true;
        if (Display::repainting() || !n) return false;
        PhotoSource::showingCache(Photos::source());
        Photos::advance();   // unreadable: the next one
    }
    return false;
}

void flatButton(int b, int8_t hot, bool dim) {
    const int x = btnX(b), y = kBarY;
    if (!Display::clipHits(x, y, 22, 22)) return;
    tft.fillRect(x, y, 22, 22, C::WHITE);
    if (hot == b && !dim) {   // raised (XP's hot flat button)
        tft.fillRect(x + 1, y + 1, 21, 21, C::MENU_BORDER);
        tft.fillRect(x + 1, y + 1, 20, 20, kFace);
    }
    switch (b) {
        case B_PREV: ICON(PicPrev, x + 3, y + 3); break;
        case B_NEXT: ICON(PicNext, x + 3, y + 3); break;
        case B_SHOW: ICON(PicShow, x + 3, y + 3); break;
        default:
            if (dim) { for (int i = 0; i < 12; i++) { tft.drawPixel(x + 5 + i, y + 5 + i, C::DIM); tft.drawPixel(x + 16 - i, y + 5 + i, C::DIM); } }
            else ICON(PicDel, x + 3, y + 3);
            break;
    }
}

void buttonBar() {
    if (!Display::clipHits(2, 189, 236, 25)) return;
    tft.fillRect(2, 190, 236, 24, C::WHITE);
    tft.drawFastHLine(2, 189, 236, kRule);
    for (int b = B_PREV; b <= B_DEL; b++) flatButton(b, s_hot, b == B_DEL && remote());
    tft.drawFastVLine(120, 193, 18, C::MENU_BORDER);
    tft.drawFastVLine(121, 193, 18, C::WHITE);
    tft.drawFastVLine(150, 193, 18, C::MENU_BORDER);
    tft.drawFastVLine(151, 193, 18, C::WHITE);
}

void confirmBox() {
    if (!Display::clipHits(18, 60, 204, 104)) return;
    tft.fillRect(18, 60, 204, 104, C::FRAME);
    static const uint16_t kBand[4] PROGMEM = {0x3CBF, 0x2C1E, 0x1B5D, 0x0ADB};
    for (int i = 0; i < 4; i++) tft.fillRect(18, 60 + 5 * i, 204, 5, pgm_read_word(&kBand[i]));
    tft.fillRect(20, 80, 200, 82, C::BODY);
    Display::useFont("JBMono-12B");
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(C::WHITE, 0x2C1E);
    tft.drawString(F_("Xác nhận xoá tệp"), 24, 63);
    tft.fillRect(204, 63, 14, 14, C::CLOSE);
    for (int i = 0; i < 8; i++) { tft.drawPixel(207 + i, 66 + i, C::WHITE); tft.drawPixel(214 - i, 66 + i, C::WHITE); }
    ICON(TrashFull, 28, 92);
    char f[20], a[40];
    fileOf(Photos::current(), f, sizeof(f));
    snprintf_P(a, sizeof(a), PSTR("Chuyển '%s'"), f);
    Display::useFont("JBMono-11");
    tft.setTextColor(C::BLACK, C::BODY);
    tft.drawString(a, 68, 90);
    tft.drawString(F_("vào Thùng rác?"), 68, 104);
    XP::pushButton(58, 134, 56, 21, F_("Có"), XP::BTN_HOT);
    XP::pushButton(126, 134, 56, 21, F_("Không"), XP::BTN_UP);
}

void drawEmpty(int yOff) {
    s_empty = true;
    s_shown = false;
    XP::drawIcon(XPCore::ICON_PHOTO, 96, 52 + yOff, 3, C::EMPTY_ICON);
    Display::useFont("JBMono-16B");
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(C::MUTED, C::WHITE);
    tft.drawString(F_("Chưa có ảnh"), Layout::XP_MID, 100 + yOff);
    Display::useFont("JBMono-11");
    tft.setTextColor(C::BLACK, C::WHITE);
    tft.drawString(F_("Thêm ảnh trong app glimmer"), Layout::XP_MID, 128 + yOff);
}

// ── the slide show's bar (122, 4, 114×26) ──
void showBar() {
    if (!Display::clipHits(122, 4, 114, 26)) return;
    tft.fillRect(122, 4, 114, 26, C::MENU_BORDER);
    tft.fillRect(123, 5, 112, 24, C::BODY);
    for (int b = S_PREV; b <= S_CLOSE; b++) {
        const int x = kShowX + 22 * b, y = kShowY;
        if (s_hot == b) {
            tft.fillRect(x, y, 22, 22, C::WHITE);
            tft.fillRect(x + 1, y + 1, 21, 21, C::MENU_BORDER);
            tft.fillRect(x + 1, y + 1, 20, 20, kFace);
        }
        switch (b) {
            case S_PREV: ICON(PicPrev, x + 3, y + 3); break;
            case S_PAUSE:
                if (s_paused) {   // ▶ (play)
                    for (int r = 0; r < 10; r++) tft.drawFastHLine(x + 7, y + 6 + r, r < 5 ? r + 1 : 10 - r, C::BLACK);
                } else {
                    ICON(PicPause, x + 3, y + 3);
                }
                break;
            case S_NEXT: ICON(PicNext, x + 3, y + 3); break;
            case S_DEL: if (!remote()) ICON(PicDel, x + 3, y + 3); break;
            default: ICON(PicClose, x + 3, y + 3); break;
        }
    }
}

}  // namespace

// ── for main.cpp ──
void chPhotoStep(int dir) { s_step = (int8_t)(dir < 0 ? -1 : 1); }
// Explorer › open (P-2026-11-28.32): the viewer shows photo [i] of the device next, no step.
void chPhotoShowIndex(int i) {
    Photos::setCurrent(i);
    PhotoSource::showingCache(Photos::source());
    s_step = 0;
    s_empty = false;
}
bool chPhotoEmpty() { return s_empty; }
bool chPhotoRemote() { return remote(); }
void chPhotoConfirm(bool up) { s_confirm = up; }
bool chPhotoConfirming() { return s_confirm; }
void chPhotoPaused(bool p) { s_paused = p; }
bool chPhotoIsPaused() { return s_paused; }
void chSlideBar(bool on) { s_bar = on; }

bool chPhotoEnabled(const ChannelCtx&) { return true; }   // the skill toggle decides

void chPhotoDraw(const ChannelCtx&) {
    if (s_step && !Display::repainting()) {
        const int dir = s_step;
        s_step = 0;
        s_empty = !step(dir);
    }
    char t[48];
    if (!s_empty && !Display::repainting() && Photos::current() < 0 && !remote() && Photos::total()) Photos::advance();
    if (!Photos::total() && !remote()) s_empty = true;
    title(t, sizeof(t));
    XP::window(t, XPCore::ICON_PICTURES, false);
    if (Display::clipHits(2, 22, 236, 192)) tft.fillRect(2, 22, 236, 167, C::WHITE);
    if (s_empty || !showPhoto(kX, kY - kTop, kTop, kRows)) {
        if (Display::clipHits(2, 22, 236, 167)) drawEmpty(0);
    } else {
        s_shown = true;
    }
    buttonBar();
    if (s_confirm) confirmBox();
}

void chPhotoTick(const ChannelCtx&) {}

// The mouse over the window's buttons: the one under it raised. x < 0 = no cursor.
bool chPhotoPointer(int x, int y) {
    const int8_t hot = x < 0 || s_confirm ? B_NONE : viewerButton(x, y);
    if (hot == s_hot) return false;
    const int8_t was = s_hot;
    s_hot = hot;
    if (was >= 0) flatButton(was, s_hot, was == B_DEL && remote());
    if (hot >= 0) flatButton(hot, s_hot, hot == B_DEL && remote());
    return true;
}

// ── the slide show (its own screen) ──
bool chSlideEnabled(const ChannelCtx&);   // main.cpp: while the slide show runs

void chSlideDraw(const ChannelCtx&) {
    if (s_step && !Display::repainting()) {
        const int dir = s_step;
        s_step = 0;
        s_empty = !step(dir);
    }
    if (Display::clipHits(0, 0, 240, 240)) tft.fillRect(0, 0, 240, 240, C::BLACK);
    if (s_empty || !showPhoto(26, 26, 0, Photos::kSide)) s_shown = false;
    else s_shown = true;
    if (s_bar) showBar();
}

// The mouse over the bar's buttons. x < 0 = none.
bool chSlidePointer(int x, int y) {
    const int8_t hot = x < 0 || !s_bar ? S_NONE : showButton(x, y);
    if (hot == s_hot) return false;
    s_hot = hot;
    showBar();
    return true;
}
