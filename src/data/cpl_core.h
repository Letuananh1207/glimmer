#pragma once
// Cài đặt (XP Control Panel), Vùng và ngôn ngữ, Thẻ agent (P-2026-11-29.34, screen_specs §17 XP-Control /
// XP-Region / XP-AgentCards) — geometry, what a click hits and what it edits. Pure, host-tested; main.cpp applies
// (saves the settings). 2026-11-29 (bạn chốt): no Thêm / gỡ chương trình — every program is always there.
#include <stdint.h>
#include <string.h>
#include "xp_core.h"

namespace Cpl {

struct Rect { int16_t x, y, w, h; };
inline bool in(const Rect& r, int x, int y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }

enum HitKind : uint8_t { HIT_NONE, HIT_ITEM, HIT_RADIO, HIT_CHECK,
                         HIT_OK, HIT_CANCEL, HIT_APPLY };
struct Hit { uint8_t kind = HIT_NONE; int8_t value = -1; };
inline Hit mk(uint8_t k, int v = -1) { Hit h; h.kind = k; h.value = (int8_t)v; return h; }

// ── Cài đặt (Control Panel, Classic view) ──
// 3 columns, cells 76×78 from (6, 28): Hiển thị · Ngày và giờ · Vùng · Thẻ agent (only with Claude: claudeOn()).
enum Item : uint8_t { IT_DISPLAY, IT_CLOCK, IT_REGION, IT_CARDS, IT_COUNT };
inline int itemCount() { return XPCore::claudeOn() ? IT_COUNT : IT_CARDS; }
inline Rect cell(int i) { return {(int16_t)(6 + 76 * (i % 3)), (int16_t)(28 + 78 * (i / 3)), 76, 78}; }
inline Hit hitControl(int x, int y) {
    for (int i = 0; i < itemCount(); i++) if (in(cell(i), x, y)) return mk(HIT_ITEM, i);
    if (x >= 2 && x < 238 && y >= 22 && y < 196) return mk(HIT_ITEM, -1);   // blank: drops the selection
    return Hit();
}
// Arrow keys in the grid (XP): [dx] / [dy] cells, kept inside.
inline int8_t moveControl(int8_t sel, int dx, int dy) {
    if (sel < 0) return 0;
    int i = sel + dx + 3 * dy;
    if (i < 0) i = 0;
    if (i >= itemCount()) i = itemCount() - 1;
    return (int8_t)i;
}

// ── Vùng và ngôn ngữ / Thẻ agent: dialogs with OK / Hủy / Áp dụng (as Display Properties) ──
// Pending values (−1 = the saved one).
struct Region { int8_t h24 = -1; };
struct Cards { int8_t pin = -1, list = -1, night = -1; };
struct Saved { bool h24, pin, list, night; };
inline bool shownH24(const Region& r, const Saved& s) { return r.h24 >= 0 ? r.h24 != 0 : s.h24; }
inline bool shownPin(const Cards& c, const Saved& s) { return c.pin >= 0 ? c.pin != 0 : s.pin; }
inline bool shownList(const Cards& c, const Saved& s) { return c.list >= 0 ? c.list != 0 : s.list; }
inline bool shownNight(const Cards& c, const Saved& s) { return c.night >= 0 ? c.night != 0 : s.night; }
inline bool dirtyRegion(const Region& r, const Saved& s) { return shownH24(r, s) != s.h24; }
inline bool dirtyCards(const Cards& c, const Saved& s) {
    return shownPin(c, s) != s.pin || shownList(c, s) != s.list || shownNight(c, s) != s.night;
}
inline Rect okRect() { return {53, 187, 49, 21}; }
inline Rect cancelRect() { return {106, 187, 49, 21}; }
inline Rect applyRect() { return {159, 187, 70, 21}; }
inline Hit hitButtons(int x, int y, bool dirty) {
    if (in(okRect(), x, y)) return mk(HIT_OK);
    if (in(cancelRect(), x, y)) return mk(HIT_CANCEL);
    if (in(applyRect(), x, y)) return dirty ? mk(HIT_APPLY) : Hit();
    return Hit();
}
// Region: the two radio rows (24 giờ y 52, 12 giờ y 74; the label beside it counts, as XP).
inline Hit hitRegion(const Region& r, const Saved& s, int x, int y) {
    const Hit b = hitButtons(x, y, dirtyRegion(r, s));
    if (b.kind) return b;
    if (x >= 18 && x < 220 && y >= 50 && y < 66) return mk(HIT_RADIO, 1);
    if (x >= 18 && x < 220 && y >= 72 && y < 88) return mk(HIT_RADIO, 0);
    return Hit();
}
// Cards: ☑ Giữ màn (y 50), ☑ Hiện danh sách Agents (82), ☐ Ban đêm: Hiện thẻ (128).
inline int checkY(int i) { return i == 0 ? 50 : i == 1 ? 82 : 128; }
inline Hit hitCards(const Cards& c, const Saved& s, int x, int y) {
    const Hit b = hitButtons(x, y, dirtyCards(c, s));
    if (b.kind) return b;
    for (int i = 0; i < 3; i++)
        if (x >= 18 && x < 220 && y >= checkY(i) - 1 && y < checkY(i) + 15) return mk(HIT_CHECK, i);
    return Hit();
}
inline Cards toggleCard(Cards c, const Saved& s, int i) {
    if (i == 0) c.pin = shownPin(c, s) ? 0 : 1;
    else if (i == 1) c.list = shownList(c, s) ? 0 : 1;
    else c.night = shownNight(c, s) ? 0 : 1;
    return c;
}
// The three windows' state, kept by main.cpp (RAM, reset when a window opens).
struct State {
    int8_t ctl = -1;          // Cài đặt: the icon selected
    Region rg;
    Cards cd;
};

// Buttons that light under the pointer (hot): 0 OK, 1 Hủy, 2 Áp dụng (only [dirty]), −1 none.
inline int8_t hotButton(int x, int y, bool dirty) {
    const Hit h = hitButtons(x, y, dirty);
    return h.kind == HIT_OK ? 0 : h.kind == HIT_CANCEL ? 1 : h.kind == HIT_APPLY ? 2 : -1;
}

}  // namespace Cpl
