// XP's About box — see xp_about.h.

#include "xp_about.h"
#include "display.h"
#include "theme.h"
#include "xp.h"
#include "xp_core.h"
#include "xp_menu.h"
#include "perf_core.h"
#include "host.h"

namespace C = Theme::XP;

namespace {

struct P { char b[40]; explicit P(PGM_P s) { strncpy_P(b, s, sizeof(b)); b[sizeof(b) - 1] = 0; } };
#define F_(s) (P(PSTR(s)).b)

void text(const char* t, int x, int y, uint16_t fg, uint16_t bg, const char* font = "JBMono-11") {
    Display::useFont(font);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(fg, bg);
    tft.drawString(t, x, y);
}

constexpr uint16_t kBand[4] = {0x3CBF, 0x2C1E, 0x1B5D, 0x0ADB};   // #3D95FF #2B80F5 #1C6BE8 #0F5BDC

// The program's own name on the box (the title keeps XP-Drop's short one: "Giới thiệu Quản lý tác vụ").
PGM_P progName(int p) {
    if (p == XPCore::PROG_TASKMGR) return PSTR("Trình quản lý tác vụ");
    return XPMenu::aboutName(p);
}

}  // namespace

namespace XPAbout {

void draw(const Info& in) {
    if (in.prog < 0 || !Display::clipHits(8, 26, 224, 184)) return;
    char a[48], n[32];
    strncpy_P(n, XPMenu::aboutName(in.prog), sizeof(n));
    n[sizeof(n) - 1] = 0;
    tft.fillRect(8, 26, 224, 184, C::FRAME);
    for (int i = 0; i < 4; i++) tft.fillRect(8, 26 + 5 * i, 224, 5, kBand[i]);
    tft.fillRect(10, 46, 220, 162, C::BODY);
    snprintf_P(a, sizeof(a), PSTR("Giới thiệu %s"), n);
    text(a, 14, 29, C::WHITE, kBand[1], "JBMono-12B");   // anti-aliased on the middle band (no read-back)
    tft.fillRect(214, 29, 14, 14, C::CLOSE);
    for (int i = 0; i < 8; i++) {
        tft.drawPixel(217 + i, 32 + i, C::WHITE);
        tft.drawPixel(224 - i, 32 + i, C::WHITE);
    }
    if (Display::clipHits(10, 48, 220, 46)) {
        tft.fillRect(10, 48, 220, 44, C::WELCOME);
        Display::drawLogo(14, 48);
        text(F_("glimmer"), 124, 60, C::WHITE, C::WELCOME, "JBMono-16B");
        tft.fillRect(10, 92, 220, 2, C::WELCOME_ORANGE);
    }
    const XPCore::WinFrame f = XPCore::frameOf(XPCore::progName(in.prog));
    XP::drawColorIcon(in.prog == XPCore::PROG_EXPLORER ? XPCore::ICON_COMPUTER : f.icon, 16, 100, 2);
    strncpy_P(n, progName(in.prog), sizeof(n));
    n[sizeof(n) - 1] = 0;
    text(n, 56, 100, C::BLACK, C::BODY, "JBMono-12B");
    char v[16];
    strncpy(v, FW_VERSION, sizeof(v));
    v[sizeof(v) - 1] = 0;
    if (char* dash = strchr(v, '-')) *dash = 0;   // "0.23.0-glimmer" → "0.23.0"
    snprintf_P(a, sizeof(a), PSTR("Phiên bản %s"), v);
    text(a, 56, 114, C::BLACK, C::BODY);
    snprintf_P(a, sizeof(a), PSTR("Máy %s"), deviceHost());
    text(a, 56, 127, C::BLACK, C::BODY);
    text(F_("ESP8266 \xC2\xB7 160 MHz"), 56, 140, C::BLACK, C::BODY);
    tft.drawFastHLine(14, 154, 212, C::MENU_BORDER);
    tft.drawFastHLine(14, 155, 212, C::WHITE);
    snprintf_P(a, sizeof(a), PSTR("Bộ nhớ trống: %u KB / 80 KB"), (unsigned)in.heapKB);
    text(a, 14, 158, C::BLACK, C::BODY);
    snprintf_P(a, sizeof(a), PSTR("Flash trống: %lu KB / %lu MB"), (unsigned long)(in.fsFree / 1024),
               (unsigned long)((in.fsTotal + 524288UL) / 1048576UL));
    text(a, 14, 171, C::BLACK, C::BODY);
    char up[20];
    Perf::uptime(in.upMin, up, sizeof(up));
    snprintf_P(a, sizeof(a), PSTR("Đã chạy: %s"), up);
    text(a, 14, 190, C::LABEL, C::BODY);
    XP::pushButton(166, 186, 56, 21, F_("OK"), XP::BTN_HOT);   // the default button (XP's orange ring)
}

}  // namespace XPAbout
