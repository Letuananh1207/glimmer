#pragma once
// Explorer (P-2026-11-28.32, XP-Explorer): Máy tính / Ảnh của tôi / Thùng rác (+ P-2026-11-29.44 Tài liệu của tôi,
// Kết nối mạng) — what the app touched, the
// Recycle Bin's index format and the text / geometry rules. Pure, host-tested.
//
// Thùng rác (as XP's Recycle Bin): deleting a photo moves its file to /trash/<name> and appends an Entry to
// /trash/index.bin (name, size, when). Khôi phục moves it back; Dọn sạch deletes the files for good. The
// index lives on flash only — nothing in RAM but its count.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#ifdef ARDUINO
#include <pgmspace.h>
#define EX_PRINTF(out, n, fmt, ...) snprintf_P(out, n, PSTR(fmt), ##__VA_ARGS__)   // formats in flash
#else
#define EX_PRINTF(out, n, fmt, ...) snprintf(out, n, fmt, ##__VA_ARGS__)
#endif

namespace ExplorerCore {

// P-2026-11-29.46: PLACE_VIDEOS = Tài liệu của tôi › Video của tôi (the app's videos, XPExplorerVideos).
enum Place : uint8_t { PLACE_COMPUTER, PLACE_PHOTOS, PLACE_TRASH, PLACE_DOCS, PLACE_NET, PLACE_VIDEOS, PLACE_COUNT };
enum Confirm : uint8_t { CONFIRM_NONE, CONFIRM_DELETE, CONFIRM_EMPTY, CONFIRM_PURGE };   // PURGE: one bin row
// What Có in the confirm box does (mainSetExplorer's [what]).
inline const char* confirmWhat(uint8_t c) {
    return c == CONFIRM_EMPTY ? "empty" : c == CONFIRM_PURGE ? "purge" : "delete";
}

constexpr int kHistory = 4;   // P-2026-11-29.36: Quay lại / Tiến remember 4 places each
struct View {
    uint8_t place = PLACE_COMPUTER;
    int8_t  sel = -1;          // selected item of the place (photo index / trash row), −1 none
    uint8_t top = 0;           // Ảnh của tôi: first row shown (3 photos a row)
    uint8_t confirm = CONFIRM_NONE;
    uint8_t back[kHistory] = {}, nBack = 0;   // places to go back to (newest last)
    uint8_t fwd[kHistory] = {}, nFwd = 0;     // places Quay lại left (newest last)
    bool details = false;      // P-2026-11-29.37: Ảnh của tôi shown as Chi tiết (Xem › Chi tiết), kept while open
};

// XP's Standard Buttons (P-2026-11-29.36): going to another place remembers this one for Quay lại and forgets Tiến.
inline void pushPlace(uint8_t* st, uint8_t& n, uint8_t place) {
    if (n == kHistory) { for (int i = 1; i < kHistory; i++) st[i - 1] = st[i]; n--; }
    st[n++] = place;
}
inline View at(View v, uint8_t place) {   // the place, nothing selected, at its top
    v.place = place; v.sel = -1; v.top = 0; v.confirm = CONFIRM_NONE;
    return v;
}
inline View go(View v, uint8_t place) {
    if (place == v.place) return v;
    pushPlace(v.back, v.nBack, v.place);
    v.nFwd = 0;
    return at(v, place);
}
inline View goBack(View v) {
    if (!v.nBack) return v;
    const uint8_t to = v.back[--v.nBack];
    pushPlace(v.fwd, v.nFwd, v.place);
    return at(v, to);
}
inline View goForward(View v) {
    if (!v.nFwd) return v;
    const uint8_t to = v.fwd[--v.nFwd];
    pushPlace(v.back, v.nBack, v.place);
    return at(v, to);
}
// Lên (as XP): Ảnh của tôi → Tài liệu của tôi; Thùng rác → Máy tính; Tài liệu của tôi / Kết nối mạng → Màn nền (the
// desktop: the caller closes the window — upToDesktop); Máy tính has no parent here.
inline bool upToDesktop(uint8_t place) { return place == PLACE_DOCS || place == PLACE_NET; }
inline View goUp(View v) {
    if (v.place == PLACE_COMPUTER || upToDesktop(v.place)) return v;
    return go(v, v.place == PLACE_PHOTOS || v.place == PLACE_VIDEOS ? PLACE_DOCS : PLACE_COMPUTER);
}
// The items a place lists by rows (Tài liệu của tôi: Ảnh của tôi, Video của tôi, Ghi chú; Kết nối mạng: Kết nối không
// dây).
inline int rowItems(uint8_t place) { return place == PLACE_DOCS ? 3 : place == PLACE_NET ? 1 : 0; }
// Video của tôi's rows (P-2026-11-29.46): 18 tall from y 85 in the list (6, 66, 228×128), 6 shown.
constexpr int kVidRowY = 85, kVidRowH = 18, kVidRows = 6;
// ↑ ↓ among those rows (nothing selected → the first).
inline View moveRow(View v, int dy) {
    const int n = rowItems(v.place);
    if (!n || !dy) return v;
    int sel = v.sel < 0 ? 0 : v.sel + dy;
    if (sel < 0) sel = 0;
    if (sel > n - 1) sel = n - 1;
    v.sel = (int8_t)sel;
    return v;
}

// ── Recycle Bin index ──
constexpr int kTrashMax = 16;              // 8 user photos + 8 samples
struct Entry {
    char     name[14];                     // "p3.jpg" / "s2.jpg"
    uint32_t size;                         // bytes
    uint32_t at;                           // epoch deleted (0 = clock not set)
};

// What the user sees for a file: sample photos s<N>.jpg are "mau<N>.jpg" (Vietnamese "mẫu"), others as is.
inline void shownName(const char* file, char* out, size_t n) {
    if (file && file[0] == 's' && file[1] >= '1' && file[1] <= '9') EX_PRINTF(out, n, "mau%s", file + 1);
    else EX_PRINTF(out, n, "%s", file ? file : "");
}

// "32 KB" (rounded up, as Explorer: a 1-byte file is 1 KB; 0 → "0 KB").
inline void sizeText(uint32_t bytes, char* out, size_t n) {
    EX_PRINTF(out, n, "%lu KB", (unsigned long)((bytes + 1023) / 1024));
}

// Máy tính › Bộ nhớ (C:): "trống 412 KB / 1 MB" — free KB, total in MB (rounded) once ≥ 1 MB.
inline void driveText(uint32_t freeB, uint32_t totalB, char* out, size_t n) {
    if (totalB >= 1000000UL)
        EX_PRINTF(out, n, "trống %lu KB / %lu MB", (unsigned long)(freeB / 1024),
                 (unsigned long)((totalB + 524288UL) / 1048576UL));
    else
        EX_PRINTF(out, n, "trống %lu KB / %lu KB", (unsigned long)(freeB / 1024), (unsigned long)(totalB / 1024));
}
// The used part of the drive bar (120 px inside).
inline int driveUsedW(uint32_t freeB, uint32_t totalB) {
    if (!totalB || freeB >= totalB) return 0;
    return (int)((uint64_t)(totalB - freeB) * 120 / totalB);
}

// "8 đối tượng · 214 KB" / "0 đối tượng" (status bar, left cell).
inline void objectsText(int n, uint32_t bytes, bool withSize, char* out, size_t len) {
    if (withSize && n > 0) EX_PRINTF(out, len, "%d đối tượng \xC2\xB7 %lu KB", n, (unsigned long)((bytes + 1023) / 1024));
    else EX_PRINTF(out, len, "%d đối tượng", n);
}

// ── Ảnh của tôi: thumbnails (P-2026-11-29.36) ── cells 70 × 72, 3 a row from (6, 68); the frame 51 at (cell + 9, y);
// the area (0, 64, 222×132) scrolls by rows (the 2nd row shows in part), the scroll bar (222, 64, 16×132).
constexpr int kThumbCols = 3, kThumbRows = 2, kCellW = 70, kCellH = 72, kGridX = 6, kGridY = 68;
inline bool thumbCell(int i, int top, int& x, int& y) {
    const int row = i / kThumbCols - top;
    if (row < 0 || row >= kThumbRows) return false;
    x = kGridX + kCellW * (i % kThumbCols);
    y = kGridY + kCellH * row;
    return true;
}
inline int thumbRows(int photos) { return (photos + kThumbCols - 1) / kThumbCols; }
inline int maxTop(int photos) { const int r = thumbRows(photos); return r > 1 ? r - 1 : 0; }
// ── Ảnh của tôi as Chi tiết (P-2026-11-29.37 XP-Ex-Details) ── ListView (6, 66, 228×128), header (7, 67, 226×15),
// rows 18 from y 84 (6 shown), the scroll bar (217, 84, 16×109); [top] = the first row shown.
constexpr int kDetRowY = 84, kDetRowH = 18, kDetRows = 6, kDetBarX = 217, kDetBarH = 109;
inline int maxTopDetails(int photos) { return photos > kDetRows ? photos - kDetRows : 0; }
// The scroll bar's thumb (track y 80…179): height ∝ 1 / rows, at [top].
struct Thumb { int16_t y, h; };
inline Thumb scrollThumb(int photos, int top) {
    const int track = 132 - 32, rows = thumbRows(photos);
    if (rows <= 1) return {80, (int16_t)track};
    int h = track * 2 / (rows + 1);
    if (h < 10) h = 10;
    const int range = maxTop(photos);
    return {(int16_t)(80 + (track - h) * (top > range ? range : top) / range), (int16_t)h};
}
// Chi tiết: the track y 100…176, the thumb ∝ 6 / photos.
inline Thumb detailsThumb(int photos, int top) {
    const int track = kDetBarH - 32, y0 = kDetRowY + 16;
    if (photos <= kDetRows) return {(int16_t)y0, (int16_t)track};
    int h = track * kDetRows / photos;
    if (h < 10) h = 10;
    const int range = maxTopDetails(photos);
    return {(int16_t)(y0 + (track - h) * (top > range ? range : top) / range), (int16_t)h};
}

// ── Thùng rác: buttons and rows ──
struct Rect { int16_t x, y, w, h; };
constexpr Rect kEmptyBtn = {6, 66, 136, 21}, kRestoreBtn = {146, 66, 75, 21};   // P-2026-11-29.36: under the bar
constexpr int kRowY = 110, kRowH = 18, kRowsShown = 4;
// Confirm box buttons (Có / Không).
constexpr Rect kYesBtn = {58, 134, 56, 21}, kNoBtn = {126, 134, 56, 21};
inline bool in(const Rect& r, int x, int y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }

// "14:02" when deleted today, else "28/11" (dd/mm), "--" with no clock. [dayNow] / [day] = days since epoch
// in local time; [minOfDay] = local minutes of [at].
inline void deletedText(uint32_t at, long dayAt, long dayNow, int minOfDay, int mday, int mon, char* out, size_t n) {
    if (!at) { EX_PRINTF(out, n, "--"); return; }
    if (dayAt == dayNow) EX_PRINTF(out, n, "%02d:%02d", minOfDay / 60, minOfDay % 60);
    else EX_PRINTF(out, n, "%02d/%02d", mday, mon);
}

// Plan thiet-bi-la-may-tinh stage 5 (R-DK-28, was the app's): what a click on the window hits.
enum HitKind : uint8_t { HIT_NONE, HIT_OPEN_DOCS, HIT_ITEM, HIT_EMPTY, HIT_RESTORE, HIT_YES, HIT_NO,
                         HIT_BACK, HIT_FORWARD, HIT_UP, HIT_SCROLL,     // HIT_SCROLL value: −1 / +1 row, −2 / +2 page
                         HIT_BACK_DROP, HIT_VIEW_DROP };                // P-2026-11-29.37: ▾ Quay lại, Xem ▾
struct Hit { uint8_t kind = HIT_NONE; int8_t value = -1; };
inline Hit hitAt(const View& v, int x, int y, int photos, int trash) {
    Hit h;
    auto mk = [&h](uint8_t k, int val = -1) { h.kind = k; h.value = (int8_t)val; return h; };
    if (v.confirm != CONFIRM_NONE) {
        if (in(kYesBtn, x, y)) return mk(HIT_YES);
        if (in(kNoBtn, x, y)) return mk(HIT_NO);
        return h;
    }
    if (y >= 40 && y < 63) {   // Standard Buttons: Quay lại, its ▾ (80, 42, 12×20), Tiến, Lên, Xem ▾ (142, 42, 28×20)
        if (x >= 80 && x < 92) return v.nBack ? mk(HIT_BACK_DROP) : h;
        if (x >= 142 && x < 170) return mk(HIT_VIEW_DROP);
        if (x >= 4 && x < 80) return v.nBack ? mk(HIT_BACK) : h;
        if (x >= 92 && x < 112) return v.nFwd ? mk(HIT_FORWARD) : h;
        if (x >= 114 && x < 134) return v.place != PLACE_COMPUTER ? mk(HIT_UP) : h;
        return h;
    }
    if (v.place == PLACE_COMPUTER) {   // Thư mục › Tài liệu của tôi (P-2026-11-29.44: was Ảnh của tôi)
        if (x >= 8 && x < 230 && y >= 144 && y < 170) return mk(HIT_OPEN_DOCS);
        return h;
    }
    if (v.place == PLACE_DOCS) {   // P-2026-11-29.44 / .46: Ảnh của tôi (y 82…111), Video của tôi (112…147), Ghi chú
        if (y < 64 || y >= 196) return h;
        if (x >= 8 && x < 230 && y >= 82 && y < 112) return mk(HIT_ITEM, 0);
        if (x >= 8 && x < 230 && y >= 112 && y < 148) return mk(HIT_ITEM, 1);
        if (x >= 8 && x < 230 && y >= 148 && y < 184) return mk(HIT_ITEM, 2);
        return mk(HIT_ITEM, -1);
    }
    if (v.place == PLACE_VIDEOS) {   // P-2026-11-29.46: [photos] = the videos listed
        if (y < 64 || y >= 196) return h;
        if (x >= 7 && x < 233 && y >= kVidRowY && y < kVidRowY + kVidRowH * kVidRows) {
            const int i = v.top + (y - kVidRowY) / kVidRowH;
            return mk(HIT_ITEM, i < photos ? i : -1);
        }
        return mk(HIT_ITEM, -1);
    }
    if (v.place == PLACE_NET) {    // XP-Explorer-Net: Kết nối không dây (9, 82, 211×44)
        if (y < 64 || y >= 196) return h;
        return mk(HIT_ITEM, x >= 9 && x < 220 && y >= 82 && y < 126 ? 0 : -1);
    }
    if (v.place == PLACE_PHOTOS && v.details) {
        if (y < kDetRowY || y >= kDetRowY + kDetBarH) return h;
        if (x >= kDetBarX && x < kDetBarX + 16) {
            const Thumb t = detailsThumb(photos, v.top);
            if (y < kDetRowY + 16) return mk(HIT_SCROLL, -1);
            if (y >= kDetRowY + kDetBarH - 16) return mk(HIT_SCROLL, 1);
            if (y < t.y) return mk(HIT_SCROLL, -2);
            if (y >= t.y + t.h) return mk(HIT_SCROLL, 2);
            return h;
        }
        if (x >= 7 && x < kDetBarX) {
            const int i = v.top + (y - kDetRowY) / kDetRowH;
            return mk(HIT_ITEM, i < photos ? i : -1);
        }
        return h;
    }
    if (v.place == PLACE_PHOTOS) {
        if (y < 64 || y >= 196) return h;
        if (x >= 222 && x < 238) {   // the scroll bar
            const Thumb t = scrollThumb(photos, v.top);
            if (y < 80) return mk(HIT_SCROLL, -1);
            if (y >= 180) return mk(HIT_SCROLL, 1);
            if (y < t.y) return mk(HIT_SCROLL, -2);
            if (y >= t.y + t.h) return mk(HIT_SCROLL, 2);
            return h;
        }
        if (x >= kGridX && x < kGridX + kThumbCols * kCellW && y >= kGridY) {
            const int col = (x - kGridX) / kCellW, row = (y - kGridY) / kCellH;
            if (row < kThumbRows) {
                const int i = (v.top + row) * kThumbCols + col;
                return mk(HIT_ITEM, i < photos ? i : -1);
            }
        }
        return mk(HIT_ITEM, -1);
    }
    if (in(kEmptyBtn, x, y)) return trash > 0 ? mk(HIT_EMPTY) : h;
    if (in(kRestoreBtn, x, y)) return trash > 0 && v.sel >= 0 ? mk(HIT_RESTORE) : h;
    if (x >= 7 && x < 233 && y >= kRowY && y < kRowY + kRowH * kRowsShown) {
        const int i = (y - kRowY) / kRowH;
        return mk(HIT_ITEM, i < trash ? i : -1);
    }
    if (x >= 7 && x < 233 && y >= 93 && y < 193) return mk(HIT_ITEM, -1);
    return h;
}
// A scroll bar click ([d] from HIT_SCROLL): one row / one page (1 row here).
inline View scroll(View v, int d, int photos) {
    const int page = v.details ? kDetRows : 1;   // Chi tiết: a track click = a page of 6 rows
    int t = v.top + (d < -1 ? -page : d > 1 ? page : d);
    const int mt = v.details ? maxTopDetails(photos) : maxTop(photos);
    if (t < 0) t = 0;
    if (t > mt) t = mt;
    v.top = (uint8_t)t;
    return v;
}
// Ảnh của tôi: [v] after an arrow ([dx], [dy] cells) among [photos]; rows scroll to keep the selection in sight.
inline View move(View v, int dx, int dy, int photos) {
    if (photos <= 0) return v;
    if (v.details) {   // Chi tiết: ↑ ↓ one row (← → nothing), the selection kept in the 6 rows
        if (!dy && v.sel >= 0) return v;
        int sel = v.sel < 0 ? 0 : v.sel + dy;
        if (sel < 0) sel = 0;
        if (sel > photos - 1) sel = photos - 1;
        if (sel < v.top) v.top = (uint8_t)sel;
        else if (sel >= v.top + kDetRows) v.top = (uint8_t)(sel - kDetRows + 1);
        v.sel = (int8_t)sel;
        return v;
    }
    int sel = v.sel < 0 ? 0 : v.sel + dx + dy * kThumbCols;
    if (sel < 0) sel = 0;
    if (sel > photos - 1) sel = photos - 1;
    const int row = sel / kThumbCols;   // keep the selected row the fully shown one (the first)
    if (row < v.top) v.top = (uint8_t)row;
    else if (row >= v.top + 1) v.top = (uint8_t)row;
    v.sel = (int8_t)sel;
    return v;
}

}  // namespace ExplorerCore
