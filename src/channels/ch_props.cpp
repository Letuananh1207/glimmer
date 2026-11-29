// Props — XP's Properties window (P-2026-11-29.39, screen_specs §17 XP-Prop; sources XP-Prop-Photo|Trashed|Program|
// Bin|Taskbar.dc.html). A system program showing one object (props_core.h): a photo, a file in Thùng rác, a desktop
// program, Thùng rác, the taskbar. main.cpp keeps what it shows (mainProps) and acts on its buttons.
//
//   tab     one tab at (6, 26) ("Chung" / "Thanh tác vụ"), white page (6, 41, 228×140)
//   object  icon 32 (14, 48), name field (56, 54, 166×18) read-only; rules #ACA899 + white (12, y, 216)
//   rows    labels JBMono-11 x 14, values x 96, 14 px apart
//   taskbar groupboxes Giao diện thanh tác vụ (12, 48, 216×64) / Vùng thông báo (12, 118, 216×58) with the real
//           taskbar as previews (Taskbar::preview); ☐ Hiện đồng hồ (20, 160) the one thing that changes
//   buttons OK (53, 187) · Hủy (106, 187) · Áp dụng (159, 187) dim until a change (XP)
//
// Repaint-safe: no caches, everything clipped.

#include "channel.h"
#include "display.h"
#include "theme.h"
#include "xp.h"
#include "xp_core.h"
#include "props_core.h"
#include "explorer_core.h"
#include "photos.h"
#include "trash.h"
#include "taskbar.h"
#include "desk_icons.h"
#include "xp_icons.h"
#include "start_icons.h"
#include "mines_icons.h"
#include <time.h>

namespace C = Theme::XP;
using namespace Props;

extern const Props::View& mainProps();
extern bool mainTrayClock();

namespace {

struct P { char b[40]; explicit P(PGM_P s) { strncpy_P(b, s, sizeof(b)); b[sizeof(b) - 1] = 0; } };
#define F_(s) (P(PSTR(s)).b)

int8_t s_hot = -1;   // 0 OK, 1 Hủy, 2 Áp dụng, 3 Thêm / gỡ...

template <typename Run>
void runs(const Run* r, int n, const uint16_t* pal, int x0, int y0) {
    for (int k = 0; k < n; k++) {
        Run q; memcpy_P(&q, &r[k], sizeof(q));
        tft.fillRect(x0 + q.x, y0 + q.y, q.w, 1, pgm_read_word(&pal[q.c]));
    }
}
#define ICON(NS, N, X, Y) runs(NS::k##N##Runs, NS::k##N##RunCount, NS::k##N##Pal, (X), (Y))

void text(const char* t, int x, int y, uint16_t fg, const char* font = "JBMono-11") {
    Display::useFont(font);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(fg, C::WHITE);
    tft.drawString(t, x, y);
}
void row(const char* label, const char* value, int y) {
    if (!Display::clipHits(12, y, 216, 14)) return;
    text(label, 14, y, C::BLACK);
    if (value) text(value, 96, y, C::BLACK);
}
void rule(int y) {
    tft.drawFastHLine(12, y, 216, C::MENU_BORDER);
    tft.drawFastHLine(12, y + 1, 216, C::WHITE);
}
// ☐ 13×13 (XP): dim = grey box (XP's disabled check box); ✓ the green tick 7×6.
void checkBox(int x, int y, bool on, bool dim) {
    if (!Display::clipHits(x, y, 13, 13)) return;
    tft.drawRect(x, y, 13, 13, dim ? C::MENU_BORDER : C::FIELD_BORDER);
    tft.fillRect(x + 1, y + 1, 11, 11, dim ? C::BODY : C::WHITE);
    if (!on) return;
    static const uint8_t kTop[7] PROGMEM = {2, 3, 4, 3, 2, 1, 0};
    for (int i = 0; i < 7; i++)
        tft.fillRect(x + 3 + i, y + 3 + pgm_read_byte(&kTop[i]), 1, 2, C::CHECK);   // the tick stays green (design)
}
// The read-only name field (56, 54, 166×18) — XP's rename box, nothing typed here.
void nameField(const char* name) {
    if (!Display::clipHits(56, 54, 166, 18)) return;
    XP::field(56, 54, 166, 18);
    text(name, 59, 56, C::BLACK);
}

void fileName(const View& v, char* out, size_t n) {
    char f[16];
    out[0] = 0;
    if (v.kind == K_PHOTO) Photos::name(v.item, f, sizeof(f));
    else {
        ExplorerCore::Entry e;
        if (!Trash::at(v.item, e)) return;
        strncpy(f, e.name, sizeof(f)); f[sizeof(f) - 1] = 0;
    }
    ExplorerCore::shownName(f, out, n);
}

void pagePhoto(const View& v) {   // XP-Prop-Photo
    char b[32];
    if (Display::clipHits(14, 48, 32, 23)) ICON(DeskIcons, Photo, 14, 48);
    fileName(v, b, sizeof(b));
    nameField(b);
    rule(80);
    row(F_("Loại tệp:"), F_("Ảnh JPEG"), 84);
    if (Display::clipHits(12, 97, 216, 16)) {
        text(F_("Mở bằng:"), 14, 98, C::BLACK);
        ICON(StartIcons, Photo, 96, 97);
        text(F_("Xem ảnh"), 114, 98, C::BLACK);
    }
    rule(113);
    row(F_("Vị trí:"), F_("Ảnh của tôi"), 117);
    sizeLong(Photos::size(v.item), b, sizeof(b));
    row(F_("Cỡ:"), b, 131);
    row(F_("Kích thước:"), F_("188 x 188"), 145);   // the VLW fonts have no ×
    rule(160);
    row(F_("Thuộc tính:"), nullptr, 165);
    checkBox(96, 164, false, true);
    if (Display::clipHits(114, 165, 80, 14)) text(F_("Chỉ đọc"), 114, 165, C::DIM);
}

void pageTrashed(const View& v) {   // XP-Prop-Trashed
    char b[32];
    if (Display::clipHits(14, 48, 32, 23)) ICON(DeskIcons, Photo, 14, 48);
    fileName(v, b, sizeof(b));
    nameField(b);
    ExplorerCore::Entry e;
    if (!Trash::at(v.item, e)) { e.size = 0; e.at = 0; }
    rule(80);
    row(F_("Gốc:"), F_("Ảnh của tôi"), 85);
    const time_t at = (time_t)e.at, now = time(nullptr);
    struct tm ta, tn;
    localtime_r(&at, &ta);
    localtime_r(&now, &tn);
    deletedLong(e.at, ta.tm_year * 400L + ta.tm_yday, tn.tm_year * 400L + tn.tm_yday, ta.tm_hour * 60 + ta.tm_min,
                ta.tm_mday, ta.tm_mon + 1, b, sizeof(b));
    row(F_("Đã xoá:"), b, 99);
    rule(115);
    row(F_("Loại tệp:"), F_("Ảnh JPEG"), 120);
    sizeLong(e.size, b, sizeof(b));
    row(F_("Cỡ:"), b, 134);
    row(F_("Kích thước:"), F_("188 x 188"), 148);
}

// The desktop program's icon 32 (as on the desktop) and its label.
void programIcon(int p) {
    if (!Display::clipHits(14, 48, 40, 24)) return;
    using namespace DeskIcons;
    if (p == XPCore::PROG_CLAUDE) XP::drawIcon(XPCore::ICON_CLAWD, 14, 50, 2, Display::CLAWD_ORANGE);
    else if (p == XPCore::PROG_CODEX) ICON(DeskIcons, Codex, 14, 48);
    else if (p == XPCore::PROG_MINES) ICON(MinesIcons, DeskMines, 14, 48);
    else ICON(DeskIcons, Photo, 14, 48);
}
PGM_P programLabel(int p) {   // the desktop icon's name
    if (p == XPCore::PROG_CLAUDE) return PSTR("Claude");
    if (p == XPCore::PROG_CODEX) return PSTR("Codex");
    if (p == XPCore::PROG_MINES) return PSTR("Dò mìn");
    return PSTR("Ảnh");
}
PGM_P packLabel(int p) {   // its pack (skill), as Thêm / gỡ chương trình names it
    if (p == XPCore::PROG_CLAUDE || p == XPCore::PROG_CODEX) return PSTR("Agent");
    if (p == XPCore::PROG_MINES) return PSTR("Giải trí");
    return PSTR("Ảnh");
}

void pageProgram(const View& v) {   // XP-Prop-Program
    programIcon(v.item);
    nameField(P(programLabel(v.item)).b);
    rule(80);
    row(F_("Loại:"), F_("Chương trình"), 85);
    row(F_("Gói:"), P(packLabel(v.item)).b, 99);
    rule(115);
    row(F_("Vị trí:"), F_("Màn nền, Start"), 120);
    char ver[16];
    strncpy(ver, FW_VERSION, sizeof(ver)); ver[sizeof(ver) - 1] = 0;
    if (char* d = strchr(ver, '-')) *d = 0;
    row(F_("Phiên bản:"), ver, 134);
    XP::pushButton(kAddRemove().x, kAddRemove().y, kAddRemove().w, kAddRemove().h, F_("Thêm / gỡ..."),
                   s_hot == 3 ? XP::BTN_HOT : XP::BTN_UP);
}

void pageBin() {   // XP-Prop-Bin
    if (Display::clipHits(14, 52, 32, 23)) {
        if (Trash::count()) ICON(XpIcons, TrashFull, 14, 52);
        else ICON(DeskIcons, Trash, 14, 52);
    }
    if (Display::clipHits(56, 56, 120, 16)) text(F_("Thùng rác"), 56, 56, C::BLACK, "JBMono-12B");
    rule(80);
    char b[32];
    binText(Trash::count(), Trash::bytes(), b, sizeof(b));
    row(F_("Đang có:"), b, 85);
    row(F_("Tối đa:"), F_("16 mục"), 99);
    rule(115);
    checkBox(14, 122, false, true);
    if (Display::clipHits(32, 122, 190, 28)) {
        text(F_("Xoá hẳn, không chuyển"), 32, 122, C::DIM);
        text(F_("vào Thùng rác"), 32, 135, C::DIM);
    }
    checkBox(14, 154, true, true);   // XP always asks here
    if (Display::clipHits(32, 154, 190, 14)) text(F_("Hỏi trước khi xoá"), 32, 154, C::DIM);
}

void pageTaskbar(const View& v) {   // XP-Prop-Taskbar
    XP::groupBox(12, 48, 216, 64, F_("Giao diện thanh tác vụ"), C::WHITE);
    XP::groupBox(12, 118, 216, 58, F_("Vùng thông báo"), C::WHITE);
    if (Display::clipHits(20, 60, 150, 26) || Display::clipHits(20, 130, 80, 26))
        Taskbar::preview(20, 60, 20, 130, v.clock);
    checkBox(20, 92, true, true);
    if (Display::clipHits(38, 92, 150, 14)) text(F_("Khoá thanh tác vụ"), 38, 92, C::DIM);
    checkBox(kClockX, kClockY, v.clock, false);
    if (Display::clipHits(38, 160, 120, 14)) text(F_("Hiện đồng hồ"), 38, 160, C::BLACK);
}

void buttons(const View& v) {
    const bool d = dirty(v, mainTrayClock());
    XP::pushButton(kOk().x, kOk().y, kOk().w, kOk().h, F_("OK"), s_hot == 0 ? XP::BTN_HOT : XP::BTN_UP);
    XP::pushButton(kCancel().x, kCancel().y, kCancel().w, kCancel().h, F_("Hủy"), s_hot == 1 ? XP::BTN_HOT : XP::BTN_UP);
    XP::pushButton(kApply().x, kApply().y, kApply().w, kApply().h, F_("Áp dụng"),
                   !d ? XP::BTN_DIM : s_hot == 2 ? XP::BTN_HOT : XP::BTN_UP);
}

}  // namespace

bool chPropsEnabled(const ChannelCtx&) { return true; }

void chPropsDraw(const ChannelCtx&) {
    const View& v = mainProps();
    const XPCore::WinFrame f = XPCore::frameOf("Props");
    XP::window(f.title, f.icon, false);
    char tab[24];
    strncpy_P(tab, v.kind == K_TASKBAR ? PSTR("Thanh tác vụ") : PSTR("Chung"), sizeof(tab));
    const char* labels[1] = {tab};
    XP::tabs(labels, 1, 0, 140, 8);
    switch (v.kind) {
        case K_PHOTO:   pagePhoto(v); break;
        case K_TRASHED: pageTrashed(v); break;
        case K_PROGRAM: pageProgram(v); break;
        case K_BIN:     pageBin(); break;
        case K_TASKBAR: pageTaskbar(v); break;
        default: break;
    }
    buttons(v);
}

// The mouse over OK / Hủy / Áp dụng / Thêm / gỡ...: XP's hot ring (only those repaint).
bool chPropsPointer(int x, int y) {
    const View& v = mainProps();
    int8_t hot = -1;
    if (x >= 0) {
        if (in(kOk(), x, y)) hot = 0;
        else if (in(kCancel(), x, y)) hot = 1;
        else if (in(kApply(), x, y) && dirty(v, mainTrayClock())) hot = 2;
        else if (v.kind == K_PROGRAM && in(kAddRemove(), x, y)) hot = 3;
    }
    if (hot == s_hot) return false;
    s_hot = hot;
    buttons(v);
    if (v.kind == K_PROGRAM)
        XP::pushButton(kAddRemove().x, kAddRemove().y, kAddRemove().w, kAddRemove().h, F_("Thêm / gỡ..."),
                       s_hot == 3 ? XP::BTN_HOT : XP::BTN_UP);
    return true;
}
