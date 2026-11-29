#pragma once
// XP's Properties window (P-2026-11-29.39, screen_specs §17 XP-Prop, sources XP-Prop-Photo|Trashed|Program|Bin|Taskbar)
// — one system program (PROG_PROPS) showing one object: a photo, a file in Thùng rác, a desktop program, Thùng rác, the
// taskbar. Pure, host-tested: what it shows, what a click hits, the texts.
//
// As Display Properties: one tab, a white page (6, 41, 228×140), OK (53, 187, 49) · Hủy (106, 187, 49) · Áp dụng
// (159, 187, 70) — Áp dụng dim until something changed (only the taskbar's Hiện đồng hồ can change). Hủy / × close
// without saving, OK = Áp dụng + close.
#include <stdint.h>
#include <stdio.h>
#include <stddef.h>
#ifdef ARDUINO
#include <pgmspace.h>
#define PROPS_PRINTF(out, n, fmt, ...) snprintf_P(out, n, PSTR(fmt), ##__VA_ARGS__)
#else
#define PROPS_PRINTF(out, n, fmt, ...) snprintf(out, n, fmt, ##__VA_ARGS__)
#endif

namespace Props {

enum Kind : uint8_t { K_NONE, K_PHOTO, K_TRASHED, K_PROGRAM, K_BIN, K_TASKBAR };
// No member defaults (a struct with them is copied from a RAM template on the ESP8266): declare it `View v{};`.
struct View {
    uint8_t kind;        // Kind
    int8_t  item;        // K_PHOTO: photo index · K_TRASHED: Thùng rác row · K_PROGRAM: XPCore::Prog
    bool    clock;       // K_TASKBAR: Hiện đồng hồ as ticked (pending until Áp dụng / OK)
};
inline View photo(int i)    { View v{}; v.kind = K_PHOTO; v.item = (int8_t)i; return v; }
inline View trashed(int i)  { View v{}; v.kind = K_TRASHED; v.item = (int8_t)i; return v; }
inline View program(int p)  { View v{}; v.kind = K_PROGRAM; v.item = (int8_t)p; return v; }
inline View bin()           { View v{}; v.kind = K_BIN; return v; }
inline View taskbar(bool clockOn) { View v{}; v.kind = K_TASKBAR; v.clock = clockOn; return v; }

// Áp dụng lights with a change not saved yet (XP).
inline bool dirty(const View& v, bool savedClock) { return v.kind == K_TASKBAR && v.clock != savedClock; }

struct Rect { int16_t x, y, w, h; };
inline bool in(const Rect& r, int x, int y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }
// Functions, not constexpr Rect objects: those taken by reference are copied into RAM in every file (ESP8266).
inline Rect kOk() { return {53, 187, 49, 21}; }
inline Rect kCancel() { return {106, 187, 49, 21}; }
inline Rect kApply() { return {159, 187, 70, 21}; }
inline Rect kAddRemove() { return {118, 154, 104, 21}; }   // Chương trình: Thêm / gỡ...
constexpr int kClockX = 20, kClockY = 160;                 // Thanh tác vụ: ☐ Hiện đồng hồ (+ its label, 100 px)

enum HitKind : uint8_t { HIT_NONE, HIT_OK, HIT_CANCEL, HIT_APPLY, HIT_ADDREMOVE, HIT_CLOCK };
inline uint8_t hitAt(const View& v, bool savedClock, int x, int y) {
    if (in(kOk(), x, y)) return HIT_OK;
    if (in(kCancel(), x, y)) return HIT_CANCEL;
    if (in(kApply(), x, y)) return dirty(v, savedClock) ? HIT_APPLY : HIT_NONE;
    if (v.kind == K_PROGRAM && in(kAddRemove(), x, y)) return HIT_ADDREMOVE;
    if (v.kind == K_TASKBAR && x >= kClockX && x < kClockX + 100 && y >= kClockY && y < kClockY + 13) return HIT_CLOCK;
    return HIT_NONE;
}

// "32 KB (32.768 byte)" — XP's Size: KB rounded up, then the bytes with a dot every 3 digits (Vietnamese grouping).
inline void sizeLong(uint32_t bytes, char* out, size_t n) {
    char b[16];
    PROPS_PRINTF(b, sizeof(b), "%lu", (unsigned long)bytes);
    char g[20];
    size_t k = 0, len = 0;
    while (b[len]) len++;
    for (size_t i = 0; i < len; i++) {
        if (i && (len - i) % 3 == 0) g[k++] = '.';
        g[k++] = b[i];
    }
    g[k] = 0;
    PROPS_PRINTF(out, n, "%lu KB (%s byte)", (unsigned long)((bytes + 1023) / 1024), g);
}

// Đã xoá: "Hôm nay, 13:40" or "28/11, 13:40"; "--" with no clock. [dayAt] / [dayNow]: days in local time.
inline void deletedLong(uint32_t at, long dayAt, long dayNow, int minOfDay, int mday, int mon, char* out, size_t n) {
    if (!at) { PROPS_PRINTF(out, n, "--"); return; }
    if (dayAt == dayNow) PROPS_PRINTF(out, n, "Hôm nay, %02d:%02d", minOfDay / 60, minOfDay % 60);
    else PROPS_PRINTF(out, n, "%02d/%02d, %02d:%02d", mday, mon, minOfDay / 60, minOfDay % 60);
}

// Đang có: "2 mục · 61 KB".
inline void binText(int items, uint32_t bytes, char* out, size_t n) {
    PROPS_PRINTF(out, n, "%d mục \xC2\xB7 %lu KB", items, (unsigned long)((bytes + 1023) / 1024));
}

}  // namespace Props
