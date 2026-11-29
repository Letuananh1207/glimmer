#pragma once
// XP (Luna) chrome — pure logic, host-testable. P-2026-11-26.8/.9,
// screen_specs §17, token themeXP. Drawing lives in channels/xp.cpp and
// channels/taskbar.cpp; this header only decides geometry and state.
//
// Replaces the vertical dock (P-2026-11-25.3, dock_core.h): the dock's tabs
// became the taskbar's skill buttons, the y 230 strip became the 2-px slide
// progress at the bottom of the active button, and "an agent waits" became
// the badge on the Claude button (or the button lit orange on a card that
// needs the user).
#include <string.h>
#include <stdint.h>
#include "skill_core.h"
#include "attention_core.h"
#ifdef ARDUINO
#include <pgmspace.h>
#define XP_PROGMEM PROGMEM
#define XP_MEMCPY memcpy_P
#else
#define XP_PROGMEM
#define XP_MEMCPY memcpy
#endif

namespace XPCore {

// ── Taskbar buttons ──
enum Btn : int8_t {
    BTN_NO_BAR  = -2,   // no window, no taskbar: Night (and system screens)
    BTN_NONE    = -1,   // taskbar shown, no button pressed (Info, no channels)
    BTN_CLAUDE  = 0,
    BTN_PHOTO   = 1,
    BTN_WEATHER = 2,
    BTN_CLOCK   = 3,
};
constexpr int kBtnCount = 4;

// Title-bar / taskbar icons.
enum Icon : uint8_t { ICON_NONE, ICON_CLAWD, ICON_PHOTO, ICON_WEATHER, ICON_CLOCK, ICON_INFO, ICON_MINES,
                     // XP colour icons 16 px (P-2026-11-28.28–.32, src/ui/xp_icons.h / start_icons.h): drawn at
                     // real pixels in their own colours on the title bar (4, 3) and the taskbar (button + 6, 220).
                     ICON_TASKMGR, ICON_DISPLAY, ICON_CALC, ICON_COMPUTER, ICON_PICTURES, ICON_TRASH, ICON_TRASH_FULL,
                     // P-2026-11-29.34: Thêm / gỡ (Start's CD box), Cài đặt (Start's Settings), Vùng (globe).
                     ICON_ADDREMOVE, ICON_CONTROL, ICON_GLOBE,
                     ICON_SOL, ICON_NOTE,     // P-2026-11-29.35: Xếp bài (2 cards), Ghi chú (notebook)
                     ICON_FREECELL,           // P-2026-11-29.41: FreeCell (3 cards, the heart red)
                     ICON_HELP,               // P-2026-11-29.42: Trợ giúp và hỗ trợ (the blue ?)
                     ICON_DOCS, ICON_NET,     // P-2026-11-29.44: Tài liệu của tôi, Kết nối mạng / Trạng thái kết nối
                     ICON_SEARCH,             // P-2026-11-29.45: Kết quả tìm kiếm (the magnifier)
                     ICON_WMP, ICON_VIDEO };  // P-2026-11-29.46: Windows Media Player, Video của tôi
inline bool colorIcon(Icon i) { return i >= ICON_TASKMGR; }
// The Explorer window's icon follows the place it shows (Máy tính / Ảnh của tôi / Thùng rác); its channel sets it.
inline Icon& explorerIcon() { static Icon i = ICON_COMPUTER; return i; }
// P-2026-11-29.39: the Thuộc tính window shows one object — its icon and title follow it (its channel sets them).
inline Icon& propsIcon() { static Icon i = ICON_PICTURES; return i; }
inline char* propsTitle() { static char t[40] = "Thuộc tính"; return t; }
inline char* freecellTitle() { static char t[20] = "FreeCell"; return t; }   // P-2026-11-29.41: "FreeCell #<ván>" 
// P-2026-11-29.39 (XP-Prop-Taskbar): Hiện đồng hồ — the tray clock shows (setting showClock; main.cpp keeps it).
inline bool& trayClock() { static bool on = true; return on; }
// P-2026-11-29.40 (XP-CtxMore): Khởi chạy nhanh on the taskbar (setting quickLaunch), the desktop's icons shown
// (deskIcons) and their order (deskSort: 0 by type = the packs, 1 by name). main.cpp keeps them.
inline bool& quickLaunch() { static bool on = false; return on; }
inline bool& deskShow() { static bool on = true; return on; }
inline bool& deskByName() { static bool on = false; return on; }

// Which button a channel presses (by kChannels[] name). Attention cards are
// Claude windows (their button lights orange instead when the card needs you).
inline Btn buttonFor(const char* name) {
    if (!name || !strcmp(name, "Night") || !strcmp(name, "LogOn") || !strcmp(name, "Slideshow")
        || !strcmp(name, "MediaFull"))   // P-2026-11-29.46: Media Player's full screen
        return BTN_NO_BAR;   // LogOn: XP's welcome; Slideshow: the Picture Viewer's slide show (P-.36)
    if (!strcmp(name, "Weather") || !strcmp(name, "Forecast")) return BTN_WEATHER;
    if (!strcmp(name, "Clock")) return BTN_CLOCK;
    if (!strcmp(name, "Photo")) return BTN_PHOTO;
    // Info and the desktop (Home, P-2026-11-26.12) press no button.
    if (!strcmp(name, "Info") || !strcmp(name, "Home")) return BTN_NONE;
    // P-2026-11-28.28–.32: system / Giải trí windows — their own taskbar button (no legacy Btn).
    if (!strcmp(name, "TaskMgr") || !strcmp(name, "Display") || !strcmp(name, "Calc") || !strcmp(name, "Explorer")
        || !strcmp(name, "AddRemove") || !strcmp(name, "Control") || !strcmp(name, "Region")
        || !strcmp(name, "Sol") || !strcmp(name, "Note") || !strcmp(name, "Props") || !strcmp(name, "FreeCell")
        || !strcmp(name, "Help") || !strcmp(name, "NetStatus") || !strcmp(name, "Search") || !strcmp(name, "Media"))
        return BTN_NONE;
    return BTN_CLAUDE;   // Attention, Agents, Claude, Codex, AI, Trend, Setup
}

// Title-bar icon of a channel's window (sources XP-*.dc.html): Clawd on every
// agent window, the skill icon on Photo / Weather / Forecast / Clock, "i" on Info.
inline Icon progIcon(int p);
inline Icon iconFor(const char* name) {
    if (name && !strcmp(name, "Mines")) return ICON_MINES;   // P-2026-11-27.25
    if (name && !strcmp(name, "AddRemove")) return ICON_ADDREMOVE;   // P-2026-11-29.34
    if (name && !strcmp(name, "Control")) return ICON_CONTROL;
    if (name && !strcmp(name, "Region")) return ICON_GLOBE;
    if (name && !strcmp(name, "AgentCards")) return ICON_CLAWD;
    if (name && !strcmp(name, "Sol")) return ICON_SOL;    // P-2026-11-29.35
    if (name && !strcmp(name, "Note")) return ICON_NOTE;
    if (name && !strcmp(name, "Props")) return propsIcon();   // P-2026-11-29.39
    if (name && !strcmp(name, "FreeCell")) return ICON_FREECELL;   // P-2026-11-29.41
    if (name && !strcmp(name, "Help")) return ICON_HELP;           // P-2026-11-29.42
    if (name && !strcmp(name, "NetStatus")) return ICON_NET;       // P-2026-11-29.44
    if (name && !strcmp(name, "Search")) return ICON_SEARCH;       // P-2026-11-29.45
    if (name && !strcmp(name, "Media")) return ICON_WMP;           // P-2026-11-29.46
    if (name && (!strcmp(name, "TaskMgr") || !strcmp(name, "Display") || !strcmp(name, "Calc")
                 || !strcmp(name, "Explorer"))) {
        if (!strcmp(name, "TaskMgr")) return ICON_TASKMGR;
        if (!strcmp(name, "Display")) return ICON_DISPLAY;
        if (!strcmp(name, "Calc")) return ICON_CALC;
        return explorerIcon();
    }
    switch (buttonFor(name)) {
        case BTN_NO_BAR:  return ICON_NONE;
        case BTN_NONE:    return ICON_INFO;
        case BTN_PHOTO:   return ICON_PHOTO;
        case BTN_WEATHER: return ICON_WEATHER;
        case BTN_CLOCK:   return ICON_CLOCK;
        default:          return ICON_CLAWD;
    }
}

inline Icon iconOf(Btn b) {
    switch (b) {
        case BTN_CLAUDE:  return ICON_CLAWD;
        case BTN_PHOTO:   return ICON_PHOTO;
        case BTN_WEATHER: return ICON_WEATHER;
        case BTN_CLOCK:   return ICON_CLOCK;
        default:          return ICON_NONE;
    }
}

// ── Programs (P-2026-11-26.14): the channels that open as a window ──
// The app keeps the open windows (design 2026-11-26.7) and sends them down
// (POST /api/windows); the taskbar shows one button per open window.
enum Prog : int8_t {
    PROG_NONE = -1,
    PROG_CLAUDE, PROG_CODEX, PROG_AI, PROG_TREND, PROG_AGENTS,
    PROG_PHOTO, PROG_WEATHER, PROG_FORECAST, PROG_CLOCK, PROG_INFO,
    PROG_MINES,                                   // Dò mìn, skill Giải trí `fun` (P-2026-11-27.25)
    PROG_TASKMGR,                                 // Trình quản lý tác vụ, system (P-2026-11-28.28)
    PROG_DISPLAY,                                 // Thuộc tính màn hình, system (P-2026-11-28.30)
    PROG_CALC,                                    // Máy tính bỏ túi, skill Giải trí `fun` (P-2026-11-28.31)
    PROG_EXPLORER,                                // Máy tính / Ảnh của tôi / Thùng rác, system (P-2026-11-28.32)
    PROG_ADDREMOVE,                               // Thêm / gỡ chương trình, system (P-2026-11-29.34)
    PROG_CONTROL,                                 // Cài đặt = XP Control Panel, system
    PROG_REGION,                                  // Vùng và ngôn ngữ, system
    PROG_AGENTCARDS,                              // Thẻ agent, system
    PROG_SOL,                                     // Xếp bài, skill Giải trí `fun` (P-2026-11-29.35)
    PROG_NOTE,                                    // Ghi chú, skill Giải trí `fun`
    PROG_PROPS,                                   // Thuộc tính <tên>, system (P-2026-11-29.39)
    PROG_FREECELL,                                // FreeCell, skill Giải trí `fun` (P-2026-11-29.41)
    PROG_HELP,                                    // Trợ giúp và hỗ trợ, system (P-2026-11-29.42)
    PROG_NETSTAT,                                 // Trạng thái kết nối, system (P-2026-11-29.44)
    PROG_SEARCH,                                  // Kết quả tìm kiếm, system (P-2026-11-29.45)
    PROG_MEDIA,                                   // Windows Media Player, skill Giải trí `fun` (P-2026-11-29.46)
    PROG_COUNT
};
static_assert(PROG_COUNT <= 32, "Control::Windows::minMask holds one bit per program");
inline const char* progName(int p) {
    // In flash: 32-bit pointers, read with aligned loads (RAM 2026-11-29).
    static const char* const kName[PROG_COUNT] XP_PROGMEM = {"Claude", "Codex", "AI", "Trend", "Agents",
                                                  "Photo", "Weather", "Forecast", "Clock", "Info", "Mines",
                                                  "TaskMgr", "Display", "Calc", "Explorer",
                                                  "AddRemove", "Control", "Region", "AgentCards", "Sol", "Note",
                                                  "Props", "FreeCell", "Help", "NetStatus", "Search",
                                                  "Media"};
    return p >= 0 && p < PROG_COUNT ? kName[p] : nullptr;
}
// kChannels[] name → program (case-insensitive like /api/channel); PROG_NONE
// for the desktop, cards, the night face, setup. Forecast is the "Dự báo" tab
// of the Weather window (P-2026-11-26.17): one program, one taskbar button.
inline Prog progOf(const char* name) {
    if (!name) return PROG_NONE;
    for (int p = 0; p < PROG_COUNT; p++) {
        const char* a = progName(p); const char* b = name;
        while (*a && *b && ((*a | 0x20) == (*b | 0x20))) { a++; b++; }
        if (!*a && !*b) return p == PROG_FORECAST ? PROG_WEATHER : (Prog)p;
    }
    return PROG_NONE;
}
// Taskbar icon of a window: Clawd for agent programs, the skill icon, "i" on Info.
inline Icon progIcon(int p) {
    switch (p) {
        case PROG_PHOTO:                    return ICON_PICTURES;   // P-2026-11-29.36: Picture Viewer
        case PROG_WEATHER: case PROG_FORECAST: return ICON_WEATHER;
        case PROG_CLOCK:                    return ICON_CLOCK;
        case PROG_INFO:                     return ICON_INFO;
        case PROG_MINES:                    return ICON_MINES;
        case PROG_TASKMGR:                  return ICON_TASKMGR;
        case PROG_DISPLAY:                  return ICON_DISPLAY;
        case PROG_CALC:                     return ICON_CALC;
        case PROG_EXPLORER:                 return explorerIcon();
        case PROG_ADDREMOVE:                return ICON_ADDREMOVE;
        case PROG_CONTROL:                  return ICON_CONTROL;
        case PROG_REGION:                   return ICON_GLOBE;
        case PROG_SOL:                      return ICON_SOL;
        case PROG_NOTE:                     return ICON_NOTE;
        case PROG_PROPS:                    return propsIcon();
        case PROG_FREECELL:                 return ICON_FREECELL;
        case PROG_HELP:                     return ICON_HELP;
        case PROG_NETSTAT:                  return ICON_NET;
        case PROG_SEARCH:                   return ICON_SEARCH;
        case PROG_MEDIA:                    return ICON_WMP;
        case PROG_NONE:                     return ICON_NONE;
        default:                            return ICON_CLAWD;
    }
}

// Button geometry (token themeXP.taskbar.buttons): 28×20 at x 71 + 30k, y 217.
constexpr int kBtnX0 = 71, kBtnStep = 30, kBtnW = 28, kBtnH = 20, kBtnY = 217;
// P-2026-11-29.40: with Khởi chạy nhanh the buttons start at x 99 (its grips x 70 / 94, Hiện màn nền (75, 219)).
constexpr int kBtnX0Quick = 99;
inline int buttonX(int slot) { return (quickLaunch() ? kBtnX0Quick : kBtnX0) + kBtnStep * slot; }

// Badge glyph: 0 → none (-1), 1..9 → that digit, > 9 → 10 ('+').
inline int badgeGlyph(int count) {
    if (count <= 0) return -1;
    return count > 9 ? 10 : count;
}

// A card that needs the user lights the Claude button orange (xpFlash):
// approval, question, error (XP-Attention / -Input / -Error).
inline bool flashes(Attention::Kind k) {
    return k == Attention::K_APPROVAL || k == Attention::K_INPUT || k == Attention::K_ERROR;
}

// How a button looks.
enum Look : uint8_t { LOOK_NORMAL, LOOK_PRESSED, LOOK_FLASH };

// Everything the taskbar shows besides the clock (P-2026-11-26.14): one
// button per open window (the last kSlots in opening order), the top
// window's pressed while it is on screen, no slide progress. The badge and
// the orange "needs you" look sit on the Claude window's button.
constexpr int kSlots = 4;
struct BarState {
    int8_t prog[kSlots] = {PROG_NONE, PROG_NONE, PROG_NONE, PROG_NONE};
    int8_t pressed = -1;           // slot of the top window, -1 = none
    bool   flash   = false;        // a card that needs the user holds the screen
    int8_t badge   = -1;           // badgeGlyph of the agents waiting
    bool   trayWeather = false;    // weather icon in the tray (weather skill on, P-2026-11-26.15)
    bool   startDown   = false;    // the Start menu is open: start button pressed (P-2026-11-26.20)
};

// ── Tray (P-2026-11-26.15, XP-Desk-Tray): x 196–239 with the clock; with the
// weather skill on it grows 20 px left (x 176) for the weather icon 16×14 at
// (180, 220), and the taskbar keeps only 3 window buttons (x 71 / 101 / 131).
// P-2026-11-29.39: Hiện đồng hồ off → the tray loses the clock's 43 px (the window buttons keep their place); with
// nothing in it, a 4-px stub.
constexpr int kTrayX = 196, kTrayXWeather = 176, kTrayClockW = 43;
constexpr int kTrayIconY = 220;
inline int trayX(bool weather) {
    if (trayClock()) return weather ? kTrayXWeather : kTrayX;
    return weather ? kTrayXWeather + kTrayClockW : 236;
}
inline int trayIconX(bool weather) { return trayX(weather) + 4; }   // the weather icon 16×14
inline int slotsFor(bool weather) { return (weather ? 3 : kSlots) - (quickLaunch() ? 1 : 0); }

// Slots from the open windows [open] (opening order, [n] of them): the last
// [slots] (≤ kSlots); [top] pressed when it is the program on screen ([shown]).
inline void fillBar(BarState& s, const int8_t* open, int n, int top, int shown, int slots = kSlots) {
    if (slots > kSlots) slots = kSlots;
    const int first = n > slots ? n - slots : 0;
    for (int i = 0; i < kSlots; i++) s.prog[i] = i < slots && first + i < n ? open[first + i] : PROG_NONE;
    s.pressed = -1;
    for (int i = 0; i < kSlots; i++)
        if (top >= 0 && s.prog[i] == top && top == shown) s.pressed = (int8_t)i;
}

inline Look lookOfSlot(int i, const BarState& s) {
    if (s.prog[i] == PROG_CLAUDE && s.flash) return LOOK_FLASH;
    return i == s.pressed ? LOOK_PRESSED : LOOK_NORMAL;
}
// The badge sits on the Claude button unless it is lit orange (the card says it all).
inline int badgeOnSlot(int i, const BarState& s) {
    return s.prog[i] == PROG_CLAUDE && !s.flash ? s.badge : -1;
}
// Does slot i need a repaint going from a to b?
inline bool slotChanged(int i, const BarState& a, const BarState& b) {
    return a.prog[i] != b.prog[i] || lookOfSlot(i, a) != lookOfSlot(i, b) || badgeOnSlot(i, a) != badgeOnSlot(i, b);
}

inline bool hits(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) {
    return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

// ── Opening a window (P-2026-11-26.16, XP-Open: XP "Animate windows when
// minimizing and maximizing", "Working in Background" cursor, File Download box) ──
// Order when a window comes up: its taskbar button presses first (only the
// changed buttons repaint) → restoring a minimized window: the title bar zooms
// from its button (4 steps × 40 ms; minimizing: the reverse, then the desktop)
// → the empty frame + wait cursor for 200 ms → the content.
struct Rect { int16_t x, y, w, h; };
constexpr int kZoomSteps = 4, kZoomStepMs = 40, kEmptyFrameMs = 200;
// round(a + (b − a)·i/5) for non-negative values (t = 0.2·i, i = 1..4).
inline int lerp5(int a, int b, int i) { return (2 * (a * (5 - i) + b * i) + 5) / 10; }
// Zoom step i (1..4) between the button of taskbar slot [slot] (x 71 + 30·slot,
// y 217, 28×20) and the title bar (0, 0, 240×22).
inline Rect zoomRect(int slot, int i) {
    const int bx = buttonX(slot);
    return {(int16_t)lerp5(bx, 0, i), (int16_t)lerp5(kBtnY, 0, i),
            (int16_t)lerp5(kBtnW, 240, i), (int16_t)lerp5(kBtnH, 22, i)};
}
// The window comes up through the empty frame (every window but the desktop,
// the night face and cards; system screens are not channels).
inline bool framesFirst(const char* name) {
    return name && strcmp(name, "Home") && strcmp(name, "Attention") && buttonFor(name) != BTN_NO_BAR;
}
// Title, icon and status bar of a channel's window — the empty frame drawn
// before its content (each channel's XP::window call).
struct WinFrame { const char* title; Icon icon; bool status; };
inline WinFrame frameOf(const char* name) {
    struct Row { const char* name; WinFrame f; };
    static const Row kRows[] XP_PROGMEM = {   // flash (RAM 2026-11-29): rows copied out one by one
        {"Claude", {"Claude", ICON_CLAWD, false}},      {"Codex", {"Codex", ICON_CLAWD, false}},
        {"AI", {"AI hôm nay", ICON_CLAWD, true}},       {"Trend", {"Xu hướng", ICON_CLAWD, true}},
        {"Agents", {"Tác tử", ICON_CLAWD, true}},       {"Photo", {"Xem ảnh", ICON_PICTURES, false}},
        {"Weather", {"Thời tiết", ICON_WEATHER, false}}, {"Forecast", {"Thời tiết", ICON_WEATHER, false}},
        {"Clock", {"Ngày và Giờ", ICON_CLOCK, false}},       {"Info", {"Thông tin", ICON_INFO, false}},
        {"Setup", {"Cài đặt", ICON_CLAWD, false}},      {"Mines", {"Dò mìn", ICON_MINES, false}},
        {"TaskMgr", {"Trình quản lý tác vụ", ICON_TASKMGR, true}},
        {"Display", {"Thuộc tính màn hình", ICON_DISPLAY, false}},
        {"Calc", {"Máy tính bỏ túi", ICON_CALC, false}},
        {"AddRemove", {"Thêm / gỡ chương trình", ICON_ADDREMOVE, false}},   // P-2026-11-29.34
        {"Control", {"Cài đặt", ICON_CONTROL, true}},
        {"Region", {"Vùng và ngôn ngữ", ICON_GLOBE, false}},
        {"AgentCards", {"Thẻ agent", ICON_CLAWD, false}},
        {"Sol", {"Xếp bài", ICON_SOL, false}},           // P-2026-11-29.35
        {"Note", {"Ghi chú", ICON_NOTE, false}},
        {"Help", {"Trợ giúp và hỗ trợ", ICON_HELP, false}},   // P-2026-11-29.42
        {"NetStatus", {"Trạng thái kết nối", ICON_NET, false}},   // P-2026-11-29.44
        {"Search", {"Kết quả tìm kiếm", ICON_SEARCH, true}},       // P-2026-11-29.45
        {"Media", {"Windows Media Player", ICON_WMP, false}},       // P-2026-11-29.46
    };
    for (const Row& r0 : kRows) {
        Row r;
        XP_MEMCPY(&r, &r0, sizeof(r));   // Icon / bool are bytes: no direct read from flash
        if (name && !strcmp(r.name, name)) return r.f;
    }
    if (name && !strcmp(name, "Props")) return {propsTitle(), propsIcon(), false};   // P-2026-11-29.39
    if (name && !strcmp(name, "FreeCell")) return {freecellTitle(), ICON_FREECELL, false};   // P-2026-11-29.41
    if (name && !strcmp(name, "Explorer")) {                         // the place it shows
        const Icon i = explorerIcon();
        return {i == ICON_PICTURES ? "Ảnh của tôi" : i == ICON_COMPUTER ? "Máy tính"
                : i == ICON_DOCS ? "Tài liệu của tôi" : i == ICON_NET ? "Kết nối mạng"
                : i == ICON_VIDEO ? "Video của tôi" : "Thùng rác", i, true};
    }
    return {name ? name : "", iconFor(name), false};
}
// Taskbar slot of program [p] among the open windows [open] ([n], opening
// order) when the bar shows the last [slots]; -1 = no button.
inline int slotOf(const int8_t* open, int n, int p, int slots) {
    const int first = n > slots ? n - slots : 0;
    for (int i = first; i < n; i++) if (open[i] == p) return i - first;
    return -1;
}
// Wait cursor: 4 hourglass frames, one per 200 ms step. File Download paper:
// 6 positions, one per step.
inline int hourglassFrame(uint32_t step) { return (int)(step % 4); }
constexpr int kPaperN = 6;
inline int paperX(int i) { return 60 + 20 * i; }
inline int paperY(int i) { static const uint8_t kY[kPaperN] = {48, 43, 40, 40, 43, 48}; return kY[i]; }

// ── Date and Time Properties calendar (P-2026-11-26.17, XP-Real) ──
// Month grid 7 × 6, weeks from Monday. [month] 1..12.
inline bool leapYear(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
inline int daysIn(int year, int month) {
    static const uint8_t kD[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) return 30;
    return month == 2 && leapYear(year) ? 29 : kD[month - 1];
}
// Cells before day 1 (days of the previous month) when day 1 falls on
// [wdayOfFirst] (tm_wday: 0 = Sunday).
inline int leadingDays(int wdayOfFirst) { return (wdayOfFirst + 6) % 7; }
// Day number shown in grid cell [i] (0..41) and whether it is in [month].
struct CalCell { int day; bool inMonth; };
inline CalCell calCell(int i, int year, int month, int wdayOfFirst) {
    const int lead = leadingDays(wdayOfFirst);
    const int n = daysIn(year, month);
    if (i < lead) {
        const int pm = month == 1 ? 12 : month - 1, py = month == 1 ? year - 1 : year;
        return {daysIn(py, pm) - lead + 1 + i, false};
    }
    if (i - lead < n) return {i - lead + 1, true};
    return {i - lead - n + 1, false};
}

// ── Screen saver (Night, P-2026-11-26.17): the time block (170×100) jumps
// every minute inside x 6..64, y 6..134, at least 30 px from where it was.
// [r1], [r2] = random numbers; tries the next spots until one is far enough.
inline void saverSpot(int oldX, int oldY, uint32_t r1, uint32_t r2, int& x, int& y) {
    for (int k = 0; k < 16; k++) {
        x = 6 + (int)((r1 + 17u * k) % 59u);
        y = 6 + (int)((r2 + 31u * k) % 129u);
        const int dx = x - oldX, dy = y - oldY;
        if (dx * dx + dy * dy >= 30 * 30) return;
    }
    x = oldX < 35 ? 64 : 6;                       // fall back: the far corner
    y = oldY < 70 ? 134 : 6;
}

// ── Desktop icons (P-2026-11-29.44 XP-DeskXP, as XP) ── the system icons first, in XP's order: Tài liệu của tôi ·
// Máy tính · Nơi mạng; then the program shortcuts Claude / Codex (agent pack; Sắp xếp › Tên sorts only these — XP
// keeps the system icons first); Thùng rác in the bottom-right corner (P-2026-11-29.36). Grid: columns centred x 40 /
// 112, rows (icon top) y 4 / 64 / 116 / 166, column 1 full → column 2. No icon per pack any more (Ảnh, Dò mìn...).
constexpr int kDeskMax = 6;
constexpr int kDeskTrash = -2;              // DeskIcon::prog of the Recycle Bin
constexpr int kDeskDocs = -3, kDeskComputer = -4, kDeskNet = -5;   // the system icons
constexpr int kDeskPerCol = 4;
struct DeskIcon { int8_t prog; int16_t cx, y; };
inline bool deskSystem(int prog) { return prog <= kDeskDocs && prog >= kDeskNet; }
// Label top below the icon's top (system icons 28 tall: +31; the shortcuts / the bin as before: +24) and its lines
// (a name > 10 letters breaks in 2: "Tài liệu" / "của tôi", 13 a line).
inline int deskLabelDy(int prog) { return deskSystem(prog) ? 31 : 24; }
inline int deskLabelLines(int prog) { return prog == kDeskDocs ? 2 : 1; }
inline int deskIcons(const char* skillsOn, DeskIcon* out) {
    if (!deskShow()) return 0;                               // P-2026-11-29.40: Hiện biểu tượng off — the trash too (XP)
    static const uint8_t kRowY[kDeskPerCol] = {4, 64, 116, 166};
    int8_t order[kDeskMax]; int n1 = 0;
    order[n1++] = kDeskDocs; order[n1++] = kDeskComputer; order[n1++] = kDeskNet;
    if (Skill::inList(skillsOn, "agent")) { order[n1++] = PROG_CLAUDE; order[n1++] = PROG_CODEX; }   // by name = the same
    int n = 0;
    for (int i = 0; i < n1; i++)
        out[n++] = {order[i], (int16_t)(i < kDeskPerCol ? 40 : 112), (int16_t)kRowY[i % kDeskPerCol]};
    out[n++] = {kDeskTrash, 206, 158};                       // P-2026-11-29.36: XP's bottom-right corner
    return n;
}

// ── Start's "most frequently used" (P-2026-11-27.25) ── the 3 programs opened
// last, newest first, not the pinned Claude / Codex (nor Info, not in Start);
// RAM only. Shown: those installed, then filled in the order below.
constexpr int kRecentN = 3;
constexpr int kRecentShown = 2;   // P-2026-11-29.36: Start shows 2 (32-px icons, as XP)
struct Installed { bool agent, photo, weather, clock, fun, agents; };
inline Installed installedOf(const char* skillsOn, bool showAgents) {
    Installed i;
    i.agent = Skill::inList(skillsOn, "agent");
    i.photo = Skill::inList(skillsOn, "photo");
    i.weather = Skill::inList(skillsOn, "weather");
    i.clock = Skill::inList(skillsOn, "clock");
    i.fun = Skill::inList(skillsOn, "fun");
    i.agents = i.agent && showAgents;
    return i;
}
inline bool installed(const Installed& i, int p) {
    switch (p) {
        case PROG_CLAUDE: case PROG_CODEX: case PROG_AI: case PROG_TREND: return i.agent;
        case PROG_AGENTS:  return i.agents;
        case PROG_PHOTO:   return i.photo;
        case PROG_WEATHER: case PROG_FORECAST: return i.weather;
        case PROG_CLOCK:   return i.clock;
        case PROG_MINES: case PROG_CALC: case PROG_SOL: case PROG_NOTE: case PROG_FREECELL: case PROG_MEDIA:
            return i.fun;
        default:           return false;
    }
}
// Program [p] came up: it goes to the front (Forecast counts as Weather).
inline void noteRecent(int8_t recent[kRecentN], int p) {
    if (p == PROG_FORECAST) p = PROG_WEATHER;
    // System windows are not in Start's list; Máy tính bỏ túi is, as every program (P-2026-11-29.33).
    if (p < 0 || p == PROG_CLAUDE || p == PROG_CODEX || p == PROG_INFO || p == PROG_TASKMGR || p == PROG_DISPLAY
        || (p >= PROG_EXPLORER && p <= PROG_AGENTCARDS) || p == PROG_PROPS || p == PROG_HELP
        || p == PROG_NETSTAT || p == PROG_SEARCH) return;
    int k = kRecentN - 1;
    for (int i = 0; i < kRecentN; i++) if (recent[i] == p) { k = i; break; }
    for (; k > 0; k--) recent[k] = recent[k - 1];
    recent[0] = (int8_t)p;
}
// The left column's rows: up to 3 programs; returns how many.
inline int recentRows(const int8_t recent[kRecentN], const Installed& in, int8_t out[kRecentN]) {
    static const int8_t kFill[] = {PROG_PHOTO, PROG_WEATHER, PROG_CLOCK, PROG_MINES, PROG_AI, PROG_TREND, PROG_AGENTS};
    int n = 0;
    auto add = [&](int p) {
        if (n >= kRecentN || p < 0 || !installed(in, p)) return;
        for (int i = 0; i < n; i++) if (out[i] == p) return;
        out[n++] = (int8_t)p;
    };
    for (int i = 0; i < kRecentN; i++) add(recent[i]);
    for (int8_t p : kFill) add(p);
    return n;
}

// ── Context menus (P-2026-11-26.14, XP-Menu) ──
// XP Luna menu: 1-px border, 1-px pad, items 17 tall, separators 7 tall.
// Placed by the app (top-left), kept inside x 0..239, y 0..213.
// MENU_START (P-2026-11-26.20): the XP Start menu, (0, 0)–(239, 213), never moved.
// MENU_TURNOFF (P-2026-11-27.24): XP's Turn off computer box over the whole screen (dotted shade
// included), never moved — opened like a menu, closed like one.
enum MenuKind : uint8_t { MENU_NONE, MENU_DESKTOP, MENU_WINDOW, MENU_START, MENU_TURNOFF,
                          MENU_ALTTAB,        // P-2026-11-28.29: XP's task switcher (hover = the window chosen)
                          MENU_TASKBAR,       // XP's taskbar menu (right click on its empty part)
                          MENU_FILE_PHOTO,    // P-2026-11-29.33: right click on a photo in Ảnh của tôi
                          MENU_FILE_TRASH,    //   … on a row of Thùng rác
                          MENU_ICON_PROG,     // P-2026-11-29.34: right click on a desktop program icon
                          MENU_ICON_TRASH,    //   … on the Recycle Bin (Menu.minimized = it is empty)
                          MENU_LOGOFF,        // P-2026-11-29.36: XP's Log Off Windows box (Chuyển · Đăng xuất · Hủy)
                          MENU_DROP };        // P-2026-11-29.37: a menu-bar drop-down (drop_core.h; Menu.drop)
// The context menus drawn by xp_menu.cpp (items, separators, hover).
inline bool contextMenu(MenuKind k) {
    return k == MENU_DESKTOP || k == MENU_WINDOW || k == MENU_TASKBAR || k == MENU_FILE_PHOTO || k == MENU_FILE_TRASH
        || k == MENU_ICON_PROG || k == MENU_ICON_TRASH;
}
inline bool fileMenu(MenuKind k) { return k == MENU_FILE_PHOTO || k == MENU_FILE_TRASH; }
constexpr int kMenuItemH = 17, kMenuSepH = 7, kMenuPad = 2;
constexpr int kMenuDeskW = 166, kMenuWinW = 128;
constexpr int kMenuBarW = 177;                // P-2026-11-29.33 XP-Menu-Taskbar
constexpr int kMenuPhotoW = 142, kMenuTrashW = 112;   // P-2026-11-29.33 XP-Menu-File
constexpr int kMenuIconW = 112, kMenuBinW = 152;      // P-2026-11-29.34 XP-Menu-Icon
// Desktop: 6 items, 3 separators → 127; window: 6 items, 1 separator → 113.
// ── Alt+Tab (P-2026-11-28.29, XP-AltTab) ── the open windows, most recently used first: the top one, then
// the others newest-opened first. Box W = max(12 + 40·cols, 160), H = 8 + 38·rows + 4 + 18 + 8, centred in
// y 0..213; tiles 40×38, ≤ 5 a row, the grid centred (a short last row starts on the left).
constexpr int kAltTabCols = 5, kAltTabTileW = 40, kAltTabTileH = 38;
inline int altTabOrder(const int8_t* open, int n, int top, int8_t* out) {
    int k = 0;
    for (int i = 0; i < n; i++) if (open[i] == top) { out[k++] = (int8_t)top; break; }
    for (int i = n - 1; i >= 0; i--) if (open[i] != top) out[k++] = open[i];
    return k;
}
struct AltTabBox { int x, y, w, h, cols, rows; };
inline AltTabBox altTabBox(int n) {
    AltTabBox b;
    b.cols = n < kAltTabCols ? n : kAltTabCols;
    if (b.cols < 1) b.cols = 1;
    b.rows = (n + kAltTabCols - 1) / kAltTabCols;
    if (b.rows < 1) b.rows = 1;
    b.w = 12 + kAltTabTileW * b.cols;
    if (b.w < 160) b.w = 160;
    b.h = 8 + kAltTabTileH * b.rows + 4 + 18 + 8;
    b.x = (240 - b.w) / 2;
    b.y = (214 - b.h) / 2;
    return b;
}
inline void altTabTile(const AltTabBox& b, int i, int& x, int& y) {
    x = b.x + (b.w - kAltTabTileW * b.cols) / 2 + kAltTabTileW * (i % kAltTabCols);
    y = b.y + 8 + kAltTabTileH * (i / kAltTabCols);
}
// The chosen tile: what the app sent, else the second window (XP), the only one when one is open.
inline int altTabSel(int sel, int n) {
    if (n <= 0) return -1;
    if (sel < 0) return n > 1 ? 1 : 0;
    return sel % n;
}

// ── XP's menu bar (P-2026-11-29.36 XP-Fix, shared): (2, 22, 236×18) xpBody + a white rule y 39; item i is
// 7 × its characters + 8 wide, from x 2; text TL (x + 4, 25). [chars] = each item's character count. ──
inline int menuBarX(const uint8_t* chars, int i) {
    int x = 2;
    for (int k = 0; k < i; k++) x += 7 * chars[k] + 8;
    return x;
}
inline int menuBarHit(const uint8_t* chars, int n, int x, int y) {
    if (y < 22 || y >= 39) return -1;
    for (int i = 0; i < n; i++) {
        const int x0 = menuBarX(chars, i);
        if (x >= x0 && x < x0 + 7 * chars[i] + 8) return i;
    }
    return -1;
}

// L-11: Tắt máy tính's dotted shade covers the taskbar too (all 240×240): when it goes, the taskbar is drawn whole —
// its incremental update would leave the shade on it (the cursor then "wipes" it where it passes).
inline bool shadesTaskbar(MenuKind k) { return k == MENU_TURNOFF; }

inline int menuW(MenuKind k) {
    if (k == MENU_TASKBAR) return kMenuBarW;
    if (k == MENU_FILE_PHOTO) return kMenuPhotoW;
    if (k == MENU_FILE_TRASH) return kMenuTrashW;
    if (k == MENU_ICON_PROG) return kMenuIconW;
    if (k == MENU_ICON_TRASH) return kMenuBinW;
    return k == MENU_START || k == MENU_TURNOFF || k == MENU_LOGOFF ? 240 : k == MENU_DESKTOP ? kMenuDeskW : kMenuWinW;
}
inline int menuH(MenuKind k) {
    if (k == MENU_TURNOFF) return 240;
    if (k == MENU_START || k == MENU_LOGOFF) return 214;
    if (k == MENU_TASKBAR) return 2 * kMenuPad + 8 * kMenuItemH + 3 * kMenuSepH;     // P-2026-11-29.33: 161
    if (k == MENU_FILE_PHOTO) return 2 * kMenuPad + 4 * kMenuItemH + 2 * kMenuSepH;  // 86
    if (k == MENU_FILE_TRASH) return 2 * kMenuPad + 4 * kMenuItemH + 3 * kMenuSepH;  // 93
    if (k == MENU_ICON_PROG) return 2 * kMenuPad + 5 * kMenuItemH + 2 * kMenuSepH;   // 103
    if (k == MENU_ICON_TRASH) return 2 * kMenuPad + 3 * kMenuItemH + 1 * kMenuSepH;  // 62
    return k == MENU_DESKTOP ? 2 * kMenuPad + 6 * kMenuItemH + 3 * kMenuSepH
                             : 2 * kMenuPad + 6 * kMenuItemH + 1 * kMenuSepH;
}
inline void menuClamp(MenuKind k, int& x, int& y) {
    // A file menu stays inside the window: right ≤ 236, bottom ≤ 195 (over the status bar's top, P-2026-11-29.33).
    const int maxX = (fileMenu(k) ? 237 : 240) - menuW(k), maxY = (fileMenu(k) ? 196 : 214) - menuH(k);
    if (x > maxX) x = maxX;
    if (y > maxY) y = maxY;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
}

// Start button (x 0–67) right edge: inset per row y 214..239 (token
// themeXP.taskbar.start.round: 5,3,2,1,1, 0×16, 1,1,2,3,5).
inline int startInset(int row) {
    static const uint8_t kIn[26] = {5, 3, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0,
                                    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 3, 5};
    return row < 0 || row > 25 ? 0 : kIn[row];
}

// ── XP block progress bar (§17 "Thanh tiến độ XP") ──
// Border 1 px, white field, 9 separate blocks. Gap 2 px, or 1 px when the
// field inside the border is ≤ 6 px tall (XP-Claude-A session bar); blocks
// start gap px in from the border; vertical inset padY (default 1 — XP-Home,
// -AI, -Codex, attention progress; XP-Claude-A weekly + loading box pass 2);
// the last block takes the remainder. Block i lights when pct > i·11.11.
struct Blocks { int x0, y0, w, h, gap, lastW; };
inline Blocks blocks(int x, int y, int w, int h, int padY = -1) {
    const int iw = w - 2, ih = h - 2;
    const int gap = ih > 6 ? 2 : 1;
    const int py = padY >= 0 ? padY : 1;
    Blocks b;
    b.gap = gap;
    b.x0 = x + 1 + gap;
    b.y0 = y + 1 + py;
    b.h = ih - 2 * py;
    const int avail = iw - 2 * gap - 8 * gap;
    b.w = avail / 9;
    b.lastW = b.w + avail % 9;
    return b;
}
inline bool blockLit(float pct, int i) { return pct > (float)i * (100.0f / 9.0f); }

// ── "Đang tải" marquee: 9 cells, 3 lit, one cell per 0.2 s (step = ms / 200).
// Like XP's marquee the lit run enters on the left and leaves on the right.
constexpr int kMarqueeCells = 9, kMarqueeLit = 3;
inline bool marqueeLit(uint32_t step, int cell) {
    int p = (int)(step % (kMarqueeCells + kMarqueeLit - 1));   // head position 0..10
    return cell <= p && cell > p - kMarqueeLit;
}

// Window status bar: right text TR at x 231; its divider 8 px left of it.
inline int statusDividerX(int rightW) { return 231 - rightW - 8; }
// Widest right text: everything the left text leaves (left TL x 8, 4 px
// before the divider), never squeezed below 120 px while the left can give.
inline int statusRightMax(int leftW) {
    const int all = statusDividerX(0) - 8;            // 215: no left text
    if (leftW <= 0) return all;
    const int room = all - leftW - 4;
    return room > 120 ? room : 120;
}

// ── Boot screen running box (XP-Splash): 3 blocks on 6 lanes 8 px apart
// inside the 56×11 box. Theo XP thật the run enters on the left and leaves
// on the right, then starts over (period 8 steps of 0.2 s).
constexpr int kBootLanes = 6, kBootLit = 3;
inline bool bootLit(uint32_t step, int lane) {
    int p = (int)(step % (kBootLanes + kBootLit - 1));
    return lane <= p && lane > p - kBootLit;
}

}  // namespace XPCore
