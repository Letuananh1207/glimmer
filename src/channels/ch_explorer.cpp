// Explorer — XP "Windows Explorer" for Máy tính / Ảnh của tôi / Thùng rác (P-2026-11-28.32, screen_specs §17
// XP-Explorer; P-2026-11-29.36 XP-Explorer-Bar|PhotosBar|TrashBar: XP's menu bar + Standard Buttons). A system
// program: one window, three places (the title = the place); no address bar / task pane (no room). The device
// works it (input stage 5): places, selection, scroll, Quay lại / Tiến (4 places each) / Lên, the confirm box.
//
//   menu bar    Tệp · Sửa · Xem · Công cụ · Trợ giúp (2, 22, 236×18) — drop-downs: xp_menu.cpp (P-2026-11-29.37)
//   toolbar     (2, 40, 236×24) BODY, rule y 63: ◀ Quay lại ▾ · ▶ · Lên | Xem ▾ (grey = nothing to go to)
//   body        white (2, 64, 236×132); status bar 2 sunken cells x 3–150 / 152–236
//   Máy tính    Ổ đĩa: drive 32×23, Bộ nhớ (C:) + bar + "trống 412 KB / 1 MB"; Thư mục: Ảnh của tôi, Hình nền
//   Ảnh của tôi thumbnails 1/4 (47×47) in 51×51 frames, 3 a row (cells 70×72), names under them; the 2nd row shows
//               in part; scroll bar (222, 64, 16×132); selected = xpSelect. Xem › Chi tiết (P-.37): ListView
//               Tên | Cỡ | Loại, rows 18 from y 84 (6 shown), scroll bar (217, 84, 16×109)
//   Thùng rác   BODY band: Dọn sạch Thùng rác / Khôi phục (dim when empty) + Details list Tên | Cỡ | Đã xoá
//   confirm     XP's Confirm File Delete box over the window (Có preselected, Không)
//   Tài liệu của tôi (P-2026-11-29.44 XP-Explorer-Docs): Thư mục — Ảnh của tôi, Ghi chú "<N> tệp"
//   Kết nối mạng (XP-Explorer-Net, XP's Network Connections): Không dây — Kết nối không dây, its state, the SSID
//
// Repaint-safe: each thumbnail decodes only when the clip covers it.

#include "channel.h"
#include "display.h"
#include "theme.h"
#include "utf8.h"
#include "xp.h"
#include "xp_core.h"
#include "explorer_core.h"
#include "media_core.h"
#include "photos.h"
#include "trash.h"
#include "wallpaper.h"
#include "desk_icons.h"
#include "xp_icons.h"
#include "start_icons.h"
#include "notes.h"
#include <ESP8266WiFi.h>
#include <time.h>

namespace C = Theme::XP;
using namespace ExplorerCore;

extern const ExplorerCore::View& mainExplorerView();
extern MediaCore::State* mainMedia();       // P-2026-11-29.46: Video của tôi = the app's list (nullptr: none yet)
extern int mainVideoCount();                //   how many the app listed last (−1 = not asked yet)

static constexpr uint16_t kFrame = 0xAD53, kRule = 0xD69A;            // #ACA899 #D0D0BF
static View   s_view;
static int8_t s_hot = -1;                                             // 0 Dọn sạch, 1 Khôi phục, 2 Không
// Read once per full paint, kept for the cursor repaints (each was a LittleFS walk / file reads: 20–50 ms a move).
static uint32_t s_fsFree = 0, s_fsTotal = 0, s_bytes = 0;            // Bộ nhớ (C:); Ảnh của tôi / Thùng rác bytes
static int8_t   s_notes = 0;                                          // Ghi chú's files

struct P { char b[48]; explicit P(PGM_P s) { strncpy_P(b, s, sizeof(b)); b[sizeof(b) - 1] = 0; } };
#define F_(s) (P(PSTR(s)).b)

template <typename Run>
static void runs(const Run* r, int n, const uint16_t* pal, int x0, int y0) {
    for (int k = 0; k < n; k++) {
        Run q; memcpy_P(&q, &r[k], sizeof(q));
        tft.fillRect(x0 + q.x, y0 + q.y, q.w, 1, pgm_read_word(&pal[q.c]));
    }
}
#define ICON(NS, N, X, Y) runs(NS::k##N##Runs, NS::k##N##RunCount, NS::k##N##Pal, (X), (Y))

// The same, mirrored left ↔ right (Tiến = Quay lại's arrow turned round).
template <typename Run>
static void runsFlip(const Run* r, int n, const uint16_t* pal, int x0, int y0, int w) {
    for (int k = 0; k < n; k++) {
        Run q; memcpy_P(&q, &r[k], sizeof(q));
        tft.fillRect(x0 + w - q.x - q.w, y0 + q.y, q.w, 1, pgm_read_word(&pal[q.c]));
    }
}
#define ICON_FLIP(NS, N, X, Y) runsFlip(NS::k##N##Runs, NS::k##N##RunCount, NS::k##N##Pal, (X), (Y), NS::k##N##W)

static void text(const char* t, int x, int y, uint16_t fg, uint16_t bg, const char* font = "JBMono-11",
                 uint8_t datum = TL_DATUM) {
    Display::useFont(font);
    tft.setTextDatum(datum);
    tft.setTextColor(fg, bg);
    tft.drawString(t, x, y);
}

// The window's icon (and so its title, XPCore::frameOf) follows the place it shows.
XPCore::Icon chExplorerPlaceIcon(uint8_t place) {
    if (place == PLACE_PHOTOS) return XPCore::ICON_PICTURES;
    if (place == PLACE_TRASH) return Trash::count() ? XPCore::ICON_TRASH_FULL : XPCore::ICON_TRASH;
    if (place == PLACE_DOCS) return XPCore::ICON_DOCS;
    if (place == PLACE_NET) return XPCore::ICON_NET;
    if (place == PLACE_VIDEOS) return XPCore::ICON_VIDEO;   // P-2026-11-29.46
    return XPCore::ICON_COMPUTER;
}

// ── status bar: 2 sunken cells ──
static void statusCells(const char* left, const char* right) {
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

// ── menu bar + Standard Buttons (P-2026-11-29.36) ──
const char kExpMenu[] PROGMEM = "Tệp|Sửa|Xem|Công cụ|Trợ giúp";
static constexpr uint8_t kExpMenuChars[5] = {3, 3, 3, 7, 8};

static void dropArrow(int x, int y, uint16_t c) {   // ▾ 5×3
    tft.drawFastHLine(x, y, 5, c);
    tft.drawFastHLine(x + 1, y + 1, 3, c);
    tft.drawPixel(x + 2, y + 2, c);
}

static void toolbar() {
    if (!Display::clipHits(2, 40, 236, 24)) return;
    tft.fillRect(2, 40, 236, 23, C::BODY);
    tft.drawFastHLine(2, 63, 236, kFrame);
    const bool back = s_view.nBack > 0, fwd = s_view.nFwd > 0;
    if (back) ICON(XpIcons, ExpBack, 6, 44);
    else ICON_FLIP(XpIcons, ExpFwdOff, 6, 44);
    text(F_("Quay lại"), 24, 46, back ? C::BLACK : C::DIM, C::BODY);
    dropArrow(84, 50, back ? C::BLACK : C::DIM);
    if (fwd) ICON_FLIP(XpIcons, ExpBack, 94, 44);
    else ICON(XpIcons, ExpFwdOff, 94, 44);
    ICON(XpIcons, ExpUp, 116, 44);
    tft.drawFastVLine(138, 43, 18, kFrame);
    tft.drawFastVLine(139, 43, 18, C::WHITE);
    ICON(XpIcons, ExpViews, 144, 44);
    dropArrow(162, 50, C::BLACK);
}

// ── Máy tính ──
static void groupHead(const char* t, int y) {
    text(t, 8, y, C::GROUP_LABEL, C::WHITE, "JBMono-12B");
    tft.drawFastHLine(8, y + 15, 140, C::DIVIDER_FADE);
    tft.drawFastHLine(148, y + 15, 40, C::DIVIDER);
}

static uint32_t photosBytes() {
    uint32_t b = 0;
    for (int i = 0; i < Photos::total(); i++) b += Photos::size(i);
    return b;
}

static void placeComputer() {   // P-2026-11-29.36: under the toolbar, the folders one line each (as XP's tiles)
    char b[40];
    if (Display::clipHits(2, 64, 236, 60)) {
        groupHead(F_("Ổ đĩa"), 66);
        ICON(XpIcons, Drive, 10, 86);
        text(F_("Bộ nhớ (C:)"), 48, 84, C::BLACK, C::WHITE);
        const uint32_t fr = s_fsFree, tot = s_fsTotal;
        tft.drawRect(48, 97, 122, 10, C::FIELD_BORDER);
        tft.fillRect(49, 98, 120, 8, C::WHITE);
        tft.fillRect(49, 98, driveUsedW(fr, tot), 8, C::USER_SEL);
        driveText(fr, tot, b, sizeof(b));
        text(b, 48, 110, C::LABEL, C::WHITE);
    }
    if (Display::clipHits(2, 124, 236, 72)) {
        groupHead(F_("Thư mục"), 126);
        ICON(XpIcons, Folder, 10, 146);                          // P-2026-11-29.44: Tài liệu của tôi (was Ảnh của tôi)
        text(F_("Tài liệu của tôi"), 48, 151, C::BLACK, C::WHITE);
        ICON(XpIcons, Folder, 10, 171);
        text(F_("Hình nền"), 48, 176, C::BLACK, C::WHITE);
    }
    statusCells(F_("3 đối tượng"), F_("Máy tính"));
}

// ── Tài liệu của tôi (P-2026-11-29.44 XP-Explorer-Docs) ──
// A row's name, xpSelect behind it when selected (as XP's tiles).
static void rowName(const char* t, int x, int y, bool lit) {
    Display::useFont("JBMono-11");
    const int tw = tft.textWidth(t);
    if (lit) tft.fillRect(x - 2, y - 1, tw + 4, 14, C::SELECT);
    text(t, x, y, lit ? C::WHITE : C::BLACK, lit ? C::SELECT : C::WHITE);
}

// P-2026-11-29.46 (XPExplorerDocsVideo): Ảnh của tôi y 82, Video của tôi y 112 (<N> tệp when the app's list is
// known), Ghi chú y 148.
static void docsRow(int i) {
    const int y = i == 0 ? 82 : i == 1 ? 112 : 148, h = i == 0 ? 30 : 36;
    if (!Display::clipHits(8, y, 222, h)) return;
    tft.fillRect(8, y, 222, h, C::WHITE);
    const bool lit = s_view.sel == i;
    if (i == 0) {
        ICON(XpIcons, PicFolder, 10, 86);
        rowName(F_("Ảnh của tôi"), 48, 90, lit);
        return;
    }
    char b[20];
    if (i == 1) {
        ICON(XpIcons, VideoDir, 10, 116);
        rowName(F_("Video của tôi"), 48, 120, lit);
        if (mainVideoCount() >= 0) {
            snprintf_P(b, sizeof(b), PSTR("%d tệp"), mainVideoCount());
            text(b, 48, 133, C::LABEL, C::WHITE);
        }
        return;
    }
    ICON(XpIcons, Folder, 10, 148);
    rowName(F_("Ghi chú"), 48, 152, lit);
    snprintf_P(b, sizeof(b), PSTR("%d tệp"), s_notes);
    text(b, 48, 165, C::LABEL, C::WHITE);
}

static void placeDocs() {
    if (Display::clipHits(2, 64, 236, 18)) groupHead(F_("Thư mục"), 66);
    docsRow(0);
    docsRow(1);
    docsRow(2);
    statusCells(F_("3 đối tượng"), F_("Tài liệu"));
}

// ── Video của tôi (P-2026-11-29.46 XPExplorerVideos): Details Tên | Thời lượng of the app's videos ──
static void videoRow(int r) {
    const MediaCore::State* m = mainMedia();
    const int line = r - s_view.top;
    if (!m || line < 0 || line >= kVidRows) return;
    const int y = kVidRowY + kVidRowH * line;
    if (!Display::clipHits(7, y, 226, kVidRowH)) return;
    const bool lit = r == s_view.sel;
    const uint16_t bg = lit ? C::SELECT : C::WHITE, fg = lit ? C::WHITE : C::BLACK;
    tft.fillRect(7, y, 226, kVidRowH, bg);
    if (r >= m->n) return;
    ICON(XpIcons, Video16, 10, y + 1);
    char t[48];
    MediaCore::cut(m->items[r].title, 18, t, sizeof(t));
    text(t, 30, y + 3, fg, bg);
    MediaCore::clock((uint32_t)m->items[r].secs * 1000, t, sizeof(t));
    Display::useFont("JBMono-11");
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(fg, bg);
    tft.drawString(t, 228, y + 3);
}
static void placeVideos() {
    const MediaCore::State* m = mainMedia();
    const int n = m ? m->n : 0;
    if (Display::clipHits(6, 66, 228, 18)) {
        tft.drawRect(6, 66, 228, 128, C::FIELD_BORDER);
        tft.fillRect(7, 67, 226, 15, C::BODY);
        tft.drawFastHLine(7, 82, 226, kRule);
        tft.drawFastHLine(7, 83, 226, kFrame);
        tft.drawFastVLine(156, 70, 10, kFrame);
        text(F_("Tên"), 12, 68, C::BLACK, C::BODY);
        text(F_("Thời lượng"), 162, 68, C::BLACK, C::BODY);
    }
    if (Display::clipHits(6, 66, 228, 128)) {
        tft.drawFastVLine(6, 66, 128, C::FIELD_BORDER);
        tft.drawFastVLine(233, 66, 128, C::FIELD_BORDER);
        tft.drawFastHLine(6, 193, 228, C::FIELD_BORDER);
    }
    for (int k = 0; k < kVidRows; k++) videoRow(s_view.top + k);
    char b[24];
    snprintf_P(b, sizeof(b), PSTR("%d đối tượng"), n);
    statusCells(b, F_("Điện thoại"));
}

// ── Kết nối mạng (XP-Explorer-Net) ──
static void netRow() {
    if (!Display::clipHits(9, 82, 211, 44)) return;
    const bool lit = s_view.sel == 0;
    const uint16_t bg = lit ? C::SELECT : C::WHITE, fg = lit ? C::WHITE : C::BLACK;
    tft.fillRect(9, 82, 211, 44, bg);
    ICON(XpIcons, NetConn, 12, 86);
    const bool on = WiFi.status() == WL_CONNECTED;
    if (on) ICON(XpIcons, NetWave, 38, 86);
    text(F_("Kết nối không dây"), 50, 84, fg, bg);
    text(on ? F_("Đã kết nối") : F_("Chưa kết nối"), 50, 98, fg, bg);
    char ssid[34];
    Utf8::copy(ssid, sizeof(ssid), WiFi.SSID().c_str());
    Display::useFont("JBMono-11");
    XP::fitText(ssid, 166);
    text(ssid, 50, 111, fg, bg);
}

static void placeNet() {
    if (Display::clipHits(2, 64, 236, 18)) groupHead(F_("Không dây"), 66);
    netRow();
    statusCells(F_("1 đối tượng"), F_("Kết nối mạng"));
}

// ── Ảnh của tôi ──
static void thumb(int i) {
    int x, y;
    if (!thumbCell(i, s_view.top, x, y) || !Display::clipHits(x, y, kCellW, kCellH)) return;
    const bool lit = i == s_view.sel;
    // The cell, cut at the scroll area's bottom (y 196): the 2nd row shows in part, the status bar stays.
    const int h = y + kCellH > 196 ? 196 - y : kCellH;
    tft.fillRect(x, y, kCellW, h, C::WHITE);
    tft.drawRect(x + 9, y, 51, 51, lit ? C::SELECT : kFrame);
    tft.fillRect(x + 10, y + 1, 49, 49, C::WHITE);
    Photos::drawThumb(i, x + 11, y + 2);
    if (y + 54 + 13 > 196) return;   // the name falls under the status bar
    char file[16], shown[20];
    Photos::name(i, file, sizeof(file));
    shownName(file, shown, sizeof(shown));
    Display::useFont("JBMono-11");
    XP::fitText(shown, kCellW);
    if (lit) tft.fillRect(x + 7, y + 53, 55, 14, C::SELECT);
    text(shown, x + kCellW / 2, y + 54, lit ? C::WHITE : C::BLACK, lit ? C::SELECT : C::WHITE, "JBMono-11", TC_DATUM);
}

// ── Ảnh của tôi as Chi tiết (P-2026-11-29.37 XP-Ex-Details) ──
static void detRow(int i) {
    const int y = kDetRowY + kDetRowH * (i - s_view.top);
    if (i < s_view.top || i >= s_view.top + kDetRows || !Display::clipHits(7, y, 210, kDetRowH)) return;
    const bool lit = i == s_view.sel;
    const uint16_t bg = lit ? C::SELECT : C::WHITE, fg = lit ? C::WHITE : C::BLACK;
    tft.fillRect(7, y, 210, kDetRowH, bg);
    ICON(StartIcons, Photo, 10, y + 1);
    char file[16], b[20];
    Photos::name(i, file, sizeof(file));
    shownName(file, b, sizeof(b));
    text(b, 30, y + 2, fg, bg);
    sizeText(Photos::size(i), b, sizeof(b));
    text(b, 110, y + 2, fg, bg);
    text(F_("Ảnh JPEG"), 156, y + 2, fg, bg);
}

static void placeDetails() {
    if (Display::clipHits(6, 66, 228, 128)) {
        tft.drawRect(6, 66, 228, 128, C::FIELD_BORDER);
        tft.fillRect(7, 67, 226, 15, C::BODY);
        tft.drawFastHLine(7, 82, 226, kRule);
        tft.drawFastHLine(7, 83, 226, C::DIM);
        tft.fillRect(104, 70, 1, 10, C::DIM);
        tft.fillRect(150, 70, 1, 10, C::DIM);
        text(F_("Tên"), 12, 68, C::BLACK, C::BODY);
        text(F_("Cỡ"), 110, 68, C::BLACK, C::BODY);
        text(F_("Loại"), 156, 68, C::BLACK, C::BODY);
    }
    const int n = Photos::total();
    for (int i = s_view.top; i < n && i < s_view.top + kDetRows; i++) detRow(i);
    const Thumb t = detailsThumb(n, s_view.top);
    XP::vScroll(kDetBarX, kDetRowY, kDetBarH, t.y, t.h);
    char b[40];
    objectsText(n, s_bytes, true, b, sizeof(b));
    statusCells(b, F_("Ảnh của tôi"));
}

static void photosScroll() {
    const Thumb t = scrollThumb(Photos::total(), s_view.top);
    XP::vScroll(222, 64, 132, t.y, t.h);
}

static void placePhotos() {
    for (int i = 0; i < Photos::total(); i++) thumb(i);
    photosScroll();
    char b[40];
    objectsText(Photos::total(), s_bytes, true, b, sizeof(b));
    statusCells(b, F_("Ảnh của tôi"));
}

// ── Thùng rác ──
static void trashButtons() {
    const bool any = Trash::count() > 0;
    XP::pushButton(kEmptyBtn.x, kEmptyBtn.y, kEmptyBtn.w, kEmptyBtn.h, F_("Dọn sạch Thùng rác"),
                   !any ? XP::BTN_DIM : s_hot == 0 ? XP::BTN_HOT : XP::BTN_UP);
    XP::pushButton(kRestoreBtn.x, kRestoreBtn.y, kRestoreBtn.w, kRestoreBtn.h, F_("Khôi phục"),
                   !any ? XP::BTN_DIM : s_hot == 1 ? XP::BTN_HOT : XP::BTN_UP);
}

static void trashRow(int i, const Entry& e) {
    const int y = kRowY + kRowH * i;
    if (!Display::clipHits(7, y, 226, kRowH)) return;
    const bool lit = i == s_view.sel;
    const uint16_t bg = lit ? C::SELECT : C::WHITE, fg = lit ? C::WHITE : C::BLACK;
    tft.fillRect(7, y, 226, kRowH, bg);
    ICON(StartIcons, Photo, 10, y + 2);
    char b[20];
    shownName(e.name, b, sizeof(b));
    text(b, 30, y + 3, fg, bg);
    sizeText(e.size, b, sizeof(b));
    text(b, 110, y + 3, fg, bg);
    const time_t at = (time_t)e.at, now = time(nullptr);
    struct tm ta, tn;
    localtime_r(&at, &ta);
    localtime_r(&now, &tn);
    const long dayAt = ta.tm_year * 400L + ta.tm_yday, dayNow = tn.tm_year * 400L + tn.tm_yday;
    deletedText(e.at, dayAt, dayNow, ta.tm_hour * 60 + ta.tm_min, ta.tm_mday, ta.tm_mon + 1, b, sizeof(b));
    text(b, 168, y + 3, fg, bg);
}

static void placeTrash() {   // P-2026-11-29.36: the buttons' band under the toolbar, the list (6, 92, 228×102)
    if (Display::clipHits(2, 64, 236, 26)) tft.fillRect(2, 64, 236, 26, C::BODY);
    trashButtons();
    if (Display::clipHits(6, 92, 228, 102)) {
        tft.drawRect(6, 92, 228, 102, C::FIELD_BORDER);
        tft.fillRect(7, 93, 226, 100, C::WHITE);
        tft.fillRect(7, 93, 226, 15, C::BODY);
        tft.drawFastHLine(7, 108, 226, kRule);
        tft.drawFastHLine(7, 109, 226, C::DIM);
        tft.fillRect(104, 96, 1, 10, C::DIM);
        tft.fillRect(162, 96, 1, 10, C::DIM);
        text(F_("Tên"), 12, 95, C::BLACK, C::BODY);
        text(F_("Cỡ"), 110, 95, C::BLACK, C::BODY);
        text(F_("Đã xoá"), 168, 95, C::BLACK, C::BODY);
    }
    Entry e;
    for (int i = 0; i < Trash::count() && i < kRowsShown; i++)
        if (Display::clipHits(7, kRowY + kRowH * i, 226, kRowH) && Trash::at(i, e)) trashRow(i, e);   // a file read each
    char b[40];
    objectsText(Trash::count(), s_bytes, true, b, sizeof(b));
    statusCells(b, F_("Thùng rác"));
}

// ── Confirm File Delete ──
static void confirmBox() {
    if (!Display::clipHits(18, 60, 204, 104)) return;
    tft.fillRect(18, 60, 204, 104, C::FRAME);
    static const uint16_t kBand[4] = {0x3CBF, 0x2C1E, 0x1B5D, 0x0ADB};   // #3D95FF #2B80F5 #1C6BE8 #0F5BDC
    for (int i = 0; i < 4; i++) tft.fillRect(18, 60 + 5 * i, 204, 5, kBand[i]);
    tft.fillRect(20, 80, 200, 82, C::BODY);
    char t[40];
    strncpy_P(t, PSTR("Xác nhận xoá tệp"), sizeof(t)); t[sizeof(t) - 1] = 0;
    Display::useFont("JBMono-12B");
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(C::WHITE, kBand[1]);   // anti-aliased against the middle band (no pixel read-back)
    tft.drawString(t, 24, 63);
    tft.fillRect(204, 63, 14, 14, C::CLOSE);
    for (int i = 0; i < 8; i++) {
        tft.drawPixel(207 + i, 66 + i, C::WHITE);
        tft.drawPixel(214 - i, 66 + i, C::WHITE);
    }
    ICON(XpIcons, TrashFull, 28, 92);
    char a[40];
    if (s_view.confirm == CONFIRM_EMPTY) {
        snprintf_P(a, sizeof(a), PSTR("Xoá hẳn %d mục?"), Trash::count());
        text(a, 68, 97, C::BLACK, C::BODY);
    } else if (s_view.confirm == CONFIRM_PURGE) {          // P-2026-11-29.33: one bin row, for good (XP)
        Entry e;
        char shown[20];
        if (!Trash::at(s_view.sel, e)) e.name[0] = 0;
        shownName(e.name, shown, sizeof(shown));
        snprintf_P(a, sizeof(a), PSTR("Xoá hẳn '%s'?"), shown);
        text(a, 68, 97, C::BLACK, C::BODY);
    } else {
        char file[16], shown[20];
        Photos::name(s_view.sel, file, sizeof(file));
        shownName(file, shown, sizeof(shown));
        snprintf_P(a, sizeof(a), PSTR("Chuyển '%s'"), shown);
        text(a, 68, 90, C::BLACK, C::BODY);
        text(F_("vào Thùng rác?"), 68, 104, C::BLACK, C::BODY);
    }
    XP::pushButton(kYesBtn.x, kYesBtn.y, kYesBtn.w, kYesBtn.h, F_("Có"), XP::BTN_HOT);   // the default button
    XP::pushButton(kNoBtn.x, kNoBtn.y, kNoBtn.w, kNoBtn.h, F_("Không"), s_hot == 2 ? XP::BTN_HOT : XP::BTN_UP);
}

// ── channel ──

bool chExplorerEnabled(const ChannelCtx&) { return true; }

void chExplorerDraw(const ChannelCtx&) {
    if (!Display::repainting()) {
        s_view = mainExplorerView();
        if (s_view.place >= PLACE_COUNT) s_view.place = PLACE_COMPUTER;
        // What the place's text needs from the filesystem, once (the cursor's repaints reuse it).
        if (s_view.place == PLACE_COMPUTER) { s_fsFree = Photos::fsFree(); s_fsTotal = Photos::fsTotal(); }
        else if (s_view.place == PLACE_PHOTOS) s_bytes = photosBytes();
        else if (s_view.place == PLACE_TRASH) s_bytes = Trash::bytes();
        else if (s_view.place == PLACE_DOCS) {
            Notes::Info all[Notes::kMaxFiles];
            s_notes = (int8_t)Notes::list(all, Notes::kMaxFiles);
        }
    }
    XPCore::explorerIcon() = chExplorerPlaceIcon(s_view.place);
    const XPCore::WinFrame f = XPCore::frameOf("Explorer");
    XP::window(f.title, f.icon, false);
    XP::menuBar(kExpMenu, kExpMenuChars, 5, -1);
    toolbar();
    if (Display::clipHits(2, 64, 236, 132)) tft.fillRect(2, 64, 236, 132, C::WHITE);
    switch (s_view.place) {
        case PLACE_PHOTOS: if (s_view.details) placeDetails(); else placePhotos(); break;
        case PLACE_TRASH:  placeTrash(); break;
        case PLACE_DOCS:   placeDocs(); break;
        case PLACE_NET:    placeNet(); break;
        case PLACE_VIDEOS: placeVideos(); break;
        default:           placeComputer(); break;
    }
    if (s_view.confirm != CONFIRM_NONE) confirmBox();
}

// A new view from the app, on screen: only the selection moved in the same place without a box → those
// items repaint; anything else → the caller repaints the window (false).
bool chExplorerSet(const View& v) {
    if (v.place != s_view.place || v.top != s_view.top || v.confirm != s_view.confirm
        || v.place == PLACE_COMPUTER || v.nBack != s_view.nBack || v.nFwd != s_view.nFwd
        || v.details != s_view.details) return false;
    const int8_t was = s_view.sel;
    s_view = v;
    if (was == v.sel) return true;
    if (v.place == PLACE_PHOTOS && v.details) {
        if (was >= 0) detRow(was);
        if (v.sel >= 0) detRow(v.sel);
    } else if (v.place == PLACE_PHOTOS) {
        if (was >= 0) thumb(was);
        if (v.sel >= 0) thumb(v.sel);
    } else if (v.place == PLACE_DOCS) {
        if (was >= 0) docsRow(was);
        if (v.sel >= 0) docsRow(v.sel);
    } else if (v.place == PLACE_NET) {
        netRow();
    } else if (v.place == PLACE_VIDEOS) {
        if (was >= 0) videoRow(was);
        if (v.sel >= 0) videoRow(v.sel);
    } else {
        Entry e;
        if (was >= 0 && was < kRowsShown && Trash::at(was, e)) trashRow(was, e);
        if (v.sel >= 0 && v.sel < kRowsShown && Trash::at(v.sel, e)) trashRow(v.sel, e);
    }
    return true;
}

// The mouse over Dọn sạch / Khôi phục (Thùng rác) or Không (the box): XP's hot ring.
bool chExplorerPointer(int x, int y) {
    int8_t hot = -1;
    if (x >= 0) {
        if (s_view.confirm != CONFIRM_NONE) { if (in(kNoBtn, x, y)) hot = 2; }
        else if (s_view.place == PLACE_TRASH && Trash::count()) {
            if (in(kEmptyBtn, x, y)) hot = 0;
            else if (in(kRestoreBtn, x, y)) hot = 1;
        }
    }
    if (hot == s_hot) return false;
    s_hot = hot;
    if (s_view.confirm != CONFIRM_NONE) {
        XP::pushButton(kNoBtn.x, kNoBtn.y, kNoBtn.w, kNoBtn.h, F_("Không"), s_hot == 2 ? XP::BTN_HOT : XP::BTN_UP);
    } else if (s_view.place == PLACE_TRASH) {
        trashButtons();
    }
    return true;
}
