#pragma once
// XP's Run box (P-2026-11-29.45, screen_specs §17 XP-Run, source/XP-Run|XP-Run-Typing|XP-Run-Error.dc.html, token
// themeXP.run). Pure, host-tested; drawn by xp_run.cpp, kept by main.cpp (on the heap only while it is up).
//
//   box     (8, 50, 224×132), title "Chạy" + × (214, 53); Run icon 32 (16, 78); 3 lines TL (56, 78 / 91 / 104)
//   Mở:     (16, 124); field (44, 121, 180×18) + ▾ (208, 122, 15×16); OK (56, 150, 52) default · Hủy (112, 150, 52) ·
//           Duyệt... (168, 150, 56) dim
//   list    under the field (44, 139, 180 × 4 + 16n): the commands typed before that start with the text (▾ = all),
//           rows 16 tall (46, 141 + 16k, 176×16), text (49, 142 + 16k); the first lit; ↑ ↓ walk, Enter / a click picks
//   error   (8, 70, 224×100): title = the text (18 letters + "..."), error icon 32 (18, 100), "Không tìm thấy '<tên>'."
//           (10 letters + "...") · "Hãy kiểm tra lại tên." TL (56, 100 / 114); OK (94, 140, 52) → back, text selected
//
// History: ≤ 5 commands, newest first, file /run.txt (one a line), read when the box opens (rule P-2026-11-29.45).
// Commands (no case, no Vietnamese marks, outer spaces dropped): the table below, then a program's window title, then
// a photo's file name (main.cpp: Photos).
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "textfield_core.h"
#include "xp_core.h"
#include "utf8.h"
#ifdef ARDUINO
#include <pgmspace.h>
#define RUN_PROGMEM PROGMEM
#define RUN_MEMCPY memcpy_P
#else
#define RUN_PROGMEM
#define RUN_MEMCPY memcpy
#endif

namespace RunCore {

constexpr int kX = 8, kY = 50, kW = 224, kH = 132;
constexpr int kFieldX = 44, kFieldY = 121, kFieldW = 180, kFieldH = 18;
constexpr int kDropX = 208, kDropY = 122, kDropW = 15, kDropH = 16;
constexpr int kBtnY = 150, kBtnH = 21, kOkX = 56, kOkW = 52, kCancelX = 112, kCancelW = 52, kBrowseX = 168, kBrowseW = 56;
constexpr int kCloseX = 214, kCloseY = 53;
constexpr int kListY = 139, kRowH = 16;
constexpr int kErrX = 8, kErrY = 70, kErrW = 224, kErrH = 100, kErrOkX = 94, kErrOkY = 140, kErrOkW = 52;
constexpr int kCols = (kFieldW - 6 - kDropW) / TextField::kCharW;   // 22 letters in view
constexpr int kHist = 5;

struct Box {
    TextField::Field f;
    char hist[kHist][TextField::kBytes];
    uint8_t nh;
    int8_t list;       // −1 closed, 0 = the commands that start with the text, 1 = all (▾)
    int8_t lit;        // the list's row lit (−1 none)
    bool err;          // "Không tìm thấy" is up
};

// ── history (/run.txt: one command a line, newest first) ──
inline void readHistory(Box& b, const char* text) {
    b.nh = 0;
    while (text && *text && b.nh < kHist) {
        const char* e = strchr(text, '\n');
        const size_t n = e ? (size_t)(e - text) : strlen(text);
        if (n) {
            char line[TextField::kBytes];
            const size_t k = n < sizeof(line) - 1 ? n : sizeof(line) - 1;
            memcpy(line, text, k);
            line[k] = 0;
            if (k && line[k - 1] == '\r') line[k - 1] = 0;
            Utf8::trimPartial(line);
            if (*line) Utf8::copy(b.hist[b.nh++], TextField::kBytes, line);
        }
        if (!e) break;
        text = e + 1;
    }
}
// The history as the file holds it; returns the length.
inline size_t historyText(const Box& b, char* out, size_t n) {
    size_t k = 0;
    if (!n) return 0;
    out[0] = 0;
    for (int i = 0; i < b.nh; i++) {
        const size_t l = strlen(b.hist[i]);
        if (k + l + 2 > n) break;
        memcpy(out + k, b.hist[i], l);
        k += l;
        out[k++] = '\n';
        out[k] = 0;
    }
    return k;
}
inline bool sameCmd(const char* a, const char* b) {
    char fa[TextField::kBytes], fb[TextField::kBytes];
    Utf8::fold(a, fa, sizeof(fa));
    Utf8::fold(b, fb, sizeof(fb));
    return !strcmp(fa, fb);
}
// [cmd] ran: it goes to the top (once), the oldest beyond 5 goes.
inline void remember(Box& b, const char* cmd) {
    if (!cmd || !*cmd) return;
    int at = -1;
    for (int i = 0; i < b.nh; i++) if (sameCmd(b.hist[i], cmd)) { at = i; break; }
    int last = at >= 0 ? at : (b.nh < kHist ? b.nh : kHist - 1);
    if (at < 0 && b.nh < kHist) b.nh++;
    for (int i = last; i > 0; i--) memcpy(b.hist[i], b.hist[i - 1], TextField::kBytes);
    Utf8::copy(b.hist[0], TextField::kBytes, cmd);
}

// ── the list under the field ──
inline bool startsWith(const char* s, const char* prefix) {
    char fs[TextField::kBytes], fp[TextField::kBytes];
    Utf8::fold(s, fs, sizeof(fs));
    Utf8::fold(prefix, fp, sizeof(fp));
    return !strncmp(fs, fp, strlen(fp));
}
// Rows of the list (history indexes); returns how many (0 = closed / nothing).
inline int rows(const Box& b, uint8_t out[kHist]) {
    if (b.list < 0) return 0;
    int n = 0;
    for (int i = 0; i < b.nh; i++)
        if (b.list == 1 || startsWith(b.hist[i], b.f.s)) out[n++] = (uint8_t)i;
    return n;
}
inline int rowCount(const Box& b) { uint8_t r[kHist]; return rows(b, r); }
// After typing: the list of what starts with the text (none for an empty box), its first row lit.
inline void typed(Box& b) {
    b.list = b.f.len && !b.f.all ? 0 : -1;
    if (b.list == 0 && !rowCount(b)) b.list = -1;
    b.lit = b.list >= 0 ? 0 : -1;
}
// The list's frame: (44, 139, 180 × 4 + 16n); 0 tall when closed.
inline int listH(const Box& b) { const int n = rowCount(b); return n ? 4 + kRowH * n : 0; }

// ── what the box opens with: the last command, selected (XP) ──
inline void open(Box& b) {
    TextField::set(b.f, b.nh ? b.hist[0] : "", true);
    TextField::scroll(b.f, kCols);
    b.list = -1;
    b.lit = -1;
    b.err = false;
}

// ── hits ──
enum Hit : int8_t {
    H_NONE = -1, H_BOX = 0, H_FIELD, H_DROP, H_OK, H_CANCEL, H_BROWSE, H_CLOSE, H_ERR_OK, H_ERR_CLOSE, H_ROW = 16,
};
inline bool in(int x, int y, int rx, int ry, int rw, int rh) { return x >= rx && x < rx + rw && y >= ry && y < ry + rh; }
// What (x, y) is on. H_NONE = outside the box (and its list); H_BOX = on it, nothing there.
inline int hitAt(const Box& b, int x, int y) {
    if (b.err) {
        if (in(x, y, kErrOkX, kErrOkY, kErrOkW, kBtnH)) return H_ERR_OK;
        if (in(x, y, kCloseX, kErrY + 3, 14, 14)) return H_ERR_CLOSE;
        return in(x, y, kX, kY, kW, kH) ? H_BOX : H_NONE;
    }
    const int n = rowCount(b);
    if (n && in(x, y, kFieldX, kListY, kFieldW, 4 + kRowH * n)) {
        const int k = (y - kListY - 2) / kRowH;
        return y >= kListY + 2 && k < n ? H_ROW + k : H_BOX;
    }
    if (in(x, y, kDropX, kDropY, kDropW, kDropH)) return H_DROP;
    if (in(x, y, kFieldX, kFieldY, kFieldW, kFieldH)) return H_FIELD;
    if (in(x, y, kOkX, kBtnY, kOkW, kBtnH)) return H_OK;
    if (in(x, y, kCancelX, kBtnY, kCancelW, kBtnH)) return H_CANCEL;
    if (in(x, y, kBrowseX, kBtnY, kBrowseW, kBtnH)) return H_BROWSE;
    if (in(x, y, kCloseX, kCloseY, 14, 14)) return H_CLOSE;
    return in(x, y, kX, kY, kW, kH) ? H_BOX : H_NONE;
}

// ── what a click / key does ──
enum Do : uint8_t {
    DO_NONE,
    DO_FIELD,     // the field (and maybe the list) changed
    DO_RUN,       // run what the field says
    DO_CLOSE,     // the box goes
    DO_ERR_CLOSE, // the error box goes: back to the Run box, the text selected
};
// The list row [k] picked: its command in the field (caret at its end), the list closes.
inline void pick(Box& b, int k) {
    uint8_t r[kHist];
    const int n = rows(b, r);
    if (k < 0 || k >= n) return;
    char cmd[TextField::kBytes];
    memcpy(cmd, b.hist[r[k]], sizeof(cmd));
    TextField::set(b.f, cmd, false);
    TextField::scroll(b.f, kCols);
    b.list = -1;
    b.lit = -1;
}
inline bool empty(const Box& b) {
    for (int i = 0; i < b.f.len; i++) if (b.f.s[i] != ' ') return false;
    return true;
}

inline Do click(Box& b, int x, int y) {
    const int h = hitAt(b, x, y);
    if (b.err) return h == H_ERR_OK || h == H_ERR_CLOSE ? DO_ERR_CLOSE : DO_NONE;
    if (h >= H_ROW) { pick(b, h - H_ROW); return DO_FIELD; }
    switch (h) {
        case H_FIELD:
            TextField::clickAt(b.f, x - kFieldX - 3);
            if (b.list >= 0) { b.list = -1; b.lit = -1; }
            return DO_FIELD;
        case H_DROP:   // ▾: the whole history (XP's combo box), again = closed
            if (b.list == 1 || !b.nh) { b.list = -1; b.lit = -1; }
            else { b.list = 1; b.lit = 0; }
            return DO_FIELD;
        case H_OK:     return empty(b) ? DO_NONE : DO_RUN;
        case H_CANCEL: case H_CLOSE: return DO_CLOSE;
        default:
            if (b.list >= 0 && h != H_NONE) { b.list = -1; b.lit = -1; return DO_FIELD; }   // elsewhere: the list goes
            return DO_NONE;
    }
}

// Keys (InputCore::Key values passed as plain numbers so this stays free of input_core.h):
enum K : uint8_t { K_TAB = 1, K_ENTER, K_ESC, K_UP, K_DOWN, K_LEFT, K_RIGHT, K_F4, K_DELETE, K_BACKSPACE };
inline Do key(Box& b, uint8_t k, bool alt) {
    if (b.err) return k == K_ENTER || k == K_ESC || (k == K_F4 && alt) ? DO_ERR_CLOSE : DO_NONE;
    if (k == K_F4 && alt) return DO_CLOSE;
    const int n = rowCount(b);
    switch (k) {
        case K_ESC:
            if (b.list >= 0) { b.list = -1; b.lit = -1; return DO_FIELD; }   // XP: the list first, then the box
            return DO_CLOSE;
        case K_ENTER:
            if (n && b.lit >= 0) pick(b, b.lit);
            return empty(b) ? DO_FIELD : DO_RUN;
        case K_DOWN:
            if (!n) {
                if (!b.nh) return DO_NONE;
                b.list = 1;
                b.lit = 0;
                return DO_FIELD;
            }
            b.lit = (int8_t)(b.lit + 1 < n ? b.lit + 1 : n - 1);
            return DO_FIELD;
        case K_UP:
            if (!n) return DO_NONE;
            b.lit = (int8_t)(b.lit > 0 ? b.lit - 1 : 0);
            return DO_FIELD;
        case K_LEFT:      if (!TextField::left(b.f)) return DO_NONE; break;
        case K_RIGHT:     if (!TextField::right(b.f)) return DO_NONE; break;
        case K_BACKSPACE: if (!TextField::backspace(b.f)) return DO_NONE; typed(b); break;
        case K_DELETE:    if (!TextField::del(b.f)) return DO_NONE; typed(b); break;
        default:          return DO_NONE;
    }
    TextField::scroll(b.f, kCols);
    return DO_FIELD;
}
// Typed text (whole letters).
inline Do text(Box& b, const char* s, int n) {
    if (b.err || !TextField::insert(b.f, s, n)) return DO_NONE;
    TextField::scroll(b.f, kCols);
    typed(b);
    return DO_FIELD;
}
// The error box went: the text selected again (XP).
inline void errClosed(Box& b) {
    b.err = false;
    b.f.all = b.f.len > 0;
    b.f.cur = b.f.len;
    TextField::scroll(b.f, kCols);
}

// ── commands ──
// [cmd] without outer spaces, folded ("Dò Mìn " → "do min").
inline void normalize(const char* cmd, char* out, size_t n) {
    char t[TextField::kBytes];
    const char* s = cmd ? cmd : "";
    while (*s == ' ') s++;
    Utf8::copy(t, sizeof(t), s);
    size_t l = strlen(t);
    while (l && t[l - 1] == ' ') t[--l] = 0;
    Utf8::fold(t, out, n);
}
struct Target { int8_t prog; int8_t arg; };   // arg: Explorer's place (0 Máy tính) / −1
// XP's command names and their Vietnamese names (folded), in flash (the keys inline: a const char* would sit in RAM).
inline bool lookup(const char* folded, Target& t) {
    using namespace XPCore;
    struct Row { char key[16]; int8_t prog; int8_t arg; };
    static const Row kRows[] RUN_PROGMEM = {
        {"calc", PROG_CALC, -1},           {"may tinh bo tui", PROG_CALC, -1},
        {"taskmgr", PROG_TASKMGR, -1},     {"notepad", PROG_NOTE, -1},       {"ghi chu", PROG_NOTE, -1},
        {"winmine", PROG_MINES, -1},       {"do min", PROG_MINES, -1},       {"sol", PROG_SOL, -1},
        {"xep bai", PROG_SOL, -1},         {"freecell", PROG_FREECELL, -1},  {"explorer", PROG_EXPLORER, 0},
        {"control", PROG_CONTROL, -1},     {"cai dat", PROG_CONTROL, -1},    {"desk.cpl", PROG_DISPLAY, -1},
        {"timedate.cpl", PROG_CLOCK, -1},  {"appwiz.cpl", PROG_ADDREMOVE, -1}, {"help", PROG_HELP, -1},
        {"tro giup", PROG_HELP, -1},       {"claude", PROG_CLAUDE, -1},      {"codex", PROG_CODEX, -1},
        {"wmplayer", PROG_MEDIA, -1},      {"media player", PROG_MEDIA, -1},   // P-2026-11-29.46
    };
    for (const Row& r0 : kRows) {
        Row r;
        RUN_MEMCPY(&r, &r0, sizeof(r));
        if (!strcmp(folded, r.key)) { t.prog = r.prog; t.arg = r.arg; return true; }
    }
    return false;
}

// The error box's title (18 letters + "...") and line ("Không tìm thấy '<10 letters + ...>'.").
inline void cut(const char* s, int letters, char* out, size_t n) {
    if ((int)Utf8::chars(s) <= letters) { Utf8::copy(out, n, s); return; }
    size_t b = 0;
    for (int c = 0; s[b]; b++) {
        if (Utf8::isCont(s[b])) continue;
        if (c++ == letters) break;
    }
    char t[TextField::kBytes];
    const size_t k = b < sizeof(t) - 1 ? b : sizeof(t) - 1;
    memcpy(t, s, k);
    t[k] = 0;
    snprintf(out, n, "%s...", t);
}

}  // namespace RunCore
