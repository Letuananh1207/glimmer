// Cài đặt (XP Control Panel), Vùng và ngôn ngữ, Thẻ agent — P-2026-11-29.34, screen_specs §17 XP-Control /
// XP-Region / XP-AgentCards. System programs: Start's right column (Cài đặt) and the Control Panel's icons open
// them (2026-11-29: no Thêm / gỡ — every program is always there). The device works the clicks out (cpl_core.h,
// main.cpp); this file only draws, and repaints only what changed (chCplSet) / the button under the mouse
// (chCplPointer).
//
//   Cài đặt     white body, grid 3 × 76×78 from (6, 28): 32-px icons (16-px ones ×2), labels; status bar;
//               Thẻ agent only on a display with a Claude key
//   Vùng        page (6, 26, 228×154): Định dạng giờ (24 giờ / 12 giờ SA / CH), Ví dụ; OK · Hủy · Áp dụng
//   Thẻ agent   page: Thẻ duyệt và câu hỏi (2 ☑), Ban đêm (1 ☑); OK · Hủy · Áp dụng

#include "channel.h"
#include "display.h"
#include "theme.h"
#include "xp.h"
#include "xp_core.h"
#include "cpl_core.h"
#include "storage.h"
#include "start_icons.h"
#include "mines_icons.h"
#include "clockfmt.h"
#include <time.h>

namespace C = Theme::XP;
using namespace Cpl;

extern const Cpl::State& mainCpl();

namespace {

struct P { char b[40]; explicit P(PGM_P s) { strncpy_P(b, s, sizeof(b)); b[sizeof(b) - 1] = 0; } };
#define F_(s) (P(PSTR(s)).b)

State s_state;                 // on screen
const Settings* s_set = nullptr;
int8_t s_hot = -1;             // dialogs: 0 OK, 1 Hủy, 2 Áp dụng

Saved saved() {
    Saved s;
    s.h24 = s_set ? s_set->clock24h : true;
    s.pin = s_set ? s_set->pinApprovals : true;
    s.list = s_set ? s_set->showAgents : true;
    s.night = s_set ? s_set->agentNightShow : false;
    return s;
}

void text(const char* t, int x, int y, uint16_t fg, uint16_t bg, uint8_t datum = TL_DATUM,
          const char* font = "JBMono-11") {
    if (!Display::clipHits(datum == TC_DATUM ? x - 80 : x, y, 170, 16)) return;
    Display::useFont(font);
    tft.setTextDatum(datum);
    tft.setTextColor(fg, bg);
    tft.drawString(t, x, y);
}

template <typename Run>
void runs(const Run* r, int n, const uint16_t* pal, int x0, int y0, int scale) {
    for (int k = 0; k < n; k++) {
        Run q;
        memcpy_P(&q, &r[k], sizeof(q));
        tft.fillRect(x0 + q.x * scale, y0 + q.y * scale, q.w * scale, scale, pgm_read_word(&pal[q.c]));
    }
}
#define RUNS(NS, N, X, Y, S) runs(NS::k##N##Runs, NS::k##N##RunCount, NS::k##N##Pal, (X), (Y), (S))

// ── Cài đặt (Control Panel) ──

const char kI0[] PROGMEM = "Hiển thị";
const char kI1[] PROGMEM = "Ngày và giờ";
const char kI2[] PROGMEM = "Vùng";
const char kI3[] PROGMEM = "Thẻ agent";
const char* const kItem[IT_COUNT] PROGMEM = {kI0, kI1, kI2, kI3};

void paintItemLabel(int i) {
    if (i < 0 || i >= itemCount()) return;
    const Rect c = cell(i);
    if (!Display::clipHits(c.x, c.y + 40, c.w, 16)) return;
    char t[16];
    strncpy_P(t, (PGM_P)pgm_read_ptr(&kItem[i]), sizeof(t)); t[sizeof(t) - 1] = 0;
    const bool lit = s_state.ctl == i;
    tft.fillRect(c.x, c.y + 42, c.w, 14, C::WHITE);
    Display::useFont("JBMono-11");
    const int w = tft.textWidth(t), cx = c.x + c.w / 2;
    if (lit) tft.fillRect(cx - w / 2 - 1, c.y + 42, w + 2, 14, C::SELECT);
    text(t, cx, c.y + 43, lit ? C::WHITE : C::BLACK, lit ? C::SELECT : C::WHITE, TC_DATUM);
}

void paintItem(int i) {
    const Rect c = cell(i);
    if (!Display::clipHits(c.x, c.y, c.w, c.h)) return;
    switch (i) {
        case IT_DISPLAY:   XP::drawColorIcon(XPCore::ICON_DISPLAY, c.x + 22, c.y + 4, 2); break;
        case IT_CLOCK:     RUNS(StartIcons, Clock, c.x + 22, c.y + 4, 2); break;
        case IT_REGION:    XP::drawColorIcon(XPCore::ICON_GLOBE, c.x + 22, c.y + 4, 2); break;
        default:           XP::drawIcon(XPCore::ICON_CLAWD, c.x + 20, c.y + 10, 2, Display::CLAWD_ORANGE); break;
    }
    paintItemLabel(i);
}

void statusCells(const char* left, const char* right) {
    if (!Display::clipHits(2, 196, 236, 18)) return;
    tft.fillRect(2, 196, 236, 18, C::BODY);
    tft.drawFastHLine(2, 196, 236, C::DIM);
    const int xs[2] = {3, 152}, ws[2] = {148, 85};
    const char* ts[2] = {left, right};
    for (int i = 0; i < 2; i++) {
        const int x = xs[i], w = ws[i];
        tft.drawFastHLine(x, 199, w - 1, C::DIM);
        tft.drawFastVLine(x, 199, 13, C::DIM);
        tft.drawFastHLine(x, 211, w - 1, C::WHITE);
        tft.drawFastVLine(x + w - 2, 199, 13, C::WHITE);
        text(ts[i], x + 4, 199, C::BLACK, C::BODY);
    }
}

// ── dialogs (Vùng, Thẻ agent) ──

void page() {
    if (!Display::clipHits(6, 26, 228, 154)) return;
    tft.drawRect(6, 26, 228, 154, C::FIELD_BORDER);
    tft.fillRect(7, 27, 226, 152, C::WHITE);
}

// ☑ 13×13: FIELD_BORDER + white, the green tick 7×6 at (+3, +3) (as Display Properties).
void checkBox(int x, int y, bool on) {
    if (!Display::clipHits(x, y, 13, 13)) return;
    tft.drawRect(x, y, 13, 13, C::FIELD_BORDER);
    tft.fillRect(x + 1, y + 1, 11, 11, C::WHITE);
    if (!on) return;
    static const uint8_t kTop[7] = {2, 3, 4, 3, 2, 1, 0};
    for (int i = 0; i < 7; i++) tft.fillRect(x + 3 + i, y + 3 + kTop[i], 1, 2, C::CHECK);
}

// ○ 11×11 (XP radio): ring xpFieldBorder, white inside; on = the green dot.
void radio(int x, int y, bool on) {
    if (!Display::clipHits(x, y, 11, 11)) return;
    tft.fillRect(x, y, 11, 11, C::WHITE);
    tft.drawFastHLine(x + 3, y, 5, C::FIELD_BORDER);
    tft.drawFastHLine(x + 3, y + 10, 5, C::FIELD_BORDER);
    for (int r = 1; r < 10; r++) {   // inset 2, 1, 0 ×5, 1, 2
        const int a = r == 1 || r == 9 ? 2 : r == 2 || r == 8 ? 1 : 0;
        tft.drawPixel(x + a, y + r, C::FIELD_BORDER);
        tft.drawPixel(x + 10 - a, y + r, C::FIELD_BORDER);
    }
    if (!on) return;
    tft.fillRect(x + 4, y + 4, 3, 3, C::CHECK);
    tft.drawFastHLine(x + 3, y + 5, 5, C::CHECK);
    tft.drawFastVLine(x + 5, y + 3, 5, C::CHECK);
}

bool dialogDirty(int p) {
    return p == XPCore::PROG_REGION ? dirtyRegion(s_state.rg, saved()) : dirtyCards(s_state.cd, saved());
}

void dialogButtons(int p) {
    const bool dirty = dialogDirty(p);
    const Rect o = okRect(), c = cancelRect(), a = applyRect();
    XP::pushButton(o.x, o.y, o.w, o.h, F_("OK"), s_hot == 0 ? XP::BTN_HOT : XP::BTN_UP);
    XP::pushButton(c.x, c.y, c.w, c.h, F_("Hủy"), s_hot == 1 ? XP::BTN_HOT : XP::BTN_UP);
    XP::pushButton(a.x, a.y, a.w, a.h, F_("Áp dụng"),
                   !dirty ? XP::BTN_DIM : s_hot == 2 ? XP::BTN_HOT : XP::BTN_UP);
}

// "14:32" / "2:32 CH" for the time now (Ví dụ, and the samples beside the choices).
void timeText(bool h24, char* out, size_t n) {
    time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    if (h24) snprintf_P(out, n, PSTR("%02d:%02d"), t.tm_hour, t.tm_min);
    else snprintf_P(out, n, PSTR("%d:%02d %s"), ClockFmt::displayHour(t.tm_hour, false), t.tm_min,
                    ClockFmt::ampm(t.tm_hour));
}

void paintRegionChoice() {
    const bool h24 = shownH24(s_state.rg, saved());
    radio(20, 52, h24);
    radio(20, 74, !h24);
}

void paintExample() {
    if (!Display::clipHits(14, 128, 212, 40)) return;
    tft.fillRect(14, 128, 212, 40, C::WHITE);
    char t[16], a[40];
    timeText(shownH24(s_state.rg, saved()), t, sizeof(t));
    snprintf_P(a, sizeof(a), PSTR("Giờ: %s"), t);
    text(a, 20, 135, C::BLACK, C::WHITE);
    time_t now = time(nullptr);
    struct tm tm;
    localtime_r(&now, &tm);
    snprintf_P(a, sizeof(a), PSTR("Ngày: %s %02d/%02d/%04d"), ClockFmt::weekdayTitle(tm.tm_wday), tm.tm_mday,
               tm.tm_mon + 1, tm.tm_year + 1900);
    text(a, 20, 151, C::BLACK, C::WHITE);
}

void paintChecks() {
    const Saved s = saved();
    checkBox(20, 50, shownPin(s_state.cd, s));
    checkBox(20, 82, shownList(s_state.cd, s));
    checkBox(20, 128, shownNight(s_state.cd, s));
}

}  // namespace

// ── channels ──

bool chCplEnabled(const ChannelCtx&) { return true; }

void chControlDraw(const ChannelCtx& ctx) {
    s_set = ctx.settings;
    if (!Display::repainting()) s_state = mainCpl();
    XP::window(F_("Cài đặt"), XPCore::ICON_CONTROL, true);
    if (Display::clipHits(2, 22, 236, 174)) tft.fillRect(2, 22, 236, 174, C::WHITE);
    for (int i = 0; i < itemCount(); i++) paintItem(i);
    char n[16];
    snprintf_P(n, sizeof(n), PSTR("%d đối tượng"), itemCount());
    statusCells(n, F_("Cài đặt"));
}

void chRegionDraw(const ChannelCtx& ctx) {
    s_set = ctx.settings;
    if (!Display::repainting()) s_state = mainCpl();
    XP::window(F_("Vùng và ngôn ngữ"), XPCore::ICON_GLOBE, false);
    page();
    XP::groupBox(12, 38, 216, 66, F_("Định dạng giờ"), C::WHITE);
    paintRegionChoice();
    char t[16];
    text(F_("24 giờ"), 38, 53, C::BLACK, C::WHITE);
    timeText(true, t, sizeof(t));
    text(t, 130, 53, C::LABEL, C::WHITE);
    text(F_("12 giờ SA / CH"), 38, 75, C::BLACK, C::WHITE);
    timeText(false, t, sizeof(t));
    text(t, 150, 89, C::LABEL, C::WHITE);
    XP::groupBox(12, 120, 216, 50, F_("Ví dụ"), C::WHITE);
    paintExample();
    dialogButtons(XPCore::PROG_REGION);
}

void chCardsDraw(const ChannelCtx& ctx) {
    s_set = ctx.settings;
    if (!Display::repainting()) s_state = mainCpl();
    XP::window(F_("Thẻ agent"), XPCore::ICON_CLAWD, false);
    page();
    XP::groupBox(12, 38, 216, 64, F_("Thẻ duyệt và câu hỏi"), C::WHITE);
    text(F_("Giữ màn tới khi trả lời"), 38, 51, C::BLACK, C::WHITE);
    text(F_("(không thì giữ 30 giây)"), 38, 65, C::LABEL, C::WHITE);
    text(F_("Hiện danh sách Agents"), 38, 83, C::BLACK, C::WHITE);
    XP::groupBox(12, 114, 216, 60, F_("Ban đêm"), C::WHITE);
    text(F_("Hiện thẻ duyệt, câu hỏi"), 38, 129, C::BLACK, C::WHITE);
    text(F_("Thẻ khẩn, lỗi luôn hiện."), 20, 153, C::LABEL, C::WHITE);
    paintChecks();
    dialogButtons(XPCore::PROG_AGENTCARDS);
}

// main.cpp changed the state of window [p] (on screen): only what changed repaints. False = the caller repaints
// the whole window.
bool chCplSet(int p, const Settings* set) {
    s_set = set;
    const State was = s_state;
    s_state = mainCpl();
    switch (p) {
        case XPCore::PROG_CONTROL:
            if (was.ctl != s_state.ctl) { paintItemLabel(was.ctl); paintItemLabel(s_state.ctl); }
            return true;
        case XPCore::PROG_REGION:
            paintRegionChoice();
            paintExample();
            dialogButtons(p);
            return true;
        case XPCore::PROG_AGENTCARDS:
            paintChecks();
            dialogButtons(p);
            return true;
        default:
            return false;
    }
}

// The mouse over a button of window [p]: XP's hot ring on it only. x < 0 = no cursor.
bool chCplPointer(int p, int x, int y) {
    int8_t hot = -1;
    if (x >= 0) {
        if (p == XPCore::PROG_REGION || p == XPCore::PROG_AGENTCARDS) {
            hot = hotButton(x, y, dialogDirty(p));
        }
    }
    if (hot == s_hot) return false;
    s_hot = hot;
    dialogButtons(p);
    return true;
}
