// XP context menus — see xp_menu.h.

#include "xp_menu.h"
#include "xp.h"
#include "display.h"
#include "theme.h"
#include "drop_core.h"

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
    {kArrange, false, true, false, G_NONE},   // P-2026-11-29.40: its sub-menu (drop_core M_DESK_ARRANGE)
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
    {kToolbars, false, true, false, G_NONE},   // P-2026-11-29.40: its sub-menu (M_BAR_TOOLBARS)
    {nullptr, false, false, false, G_NONE},
    {kCascade, true, false, false, G_NONE},
    {kTileH, true, false, false, G_NONE},
    {kTileV, true, false, false, G_NONE},
    {kShowDesk, false, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kTaskMgr, false, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kLockBar, true, false, false, G_CHECK},
    {kProps, false, false, false, G_NONE},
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
// L-13: another item lit repaints only that row and the one that was lit ([s_onlyA] / [s_onlyB]; −2 = every row and
// the separators) — the whole menu repainted at each pointer step blinked, its sub-menu over it most.
int s_onlyA = -2, s_onlyB = -2;
inline bool skipItem(int item) { return s_onlyA != -2 && item != s_onlyA && item != s_onlyB; }

void rows(const Row* r, int n, int x, int y, int w, int hover) {
    int iy = y + kMenuPad;
    int item = 0;
    for (int i = 0; i < n; i++) {
        Row row;
        memcpy_P(&row, &r[i], sizeof(row));      // tables live in flash (the window menu's is on the stack: fine)
        if (!row.label) {
            if (s_onlyA == -2) tft.drawFastHLine(x + 2, iy + 3, w - 4, MENU_BORDER);
            iy += kMenuSepH;
            continue;
        }
        if (skipItem(item)) { item++; iy += kMenuItemH; continue; }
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
const Row kFilePhoto[] PROGMEM = {   // P-2026-11-29.39: Đặt làm hình nền and Thuộc tính work
    {kOpen, false, false, true, G_NONE},
    {kSetWall, false, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kDelete, false, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kProps, false, false, false, G_NONE},
};
const Row kFileTrash[] PROGMEM = {
    {kRestoreL, false, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kCut, true, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kDelete, false, false, false, G_NONE},
    {nullptr, false, false, false, G_NONE},
    {kProps, false, false, true, G_NONE},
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
    {kProps, false, false, false, G_NONE},
};

// ── P-2026-11-29.37 (XP-Drop): the menu-bar drop-downs (drop_core.h) ──
// Labels by Drop::Label, in flash.
const char kD00[] PROGMEM = "Mở";
const char kD01[] PROGMEM = "Khôi phục";
const char kD02[] PROGMEM = "Xoá";
const char kD03[] PROGMEM = "Đổi tên";
const char kD04[] PROGMEM = "Thuộc tính";
const char kD05[] PROGMEM = "Đóng";
const char kD06[] PROGMEM = "Hoàn tác";
const char kD07[] PROGMEM = "Cắt";
const char kD08[] PROGMEM = "Chép";
const char kD09[] PROGMEM = "Dán";
const char kD10[] PROGMEM = "Chọn hết";
const char kD11[] PROGMEM = "Đảo vùng chọn";
const char kD12[] PROGMEM = "Thanh công cụ";
const char kD13[] PROGMEM = "Thanh trạng thái";
const char kD14[] PROGMEM = "Hình thu nhỏ";
const char kD15[] PROGMEM = "Chi tiết";
const char kD16[] PROGMEM = "Đi tới";
const char kD17[] PROGMEM = "Làm mới";
const char kD18[] PROGMEM = "Tùy chọn thư mục...";
const char kD19[] PROGMEM = "Trợ giúp và hỗ trợ";
const char kD20[] PROGMEM = "Chủ đề trợ giúp";
const char kD21[] PROGMEM = "Giới thiệu ";
const char kD22[] PROGMEM = "Máy tính";
const char kD23[] PROGMEM = "Ảnh của tôi";
const char kD24[] PROGMEM = "Thùng rác";
const char kD25[] PROGMEM = "Chuẩn";
const char kD26[] PROGMEM = "Khoa học";
const char kD27[] PROGMEM = "Nhóm chữ số";
const char kD28[] PROGMEM = "Tác vụ mới (Chạy...)";
const char kD29[] PROGMEM = "Thoát Trình quản lý tác vụ";
const char kD30[] PROGMEM = "Luôn ở trên";
const char kD31[] PROGMEM = "Thu nhỏ khi dùng";
const char kD32[] PROGMEM = "Ẩn khi thu nhỏ";
const char kD33[] PROGMEM = "Làm mới ngay";
const char kD34[] PROGMEM = "Tốc độ cập nhật";
const char kD35[] PROGMEM = "Chọn cột...";
const char kD36[] PROGMEM = "Xếp ngang";
const char kD37[] PROGMEM = "Xếp dọc";
const char kD38[] PROGMEM = "Thu nhỏ";
const char kD39[] PROGMEM = "Phóng to";
const char kD40[] PROGMEM = "Xếp chồng";
const char kD41[] PROGMEM = "Đưa lên trước";
const char kD42[] PROGMEM = "Cao";
const char kD43[] PROGMEM = "Thường";
const char kD44[] PROGMEM = "Thấp";
const char kD45[] PROGMEM = "Tạm dừng";
const char kD46[] PROGMEM = "Mới";
const char kD47[] PROGMEM = "Mở...";
const char kD48[] PROGMEM = "Lưu";
const char kD49[] PROGMEM = "Lưu thành...";
const char kD50[] PROGMEM = "In...";
const char kD51[] PROGMEM = "Thoát";
const char kD52[] PROGMEM = "Tìm...";
const char kD53[] PROGMEM = "Tự xuống dòng";
const char kD54[] PROGMEM = "Phông chữ...";
const char kD55[] PROGMEM = "Ván mới";
const char kD56[] PROGMEM = "Rút bài";
const char kD57[] PROGMEM = "Tùy chọn...";
const char kD58[] PROGMEM = "Sơ cấp";
const char kD59[] PROGMEM = "Trung cấp";
const char kD60[] PROGMEM = "Cao cấp";
const char kD61[] PROGMEM = "Tùy chỉnh...";
const char kD62[] PROGMEM = "Dấu hỏi (?)";
const char kD63[] PROGMEM = "Tên";                    // P-2026-11-29.40 XP-Menu-DeskArrange
const char kD64[] PROGMEM = "Kích thước";
const char kD65[] PROGMEM = "Loại";
const char kD66[] PROGMEM = "Sửa đổi";
const char kD67[] PROGMEM = "Tự sắp xếp";
const char kD68[] PROGMEM = "Căn theo lưới";
const char kD69[] PROGMEM = "Hiện biểu tượng";
const char kD70[] PROGMEM = "Địa chỉ";                // XP-Menu-Toolbars
const char kD71[] PROGMEM = "Liên kết";
const char kD72[] PROGMEM = "Màn nền";
const char kD73[] PROGMEM = "Khởi chạy nhanh";
const char kD74[] PROGMEM = "Chọn ván...";            // P-2026-11-29.41 XP-FC-Menu
const char kD75[] PROGMEM = "Chơi lại ván";
const char kD76[] PROGMEM = "Thống kê...";
const char kD77[] PROGMEM = "Tài liệu của tôi";       // P-2026-11-29.44: ▾ Quay lại's places 3 / 4
const char kD78[] PROGMEM = "Kết nối mạng";
const char kD79[] PROGMEM = "Mở thư viện";            // P-2026-11-29.46 XP-WMP
const char kD80[] PROGMEM = "Đang phát";
const char kD81[] PROGMEM = "Thư viện";
const char kD82[] PROGMEM = "Toàn màn hình";
const char kD83[] PROGMEM = "Tạm dừng";
const char kD84[] PROGMEM = "Phát";
const char kD85[] PROGMEM = "Dừng";
const char kD86[] PROGMEM = "Trước";
const char kD87[] PROGMEM = "Sau";
const char kD88[] PROGMEM = "Lặp lại";
const char kD89[] PROGMEM = "Âm lượng";
const char kD90[] PROGMEM = "Tăng";
const char kD91[] PROGMEM = "Giảm";
const char kD92[] PROGMEM = "Tắt tiếng";
const char kD93[] PROGMEM = "Video của tôi";          // ▾ Quay lại's place 5
const char* const kDropLabels[Drop::L_COUNT] PROGMEM = {
    kD00, kD01, kD02, kD03, kD04, kD05, kD06, kD07, kD08, kD09, kD10, kD11, kD12, kD13, kD14, kD15,
    kD16, kD17, kD18, kD19, kD20, kD21, kD22, kD23, kD24, kD77, kD78, kD93, kD25, kD26, kD27, kD28, kD29, kD30, kD31,
    kD32, kD33, kD34, kD35, kD36, kD37, kD38, kD39, kD40, kD41, kD42, kD43, kD44, kD45, kD46, kD47,
    kD48, kD49, kD50, kD51, kD52, kD53, kD54, kD55, kD56, kD57, kD58, kD59, kD60, kD61, kD62, kD63,
    kD64, kD65, kD66, kD67, kD68, kD69, kD70, kD71, kD72, kD73, kD74, kD75, kD76,
    kD79, kD80, kD81, kD82, kD83, kD84, kD85, kD86, kD87, kD88, kD89, kD90, kD91, kD92,
};
static_assert(sizeof(kDropLabels) / sizeof(kDropLabels[0]) == Drop::L_COUNT, "a label per Drop::Label");
// "Giới thiệu <tên>" (XP-Drop: Trình quản lý tác vụ's is "Quản lý tác vụ", the whole name is wider than 236).
const char kAbEx[] PROGMEM = "glimmer";
const char kAbCalc[] PROGMEM = "Máy tính bỏ túi";
const char kAbTm[] PROGMEM = "Quản lý tác vụ";
const char kAbNote[] PROGMEM = "Ghi chú";
const char kAbSol[] PROGMEM = "Xếp bài";
const char kAbMines[] PROGMEM = "Dò mìn";
const char kAbFreeCell[] PROGMEM = "FreeCell";
const char kAbMedia[] PROGMEM = "Media Player";   // P-2026-11-29.46

// • 5×5 at (x + 6, item + 6) (one of a group).
void dot(int x, int y, uint16_t c) {
    tft.drawFastHLine(x + 1, y, 3, c);
    tft.fillRect(x, y + 1, 5, 3, c);
    tft.drawFastHLine(x + 1, y + 4, 3, c);
}

void dropBox(const Drop::Built& b, int prog, int hover) {
    if (s_onlyA == -2) {
        tft.fillRect(b.x, b.y, b.w, b.h, MENU_BORDER);
        tft.fillRect(b.x + 1, b.y + 1, b.w - 2, b.h - 2, WHITE);
    }
    int iy = b.y + kMenuPad, item = 0;
    for (int r = 0; r < b.n; r++) {
        if (b.label[r] == Drop::L_SEP) {
            if (s_onlyA == -2) tft.drawFastHLine(b.x + 2, iy + 3, b.w - 4, MENU_BORDER);
            iy += kMenuSepH;
            continue;
        }
        if (skipItem(item)) { item++; iy += kMenuItemH; continue; }
        const uint8_t f = b.flags[r];
        const bool lit = item++ == hover;   // dim items light too (XP), white on xpSelect
        const uint16_t bg = lit ? SELECT : WHITE, c = lit ? WHITE : (f & Drop::DIM) ? MENU_BORDER : BLACK;
        tft.fillRect(b.x + kMenuPad, iy, b.w - 2 * kMenuPad, kMenuItemH, bg);
        char t[40];
        strncpy_P(t, (PGM_P)pgm_read_ptr(&kDropLabels[b.label[r]]), sizeof(t));
        t[sizeof(t) - 1] = 0;
        if (b.label[r] == Drop::L_ABOUT) {
            const size_t k = strlen(t);
            strncpy_P(t + k, XPMenu::aboutName(prog), sizeof(t) - k);
            t[sizeof(t) - 1] = 0;
        }
        const bool bold = f & Drop::BOLD;
        Display::useFont(bold ? "JBMono-12B" : "JBMono-11");
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(c, bg);
        tft.drawString(t, b.x + 17, iy + (bold ? 1 : 2));
        if (f & Drop::CHECK) glyph(G_CHECK, b.x, iy, c);
        if (f & Drop::DOT) dot(b.x + 6, iy + 6, c);
        if (f & Drop::ARROW) arrow(b.x + b.w - 10, iy + 5, c);
        iy += kMenuItemH;
    }
}

// ▾ Quay lại / Xem ▾ pressed (XP's toolbar button down: #ACA899 top-left, white bottom-right).
void pressed(int x, int y, int w, int h) {
    tft.drawFastHLine(x, y, w, MENU_BORDER);
    tft.drawFastVLine(x, y, h, MENU_BORDER);
    tft.drawFastHLine(x, y + h - 1, w, WHITE);
    tft.drawFastVLine(x + w - 1, y, h, WHITE);
}

}  // namespace

extern Drop::Ctx mainDropCtx();

namespace XPMenu {

const char* aboutName(int prog) {   // if-chain: a switch would be a lookup table in RAM
    if (prog == PROG_CALC) return kAbCalc;
    if (prog == PROG_TASKMGR) return kAbTm;
    if (prog == PROG_NOTE) return kAbNote;
    if (prog == PROG_SOL) return kAbSol;
    if (prog == PROG_MINES) return kAbMines;
    if (prog == PROG_FREECELL) return kAbFreeCell;
    if (prog == PROG_MEDIA) return kAbMedia;
    return kAbEx;
}

void drop(const Control::Menu& m) {
    const Drop::Ctx c = mainDropCtx();
    const Drop::Built b = Drop::build(m.drop, c);
    const int prog = Drop::progOf(m.drop), bi = Drop::barIndex(m.drop);
    if (bi >= 0) {
        const Drop::Bar bar = Drop::barOf(prog);
        XP::menuBar(bar.labels, bar.chars, bar.n, bi);   // its item lit while open
    } else if (m.drop == Drop::M_EX_BACK) {
        pressed(80, 42, 12, 20);
    } else if (m.drop == Drop::M_EX_VIEWS) {
        pressed(142, 42, 28, 20);
    }
    dropBox(b, prog, m.hover);
    if (m.folder >= 0) dropBox(Drop::build(m.folder, c, &b), prog, m.fitem);
}

void ctxSubRect(const Control::Menu& m, int16_t r[4]) {
    r[2] = 0;
    if (m.folder < 0 || (m.kind != MENU_DESKTOP && m.kind != MENU_TASKBAR)) return;
    int x = m.x, y = m.y;
    menuClamp(m.kind, x, y);
    const Drop::Built p = Drop::ctxParent(x, y, menuW(m.kind));
    const Drop::Built s = Drop::build(m.folder, mainDropCtx(), &p);
    r[0] = s.x; r[1] = s.y; r[2] = s.w; r[3] = s.h;
}

void dropRects(const Control::Menu& m, int16_t r[3][4]) {
    const Drop::Ctx c = mainDropCtx();
    const Drop::Built b = Drop::build(m.drop, c);
    r[0][0] = b.x; r[0][1] = b.y; r[0][2] = b.w; r[0][3] = b.h;
    r[1][2] = 0;
    if (m.folder >= 0) {
        const Drop::Built s = Drop::build(m.folder, c, &b);
        r[1][0] = s.x; r[1][1] = s.y; r[1][2] = s.w; r[1][3] = s.h;
    }
    if (Drop::barIndex(m.drop) >= 0) { r[2][0] = 2; r[2][1] = 22; r[2][2] = 236; r[2][3] = 17; }
    else { r[2][0] = 80; r[2][1] = 42; r[2][2] = 90; r[2][3] = 20; }   // the pressed ▾ (Quay lại 80 / Xem 142)
}



void body(const Control::Menu& m, int x, int y, int w, int h);

void draw(const Control::Menu& m) {
    if (m.kind == MENU_NONE) return;
    if (m.kind == MENU_DROP) { drop(m); return; }
    int x = m.x, y = m.y;
    menuClamp(m.kind, x, y);
    const int w = menuW(m.kind), h = menuH(m.kind);
    tft.fillRect(x, y, w, h, MENU_BORDER);
    tft.fillRect(x + 1, y + 1, w - 2, h - 2, WHITE);
    body(m, x, y, w, h);
    if ((m.kind == MENU_DESKTOP || m.kind == MENU_TASKBAR) && m.folder >= 0) {   // P-.40: its ▸ sub-menu
        const Drop::Built p = Drop::ctxParent(x, y, w);
        dropBox(Drop::build(m.folder, mainDropCtx(), &p), PROG_NONE, m.fitem);
    }
}

// L-13: the same menu, another item lit — only the rows that changed repaint (a sub-menu that opened: drawn whole).
void relight(const Control::Menu& was, const Control::Menu& m) {
    const bool sameSub = was.folder == m.folder;
    if (m.kind == MENU_DROP) {
        const Drop::Ctx c = mainDropCtx();
        const Drop::Built b = Drop::build(m.drop, c);
        const int prog = Drop::progOf(m.drop);
        if (was.hover != m.hover) { s_onlyA = was.hover; s_onlyB = m.hover; dropBox(b, prog, m.hover); s_onlyA = s_onlyB = -2; }
        if (m.folder >= 0) {
            const Drop::Built sb = Drop::build(m.folder, c, &b);
            if (sameSub && was.hover == m.hover) { s_onlyA = was.fitem; s_onlyB = m.fitem; }
            dropBox(sb, prog, m.fitem);
            s_onlyA = s_onlyB = -2;
        }
        return;
    }
    if (m.kind == MENU_WINDOW) { draw(m); return; }   // its "Alt+F4" sits beside the rows
    int x = m.x, y = m.y;
    menuClamp(m.kind, x, y);
    const int w = menuW(m.kind), h = menuH(m.kind);
    if (was.hover != m.hover) { s_onlyA = was.hover; s_onlyB = m.hover; body(m, x, y, w, h); s_onlyA = s_onlyB = -2; }
    if ((m.kind == MENU_DESKTOP || m.kind == MENU_TASKBAR) && m.folder >= 0) {
        const Drop::Built p = Drop::ctxParent(x, y, w);
        if (sameSub && was.hover == m.hover) { s_onlyA = was.fitem; s_onlyB = m.fitem; }
        dropBox(Drop::build(m.folder, mainDropCtx(), &p), PROG_NONE, m.fitem);
        s_onlyA = s_onlyB = -2;
    }
}

// The menu's rows (no frame), kind by kind.
void body(const Control::Menu& m, int x, int y, int w, int h) {
    if (m.kind == MENU_DESKTOP) { rows(kDesktop, sizeof(kDesktop) / sizeof(kDesktop[0]), x, y, w, m.hover); return; }
    if (m.kind == MENU_TASKBAR) { rows(kTaskbar, sizeof(kTaskbar) / sizeof(kTaskbar[0]), x, y, w, m.hover); return; }
    if (m.kind == MENU_FILE_PHOTO) {
        rows(kFilePhoto, sizeof(kFilePhoto) / sizeof(kFilePhoto[0]), x, y, w, m.hover);
        return;
    }
    if (m.kind == MENU_FILE_TRASH) {
        rows(kFileTrash, sizeof(kFileTrash) / sizeof(kFileTrash[0]), x, y, w, m.hover);
        return;
    }
    if (m.kind == MENU_ICON_PROG) {
        if (m.minimized) {   // P-2026-11-29.44: a system icon (Tài liệu của tôi / Máy tính / Nơi mạng) — Thuộc tính dim
            const Row sys[] = {
                {kOpen, false, false, true, G_NONE},
                {nullptr, false, false, false, G_NONE},
                {kShortcut, true, false, false, G_NONE},
                {kDelete, true, false, false, G_NONE},
                {kRename, true, false, false, G_NONE},
                {nullptr, false, false, false, G_NONE},
                {kProps, true, false, false, G_NONE},
            };
            rows(sys, sizeof(sys) / sizeof(sys[0]), x, y, w, m.hover);
            return;
        }
        rows(kIconProg, sizeof(kIconProg) / sizeof(kIconProg[0]), x, y, w, m.hover);
        return;
    }
    if (m.kind == MENU_ICON_TRASH) {   // Thùng rác: Mở · Dọn sạch Thùng rác (dim when empty = m.minimized) · — · Thuộc tính
        const Row bin[] = {
            {kOpen, false, false, true, G_NONE},
            {kEmptyBin, m.minimized, false, false, G_NONE},
            {nullptr, false, false, false, G_NONE},
            {kProps, false, false, false, G_NONE},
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
