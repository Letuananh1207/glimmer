#pragma once
// Cài đặt (XP Control Panel), Thêm / gỡ chương trình (Add or Remove Programs), Vùng và ngôn ngữ, Thẻ agent
// (P-2026-11-29.34, screen_specs §17 XP-AddRemove / XP-Control / XP-Region / XP-AgentCards) — geometry, what a
// click hits and what it edits. Pure, host-tested; main.cpp applies (saves the settings, closes windows).
#include <stdint.h>
#include <string.h>
#include "skill_core.h"

namespace Cpl {

struct Rect { int16_t x, y, w, h; };
inline bool in(const Rect& r, int x, int y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }

// ── Thêm / gỡ chương trình ──
// Left bar: Đã cài (tab 0) / Thêm (tab 1). The list = the packs (Skill::kAll order) installed (tab 0) or not (tab 1).
// A row is 20 tall; the selected one 20 + 13·n + 28 (n = description lines + the 2-line "keep one" note), its
// button Gỡ / Thêm (178, y + h − 25, 52×21); the next row 2 below.
enum Tab : uint8_t { TAB_INSTALLED, TAB_ADD };
struct AddRemove {
    uint8_t tab = TAB_INSTALLED;
    int8_t  sel = -1;        // row selected (index in the list shown), −1 none
    bool    confirm = false; // the "Gỡ chương trình" box is up
};
// Description lines of each pack (Skill::kAll order).
inline int descLines(int skill) { return skill == 0 || skill == 4 ? 2 : 1; }

// The packs the tab lists, in kAll order; returns how many.
inline int rows(const char* skillsOn, uint8_t tab, int8_t out[Skill::kCount]) {
    int n = 0;
    for (int i = 0; i < Skill::kCount; i++)
        if (Skill::inList(skillsOn, Skill::kAll[i]) == (tab == TAB_INSTALLED)) out[n++] = (int8_t)i;
    return n;
}
inline int installedCount(const char* skillsOn) {
    int8_t r[Skill::kCount];
    return rows(skillsOn, TAB_INSTALLED, r);
}
// R-SK-1: the last pack installed cannot be removed (Gỡ dim + the note).
inline bool lastOne(const char* skillsOn, uint8_t tab) { return tab == TAB_INSTALLED && installedCount(skillsOn) <= 1; }

inline int rowH(const char* skillsOn, const AddRemove& v, int i, int skill) {
    if (i != v.sel) return 20;
    return 20 + 13 * (descLines(skill) + (lastOne(skillsOn, v.tab) ? 2 : 0)) + 28;
}
inline int rowY(const char* skillsOn, const AddRemove& v, int i) {
    int8_t r[Skill::kCount];
    rows(skillsOn, v.tab, r);
    int y = 44;
    for (int k = 0; k < i; k++) y += rowH(skillsOn, v, k, r[k]) + (k == v.sel ? 2 : 0);
    return y;
}
inline Rect rowButton(const char* skillsOn, const AddRemove& v) {
    int8_t r[Skill::kCount];
    const int n = rows(skillsOn, v.tab, r);
    if (v.sel < 0 || v.sel >= n) return {0, 0, 0, 0};
    const int y = rowY(skillsOn, v, v.sel);
    return {178, (int16_t)(y + rowH(skillsOn, v, v.sel, r[v.sel]) - 25), 52, 21};
}
// Functions, not constants: an ESP8266 constant table would sit in RAM.
inline Rect tabRect(int t) { return {5, (int16_t)(26 + 54 * t), 40, 48}; }
inline Rect yesRect() { return {58, 140, 56, 21}; }
inline Rect noRect() { return {126, 140, 56, 21}; }

enum HitKind : uint8_t { HIT_NONE, HIT_TAB, HIT_ROW, HIT_BUTTON, HIT_YES, HIT_NO, HIT_ITEM, HIT_RADIO, HIT_CHECK,
                         HIT_OK, HIT_CANCEL, HIT_APPLY };
struct Hit { uint8_t kind = HIT_NONE; int8_t value = -1; };
inline Hit mk(uint8_t k, int v = -1) { Hit h; h.kind = k; h.value = (int8_t)v; return h; }

inline Hit hitAddRemove(const char* skillsOn, const AddRemove& v, int x, int y) {
    if (v.confirm) {
        if (in(yesRect(), x, y)) return mk(HIT_YES);
        if (in(noRect(), x, y)) return mk(HIT_NO);
        return Hit();
    }
    for (int t = 0; t < 2; t++) if (in(tabRect(t), x, y)) return mk(HIT_TAB, t);
    if (x < 50 || x >= 236 || y < 22 || y >= 214) return Hit();
    const Rect b = rowButton(skillsOn, v);
    if (b.w && in(b, x, y)) return lastOne(skillsOn, v.tab) ? Hit() : mk(HIT_BUTTON);
    int8_t r[Skill::kCount];
    const int n = rows(skillsOn, v.tab, r);
    for (int i = 0; i < n; i++) {
        const int ry = rowY(skillsOn, v, i);
        if (y >= ry && y < ry + rowH(skillsOn, v, i, r[i])) return mk(HIT_ROW, i);
    }
    return mk(HIT_ROW, -1);   // the list's empty part drops the selection
}
// The pack [skill] taken off / put in [csv] (kAll order; "" when it would leave none). [out] ≥ 48 bytes.
inline void toggled(const char* csv, int skill, bool on, char* out, size_t n) {
    char tmp[64];
    size_t u = 0;
    tmp[0] = 0;
    for (int i = 0; i < Skill::kCount; i++) {
        const bool keep = i == skill ? on : Skill::inList(csv, Skill::kAll[i]);
        if (!keep) continue;
        const size_t l = strlen(Skill::kAll[i]);
        if (u + l + 2 > sizeof(tmp)) break;
        if (u) tmp[u++] = ',';
        memcpy(tmp + u, Skill::kAll[i], l + 1);
        u += l;
    }
    strncpy(out, tmp, n - 1);
    out[n - 1] = 0;
}

// ── Cài đặt (Control Panel, Classic view) ──
// 3 columns, cells 76×78 from (6, 28): Hiển thị · Ngày và giờ · Thêm / gỡ · Vùng · Thẻ agent.
enum Item : uint8_t { IT_DISPLAY, IT_CLOCK, IT_ADDREMOVE, IT_REGION, IT_CARDS, IT_COUNT };
inline Rect cell(int i) { return {(int16_t)(6 + 76 * (i % 3)), (int16_t)(28 + 78 * (i / 3)), 76, 78}; }
inline Hit hitControl(int x, int y) {
    for (int i = 0; i < IT_COUNT; i++) if (in(cell(i), x, y)) return mk(HIT_ITEM, i);
    if (x >= 2 && x < 238 && y >= 22 && y < 196) return mk(HIT_ITEM, -1);   // blank: drops the selection
    return Hit();
}
// Arrow keys in the grid (XP): [dx] / [dy] cells, kept inside.
inline int8_t moveControl(int8_t sel, int dx, int dy) {
    if (sel < 0) return 0;
    int i = sel + dx + 3 * dy;
    if (i < 0) i = 0;
    if (i >= IT_COUNT) i = IT_COUNT - 1;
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
// The four windows' state, kept by main.cpp (RAM, reset when a window opens).
struct State {
    AddRemove ar;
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
