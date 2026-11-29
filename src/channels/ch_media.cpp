// Windows Media Player (P-2026-11-29.46, screen_specs §17 XP-WMP; geometry and protocol in media_core.h). Skill `fun`.
// The state is main.cpp's (heap while the window is open); the frames come from the app (media_net.cpp) — main.cpp
// pumps them ~10 a second and calls chMediaFrame(); a repaint (cursor) decodes the last frame again, clipped.
//
//   channel "Media"      the window: Đang phát (frame 160×120 at (4, 42), playlist, control band y 164–213) /
//                        Thư viện (Video của tôi, Details Tên | Thời lượng), the boxes Không kết nối được / Lỗi phát
//   channel "MediaFull"  Toàn màn hình: black, the frame ×1.5 at (0, 30), the bar (0, 212, 240×28) while the mouse moves

#include "channel.h"
#include "display.h"
#include "theme.h"
#include "xp.h"
#include "xp_core.h"
#include "xp_icons.h"
#include "media_core.h"
#include "drop_core.h"
#include "utf8.h"
#include "tjpgd.h"

namespace C = Theme::XP;
using namespace MediaCore;

extern MediaCore::State* mainMedia();                 // nullptr = not open
extern const uint8_t* mainMediaFrame(size_t& len);    // the last frame (JPEG), nullptr = none
extern bool mainMediaBar();                           // full screen: the bar shows (the mouse moved)
extern "C" uint16_t jd_skip_above;

namespace {

constexpr uint16_t kNavy = 0x092D, kCurrent = 0x023A, kFill = 0x3BDC;               // #0A246A #0046D5 #3A79E0
constexpr uint16_t kThumbEdge = 0x01EE, kThumbFace = 0xF79D, kThumbShade = 0xD698;  // #003C74 #F4F3EE #D6D0C5
constexpr uint16_t kPlayBase = 0x1ADB, kPlayHot = 0x2B9E;                           // #1F5BD8 #2F70F0
constexpr uint16_t kRule = 0xD69A, kBufBlock = 0x2AB8;                              // #D0D0BF #2C55C4

struct P { char b[48]; explicit P(PGM_P s) { strncpy_P(b, s, sizeof(b)); b[sizeof(b) - 1] = 0; } };
#define F_(s) (P(PSTR(s)).b)

// An icon of XpIcons; [from] → [to] swaps one palette colour (the hot Phát button).
void runs(const XpIcons::Run* r, int n, const uint16_t* pal, int x0, int y0, uint16_t from = 0, uint16_t to = 0) {
    for (int k = 0; k < n; k++) {
        XpIcons::Run q;
        memcpy_P(&q, &r[k], sizeof(q));
        uint16_t c = pgm_read_word(&pal[q.c]);
        if (from && c == from) c = to;
        tft.drawFastHLine(x0 + q.x, y0 + q.y, q.w, c);
    }
}
#define ICON(N, X, Y) runs(XpIcons::k##N##Runs, XpIcons::k##N##RunCount, XpIcons::k##N##Pal, (X), (Y))
#define ICON_SWAP(N, X, Y, A, B) runs(XpIcons::k##N##Runs, XpIcons::k##N##RunCount, XpIcons::k##N##Pal, (X), (Y), (A), (B))

void text(const char* t, int x, int y, uint16_t fg, uint16_t bg, uint8_t datum = TL_DATUM, const char* font = "JBMono-11") {
    Display::useFont(font);
    tft.setTextDatum(datum);
    tft.setTextColor(fg, bg);
    tft.drawString(t, x, y);
}

// ── the frame: TJpgDec's core from memory, ×1 or ×1.5 (nearest, while it decodes — no frame buffer) ──
struct Dec { const uint8_t* p; size_t len, at; int x, y; bool big; int minY, maxY; bool stopped; };
size_t decIn(JDEC* jd, uint8_t* buf, size_t n) {
    Dec* d = (Dec*)jd->device;
    if (d->at + n > d->len) n = d->len - d->at;
    if (buf) memcpy(buf, d->p + d->at, n);
    d->at += n;
    return n;
}
int decOut(JDEC* jd, void* bitmap, JRECT* r) {
    Dec* d = (Dec*)jd->device;
    const int w = r->right - r->left + 1, h = r->bottom - r->top + 1;
    uint16_t* px = (uint16_t*)bitmap;
    if (!d->big) {
        const int y0 = d->y + r->top;
        if (y0 > d->maxY) { d->stopped = true; return 0; }
        if (y0 + h <= d->minY) return 1;
        Display::pushImage(d->x + r->left, y0, w, h, px);
        return 1;
    }
    // ×1.5: source pixel (sx, sy) covers destination [sx·3/2, (sx+1)·3/2).
    const int dx0 = r->left * 3 / 2, dx1 = (r->right + 1) * 3 / 2, dy0 = r->top * 3 / 2, dy1 = (r->bottom + 1) * 3 / 2;
    if (d->y + dy0 > d->maxY) { d->stopped = true; return 0; }
    if (d->y + dy1 <= d->minY) return 1;
    uint16_t row[24];
    const int dw = dx1 - dx0;
    for (int dy = dy0; dy < dy1; dy++) {
        const int sy = dy * 2 / 3 - r->top;
        const int yy = d->y + dy;
        if (yy < d->minY || yy > d->maxY) continue;
        for (int dx = dx0; dx < dx1; dx++) row[dx - dx0] = px[sy * w + (dx * 2 / 3 - r->left)];
        Display::pushImage(d->x + dx0, yy, dw, 1, row);
    }
    return 1;
}
// Draws [p] at (x, y) (×1.5 when [big]); false = not a 160×120 baseline JPEG / no heap.
bool decode(const uint8_t* p, size_t len, int x, int y, bool big) {
    const int fh = big ? kFullH : kFrameH;
    int cx, cy, cw, ch;
    Display::clipRect(cx, cy, cw, ch);
    if (cy > y + fh - 1 || cy + ch - 1 < y) return true;   // nothing of it in the clip
    if (ESP.getMaxFreeBlockSize() < TJPGD_WORKSPACE_SIZE + 1024) Display::releaseFont();
    void* work = malloc(TJPGD_WORKSPACE_SIZE);
    if (!work) return false;
    Dec d{p, len, 0, x, y, big, cy > y ? cy : y, cy + ch - 1 < y + fh - 1 ? cy + ch - 1 : y + fh - 1, false};
    JDEC jd;
    jd.swap = 0;
    JRESULT r = jd_prepare(&jd, decIn, work, TJPGD_WORKSPACE_SIZE, &d);
    bool ok = false;
    if (r == JDR_OK && jd.width == kFrameW && jd.height == kFrameH) {
        const bool sw = tft.getSwapBytes();
        tft.setSwapBytes(true);
        const int skip = d.minY - y;   // source rows above the clip are not turned into pixels (lib_patch.py)
        jd_skip_above = (uint16_t)(skip > 0 ? (big ? skip * 2 / 3 : skip) : 0);
        r = jd_decomp(&jd, decOut, 0);
        jd_skip_above = 0;
        tft.setSwapBytes(sw);
        ok = r == JDR_OK || (r == JDR_INTR && d.stopped);
    }
    free(work);
    return ok;
}

// The picture area: the last frame, else black (+ the buffering bar).
void frameArea(const State& s) {
    if (!Display::clipHits(kFrameX, kFrameY, kFrameW, kFrameH)) return;
    size_t len = 0;
    const uint8_t* f = mainMediaFrame(len);
    if (s.play == ST_BUFFER || !f || !decode(f, len, kFrameX, kFrameY, false)) {
        tft.fillRect(kFrameX, kFrameY, kFrameW, kFrameH, C::BLACK);
        if (s.play == ST_BUFFER) XP::progress(24, 95, 120, 14, (float)s.buffer, kBufBlock);   // pixelBar, 0–100
    }
}

// ── the control band ──
void thumb(int x, int y, int h) {
    tft.fillRect(x, y, 7, h, kThumbEdge);
    tft.fillRect(x + 1, y + 1, 5, h - 2, kThumbFace);
    tft.drawFastHLine(x + 1, y + h - 3, 5, kThumbShade);
}
void statusLine(const State& s) {
    if (!Display::clipHits(2, 165, 236, 13)) return;
    tft.fillRect(3, 165, 234, 13, C::BODY);
    char t[24];
    if (s.play == ST_BUFFER) snprintf_P(t, sizeof(t), PSTR("Đang đệm: %u%%"), (unsigned)s.buffer);
    else if (s.play == ST_PLAYING) strcpy_P(t, PSTR("Đang phát"));
    else if (s.play == ST_PAUSED) strcpy_P(t, PSTR("Tạm dừng"));
    else strcpy_P(t, PSTR("Đã dừng"));
    text(t, 6, 165, C::BLACK, C::BODY);
    timeText(s, t, sizeof(t));
    text(t, 234, 165, C::BLACK, C::BODY, TR_DATUM);
}
void seekBar(const State& s) {
    if (!Display::clipHits(kSeekX, 178, kSeekW + 2, 11)) return;
    tft.fillRect(kSeekX, 178, kSeekW + 2, 11, C::BODY);
    tft.fillRect(kSeekX, kSeekY, kSeekW, 4, C::FIELD_BORDER);
    tft.fillRect(kSeekX + 1, kSeekY + 1, kSeekW - 2, 2, C::WHITE);
    const int tx = seekThumbX(s);
    if (tx > 7) tft.fillRect(7, kSeekY + 1, tx - 7, 2, kFill);
    thumb(tx, 178, 11);
}
void buttons(const State& s) {
    if (!Display::clipHits(6, 189, 92, 24)) return;
    tft.fillRect(6, 189, 92, 24, C::BODY);
    if (s.hot == H_PLAY) ICON_SWAP(PlayBtn, 6, 189, kPlayBase, kPlayHot);
    else ICON(PlayBtn, 6, 189);
    if (s.play == ST_PLAYING || s.play == ST_BUFFER) ICON(PauseGlyph, 16, 197);
    else ICON(PlayGlyph, 16, 197);
    ICON(SmallBtn, 36, 192);
    ICON(StopGlyph, 43, 199);
    ICON(SmallBtn, 58, 192);
    ICON(PrevGlyph, 65, 198);
    ICON(SmallBtn, 80, 192);
    ICON(NextGlyph, 87, 198);
}
void volume(const State& s) {
    if (!Display::clipHits(147, 193, 90, 15)) return;
    tft.fillRect(147, 193, 90, 15, C::BODY);
    ICON(Speaker, 150, 197);
    if (s.mute) {   // XP: the speaker crossed out
        tft.drawLine(149, 196, 157, 204, C::RED);
    }
    tft.fillRect(kVolX, kVolY, kVolW, 3, C::FIELD_BORDER);
    tft.drawFastHLine(kVolX + 1, kVolY + 1, kVolW - 2, C::WHITE);
    thumb(volThumbX(s), 194, 13);
}
void controls(const State& s) {
    if (!Display::clipHits(2, 164, 236, 50)) return;
    tft.drawFastHLine(2, 164, 236, C::MENU_BORDER);
    statusLine(s);
    seekBar(s);
    buttons(s);
    volume(s);
}

// ── the playlist (Đang phát) ──
void playlist(const State& s) {
    if (!Display::clipHits(166, 40, 72, 124)) return;
    tft.drawRect(166, 40, 72, 124, C::FIELD_BORDER);
    tft.fillRect(167, 41, 70, 122, C::WHITE);
    XP::pushButton(168, 42, 68, 21, F_("Thư viện"), s.hot == H_LIBBTN ? XP::BTN_HOT : XP::BTN_UP);
    for (int k = 0; k < kPlRows && k < s.n; k++) {
        const int y = kPlRowY + kPlRowH * k;
        if (!Display::clipHits(167, y, 70, kPlRowH)) continue;
        char t[48];
        cut(s.items[k].title, 9, t, sizeof(t));
        const bool lit = k == s.sel && k != s.cur, cur = k == s.cur;
        if (lit) tft.fillRect(167, y, 70, kPlRowH, C::SELECT);
        text(t, 171, y + 1, lit ? C::WHITE : cur ? kCurrent : C::BLACK, lit ? C::SELECT : C::WHITE, TL_DATUM,
             cur ? "JBMono-12B" : "JBMono-11");
    }
}

// ── Thư viện ──
void libRow(const State& s, int r, int line) {
    const int y = kLibRowY + kLibRowH * line;
    const int w = scrolls(s) ? 212 : 230;
    if (!Display::clipHits(5, y, w, kLibRowH)) return;
    const bool lit = r == s.sel;
    const uint16_t bg = lit ? C::SELECT : C::WHITE, fg = lit ? C::WHITE : C::BLACK;
    tft.fillRect(5, y, w, kLibRowH, bg);
    if (r >= s.n) return;
    ICON(Video16, 8, y + 1);
    char t[48];
    cut(s.items[r].title, scrolls(s) ? 16 : 18, t, sizeof(t));
    text(t, 28, y + 2, fg, bg);
    clock((uint32_t)s.items[r].secs * 1000, t, sizeof(t));
    text(t, scrolls(s) ? 212 : 230, y + 2, fg, bg, TR_DATUM);
}
void libBody(const State& s) {
    if (!Display::clipHits(5, 82, 230, 113)) return;
    tft.fillRect(5, 82, 230, 113, C::WHITE);
    if (!s.n) {
        text(F_("Chưa có video."), 120, 112, C::LABEL, C::WHITE, TC_DATUM);
        text(F_("Thêm video trên app"), 120, 126, C::LABEL, C::WHITE, TC_DATUM);
        text(F_("glimmer ở điện thoại."), 120, 140, C::LABEL, C::WHITE, TC_DATUM);
        return;
    }
    for (int k = 0; k < kLibRows && s.top + k < s.n; k++) libRow(s, s.top + k, k);
    if (scrolls(s)) {
        const int track = 113 - 32, th = track * kLibRows / s.n < 8 ? 8 : track * kLibRows / s.n;
        const int maxTop = s.n - kLibRows;
        XP::vScroll(218, 82, 113, 98 + (track - th) * s.top / (maxTop ? maxTop : 1), th);
    }
}
void statusCells(const char* left, const char* right) {
    if (!Display::clipHits(2, 196, 236, 18)) return;
    tft.fillRect(2, 196, 236, 18, C::BODY);
    tft.drawFastHLine(2, 196, 236, C::DIM);
    const int xs[2] = {3, 152}, ws[2] = {148, 85};
    const char* ts[2] = {left, right};
    for (int i = 0; i < 2; i++) {
        const int x = xs[i], w = ws[i];
        tft.drawFastHLine(x, 199, w - 1, C::DIM);
        tft.drawFastVLine(x, 199, 13, C::DIM);
        tft.drawFastHLine(x, 211, w - 1, C::WHITE);
        tft.drawFastVLine(x + w - 2, 199, 13, C::WHITE);
        text(ts[i], x + 4, 199, C::BLACK, C::BODY);
    }
}
void library(const State& s) {
    if (Display::clipHits(2, 40, 236, 24)) {
        ICON(Video16, 6, 44);
        text(F_("Video của tôi"), 26, 45, kNavy, C::BODY, TL_DATUM, "JBMono-12B");
        XP::pushButton(160, 41, 76, 21, F_("Đang phát"), s.hot == H_NOWBTN ? XP::BTN_HOT : XP::BTN_UP);
    }
    if (Display::clipHits(4, 64, 232, 18)) {
        tft.drawRect(4, 64, 232, 132, C::FIELD_BORDER);
        tft.fillRect(5, 65, 230, 15, C::BODY);
        tft.drawFastHLine(5, 80, 230, kRule);
        tft.drawFastHLine(5, 81, 230, C::MENU_BORDER);
        tft.drawFastVLine(156, 68, 10, C::MENU_BORDER);
        text(F_("Tên"), 10, 66, C::BLACK, C::BODY);
        text(F_("Thời lượng"), 162, 66, C::BLACK, C::BODY);
    }
    if (Display::clipHits(4, 64, 232, 132)) {
        tft.drawFastVLine(4, 64, 132, C::FIELD_BORDER);
        tft.drawFastVLine(235, 64, 132, C::FIELD_BORDER);
    }
    libBody(s);
    char a[16];
    snprintf_P(a, sizeof(a), PSTR("%u video"), (unsigned)s.n);
    statusCells(a, F_("Thư viện"));
}

// ── the boxes (as the Run box: the window's own) ──
constexpr uint16_t kBand[4] = {0x3CBF, 0x2C1E, 0x1B5D, 0x0ADB};
void boxFrame(int y, int h) {
    tft.fillRect(8, y, 224, h, C::FRAME);
    for (int i = 0; i < 4; i++) tft.fillRect(8, y + 5 * i, 224, 5, kBand[i]);
    tft.fillRect(10, y + 20, 220, h - 22, C::BODY);
    text(F_("Windows Media Player"), 14, y + 3, C::WHITE, kBand[1], TL_DATUM, "JBMono-12B");
    tft.fillRect(214, y + 3, 14, 14, C::CLOSE);
    for (int i = 0; i < 8; i++) {
        tft.drawPixel(217 + i, y + 6 + i, C::WHITE);
        tft.drawPixel(224 - i, y + 6 + i, C::WHITE);
    }
}
void noPhone(const State& s) {
    if (!Display::clipHits(8, 44, 224, 150)) return;
    boxFrame(44, 150);
    ICON(Warn32, 18, 74);
    text(F_("Không kết nối được thư"), 56, 72, C::BLACK, C::BODY);
    text(F_("viện trên điện thoại."), 56, 85, C::BLACK, C::BODY);
    text(F_("Mở app glimmer trên"), 56, 111, C::BLACK, C::BODY);
    text(F_("điện thoại, cùng Wi-Fi"), 56, 124, C::BLACK, C::BODY);
    text(F_("với máy này."), 56, 137, C::BLACK, C::BODY);
    XP::pushButton(68, 162, 64, 21, F_("Thử lại"), XP::BTN_HOT);   // the default button (XPWMPNoPhone): Enter = Thử lại
    XP::pushButton(138, 162, 52, 21, F_("OK"), s.hot == H_OK ? XP::BTN_HOT : XP::BTN_UP);
}
void playError(const State& s) {
    if (!Display::clipHits(8, 56, 224, 120)) return;
    boxFrame(56, 120);
    ICON(Err32, 18, 86);
    text(F_("Không phát được"), 56, 84, C::BLACK, C::BODY);
    char t[64], n[40];
    cut(s.cur >= 0 && s.cur < s.n ? s.items[s.cur].title : "", 10, n, sizeof(n));
    snprintf_P(t, sizeof(t), PSTR("'%s'. Video hỏng"), n);
    text(t, 56, 98, C::BLACK, C::BODY);
    text(F_("hoặc app đã dừng"), 56, 112, C::BLACK, C::BODY);
    text(F_("giữa chừng."), 56, 126, C::BLACK, C::BODY);
    XP::pushButton(94, 148, 52, 21, F_("OK"), XP::BTN_HOT);
}

void menuBar() {
    const Drop::Bar b = Drop::barOf(XPCore::PROG_MEDIA);
    XP::menuBar(b.labels, b.chars, b.n, -1);
}

// ── full screen's bar (0, 212, 240×28) ──
void fullBar(const State& s) {
    if (!Display::clipHits(0, 212, 240, 28)) return;
    tft.fillRect(0, 212, 240, 28, kNavy);
    tft.drawFastHLine(0, 212, 240, kFill);
    if (s.hot == H_FULL_PLAY) ICON_SWAP(PlayBtn, 6, 214, kPlayBase, kPlayHot);
    else ICON(PlayBtn, 6, 214);
    if (s.play == ST_PLAYING || s.play == ST_BUFFER) ICON(PauseGlyph, 16, 222);
    else ICON(PlayGlyph, 16, 222);
    ICON(SmallBtn, 36, 217);
    ICON(StopGlyph, 43, 224);
    tft.fillRect(60, 224, 100, 4, C::FIELD_BORDER);
    tft.fillRect(61, 225, 98, 2, C::WHITE);
    const int fill = s.durMs && s.cur >= 0 && s.play != ST_STOPPED && s.play != ST_ENDED
                         ? (int)((uint64_t)(s.posMs > s.durMs ? s.durMs : s.posMs) * 98 / s.durMs) : 0;
    if (fill) tft.fillRect(61, 225, fill, 2, kFill);
    thumb(61 + fill, 221, 11);
    char t[12];
    clock(s.play == ST_STOPPED || s.play == ST_ENDED ? 0 : s.posMs, t, sizeof(t));
    text(t, 234, 220, C::WHITE, kNavy, TR_DATUM);
}

}  // namespace

bool chMediaEnabled(const ChannelCtx&) { return true; }

void chMediaDraw(const ChannelCtx&) {
    XP::window(F_("Windows Media Player"), XPCore::ICON_WMP, false);
    menuBar();
    const State* s = mainMedia();
    if (!s) return;
    if (s->pane == PANE_LIBRARY) {
        library(*s);
    } else {
        if (Display::clipHits(2, 40, 164, 124)) {
            tft.drawFastHLine(2, 39, 236, C::WHITE);
            tft.fillRect(2, 40, 164, 124, C::BLACK);
        }
        frameArea(*s);
        playlist(*s);
        controls(*s);
    }
    if (s->box == BOX_NOPHONE) noPhone(*s);
    else if (s->box == BOX_ERROR) playError(*s);
}

// A new frame / state from the app (main.cpp's pump): only what changed repaints.
void chMediaFrame(bool picture, bool status, bool seek, bool buttonsToo, bool list) {
    const State* s = mainMedia();
    if (!s || s->pane != PANE_NOW || s->box) return;
    if (picture) frameArea(*s);
    if (status) statusLine(*s);
    if (seek) seekBar(*s);
    if (buttonsToo) { buttons(*s); volume(*s); }
    if (list) playlist(*s);
}
void chMediaList() {   // the selection / scroll moved
    const State* s = mainMedia();
    if (!s) return;
    if (s->pane == PANE_LIBRARY) libBody(*s);
    else playlist(*s);
}

// The mouse over a button (XP's hot ring). True = it repainted.
bool chMediaPointer(int x, int y) {
    State* s = mainMedia();
    if (!s || s->full) return false;
    const int h = x >= 0 ? hitAt(*s, x, y) : H_NONE;
    const int8_t hot = hotable(h) ? (int8_t)h : -1;
    if (hot == s->hot) return false;
    const int8_t was = s->hot;
    s->hot = hot;
    for (int k : {(int)was, (int)hot}) {
        if (k == H_PLAY) buttons(*s);
        else if (k == H_LIBBTN) XP::pushButton(168, 42, 68, 21, F_("Thư viện"), s->hot == H_LIBBTN ? XP::BTN_HOT : XP::BTN_UP);
        else if (k == H_NOWBTN) XP::pushButton(160, 41, 76, 21, F_("Đang phát"), s->hot == H_NOWBTN ? XP::BTN_HOT : XP::BTN_UP);
        else if (k == H_OK && s->box == BOX_NOPHONE)
            XP::pushButton(138, 162, 52, 21, F_("OK"), s->hot == H_OK ? XP::BTN_HOT : XP::BTN_UP);
    }
    return true;
}

// ── Toàn màn hình (channel MediaFull, no taskbar) ──
bool chMediaFullEnabled(const ChannelCtx&) { const State* s = mainMedia(); return s && s->full; }
void chMediaFullDraw(const ChannelCtx&) {
    const State* s = mainMedia();
    if (Display::clipHits(0, 0, 240, kFullY)) tft.fillRect(0, 0, 240, kFullY, C::BLACK);
    if (Display::clipHits(0, kFullY + kFullH, 240, 240 - kFullY - kFullH))
        tft.fillRect(0, kFullY + kFullH, 240, 240 - kFullY - kFullH, C::BLACK);
    size_t len = 0;
    const uint8_t* f = mainMediaFrame(len);
    if (Display::clipHits(0, kFullY, 240, kFullH) && (!f || !decode(f, len, kFullX, kFullY, true)))
        tft.fillRect(0, kFullY, 240, kFullH, C::BLACK);
    if (s && mainMediaBar()) fullBar(*s);
}
void chMediaFullFrame(bool bar) {
    const State* s = mainMedia();
    if (!s) return;
    size_t len = 0;
    const uint8_t* f = mainMediaFrame(len);
    if (f) decode(f, len, kFullX, kFullY, true);
    if (bar && mainMediaBar()) fullBar(*s);
}
void chMediaFullBar(bool on) {   // the bar shows / goes (under it: black, the picture ends at y 210)
    const State* s = mainMedia();
    if (!s) return;
    if (on) fullBar(*s);
    else tft.fillRect(0, 212, 240, 28, C::BLACK);
}
