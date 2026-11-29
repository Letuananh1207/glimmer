#!/usr/bin/env python3
"""Generate the XP colour icons drawn at real pixels from the panel design sources.

- src/ui/desk_icons.h  — desktop icons Codex (Command Prompt), Ảnh (My Pictures), Thùng rác (Recycle Bin), 32×23
  (P-2026-11-26.19, source/XP-Desk-Icons.dc.html).
- src/ui/warn_icon.h  — XP's warning triangle 24×21 (P-2026-11-26.23, source/XP-Weather-Error.dc.html).
- src/ui/start_icons.h — the Start menu's icons (P-2026-11-26.20, source/XP-Start-All.dc.html): user picture Clawd,
  pinned Clawd ×2, 16-px program / place icons, the All Programs arrow, Restart / Turn off buttons.

Each <svg> is found by its position in the source; each <path fill="#RRGGBB"> is one colour, its `M x y h w v1 h-w z`
pieces are horizontal runs. Cells with no path are transparent. Output per icon: a palette (RGB565), runs
{x, y, w, colour index}, and its size, in flash.

    python tools/deskicons.py
"""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "design/panel/source"

SETS = [
    ("XP-Desk-Icons.dc.html", "src/ui/desk_icons.h", "DeskIcons", "P-2026-11-26.19", [
        ("Codex", 24, 56), ("Photo", 24, 104), ("Trash", 24, 152),
    ]),
    ("XP-Start-All.dc.html", "src/ui/start_icons.h", "StartIcons", "P-2026-11-26.20", [
        ("UserClawd", 9, 11), ("PinClawd", 3, 39), ("Photo", 6, 102), ("Weather", 6, 121), ("Clock", 6, 141),
        ("AllArrow", 138, 171), ("Desktop", 156, 40), ("Stats", 156, 61), ("Settings", 156, 90),
        ("AddRemove", 156, 111), ("Device", 156, 132), ("Restart", 8, 194), ("Power", 165, 194),
        ("SmallClawd", 154, 69), ("SmallCodex", 154, 88),
    ]),
    ("XP-Weather-Error.dc.html", "src/ui/warn_icon.h", "WarnIcon", "P-2026-11-26.23", [
        ("Warn", 14, 52),
    ]),
    # P-2026-11-28.28–.32: Task Manager, Calculator, Explorer (My Computer, drive, folder, Recycle Bin empty / full).
    # A 4th field names another source file of the set.
    ("XP-TaskMgr-Apps.dc.html", "src/ui/xp_icons.h", "XpIcons", "P-2026-11-28.28–.32", [
        ("TaskMgr", 4, 3),
        ("Calc", 4, 3, "XP-Calc.dc.html"),
        ("Computer", 4, 3, "XP-Explorer-Computer.dc.html"),
        ("Drive", 10, 50, "XP-Explorer-Computer.dc.html"),
        ("Folder", 10, 160, "XP-Explorer-Computer.dc.html"),
        ("TrashSmall", 4, 3, "XP-Explorer-TrashEmpty.dc.html"),
        ("TrashSmallFull", 4, 3, "XP-Explorer-Trash.dc.html"),
        ("TrashFull", 24, 152, "XP-Desk-TrashFull.dc.html"),
        ("Globe", 4, 3, "XP-Region.dc.html"),          # P-2026-11-29.34 Vùng và ngôn ngữ
        # P-2026-11-29.35: Xếp bài / Ghi chú title icons; the suits 7 / 14 px (one colour: drawn in any colour).
        ("Sol", 4, 3, "XP-Sol-Play.dc.html"), ("FreeCell", 4, 3, "XP-FC-New.dc.html"),   # P-2026-11-29.41
        ("Help16", 4, 3, "XP-Help-Contents.dc.html"), ("HelpHome", 112, 26, "XP-Help-Contents.dc.html"),   # P-.42
        ("Note", 4, 3, "XP-Note.dc.html"),
        ("Heart7", 59, 29, "XP-Sol-Play.dc.html"), ("Heart14", 46, 46, "XP-Sol-Play.dc.html"),
        ("Spade7", 158, 29, "XP-Sol-Play.dc.html"), ("Spade14", 145, 46, "XP-Sol-Play.dc.html"),
        ("Club7", 26, 99, "XP-Sol-Play.dc.html"), ("Club14", 13, 116, "XP-Sol-Play.dc.html"),
        ("Diamond7", 92, 79, "XP-Sol-Play.dc.html"), ("Diamond14", 79, 96, "XP-Sol-Play.dc.html"),
        # P-2026-11-29.36: Start's Đăng xuất key, the Log Off box's Chuyển / Đăng xuất 32.
        ("LogOff16", 8, 194, "XP-Start-Final.dc.html"),
        ("Users32", 52, 90, "XP-LogOff.dc.html"), ("Key32", 148, 90, "XP-LogOff.dc.html"),
        # P-2026-11-29.36: Picture Viewer's buttons, the slide show's bar.
        ("PicPrev", 73, 194, "XP-Photo-Viewer.dc.html"), ("PicNext", 97, 194, "XP-Photo-Viewer.dc.html"),
        ("PicShow", 127, 194, "XP-Photo-Viewer.dc.html"), ("PicDel", 157, 194, "XP-Photo-Viewer.dc.html"),
        ("PicPause", 149, 9, "XP-Photo-Slideshow.dc.html"), ("PicClose", 215, 9, "XP-Photo-Slideshow.dc.html"),
        # P-2026-11-29.36: Explorer's Standard Buttons (Tiến off = the grey one; on = Quay lại mirrored).
        ("ExpBack", 6, 44, "XP-Explorer-Bar.dc.html"), ("ExpFwdOff", 94, 44, "XP-Explorer-Bar.dc.html"),
        ("ExpUp", 116, 44, "XP-Explorer-Bar.dc.html"), ("ExpViews", 144, 44, "XP-Explorer-Bar.dc.html"),
        # P-2026-11-29.44 XP-DeskXP: the desktop's system icons 32×28, the shortcut arrow 9×9, Tài liệu của tôi /
        # Kết nối mạng 16-px title icons, My Pictures' folder 32×23, the wireless connection 32×28 + its waves.
        ("DeskDocs", 24, 4, "XP-Desk-XPIcons.dc.html"), ("DeskComputer", 24, 64, "XP-Desk-XPIcons.dc.html"),
        ("DeskNet", 24, 116, "XP-Desk-XPIcons.dc.html"), ("Shortcut", 22, 179, "XP-Desk-XPIcons.dc.html"),
        ("Docs16", 4, 3, "XP-Explorer-Docs.dc.html"), ("PicFolder", 10, 86, "XP-Explorer-Docs.dc.html"),
        ("Net16", 4, 3, "XP-Net-Status.dc.html"),
        ("NetConn", 12, 86, "XP-Explorer-Net.dc.html"), ("NetWave", 38, 86, "XP-Explorer-Net.dc.html"),
        # P-2026-11-29.45 XP-Run: Chạy 16 (Start) / 32 (the box), the error 32, the magnifier 16 (Tìm kiếm).
        ("Run16", 156, 164, "XP-Start-RunSearch.dc.html"), ("Search16", 156, 143, "XP-Start-RunSearch.dc.html"),
        ("Run32", 16, 78, "XP-Run.dc.html"), ("Err32", 18, 100, "XP-Run-Error.dc.html"),
        # P-2026-11-29.46 XP-WMP: Media Player 16, a video 16, Video của tôi 32×23, the round buttons (Phát 24, small 18)
        # and their glyphs, the speaker, the warning 32 (Không kết nối được).
        ("Wmp16", 4, 3, "XP-WMP-Playing.dc.html"), ("Video16", 6, 44, "XP-WMP-Library.dc.html"),
        ("VideoDir", 10, 116, "XP-Explorer-DocsVideo.dc.html"),
        ("PlayBtn", 6, 189, "XP-WMP-Playing.dc.html"), ("PauseGlyph", 16, 197, "XP-WMP-Playing.dc.html"),
        ("PlayGlyph", 16, 197, "XP-WMP-Paused.dc.html"), ("SmallBtn", 36, 192, "XP-WMP-Playing.dc.html"),
        ("StopGlyph", 43, 199, "XP-WMP-Playing.dc.html"), ("PrevGlyph", 65, 198, "XP-WMP-Playing.dc.html"),
        ("NextGlyph", 87, 198, "XP-WMP-Playing.dc.html"), ("Speaker", 150, 197, "XP-WMP-Playing.dc.html"),
        ("Warn32", 18, 74, "XP-WMP-NoPhone.dc.html"),
    ]),
]


def rgb565(h):
    r, g, b = int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16)
    return (r >> 3) << 11 | (g >> 2) << 5 | b >> 3


def icon(html, left, top):
    m = re.search(rf'<svg[^>]*left: {left}px; top: {top}px;[^>]*width="(\d+)" height="(\d+)" '
                  rf'viewBox="0 0 (\d+) (\d+)"[^>]*>(.*?)</svg>', html, re.S)
    assert m, f"icon at ({left}, {top}) not found"
    w, h, vw, vh, body = m.groups()
    assert (w, h) == (vw, vh), f"icon at ({left}, {top}) is scaled"
    pal, runs = [], []
    for fill, d in re.findall(r'<path fill="#([0-9A-Fa-f]{6})" d="([^"]*)"', body):
        idx = len(pal)
        pal.append((fill.upper(), rgb565(fill)))
        for x, y, rw in re.findall(r"M(\d+) (\d+)h(\d+)v1h-\d+z", d):
            runs.append((int(x), int(y), int(rw), idx))
    runs.sort(key=lambda r: (r[1], r[0]))
    merged = []   # 1-px pieces of one colour side by side become one run (fewer fillRects)
    for x, y, rw, i in runs:
        if merged and merged[-1][1] == y and merged[-1][3] == i and merged[-1][0] + merged[-1][2] == x:
            px, py, pw, pi = merged[-1]
            merged[-1] = (px, py, pw + rw, pi)
        else:
            merged.append((x, y, rw, i))
    return int(w), int(h), pal, merged


def emit(src, out, ns, code, icons):
    html = (SRC / src).read_text(encoding="utf-8")
    parts = []
    for name, left, top, *other in icons:
        w, h, pal, runs = icon((SRC / other[0]).read_text(encoding="utf-8") if other else html, left, top)
        assert len(pal) < 256 and all(x + rw <= w and y < h for x, y, rw, _ in runs), name
        pal_s = ",\n    ".join(f"0x{c:04X}  /* #{hx} */" for hx, c in pal)
        run_s = ",\n    ".join(", ".join(f"{{{x}, {y}, {rw}, {i}}}" for x, y, rw, i in runs[k:k + 6])
                               for k in range(0, len(runs), 6))
        parts.append(f"""// {name}: {w}×{h}, {len(pal)} colours, {len(runs)} runs
static const uint16_t k{name}Pal[] PROGMEM = {{
    {pal_s}
}};
static const Run k{name}Runs[] PROGMEM = {{
    {run_s}
}};
constexpr int k{name}RunCount = {len(runs)}, k{name}W = {w}, k{name}H = {h};
""")
    text = f"""// GENERATED by tools/deskicons.py from design/panel/source/{src} ({code})
// — do not edit by hand. XP colour icons at real pixels: horizontal runs of one palette colour; cells with no run
// are transparent (what is under them shows).
#pragma once
#include <stdint.h>
#ifndef PROGMEM
#define PROGMEM
#endif

namespace {ns} {{
struct Run {{ uint8_t x, y, w, c; }};

{chr(10).join(parts)}}}  // namespace {ns}
"""
    (ROOT / out).write_text(text, encoding="utf-8", newline="\n")
    print(f"{out}: {', '.join(i[0] for i in icons)}")


if __name__ == "__main__":
    for s in SETS:
        emit(*s)
