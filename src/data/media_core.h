#pragma once
// Windows Media Player (P-2026-11-29.46, screen_specs §17 XP-WMP, source/XP-WMP-*.dc.html, token themeXP.mediaPlayer).
// Pure, host-tested; drawn by ch_media.cpp, kept by main.cpp (on the heap only while the window is open).
//
// The videos live on the phone (the app's library, like the photos — the same server, R-AK-*). The app decodes the
// video, plays its sound on the phone's speaker and is the clock; the device asks it for the frame of "now" and draws
// it. Over plain HTTP on the home network (the photo source's host / port / key, POST /api/photos/source):
//
//   GET /v/<key>/list                    200 text/plain, one video a line: "<id>\t<seconds>\t<title>" (≤ 16 lines)
//   GET /v/<key>/frame                   200 = baseline JPEG 160×120 ≤ 10 KB of the moment; 204 = none yet (buffering)
//        headers X-State (play | pause | stop | buffer | end | error), X-Id, X-Pos / X-Dur (ms), X-Buffer (0–100)
//   GET /v/<key>/cmd?do=<what>[&id=][&pos=][&v=][&on=]   200 = done: play (id), pause, resume, stop, seek (pos ms),
//        vol (v 0–100), mute (on 0 / 1), loop (on 0 / 1)
//
// A failed ask (the app away / another Wi-Fi) → XP's "Không kết nối được thư viện trên điện thoại" box.
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

namespace MediaCore {

constexpr int kMaxItems = 16, kTitleMax = 40;
constexpr int kFrameW = 160, kFrameH = 120, kFrameX = 4, kFrameY = 42;
constexpr int kFullX = 0, kFullY = 30, kFullW = 240, kFullH = 180;   // ×1.5
constexpr size_t kMaxFrameBytes = 10240;
constexpr uint32_t kFrameMs = 100;          // ~10 frames a second when the app keeps up
constexpr uint32_t kFullBarMs = 3000;       // the full-screen bar hides 3 s after the mouse rests
constexpr uint32_t kSeekStepMs = 10000;     // ← → (XP's Ctrl+Shift+F / B is 10 s too)
constexpr int kVolStep = 10;

enum Pane : uint8_t { PANE_LIBRARY, PANE_NOW };
enum Play : uint8_t { ST_STOPPED, ST_PLAYING, ST_PAUSED, ST_BUFFER, ST_ENDED, ST_ERROR };
enum Box : uint8_t { BOX_NONE, BOX_NOPHONE, BOX_ERROR };

struct Item { uint16_t id; uint16_t secs; char title[kTitleMax]; };

struct State {
    Item items[kMaxItems];
    uint8_t n;
    bool listed;           // the list came from the app
    int8_t sel;            // the row chosen (library / playlist)
    int8_t cur;            // the video playing (index), −1 none
    uint8_t pane;
    uint8_t play;          // Play
    uint8_t buffer;        // Đang đệm: N%
    uint32_t posMs, durMs;
    uint8_t vol;           // 0–100
    bool mute, loop;
    uint8_t box;
    uint8_t top;           // library: first row shown
    int8_t hot;            // the control under the mouse (Hit), −1
    bool full;             // full screen
    bool hasFrame;         // a frame was drawn (the stopped / paused picture)
};

inline void reset(State& s) {
    memset(&s, 0, sizeof(s));
    s.sel = 0;
    s.cur = -1;
    s.vol = 80;
    s.hot = -1;
}

// ── the list from the app ──
inline int parseList(State& s, const char* text) {
    s.n = 0;
    while (text && *text && s.n < kMaxItems) {
        const char* e = strchr(text, '\n');
        const size_t len = e ? (size_t)(e - text) : strlen(text);
        char line[64];
        const size_t k = len < sizeof(line) - 1 ? len : sizeof(line) - 1;
        memcpy(line, text, k);
        line[k] = 0;
        if (k && line[k - 1] == '\r') line[k - 1] = 0;
        char* t1 = strchr(line, '\t');
        char* t2 = t1 ? strchr(t1 + 1, '\t') : nullptr;
        if (t1 && t2) {
            Item& it = s.items[s.n];
            it.id = (uint16_t)strtoul(line, nullptr, 10);
            it.secs = (uint16_t)strtoul(t1 + 1, nullptr, 10);
            const size_t tl = strlen(t2 + 1) < sizeof(it.title) - 1 ? strlen(t2 + 1) : sizeof(it.title) - 1;
            memcpy(it.title, t2 + 1, tl);
            it.title[tl] = 0;
            // never a letter cut in two
            size_t l = strlen(it.title);
            if (l == sizeof(it.title) - 1) {
                size_t lead = l - 1;
                while (lead > 0 && ((uint8_t)it.title[lead] & 0xC0) == 0x80) lead--;
                const uint8_t b = (uint8_t)it.title[lead];
                const size_t want = b < 0x80 ? 1 : (b & 0xE0) == 0xC0 ? 2 : (b & 0xF0) == 0xE0 ? 3 : 4;
                if (l - lead < want) it.title[lead] = 0;
            }
            if (it.id) s.n++;
        }
        if (!e) break;
        text = e + 1;
    }
    s.listed = true;
    if (s.sel >= s.n) s.sel = s.n ? 0 : -1;
    return s.n;
}
inline int indexOf(const State& s, uint16_t id) {
    for (int i = 0; i < s.n; i++) if (s.items[i].id == id) return i;
    return -1;
}

// ── the frame's headers ──
// (No string literals here or below: on the ESP8266 each would sit in RAM in every file that uses it.)
inline uint8_t stateOf(const char* v) {
    if (!v || !*v) return ST_STOPPED;
    const char a = v[0], b = v[1];
    if (a == 'p' && b == 'l') return ST_PLAYING;   // play
    if (a == 'p' && b == 'a') return ST_PAUSED;    // pause
    if (a == 'b') return ST_BUFFER;                // buffer
    if (a == 'e' && b == 'n') return ST_ENDED;     // end
    if (a == 'e' && b == 'r') return ST_ERROR;     // error
    return ST_STOPPED;                             // stop
}
inline bool active(const State& s) { return s.play == ST_PLAYING || s.play == ST_BUFFER; }

// "01:23" / "1:02:03" (≥ 1 hour).
inline size_t two(char* o, uint32_t v) { o[0] = (char)('0' + v / 10 % 10); o[1] = (char)('0' + v % 10); return 2; }
inline void clock(uint32_t ms, char* out, size_t n) {
    char b[16];
    size_t k = 0;
    const uint32_t t = ms / 1000;
    if (t >= 3600) {
        uint32_t h = t / 3600;
        char d[6];
        int m = 0;
        do { d[m++] = (char)('0' + h % 10); h /= 10; } while (h && m < 5);
        while (m) b[k++] = d[--m];
        b[k++] = ':';
        k += two(b + k, t / 60 % 60);
    } else {
        k += two(b + k, t / 60 % 100);
    }
    b[k++] = ':';
    k += two(b + k, t % 60);
    b[k] = 0;
    if (n) { const size_t c = k < n - 1 ? k : n - 1; memcpy(out, b, c); out[c] = 0; }
}
// "01:23 / 04:56".
inline void timeText(const State& s, char* out, size_t n) {
    char a[12], b[12];
    clock(s.play == ST_STOPPED || s.play == ST_ENDED ? 0 : s.posMs, a, sizeof(a));
    clock(s.durMs, b, sizeof(b));
    const size_t la = strlen(a), lb = strlen(b);
    if (n < la + lb + 4) { if (n) out[0] = 0; return; }
    memcpy(out, a, la);
    out[la] = ' '; out[la + 1] = '/'; out[la + 2] = ' ';
    memcpy(out + la + 3, b, lb + 1);
}
// A playlist / library title cut to [chars] letters + "..." when longer (UTF-8 letters).
inline void cut(const char* t, int chars, char* out, size_t n) {
    int c = 0;
    size_t b = 0;
    for (; t[b]; b++) if (((uint8_t)t[b] & 0xC0) != 0x80) c++;
    if (!n) return;
    if (c <= chars) { const size_t l = b < n - 1 ? b : n - 1; memcpy(out, t, l); out[l] = 0; return; }
    const int keep = chars - 3;
    c = 0;
    for (b = 0; t[b]; b++) {
        if (((uint8_t)t[b] & 0xC0) == 0x80) continue;
        if (c++ == keep) break;
    }
    if (b + 4 > n) b = n - 4;
    memcpy(out, t, b);
    out[b] = out[b + 1] = out[b + 2] = '.';
    out[b + 3] = 0;
}

// ── geometry ──
constexpr int kSeekX = 6, kSeekY = 181, kSeekW = 228, kThumbTravel = 219;
constexpr int kVolX = 164, kVolY = 199, kVolW = 68, kVolTravel = 61;
constexpr int kPlRowY = 66, kPlRowH = 16, kPlRows = 6;
constexpr int kLibRowY = 83, kLibRowH = 18, kLibRows = 6;
inline int seekThumbX(const State& s) {
    if (!s.durMs || s.play == ST_STOPPED || s.play == ST_ENDED) return 7;
    const uint32_t p = s.posMs > s.durMs ? s.durMs : s.posMs;
    return 7 + (int)((uint64_t)p * kThumbTravel / s.durMs);
}
inline int volThumbX(const State& s) { return kVolX + (s.mute ? 0 : s.vol) * kVolTravel / 100; }
inline uint32_t posAt(const State& s, int x, int left = 7, int travel = kThumbTravel) {
    int d = x - left;
    if (d < 0) d = 0;
    if (d > travel) d = travel;
    return (uint32_t)((uint64_t)s.durMs * d / travel);
}

enum Hit : int8_t {
    H_NONE = -1, H_LIBBTN, H_NOWBTN, H_VIDEO, H_SEEK, H_PLAY, H_STOP, H_PREV, H_NEXT, H_SPEAKER, H_VOL,
    H_RETRY, H_OK, H_BOX_CLOSE, H_FULL_PLAY, H_FULL_STOP, H_FULL_SEEK, H_FULL,
    H_SB_UP, H_SB_DOWN,
    H_ROW = 32,            // + row index (library / playlist)
};
inline bool in(int x, int y, int rx, int ry, int rw, int rh) { return x >= rx && x < rx + rw && y >= ry && y < ry + rh; }
inline bool scrolls(const State& s) { return s.n > kLibRows; }

inline int hitAt(const State& s, int x, int y) {
    if (s.full) {
        if (in(x, y, 6, 214, 24, 24)) return H_FULL_PLAY;
        if (in(x, y, 36, 217, 18, 18)) return H_FULL_STOP;
        if (in(x, y, 60, 220, 100, 12)) return H_FULL_SEEK;
        return H_FULL;
    }
    if (s.box == BOX_NOPHONE) {
        if (in(x, y, 68, 162, 64, 21)) return H_RETRY;
        if (in(x, y, 138, 162, 52, 21)) return H_OK;
        if (in(x, y, 214, 47, 14, 14)) return H_BOX_CLOSE;
        return H_NONE;
    }
    if (s.box == BOX_ERROR) {
        if (in(x, y, 94, 148, 52, 21)) return H_OK;
        if (in(x, y, 214, 59, 14, 14)) return H_BOX_CLOSE;
        return H_NONE;
    }
    if (s.pane == PANE_LIBRARY) {
        if (in(x, y, 160, 41, 76, 21)) return H_NOWBTN;
        if (scrolls(s) && in(x, y, 218, 82, 16, 113)) return y < 98 ? H_SB_UP : y >= 179 ? H_SB_DOWN : H_NONE;
        if (in(x, y, 5, kLibRowY, scrolls(s) ? 212 : 230, kLibRowH * kLibRows)) {
            const int r = s.top + (y - kLibRowY) / kLibRowH;
            return r < s.n ? H_ROW + r : H_NONE;
        }
        return H_NONE;
    }
    if (in(x, y, 168, 42, 68, 21)) return H_LIBBTN;
    if (in(x, y, 167, kPlRowY, 70, kPlRowH * kPlRows)) {
        const int r = (y - kPlRowY) / kPlRowH;
        return r < s.n ? H_ROW + r : H_NONE;
    }
    if (in(x, y, kFrameX, kFrameY, kFrameW, kFrameH)) return H_VIDEO;
    if (in(x, y, kSeekX, 178, kSeekW, 11)) return H_SEEK;
    if (in(x, y, 6, 189, 24, 24)) return H_PLAY;
    if (in(x, y, 36, 192, 18, 18)) return H_STOP;
    if (in(x, y, 58, 192, 18, 18)) return H_PREV;
    if (in(x, y, 80, 192, 18, 18)) return H_NEXT;
    if (in(x, y, 147, 194, 12, 13)) return H_SPEAKER;
    if (in(x, y, kVolX, 193, kVolW + 4, 15)) return H_VOL;
    return H_NONE;
}
// The controls that light under the mouse (XP's hot look): Phát / Dừng / Trước / Sau, the buttons of the panes / boxes.
inline bool hotable(int h) {
    return h == H_PLAY || h == H_STOP || h == H_PREV || h == H_NEXT || h == H_LIBBTN || h == H_NOWBTN || h == H_RETRY
        || h == H_OK || h == H_FULL_PLAY || h == H_FULL_STOP;
}

// ── what a click / key asks of main.cpp ──
enum Do : uint8_t {
    DO_NONE,
    DO_PANE,        // the pane changed (Đang phát ↔ Thư viện): whole window
    DO_LIST,        // the list / playlist selection or scroll changed
    DO_PLAY,        // play [arg] = item index (from the start)
    DO_TOGGLE,      // Phát / Tạm dừng
    DO_STOP,
    DO_SEEK,        // to [ms]
    DO_VOL,         // the volume / mute changed
    DO_FULL,        // full screen on / off
    DO_RETRY,       // ask the app again (the list)
    DO_BOX_CLOSE,   // the box goes
    DO_CLOSE,       // the window closes (OK of "Không kết nối được": XP closes nothing — main decides)
};
struct Act { uint8_t what; int16_t arg; uint32_t ms; };
inline Act act(uint8_t w, int16_t a = 0, uint32_t ms = 0) { Act r; r.what = w; r.arg = a; r.ms = ms; return r; }

// Trước / Sau: the video before / after the one playing (wraps as XP's playlist with Lặp lại; else stops at the ends).
inline int neighbour(const State& s, int d) {
    if (!s.n) return -1;
    const int base = s.cur >= 0 ? s.cur : s.sel >= 0 ? s.sel : 0;
    int i = base + d;
    if (i < 0) i = s.loop ? s.n - 1 : 0;
    if (i >= s.n) i = s.loop ? 0 : s.n - 1;
    return i;
}

inline Act click(State& s, int x, int y, bool dbl) {
    const int h = hitAt(s, x, y);
    if (h >= H_ROW) {
        const int r = h - H_ROW;
        if (dbl) return act(DO_PLAY, (int16_t)r);
        if (s.sel == r) return act(DO_NONE);
        s.sel = (int8_t)r;
        return act(DO_LIST);
    }
    switch (h) {
        case H_LIBBTN: s.pane = PANE_LIBRARY; return act(DO_PANE);
        case H_NOWBTN: s.pane = PANE_NOW; return act(DO_PANE);
        case H_VIDEO: return dbl ? act(DO_FULL) : act(DO_NONE);
        case H_FULL: return dbl ? act(DO_FULL) : act(DO_NONE);
        case H_SEEK: return s.durMs && s.cur >= 0 ? act(DO_SEEK, 0, posAt(s, x)) : act(DO_NONE);
        case H_FULL_SEEK: return s.durMs && s.cur >= 0 ? act(DO_SEEK, 0, posAt(s, x, 60, 100)) : act(DO_NONE);
        case H_PLAY: case H_FULL_PLAY:
            if (s.cur < 0 || s.play == ST_STOPPED || s.play == ST_ENDED)
                return s.n ? act(DO_PLAY, (int16_t)(s.cur >= 0 ? s.cur : s.sel >= 0 ? s.sel : 0)) : act(DO_NONE);
            return act(DO_TOGGLE);
        case H_STOP: case H_FULL_STOP: return s.cur >= 0 ? act(DO_STOP) : act(DO_NONE);
        case H_PREV: case H_NEXT: {
            const int i = neighbour(s, h == H_PREV ? -1 : 1);
            return i >= 0 ? act(DO_PLAY, (int16_t)i) : act(DO_NONE);
        }
        case H_SPEAKER: s.mute = !s.mute; return act(DO_VOL);
        case H_VOL: {
            int v = (x - kVolX) * 100 / kVolTravel;
            s.vol = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v);
            s.mute = false;
            return act(DO_VOL);
        }
        case H_SB_UP: if (s.top) { s.top--; return act(DO_LIST); } return act(DO_NONE);
        case H_SB_DOWN: if (s.top + kLibRows < s.n) { s.top++; return act(DO_LIST); } return act(DO_NONE);
        case H_RETRY: return act(DO_RETRY);
        case H_OK: case H_BOX_CLOSE: return act(DO_BOX_CLOSE);
        default: return act(DO_NONE);
    }
}

// Keys (InputCore numbers): TAB 1, ENTER 2, ESC 3, UP 4, DOWN 5, LEFT 6, RIGHT 7, F4 8, DELETE 9, BACKSPACE 10.
// XP: Space = Phát / Tạm dừng (a typed " "), ← → = tua 10 s, ↑ ↓ = âm lượng (in Đang phát) / the row (Thư viện),
// Enter = play the row, Alt+Enter = Toàn màn hình, Esc = out of full screen / the box.
inline Act key(State& s, uint8_t k, bool alt) {
    enum { ENTER = 2, ESC = 3, UP = 4, DOWN = 5, LEFT = 6, RIGHT = 7 };
    if (s.box == BOX_NOPHONE && k == ENTER) return act(DO_RETRY);   // Thử lại is its default button (XPWMPNoPhone)
    if (s.box) return k == ENTER || k == ESC ? act(DO_BOX_CLOSE) : act(DO_NONE);
    if (k == ENTER && alt) return act(DO_FULL);
    if (s.full) return k == ESC ? act(DO_FULL) : (k == LEFT || k == RIGHT) && s.cur >= 0 && s.durMs
        ? act(DO_SEEK, 0, k == LEFT ? (s.posMs > kSeekStepMs ? s.posMs - kSeekStepMs : 0)
                                    : (s.posMs + kSeekStepMs < s.durMs ? s.posMs + kSeekStepMs : s.durMs))
        : act(DO_NONE);
    if (s.pane == PANE_LIBRARY) {
        if (k == ENTER) return s.sel >= 0 && s.sel < s.n ? act(DO_PLAY, s.sel) : act(DO_NONE);
        if ((k == UP || k == DOWN) && s.n) {
            int i = s.sel + (k == UP ? -1 : 1);
            if (i < 0) i = 0;
            if (i >= s.n) i = s.n - 1;
            if (i == s.sel) return act(DO_NONE);
            s.sel = (int8_t)i;
            if (s.sel < s.top) s.top = (uint8_t)s.sel;
            if (s.sel >= s.top + kLibRows) s.top = (uint8_t)(s.sel - kLibRows + 1);
            return act(DO_LIST);
        }
        return act(DO_NONE);
    }
    if (k == ENTER) return s.sel >= 0 && s.sel < s.n ? act(DO_PLAY, s.sel) : act(DO_NONE);
    if ((k == LEFT || k == RIGHT) && s.cur >= 0 && s.durMs)
        return act(DO_SEEK, 0, k == LEFT ? (s.posMs > kSeekStepMs ? s.posMs - kSeekStepMs : 0)
                                         : (s.posMs + kSeekStepMs < s.durMs ? s.posMs + kSeekStepMs : s.durMs));
    if (k == UP || k == DOWN) {
        int v = s.vol + (k == UP ? kVolStep : -kVolStep);
        s.vol = (uint8_t)(v < 0 ? 0 : v > 100 ? 100 : v);
        s.mute = false;
        return act(DO_VOL);
    }
    return act(DO_NONE);
}

// The status line: "Đang phát" / "Tạm dừng" / "Đã dừng" / "Đang đệm: N%" (UTF-8).
inline void statusText(const State& s, char* out, size_t n) {
    if (s.play == ST_BUFFER) snprintf(out, n, "Đang đệm: %u%%", (unsigned)s.buffer);
    else if (s.play == ST_PLAYING) snprintf(out, n, "Đang phát");
    else if (s.play == ST_PAUSED) snprintf(out, n, "Tạm dừng");
    else snprintf(out, n, "Đã dừng");
}

}  // namespace MediaCore
