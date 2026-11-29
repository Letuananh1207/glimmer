#pragma once
// The device is the XP computer (app plan app/docs/tasks/2026-11-28-thiet-bi-la-may-tinh.md): the app only sends the
// mouse (position + buttons) and keys over UDP; the device works out what a click hits and what it does, as Windows XP.
// Pure, host-tested. Stage 1: the desktop, the taskbar, the title bar's _ / ×, Start and Tắt máy tính; the cursor
// shape. Menus, keys and the windows' insides come in later stages (the app still drives those).
//
// Mouse datagram v2 (8 bytes, UDP :4210, as v1 but the buttons instead of the shape — the device picks the shape):
//   'G' 'C' 2 buttons seqHi seqLo x y      buttons: bit 0 left, bit 1 right held
// The app sends a button change 3 times with one seq (UDP may drop one); the device takes each seq once and works
// out press / release in order. A press then a release = a click; two presses ≤ 500 ms and ≤ 4 px apart = a double
// click (XP's defaults). No dragging yet (windows never move): the held state only marks presses.
#include <stdint.h>
#include <stddef.h>
#include "xp_core.h"
#include "photos_core.h"
#include "pointer_core.h"
#include "cursor_core.h"
#include "drop_core.h"

namespace InputCore {

constexpr uint8_t kMouseVersion = 2;
// What the device acts on so far (`/api/state` `input.stage`): 1 = desktop, taskbar, _ / ×, Start, Tắt máy tính;
// 3 = + menus, keys; 4 = + Thời tiết, Ngày và Giờ, Dò mìn; 5 = + the 4 XP programs; 6 = + typed text (the 'G' 'T'
// datagram, R-DK-34) into Chạy... / Kết quả tìm kiếm (P-2026-11-29.45).
constexpr uint8_t kStage = 6;
constexpr uint8_t kLeft = 1, kRight = 2;
constexpr uint32_t kDoubleMs = 500;
constexpr int kDoubleSlop = 4;

struct Mouse {
    uint16_t seq = 0;
    uint8_t  buttons = 0;
    uint8_t  x = 120, y = 120;
};

// A v2 mouse datagram; false = not one / malformed.
inline bool parseMouse(const uint8_t* p, size_t n, Mouse& out) {
    if (!p || n != CursorCore::kPacketLen || p[0] != 'G' || p[1] != 'C' || p[2] != kMouseVersion) return false;
    if (p[3] > (kLeft | kRight) || p[6] >= CursorCore::kScreen || p[7] >= CursorCore::kScreen) return false;
    out.buttons = p[3];
    out.seq = (uint16_t)(p[4] << 8 | p[5]);
    out.x = p[6];
    out.y = p[7];
    return true;
}

inline void encodeMouse(const Mouse& m, uint8_t out[CursorCore::kPacketLen]) {
    out[0] = 'G'; out[1] = 'C'; out[2] = kMouseVersion; out[3] = m.buttons;
    out[4] = (uint8_t)(m.seq >> 8); out[5] = (uint8_t)m.seq; out[6] = m.x; out[7] = m.y;
}

// ── presses ──
enum Press : uint8_t { PRESS_NONE = 0, PRESS_LEFT, PRESS_RIGHT };

// The presses (button going down) from [was] to [now]: left first.
inline int pressesOf(uint8_t was, uint8_t now, Press out[2]) {
    int n = 0;
    if ((now & kLeft) && !(was & kLeft)) out[n++] = PRESS_LEFT;
    if ((now & kRight) && !(was & kRight)) out[n++] = PRESS_RIGHT;
    return n;
}

// XP's double click: the second left press within kDoubleMs and kDoubleSlop px of the first. A double click ends the
// pair (a third press starts over).
struct ClickTrack {
    uint32_t at = 0;
    int16_t x = -100, y = -100;
    bool armed = false;
};
inline bool doubleClick(ClickTrack& t, uint32_t now, int x, int y) {
    const bool dbl = t.armed && now - t.at <= kDoubleMs && (x - t.x <= kDoubleSlop && t.x - x <= kDoubleSlop)
                  && (y - t.y <= kDoubleSlop && t.y - y <= kDoubleSlop);
    t.armed = !dbl;
    t.at = now;
    t.x = (int16_t)x;
    t.y = (int16_t)y;
    return dbl;
}

// ── what is on screen ──
struct Scene {
    bool desktop = false;          // the desktop (Home) shows
    bool caption = false;          // a window with its title bar shows (its _ / × work)
    int8_t shown = XPCore::PROG_NONE;   // the program of the window on screen
    XPCore::MenuKind menu = XPCore::MENU_NONE;
    bool all = false;              // Start: All Programs open
    int8_t folder = -1;            // Start › All Programs: the folder open (PointerCore::Folder)
    int8_t sub = -1, fitem = -1;   // Start › All Programs: the row lit, the open folder's item lit
    XPCore::BarState bar;
    XPCore::DeskIcon icons[XPCore::kDeskMax];
    int nIcons = 0;
    PointerCore::StartLayout start;
    bool explorer = true;          // this firmware has Máy tính (Start › Thiết bị, the Recycle Bin)
    // Stage 3: the context menu on screen (as drawn: clamped), the item lit, the desktop's selected icon.
    int16_t menuX = 0, menuY = 0;
    bool menuMin = false;          // window menu of a minimized window
    int8_t menuProg = XPCore::PROG_NONE;   // the window a window menu belongs to
    int8_t hover = -1;             // item lit (menus: index without separators; Start: hover order; box: button)
    int8_t sel = XPCore::PROG_NONE;        // desktop icon selected (kDeskTrash = the Recycle Bin)
    bool trashEmpty = true;        // P-2026-11-29.34: Thùng rác has nothing (its menu's Dọn sạch dims)
    bool logon = false;            // P-2026-11-29.36: the welcome screen shows (logged off)
    bool slideshow = false;        //   the Picture Viewer's slide show is on screen
    // P-2026-11-29.37: MENU_DROP — the drop-down and its sub-menu (n = 0: closed) as drawn; [hover] its item lit,
    // [fitem] the sub-menu's. [modal] = the window has a box up (its menu bar does nothing, as XP).
    int8_t drop = -1, dropSub = -1;   // Drop::Menu (the Built are made where needed: kept out of this struct's
    Drop::Ctx dropCtx{};              // RAM template)
    bool modal = false;
    bool about = false;            // P-2026-11-29.38: the About box is up over the window on screen
    bool run = false;              // P-2026-11-29.45: the Run box is up (over the desktop / a window)
    bool runErr = false;           //   its "Không tìm thấy" box
    int16_t runListB = 0;          //   the bottom of its list (0 = closed): the list may reach over the taskbar
    bool mediaFull = false;        // P-2026-11-29.46: Media Player's full screen (no taskbar): it takes it all
};

// Taskbar parts (y 214–239): start x 0–67; tray weather icon x 176–195 (weather skill); tray clock to the right.
constexpr int kBarY = 214, kStartRight = 68;
// The tray: weather icon x trayX..+20 (weather skill), the clock to its right (none when Hiện đồng hồ is off).
inline int trayClockX(bool weather) {
    if (!XPCore::trayClock()) return 240;
    return weather ? XPCore::trayX(true) + 20 : XPCore::kTrayX;
}
// Desktop icon cell (P-2026-11-29.44): 72 wide around its centre (the columns 72 apart), from the icon's top to its
// label's last line (icon + label, as XP's selection box).
constexpr int kIconHalfW = 36;
inline int iconCellH(int prog) { return XPCore::deskLabelDy(prog) + 13 * XPCore::deskLabelLines(prog) + 1; }

inline int iconAt(const Scene& s, int x, int y) {
    for (int i = 0; i < s.nIcons; i++) {
        const XPCore::DeskIcon& ic = s.icons[i];
        if (x >= ic.cx - kIconHalfW && x < ic.cx + kIconHalfW && y >= ic.y && y < ic.y + iconCellH(ic.prog)) return i;
    }
    return -1;
}

// ── what a left click does ──
enum Act : uint8_t {
    ACT_NONE,
    ACT_SELECT,        // desktop: select icon [prog] (PROG_NONE = drop the selection); the trash = kDeskTrash
    ACT_OPEN,          // open / bring up program [prog]; [arg] = Explorer place (0 Máy tính, 2 Thùng rác)
    ACT_TASKBAR,       // a taskbar button of [prog]: down when it is on screen, else up (XP)
    ACT_MINIMIZE,      // _ of the window on screen
    ACT_CLOSE,         // × of the window on screen
    ACT_START,         // start button: Start opens / closes
    ACT_START_ALL,     // Tất cả chương trình: the sub-menu opens / closes
    ACT_FOLDER,        // All Programs › a folder row: its menu opens ([arg] = PointerCore::Folder)
    ACT_START_NAV,     // keys in Start: [min] = All Programs open, [arg] = its row lit, [x] = folder open, [y] = its
                       // item lit, [prog] = left-column row lit (P-2026-11-29, as XP)
    ACT_START_CLOSE,   // a click outside Start: it closes
    ACT_SHOW_DESKTOP,  // Start › Desktop: every window down
    ACT_TURNOFF_BOX,   // Start › Khởi động lại / Tắt máy: XP's Tắt máy tính box
    ACT_STANDBY,       // Tắt máy tính › Chờ: the screen off
    ACT_POWER_OFF,     // › Tắt
    ACT_RESTART,       // › Khởi động lại
    ACT_TURNOFF_CLOSE, // › Hủy
    ACT_MENU_CLOSE,    // the context menu / Start / the box closes
    ACT_MENU_OPEN,     // stage 3: a context menu [arg] = MenuKind at (x, y) for window [prog] (minimized: [min])
    ACT_HOVER,         // stage 3: item [arg] lit (arrow keys)
    ACT_ALTTAB,        // stage 3: Alt+Tab — the box opens / the next tile ([arg] = 1, Shift = −1)
    ACT_ALTTAB_CANCEL, // Esc while the box is up
    ACT_INSIDE,        // stage 4: a click inside window [prog] at (x, y) — its channel works it out ([arg] 1 = right)
    ACT_INSIDE_KEY,    // stage 5: key [arg] (mods in x) for window [prog]
    ACT_FILE,          // P-2026-11-29.33: a file menu's item [arg] (FileCmd) on Explorer's selected file
    ACT_EMPTY_TRASH,   // P-2026-11-29.34: desktop Thùng rác › Dọn sạch — Explorer › Thùng rác with its confirm box
    ACT_NOTE_OPEN,     // P-2026-11-29.35: Ghi chú › Tệp › Mở... — the Mở box
    ACT_LOGOFF_BOX,    // P-2026-11-29.36: Start › Đăng xuất — XP's Log Off Windows box
    ACT_LOGOFF,        //   › Đăng xuất / Chuyển: every window closes, the welcome screen
    ACT_LOGON,         //   the welcome screen's user tile: back to the desktop
    ACT_SLIDE,         //   the slide show: [arg] = PhotoView::Show (prev, pause / play, next, delete, close)
    ACT_SOL_NEW,       //   Xếp bài › Trò chơi › Ván mới
    ACT_DROP_OPEN,     // P-2026-11-29.37: drop-down [arg] (Drop::Menu) of window [prog] opens; [x] = its item lit (−1)
    ACT_DROP_HOVER,    //   the open drop-down: item [arg] lit, [x] = its sub-menu open (−1), [y] = the sub's item lit
    ACT_DROP,          //   a drop-down item chosen: [arg] = Drop::Label, [x] = its index, [prog] = the window
    ACT_ABOUT_CLOSE,   // P-2026-11-29.38: the About box's OK / × / Enter / Esc
    ACT_PROPS,         // P-2026-11-29.39: Thuộc tính of [arg] = Props::Kind; [prog] = the program (desktop icon)
    ACT_RUN_BOX,       // P-2026-11-29.45: Start › Chạy... — XP's Run box
    ACT_RUN,           //   a click at (x, y) while the box is up (main.cpp: RunCore::click)
    ACT_RUN_KEY,       //   key [arg] (mods in x) for the box
};
enum FileCmd : int8_t { FILE_OPEN, FILE_DELETE, FILE_RESTORE, FILE_WALLPAPER, FILE_PROPS };   // P-.39: the last two

struct Action {
    Act kind = ACT_NONE;
    int8_t prog = XPCore::PROG_NONE;
    int8_t arg = -1;
    int16_t x = 0, y = 0;          // ACT_MENU_OPEN: where
    bool min = false;              // ACT_MENU_OPEN: the window is minimized
    bool dbl = false;              // ACT_INSIDE: the second click of a double click
};
inline Action act(Act k, int prog = XPCore::PROG_NONE, int arg = -1) {
    Action a; a.kind = k; a.prog = (int8_t)prog; a.arg = (int8_t)arg; return a;
}

constexpr int8_t kPlaceComputer = 0, kPlacePhotos = 1, kPlaceTrash = 2, kPlaceDocs = 3, kPlaceNet = 4;

// A desktop icon opened (double click, Enter, its menu's Mở; P-2026-11-29.44 as XP): Tài liệu của tôi / Máy tính /
// Nơi mạng (→ Kết nối mạng) / Thùng rác = Explorer there; a shortcut = its program.
inline Action openIcon(const Scene& s, int p);

// ── P-2026-11-29.37: menu-bar drop-downs (XP-Drop) — the actions they make ──
inline Action dropHover(int prog, int hover, int sub, int subHover) {
    Action a = act(ACT_DROP_HOVER, prog, hover);
    a.x = (int16_t)sub;
    a.y = (int16_t)subHover;
    return a;
}
inline Action dropOpen(int prog, int menu, int hover = -1) {
    Action a = act(ACT_DROP_OPEN, prog, menu);
    a.x = (int16_t)hover;
    return a;
}
inline Action dropChoose(int prog, const Drop::Built& b, int i) {
    if (!Drop::usable(b, i)) return Action();   // a dim item: lit, does nothing (XP)
    Action a = act(ACT_DROP, prog, Drop::labelOf(b, i));
    a.x = (int16_t)i;
    return a;
}
// ── Context menus (stage 3; rows as xp_menu.cpp draws them) ──
enum MenuItemId : uint8_t {
    MI_ARRANGE, MI_REFRESH, MI_PASTE, MI_PASTE_LINK, MI_NEW, MI_PROPS,                 // desktop
    MI_RESTORE, MI_MOVE, MI_SIZE, MI_MIN, MI_MAX, MI_CLOSE,                           // window
    MI_TOOLBARS, MI_CASCADE, MI_TILE_H, MI_TILE_V, MI_SHOW_DESKTOP, MI_TASKMGR, MI_LOCK, MI_BAR_PROPS,   // taskbar
    MI_FILE_OPEN, MI_FILE_WALLPAPER, MI_FILE_DELETE, MI_FILE_PROPS, MI_FILE_RESTORE, MI_FILE_CUT,        // a file
    MI_ICON_OPEN, MI_ICON_SHORTCUT, MI_ICON_DELETE, MI_ICON_RENAME, MI_ICON_PROPS, MI_BIN_EMPTY,         // an icon
    MI_SEP = 0xFF,
};
// Rows top to bottom (MI_SEP = a separator); returns the count.
inline int menuRows(XPCore::MenuKind k, uint8_t* out) {
    static const uint8_t kDesk[] = {MI_ARRANGE, MI_REFRESH, MI_SEP, MI_PASTE, MI_PASTE_LINK, MI_SEP, MI_NEW, MI_SEP,
                                    MI_PROPS};
    static const uint8_t kWin[] = {MI_RESTORE, MI_MOVE, MI_SIZE, MI_MIN, MI_MAX, MI_SEP, MI_CLOSE};
    static const uint8_t kBar[] = {MI_TOOLBARS, MI_SEP, MI_CASCADE, MI_TILE_H, MI_TILE_V, MI_SHOW_DESKTOP, MI_SEP,
                                   MI_TASKMGR, MI_SEP, MI_LOCK, MI_BAR_PROPS};
    static const uint8_t kPhoto[] = {MI_FILE_OPEN, MI_FILE_WALLPAPER, MI_SEP, MI_FILE_DELETE, MI_SEP, MI_FILE_PROPS};
    static const uint8_t kTrash[] = {MI_FILE_RESTORE, MI_SEP, MI_FILE_CUT, MI_SEP, MI_FILE_DELETE, MI_SEP,
                                     MI_FILE_PROPS};
    static const uint8_t kIcon[] = {MI_ICON_OPEN, MI_SEP, MI_ICON_SHORTCUT, MI_ICON_DELETE, MI_ICON_RENAME, MI_SEP,
                                    MI_ICON_PROPS};
    static const uint8_t kBin[] = {MI_ICON_OPEN, MI_BIN_EMPTY, MI_SEP, MI_ICON_PROPS};
    const uint8_t* r = kWin;
    int n = (int)sizeof(kWin);
    switch (k) {
        case XPCore::MENU_DESKTOP:    r = kDesk;  n = (int)sizeof(kDesk);  break;
        case XPCore::MENU_TASKBAR:    r = kBar;   n = (int)sizeof(kBar);   break;
        case XPCore::MENU_FILE_PHOTO: r = kPhoto; n = (int)sizeof(kPhoto); break;
        case XPCore::MENU_FILE_TRASH: r = kTrash; n = (int)sizeof(kTrash); break;
        case XPCore::MENU_ICON_PROG:  r = kIcon;  n = (int)sizeof(kIcon);  break;
        case XPCore::MENU_ICON_TRASH: r = kBin;   n = (int)sizeof(kBin);   break;
        default: break;
    }
    for (int i = 0; i < n; i++) out[i] = r[i];
    return n;
}
// Item [i] (separators not counted) of menu [k]; MI_SEP when out of range.
inline uint8_t menuItem(XPCore::MenuKind k, int i) {
    uint8_t r[12];
    const int n = menuRows(k, r);
    for (int j = 0, c = 0; j < n; j++) {
        if (r[j] == MI_SEP) continue;
        if (c++ == i) return r[j];
    }
    return MI_SEP;
}
inline int menuItems(XPCore::MenuKind k) {
    if (k == XPCore::MENU_ICON_PROG) return 5;
    if (k == XPCore::MENU_ICON_TRASH) return 3;
    return k == XPCore::MENU_TASKBAR ? 8 : XPCore::fileMenu(k) ? 4 : 6;
}
// Lit (usable) items; the others are drawn dim and do nothing (Sắp xếp biểu tượng ▸: its sub-menu is not drawn).
inline bool menuEnabled(uint8_t id, bool minimized) {
    switch (id) {
        case MI_REFRESH: case MI_PROPS: case MI_CLOSE: case MI_SHOW_DESKTOP: case MI_TASKMGR: return true;
        case MI_ARRANGE: case MI_TOOLBARS: return true;   // P-2026-11-29.40: their sub-menus
        case MI_FILE_OPEN: case MI_FILE_DELETE: case MI_FILE_RESTORE: case MI_ICON_OPEN: return true;
        case MI_FILE_WALLPAPER: case MI_FILE_PROPS: case MI_ICON_PROPS: case MI_BAR_PROPS: return true;   // P-.39
        case MI_BIN_EMPTY: return !minimized;   // the Recycle Bin's menu: [minimized] = it is empty
        case MI_RESTORE: return minimized;
        case MI_MIN:     return !minimized;
        default:         return false;
    }
}
// The item under (x, y) of the menu drawn at (mx, my): index without separators; -1 = a separator / the border /
// outside ([inside] says whether (x, y) is on the menu at all).
inline int menuItemAt(XPCore::MenuKind k, int mx, int my, int x, int y, bool& inside) {
    const int w = XPCore::menuW(k), h = XPCore::menuH(k);
    inside = x >= mx && x < mx + w && y >= my && y < my + h;
    if (!inside) return -1;
    uint8_t r[12];
    const int n = menuRows(k, r);
    int top = my + XPCore::kMenuPad;
    for (int j = 0, c = 0; j < n; j++) {
        const int rh = r[j] == MI_SEP ? XPCore::kMenuSepH : XPCore::kMenuItemH;
        if (y >= top && y < top + rh) return r[j] == MI_SEP ? -1 : c;
        top += rh;
        if (r[j] != MI_SEP) c++;
    }
    return -1;
}

// What choosing item [i] of the open context menu does (a click on it / Enter on it).
inline Action menuChoose(const Scene& s, int i) {
    const uint8_t id = menuItem(s.menu, i);
    if (id == MI_SEP || !menuEnabled(id, s.menuMin)) return Action();
    switch (id) {
        case MI_ARRANGE:  return dropHover(XPCore::PROG_NONE, i, Drop::M_DESK_ARRANGE, -1);   // P-.40: ▸ at once
        case MI_TOOLBARS: return dropHover(XPCore::PROG_NONE, i, Drop::M_BAR_TOOLBARS, -1);
        case MI_REFRESH: return act(ACT_MENU_CLOSE);                       // the desktop repaints as the menu goes
        case MI_PROPS:   return act(ACT_OPEN, XPCore::PROG_DISPLAY);        // Thuộc tính = Display Properties (XP)
        case MI_RESTORE: return act(ACT_OPEN, s.menuProg);
        case MI_MIN:     return act(ACT_MINIMIZE, s.menuProg);
        case MI_CLOSE:   return act(ACT_CLOSE, s.menuProg);
        case MI_SHOW_DESKTOP: return act(ACT_SHOW_DESKTOP);
        case MI_TASKMGR:      return act(ACT_OPEN, XPCore::PROG_TASKMGR);
        case MI_FILE_OPEN:    return act(ACT_FILE, XPCore::PROG_EXPLORER, FILE_OPEN);
        case MI_FILE_DELETE:  return act(ACT_FILE, XPCore::PROG_EXPLORER, FILE_DELETE);
        case MI_FILE_RESTORE: return act(ACT_FILE, XPCore::PROG_EXPLORER, FILE_RESTORE);
        case MI_FILE_WALLPAPER: return act(ACT_FILE, XPCore::PROG_EXPLORER, FILE_WALLPAPER);   // P-2026-11-29.39
        case MI_FILE_PROPS:   return act(ACT_FILE, XPCore::PROG_EXPLORER, FILE_PROPS);
        case MI_ICON_PROPS:   // a program icon / the Recycle Bin (Props::K_PROGRAM 3 / K_BIN 4)
            if (XPCore::deskSystem(s.menuProg)) return Action();   // P-.44: dim (no System Properties here)
            return s.menuProg == XPCore::kDeskTrash ? act(ACT_PROPS, XPCore::PROG_NONE, 4) : act(ACT_PROPS, s.menuProg, 3);
        case MI_BAR_PROPS:    return act(ACT_PROPS, XPCore::PROG_NONE, 5);                     // Props::K_TASKBAR
        case MI_ICON_OPEN:    // = a double click on the icon
            return openIcon(s, s.menuProg);
        case MI_BIN_EMPTY:    return act(ACT_EMPTY_TRASH);
        default:         return Action();
    }
}

// P-2026-11-29.40: the open context menu's sub-menu (Sắp xếp biểu tượng ▸ / Thanh công cụ ▸), as drawn.
inline Drop::Built ctxSub(const Scene& s) {
    if (s.dropSub < 0) return Drop::Built();
    const Drop::Built p = Drop::ctxParent(s.menuX, s.menuY, XPCore::menuW(s.menu));
    return Drop::build(s.dropSub, s.dropCtx, &p);
}
// A click while a context menu is up: an item acts; a separator / dim item does nothing; outside, the menu closes.
inline Action menuClick(const Scene& s, int x, int y) {
    const Drop::Built sub = ctxSub(s);
    if (sub.n && Drop::has(sub, x, y)) {   // the sub-menu lies over its parent
        const int i = Drop::itemAt(sub, x, y);
        return i < 0 ? Action() : dropChoose(XPCore::PROG_NONE, sub, i);
    }
    bool inside = false;
    const int i = menuItemAt(s.menu, s.menuX, s.menuY, x, y, inside);
    if (!inside) return act(ACT_MENU_CLOSE);
    return i >= 0 ? menuChoose(s, i) : Action();
}

// ── P-2026-11-29.37: menu-bar drop-downs (XP-Drop) ──
// A click with a drop-down open: its items / its sub-menu's act; ▸ opens the sub-menu; another item of the same
// menu bar opens that menu, its own item closes it; anywhere else it closes (the click goes no further, as XP).
inline Action dropClick(const Scene& s, int x, int y) {
    const int prog = Drop::progOf(s.drop);
    const Drop::Built drop = Drop::build(s.drop, s.dropCtx);
    const Drop::Built sub = s.dropSub >= 0 ? Drop::build(s.dropSub, s.dropCtx, &drop) : Drop::Built();
    if (sub.n && Drop::has(sub, x, y)) {
        const int i = Drop::itemAt(sub, x, y);
        return i < 0 ? Action() : dropChoose(prog, sub, i);
    }
    if (Drop::has(drop, x, y)) {
        const int i = Drop::itemAt(drop, x, y);
        if (i < 0) return Action();
        const int sm = Drop::subOf(drop, i);
        if (sm != Drop::M_NONE) return dropHover(prog, i, sm, -1);
        return dropChoose(prog, drop, i);
    }
    const int bm = s.modal ? Drop::M_NONE : Drop::barMenuAt(prog, x, y);
    if (bm != Drop::M_NONE && Drop::barIndex(s.drop) >= 0)
        return bm == s.drop ? act(ACT_MENU_CLOSE) : dropOpen(prog, bm);
    return act(ACT_MENU_CLOSE);
}
// The About box's OK (166, 186, 56×21) and × (214, 29, 14×14) (P-2026-11-29.38).
inline bool aboutHit(int x, int y) {
    return (x >= 166 && x < 222 && y >= 186 && y < 207) || (x >= 214 && x < 228 && y >= 29 && y < 43);
}

inline Action menuAt(XPCore::MenuKind k, int x, int y, int prog = XPCore::PROG_NONE, bool minimized = false) {
    Action a = act(ACT_MENU_OPEN, prog, k);
    XPCore::menuClamp(k, x, y);
    a.x = (int16_t)x;
    a.y = (int16_t)y;
    a.min = minimized;
    return a;
}

// Stage 4: a click inside the window on screen. Thời tiết's tabs (y 26–41: Hiện tại x 6–71, Dự báo 72–123) switch
// here; Ngày và Giờ and Dò mìn are worked out by their channel (ACT_INSIDE); other windows: still the app's.
// Stage 5: Trình quản lý tác vụ, Thuộc tính màn hình, Máy tính bỏ túi, Explorer are worked out by the device too.
inline bool deviceWindow(int p) {
    return p == XPCore::PROG_MINES || p == XPCore::PROG_CLOCK || p == XPCore::PROG_TASKMGR
        || p == XPCore::PROG_DISPLAY || p == XPCore::PROG_CALC || p == XPCore::PROG_EXPLORER
        || p == XPCore::PROG_ADDREMOVE || p == XPCore::PROG_CONTROL || p == XPCore::PROG_REGION
        || p == XPCore::PROG_AGENTCARDS || p == XPCore::PROG_SOL || p == XPCore::PROG_NOTE
        || p == XPCore::PROG_PHOTO    // P-2026-11-29.36: the Picture Viewer's buttons
        || p == XPCore::PROG_PROPS    // P-2026-11-29.39
        || p == XPCore::PROG_FREECELL    // P-2026-11-29.41
        || p == XPCore::PROG_HELP        // P-2026-11-29.42
        || p == XPCore::PROG_NETSTAT     // P-2026-11-29.44
        || p == XPCore::PROG_SEARCH      // P-2026-11-29.45
        || p == XPCore::PROG_MEDIA;      // P-2026-11-29.46
}
inline Action inside(const Scene& s, int x, int y, bool right, bool dbl = false) {
    if (y < 22 || y >= kBarY) return Action();
    if (s.shown == XPCore::PROG_WEATHER && !right && y >= 26 && y < 42) {
        if (x >= 6 && x < 72) return act(ACT_OPEN, XPCore::PROG_WEATHER);
        if (x >= 72 && x < 124) return act(ACT_OPEN, XPCore::PROG_FORECAST);
        return Action();
    }
    // P-2026-11-29.33: a right click in Explorer = its file menu (the channel picks the file under it).
    if (s.shown == XPCore::PROG_MINES || (deviceWindow(s.shown) && (!right || s.shown == XPCore::PROG_EXPLORER))) {
        Action a = act(ACT_INSIDE, s.shown, right ? 1 : 0);
        a.x = (int16_t)x;
        a.y = (int16_t)y;
        a.dbl = dbl;
        return a;
    }
    return Action();
}

// Start open: what a click on (x, y) does.
inline Action startClick(const Scene& s, int x, int y) {
    using namespace PointerCore;
    const int fi = folderHit(s.start, s.all, s.folder, x, y);
    if (fi >= 0) return act(ACT_OPEN, folderProg(s.folder, fi));
    if (s.all && folderBox(s.start, s.folder).has(x, y)) return Action();   // the folder menu's frame
    const int sub = subHit(s.start, s.all, x, y);
    if (sub >= 0) {
        const int f = folderOfSub(s.start.sub[sub]);
        if (f != F_NONE) return act(ACT_FOLDER, XPCore::PROG_NONE, f);   // XP: a click opens it at once
        const int p = progOfSub(s.start.sub[sub]);
        return p >= 0 ? act(ACT_OPEN, p) : Action();
    }
    if (s.all && s.start.subBox.has(x, y)) return Action();   // the sub-menu's frame
    const int i = startHit(s.start, s.all, x, y, s.folder);
    if (i >= 0) {
        switch (s.start.item[i]) {
            case S_ALL:       return act(ACT_START_ALL);
            case S_PICTURES:  return s.explorer ? act(ACT_OPEN, XPCore::PROG_EXPLORER, kPlacePhotos) : Action();
            case S_COMPUTER:  return s.explorer ? act(ACT_OPEN, XPCore::PROG_EXPLORER, kPlaceComputer) : Action();
            case S_LOGOFF:    return act(ACT_LOGOFF_BOX);     // P-2026-11-29.36: XP's Log Off Windows
            case S_TURNOFF:   return act(ACT_TURNOFF_BOX);
            case S_SETTINGS:  return act(ACT_OPEN, XPCore::PROG_CONTROL);     // P-2026-11-29.34
            case S_HELP:      return act(ACT_OPEN, XPCore::PROG_HELP, 0);     // P-2026-11-29.42: Mục lục
            case S_SEARCH:    return act(ACT_OPEN, XPCore::PROG_SEARCH);      // P-2026-11-29.45
            case S_RUN:       return act(ACT_RUN_BOX);
            default: {
                const int p = progOfItem(s.start.item[i]);
                return p >= 0 ? act(ACT_OPEN, p) : Action();
            }
        }
    }
    if (y >= kBarY && x < kStartRight) return act(ACT_START);   // the start button again: closes
    if (y < kBarY) return Action();                              // inside the menu's panel, between rows
    return act(ACT_START_CLOSE);
}

inline Action openIcon(const Scene& s, int p) {
    int8_t place = -1;
    if (p == XPCore::kDeskTrash) place = kPlaceTrash;
    else if (p == XPCore::kDeskDocs) place = kPlaceDocs;
    else if (p == XPCore::kDeskComputer) place = kPlaceComputer;
    else if (p == XPCore::kDeskNet) place = kPlaceNet;
    if (place < 0) return act(ACT_OPEN, p);
    return s.explorer ? act(ACT_OPEN, XPCore::PROG_EXPLORER, place) : Action();
}

// P-2026-11-29.45: the Run box takes the clicks above the taskbar (and on its list, which may reach over it).
inline bool runTakes(const Scene& s, int x, int y) {
    return s.run && s.menu == XPCore::MENU_NONE && (y < kBarY || (y < s.runListB && x >= 44 && x < 224));
}
// Its buttons (the hand, as the About box's OK): OK / Hủy / ▾ / ×, or the error box's OK / ×.
inline bool runButton(const Scene& s, int x, int y) {
    auto in = [x, y](int rx, int ry, int rw, int rh) { return x >= rx && x < rx + rw && y >= ry && y < ry + rh; };
    if (s.runErr) return in(94, 140, 52, 21) || in(214, 73, 14, 14);
    return in(56, 150, 52, 21) || in(112, 150, 52, 21) || in(208, 122, 15, 16) || in(214, 53, 14, 14);
}

// A left click at (x, y) on [s]; [dbl] = it is the second of a double click.
inline Action leftClick(const Scene& s, int x, int y, bool dbl) {
    using namespace PointerCore;
    if (s.menu == XPCore::MENU_TURNOFF) {           // XP's box is modal: only its buttons
        switch (turnOffHit(x, y)) {
            case TO_STANDBY: return act(ACT_STANDBY);
            case TO_OFF:     return act(ACT_POWER_OFF);
            case TO_RESTART: return act(ACT_RESTART);
            case TO_CANCEL:  return act(ACT_TURNOFF_CLOSE);
            default:         return Action();
        }
    }
    if (s.menu == XPCore::MENU_LOGOFF) {            // modal as XP's box
        switch (logOffHit(x, y)) {
            case LO_SWITCH: case LO_LOGOFF: return act(ACT_LOGOFF);   // one user: Chuyển = Đăng xuất
            case LO_CANCEL: return act(ACT_MENU_CLOSE);
            default:        return Action();
        }
    }
    if (s.mediaFull && s.menu == XPCore::MENU_NONE) {   // P-2026-11-29.46: Toàn màn hình — its bar, double click
        Action a = act(ACT_INSIDE, XPCore::PROG_MEDIA, 0);
        a.x = (int16_t)x;
        a.y = (int16_t)y;
        a.dbl = dbl;
        return a;
    }
    if (s.slideshow && s.menu == XPCore::MENU_NONE) {   // the slide show: its bar, else a click = the next photo
        const int8_t b = PhotoView::showButton(x, y);
        return act(ACT_SLIDE, XPCore::PROG_PHOTO, b == PhotoView::S_NONE ? PhotoView::S_NEXT : b);
    }
    if (s.logon && s.menu == XPCore::MENU_NONE) {   // the welcome screen: the user tile, Tắt máy tính
        if (logOnTile(x, y)) return act(ACT_LOGON);
        if (logOnTurnOff(x, y)) return act(ACT_TURNOFF_BOX);
        return Action();
    }
    if (s.menu == XPCore::MENU_START) return startClick(s, x, y);
    if (s.menu == XPCore::MENU_DROP) return dropClick(s, x, y);
    if (s.about && s.menu == XPCore::MENU_NONE && y < kBarY)   // modal over its window: only OK / × (XP)
        return aboutHit(x, y) ? act(ACT_ABOUT_CLOSE) : Action();
    if (runTakes(s, x, y)) {                        // P-2026-11-29.45: the Run box (the screen under it waits)
        Action a = act(ACT_RUN);
        a.x = (int16_t)x;
        a.y = (int16_t)y;
        return a;
    }
    if (XPCore::contextMenu(s.menu)) return menuClick(s, x, y);
    if (s.menu != XPCore::MENU_NONE) return Action();            // the Alt+Tab box: keys only
    if (y >= kBarY) {
        if (x < kStartRight) return act(ACT_START);
        if (XPCore::quickLaunch() && x >= 72 && x < 94) return act(ACT_SHOW_DESKTOP);   // P-.40 Khởi chạy nhanh
        for (int i = 0; i < XPCore::slotsFor(s.bar.trayWeather); i++)
            if (s.bar.prog[i] >= 0 && hotRect((int8_t)i).has(x, y)) return act(ACT_TASKBAR, s.bar.prog[i]);
        if (s.bar.trayWeather && x >= XPCore::trayX(true) && x < XPCore::trayX(true) + 20)
            return act(ACT_OPEN, XPCore::PROG_WEATHER);
        if (x >= trayClockX(s.bar.trayWeather)) return act(ACT_OPEN, XPCore::PROG_CLOCK);
        return Action();
    }
    if (s.caption) {
        if (captionRect(kHotMin).has(x, y)) return act(ACT_MINIMIZE, s.shown);
        if (captionRect(kHotClose).has(x, y)) return act(ACT_CLOSE, s.shown);
        const int dm = s.modal ? Drop::M_NONE : Drop::barMenuAt(s.shown, x, y);   // P-2026-11-29.37: the menu bar
        if (dm != Drop::M_NONE) return dropOpen(s.shown, dm);
        return inside(s, x, y, false, dbl);
    }
    if (s.desktop) {
        const int i = iconAt(s, x, y);
        if (i < 0) return act(ACT_SELECT);            // an empty spot drops the selection (XP)
        const int p = s.icons[i].prog;
        if (!dbl) return act(ACT_SELECT, p);
        return openIcon(s, p);
    }
    return Action();
}

// A right click at (x, y) (XP): a taskbar button → its window's menu rising from the button; a title bar → the
// window's menu at the point; an empty spot of the desktop → the desktop menu there; an icon → selected (its own
// menu is not drawn). With a menu up: inside = as a left click, outside = it closes. Start / the box: nothing.
inline Action rightClick(const Scene& s, int x, int y, uint32_t minMask) {
    using namespace PointerCore;
    if (s.menu == XPCore::MENU_DROP) return dropClick(s, x, y);   // XP: a right click picks in a menu too
    if (s.about && s.menu == XPCore::MENU_NONE && y < kBarY) return Action();
    if (runTakes(s, x, y)) return Action();
    if (XPCore::contextMenu(s.menu)) return menuClick(s, x, y);
    if (s.menu != XPCore::MENU_NONE) return Action();
    if (y >= kBarY) {
        for (int i = 0; i < XPCore::slotsFor(s.bar.trayWeather); i++) {
            const int p = s.bar.prog[i];
            if (p >= 0 && hotRect((int8_t)i).has(x, y))
                return menuAt(XPCore::MENU_WINDOW, XPCore::buttonX(i), 213 - XPCore::menuH(XPCore::MENU_WINDOW), p,
                              (minMask >> p & 1) != 0);
        }
        // XP: the taskbar's empty part (between start and the tray) → the taskbar menu, its bottom-left at the click,
        // opening upwards (kept inside: bottom ≤ 213, right ≤ 239; P-2026-11-29.33).
        if (x >= kStartRight && x < XPCore::trayX(s.bar.trayWeather)
            && !(XPCore::quickLaunch() && x >= 72 && x < 94))
            return menuAt(XPCore::MENU_TASKBAR, x, y - XPCore::menuH(XPCore::MENU_TASKBAR));
        return Action();
    }
    if (s.caption && y < 22) return menuAt(XPCore::MENU_WINDOW, x, y, s.shown, false);
    if (s.caption) return inside(s, x, y, true);                 // Dò mìn: a flag
    if (s.desktop) {
        const int i = iconAt(s, x, y);
        if (i >= 0) {   // P-2026-11-29.34 (XP): the icon is selected and its menu opens at the point
            const int p = s.icons[i].prog;
            Action a = p == XPCore::kDeskTrash ? menuAt(XPCore::MENU_ICON_TRASH, x, y, p, s.trashEmpty)
                                               : menuAt(XPCore::MENU_ICON_PROG, x, y, p, XPCore::deskSystem(p));
            return a;
        }
        return menuAt(XPCore::MENU_DESKTOP, x, y);
    }
    return Action();
}

// ── Keys (stage 3) ──
// Key datagram (7 bytes, UDP :4210): 'G' 'K' 1 seqHi seqLo mods key — sent 3 times with one seq.
constexpr uint8_t kKeyVersion = 1;
constexpr size_t kKeyLen = 7;
enum Mod : uint8_t { MOD_CTRL = 1, MOD_ALT = 2, MOD_SHIFT = 4 };
enum Key : uint8_t {
    KEY_NONE = 0, KEY_TAB, KEY_ENTER, KEY_ESC, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_F4, KEY_DELETE,
    KEY_BACKSPACE, KEY_WIN, KEY_COUNT
};
struct KeyPress { uint16_t seq = 0; uint8_t mods = 0; uint8_t key = KEY_NONE; };
inline bool parseKey(const uint8_t* p, size_t n, KeyPress& out) {
    if (!p || n != kKeyLen || p[0] != 'G' || p[1] != 'K' || p[2] != kKeyVersion) return false;
    if (p[5] > (MOD_CTRL | MOD_ALT | MOD_SHIFT) || p[6] == KEY_NONE || p[6] >= KEY_COUNT) return false;
    out.seq = (uint16_t)(p[3] << 8 | p[4]);
    out.mods = p[5];
    out.key = p[6];
    return true;
}
// ── Text (app R-DK-34, design 2026-11-29.16: the phone's keyboard) ──
// Text datagram (UDP :4210): 'G' 'T' 1 seqHi seqLo len bytes[len] — len 1…32 UTF-8 bytes, never a letter cut in two,
// sent 3 times with one seq. The app numbers keys and texts from one counter, so their order is kept: a text rides
// the key queue as a KeyPress with key KEY_TEXT and mods = its length (its bytes wait in Cursor's text queue).
// Nothing types into the device yet (the Run / Search box is not drawn): input.stage stays 5 until it is.
constexpr uint8_t kTextVersion = 1;
constexpr size_t kTextHead = 6, kTextMax = 32;
constexpr uint8_t KEY_TEXT = 0xFE;
// Whole UTF-8 letters only (no cut sequence, no overlong lead, no stray continuation byte).
inline bool utf8Whole(const uint8_t* s, size_t n) {
    for (size_t i = 0; i < n;) {
        const uint8_t c = s[i];
        size_t k = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 0;
        if (!k || (k == 2 && c < 0xC2) || i + k > n) return false;
        for (size_t j = 1; j < k; j++) if ((s[i + j] & 0xC0) != 0x80) return false;
        i += k;
    }
    return true;
}
inline bool parseText(const uint8_t* p, size_t n, uint16_t& seq, const uint8_t*& bytes, uint8_t& len) {
    if (!p || n < kTextHead + 1 || p[0] != 'G' || p[1] != 'T' || p[2] != kTextVersion) return false;
    if (p[5] == 0 || p[5] > kTextMax || n != kTextHead + p[5]) return false;
    if (!utf8Whole(p + kTextHead, p[5])) return false;
    seq = (uint16_t)(p[3] << 8 | p[4]);
    bytes = p + kTextHead;
    len = p[5];
    return true;
}

inline void encodeKey(const KeyPress& k, uint8_t out[kKeyLen]) {
    out[0] = 'G'; out[1] = 'K'; out[2] = kKeyVersion;
    out[3] = (uint8_t)(k.seq >> 8); out[4] = (uint8_t)k.seq; out[5] = k.mods; out[6] = k.key;
}

// The next item from [i] by [d] (±1) among the usable ones (XP skips dim items), wrapping; −1 = none usable.
inline int nextUsable(const Scene& s, int i, int d) {
    const int n = menuItems(s.menu);
    for (int k = 1; k <= n; k++) {
        const int start = i < 0 ? (d > 0 ? -1 : n) : i;
        const int j = ((start + d * k) % n + n) % n;
        if (menuEnabled(menuItem(s.menu, j), s.menuMin)) return j;
    }
    return -1;
}

// Keys with a drop-down open (XP): ↑ ↓ walk (dim items too), → opens ▸ / the next bar menu, ← closes the sub-menu /
// the bar menu before, Enter chooses, Esc closes one level.
inline Action dropKey(const Scene& s, uint8_t k) {   // if-chain: a switch's jump table would sit in RAM
    const int prog = Drop::progOf(s.drop);
    const Drop::Built drop = Drop::build(s.drop, s.dropCtx);
    const Drop::Built sub = s.dropSub >= 0 ? Drop::build(s.dropSub, s.dropCtx, &drop) : Drop::Built();
    const bool inSub = sub.n > 0 && s.fitem >= 0;
    if (k == KEY_ESC) return sub.n ? dropHover(prog, s.hover, Drop::M_NONE, -1) : act(ACT_MENU_CLOSE);
    if (k == KEY_DOWN || k == KEY_TAB || k == KEY_UP) {
        const int d = k == KEY_UP ? -1 : 1;
        if (inSub) return dropHover(prog, s.hover, s.dropSub, Drop::step(sub, s.fitem, d));
        return dropHover(prog, Drop::step(drop, s.hover, d), Drop::M_NONE, -1);
    }
    if (k == KEY_RIGHT) {
        const int sm = s.hover >= 0 && !sub.n ? Drop::subOf(drop, s.hover) : Drop::M_NONE;
        if (sm != Drop::M_NONE) return dropHover(prog, s.hover, sm, 0);
        const int next = Drop::nextBarMenu(s.drop, 1);
        return next == Drop::M_NONE ? Action() : dropOpen(prog, next, 0);
    }
    if (k == KEY_LEFT) {
        if (sub.n) return dropHover(prog, s.hover, Drop::M_NONE, -1);
        const int prev = Drop::nextBarMenu(s.drop, -1);
        return prev == Drop::M_NONE ? Action() : dropOpen(prog, prev, 0);
    }
    if (k == KEY_ENTER) {
        if (inSub) return dropChoose(prog, sub, s.fitem);
        if (s.hover < 0) return Action();
        const int sm = Drop::subOf(drop, s.hover);
        if (sm != Drop::M_NONE) return dropHover(prog, s.hover, sm, 0);
        return dropChoose(prog, drop, s.hover);
    }
    return Action();
}

// What key [k] with [mods] does on [s] ([shownProg] = the window on screen, [altTabUp] = the box is up).
inline Action keyAction(const Scene& s, uint8_t k, uint8_t mods, bool altTabUp) {
    using namespace PointerCore;
    // Shift+Tab = Tab backwards (XP, app design 2026-11-29.15): the Alt+Tab box up → one tile back (Alt+Shift+Tab — the
    // app's key is one press with Alt still "held"); elsewhere the item before (box of Tắt máy tính: the button left).
    if (k == KEY_TAB && (mods & MOD_SHIFT) && !(mods & MOD_ALT)) {
        if (altTabUp) return act(ACT_ALTTAB, XPCore::PROG_NONE, -1);
        k = s.menu == XPCore::MENU_TURNOFF ? KEY_LEFT : KEY_UP;
        mods = 0;
    }
    if (s.logon && s.menu == XPCore::MENU_NONE) return k == KEY_ENTER ? act(ACT_LOGON) : Action();
    if (s.mediaFull && s.menu == XPCore::MENU_NONE && k != KEY_WIN) {   // P-2026-11-29.46: Esc / ← → / Alt+Enter
        Action a = act(ACT_INSIDE_KEY, XPCore::PROG_MEDIA, k);
        a.x = mods;
        return a;
    }
    if (s.slideshow && s.menu == XPCore::MENU_NONE) {   // XP: Esc ends the show, arrows move, Delete deletes
        switch (k) {
            case KEY_ESC:    return act(ACT_SLIDE, XPCore::PROG_PHOTO, PhotoView::S_CLOSE);
            case KEY_LEFT: case KEY_UP:    return act(ACT_SLIDE, XPCore::PROG_PHOTO, PhotoView::S_PREV);
            case KEY_RIGHT: case KEY_DOWN: case KEY_ENTER: return act(ACT_SLIDE, XPCore::PROG_PHOTO, PhotoView::S_NEXT);
            case KEY_DELETE: return act(ACT_SLIDE, XPCore::PROG_PHOTO, PhotoView::S_DEL);
            default:         return Action();
        }
    }
    if (s.menu == XPCore::MENU_LOGOFF)              // XP: Enter = Đăng xuất (its default), Esc = Hủy
        return k == KEY_ENTER ? act(ACT_LOGOFF) : k == KEY_ESC ? act(ACT_MENU_CLOSE) : Action();
    if (k == KEY_TAB && (mods & MOD_ALT)) return act(ACT_ALTTAB, XPCore::PROG_NONE, (mods & MOD_SHIFT) ? -1 : 1);
    if (altTabUp) return k == KEY_ESC ? act(ACT_ALTTAB_CANCEL) : Action();
    if (k == KEY_DELETE && (mods & MOD_CTRL) && (mods & MOD_ALT)) return act(ACT_OPEN, XPCore::PROG_TASKMGR);
    if (k == KEY_WIN) return act(ACT_START);
    if (s.menu == XPCore::MENU_DROP && !(k == KEY_F4 && (mods & MOD_ALT))) return dropKey(s, k);
    if (s.about && s.menu == XPCore::MENU_NONE)   // XP: Enter (OK is the default), Esc, Alt+F4 close the box
        return k == KEY_ENTER || k == KEY_ESC || (k == KEY_F4 && (mods & MOD_ALT)) ? act(ACT_ABOUT_CLOSE) : Action();
    if (s.run && s.menu == XPCore::MENU_NONE) {   // P-2026-11-29.45: the Run box has the keys (main.cpp: RunCore::key)
        Action a = act(ACT_RUN_KEY, XPCore::PROG_NONE, k);
        a.x = mods;
        return a;
    }
    if (k == KEY_F4 && (mods & MOD_ALT)) {
        if (s.menu == XPCore::MENU_TURNOFF) return act(ACT_TURNOFF_CLOSE);
        if (s.shown >= 0 && !s.desktop) return act(ACT_CLOSE, s.shown);
        return s.desktop ? act(ACT_TURNOFF_BOX) : Action();          // XP: Alt+F4 on the desktop = Shut Down
    }
    // Stage 5: keys inside the XP program on screen (Esc / Enter / arrows / Delete / Backspace — the window decides).
    if (s.menu == XPCore::MENU_NONE && s.caption && !s.desktop && deviceWindow(s.shown) && s.shown != XPCore::PROG_MINES
        && s.shown != XPCore::PROG_CLOCK) {
        Action a = act(ACT_INSIDE_KEY, s.shown, k);
        a.x = mods;
        return a;
    }
    if (k == KEY_ESC && !(s.menu == XPCore::MENU_START && s.all)) {   // Start › All Programs: one level (below)
        if (s.menu == XPCore::MENU_TURNOFF) return act(ACT_TURNOFF_CLOSE);
        return s.menu != XPCore::MENU_NONE ? act(ACT_MENU_CLOSE) : Action();
    }
    if (XPCore::contextMenu(s.menu) && s.dropSub >= 0) {   // P-2026-11-29.40: in the sub-menu
        const Drop::Built sub = ctxSub(s);
        if (k == KEY_LEFT) return dropHover(XPCore::PROG_NONE, s.hover, Drop::M_NONE, -1);
        if (k == KEY_DOWN || k == KEY_TAB || k == KEY_UP)
            return dropHover(XPCore::PROG_NONE, s.hover, s.dropSub, Drop::step(sub, s.fitem, k == KEY_UP ? -1 : 1));
        if (k == KEY_ENTER && s.fitem >= 0) return dropChoose(XPCore::PROG_NONE, sub, s.fitem);
        return Action();
    }
    if (XPCore::contextMenu(s.menu) && k == KEY_RIGHT && s.hover == 0
        && (s.menu == XPCore::MENU_DESKTOP || s.menu == XPCore::MENU_TASKBAR))
        return dropHover(XPCore::PROG_NONE, 0, s.menu == XPCore::MENU_DESKTOP ? Drop::M_DESK_ARRANGE
                                                                            : Drop::M_BAR_TOOLBARS, 0);   // → opens ▸, its first item lit
    if (XPCore::contextMenu(s.menu)) {
        switch (k) {
            case KEY_DOWN: case KEY_TAB: { const int j = nextUsable(s, s.hover, 1); return j < 0 ? Action() : act(ACT_HOVER, XPCore::PROG_NONE, j); }
            case KEY_UP: { const int j = nextUsable(s, s.hover, -1); return j < 0 ? Action() : act(ACT_HOVER, XPCore::PROG_NONE, j); }
            case KEY_ENTER: return s.hover >= 0 ? menuChoose(s, s.hover) : Action();
            default: return Action();
        }
    }
    if (s.menu == XPCore::MENU_START) {
        // P-2026-11-29 (XP): keys walk into All Programs and its folders; ← / Esc close one level.
        auto nav = [](bool all, int sub, int folder, int fitem, int hover) {
            Action a = act(ACT_START_NAV, hover, sub);
            a.min = all; a.x = (int16_t)folder; a.y = (int16_t)fitem;
            return a;
        };
        const int allRow = startIndexOf(s.start, S_ALL);
        if (s.all && s.folder >= 0) {                                   // inside a folder (one item)
            const int sub = folderRowOf(s.start, s.folder);
            switch (k) {
                case KEY_DOWN: case KEY_TAB:
                    return nav(true, sub, s.folder, s.fitem < 0 ? 0 : (s.fitem + 1) % folderItems(s.folder), allRow);
                case KEY_UP:
                    return nav(true, sub, s.folder, s.fitem <= 0 ? folderItems(s.folder) - 1 : s.fitem - 1, allRow);
                case KEY_ENTER: case KEY_RIGHT: return act(ACT_OPEN, folderProg(s.folder, s.fitem < 0 ? 0 : s.fitem));
                case KEY_LEFT: case KEY_ESC: return nav(true, sub, F_NONE, -1, allRow);
                default: return Action();
            }
        }
        if (s.all) {                                                    // All Programs
            const int m = s.start.subN;
            if (m <= 0) return Action();
            const int f = s.sub >= 0 && s.sub < m ? folderOfSub(s.start.sub[s.sub]) : F_NONE;
            switch (k) {
                case KEY_DOWN: case KEY_TAB: return nav(true, s.sub < 0 ? 0 : (s.sub + 1) % m, F_NONE, -1, allRow);
                case KEY_UP: return nav(true, s.sub <= 0 ? m - 1 : s.sub - 1, F_NONE, -1, allRow);
                case KEY_RIGHT:
                    return f != F_NONE ? nav(true, s.sub, f, 0, allRow) : Action();
                case KEY_ENTER: {
                    if (s.sub < 0 || s.sub >= m) return Action();
                    if (f != F_NONE) return nav(true, s.sub, f, 0, allRow);
                    const int p = progOfSub(s.start.sub[s.sub]);
                    return p >= 0 ? act(ACT_OPEN, p) : Action();
                }
                case KEY_LEFT: case KEY_ESC: return nav(false, -1, F_NONE, -1, allRow);
                default: return Action();
            }
        }
        if ((k == KEY_RIGHT || k == KEY_ENTER) && s.hover >= 0 && s.hover == allRow)
            return nav(true, 0, F_NONE, -1, allRow);                    // XP: opens with its first row lit
        const int n = s.start.n;
        switch (k) {
            case KEY_DOWN: case KEY_TAB: return act(ACT_HOVER, XPCore::PROG_NONE, s.hover < 0 ? 0 : (s.hover + 1) % n);
            case KEY_UP: return act(ACT_HOVER, XPCore::PROG_NONE, s.hover <= 0 ? n - 1 : s.hover - 1);
            case KEY_ENTER: {
                if (s.hover < 0 || s.hover >= n) return Action();
                const Rect r = s.start.row[s.hover];
                Scene t = s;
                t.all = false;                                    // the row itself, not the sub-menu over it
                return startClick(t, r.x + r.w / 2, r.y + r.h / 2);
            }
            default: return Action();
        }
    }
    if (s.menu == XPCore::MENU_TURNOFF) {
        switch (k) {
            case KEY_LEFT: return act(ACT_HOVER, XPCore::PROG_NONE, s.hover <= 0 ? 2 : s.hover - 1);
            case KEY_RIGHT: case KEY_TAB: return act(ACT_HOVER, XPCore::PROG_NONE, s.hover < 0 ? 1 : (s.hover + 1) % 3);
            case KEY_ENTER: {
                const Rect r = turnOffButton(s.hover < 0 ? TO_OFF : s.hover);   // XP's default: Tắt
                Scene t = s;
                return leftClick(t, r.x + r.w / 2, r.y + r.h / 2, false);
            }
            default: return Action();
        }
    }
    if (s.desktop && s.nIcons > 0) {
        int i = -1;
        for (int j = 0; j < s.nIcons; j++) if (s.icons[j].prog == s.sel && s.sel != XPCore::PROG_NONE) i = j;
        switch (k) {
            case KEY_DOWN: case KEY_RIGHT: case KEY_TAB:
                return act(ACT_SELECT, s.icons[i < 0 ? 0 : (i + 1 < s.nIcons ? i + 1 : i)].prog);
            case KEY_UP: case KEY_LEFT:
                return act(ACT_SELECT, s.icons[i <= 0 ? 0 : i - 1].prog);
            case KEY_ENTER:
                if (i < 0) return Action();
                return openIcon(s, s.icons[i].prog);
            default: return Action();
        }
    }
    return Action();
}

// The cursor over (x, y): XP's hand on what a click acts on (taskbar buttons, start, the tray, _ / ×, Start rows,
// Tắt máy tính's buttons); the arrow elsewhere (XP keeps the arrow over desktop icons).
inline CursorCore::Shape shapeAt(const Scene& s, int x, int y) {
    using namespace PointerCore;
    if (s.menu == XPCore::MENU_TURNOFF) return turnOffHit(x, y) >= 0 ? CursorCore::SHAPE_HAND : CursorCore::SHAPE_ARROW;
    if (s.menu == XPCore::MENU_LOGOFF) return logOffHit(x, y) >= 0 ? CursorCore::SHAPE_HAND : CursorCore::SHAPE_ARROW;
    if (s.logon && s.menu == XPCore::MENU_NONE)
        return logOnTile(x, y) || logOnTurnOff(x, y) ? CursorCore::SHAPE_HAND : CursorCore::SHAPE_ARROW;
    if (s.menu == XPCore::MENU_START) {
        const bool row = subHit(s.start, s.all, x, y) >= 0 || startHit(s.start, s.all, x, y, s.folder) >= 0
                         || folderHit(s.start, s.all, s.folder, x, y) >= 0;
        return row || (y >= kBarY && x < kStartRight) ? CursorCore::SHAPE_HAND : CursorCore::SHAPE_ARROW;
    }
    if (s.about && s.menu == XPCore::MENU_NONE && y < kBarY)
        return aboutHit(x, y) ? CursorCore::SHAPE_HAND : CursorCore::SHAPE_ARROW;
    if (runTakes(s, x, y)) return runButton(s, x, y) ? CursorCore::SHAPE_HAND : CursorCore::SHAPE_ARROW;
    if (s.menu == XPCore::MENU_DROP) {
        const Drop::Built drop = Drop::build(s.drop, s.dropCtx);
        const Drop::Built sub = s.dropSub >= 0 ? Drop::build(s.dropSub, s.dropCtx, &drop) : Drop::Built();
        const Drop::Built& b = sub.n && Drop::has(sub, x, y) ? sub : drop;
        const int i = Drop::itemAt(b, x, y);
        const bool bar = Drop::barMenuAt(Drop::progOf(s.drop), x, y) != Drop::M_NONE;
        return (i >= 0 && (Drop::usable(b, i) || Drop::subOf(b, i) != Drop::M_NONE)) || bar ? CursorCore::SHAPE_HAND
                                                                                              : CursorCore::SHAPE_ARROW;
    }
    if (XPCore::contextMenu(s.menu)) {
        const Drop::Built sub = ctxSub(s);
        if (sub.n && Drop::has(sub, x, y)) {
            const int i = Drop::itemAt(sub, x, y);
            return i >= 0 && Drop::usable(sub, i) ? CursorCore::SHAPE_HAND : CursorCore::SHAPE_ARROW;
        }
        bool inside = false;
        const int i = menuItemAt(s.menu, s.menuX, s.menuY, x, y, inside);
        return i >= 0 && menuEnabled(menuItem(s.menu, i), s.menuMin) ? CursorCore::SHAPE_HAND : CursorCore::SHAPE_ARROW;
    }
    if (s.menu != XPCore::MENU_NONE) return CursorCore::SHAPE_ARROW;
    const Action a = leftClick(s, x, y, false);
    switch (a.kind) {
        case ACT_START: case ACT_TASKBAR: case ACT_MINIMIZE: case ACT_CLOSE: case ACT_OPEN:
            return CursorCore::SHAPE_HAND;
        default:
            return CursorCore::SHAPE_ARROW;
    }
}

}  // namespace InputCore
