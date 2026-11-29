// Trạng thái kết nối — XP's "Wireless Network Connection Status" (P-2026-11-29.44, screen_specs §17 XP-DeskXP,
// source/XP-Net-Status|XP-Net-Support.dc.html, token themeXP.desktopXP.netStatus). A system program: one window,
// opened from Explorer › Kết nối mạng (Nơi mạng on the desktop).
//
//   tabs        Chung (43) · Hỗ trợ (50) at (6, 26); page (6, 41, 228×140)
//   Chung       groupbox Kết nối (12, 54, 216×96): labels TL x 20 / values TR x 220, y 67 + 14k — Trạng thái · Mạng ·
//               Thời gian (since the link came up, repainted every second) · Kênh; Tín hiệu (20, 127) + 5 bars at
//               x 192 (green #21A121 / grey #C0C0C0); Thuộc tính (12, 158, 82) · Tắt (100, 158, 56) dim
//   Hỗ trợ      groupbox Trạng thái kết nối (12, 54, 216×98): Kiểu địa chỉ DHCP · Địa chỉ IP · Mặt nạ · Cổng · Tên máy;
//               Chi tiết... (12, 158, 82) dim · Sửa chữa (146, 158, 82) = the Wi-Fi reconnects in place
//   Đóng        (166, 187, 63)
//
// tick(): the time cell once a second; the rows again when the link comes / goes or the bars change.

#include "channel.h"
#include "display.h"
#include "theme.h"
#include "utf8.h"
#include "xp.h"
#include "xp_core.h"
#include "netstat_core.h"
#include "host.h"
#include <ESP8266WiFi.h>

namespace C = Theme::XP;
using namespace NetStat;

extern const NetStat::View& mainNetStat();
extern uint32_t mainWifiSince();   // millis() the link came up, 0 = not connected

namespace {

constexpr uint16_t kBarOn = 0x2504, kBarOff = 0xC618;   // #21A121 #C0C0C0

View     s_view{};
int8_t   s_on = -1, s_bars = -1;      // what the rows show (−1 = not drawn)
int32_t  s_secs = -1;

struct P { char b[40]; explicit P(PGM_P s) { strncpy_P(b, s, sizeof(b)); b[sizeof(b) - 1] = 0; } };
#define F_(s) (P(PSTR(s)).b)

void text(const char* t, int x, int y, uint8_t datum = TL_DATUM, uint16_t fg = C::BLACK) {
    Display::useFont("JBMono-11");
    tft.setTextDatum(datum);
    tft.setTextColor(fg, C::WHITE);
    tft.drawString(t, x, y);
}

bool connected() { return WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress(0U); }

// A value right-aligned at x 220 on row k, its band cleared first (x 120…220).
void value(int k, const char* t) {
    const int y = 67 + 14 * k;
    if (!Display::clipHits(120, y, 101, 13)) return;
    tft.fillRect(120, y, 101, 13, C::WHITE);
    text(t, 220, y, TR_DATUM);
}

void timeCell() {
    char b[16];
    const uint32_t since = mainWifiSince();
    if (since) elapsedText((millis() - since) / 1000, b, sizeof(b));
    else strcpy_P(b, PSTR("--:--:--"));
    value(2, b);
}

void signalBars() {
    if (!Display::clipHits(192, 122, 28, 16)) return;
    for (int k = 0; k < 5; k++) {
        const Rect r = barRect(k);
        tft.fillRect(r.x, r.y, r.w, r.h, k < s_bars ? kBarOn : kBarOff);
    }
}

void general() {
    if (Display::clipHits(12, 48, 216, 104)) {
        XP::groupBox(12, 54, 216, 96, F_("Kết nối"), C::WHITE);
        text(F_("Trạng thái:"), 20, 67);
        text(F_("Mạng:"), 20, 81);
        text(F_("Thời gian:"), 20, 95);
        text(F_("Kênh:"), 20, 109);
        text(F_("Tín hiệu:"), 20, 127);
    }
    value(0, s_on ? F_("Đã kết nối") : F_("Chưa kết nối"));
    char b[34];
    Utf8::copy(b, sizeof(b), s_on ? WiFi.SSID().c_str() : "");
    Display::useFont("JBMono-11");
    XP::fitText(b, 100);
    value(1, b);
    timeCell();
    if (s_on) snprintf_P(b, sizeof(b), PSTR("%d"), WiFi.channel());
    else b[0] = 0;
    value(3, b);
    signalBars();
    XP::pushButton(kProps().x, kProps().y, kProps().w, kProps().h, F_("Thuộc tính"), XP::BTN_DIM);
    XP::pushButton(kOff().x, kOff().y, kOff().w, kOff().h, F_("Tắt"), XP::BTN_DIM);
}

void repairButton() {
    XP::pushButton(kRepair().x, kRepair().y, kRepair().w, kRepair().h, F_("Sửa chữa"),
                   s_view.hot == HIT_REPAIR ? XP::BTN_HOT : XP::BTN_UP);
}

void support() {
    if (Display::clipHits(12, 48, 216, 106)) {
        XP::groupBox(12, 54, 216, 98, F_("Trạng thái kết nối"), C::WHITE);
        text(F_("Kiểu địa chỉ:"), 20, 67);
        text(F_("Địa chỉ IP:"), 20, 81);
        text(F_("Mặt nạ:"), 20, 95);
        text(F_("Cổng:"), 20, 109);
        text(F_("Tên máy:"), 20, 123);
    }
    char b[20];
    value(0, F_("DHCP"));
    ipText(s_on ? (uint32_t)WiFi.localIP() : 0, b, sizeof(b));
    value(1, b);
    ipText(s_on ? (uint32_t)WiFi.subnetMask() : 0, b, sizeof(b));
    value(2, b);
    ipText(s_on ? (uint32_t)WiFi.gatewayIP() : 0, b, sizeof(b));
    value(3, b);
    value(4, deviceHost());
    XP::pushButton(kDetails().x, kDetails().y, kDetails().w, kDetails().h, F_("Chi tiết..."), XP::BTN_DIM);
    repairButton();
}

void closeButton() {
    XP::pushButton(kClose().x, kClose().y, kClose().w, kClose().h, F_("Đóng"), s_view.hot == HIT_CLOSE ? XP::BTN_HOT : XP::BTN_UP);
}

void page() {
    if (s_view.tab == TAB_SUPPORT) support();
    else general();
}

}  // namespace

bool chNetStatEnabled(const ChannelCtx&) { return true; }

void chNetStatDraw(const ChannelCtx&) {
    if (!Display::repainting()) {
        const int8_t hot = s_view.hot;
        s_view = mainNetStat();
        s_view.hot = hot;
        if (s_view.tab >= TAB_COUNT) s_view.tab = TAB_GENERAL;
        s_on = connected();
        s_bars = (int8_t)bars(WiFi.RSSI(), s_on);
        s_secs = mainWifiSince() ? (int32_t)((millis() - mainWifiSince()) / 1000) : -1;
    }
    XP::window(F_("Trạng thái kết nối"), XPCore::ICON_NET, false);
    char a[8], b[12];
    strcpy_P(a, PSTR("Chung"));
    strcpy_P(b, PSTR("Hỗ trợ"));
    const char* labels[2] = {a, b};
    XP::tabs(labels, 2, s_view.tab, 140, 8);
    page();
    closeButton();
}

// 5 Hz: the link came / went or the bars moved → the rows; else the time once a second (Chung only).
void chNetStatTick(const ChannelCtx&) {
    const int8_t on = connected();
    const int8_t nb = (int8_t)bars(WiFi.RSSI(), on);
    if (on != s_on || nb != s_bars) {
        s_on = on;
        s_bars = nb;
        page();
        return;
    }
    if (s_view.tab != TAB_GENERAL) return;
    const int32_t secs = mainWifiSince() ? (int32_t)((millis() - mainWifiSince()) / 1000) : -1;
    if (secs == s_secs) return;
    s_secs = secs;
    timeCell();
}

// The mouse over Đóng / Sửa chữa: XP's hot ring. True = something repainted.
bool chNetStatPointer(int x, int y) {
    int8_t hot = -1;
    if (x >= 0) {
        if (in(kClose(), x, y)) hot = HIT_CLOSE;
        else if (s_view.tab == TAB_SUPPORT && in(kRepair(), x, y)) hot = HIT_REPAIR;
    }
    if (hot == s_view.hot) return false;
    s_view.hot = hot;
    closeButton();
    if (s_view.tab == TAB_SUPPORT) repairButton();
    return true;
}
