#include "jpeg_thumb.h"
#include <Arduino.h>
#include <LittleFS.h>
#include "display.h"
#include "tjpgd.h"
// tools/lib_patch.py: MCUs wholly above this source row are only Huffman-decoded (no IDCT, no output).
extern "C" uint16_t jd_skip_above;
#include "photos_core.h"

namespace {

// Screen box (inclusive); to > 0 = stretch, into [big] (heap, with the workspace: never on the 4 KB stack, as wallpaper.cpp).
struct Ctx { File* f; int x, y, x1, y1; bool stopped; int side, to, crop; uint16_t* big; };

size_t in(JDEC* jd, uint8_t* buf, size_t len) {
    File* f = ((Ctx*)jd->device)->f;
    if (!buf) return f->seek(len, SeekCur) ? len : 0;
    return f->read(buf, len);
}

int out(JDEC* jd, void* bitmap, JRECT* r) {
    Ctx* c = (Ctx*)jd->device;
    const uint16_t* px = (const uint16_t*)bitmap;
    int left = r->left, tp = r->top, bw = r->right - r->left + 1, bh = r->bottom - r->top + 1;
    if (c->to) {   // P-2026-11-29.43: stretched as it decodes
        int dw, dh;
        Wallpaper::stretchBlock(px, bw, bh, r->left, r->top, c->side, c->to, c->crop, c->big, left, tp, dw, dh);
        px = c->big; bw = dw; bh = dh;
        if (bw <= 0 || bh <= 0) return 1;
    }
    int top = c->y + tp;
    if (top > c->y1) { c->stopped = true; return 0; }        // below the box: done
    const int sx = c->x + left, sx1 = c->x + left + bw - 1, sy1 = c->y + tp + bh - 1;
    if (top < c->y) { px += (c->y - top) * bw; top = c->y; }   // rows cut above the box
    const int x0 = sx > c->x ? sx : c->x, x1 = sx1 < c->x1 ? sx1 : c->x1;
    const int y1 = sy1 < c->y1 ? sy1 : c->y1;
    if (x0 > x1) return 1;
    for (int y = top; y <= y1; y++)
        Display::pushImage(x0, y, x1 - x0 + 1, 1, (uint16_t*)(px + (y - top) * bw + (x0 - sx)));
    return 1;
}

}  // namespace

namespace JpegThumb {

bool draw(const char* path, int expectW, int expectH, uint8_t scale, int x, int y, int w, int h, int to, int crop) {
    if (!Display::clipHits(x, y, w, h)) return true;
    constexpr size_t kWork = TJPGD_WORKSPACE_SIZE;
    const size_t big = to ? Wallpaper::kStretchMax * Wallpaper::kStretchMax * sizeof(uint16_t) : 0;
    if (ESP.getMaxFreeBlockSize() < kWork + big + 1024) Display::releaseFont();
    uint8_t* work = (uint8_t*)malloc(kWork + big);
    if (!work) return false;
    File f = LittleFS.open(path, "r");
    bool ok = false;
    if (f) {
        int cx, cy, cw, ch;
        Display::clipRect(cx, cy, cw, ch);
        const int bottom = y + h - 1, clipBottom = cy + ch - 1;
        Ctx c{&f, x, y, x + w - 1, bottom < clipBottom ? bottom : clipBottom, false, expectW >> scale, to, crop,
              to ? (uint16_t*)(work + kWork) : nullptr};
        JDEC jd;
        jd.swap = 0;
        JRESULT r = jd_prepare(&jd, in, work, kWork, &c);
        if (r == JDR_OK && jd.width == expectW && jd.height == expectH) {
            const bool sw = tft.getSwapBytes();
            tft.setSwapBytes(true);                  // the decoder emits native-order RGB565
            // The rows above the clip are not decoded to pixels (lib_patch.py); stretched: as before (all rows).
            if (!to && cy > y) jd_skip_above = (uint16_t)((cy - y) << scale);
            r = jd_decomp(&jd, out, scale);
            jd_skip_above = 0;
            tft.setSwapBytes(sw);
            ok = r == JDR_OK || (r == JDR_INTR && c.stopped);
        }
        f.close();
    }
    free(work);
    return ok;
}

}  // namespace JpegThumb
