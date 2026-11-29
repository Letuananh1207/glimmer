#pragma once
// XP's About box (P-2026-11-29.38, screen_specs §17 XP-About, sources XP-About-Calc / XP-About-Explorer.dc.html):
// Trợ giúp › Giới thiệu <tên> of every program with a menu bar. One box for all (XP's ShellAbout), a dialog of the
// window on screen: drawn by main.cpp over that window (after its draw(), under a menu), no taskbar button, the window
// under it does not take clicks (only OK / ×) and its tick() waits. The numbers are read when it opens.
//
//   frame   (8, 26, 224×184) xpFrame; title 20 = 4 bands of 5; "Giới thiệu <tên>" 12B white (14, 29); × (214, 29)
//   banner  (10, 48, 220×44) xpWelcome: the log-on logo (flag ×2, Window xp) at (14, 48), "glimmer" 16B (124, 60);
//           orange rule (10, 92, 220×2)
//   program icon 16 ×2 (16, 100); name 12B (56, 100); Phiên bản / Máy / ESP8266 · 160 MHz 11 (56, 114 / 127 / 140)
//   rule    (14, 154, 212) #ACA899 + white y 155; Bộ nhớ trống (14, 158), Flash trống (14, 171), Đã chạy (14, 190) dim
//   OK      (166, 186, 56×21), the default button
#include <stdint.h>

namespace XPAbout {

struct Info {
    int8_t prog = -1;              // the window it belongs to (XPCore::Prog), −1 = none
    uint16_t heapKB = 0;           // free heap when it opened
    uint32_t fsFree = 0, fsTotal = 0;
    uint32_t upMin = 0;            // minutes since boot
};

void draw(const Info& i);

}  // namespace XPAbout
