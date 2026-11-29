#pragma once
// Trạng thái kết nối (P-2026-11-29.44 XP-Net-Status / XP-Net-Support; XP's Wireless Network Connection Status):
// tabs Chung · Hỗ trợ, Đóng; Hỗ trợ › Sửa chữa reconnects the Wi-Fi in place (as XP's Repair). Pure, host-tested;
// drawn by channels/ch_netstat.cpp, worked by main.cpp.
#include <stdint.h>
#include <stdio.h>
#include <stddef.h>
#ifdef ARDUINO
#include <pgmspace.h>
#define NS_PRINTF(out, n, fmt, ...) snprintf_P(out, n, PSTR(fmt), ##__VA_ARGS__)   // formats in flash
#else
#define NS_PRINTF(out, n, fmt, ...) snprintf(out, n, fmt, ##__VA_ARGS__)
#endif

namespace NetStat {

enum Tab : uint8_t { TAB_GENERAL, TAB_SUPPORT, TAB_COUNT };
struct View { uint8_t tab; int8_t hot; };   // hot: the button under the mouse (Hit kind), −1 none

// Geometry (token themeXP.desktopXP.netStatus): tabs at (6, 26) 43 / 50 wide; buttons 21 tall.
struct Rect { int16_t x, y, w, h; };
// Functions, not constexpr objects: a Rect taken by reference would be copied into RAM in every unit (ESP8266).
inline Rect kTab0() { return {6, 26, 43, 15}; }
inline Rect kTab1() { return {49, 26, 50, 15}; }
inline Rect kClose() { return {166, 187, 63, 21}; }
inline Rect kRepair() { return {146, 158, 82, 21}; }                         // Hỗ trợ only
inline Rect kProps() { return {12, 158, 82, 21}; }                           // Chung: dim (as XP without rights)
inline Rect kOff() { return {100, 158, 56, 21}; }
inline Rect kDetails() { return {12, 158, 82, 21}; }                         // Hỗ trợ: dim
inline bool in(Rect r, int x, int y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }

enum HitKind : uint8_t { HIT_NONE, HIT_TAB, HIT_CLOSE, HIT_REPAIR };
struct Hit { uint8_t kind; int8_t value; };
inline Hit hitAt(const View& v, int x, int y) {
    if (in(kTab0(), x, y)) return {HIT_TAB, TAB_GENERAL};
    if (in(kTab1(), x, y)) return {HIT_TAB, TAB_SUPPORT};
    if (in(kClose(), x, y)) return {HIT_CLOSE, -1};
    if (v.tab == TAB_SUPPORT && in(kRepair(), x, y)) return {HIT_REPAIR, -1};
    return {HIT_NONE, -1};
}

// Signal bars (5, as XP's tray): RSSI ≥ −55 → 5, ≥ −65 → 4, ≥ −72 → 3, ≥ −80 → 2, else 1; not connected → 0.
inline int bars(int rssi, bool connected) {
    if (!connected) return 0;
    if (rssi >= -55) return 5;
    if (rssi >= -65) return 4;
    if (rssi >= -72) return 3;
    if (rssi >= -80) return 2;
    return 1;
}
// Bar k (0..4): x 192 + 6k, 4 wide, 4 + 3k tall, bottom y 138.
inline Rect barRect(int k) { return {(int16_t)(192 + 6 * k), (int16_t)(138 - (4 + 3 * k)), 4, (int16_t)(4 + 3 * k)}; }

// Thời gian: how long it has been connected, "HH:MM:SS" (hours go on past 99, as XP's d.hh:mm:ss would not fit).
inline void elapsedText(uint32_t secs, char* out, size_t n) {
    NS_PRINTF(out, n, "%02lu:%02lu:%02lu", (unsigned long)(secs / 3600), (unsigned long)(secs / 60 % 60),
             (unsigned long)(secs % 60));
}
// "192.168.1.42" from a 32-bit address (ESP8266 order: the first byte lowest).
inline void ipText(uint32_t a, char* out, size_t n) {
    NS_PRINTF(out, n, "%u.%u.%u.%u", (unsigned)(a & 0xFF), (unsigned)(a >> 8 & 0xFF), (unsigned)(a >> 16 & 0xFF),
             (unsigned)(a >> 24));
}

}  // namespace NetStat
