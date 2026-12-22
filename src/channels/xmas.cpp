#include <Arduino.h>   // first: PROGMEM must be the real one before xmas_bits.h
#include "xmas.h"
#include "xmas_core.h"
#include "xmas_bits.h"
#include "display.h"
#include "theme.h"
#include <time.h>

using namespace Theme::XP;

bool Xmas::on() {
    const time_t t = time(nullptr);
    struct tm tm;
    localtime_r(&t, &tm);
    return XmasCore::inSeason(t > 1000000000L, tm.tm_mon + 1, tm.tm_mday);
}

void Xmas::lights(int x0, int x1) {
    using namespace XmasCore;
    if (!Display::clipHits(x0, kY, x1 - x0, kH) || !on()) return;
    for (int x = x0; x < x1;) {
        const int y = wireY(x);
        int e = x + 1;
        while (e < x1 && wireY(e) == y) e++;
        tft.drawFastHLine(x, y, e - x, XMAS_WIRE);
        x = e;
    }
    for (int k = 0; k < kBulbs; k++) {
        const int x = bulbX(k);
        if (x + 3 <= x0 || x >= x1) continue;
        tft.fillRect(x, kCapY, 3, 1, XMAS_BULB_CAP);
        tft.fillRect(x, kGlassY, 3, 3, k % 3 == 0 ? XMAS_RED : k % 3 == 1 ? XMAS_GOLD : XMAS_BLUE);
    }
}

void Xmas::hat(Hat h, int dx, int dy) {
    using namespace XmasBits;
    if (!on()) return;
    const Run* r = h == HAT_TYPING ? kTyping : h == HAT_AWAKE ? kAwake : h == HAT_ASLEEP ? kAsleep
                 : h == HAT_TITLE ? kTitle : kTaskbar;
    const int n = h == HAT_TYPING ? kTypingN : h == HAT_AWAKE ? kAwakeN : h == HAT_ASLEEP ? kAsleepN
                : h == HAT_TITLE ? kTitleN : kTaskbarN;
    for (int i = 0; i < n; i++) {
        Run q;
        memcpy_P(&q, &r[i], sizeof(q));
        tft.fillRect(q.x + dx, q.y + dy, q.w, q.h,
                     q.c == 0 ? XMAS_RED : q.c == 1 ? XMAS_HAT_SHADE : q.c == 2 ? WHITE : XMAS_FUR_EDGE);
    }
}
