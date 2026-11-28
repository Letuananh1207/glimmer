// Cài đặt (XP Control Panel), Thêm / gỡ chương trình (Add or Remove Programs), Vùng và ngôn ngữ, Thẻ agent —
// P-2026-11-29.34, screen_specs §17 XP-AddRemove / XP-Control / XP-Region / XP-AgentCards. System programs: Start's
// right column (Cài đặt, Thêm / gỡ) and the Control Panel's icons open them. The device works the clicks out
// (cpl_core.h, main.cpp); this file only draws, and repaints only what changed (chCplSet) / the button under the
// mouse (chCplPointer).
//
//   Thêm / gỡ   left bar (2, 22, 46×192) #6375D6: Đã cài / Thêm; list (48, 22, 190×192) white, the selected pack
//               opened (xpSelect) with its description and Gỡ / Thêm; the "Gỡ chương trình" box (18, 60, 204×110)
//   Cài đặt     white body, grid 3 × 76×78 from (6, 28): 32-px icons (16-px ones ×2), labels; status bar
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

constexpr uint16_t kBar = 0x63BA, kBarHi = 0x8D1D, kTabLit = 0xBE5E, kNote = 0xDF3F;   // #6375D6 #8DA0EE #B9C8F5 #DCE6F8

struct P { char b[40]; explicit P(PGM_P s) { strncpy_P(b, s, sizeof(b)); b[sizeof(b) - 1] = 0; } };
#define F_(s) (P(PSTR(s)).b)

State s_state;                 // on screen
const Settings* s_set = nullptr;
int8_t s_hot = -1;             // Thêm / gỡ: 0 the row's button, 1 Có, 2 Không; dialogs: 0 OK, 1 Hủy, 2 Áp dụng

const char* skillsOn() { return s_set ? s_set->skillsOn.c_str() : Skill::kDefaultOn; }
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

// ── the packs ──
const char kAgent[] PROGMEM = "Agent";
const char kPhoto[] PROGMEM = "Ảnh";
const char kWeather[] PROGMEM = "Thời tiết";
const char kClock[] PROGMEM = "Đồng hồ";
const char kFun[] PROGMEM = "Giải trí";
const char* const kPack[Skill::kCount] PROGMEM = {kAgent, kPhoto, kWeather, kClock, kFun};
const char kD0a[] PROGMEM = "Claude, Codex, AI,";
const char kD0b[] PROGMEM = "Xu hướng, Agents";
const char kD1[] PROGMEM = "Ảnh, hình nền";
const char kD2[] PROGMEM = "Thời tiết, Dự báo";
const char kD3[] PROGMEM = "Ngày và giờ";
const char kD4a[] PROGMEM = "Dò mìn,";
const char kD4b[] PROGMEM = "Máy tính bỏ túi";

void packName(int i, char* out, size_t n) {
    strncpy_P(out, (PGM_P)pgm_read_ptr(&kPack[i]), n);
    out[n - 1] = 0;
}
PGM_P packDesc(int i, int line) {
    switch (i) {
        case 0: return line ? kD0b : kD0a;
        case 1: return kD1;
        case 2: return kD2;
        case 3: return kD3;
        default: return line ? kD4b : kD4a;
    }
}
// The pack's 16-px icon (Start's), each pixel [s] px; (x, y) = its 16×16 box.
void packIcon(int i, int x, int y, int s) {
    switch (i) {
        case 0: XP::drawIcon(XPCore::ICON_CLAWD, x - 1 * s, y + 3 * s, s, Display::CLAWD_ORANGE); break;
        case 1: RUNS(StartIcons, Photo, x, y + s, s); break;
        case 2: RUNS(StartIcons, Weather, x, y, s); break;
        case 3: RUNS(StartIcons, Clock, x, y, s); break;
        default: XP::drawColorIcon(XPCore::ICON_CALC, x, y, s); break;   // Giải trí = Máy tính bỏ túi (design)
    }
}

// ── Thêm / gỡ chương trình ──

void paintBar() {
    if (!Display::clipHits(2, 22, 46, 192)) return;
    tft.fillRect(2, 22, 46, 192, kBar);
    tft.drawFastHLine(2, 22, 46, kBarHi);
    for (int t = 0; t < 2; t++) {
        const int y = 26 + 54 * t;
        const bool on = s_state.ar.tab == t;
        if (on) {
            tft.fillRect(5, y, 40, 48, kBarHi);
            tft.fillRect(6, y + 1, 38, 46, kTabLit);
        }
        if (t == 0) XP::drawColorIcon(XPCore::ICON_ADDREMOVE, 9, 28, 2);
        else XP::folderIcon(9, 82, 2);
        text(t ? F_("Thêm") : F_("Đã cài"), 25, 62 + 54 * t, on ? C::BLACK : C::WHITE, on ? kTabLit : kBar, TC_DATUM);
    }
}

XP::BtnLook rowButtonLook() {
    if (lastOne(skillsOn(), s_state.ar.tab)) return XP::BTN_DIM;
    return s_hot == 0 ? XP::BTN_HOT : XP::BTN_UP;
}

void paintRowButton() {
    const Rect b = rowButton(skillsOn(), s_state.ar);
    if (!b.w) return;
    XP::pushButton(b.x, b.y, b.w, b.h, s_state.ar.tab ? F_("Thêm") : F_("Gỡ"), rowButtonLook());
}

void paintList() {
    if (!Display::clipHits(48, 22, 190, 192)) return;
    const char* on = skillsOn();
    const AddRemove& v = s_state.ar;
    tft.fillRect(48, 22, 190, 192, C::WHITE);
    text(v.tab ? F_("Chưa cài (chọn để thêm):") : F_("Chương trình đang cài:"), 54, 27, C::LABEL, C::WHITE);
    int8_t r[Skill::kCount];
    const int n = rows(on, v.tab, r);
    char name[16];
    for (int i = 0; i < n; i++) {
        const int y = rowY(on, v, i), h = rowH(on, v, i, r[i]);
        if (!Display::clipHits(50, y, 186, h)) continue;
        packName(r[i], name, sizeof(name));
        if (i != v.sel) {
            packIcon(r[i], 54, y + 2, 1);
            text(name, 74, y + 4, C::BLACK, C::WHITE);
            continue;
        }
        tft.fillRect(50, y, 186, h, C::SELECT);
        packIcon(r[i], 54, y + 3, 1);
        text(name, 74, y + 3, C::WHITE, C::SELECT, TL_DATUM, "JBMono-12B");
        const int d = descLines(r[i]);
        char line[32];
        for (int k = 0; k < d; k++) {
            strncpy_P(line, packDesc(r[i], k), sizeof(line)); line[sizeof(line) - 1] = 0;
            text(line, 74, y + 21 + 13 * k, C::WHITE, C::SELECT);
        }
        if (lastOne(on, v.tab)) {   // R-SK-1
            text(F_("Cần giữ ít nhất"), 74, y + 21 + 13 * d, kNote, C::SELECT);
            text(F_("một chương trình."), 74, y + 34 + 13 * d, kNote, C::SELECT);
        }
        paintRowButton();
    }
}

void confirmButtons() {
    const Rect y = yesRect(), n = noRect();
    XP::pushButton(y.x, y.y, y.w, y.h, F_("Có"), XP::BTN_HOT);   // the default button
    XP::pushButton(n.x, n.y, n.w, n.h, F_("Không"), s_hot == 2 ? XP::BTN_HOT : XP::BTN_UP);
}

void confirmBox() {
    if (!Display::clipHits(18, 60, 204, 110)) return;
    tft.fillRect(18, 60, 204, 110, C::FRAME);
    static const uint16_t kBand[4] = {0x3CBF, 0x2C1E, 0x1B5D, 0x0ADB};
    for (int i = 0; i < 4; i++) tft.fillRect(18, 60 + 5 * i, 204, 5, kBand[i]);
    tft.fillRect(20, 80, 200, 88, C::BODY);
    text(F_("Gỡ chương trình"), 24, 63, C::WHITE, kBand[1], TL_DATUM, "JBMono-12B");
    tft.fillRect(204, 63, 14, 14, C::CLOSE);
    for (int i = 0; i < 8; i++) {
        tft.drawPixel(207 + i, 66 + i, C::WHITE);
        tft.drawPixel(214 - i, 66 + i, C::WHITE);
    }
    int8_t r[Skill::kCount];
    const int n = rows(skillsOn(), s_state.ar.tab, r);
    const int pack = s_state.ar.sel >= 0 && s_state.ar.sel < n ? r[s_state.ar.sel] : 0;
    packIcon(pack, 28, 90, 2);
    char name[16], a[32];
    packName(pack, name, sizeof(name));
    snprintf_P(a, sizeof(a), PSTR("Gỡ %s?"), name);
    text(a, 68, 89, C::BLACK, C::BODY);
    text(F_("Cửa sổ và khay của"), 68, 103, C::BLACK, C::BODY);
    text(F_("nó sẽ đóng."), 68, 117, C::BLACK, C::BODY);
    confirmButtons();
}

// ── Cài đặt (Control Panel) ──

const char kI0[] PROGMEM = "Hiển thị";
const char kI1[] PROGMEM = "Ngày và giờ";
const char kI2[] PROGMEM = "Thêm / gỡ";
const char kI3[] PROGMEM = "Vùng";
const char kI4[] PROGMEM = "Thẻ agent";
const char* const kItem[IT_COUNT] PROGMEM = {kI0, kI1, kI2, kI3, kI4};

void paintItemLabel(int i) {
    if (i < 0 || i >= IT_COUNT) return;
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
        case IT_ADDREMOVE: XP::drawColorIcon(XPCore::ICON_ADDREMOVE, c.x + 22, c.y + 4, 2); break;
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

void chAddRemoveDraw(const ChannelCtx& ctx) {
    s_set = ctx.settings;
    if (!Display::repainting()) s_state = mainCpl();
    XP::window(F_("Thêm / gỡ chương trình"), XPCore::ICON_ADDREMOVE, false);
    paintBar();
    paintList();
    if (s_state.ar.confirm) confirmBox();
}

void chControlDraw(const ChannelCtx& ctx) {
    s_set = ctx.settings;
    if (!Display::repainting()) s_state = mainCpl();
    XP::window(F_("Cài đặt"), XPCore::ICON_CONTROL, true);
    if (Display::clipHits(2, 22, 236, 174)) tft.fillRect(2, 22, 236, 174, C::WHITE);
    for (int i = 0; i < IT_COUNT; i++) paintItem(i);
    statusCells(F_("5 đối tượng"), F_("Cài đặt"));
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
// the whole window (a tab, the confirm box opening / closing).
bool chCplSet(int p, const Settings* set) {
    s_set = set;
    const State was = s_state;
    s_state = mainCpl();
    switch (p) {
        case XPCore::PROG_ADDREMOVE:
            if (was.ar.tab != s_state.ar.tab || was.ar.confirm != s_state.ar.confirm) return false;
            if (was.ar.sel != s_state.ar.sel) { s_hot = -1; paintList(); }
            return true;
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
        if (p == XPCore::PROG_ADDREMOVE) {
            if (s_state.ar.confirm) hot = in(yesRect(), x, y) ? 1 : in(noRect(), x, y) ? 2 : -1;
            else {
                const Rect b = rowButton(skillsOn(), s_state.ar);
                hot = b.w && in(b, x, y) && !lastOne(skillsOn(), s_state.ar.tab) ? 0 : -1;
            }
        } else if (p == XPCore::PROG_REGION || p == XPCore::PROG_AGENTCARDS) {
            hot = hotButton(x, y, dialogDirty(p));
        }
    }
    if (hot == s_hot) return false;
    s_hot = hot;
    if (p == XPCore::PROG_ADDREMOVE) {
        if (s_state.ar.confirm) confirmButtons();
        else paintRowButton();
    } else {
        dialogButtons(p);
    }
    return true;
}
