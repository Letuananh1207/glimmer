#pragma once
// What the mouse cursor is over (P-2026-11-27.24, screen_specs §17 XP-Pointer) — pure, host-tested.
//
// The app is the mouse; the device knows where every Start menu row, Tắt máy tính button, taskbar
// button and caption button is, so it lights the one under the cursor itself (as XP's hot tracking).
// The app may also pick a row (arrow keys): its hover wins over the cursor's.
//
//   Start menu (xp_start.cpp)   hover = left column (pinned Claude / Codex when the agent skill is on,
//                               then the 3 most frequently used (P-.25), Tất cả chương trình), then the
//                               right column (Ảnh, Máy tính, Cài đặt, Trợ giúp — P-.36 / .42), then the
//                               bottom band (Đăng xuất, Tắt máy); sub = the All Programs sub-menu
//                               (folders Phụ kiện / Trò chơi, then every installed program; P-2026-11-29.33);
//                               folder = the folder open, its one item lit = fitem
//   Tắt máy tính (xp_turnoff)   0 Chờ, 1 Tắt, 2 Khởi động lại, 3 Hủy
//   hot (taskbar, title bar)    a taskbar slot, the _ or × caption button
#include <stdint.h>
#include "xp_core.h"

namespace PointerCore {

struct Rect {
    int16_t x = 0, y = 0, w = 0, h = 0;
    bool has(int px, int py) const { return w > 0 && px >= x && px < x + w && py >= y && py < y + h; }
};

inline Rect rect(int x, int y, int w, int h) {
    Rect r; r.x = (int16_t)x; r.y = (int16_t)y; r.w = (int16_t)w; r.h = (int16_t)h; return r;
}

// ── Start menu ──────────────────────────────────────────────────────────────

enum StartItem : uint8_t {
    S_CLAUDE, S_CODEX,                                                     // left column: pinned
    S_PHOTO, S_WEATHER, S_CLOCK, S_MINES, S_AI, S_TREND, S_AGENTS, S_CALC, //   most frequently used (3)
    S_SOL, S_NOTE,                                                         //   (P-2026-11-29.35)
    S_FREECELL,                                                            //   (P-2026-11-29.41)
    S_ALL,
    S_PICTURES, S_COMPUTER, S_SETTINGS, S_HELP,                            // right column (P-.36; Trợ giúp P-.42)
    S_SEARCH, S_RUN,                                                       //   Tìm kiếm · Chạy... (P-2026-11-29.45)
    S_LOGOFF, S_TURNOFF,                                                   // bottom band
    S_ITEM_COUNT,
};

// Sub-menu rows (P-2026-11-29.33, as XP: folders first): Phụ kiện ▸ (Máy tính bỏ túi) and Trò chơi ▸ (Dò mìn)
// when Giải trí is on, then every installed program in this order. Thêm / gỡ stays in the right column only.
enum SubItem : uint8_t {
    SUB_ACCESSORIES, SUB_GAMES, SUB_CLAUDE, SUB_CODEX, SUB_AI, SUB_TREND, SUB_AGENTS, SUB_PHOTO, SUB_WEATHER,
    SUB_CLOCK, SUB_COUNT
};
enum Folder : int8_t { F_NONE = -1, F_ACCESSORIES = 0, F_GAMES = 1 };

constexpr int kStartMaxItems = S_ITEM_COUNT;

struct StartLayout {
    int n = 0;                              // items, in hover order
    uint8_t item[kStartMaxItems] = {};      // StartItem
    Rect row[kStartMaxItems];               // the lit band
    int subN = 0;
    uint8_t sub[SUB_COUNT] = {};            // SubItem
    Rect subRow[SUB_COUNT];
    Rect subBox;                            // the sub-menu's frame (144, top, 96 × h)
};

// What the Start menu shows: installed programs (XPCore::installedOf) and the 3 opened last.
struct StartInputs {
    XPCore::Installed in{};
    int8_t recent[XPCore::kRecentN] = {XPCore::PROG_NONE, XPCore::PROG_NONE, XPCore::PROG_NONE};
};

inline StartItem startItemOf(int prog) {
    switch (prog) {
        case XPCore::PROG_PHOTO:   return S_PHOTO;
        case XPCore::PROG_WEATHER: return S_WEATHER;
        case XPCore::PROG_CLOCK:   return S_CLOCK;
        case XPCore::PROG_MINES:   return S_MINES;
        case XPCore::PROG_AI:      return S_AI;
        case XPCore::PROG_TREND:   return S_TREND;
        case XPCore::PROG_CALC:    return S_CALC;
        case XPCore::PROG_SOL:     return S_SOL;
        case XPCore::PROG_NOTE:    return S_NOTE;
        case XPCore::PROG_FREECELL: return S_FREECELL;
        default:                   return S_AGENTS;
    }
}

// Program a left-column / sub-menu row opens; PROG_NONE for the others.
inline int progOfItem(int item) {
    switch (item) {
        case S_CLAUDE: return XPCore::PROG_CLAUDE;   case S_CODEX: return XPCore::PROG_CODEX;
        case S_PHOTO: return XPCore::PROG_PHOTO;     case S_WEATHER: return XPCore::PROG_WEATHER;
        case S_CLOCK: return XPCore::PROG_CLOCK;     case S_MINES: return XPCore::PROG_MINES;
        case S_AI: return XPCore::PROG_AI;           case S_TREND: return XPCore::PROG_TREND;
        case S_AGENTS: return XPCore::PROG_AGENTS;   case S_CALC: return XPCore::PROG_CALC;
        case S_SOL: return XPCore::PROG_SOL;         case S_NOTE: return XPCore::PROG_NOTE;
        case S_FREECELL: return XPCore::PROG_FREECELL;
        default: return XPCore::PROG_NONE;
    }
}
inline int progOfSub(int sub) {
    static const int8_t kProg[SUB_COUNT] = {
        XPCore::PROG_NONE, XPCore::PROG_NONE, XPCore::PROG_CLAUDE, XPCore::PROG_CODEX, XPCore::PROG_AI,
        XPCore::PROG_TREND, XPCore::PROG_AGENTS, XPCore::PROG_PHOTO, XPCore::PROG_WEATHER, XPCore::PROG_CLOCK};
    return sub >= 0 && sub < SUB_COUNT ? kProg[sub] : XPCore::PROG_NONE;
}
// The folder a sub-menu row is (F_NONE = a program), and its programs (P-2026-11-29.35: 2 each, A–Z as XP):
// Phụ kiện = Ghi chú, Máy tính bỏ túi; Trò chơi = Dò mìn, Xếp bài.
inline int folderOfSub(int sub) {
    return sub == SUB_ACCESSORIES ? F_ACCESSORIES : sub == SUB_GAMES ? F_GAMES : F_NONE;
}
// P-2026-11-29.41: Trò chơi has 3 (Dò mìn · FreeCell · Xếp bài, alphabetical), Phụ kiện 2.
constexpr int kFolderItemsMax = 3;
inline int folderItems(int f) { return f == F_GAMES ? 3 : f == F_ACCESSORIES ? 3 : 0; }   // P-.46: + Media Player
inline int folderProg(int f, int i = 0) {
    if (f == F_ACCESSORIES)
        return i == 0 ? XPCore::PROG_NOTE : i == 1 ? XPCore::PROG_CALC : i == 2 ? XPCore::PROG_MEDIA : XPCore::PROG_NONE;
    if (f == F_GAMES)
        return i == 0 ? XPCore::PROG_MINES : i == 1 ? XPCore::PROG_FREECELL : i == 2 ? XPCore::PROG_SOL : XPCore::PROG_NONE;
    return XPCore::PROG_NONE;
}

// Rows (source XP-Start-XP / XP-Start-Final, P-2026-11-29.36): pinned rows 28 tall from y 36, the 2 most frequently
// used 30 tall from y 99 (38 without the pins), All Programs (2, 167); right column Ảnh · Máy tính · — · Cài đặt 21
// tall from y 38, a separator step of 8 after Máy tính; bottom buttons Đăng xuất / Tắt máy 16 px + label. The
// sub-menu (P-2026-11-29.33 XP-Start-Folders): frame (144, 2, 96 × 4 + 20n), rows 20 tall from y 4, lit band
// (145, row, 94×20).
inline void startLayout(const StartInputs& si, StartLayout& L) {
    using namespace XPCore;
    L = StartLayout();
    const Installed& in = si.in;
    auto add = [&L](StartItem it, Rect r) { L.item[L.n] = it; L.row[L.n] = r; L.n++; };
    if (in.agent) {
        add(S_CLAUDE, rect(2, 36, 149, 28));
        add(S_CODEX, rect(2, 64, 149, 28));
    }
    int8_t rows[kRecentN];
    // P-2026-11-29.36 (XP-Start-Final): the 2 opened last, 32-px icons, rows 30 tall from y 99 (38 without the pins).
    const int nr = recentRows(si.recent, in, rows) < kRecentShown ? recentRows(si.recent, in, rows) : kRecentShown;
    int y = in.agent ? 99 : 38;
    for (int i = 0; i < nr; i++, y += 30) add(startItemOf(rows[i]), rect(2, y, 149, 30));
    add(S_ALL, rect(2, 167, 149, 20));
    add(S_PICTURES, rect(154, 38, 84, 21));                // Ảnh → Explorer › Ảnh của tôi
    add(S_COMPUTER, rect(154, 59, 84, 21));                // Máy tính → Explorer › Máy tính
    add(S_SETTINGS, rect(154, 88, 84, 21));
    add(S_HELP, rect(153, 119, 86, 21));                   // P-2026-11-29.42 XP-Start-Help (under a rule y 112)
    add(S_SEARCH, rect(153, 140, 86, 21));                 // P-2026-11-29.45 XP-Start-RunSearch
    add(S_RUN, rect(153, 161, 86, 21));
    add(S_LOGOFF, rect(4, 192, 116, 20));                  // key 16 at (8, 194) + "Đăng xuất"
    add(S_TURNOFF, rect(161, 192, 76, 20));                // button 16 at (165, 194) + "Tắt máy"
    for (int s = 0; s < SUB_COUNT; s++) {
        const int f = folderOfSub(s);
        if (f != F_NONE ? installed(in, folderProg(f)) : installed(in, progOfSub(s))) L.sub[L.subN++] = (uint8_t)s;
    }
    for (int i = 0; i < L.subN; i++) L.subRow[i] = rect(145, 4 + 20 * i, 94, 20);
    L.subBox = rect(144, 2, 96, 4 + 20 * L.subN);
}

// The sub-menu row of folder [f], -1 = not shown.
inline int folderRowOf(const StartLayout& L, int f) {
    for (int i = 0; f != F_NONE && i < L.subN; i++) if (folderOfSub(L.sub[i]) == f) return i;
    return -1;
}
// Folder [f]'s menu opens to the LEFT (no room on the right), its first row level with the folder's:
// frame (5, 2 + 20k, 140 × 4 + 20n), row i (6, 4 + 20k + 20i, 138 × 20). Empty rect = not open.
inline Rect folderBox(const StartLayout& L, int f) {
    const int k = folderRowOf(L, f);
    return k < 0 ? Rect() : rect(5, 2 + 20 * k, 140, 4 + 20 * folderItems(f));
}
inline Rect folderItem(const StartLayout& L, int f, int i = 0) {
    const int k = folderRowOf(L, f);
    return k < 0 || i < 0 || i >= folderItems(f) ? Rect() : rect(6, 4 + 20 * k + 20 * i, 138, 20);
}

// The item under (x, y): its index in hover order, -1 = none. With All Programs open the sub-menu lies
// over the right column, so the right column is not under it there; nor is the left one under an open folder.
inline int startHit(const StartLayout& L, bool all, int x, int y, int folder = F_NONE) {
    if (all && L.subBox.has(x, y)) return -1;
    if (all && folderBox(L, folder).has(x, y)) return -1;
    for (int i = 0; i < L.n; i++) if (L.row[i].has(x, y)) return i;
    return -1;
}

inline int subHit(const StartLayout& L, bool all, int x, int y) {
    if (!all) return -1;
    for (int i = 0; i < L.subN; i++) if (L.subRow[i].has(x, y)) return i;
    return -1;
}
// The open folder's row under (x, y), else -1.
inline int folderHit(const StartLayout& L, bool all, int folder, int x, int y) {
    for (int i = 0; all && i < folderItems(folder); i++) if (folderItem(L, folder, i).has(x, y)) return i;
    return -1;
}

inline int startIndexOf(const StartLayout& L, StartItem it) {
    for (int i = 0; i < L.n; i++) if (L.item[i] == it) return i;
    return -1;
}

// ── Tắt máy tính (XP Turn off computer) ─────────────────────────────────────

enum TurnOffButton : int8_t { TO_STANDBY = 0, TO_OFF, TO_RESTART, TO_CANCEL, TO_COUNT };

// The three round-cornered buttons 24×24 centred on x 50 / 120 / 190, y 90; Hủy (164, 151, 54×21).
inline Rect turnOffButton(int i) {
    if (i == TO_CANCEL) return rect(164, 151, 54, 21);
    if (i < 0 || i > TO_CANCEL) return Rect();
    return rect(38 + 70 * i, 90, 24, 24);
}

inline int turnOffHit(int x, int y) {
    for (int i = 0; i < TO_COUNT; i++) if (turnOffButton(i).has(x, y)) return i;
    return -1;
}

// ── Đăng xuất Windows (P-2026-11-29.36, XP Log Off Windows) ──
enum LogOffButton : int8_t { LO_SWITCH = 0, LO_LOGOFF, LO_CANCEL, LO_COUNT };
// Chuyển: icon 32 at (52, 90) + label; Đăng xuất: icon 32 at (148, 90) + label; Hủy (150, 134, 52×21).
inline Rect logOffButton(int i) {
    switch (i) {
        case LO_SWITCH: return rect(36, 88, 56, 46);
        case LO_LOGOFF: return rect(132, 88, 72, 46);
        case LO_CANCEL: return rect(150, 134, 52, 21);
        default:        return Rect();
    }
}
inline int logOffHit(int x, int y) {
    for (int i = 0; i < LO_COUNT; i++) if (logOffButton(i).has(x, y)) return i;
    return -1;
}
// The welcome screen (log-on): the user tile (124, 86, 112×50) and Tắt máy tính (8, 216, 100×18).
inline bool logOnTile(int x, int y) { return rect(124, 86, 112, 50).has(x, y); }
inline bool logOnTurnOff(int x, int y) { return rect(6, 214, 104, 22).has(x, y); }

// ── Hot buttons (XP Luna hot tracking) ──────────────────────────────────────

constexpr int8_t kHotNone = -1, kHotMin = 10, kHotClose = 11;   // 0.. = taskbar slot
constexpr int8_t kHotQuick = 12;   // P-2026-11-29.40: Khởi chạy nhanh › Hiện màn nền (a flat button, lit under the mouse)

inline Rect captionRect(int8_t hot) {
    if (hot == kHotMin) return rect(184, 3, 16, 16);
    if (hot == kHotClose) return rect(220, 3, 16, 16);
    return Rect();
}

inline Rect hotRect(int8_t hot) {
    if (hot >= 0 && hot < XPCore::kSlots) return rect(XPCore::buttonX(hot), XPCore::kBtnY, XPCore::kBtnW, XPCore::kBtnH);
    if (hot == kHotQuick) return rect(73, 217, 20, 20);
    return captionRect(hot);
}

// What is hot under (x, y): a taskbar button holding a window ([bar]), or — on a screen with a title
// bar ([caption]) — its _ / × button. The □ button is always off and never lights; neither does start.
inline int8_t hotAt(const XPCore::BarState& bar, bool caption, int x, int y) {
    for (int i = 0; i < XPCore::slotsFor(bar.trayWeather); i++)
        if (bar.prog[i] >= 0 && hotRect((int8_t)i).has(x, y)) return (int8_t)i;
    if (XPCore::quickLaunch() && hotRect(kHotQuick).has(x, y)) return kHotQuick;
    if (caption) {
        if (captionRect(kHotMin).has(x, y)) return kHotMin;
        if (captionRect(kHotClose).has(x, y)) return kHotClose;
    }
    return kHotNone;
}

}  // namespace PointerCore
