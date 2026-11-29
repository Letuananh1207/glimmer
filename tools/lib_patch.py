# PlatformIO pre-script for [env:nodemcuv2]: two speed patches and one size patch to libraries, for the cursor repaints (each moves
# redraw the window under the cursor into a small sprite clipped to the cursor's box).
#
# 1. TFT_eSPI smooth fonts: a glyph wholly outside the viewport is skipped before its bitmap is read from LittleFS
#    (seek + malloc + a read per row). Measured before: Claude / Explorer / Trợ giúp 35–60 ms a cursor move.
# 2. TJpgDec (tjpgd.c): MCUs wholly above the rows wanted (`jd_skip_above`, source pixels, set by the caller around
#    jd_decomp) are only Huffman-decoded (the stream is sequential) — no IDCT, no colour conversion, no output.
#    Measured before: Ảnh / Explorer thumbnails 40–60 ms a cursor move.
# 3. TFT_eSPI's smooth-font file system defaults to the global SPIFFS: with -D NO_GLOBAL_SPIFFS (LittleFS only) it
#    defaults to LittleFS instead — the SPIFFS code (~29 KB of flash) is no longer linked. glimmer always passes LittleFS.
#
# Idempotent (a marker says it is done); a reinstalled library is patched again on the next build.
import os
Import("env")

LIBDEPS = os.path.join(env.subst("$PROJECT_LIBDEPS_DIR"), env.subst("$PIOENV"))


def patch(rel, mark, pairs):
    path = os.path.join(LIBDEPS, *rel)
    if not os.path.exists(path):
        print("lib_patch: " + path + " missing — not patched")
        return
    src = open(path, encoding="utf-8", errors="surrogateescape").read()
    if mark in src:
        return
    for a, b in pairs:
        if src.count(a) != 1:
            print("lib_patch: anchor not found once in " + rel[-1] + " — not patched")
            return
        src = src.replace(a, b, 1)
    open(path, "w", encoding="utf-8", errors="surrogateescape", newline="\n").write(src)
    print("lib_patch: " + rel[-1] + " patched")


FONT_MARK = "// glimmer: skip a glyph outside the viewport"
FONT_ANCHOR = "    if (cursor_x == 0) cursor_x -= gdX[gNum];\n"
patch(("TFT_eSPI", "Extensions", "Smooth_font.cpp"), FONT_MARK, [(FONT_ANCHOR, FONT_ANCHOR + "    " + FONT_MARK + """ (tools/lib_patch.py)
    if (!_fillbg) {
      const int32_t gx = cursor_x + gdX[gNum] + _xDatum, gy = cursor_y + gFont.maxAscent - gdY[gNum] + _yDatum;
      if (gx >= _vpW || gx + gWidth[gNum] <= _vpX || gy >= _vpH || gy + gHeight[gNum] <= _vpY) {
        cursor_x += gxAdvance[gNum];
        bg_cursor_x = cursor_x;
        last_cursor_x = cursor_x;
        return;
      }
    }
""")])

JPG_MARK = "/* glimmer: jd_skip_above */"
patch(("TJpg_Decoder", "src", "tjpgd.c"), JPG_MARK, [
    ("static JRESULT mcu_load (", JPG_MARK + """ /* tools/lib_patch.py: MCUs wholly above this source row are not output */
uint16_t jd_skip_above = 0;
static uint8_t jd_skip_idct = 0;

static JRESULT mcu_load ("""),
    ("\t\t\tif (JD_FORMAT != 2 || !cmp) {", "\t\t\tif (!jd_skip_idct && (JD_FORMAT != 2 || !cmp)) {"),
    ("""			rc = mcu_load(jd);					/* Load an MCU (decompress huffman coded stream, dequantize and apply IDCT) */
			if (rc != JDR_OK) return rc;
			rc = mcu_output(jd, outfunc, x, y);	/* Output the MCU (YCbCr to RGB, scaling and output) */""",
     """			jd_skip_idct = (uint8_t)(y + my <= jd_skip_above);	/* glimmer: above the rows wanted */
			rc = mcu_load(jd);					/* Load an MCU (decompress huffman coded stream, dequantize and apply IDCT) */
			if (rc != JDR_OK) { jd_skip_idct = 0; return rc; }
			if (jd_skip_idct) { jd_skip_idct = 0; continue; }
			rc = mcu_output(jd, outfunc, x, y);	/* Output the MCU (YCbCr to RGB, scaling and output) */"""),
])

FS_MARK = "// glimmer: LittleFS, no SPIFFS"
patch(("TFT_eSPI", "Extensions", "Smooth_font.h"), FS_MARK, [
    ("  fs::FS   &fontFS  = SPIFFS;", "  fs::FS   &fontFS  = LittleFS;   " + FS_MARK + " (tools/lib_patch.py)"),
])
patch(("TFT_eSPI", "Extensions", "Smooth_font.cpp"), FS_MARK, [
    ("    if(spiffs) fontFS = SPIFFS;", "    if(spiffs) fontFS = LittleFS;   " + FS_MARK),
])
patch(("TFT_eSPI", "Processors", "TFT_eSPI_ESP8266.h"), FS_MARK, [
    ("  #include <FS.h>\n", "  #include <FS.h>\n  #include <LittleFS.h>   " + FS_MARK + "\n"),
])
patch(("TJpg_Decoder", "src", "TJpg_Decoder.h"), FS_MARK, [
    ("    #define TJPGD_LOAD_FFS\n  #elif", "    #define SPIFFS LittleFS   " + FS_MARK + "\n    #define TJPGD_LOAD_FFS\n  #elif"),
])
