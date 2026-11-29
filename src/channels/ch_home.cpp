// Home — the XP desktop (P-2026-11-26.12, screen_specs §17 XP-Desktop, token
// themeXP.desktop, source/XP-Desktop.dc.html). Replaces the "Trang chủ" window.
//
// chHomeDraw  → wallpaper (user JPEG /wallpaper.jpg, else the fallback pixel
//               wallpaper), desktop icons + labels; seeds the cache.
// chHomeTick  → nothing moves (P-2026-11-26.18: labels are plain names;
//               P-2026-11-26.21: no tray balloon). The selection changing
//               repaints the desktop from main.cpp.
//
//   y 0..213   wallpaper 240×214 at (0, 0) — no window, no title bar
//   icons      P-2026-11-29.44 XP-DeskXP (XPCore::deskIcons): the system icons
//              Tài liệu của tôi · Máy tính · Nơi mạng 32×28 at (cx − 16, y), then
//              the shortcuts Claude (Clawd ×2 at (cx − 18, y + 1)) / Codex 32×23
//              with XP's shortcut arrow 9×9 at (icon left, y + 13 / 14); Thùng
//              rác in the corner. Columns cx 40 / 112, rows y 4 / 64 / 116 / 166.
//   labels     JBMono-11 white TC (cx, y + 31 system / + 24 others), black
//              shadow (+1, +1); > 10 letters → 2 lines 13 apart ("Tài liệu" /
//              "của tôi")
//   selected   (`sel`): Clawd xpSelectClawd, bitmaps xpSelectIcon on (x+y)-even
//              cells; the label white on xpSelect (7 × letters + 4 wide), no
//              shadow (P-2026-11-29.44 XPDeskXPSel).
//   (P-2026-11-26.21: no weather balloon — the Thời tiết window and the tray
//   icon say it.)
//   taskbar    main.cpp's; no button pressed (XPCore::buttonFor("Home")).

#include "channel.h"
#include "display.h"
#include "theme.h"
#include "config.h"
#include "weather.h"
#include "chrome.h"
#include "utf8.h"
#include "xp.h"
#include "trash.h"
#include "xp_icons.h"
#include "wallpaper.h"
#include "desk_wallpaper.h"
#include "desk_icons.h"
#include <time.h>
#include <math.h>

namespace {
using namespace Theme::XP;

constexpr int kLabels = XPCore::kDeskMax;    // icons on the desktop at most
constexpr int kLabelH = 16;                  // band y−1 .. y+14 (line box 13 + shadow + accents), one line
constexpr int kLineH = 13;                   // P-2026-11-29.44: a 2nd line 13 lower
constexpr int kLabelMaxW = 72;               // a column (72 apart)

// The icons of the current paint (seeded by draw()).
XPCore::DeskIcon s_icons[kLabels];
int s_iconN = 0;
int8_t s_sel = XPCore::PROG_NONE;

int labelY(int i) { return s_icons[i].y + XPCore::deskLabelDy(s_icons[i].prog); }
int labelLines(int i) { return XPCore::deskLabelLines(s_icons[i].prog); }

// Label band of a text tw px wide (+1 shadow, + the selection's 2 px each side), centred on the icon's column.
struct Band { int x, y, w, h; };
Band bandFor(int i, int tw) {
    int w = tw + 5;
    if (w > kLabelMaxW + 6) w = kLabelMaxW + 6;
    int x = s_icons[i].cx - w / 2;
    if (x < 0) x = 0;
    return {x, labelY(i) - 1, w, kLabelH + kLineH * (labelLines(i) - 1)};
}

// A 2-line label's break: the last space with ≤ 10 letters before it (as XP wraps under the icon); none → −1.
int breakAt(const char* t) {
    int brk = -1, letters = 0;
    for (int b = 0; t[b]; b++) {
        if (((uint8_t)t[b] & 0xC0) == 0x80) continue;   // UTF-8 continuation byte
        if (t[b] == ' ' && letters <= 10) brk = b;
        letters++;
    }
    return letters > 10 ? brk : -1;
}

// The capture the label text blends its anti-aliased edges against.
const Wallpaper::Cap* s_bg = nullptr;
uint16_t bgAt(uint16_t x, uint16_t y) {
    const Wallpaper::Cap* c = s_bg;
    if (c && c->buf && x >= c->x && y >= c->y && x < c->x + c->w && y < c->y + c->h)
        return c->buf[(y - c->y) * c->w + (x - c->x)];
    if (Wallpaper::mode() == Wallpaper::MODE_NONE) return Wallpaper::kNoneColor;
    return Wallpaper::jpeg() ? BLACK : Wallpaper::fallbackAt(x, y);
}
uint16_t shadowAt(uint16_t, uint16_t) { return BLACK; }

}  // namespace

// ── File-static cache so tick() can diff vs last paint ──
static char     s_label[kLabels][16];      // label as drawn ("Claude 100%")
static int16_t  s_labelW[kLabels];         // drawn band width (0 = none)

extern int8_t mainSelectedIcon();   // the app's selected desktop icon (Control::Windows::sel)

bool chHomeEnabled(const ChannelCtx& ctx) {
    return ctx.settings && ctx.settings->showHome
        && time(nullptr) > 1000000000L;
}

// ── Text of the moving parts ──

static void labelText(int i, const ChannelCtx&, char* out, size_t n) {
    // P-2026-11-26.18: the name only, as XP (no usage % on a desktop icon). If-chain: a switch's table sits in RAM.
    const int p = s_icons[i].prog;
    PGM_P t = PSTR("Thùng rác");
    if (p == XPCore::PROG_CLAUDE) t = PSTR("Claude");
    else if (p == XPCore::PROG_CODEX) t = PSTR("Codex");
    else if (p == XPCore::kDeskDocs) t = PSTR("Tài liệu của tôi");     // P-2026-11-29.44
    else if (p == XPCore::kDeskComputer) t = PSTR("Máy tính");
    else if (p == XPCore::kDeskNet) t = PSTR("Nơi mạng");
    strncpy_P(out, t, n);
    out[n - 1] = 0;
}

static bool selected(int i) { return s_sel != XPCore::PROG_NONE && s_icons[i].prog == s_sel; }

// ── Painting ──

// One line of a label over the band already holding the wallpaper (cap = its pixels); [sel] = on xpSelect.
static void drawLine(const char* text, int cx, int y, bool sel, const Wallpaper::Cap* cap) {
    if (sel) {
        tft.setTextColor(WHITE, SELECT);
        tft.drawString(text, cx, y);
        return;
    }
    s_bg = cap;
    tft.setCallback(bgAt);                   // shadow edges blend into the wallpaper
    tft.setTextColor(BLACK, WHITE);          // bg unused: the callback decides
    tft.drawString(text, cx + 1, y + 1);
    tft.setCallback(shadowAt);               // text edges blend into the shadow
    tft.setTextColor(WHITE, BLACK);
    tft.drawString(text, cx, y);
    tft.setCallback(nullptr);
    s_bg = nullptr;
}

// The label (1 or 2 lines). Selected (P-2026-11-29.44 XPDeskXPSel): xpSelect behind it, its widest line + 4, no
// shadow.
static void drawLabelText(int i, char* text, const Wallpaper::Cap* cap) {
    Display::useFont("JBMono-11");
    tft.setTextDatum(TC_DATUM);
    const int y = labelY(i), cx = s_icons[i].cx;
    const int brk = labelLines(i) > 1 ? breakAt(text) : -1;
    const char* second = nullptr;
    if (brk >= 0) { text[brk] = 0; second = text + brk + 1; }
    const bool sel = selected(i);
    if (sel) {
        int tw = tft.textWidth(text);
        if (second && tft.textWidth(second) > tw) tw = tft.textWidth(second);
        tft.fillRect(cx - tw / 2 - 2, y, tw + 4, kLineH * (second ? 2 : 1), SELECT);
    }
    drawLine(text, cx, y, sel, cap);
    if (second) drawLine(second, cx, y + kLineH, sel, cap);
    if (brk >= 0) text[brk] = ' ';
}

// The label's widest line.
static int measure(const char* text, int lines) {
    Display::useFont("JBMono-11");
    int w = tft.textWidth(text);
    const int brk = lines > 1 ? breakAt(text) : -1;
    if (brk >= 0) {
        char a[24];
        const int n = brk < (int)sizeof(a) - 1 ? brk : (int)sizeof(a) - 1;
        memcpy(a, text, n);
        a[n] = 0;
        w = tft.textWidth(a);
        const int w2 = tft.textWidth(text + brk + 1);
        if (w2 > w) w = w2;
    }
    return w > kLabelMaxW ? kLabelMaxW : w;
}


// An XP colour icon (P-2026-11-26.19, desk_icons.h) at real pixels; transparent cells keep the wallpaper.
// Selected: every colour → xpSelectIcon on the (x+y)-even cells (dither for XP's 50 % select tint).
template <typename Run>
static void drawRuns(const Run* runs, int n, const uint16_t* pal, int x0, int y0, bool sel) {
    for (int k = 0; k < n; k++) {
        Run r;
        memcpy_P(&r, &runs[k], sizeof(r));
        const int x = x0 + r.x, y = y0 + r.y;
        tft.fillRect(x, y, r.w, 1, pgm_read_word(&pal[r.c]));
        if (!sel) continue;
        for (int i = (x + y) & 1; i < r.w; i += 2) tft.drawPixel(x + i, y, SELECT_ICON);
    }
}

#define DESK_RUNS(NS, N, X, Y) drawRuns(NS::k##N##Runs, NS::k##N##RunCount, NS::k##N##Pal, (X), (Y), sel)

static void drawIcon(int i) {
    const XPCore::DeskIcon& ic = s_icons[i];
    const bool sel = selected(i);
    const int cx = ic.cx, y = ic.y, p = ic.prog;   // if-chain: a switch's jump table would sit in RAM
    if (p == XPCore::PROG_CLAUDE) {                // Clawd orange, black eyes; XP's shortcut arrow (P-2026-11-29.44)
        XP::drawIcon(XPCore::ICON_CLAWD, cx - 18, y + 1, 2, sel ? SELECT_CLAWD : Display::CLAWD_ORANGE);
        DESK_RUNS(XpIcons, Shortcut, cx - 18, y + 13);
    } else if (p == XPCore::PROG_CODEX) {          // Command Prompt + the arrow
        DESK_RUNS(DeskIcons, Codex, cx - 16, y);
        DESK_RUNS(XpIcons, Shortcut, cx - 16, y + 14);
    } else if (p == XPCore::kDeskDocs) {           // P-2026-11-29.44: My Documents, My Computer, My Network Places
        DESK_RUNS(XpIcons, DeskDocs, cx - 16, y);
    } else if (p == XPCore::kDeskComputer) {
        DESK_RUNS(XpIcons, DeskComputer, cx - 16, y);
    } else if (p == XPCore::kDeskNet) {
        DESK_RUNS(XpIcons, DeskNet, cx - 16, y);
    } else if (Trash::count()) {                   // Recycle Bin — P-2026-11-28.32: papers in it (XP-Desk-TrashFull)
        DESK_RUNS(XpIcons, TrashFull, cx - 16, y);
    } else {
        DESK_RUNS(DeskIcons, Trash, cx - 16, y);
    }
}

// ── Full repaint ──

void chHomeDraw(const ChannelCtx& ctx) {
    s_iconN = XPCore::deskIcons(ctx.settings->skillsOn.c_str(), s_icons);
    s_sel = mainSelectedIcon();
    // Label texts and bands first (the font is needed to measure them).
    char text[kLabels][24];
    Wallpaper::Cap caps[kLabels];
    for (int i = 0; i < s_iconN; i++) {
        labelText(i, ctx, text[i], sizeof(text[i]));
        Display::useFont("JBMono-11");
        if (labelLines(i) == 1) XP::fitText(text[i], kLabelMaxW);
        Band b = bandFor(i, measure(text[i], labelLines(i)));
        caps[i] = {(int16_t)b.x, (int16_t)b.y, (int16_t)b.w, (int16_t)b.h, nullptr};
        s_labelW[i] = (int16_t)b.w;
    }
    // One decode paints the whole wallpaper and keeps the four label bands
    // for the text's anti-aliasing (~2 KB each; a failed malloc just means
    // that label blends against black).
    // A clipped repaint (cursor moving) decodes only down to the clip and
    // keeps the bands of the labels it touches.
    int cx, cy, cw, ch;
    Display::clipRect(cx, cy, cw, ch);
    auto touches = [&](const Wallpaper::Cap& c) {
        return c.x < cx + cw && cx < c.x + c.w && c.y < cy + ch && cy < c.y + c.h;
    };
    // Only a JPEG wallpaper needs the bands kept: the fallback / plain colour is computed per pixel (bgAt), so
    // no heap is taken for them (P-2026-11-29.44: 6 labels, one of 2 lines).
    const bool jpeg = Wallpaper::jpeg();
    if (jpeg) Display::releaseFont();
    for (int i = 0; i < s_iconN; i++)
        if (jpeg && touches(caps[i])) caps[i].buf = (uint16_t*)malloc((size_t)caps[i].w * caps[i].h * 2);
    Wallpaper::paint(cx, cy, cw, ch, caps, s_iconN);

    for (int i = 0; i < s_iconN; i++) {
        drawIcon(i);
        drawLabelText(i, text[i], caps[i].buf ? &caps[i] : nullptr);
        free(caps[i].buf);
        labelText(i, ctx, s_label[i], sizeof(s_label[i]));
    }
}

// ── Tick: 5 Hz, region-only repaints ──

void chHomeTick(const ChannelCtx&) {}   // nothing on the desktop changes by itself
