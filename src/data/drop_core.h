#pragma once
// XP's menu-bar drop-down menus (P-2026-11-29.37, screen_specs §17 XP-Drop). Pure, host-tested.
//
// Every window with a menu bar (Explorer, Máy tính bỏ túi, Trình quản lý tác vụ, Ghi chú, Xếp bài, Dò mìn) opens one
// of these menus under the bar item clicked; Explorer's ▾ Quay lại / Xem ▾ open two more under its toolbar, and
// Trình quản lý tác vụ › Xem › Tốc độ cập nhật ▸ a sub-menu. A menu is a list of rows in flash (label id + flags);
// what changes with the window (dim, ✓, •, the places of ▾ Quay lại) is filled in by [build] from a [Ctx].
// The label id is also the command: the window does what its label says.
//
// Frame as the context menus (XP-Menu): 1-px #ACA899, white, pad 2, items 17, separators 7; width from the design
// (7 × longest label + 25, + 12 with ▸); x = the bar item's x, kept right ≤ 236; y 39.
#include <stdint.h>
#include "xp_core.h"
#ifdef ARDUINO
#include <pgmspace.h>
#define DROP_PROGMEM PROGMEM
#define DROP_RD(p) pgm_read_byte(p)
#else
#define DROP_PROGMEM
#define DROP_RD(p) (*(const uint8_t*)(p))
#endif

namespace Drop {

enum Label : uint8_t {
    L_OPEN, L_RESTORE, L_DELETE, L_RENAME, L_PROPS, L_CLOSE,                 // Explorer › Tệp
    L_UNDO, L_CUT, L_COPY, L_PASTE, L_SELALL, L_INVERT,                      // Sửa
    L_TOOLBARS, L_STATUSBAR, L_THUMBS, L_DETAILS, L_GOTO, L_REFRESH,         // Xem
    L_FOLDEROPT,                                                             // Công cụ
    L_HELPSUPPORT, L_HELPTOPICS, L_ABOUT,                                    // Trợ giúp (L_ABOUT: + the program's name)
    L_PLACE0, L_PLACE1, L_PLACE2, L_PLACE3, L_PLACE4, L_PLACE5,              // ▾ Quay lại: L_PLACE0 + ExplorerCore::Place
    L_STANDARD, L_SCIENTIFIC, L_GROUP,                                       // Máy tính bỏ túi › Xem
    L_NEWTASK, L_EXIT_TM, L_ONTOP, L_MINONUSE, L_HIDEMIN,                    // Trình quản lý tác vụ
    L_REFRESHNOW, L_SPEED, L_COLUMNS,
    L_TILEH, L_TILEV, L_MINIMIZE, L_MAXIMIZE, L_CASCADE, L_FRONT,
    L_HIGH, L_NORMAL, L_LOW, L_PAUSED,                                       //   › Tốc độ cập nhật ▸
    L_NEW, L_OPENDOTS, L_SAVE, L_SAVEAS, L_PRINT, L_EXIT, L_FIND, L_WRAP, L_FONT,   // Ghi chú (Thoát: all games too)
    L_NEWGAME, L_DRAW, L_OPTIONS,                                            // Xếp bài
    L_BEGINNER, L_INTER, L_EXPERT, L_CUSTOM, L_MARKS,                        // Dò mìn
    L_SORT_NAME, L_SORT_SIZE, L_SORT_TYPE, L_SORT_DATE, L_AUTO, L_GRID, L_SHOW_ICONS,   // P-.40 Sắp xếp biểu tượng ▸
    L_ADDRESS, L_LINKS, L_DESKBAR, L_QUICK,                                  //   Thanh công cụ ▸
    L_PICKGAME, L_REPLAY, L_STATS,                                           // P-.41 FreeCell › Trò chơi
    L_OPENLIB, L_NOWPLAYING, L_LIBRARY, L_FULLSCREEN, L_PAUSE, L_PLAY, L_STOP, L_PREV, L_NEXT, L_REPEAT,   // P-.46 WMP
    L_VOLUME, L_VOLUP, L_VOLDOWN, L_MUTE,
    L_COUNT,
    L_SEP = 0xFF,
};
enum Flag : uint8_t { DIM = 1, BOLD = 2, CHECK = 4, DOT = 8, ARROW = 16 };

enum Menu : int8_t {
    M_NONE = -1,
    M_EX_FILE, M_EX_EDIT, M_EX_VIEW, M_EX_TOOLS, M_EX_HELP, M_EX_BACK, M_EX_VIEWS,
    M_CALC_EDIT, M_CALC_VIEW, M_CALC_HELP,
    M_TM_FILE, M_TM_OPT, M_TM_VIEW, M_TM_WIN, M_TM_HELP, M_TM_SPEED,
    M_NOTE_FILE, M_NOTE_EDIT, M_NOTE_FORMAT, M_NOTE_VIEW, M_NOTE_HELP,
    M_SOL_GAME, M_SOL_HELP,
    M_MINES_GAME, M_MINES_HELP,
    M_DESK_ARRANGE, M_BAR_TOOLBARS,   // P-2026-11-29.40: sub-menus of the desktop / taskbar context menus
    M_FC_GAME, M_FC_HELP,             // P-2026-11-29.41: FreeCell
    M_WMP_FILE, M_WMP_VIEW, M_WMP_PLAY, M_WMP_HELP, M_WMP_VOL,   // P-2026-11-29.46: Windows Media Player
    M_COUNT
};

// Rows of every menu, one after the other: label, flags (static ones; [build] adds the window's).
const uint8_t kRows[][2] DROP_PROGMEM = {
    // M_EX_FILE (95): Mở · — · Xoá · Đổi tên · Thuộc tính · — · Đóng
    {L_OPEN, BOLD}, {L_SEP, 0}, {L_DELETE, 0}, {L_RENAME, DIM}, {L_PROPS, 0}, {L_SEP, 0}, {L_CLOSE, 0},
    // M_EX_EDIT (116): all dim — one file chosen at a time, no clipboard
    {L_UNDO, DIM}, {L_SEP, 0}, {L_CUT, DIM}, {L_COPY, DIM}, {L_PASTE, DIM}, {L_SEP, 0}, {L_SELALL, DIM},
    {L_INVERT, DIM},
    // M_EX_VIEW (137)
    {L_TOOLBARS, DIM | ARROW}, {L_STATUSBAR, DIM | CHECK}, {L_SEP, 0}, {L_THUMBS, 0}, {L_DETAILS, 0}, {L_SEP, 0},
    {L_GOTO, DIM | ARROW}, {L_REFRESH, 0},
    // M_EX_TOOLS (158)
    {L_FOLDEROPT, DIM},
    // M_EX_HELP (151)
    {L_HELPSUPPORT, 0}, {L_SEP, 0}, {L_ABOUT, 0},
    // M_EX_VIEWS (109)
    {L_THUMBS, 0}, {L_DETAILS, 0},
    // M_CALC_EDIT (53)
    {L_COPY, 0}, {L_PASTE, 0},
    // M_CALC_VIEW (102)
    {L_STANDARD, DOT}, {L_SCIENTIFIC, DIM}, {L_SEP, 0}, {L_GROUP, 0},
    // M_CALC_HELP (207)
    {L_HELPTOPICS, 0}, {L_SEP, 0}, {L_ABOUT, 0},
    // M_TM_FILE (207)
    {L_NEWTASK, DIM}, {L_SEP, 0}, {L_EXIT_TM, 0},
    // M_TM_OPT (137)
    {L_ONTOP, DIM | CHECK}, {L_MINONUSE, 0}, {L_HIDEMIN, DIM},
    // M_TM_VIEW (142)
    {L_REFRESHNOW, 0}, {L_SPEED, ARROW}, {L_SEP, 0}, {L_COLUMNS, DIM},
    // M_TM_WIN (116): on the task chosen in Ứng dụng
    {L_TILEH, DIM}, {L_TILEV, DIM}, {L_MINIMIZE, 0}, {L_MAXIMIZE, DIM}, {L_CASCADE, DIM}, {L_FRONT, 0},
    // M_TM_HELP (200)
    {L_HELPTOPICS, 0}, {L_SEP, 0}, {L_ABOUT, 0},
    // M_TM_SPEED (81)
    {L_HIGH, 0}, {L_NORMAL, 0}, {L_LOW, 0}, {L_PAUSED, 0},
    // M_NOTE_FILE (122)
    {L_NEW, DIM}, {L_OPENDOTS, 0}, {L_SAVE, DIM}, {L_SAVEAS, DIM}, {L_SEP, 0}, {L_PRINT, DIM}, {L_SEP, 0}, {L_EXIT, 0},
    // M_NOTE_EDIT (81): view only
    {L_CUT, DIM}, {L_COPY, DIM}, {L_PASTE, DIM}, {L_DELETE, DIM}, {L_SEP, 0}, {L_FIND, DIM}, {L_SEP, 0},
    {L_SELALL, DIM},
    // M_NOTE_FORMAT (116)
    {L_WRAP, DIM | CHECK}, {L_FONT, DIM},
    // M_NOTE_VIEW (137): XP dims it while Tự xuống dòng is on
    {L_STATUSBAR, DIM},
    // M_NOTE_HELP (151)
    {L_HELPTOPICS, 0}, {L_SEP, 0}, {L_ABOUT, 0},
    // M_SOL_GAME (112)
    {L_NEWGAME, BOLD}, {L_SEP, 0}, {L_DRAW, DIM}, {L_OPTIONS, DIM}, {L_SEP, 0}, {L_EXIT, 0},
    // M_SOL_HELP (151)
    {L_HELPTOPICS, 0}, {L_SEP, 0}, {L_ABOUT, 0},
    // M_MINES_GAME (109): 16 × 16 / 30 × 16 do not fit 240 px
    {L_NEWGAME, 0}, {L_SEP, 0}, {L_BEGINNER, CHECK}, {L_INTER, DIM}, {L_EXPERT, DIM}, {L_CUSTOM, DIM}, {L_SEP, 0},
    {L_MARKS, DIM}, {L_SEP, 0}, {L_EXIT, 0},
    // M_MINES_HELP (144)
    {L_HELPTOPICS, 0}, {L_SEP, 0}, {L_ABOUT, 0},
    // M_DESK_ARRANGE (130): Tên / Loại = one-off orders (no •, as XP); Kích thước / Sửa đổi: shortcuts have neither;
    // ✓ Tự sắp xếp / Căn theo lưới: always (no dragging)
    {L_SORT_NAME, 0}, {L_SORT_SIZE, DIM}, {L_SORT_TYPE, 0}, {L_SORT_DATE, DIM}, {L_SEP, 0}, {L_AUTO, DIM | CHECK},
    {L_GRID, DIM | CHECK}, {L_SEP, 0}, {L_SHOW_ICONS, 0},
    // M_BAR_TOOLBARS (130)
    {L_ADDRESS, DIM}, {L_LINKS, DIM}, {L_DESKBAR, DIM}, {L_QUICK, 0},
    // M_FC_GAME (109): Chọn ván... needs typing a number; Thống kê / Tùy chọn not kept; Hoàn tác one step
    {L_NEWGAME, 0}, {L_PICKGAME, DIM}, {L_REPLAY, 0}, {L_SEP, 0}, {L_STATS, DIM}, {L_OPTIONS, DIM}, {L_SEP, 0},
    {L_UNDO, 0}, {L_SEP, 0}, {L_EXIT, 0},
    // M_FC_HELP (151)
    {L_HELPTOPICS, 0}, {L_SEP, 0}, {L_ABOUT, 0},
    // M_WMP_FILE (102): Mở thư viện · — · Đóng
    {L_OPENLIB, 0}, {L_SEP, 0}, {L_CLOSE, 0},
    // M_WMP_VIEW (116): • Đang phát / Thư viện · — · Toàn màn hình
    {L_NOWPLAYING, 0}, {L_LIBRARY, 0}, {L_SEP, 0}, {L_FULLSCREEN, 0},
    // M_WMP_PLAY (93): Tạm dừng / Phát (bold) · Dừng · — · Trước · Sau · — · ✓ Lặp lại · — · Âm lượng ▸
    {L_PAUSE, BOLD}, {L_STOP, 0}, {L_SEP, 0}, {L_PREV, 0}, {L_NEXT, 0}, {L_SEP, 0}, {L_REPEAT, 0}, {L_SEP, 0},
    {L_VOLUME, ARROW},
    // M_WMP_HELP (186)
    {L_HELPTOPICS, 0}, {L_SEP, 0}, {L_ABOUT, 0},
    // M_WMP_VOL (88)
    {L_VOLUP, 0}, {L_VOLDOWN, 0}, {L_MUTE, 0},
};
// Per menu: first row, row count, width, owner program, its menu-bar item (−1 = not a bar menu).
struct Spec { uint8_t first, count, w; int8_t prog, bar; };
const Spec kSpecs[M_COUNT] DROP_PROGMEM = {
    {0, 7, 95, XPCore::PROG_EXPLORER, 0},   {7, 8, 116, XPCore::PROG_EXPLORER, 1},
    {15, 8, 137, XPCore::PROG_EXPLORER, 2}, {23, 1, 158, XPCore::PROG_EXPLORER, 3},
    {24, 3, 151, XPCore::PROG_EXPLORER, 4}, {0, 0, 146, XPCore::PROG_EXPLORER, -1},   // ▾ Quay lại: the places (P-.44: Tài liệu của tôi)
    {27, 2, 109, XPCore::PROG_EXPLORER, -1},
    {29, 2, 53, XPCore::PROG_CALC, 0},      {31, 4, 102, XPCore::PROG_CALC, 1},
    {35, 3, 207, XPCore::PROG_CALC, 2},
    {38, 3, 207, XPCore::PROG_TASKMGR, 0},  {41, 3, 137, XPCore::PROG_TASKMGR, 1},
    {44, 4, 142, XPCore::PROG_TASKMGR, 2},  {48, 6, 116, XPCore::PROG_TASKMGR, 3},
    {54, 3, 200, XPCore::PROG_TASKMGR, 4},  {57, 4, 81, XPCore::PROG_TASKMGR, -1},    // Tốc độ cập nhật ▸
    {61, 8, 122, XPCore::PROG_NOTE, 0},     {69, 8, 81, XPCore::PROG_NOTE, 1},
    {77, 2, 116, XPCore::PROG_NOTE, 2},     {79, 1, 137, XPCore::PROG_NOTE, 3},
    {80, 3, 151, XPCore::PROG_NOTE, 4},
    {83, 6, 112, XPCore::PROG_SOL, 0},      {89, 3, 151, XPCore::PROG_SOL, 1},
    {92, 10, 109, XPCore::PROG_MINES, 0},   {102, 3, 144, XPCore::PROG_MINES, 1},
    {105, 9, 130, XPCore::PROG_NONE, -1},   {114, 4, 130, XPCore::PROG_NONE, -1},
    {118, 10, 109, XPCore::PROG_FREECELL, 0}, {128, 3, 151, XPCore::PROG_FREECELL, 1},
    {131, 3, 102, XPCore::PROG_MEDIA, 0},   {134, 4, 116, XPCore::PROG_MEDIA, 1},
    {138, 9, 93, XPCore::PROG_MEDIA, 2},    {147, 3, 186, XPCore::PROG_MEDIA, 3},
    {150, 3, 88, XPCore::PROG_MEDIA, -1},   // Âm lượng ▸
};
inline Spec spec(int m) {
    Spec s;
    const uint8_t* p = (const uint8_t*)&kSpecs[m];
    uint8_t* d = (uint8_t*)&s;
    for (unsigned i = 0; i < sizeof(Spec); i++) d[i] = DROP_RD(p + i);
    return s;
}

// ── The menu bars (labels in flash, '|' between; character counts for XPCore::menuBarX) ──
const char kBarEx[] DROP_PROGMEM = "Tệp|Sửa|Xem|Công cụ|Trợ giúp";
const char kBarCalc[] DROP_PROGMEM = "Sửa|Xem|Trợ giúp";
const char kBarTm[] DROP_PROGMEM = "Tệp|Tùy chọn|Xem|Cửa sổ|Trợ giúp";
const char kBarNote[] DROP_PROGMEM = "Tệp|Sửa|Định dạng|Xem|Trợ giúp";
const char kBarGame[] DROP_PROGMEM = "Trò chơi|Trợ giúp";
const char kBarWmp[] DROP_PROGMEM = "Tệp|Xem|Phát|Trợ giúp";   // P-2026-11-29.46
// One bar per program (in flash; [barOf] copies it out — no RAM tables, ESP8266).
struct Bar { const char* labels; uint8_t chars[5]; int8_t n; int8_t first; };   // first = its first Menu
const Bar kBars[8] DROP_PROGMEM = {
    {kBarEx, {3, 3, 3, 7, 8}, 5, M_EX_FILE},     {kBarCalc, {3, 3, 8, 0, 0}, 3, M_CALC_EDIT},
    {kBarTm, {3, 8, 3, 6, 8}, 5, M_TM_FILE},     {kBarNote, {3, 3, 9, 3, 8}, 5, M_NOTE_FILE},
    {kBarGame, {8, 8, 0, 0, 0}, 2, M_SOL_GAME},  {kBarGame, {8, 8, 0, 0, 0}, 2, M_MINES_GAME},
    {kBarGame, {8, 8, 0, 0, 0}, 2, M_FC_GAME},   {kBarWmp, {3, 3, 4, 8, 0}, 4, M_WMP_FILE},
};
inline Bar barOf(int prog) {
    const int i = prog == XPCore::PROG_EXPLORER ? 0 : prog == XPCore::PROG_CALC ? 1 : prog == XPCore::PROG_TASKMGR ? 2
                : prog == XPCore::PROG_NOTE ? 3 : prog == XPCore::PROG_SOL ? 4 : prog == XPCore::PROG_MINES ? 5
                : prog == XPCore::PROG_FREECELL ? 6 : prog == XPCore::PROG_MEDIA ? 7 : -1;
    Bar b;
    if (i < 0) { b.labels = nullptr; b.n = 0; b.first = M_NONE; return b; }
    const uint8_t* p = (const uint8_t*)&kBars[i];
    uint8_t* d = (uint8_t*)&b;
    for (unsigned k = 0; k < sizeof(Bar); k++) d[k] = DROP_RD(p + k);
    return b;
}
// The menu of [prog]'s bar item under (x, y), M_NONE when none.
inline int barMenuAt(int prog, int x, int y) {
    const Bar b = barOf(prog);
    if (!b.n) return M_NONE;
    const int i = XPCore::menuBarHit(b.chars, b.n, x, y);
    return i < 0 ? M_NONE : b.first + i;
}

// ── What the window says about itself (filled by main.cpp) ──
// Plain structs with no member defaults: a struct with defaults is copied from a template that sits in RAM (ESP8266).
// Always declare them zeroed: `Ctx c{};`, `Built b{};`.
struct Ctx {
    uint8_t exPlace;              // ExplorerCore::Place
    bool exSel;                   //   a file chosen
    bool exDetails;               //   Ảnh của tôi shown as Details
    uint8_t exBack[4], exNBack;   //   ▾ Quay lại: the places to go back to (oldest first)
    bool props;                   // the Thuộc tính window exists in this firmware (P-2026-11-29.39)
    bool about;                   // the Giới thiệu box exists (P-2026-11-29.38)
    bool calcClip, calcGroup;
    bool tmMinOnUse, tmTask;      // Trình quản lý tác vụ: Ứng dụng with a task chosen
    uint8_t tmSpeed;              // 0 Cao, 1 Thường, 2 Thấp, 3 Tạm dừng
    bool deskIcons, quickLaunch;  // P-2026-11-29.40: ✓ Hiện biểu tượng, ✓ Khởi chạy nhanh
    bool fcUndo;                  // P-2026-11-29.41: FreeCell has a move to take back
    bool wmpNow, wmpActive, wmpLoop, wmpMute, wmpAny;   // P-2026-11-29.46: Đang phát shown / playing / ✓ / a video
};

constexpr int kMaxRows = 10;
struct Built {                        // n = 0: none (then [menu] means nothing)
    int8_t menu;
    uint8_t n;                        // rows (separators included)
    uint8_t label[kMaxRows], flags[kMaxRows];
    int16_t x, y, w, h;
};
inline int rowsH(const Built& b) {
    int h = 2 * XPCore::kMenuPad;
    for (int i = 0; i < b.n; i++) h += b.label[i] == L_SEP ? XPCore::kMenuSepH : XPCore::kMenuItemH;
    return h;
}
inline int items(const Built& b) {
    int c = 0;
    for (int i = 0; i < b.n; i++) if (b.label[i] != L_SEP) c++;
    return c;
}
// Item [i] (separators not counted): its row, −1 when none.
inline int rowOf(const Built& b, int i) {
    for (int r = 0, c = 0; r < b.n; r++) {
        if (b.label[r] == L_SEP) continue;
        if (c++ == i) return r;
    }
    return -1;
}
inline int itemTop(const Built& b, int i) {
    int y = b.y + XPCore::kMenuPad;
    for (int r = 0, c = 0; r < b.n; r++) {
        if (b.label[r] != L_SEP && c++ == i) return y;
        y += b.label[r] == L_SEP ? XPCore::kMenuSepH : XPCore::kMenuItemH;
    }
    return y;
}

inline void setFlag(uint8_t& f, uint8_t bit, bool on) { f = on ? (uint8_t)(f | bit) : (uint8_t)(f & ~bit); }

// Menu [m] as the window [c] shows it; [parent] = for a sub-menu, the menu it opens from (its place).
inline Built build(int m, const Ctx& c, const Built* parent = nullptr) {
    Built b{};
    if (m < 0 || m >= M_COUNT) return b;
    const Spec s = spec(m);
    b.menu = (int8_t)m;
    b.w = s.w;
    if (m == M_EX_BACK) {   // ▾ Quay lại: newest first (XP), at most 4
        for (int i = c.exNBack - 1; i >= 0 && b.n < 4; i--) {
            b.label[b.n] = (uint8_t)(L_PLACE0 + c.exBack[i]);
            b.flags[b.n++] = 0;
        }
    } else {
        for (int i = 0; i < s.count && b.n < kMaxRows; i++) {
            b.label[b.n] = DROP_RD(&kRows[s.first + i][0]);
            b.flags[b.n++] = DROP_RD(&kRows[s.first + i][1]);
        }
    }
    const bool trash = c.exPlace == 2, photos = c.exPlace == 1;
    for (int i = 0; i < b.n; i++) {
        uint8_t& f = b.flags[i];
        const uint8_t l = b.label[i];   // if-chains, not a switch: its jump table would sit in RAM (ESP8266)
        if (l == L_OPEN) {
            if (trash && m == M_EX_FILE) b.label[i] = L_RESTORE;   // Thùng rác: Khôi phục in its place (XP)
            setFlag(f, DIM, !c.exSel);
        } else if (l == L_DELETE) {
            if (m == M_EX_FILE) setFlag(f, DIM, !c.exSel);
        } else if (l == L_PROPS) {
            setFlag(f, DIM, !c.exSel || !c.props);
        } else if (l == L_THUMBS) {
            setFlag(f, DIM, !photos);   // Thùng rác: Details only; Máy tính: its own view
            setFlag(f, DOT, photos && !c.exDetails);
        } else if (l == L_DETAILS) {
            setFlag(f, DIM, !photos);
            setFlag(f, DOT, trash || (photos && c.exDetails));
        } else if (l == L_ABOUT) {
            setFlag(f, DIM, !c.about);
        } else if (l == L_PASTE) {
            if (m == M_CALC_EDIT) setFlag(f, DIM, !c.calcClip);
        } else if (l == L_GROUP) {
            setFlag(f, CHECK, c.calcGroup);
        } else if (l == L_MINONUSE) {
            setFlag(f, CHECK, c.tmMinOnUse);
        } else if (l == L_MINIMIZE || l == L_FRONT) {
            setFlag(f, DIM, !c.tmTask);
        } else if (l >= L_HIGH && l <= L_PAUSED) {
            setFlag(f, DOT, l - L_HIGH == c.tmSpeed);
        } else if (l == L_UNDO && m == M_FC_GAME) {
            setFlag(f, DIM, !c.fcUndo);
        } else if (l == L_PAUSE) {   // P-2026-11-29.46: Tạm dừng while it plays, else Phát (bold either way)
            if (!c.wmpActive) b.label[i] = L_PLAY;
            setFlag(f, DIM, !c.wmpAny);
        } else if (l == L_STOP || l == L_PREV || l == L_NEXT) {
            setFlag(f, DIM, !c.wmpAny);
        } else if (l == L_NOWPLAYING) {
            setFlag(f, DOT, c.wmpNow);
        } else if (l == L_LIBRARY) {
            setFlag(f, DOT, !c.wmpNow);
        } else if (l == L_REPEAT) {
            setFlag(f, CHECK, c.wmpLoop);
        } else if (l == L_MUTE) {
            setFlag(f, CHECK, c.wmpMute);
        } else if (l == L_SHOW_ICONS) {
            setFlag(f, CHECK, c.deskIcons);
        } else if (l == L_QUICK) {
            setFlag(f, CHECK, c.quickLaunch);
        }
    }
    b.h = (int16_t)rowsH(b);
    if (m == M_EX_BACK) { b.x = 4; b.y = 62; }
    else if (m == M_EX_VIEWS) { b.x = 127; b.y = 62; }
    else if (s.bar < 0 && parent) {   // a sub-menu: right of its parent's item, else left (XP)
        int pi = 0;
        for (int i = 0, k = 0; i < parent->n; i++) {
            if (parent->label[i] == L_SEP) continue;
            if (parent->flags[i] & ARROW) { pi = k; break; }
            k++;
        }
        const int right = parent->x + parent->w - 3, left = parent->x - b.w + 3;
        // P-2026-11-29.40: room on neither side → against the screen edge on the wider side, over its parent (XP).
        b.x = (int16_t)(right + b.w <= 236 ? right : left >= 2 ? left : 240 - parent->x - parent->w >= parent->x
                                                                         ? 236 - b.w : 2);
        b.y = (int16_t)(itemTop(*parent, pi) - 2);
        // L-14: kept above the taskbar (bottom ≤ 213) — XP moves a sub-menu up to fit the screen.
        if (b.y + b.h > 214) b.y = (int16_t)(214 - b.h);
        if (b.y < 0) b.y = 0;
    } else {
        const Bar bar = barOf(s.prog);
        int x = bar.n ? XPCore::menuBarX(bar.chars, s.bar) : 2;
        if (x + b.w > 236) x = 236 - b.w;
        b.x = (int16_t)x;
        b.y = 39;
    }
    return b;
}
// The sub-menu item [i] of [b] opens (M_NONE: none).
inline int subOf(const Built& b, int i) {
    const int r = rowOf(b, i);
    if (r < 0 || !(b.flags[r] & ARROW) || (b.flags[r] & DIM)) return M_NONE;
    return b.label[r] == L_SPEED ? M_TM_SPEED : b.label[r] == L_VOLUME ? M_WMP_VOL : M_NONE;
}
// P-2026-11-29.40: a context menu (x, y, w) as the parent of its sub-menu (its ▸ is the first item).
inline Built ctxParent(int x, int y, int w) {
    Built p{};
    p.n = 1;
    p.label[0] = L_OPEN;
    p.flags[0] = ARROW;
    p.x = (int16_t)x; p.y = (int16_t)y; p.w = (int16_t)w;
    return p;
}

inline bool has(const Built& b, int x, int y) { return b.n && x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h; }
// The item under (x, y): index without separators, −1 for a separator / the frame / outside.
inline int itemAt(const Built& b, int x, int y) {
    if (!has(b, x, y)) return -1;
    int top = b.y + XPCore::kMenuPad;
    for (int r = 0, c = 0; r < b.n; r++) {
        const bool sep = b.label[r] == L_SEP;
        const int rh = sep ? XPCore::kMenuSepH : XPCore::kMenuItemH;
        if (y >= top && y < top + rh) return sep ? -1 : c;
        top += rh;
        if (!sep) c++;
    }
    return -1;
}
inline uint8_t labelOf(const Built& b, int i) { const int r = rowOf(b, i); return r < 0 ? L_SEP : b.label[r]; }
inline bool usable(const Built& b, int i) { const int r = rowOf(b, i); return r >= 0 && !(b.flags[r] & DIM); }
// ↑ / ↓ (XP walks over dim items too, separators skipped), wrapping; from −1 = the first / the last.
inline int step(const Built& b, int i, int d) {
    const int n = items(b);
    if (!n) return -1;
    if (i < 0) return d > 0 ? 0 : n - 1;
    return ((i + d) % n + n) % n;
}
// ← / → on a bar menu: the bar's menu before / after (wrapping); M_NONE for ▾ / sub-menus.
inline int nextBarMenu(int m, int d) {
    if (m < 0 || m >= M_COUNT) return M_NONE;
    const Spec s = spec(m);
    if (s.bar < 0) return M_NONE;
    const Bar bar = barOf(s.prog);
    return bar.first + ((s.bar + d) % bar.n + bar.n) % bar.n;
}
inline int barIndex(int m) { return m < 0 || m >= M_COUNT ? -1 : spec(m).bar; }
inline int progOf(int m) { return m < 0 || m >= M_COUNT ? XPCore::PROG_NONE : spec(m).prog; }

}  // namespace Drop
