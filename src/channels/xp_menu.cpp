// XP context menus — see xp_menu.h.

#include "xp_menu.h"
#include "xp.h"
#include "display.h"
#include "theme.h"

using namespace Theme::XP;
using namespace XPCore;

namespace {

// Labels live in flash (copied to a stack buffer to draw).
const char kArrange[] PROGMEM = "Sắp xếp biểu tượng";
const char kRefresh[] PROGMEM = "Làm mới";
const char kPaste[] PROGMEM = "Dán";
const char kPasteLink[] PROGMEM = "Dán lối tắt";
const char kNew[] PROGMEM = "Mới";
const char kProps[] PROGMEM = "Thuộc tính";
const char kRestoreL[] PROGMEM = "Khôi phục";
// XP's taskbar menu (Toolbars ▸, Cascade, Show the Desktop, Task Manager, Lock the Taskbar, Properties).
const char kToolbars[] PROGMEM = "Thanh công cụ";
const char kCascade[] PROGMEM = "Xếp chồng cửa sổ";
const char kTileH[] PROGMEM = "Xếp ngang cửa sổ";
const char kTileV[] PROGMEM = "Xếp dọc cửa sổ";
const char kShowDesk[] PROGMEM = "Hiện màn nền";
const char kTaskMgr[] PROGMEM = "Trình quản lý tác vụ";
const char kLockBar[] PROGMEM = "Khoá thanh tác vụ";
const char kOpen[] PROGMEM = "Mở";                    // P-2026-11-29.33 XP-Menu-File
const char kSetWall[] PROGMEM = "Đặt làm hình nền";
const char kDelete[] PROGMEM = "Xoá";
const char kCut[] PROGMEM = "Cắt";
const char kShortcut[] PROGMEM = "Tạo lối tắt";       // P-2026-11-29.34 XP-Menu-Icon
const char kRename[] PROGMEM = "Đổi tên";
const char kEmptyBin[] PROGMEM = "Dọn sạch Thùng rác";
const char kOpenDots[] PROGMEM = "Mở...";
const char kSave[] PROGMEM = "Lưu";
const char kSaveAs[] PROGMEM = "Lưu thành...";
const char kPrint[] PROGMEM = "In...";
const char kExit[] PROGMEM = "Thoát";
const char kFileMenu[] PROGMEM = "Tệp";
const char kNewGame[] PROGMEM = "Ván mới";            // P-2026-11-29.36 XP-Sol-Menu
const char kDrawCard[] PROGMEM = "Rút bài";
const char kOptions[] PROGMEM = "Tùy chọn...";
const char kSolMenuBar[] PROGMEM = "Trò chơi|Trợ giúp";
const char kMove[] PROGMEM = "Di chuyển";
const char kSize[] PROGMEM = "Kích thước";
const char kMinL[] PROGMEM = "Thu nhỏ";
const char kMaxL[] PROGMEM = "Phóng to";
const char kCloseL[] PROGMEM = "Đóng";
const char kAltF4[] PROGMEM = "Alt+F4";

enum Glyph : uint8_t { G_NONE, G_RESTORE, G_MIN, G_MAX, G_CLOSE, G_CHECK };
struct Row {
    const char* label;   // PROGMEM, nullptr = separator
    bool dim, arrow, bold;
    Glyph glyph;
};

const Row kDesktop[] PROGMEM = {
    {kArrange, false, true, false, G_NONE},
    {kRefresh, false, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kPaste, true, false, false, G_NONE},
    {kPasteLink, true, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kNew, true, true, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kProps, false, false, false, G_NONE},
};

// Cascade / Lock / Properties are dim: windows never move or resize, the taskbar is always locked, its
// properties window is not drawn yet.
// P-2026-11-29.33 (XP-Menu-Taskbar): XP's own list; ✓ on Khoá thanh tác vụ (the taskbar is always locked).
const Row kTaskbar[] PROGMEM = {
    {kToolbars, true, true, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kCascade, true, false, false, G_NONE},
    {kTileH, true, false, false, G_NONE},
    {kTileV, true, false, false, G_NONE},
    {kShowDesk, false, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kTaskMgr, false, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kLockBar, true, false, false, G_CHECK},
    {kProps, true, false, false, G_NONE},
};

// Glyph rects (dx, dy, w, h) from the item's top-left (source XP-Menu-Window.dc.html).
struct R { int8_t x, y, w, h; };
const R kRestore[] = {{7, 5, 5, 2}, {11, 7, 1, 3}, {10, 9, 1, 1}, {5, 7, 5, 2}, {5, 9, 1, 3}, {9, 9, 1, 3}, {5, 11, 5, 1}};
const R kMin[]     = {{6, 10, 5, 2}};
const R kMax[]     = {{5, 5, 7, 2}, {5, 7, 1, 5}, {11, 7, 1, 5}, {5, 11, 7, 1}};
const R kCheck[]   = {{11, 5, 1, 1}, {10, 6, 2, 1}, {5, 7, 1, 1}, {9, 7, 2, 1}, {5, 8, 2, 1}, {8, 8, 2, 1},
                      {6, 9, 3, 1}, {7, 10, 1, 1}};   // ✓ 7×6 at (x+5, item+5)
const R kClose[]   = {{5, 5, 2, 1}, {10, 5, 2, 1}, {6, 6, 2, 1}, {9, 6, 2, 1}, {7, 7, 3, 1}, {7, 8, 3, 1},
                      {7, 9, 3, 1}, {6, 10, 2, 1}, {9, 10, 2, 1}, {5, 11, 2, 1}, {10, 11, 2, 1}};

template <size_t N>
void rects(const R (&r)[N], int x, int y, uint16_t c) {
    for (const R& q : r) tft.fillRect(x + q.x, y + q.y, q.w, q.h, c);
}

void glyph(Glyph g, int x, int y, uint16_t c) {
    switch (g) {
        case G_RESTORE: rects(kRestore, x, y, c); break;
        case G_MIN:     rects(kMin, x, y, c); break;
        case G_MAX:     rects(kMax, x, y, c); break;
        case G_CLOSE:   rects(kClose, x, y, c); break;
        case G_CHECK:   rects(kCheck, x, y, c); break;
        default: break;
    }
}

// ▸ 4×7: columns 7, 5, 3, 1 tall.
void arrow(int x, int y, uint16_t c) {
    for (int k = 0; k < 4; k++) tft.drawFastVLine(x + k, y + k, 7 - 2 * k, c);
}

// [hover] = the lit item (R-DK-18/19, as XP: xpSelect bar inside the frame,
// white text; a dim item keeps its grey), counted without separators.
void rows(const Row* r, int n, int x, int y, int w, int hover) {
    int iy = y + kMenuPad;
    int item = 0;
    for (int i = 0; i < n; i++) {
        Row row;
        memcpy_P(&row, &r[i], sizeof(row));      // tables live in flash (the window menu's is on the stack: fine)
        if (!row.label) {
            tft.drawFastHLine(x + 2, iy + 3, w - 4, MENU_BORDER);
            iy += kMenuSepH;
            continue;
        }
        const bool lit = item++ == hover;
        const uint16_t bg = lit ? SELECT : WHITE;
        const uint16_t c = row.dim ? MENU_BORDER : lit ? WHITE : BLACK;
        tft.fillRect(x + kMenuPad, iy, w - 2 * kMenuPad, kMenuItemH, bg);
        Display::useFont(row.bold ? "JBMono-12B" : "JBMono-11");
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(c, bg);
        char t[32];
        strncpy_P(t, row.label, sizeof(t));
        t[sizeof(t) - 1] = 0;
        tft.drawString(t, x + 17, iy + (row.bold ? 1 : 2));
        if (row.arrow) arrow(x + w - 10, iy + 5, c);
        glyph(row.glyph, x, iy, c);
        iy += kMenuItemH;
    }
}

// P-2026-11-29.33 (XP-Menu-File): a photo — Mở (default, bold) · Đặt làm hình nền (dim: a photo is 188 px, the
// wallpaper 240×214) · — · Xoá · — · Thuộc tính (dim); a Thùng rác row — Khôi phục · — · Cắt (dim) · — · Xoá · — ·
// Thuộc tính (default, dim).
const Row kFilePhoto[] PROGMEM = {
    {kOpen, false, false, true, G_NONE},
    {kSetWall, true, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kDelete, false, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kProps, true, false, false, G_NONE},
};
const Row kFileTrash[] PROGMEM = {
    {kRestoreL, false, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kCut, true, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kDelete, false, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kProps, true, false, true, G_NONE},
};
// P-2026-11-29.34 (XP-Menu-Icon): a program icon — Mở (default) · — · Tạo lối tắt / Xoá / Đổi tên (dim: the device
// builds the desktop) · — · Thuộc tính (dim).
const Row kIconProg[] PROGMEM = {
    {kOpen, false, false, true, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kShortcut, true, false, false, G_NONE},
    {kDelete, true, false, false, G_NONE},
    {kRename, true, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kProps, true, false, false, G_NONE},
};

// P-2026-11-29.35 (XP-Note-Menu): Ghi chú › Tệp — Mới (dim) · Mở... · Lưu / Lưu thành... (dim) · — · In... (dim) · — ·
// Thoát.
const Row kNoteFile[] PROGMEM = {
    {kNew, true, false, false, G_NONE},
    {kOpenDots, false, false, false, G_NONE},
    {kSave, true, false, false, G_NONE},
    {kSaveAs, true, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kPrint, true, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kExit, false, false, false, G_NONE},
};

// P-2026-11-29.36 (XP-Sol-Menu): Xếp bài › Trò chơi — Ván mới (default) · — · Rút bài / Tùy chọn... (dim) · — · Thoát.
const Row kSolGame[] PROGMEM = {
    {kNewGame, false, false, true, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kDrawCard, true, false, false, G_NONE},
    {kOptions, true, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kExit, false, false, false, G_NONE},
};

}  // namespace

namespace XPMenu {

void draw(const Control::Menu& m) {
    if (m.kind == MENU_NONE) return;
    int x = m.x, y = m.y;
    menuClamp(m.kind, x, y);
    const int w = menuW(m.kind), h = menuH(m.kind);
    tft.fillRect(x, y, w, h, MENU_BORDER);
    tft.fillRect(x + 1, y + 1, w - 2, h - 2, WHITE);
    if (m.kind == MENU_DESKTOP) {
        rows(kDesktop, sizeof(kDesktop) / sizeof(kDesktop[0]), x, y, w, m.hover);
        return;
    }
    if (m.kind == MENU_TASKBAR) {
        rows(kTaskbar, sizeof(kTaskbar) / sizeof(kTaskbar[0]), x, y, w, m.hover);
        return;
    }
    if (m.kind == MENU_FILE_PHOTO) {
        rows(kFilePhoto, sizeof(kFilePhoto) / sizeof(kFilePhoto[0]), x, y, w, m.hover);
        return;
    }
    if (m.kind == MENU_FILE_TRASH) {
        rows(kFileTrash, sizeof(kFileTrash) / sizeof(kFileTrash[0]), x, y, w, m.hover);
        return;
    }
    if (m.kind == MENU_NOTE_FILE) {   // the menu bar's Tệp lit while it is open (XP)
        tft.fillRect(2, 22, 29, 17, SELECT);
        char t[8]; strncpy_P(t, kFileMenu, sizeof(t)); t[sizeof(t) - 1] = 0;
        Display::useFont("JBMono-11");
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(WHITE, SELECT);
        tft.drawString(t, 6, 25);
        rows(kNoteFile, sizeof(kNoteFile) / sizeof(kNoteFile[0]), x, y, w, m.hover);
        return;
    }
    if (m.kind == MENU_SOL_GAME) {   // the menu bar's Trò chơi lit while it is open
        static const uint8_t kChars[2] = {8, 8};
        XP::menuBar(kSolMenuBar, kChars, 2, 0);
        rows(kSolGame, sizeof(kSolGame) / sizeof(kSolGame[0]), x, y, w, m.hover);
        return;
    }
    if (m.kind == MENU_ICON_PROG) {
        rows(kIconProg, sizeof(kIconProg) / sizeof(kIconProg[0]), x, y, w, m.hover);
        return;
    }
    if (m.kind == MENU_ICON_TRASH) {   // Thùng rác: Mở · Dọn sạch Thùng rác (dim when empty = m.minimized) · — · Thuộc tính
        const Row bin[] = {
            {kOpen, false, false, true, G_NONE},
            {kEmptyBin, m.minimized, false, false, G_NONE},
            {nullptr, false, false, false, G_NONE},
            {kProps, true, false, false, G_NONE},
        };
        rows(bin, sizeof(bin) / sizeof(bin[0]), x, y, w, m.hover);
        return;
    }
    const Row win[] = {
        {kRestoreL, !m.minimized, false, false, G_RESTORE},
        {kMove, true, false, false, G_NONE},
        {kSize, true, false, false, G_NONE},
        {kMinL, m.minimized, false, false, G_MIN},
        {kMaxL, true, false, false, G_MAX},
        {nullptr, false, false, false, G_NONE},
        {kCloseL, false, false, true, G_CLOSE},
    };
    rows(win, sizeof(win) / sizeof(win[0]), x, y, w, m.hover);
    // "Alt+F4" right-aligned on the Đóng row (the last item, index 5).
    const bool closeLit = m.hover == 5;
    Display::useFont("JBMono-11");
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(closeLit ? WHITE : BLACK, closeLit ? SELECT : WHITE);
    char a[8]; strncpy_P(a, kAltF4, sizeof(a)); a[sizeof(a) - 1] = 0;
    tft.drawString(a, x + w - 17, y + h - kMenuPad - kMenuItemH + 2);
}

}  // namespace XPMenu
