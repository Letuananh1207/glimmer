#include "wallpaper.h"
#include <LittleFS.h>
#include "display.h"
#include "tjpgd.h"
// tools/lib_patch.py: MCUs wholly above this source row are only Huffman-decoded (no IDCT, no output).
extern "C" uint16_t jd_skip_above;
#include "desk_wallpaper.h"
#include "jpeg_thumb.h"

namespace {

const char* const kPath = "/wallpaper.jpg";
const char* const kTmp  = "/wallpaper.tmp";

bool s_set    = false;    // file present
bool s_broken = false;    // present but failed to decode (until the next upload / delete)
uint8_t s_mode = 2;       // Wallpaper::Mode (setting wallpaperMode)
char s_center[16] = "";   // MODE_STRETCH's photo (setting wallpaperPhoto)

// ── Upload state ──
File                 s_up;
Photos::JpegSniffer  s_sniff(Wallpaper::kW, Wallpaper::kH);
uint32_t             s_upBytes = 0;
uint32_t             s_upFree  = 0;
uint32_t             s_upBlock = 0;
const char*          s_upErr   = "field";

// ── Clipping ──
struct Rect { int x0, y0, x1, y1; };    // inclusive
inline int imax(int a, int b) { return a > b ? a : b; }
inline int imin(int a, int b) { return a < b ? a : b; }

// Copy the part of block (bx, by, bw, bh) — pixels px — that falls inside
// each capture.
void capture(const uint16_t* px, int bx, int by, int bw, int bh, Wallpaper::Cap* caps, int n) {
    for (int i = 0; i < n; i++) {
        Wallpaper::Cap& c = caps[i];
        if (!c.buf) continue;
        const int x0 = imax(bx, c.x), x1 = imin(bx + bw - 1, c.x + c.w - 1);
        const int y0 = imax(by, c.y), y1 = imin(by + bh - 1, c.y + c.h - 1);
        if (x0 > x1 || y0 > y1) continue;
        for (int y = y0; y <= y1; y++)
            memcpy(c.buf + (y - c.y) * c.w + (x0 - c.x), px + (y - by) * bw + (x0 - bx),
                   (size_t)(x1 - x0 + 1) * 2);
    }
}

// ── JPEG decode ──
// [big]: the stretched block (P-2026-11-29.43), on the heap while a stretched decode runs — never on the stack: jdOut
// runs ~3.5 KB deep (a click → drawActive → the desktop → jd_decomp) and 968 B more there overflowed the 4 KB stack.
struct DecodeCtx { File* f; Rect clip; Wallpaper::Cap* caps; int n; bool stopped; int ox, oy; uint16_t* big; };

size_t jdIn(JDEC* jd, uint8_t* buf, size_t len) {
    File* f = ((DecodeCtx*)jd->device)->f;
    if (!buf) return f->seek(len, SeekCur) ? len : 0;
    return f->read(buf, len);
}

int jdOut(JDEC* jd, void* bitmap, JRECT* r) {
    DecodeCtx* c = (DecodeCtx*)jd->device;
    int left = r->left + c->ox, top = r->top + c->oy, bw = r->right - r->left + 1, bh = r->bottom - r->top + 1;
    const uint16_t* px = (const uint16_t*)bitmap;
    if (uint16_t* big = c->big) {   // P-2026-11-29.43: the block stretched (≤ 968 B)
        int dw, dh;
        Wallpaper::stretchBlock(px, bw, bh, r->left, r->top, Photos::kSide, Wallpaper::kW, Wallpaper::kStretchCrop, big,
                                left, top, dw, dh);
        px = big; bw = dw; bh = dh;
    }
    const int right = left + bw - 1, bottom = top + bh - 1;
    if (top > c->clip.y1) { c->stopped = true; return 0; }   // below the area: done
    if (bw <= 0 || bh <= 0) return 1;
    capture(px, left, top, bw, bh, c->caps, c->n);
    const int x0 = imax(left, c->clip.x0), x1 = imin(right, c->clip.x1);
    const int y0 = imax(top, c->clip.y0), y1 = imin(bottom, c->clip.y1);
    if (x0 > x1 || y0 > y1) return 1;
    if (x0 == left && x1 == right && y0 == top && y1 == bottom) {
        Display::pushImage(left, top, bw, bh, (uint16_t*)px);
    } else {
        // Only the inside: a block straddling the edge must not paint over
        // the icons / balloon next to the rectangle.
        for (int y = y0; y <= y1; y++)
            Display::pushImage(x0, y, x1 - x0 + 1, 1, (uint16_t*)(px + (y - top) * bw + (x0 - left)));
    }
    return 1;
}

constexpr size_t kWork = TJPGD_WORKSPACE_SIZE;   // 3500 B (JD_FASTDECODE 1)

// [path] (w × h) with its top-left at (ox, oy); [markBroken]: a failed decode latches the wallpaper broken.
bool paintJpegAt(const char* path, int ox, int oy, int w, int h, const Rect& clip, Wallpaper::Cap* caps, int n,
                 bool markBroken, bool stretch = false) {
    // One block: the decoder's workspace, then (stretched) the stretched block.
    constexpr size_t kBig = Wallpaper::kStretchMax * Wallpaper::kStretchMax * sizeof(uint16_t);
    // The VLW font's glyph metrics are the only big thing we can drop.
    if (ESP.getMaxFreeBlockSize() < kWork + (stretch ? kBig : 0) + 1024) Display::releaseFont();
    uint8_t* work = (uint8_t*)malloc(kWork + (stretch ? kBig : 0));
    if (!work) { Serial.println(F("[wallpaper] no heap for decoder")); return false; }
    uint16_t* big = stretch ? (uint16_t*)(work + kWork) : nullptr;
    File f = LittleFS.open(path, "r");
    bool ok = false;
    if (f) {
        DecodeCtx c{&f, clip, caps, n, false, ox, oy, big};
        JDEC jd;
        jd.swap = 0;
        JRESULT r = jd_prepare(&jd, jdIn, work, kWork, &c);
        if (r == JDR_OK && jd.width == w && jd.height == h) {
            bool sw = tft.getSwapBytes();
            tft.setSwapBytes(true);                    // decoder emits native-order RGB565
            // Rows above the area are not decoded to pixels (lib_patch.py). Stretched 188 → 240 with 13 rows cut:
            // screen row s shows source row (s + 13) · 188 / 240 — one row of margin.
            int skip = stretch ? ((clip.y0 + 13) * Photos::kSide) / 240 - 1 : clip.y0 - oy;
            jd_skip_above = (uint16_t)(skip > 0 ? skip : 0);
            r = jd_decomp(&jd, jdOut, 0);
            jd_skip_above = 0;
            tft.setSwapBytes(sw);
            ok = r == JDR_OK || (r == JDR_INTR && c.stopped);
        }
        if (!ok) {
            Serial.printf_P(PSTR("[wallpaper] decode failed (%d, %ux%u)\n"), (int)r, jd.width, jd.height);
            if (markBroken) s_broken = true;           // fallback from now on
        }
        f.close();
    }
    free(work);
    return ok;
}

bool paintJpeg(const Rect& clip, Wallpaper::Cap* caps, int n) {
    return paintJpegAt(kPath, 0, 0, Wallpaper::kW, Wallpaper::kH, clip, caps, n, true);
}

// ── One colour (Màn nền › (Không)) ──
void paintSolid(const Rect& clip, Wallpaper::Cap* caps, int n) {
    tft.fillRect(clip.x0, clip.y0, clip.x1 - clip.x0 + 1, clip.y1 - clip.y0 + 1, Wallpaper::kNoneColor);
    for (int k = 0; k < n; k++)
        if (caps[k].buf)
            for (int i = 0; i < caps[k].w * caps[k].h; i++) caps[k].buf[i] = Wallpaper::kNoneColor;
}

// ── Fallback (design pixel wallpaper) ──

void paintFallback(const Rect& clip, Wallpaper::Cap* caps, int n) {
    for (int y = clip.y0; y <= clip.y1; y++) {
        int i = pgm_read_word(&Desk::kDeskRowStart[y]);   // the row's first run (no walk from row 0)
        int x = 0;
        while (x < Desk::kDeskW) {
            const uint8_t ci  = pgm_read_byte(&Desk::kDeskRuns[2 * i]);
            const uint8_t len = pgm_read_byte(&Desk::kDeskRuns[2 * i + 1]);
            i++;
            if (x + len > clip.x0) {
                if (x > clip.x1) break;                   // past the clip: the rest of the row is not needed
                const int a = imax(x, clip.x0), b = imin(x + len - 1, clip.x1);
                const uint16_t col = pgm_read_word(&Desk::kDeskPal[ci]);
                if (a <= b) tft.drawFastHLine(a, y, b - a + 1, col);
                for (int k = 0; k < n; k++) {
                    Wallpaper::Cap& c = caps[k];
                    if (!c.buf || y < c.y || y >= c.y + c.h) continue;
                    const int ca = imax(x, c.x), cb = imin(x + len - 1, c.x + c.w - 1);
                    for (int px = ca; px <= cb; px++) c.buf[(y - c.y) * c.w + (px - c.x)] = col;
                }
            }
            x += len;
        }
    }
}

}  // namespace

namespace Wallpaper {

void begin() {
    LittleFS.remove(kTmp);                   // a reboot mid-upload
    File f = LittleFS.open(kPath, "r");
    s_set = f && f.size() > 0;
    if (f) f.close();
    s_broken = false;
    Serial.printf_P(PSTR("[wallpaper] %s\n"), s_set ? "set" : "none (fallback)");
}

bool present() { return s_set && !s_broken; }

void setMode(uint8_t m) { s_mode = m > MODE_STRETCH ? MODE_PHOTO : m; }
uint8_t mode() { return s_mode; }
void setCenter(const char* file) {
    strncpy(s_center, file ? file : "", sizeof(s_center));
    s_center[sizeof(s_center) - 1] = 0;
}
const char* center() { return s_center; }
bool jpeg() { return (s_mode == MODE_PHOTO && present()) || (s_mode == MODE_STRETCH && s_center[0]); }

void thumb(uint8_t m, int x, int y, int w, int h) {
    if (!Display::clipHits(x, y, w, h)) return;
    if (m == MODE_NONE) { tft.fillRect(x, y, w, h, kNoneColor); return; }
    if (m == MODE_STRETCH && s_center[0]) {   // P-2026-11-29.43: the photo at 1/4 (47) stretched to 60, 3 rows cut
        char path[32];
        snprintf_P(path, sizeof(path), PSTR("/photos/%s"), s_center);
        if (JpegThumb::draw(path, Photos::kSide, Photos::kSide, 2, x, y, w, h, 60, 3)) return;
        tft.fillRect(x, y, w, h, kNoneColor);
        return;
    }
    if (m == MODE_PHOTO && present() && JpegThumb::draw(kPath, kW, kH, 2, x, y, w, h)) return;
    // Fallback: every 4th pixel of every 4th row of the runs.
    int i = 0;
    for (int yy = 0; yy < Desk::kDeskH && yy / 4 < h; yy++) {
        int xx = 0;
        while (xx < Desk::kDeskW) {
            const uint8_t ci  = pgm_read_byte(&Desk::kDeskRuns[2 * i]);
            const uint8_t len = pgm_read_byte(&Desk::kDeskRuns[2 * i + 1]);
            i++;
            if (yy % 4 == 0) {
                const int a = (xx + 3) / 4, b = (xx + len - 1) / 4;   // the 4th pixels inside the run
                const int bb = b < w - 1 ? b : w - 1;
                if (a <= bb) tft.drawFastHLine(x + a, y + yy / 4, bb - a + 1, pgm_read_word(&Desk::kDeskPal[ci]));
            }
            xx += len;
        }
    }
}

uint32_t size() {
    if (!s_set) return 0;
    File f = LittleFS.open(kPath, "r");
    uint32_t sz = f ? f.size() : 0;
    if (f) f.close();
    return sz;
}

uint16_t fallbackAt(int x, int y) {
    if (x < 0 || y < 0 || x >= Desk::kDeskW || y >= Desk::kDeskH) return 0;
    int i = pgm_read_word(&Desk::kDeskRowStart[y]);   // ~5 runs a row: a few steps, not the whole picture
    for (int xx = 0;; i++) {
        xx += pgm_read_byte(&Desk::kDeskRuns[2 * i + 1]);
        if (x < xx) return pgm_read_word(&Desk::kDeskPal[pgm_read_byte(&Desk::kDeskRuns[2 * i])]);
    }
}

void paint(int x, int y, int w, int h, Cap* caps, int nCaps) {
    Rect clip{imax(x, 0), imax(y, 0), imin(x + w - 1, kW - 1), imin(y + h - 1, kH - 1)};
    if (clip.x0 > clip.x1 || clip.y0 > clip.y1) return;
    if (s_mode == MODE_NONE) { paintSolid(clip, caps, nCaps); return; }
    if (s_mode == MODE_STRETCH && s_center[0]) {   // P-2026-11-29.43: the photo stretched over the whole desktop
        char path[32];
        snprintf_P(path, sizeof(path), PSTR("/photos/%s"), s_center);
        if (paintJpegAt(path, 0, 0, Photos::kSide, Photos::kSide, clip, caps, nCaps, false, true)) return;
        paintFallback(clip, caps, nCaps);   // the photo did not decode: Đồi xanh
        return;
    }
    if (s_mode == MODE_PHOTO && present() && paintJpeg(clip, caps, nCaps)) return;
    paintFallback(clip, caps, nCaps);          // none, or the decode failed half-way
}

// ── Upload ──────────────────────────────────────────────────────────────────

void uploadStart(const char* field) {
    if (s_up) s_up.close();
    s_sniff = Photos::JpegSniffer(kW, kH);
    s_upBytes = 0;
    s_upErr = "";
    if (!field || strcmp(field, "wallpaper")) { s_upErr = "field"; return; }
    FSInfo fi;
    if (!LittleFS.info(fi)) { s_upErr = "fs"; return; }
    s_upFree  = fi.totalBytes > fi.usedBytes ? fi.totalBytes - fi.usedBytes : 0;
    s_upBlock = fi.blockSize;
    Photos::Room rm = room(0, s_upFree, s_upBlock);
    if (rm != Photos::ROOM_OK) { s_upErr = Photos::roomCode(rm); return; }
    s_up = LittleFS.open(kTmp, "w");
    if (!s_up) s_upErr = "fs";
}

void uploadWrite(const uint8_t* p, size_t n) {
    if (*s_upErr || !s_up) return;
    Photos::Room rm = room(s_upBytes + n, s_upFree, s_upBlock);
    if (rm != Photos::ROOM_OK) { s_upErr = Photos::roomCode(rm); return; }
    Photos::JpegVerdict v = s_sniff.feed(p, n);
    if (v != Photos::JPEG_PENDING && v != Photos::JPEG_OK) { s_upErr = Photos::verdictCode(v); return; }
    if (s_up.write(p, n) != n) { s_upErr = "fs"; return; }
    s_upBytes += n;
}

void uploadAbort() {
    if (s_up) s_up.close();
    LittleFS.remove(kTmp);
    if (!*s_upErr) s_upErr = "aborted";
}

const char* uploadEnd() {
    if (s_up) s_up.close();
    if (!*s_upErr && !s_upBytes) s_upErr = "empty";
    if (!*s_upErr) {
        Photos::JpegVerdict v = s_sniff.finish();
        if (v != Photos::JPEG_OK) s_upErr = Photos::verdictCode(v);
    }
    if (!*s_upErr) {
        LittleFS.remove(kPath);                // rename does not overwrite on LittleFS
        if (!LittleFS.rename(kTmp, kPath)) s_upErr = "fs";
        else {
            s_set = true;
            s_broken = false;
            Serial.printf_P(PSTR("[wallpaper] saved (%u B)\n"), (unsigned)s_upBytes);
        }
    }
    if (*s_upErr) {
        LittleFS.remove(kTmp);
        if (!strcmp(s_upErr, "fs")) s_set = LittleFS.exists(kPath);
    }
    const char* e = s_upErr;
    s_upErr = "field";
    s_upBytes = 0;
    return e;
}

bool remove() {
    const bool had = s_set || LittleFS.exists(kPath);
    LittleFS.remove(kPath);
    s_set = false;
    s_broken = false;
    return had;
}

}  // namespace Wallpaper
