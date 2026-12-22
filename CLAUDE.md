# glimmer — collaboration notes for Claude Code

Hard-won facts from building this firmware, so future sessions don't re-walk
the same dead ends. Repo layout, house rules and CI: `AGENTS.md`. The
agent-facing card/MCP contract: `docs/AGENTS-GLIMMER.md`. Keep this tight.

**Android app (`app/`, Flutter)**: rules in `app/CLAUDE.md` — MVVM standard
(`.claude/skills/flutter-dev/`), `/lead`, `/loi`, `/guide`; a Stop hook and git
pre-commit run `app/tool/guard.dart`. App UI is design-first: drawn on the canvas
https://claude.ai/artifact/WzLqGhKvD1MYxqaiRkzq1r, exported to `design/` by a design session
(`/ui-design`, outside VS Code), applied to code by `/ui-apply`. This file is firmware-only.

## Hardware & build

- **Target**: GeekMagic SmallTV-Ultra — ESP8266 @ 160 MHz, 4 MB flash
  (`eagle.flash.4m1m.ld`, 1 MB LittleFS), ST7789 240×240. Backlight GPIO5 is
  **active-low PWM** (`analogWrite 0` = full bright). USB-C is power only.
- **No PSRAM, ~30 KB free heap** at idle. Never allocate a full 240×240 16bpp
  framebuffer (~115 KB). Literals in flash: `snprintf_P`/`PSTR`/`F()` — every
  plain `"…"` lands in RAM (`.rodata`). ArduinoJson keys / string values
  `d[F("key")] = F("…")`, responses `server.send_P(…, PSTR(…), PSTR(…))`,
  headers `addHeader(F(…), F(…))` (L-4: moving these to flash freed 2.1 KB).
  Check `pio run` `RAM:` before / after any change.
- **Build**: `pio run -e nodemcuv2` (firmware), `pio run -e nodemcuv2 -t buildfs`
  (LittleFS image, `data/` → `/`), `pio test -e native` (host tests).
  Version: `-D FW_VERSION` in `platformio.ini`.
- **mDNS** `glimmer-<last 2 MAC bytes hex>.local` (`deviceHost()`, `src/core/host.h`, L-10 — each display its own
  name; ≤ 0.23.0 all answered `glimmer.local` and hooks went to the wrong one). Also the Wi-Fi hostname and the NSD
  name (app: `glimmer*`); `/api/state` `host`, `/hook` header `X-Glimmer-Host` (the hook checks it). Setup AP
  `glimmer-setup` (open) at `192.168.4.1`.
  The log-on screen's QR (`Display::drawSetupQr`, `qr_payload.h`, R-WF-4) = `ricmoo/QRCode` built with
  `-D LOCK_VERSION=3` (else ~560 B of version tables land in RAM); native tests need `lib_compat_mode = off` +
  `tools/pio_native_cflags.py` (host gcc defaults to C23, which breaks its `typedef bool`).
- **LittleFS files**: `/config.json` (settings), `/usage.bin` (history ring),
  `/weather.json` (last-good weather), `/photos/p<N>.jpg` (skill `photo`),
  `/wallpaper.jpg` (desktop wallpaper), `/trash/*` + `/trash/index.bin` (Thùng rác), `/notes/*.txt` (Ghi chú), `/fonts/*.vlw`,
  `/web/*`. A filesystem flash replaces all of them.

## Flashing (OTA over HTTP)

`POST /update`, form field exactly `firmware` or `filesystem`
(`ESP8266HTTPUpdateServer`). Firmware flash keeps the filesystem; filesystem
flash replaces it. `pio run -e ota` (espota) does **not** work — no ArduinoOTA.

CI no longer runs on push (manual `workflow_dispatch` only), so the rolling
`latest` release may lag `main` — build locally unless a manual run was just
made. Otherwise —
`https://github.com/Letuananh1207/glimmer/releases/download/latest/{firmware,littlefs}.bin`.
Build locally only for uncommitted changes.

**Firmware only** (no `data/` changes): just
`curl -F "firmware=@firmware.bin" http://<ip>/update`.

**Firmware + filesystem, preferred: bake the config in (no AP).** The device
keeps its config and never drops to the setup AP.

```bash
IP=<device-ip>; S=$(mktemp -d)            # scratch dir — will hold secrets
curl -sf -o "$S/cfg.json" http://$IP/api/export
jq -e '.wifi_ssid' "$S/cfg.json"          # raw config.json (snake_case keys);
                                          # camelCase/"***" = no config file, stop
cp -R data "$S/fs" && cp "$S/cfg.json" "$S/fs/config.json"
pio run -e nodemcuv2
PLATFORMIO_DATA_DIR="$S/fs" pio run -e nodemcuv2 -t buildfs
curl -F "firmware=@.pio/build/nodemcuv2/firmware.bin"   http://$IP/update
# wait for it to come back (curl --max-time poll on /api/state), then:
curl -F "filesystem=@.pio/build/nodemcuv2/littlefs.bin" http://$IP/update
trash "$S"                                # delete the secrets copy
pio run -e nodemcuv2 -t buildfs           # rebuild the normal (config-free) image
```

`PLATFORMIO_DATA_DIR` must be absolute. Usage history, the weather cache and
the user's **photos** are still lost (they live on the FS); history refills
over 7 days, photos and the wallpaper must be re-uploaded (`GET /api/photos`,
`GET /api/wallpaper` first to know).

**Fallback: restore via the setup AP.** Flash `littlefs.bin` as-is; the
device reboots into `glimmer-setup`. Join it, then:

```bash
curl -X POST -H 'Content-Type: application/json' \
     --data-binary @/tmp/glimmer-config-backup.json http://192.168.4.1/api/import
```

It reboots onto normal Wi-Fi. `/api/export` returns the raw config **with
secrets** (Wi-Fi password, keys) and is not auth-gated — treat backups as
secrets.

## VLW smooth fonts — the critical gotchas

1. **Path**: `Display::useFont(name)` calls `tft.loadFont("fonts/<name>",
   LittleFS)`; TFT_eSPI prepends `/` and appends `.vlw` → `/fonts/<name>.vlw`.
2. **Filesystem**: one-arg `tft.loadFont(name)` defaults to SPIFFS — a silent
   fail here. Always pass `LittleFS`.
3. **Silent failure**: a missing file prints to Serial and returns; later
   `drawString` uses the last loaded font, or GLCD 5×7. This ate days.
4. **Glyphs**: ASCII 0x20–0x7E + `°` + `·` (`EXTRA`) + all 134 Vietnamese
   letters (`VIET`) in every font except VT323-86 (digits only). Only fonts
   DRAWN with Vietnamese are used — VT323 and JetBrains Mono; accents
   synthesized onto Silkscreen/DM Mono never looked tidy and were dropped.
   `genfonts.py` refuses a font that lacks a letter. No `…`: write `...`.
   Missing glyphs are skipped silently — check with `tools/vlwpreview.py`
   (renders like the panel). The JBMono files carry the line box of the
   font each replaced (DMMono-11 → JBMono-11, Silkscreen-12/16 →
   JBMono-12B/16B, PixelifySans-14 → JBMono-13) so layouts did not move;
   TFT_eSPI recomputes `maxDescent` from glyphs > U+00FF, so a deeper
   glyph changes the line height of every string in that font.
5. **Heap**: `Api::tlsGetStream` calls `Display::releaseFont()` (frees ~3–5
   KB; 231 glyphs × 12 B of metrics) before every TLS handshake (~25 KB
   peak). Keep that.

## Vietnamese UI

- Device strings are Vietnamese UTF-8 literals in source (GCC is fine).
  Fixed `char[N]` are **bytes**: an accented letter is 2–3. Truncate with
  `Utf8::copy` / `Utf8::prevChar` (`src/data/utf8.h`), never bare
  `snprintf`/`strncpy` on text that can hold Vietnamese; case-map with
  `Utf8::upper` / `Utf8::sentence` (ASCII-only `-= 32` corrupts it).
- Short units: `P` phút, `G` giờ, `NG` ngày (`shortDuration`,
  `formatCountdown`); 12 h suffix `SA`/`CH` and dates via `ClockFmt`.
- API/MCP/JSON values and hook-generated card titles (`APPROVAL NEEDED`,
  `DONE`…) stay English; `ch_attention.cpp` translates them on screen.
- Before shipping a label, measure it against its slot (status title ≈ 88
  px, right meta ≈ 72 px) — Vietnamese runs longer than the English did.
6. **In flash too**: JBMono-11 and JBMono-12B (`src/ui/font_flash.h`, `tools/fontflash.py` — rerun after
   regenerating them): `useFont` loads them with `loadFont(array)` — a switch ~1 ms instead of ~13 ms, glyphs read
   without file seeks (+36 KB flash). **Flash** (2026-11-29, 94.9 → 90.4 %): no TFT_eSPI bitmap fonts 2/4/6/7 / GFXFF (every string is VLW; GLCD stays as the silent fallback) and `-D NO_GLOBAL_SPIFFS` — `tools/lib_patch.py` points TFT_eSPI's / TJpg_Decoder's default file system at LittleFS, so ~29 KB of SPIFFS code is no longer linked. **Library speed patches** (`tools/lib_patch.py`, pre-script, idempotent):
   TFT_eSPI skips a smooth-font glyph wholly outside the viewport before reading it; TJpgDec decodes MCUs above
   `jd_skip_above` (set around `jd_decomp` by photos / jpeg_thumb / wallpaper) without IDCT / output. Cursor repaint
   cost per window: `-D GLIMMER_PROF` adds `/api/state` `prof` (µs: tick, begin, draw, taskbar, menu, push, fonts,
   #fonts). In a `draw()`, guard each text / file read with `Display::clipHits` and read slow things (LittleFS info,
   dir walks, whole files) only when `!Display::repainting()` — measured 2026-11-29: Trợ giúp 67 → 4 ms, Explorer
   83–103 → 10–23 ms.
7. **Shipped** (`data/fonts/`): JBMono-11/13/12B/16B, VT323-32/44/86. The
   generator also builds VT323-110 (unused) — don't ship unused ones (1 MB FS).

**VLW format** (verified against TFT_eSPI `Smooth_font.cpp`, big-endian):
header 24 B — u32 glyphCount, version (=11), fontSize, reserved, ascent,
descent. Per glyph 28 B, sorted by codepoint — u32 codepoint, height, width,
xAdvance, i32 dY (baseline→top, +up), i32 dX, u32 reserved. Then each
glyph's w×h grayscale bytes. Runbook: `.claude/skills/regenerate-fonts/SKILL.md`.

## Display polarity / panel quirks

- `tft.invertDisplay(true)` is required; off = cream/washed colours. Exposed
  as `settings.invertDisplay` in case a panel revision differs.
- Theme `BG = 0x0000`: the design's `#0E0D12` reads cyan-grey on this panel.

## Channels & PARTIAL REDRAW DISCIPLINE

- `channel.h`: `Channel { name, enabled, draw, tick }`; `kChannels[]` in
  `main.cpp` registers them. **No rotation** (P-2026-11-26.14): the screen
  shows what the app opened until it opens something else; agent cards still
  interrupt, then the top window (else the desktop) comes back
  (`recomputeActive()`). Boot lands on the desktop as soon as it can show.
  P-2026-11-29.36: the Photo window = XP's Picture and Fax Viewer and does NOT step by itself (Ảnh trước / Ảnh sau /
  Trình chiếu / Xoá buttons, ← →, Delete); only its **slide show** (system channel `Slideshow`, black, no taskbar, a bar
  + the pointer while the mouse moves, gone after 3 s) steps every `channelSec`. Ảnh trước asks the app
  `/p/<key>/prev?before=<id>` (an older app: 404 → stays). Start / desktop (P-.36): see Start lists; the Recycle Bin sits
  in the bottom-right corner (206, 158); **XP's menu bar** (`XP::menuBar`, `XPCore::menuBarX/Hit`, items 7 × chars + 8
  wide, (2, 22, 236×18)) on Máy tính bỏ túi (Sửa · Xem · Trợ giúp), Xếp bài (Trò chơi · Trợ giúp) and Trình quản lý tác vụ
  (Tệp · Tùy chọn · Xem · Cửa sổ · Trợ giúp; `XP::tabs(..., top 44)`, page 134 tall, gauges 4 steps), Explorer, Ghi chú,
  Dò mìn. **Drop-downs** (P-2026-11-29.37 XP-Drop): one kind `MENU_DROP` + `Menu.drop` (`Drop::Menu`), its sub-menu in
  `Menu.folder` / `fitem`; rows in flash (`drop_core.h`: label id = command, `Drop::build(menu, Ctx)` fills dim / ✓ / •
  from the window), drawn by `XPMenu::drop`, worked by `InputCore::dropClick` / `dropKey` and `main.cpp dropDo`; closing
  repaints only the boxes + the bar (`XPMenu::dropRects`). `Drop::Built` / `Ctx` have no member defaults and `Scene` keeps
  only the menu ids — a struct with defaults is copied from a RAM template (L-4 style, measured). Máy tính bỏ túi: Chép /
  Dán (`State.clip`), Nhóm chữ số; Trình quản lý tác vụ: Thu nhỏ khi dùng (on), Tốc độ cập nhật 0.5 / 1 / 4 s / dừng,
  Làm mới ngay, Cửa sổ › Thu nhỏ / Đưa lên trước (RAM only); Trợ giúp › Giới thiệu <tên> (P-2026-11-29.38) = XP's About box
  (`xp_about.cpp`, `g_about` in main.cpp: a dialog of its window — drawn after its draw() / in repaintRect, the window's
  tick() and hot rings wait, only OK / × / Enter / Esc / Alt+F4 work, the taskbar and Alt+Tab still do; numbers read
  when it opens; `/api/state` `about`); **Thuộc tính** (P-2026-11-29.39, `ch_props.cpp`, pure `props_core.h`, system
  program `PROG_PROPS` "Props": one window, one object — a photo, a Thùng rác file, a desktop program, Thùng rác, the
  taskbar; title / icon via `XPCore::propsTitle()` / `propsIcon()`; opened from the file menus, Explorer › Tệp, the
  icon menus, the taskbar menu; read-only except the taskbar's Hiện đồng hồ (OK / Áp dụng save `trayClock`); its
  taskbar previews are the real taskbar drawn through `Display::beginOffset`); Start › Đăng xuất → `MENU_LOGOFF` box → logged off = the `LogOn` channel (XP's
  welcome, `Display::drawLogOn`; its user tile → the desktop, Tắt máy tính → the turn-off box).
- **No packs, no Codex** (2026-11-29, bạn chốt): every XP program is always there (no `skills_on`, no Thêm / gỡ
  chương trình); a channel shows when its `enabled()` says so. **Claude is only on a display with a Claude key**
  (`XPCore::claudeOn()` = `claudeKey` set, kept by `main.cpp`): the desktop shortcut, Start's pin, Claude / Xu hướng /
  Tác tử and Cài đặt › Thẻ agent come and go with it — one firmware for every display, the others never show Claude.
  No Codex / AI hôm nay / Setup channel, no `codex*` settings, no OpenAI status. `/api/state` still reports `skills` /
  `skills_on` (all; `agent` only with the key) for apps before that. New program = `XPCore::Prog` + Start rows
  (`PointerCore::startLayout`, `XPCore::installed`) + its channel.
- **Start lists** (P-2026-11-27.25, P-2026-11-29.33, P-2026-11-29.36): left column = pinned Claude (maker Anthropic
  under it; with a Claude key; a rule at y 67) + the **3 programs opened last** (32-px icons, rows 30 tall from y 71, 38
  without the pin); right column
  Ảnh · Máy tính · — · Cài đặt; bottom Đăng xuất · Tắt máy (`XPCore::noteRecent` in `mainShowChannel`, RAM; Máy tính bỏ túi counts too; filled Ảnh, Thời tiết, Đồng hồ,
  Dò mìn, Xu hướng, Agents); All Programs (144, 2, 96 wide) = as XP, folders first —
  **Phụ kiện ▸** (Ghi chú, Máy tính bỏ túi) and **Trò chơi ▸** (Dò mìn, Xếp bài; P-2026-11-29.35: 2 items, menu 44 tall) — then every installed program; **no Thêm / gỡ** there
  (it opens from Cài đặt). A folder's menu opens to the **left** (5, 2 + 20k, 140×24) after the pointer rests
  400 ms on its row (XP's MenuShowDelay) or at once on a click; `Control::Menu.folder` / `fitem`; closing it
  repaints only its box. Keys (as XP): → / Enter on Tất cả chương trình opens it (first row lit), ↑ ↓ walk its rows,
  → / Enter on a folder opens it, ← / Esc close one level (`ACT_START_NAV`). Icons: `tools/minesicons.py` → `src/ui/mines_icons.h` (cut from the P-.25 artboards).
- **Dò mìn** (`ch_mines.cpp`, `mines_core.h`, P-2026-11-27.25): **the app keeps the game** (mines, flood
  open, win / loss); `POST /api/mines {board: 81 chars '.' 'F' 'P' '0'..'8' 'M' 'X' 'W', face, left, secs,
  run}` → the device repaints only the changed cells / face / LED and runs the seconds itself;
  `/api/state` `mines` (present = this firmware draws it). No `?` (P-.25). P-2026-11-29.37: XP's menu bar Trò chơi ·
  Trợ giúp, cells 15 px from (52, 75), counters (49, 42), face (107, 43); Trò chơi › Ván mới = the face.
- **More XP programs** (P-2026-11-28.28–.32): **the app is the computer** — it keeps the state / arithmetic and
  sends a view; the device draws, repaints only what changed, and lights its own buttons under the cursor
  (`chXPointer` from `pointerTick`, XP's hot ring, `XP::pushButton`). Colour 16-px icons: `src/ui/xp_icons.h`
  (`tools/deskicons.py`), `XPCore::colorIcon`. System windows (no skill, not in Start's "hay dùng"):
  **TaskMgr** (`POST /api/taskmgr {tab, sel}`; CPU % = the share of each second `loop()` is outside its
  `delay(10)`, histories 38/38/48 B in RAM, `perf_core.h`), **Display** (Thuộc tính màn hình: `POST /api/display`
  = the app's pending values, OK / Áp dụng = its `POST /api/settings`; setting `wallpaperMode` 0 (Không) =
  #004E98 / 1 Đồi xanh = fallback / 2 your photo; preview = wallpaper at 1/4 via `jpeg_thumb.cpp`),
  **Explorer** (Máy tính / Ảnh của tôi / Thùng rác, `POST /api/explorer {place, sel, top, confirm, do}`; P-2026-11-29.36: XP's menu bar (inert) + Standard Buttons y 40–63 — Quay lại / Tiến = `ExplorerCore::go` / `goBack` / `goForward`, 4 places each in `View`, Lên / Backspace = `goUp`, Alt+← →; Ảnh của tôi 3 a row, scroll bar (222, 64, 16×132) = `XP::vScroll`;
  deleting a photo = rename into `/trash/` (≤ 16, `trash.cpp`), the desktop bin shows full; a right click on a file
  selects it and opens its **file menu** (P-2026-11-29.33, `MENU_FILE_PHOTO` 142×86: **Mở** · Đặt làm hình nền (dim) ·
  Xoá → Xác nhận xoá · Thuộc tính (dim); `MENU_FILE_TRASH` 112×93: Khôi phục · Cắt (dim) · Xoá → "Xoá hẳn '<tên>'?"
  (`Trash::remove`, also Delete on a bin row) · **Thuộc tính** (dim); kept right ≤ 236, bottom ≤ 195; `/api/state`
  `menu: "file"` + `menu_place`). **Calc** (skill `fun`, `POST /api/calc {display, error, mem, down}`; Start ›
  Phụ kiện). P-2026-11-29.44: places **Tài liệu của tôi** (`PLACE_DOCS`: Ảnh của tôi, Ghi chú "<N> tệp" → the Ghi chú
  window with its Mở box) and **Kết nối mạng** (`PLACE_NET`: Kết nối không dây → Trạng thái kết nối); Máy tính › Thư mục
  shows Tài liệu của tôi; Lên: Ảnh của tôi → Tài liệu của tôi, Tài liệu / Kết nối mạng → Màn nền (the window closes).
  **Trạng thái kết nối** (`ch_netstat.cpp`, pure `netstat_core.h`, system `PROG_NETSTAT` "NetStatus"): Chung (state,
  SSID, time since the link came up = `mainWifiSince()`, channel, 5 RSSI bars) / Hỗ trợ (DHCP, IP, mask, gateway,
  `deviceHost()`), Đóng; **Sửa chữa** = the watchdog's in-place reconnect (`prepareSta` + `WiFi.begin`, never
  `ESP.restart()`). **Alt+Tab** = menu kind `alttab` + `sel` (`xp_alttab.cpp`; order = top window, then newest opened;
  `/api/state` `alttab`). **P-2026-11-29.34** (`ch_cpl.cpp`, pure `cpl_core.h`, state `g_cpl` in RAM, reset when a
  window opens): **Cài đặt** = Control Panel (Start › Cài đặt; double click: Hiển thị → Display, Ngày và giờ → Clock,
  Vùng, Thẻ agent (with a Claude key; `Cpl::itemCount()`); no Thêm / gỡ since 2026-11-29), **Vùng và ngôn ngữ** (`clock24h`) and **Thẻ agent**
  (`pinApprovals`, `showAgents`, `agentNightShow`) with OK / Hủy / Áp dụng as Display. Right click on a desktop icon
  selects it + `MENU_ICON_PROG` (112: **Mở** · Tạo lối tắt / Xoá / Đổi tên / Thuộc tính dim) / `MENU_ICON_TRASH` (152:
  **Mở** · Dọn sạch Thùng rác → Explorer › Thùng rác with its confirm, dim when empty = `Menu.minimized`); `/api/state`
  `menu: "icon"`. P-2026-11-29.40: the desktop / taskbar menus' ▸ (Sắp xếp biểu tượng, Thanh công cụ) open drop_core
  sub-menus (`M_DESK_ARRANGE`, `M_BAR_TOOLBARS`) in `Menu.folder` / `fitem`, after 400 ms on the row or at once on a
  click / →; placed by `Drop::ctxParent` (no room either side → against the wider screen edge, over the parent).
  `Control::Windows::minMask` is 32-bit (PROG_COUNT ≤ 32). (Start has no Số liệu since P-.36: not in XP; the 7-day
  burn is the Xu hướng window.)
  **P-2026-11-29.35** (skill `fun`): **Xếp bài** (`ch_sol.cpp`, pure `sol_core.h`, `g_sol` ~90 B: all 52 cards in one array
  pile after pile; draw one, click to pick / click to place, double click → foundation, XP Standard score + clock, the
  device spots a win / no move left → Có / Không box; a new deal when the window opens while not running — the app has
  no F2) and **Ghi chú** (`ch_note.cpp`, `note_core.h`, view only: `/hook` Stop with a message → `Notes::add` writes
  `/notes/<project>.txt` (newest first, ≤ 4 KB, ≤ 8 files; the hook sends ≤ 400 chars since P-.35 — reinstall the hooks);
  streamed + wrapped at 30 chars on every paint, never whole in RAM; Tệp menu = `MENU_NOTE_FILE` (Mở... → the Mở box,
  Thoát), scroll ▲ ▼ / track / ↑ ↓). **FreeCell** (P-2026-11-29.41, skill `fun`, `ch_freecell.cpp`, pure
  `freecell_core.h`, `g_fc` ~146 B with one Hoàn tác snapshot): Microsoft's deals #1–32000 (LCG 214013 / 2531011 — #2026
  matches the design card for card), click to pick / click to place, double click → a free cell, runs of
  (free cells + 1) × 2^(empty columns), cards go up by themselves when nothing needs them, Chuyển tới cột trống box,
  win / no move boxes; Start › Trò chơi ▸ Dò mìn · FreeCell · Xếp bài (`PointerCore::folderItems`). **Trợ giúp và hỗ
  trợ** (P-2026-11-29.42, system `PROG_HELP` "Help", `ch_help.cpp`, pure `help_core.h`): 12 pages from
  `design/panel/docs/help_pages.txt` → `src/ui/help_pages.h` (`tools/helppages.py`: one flash blob, line kinds T / P / B /
  L, a link's page as 'A' + index), read line by line while drawing, clipped to the page through `Display::beginOffset`;
  Quay lại / Tiến (4 each) / Mục lục, links underlined + the hand cursor, scroll bar / ↑ ↓; every Chủ đề trợ giúp opens
  its program's page; Start right column + Trợ giúp.
  **Chạy... / Kết quả tìm kiếm** (P-2026-11-29.45, Start right column Tìm kiếm · Chạy... under Trợ giúp): the **edit
  box** (`textfield_core.h`, drawn by `XPRun::textBox`): ≤ 32 letters, caret 1×12 blinking 500 ms (only its column
  repaints, `XPRun::textCaret` = `beginRepaint` 1×12), ← → Backspace Delete, selected-all = typing replaces it; typed text
  (`'G' 'T'`) goes to the box with the caret (`typeText` in main.cpp). **Run box** (`xp_run.cpp`, pure `run_core.h`,
  `g_run` on the **heap only while up**): a box of the screen like the About box (drawn in `drawMenuOver` /
  `repaintRect`, the window's `tick()` and hot buttons wait, `/api/state` `run: open|error`); opens with the last command
  selected; the list under the field = history starting with the text (▾ = all, ↑ ↓, Enter / click picks), a 5-row list
  reaches over the taskbar (its `update()` waits); history ≤ 5 in **`/run.txt`** (read when it opens); commands
  (`RunCore::lookup`, folded with `Utf8::fold`: no case / marks) → else a program's window title → else a photo's name;
  a pack that is off = not found → "Không tìm thấy" box (OK → back, text selected). No Windows+R: the key datagram has
  no letter keys. **Kết quả tìm kiếm** (system `PROG_SEARCH` "Search", `ch_search.cpp`, pure `search_core.h`, `g_search`
  on the heap while the window is open, freed in `loop()`): Tìm / Enter searches photos, Thùng rác, notes, installed
  programs (≤ 24 hits, names kept), Tab field ↔ list, double click / Enter opens as Explorer would.
- **Windows Media Player** (P-2026-11-29.46, skill `fun` — bạn chốt, not a pack of its own; `ch_media.cpp`, pure
  `media_core.h`, link `media_net.cpp`; channels `Media` + `MediaFull` = full screen, no taskbar): the videos live on the
  phone; the app decodes, plays the sound on the phone and is the clock. Same server as the photo library (photo source
  host / port / key): `GET /v/<key>/list` (`id	seconds	title` lines ≤ 16), `GET /v/<key>/frame` (200 = baseline JPEG
  160×120 ≤ 10 KB with `Content-Length`, 204 = no picture; headers `X-State` play|pause|stop|buffer|end|error, `X-Id`,
  `X-Pos` / `X-Dur` ms, `X-Buffer`), `GET /v/<key>/cmd?do=play&id= | pause | resume | stop | seek&pos= | vol&v= |
  mute&on= | loop&on=`. One kept-alive connection while it plays; `mediaPump` asks a frame every 100 ms only while the
  window shows Đang phát (or the full screen) with nothing over it — measured 8–9 frames/s, ~2 KB frames, heap −4 KB while
  playing; frames decode from RAM (never written to flash), full screen ×1.5 while decoding (`decOut`); TLS jobs wait
  while a video plays. State `g_media` (~750 B) + the last frame on the heap while Media / Explorer › Video của tôi is
  open; closing sends `stop` (XP). No answer in 3 s → "Không kết nối được" box (Thử lại = default). Explorer ›
  Tài liệu của tôi: Ảnh · **Video của tôi** (`PLACE_VIDEOS`, Details) · Ghi chú; Start › Phụ kiện ▸ Media Player;
  Chạy `wmplayer`. Test without the app: a mock server (`mock_video.py` pattern: http.server, Pillow JPEGs). For the app (design 2026-11-29.17, R-VD-*): `/api/state` `media` is **always** there (`state: none` while closed = this firmware has Media Player); `POST /api/media {play: id}` = the app's ▶ — Media Player opens and shows it (no play command back, `mainMediaShow`); paused / stopped with Đang phát on screen it asks a frame once a second (the phone may play on; a miss then is quiet, an unchanged answer is not redrawn).
- **RAM rule for programs** (2026-11-29, 48 600 → 46 952 B): a program's state lives on the heap only while its window is open — `OnOpen<T>` in main.cpp (`g_sol`, `g_fc`, `g_calc`, `g_minesGame` are macros to `…Box.get()`; `loop()` drops them once the window is closed, as XP: closing a game / Máy tính bỏ túi loses it), Dò mìn's boards (`chMinesRelease`), Chạy / Tìm kiếm likewise; a menu context only peeks (`Box.p`). Tables of 32-bit pointers go to flash as they are (`kChannels`, `XPCore::progName`); tables with byte members go to flash and are read with `memcpy_P` (`XPCore::frameOf`, `XP_MEMCPY`).
- `draw(ctx)` — full repaint on activation, may `Display::clear()`.
- `tick(ctx)` — 5 Hz while active. **Never** `Display::clear()` /
  `tft.fillScreen()`. File-static caches with sentinels (`-1`, `-2.f`) +
  per-region `paintX()` helpers that clear only their band; `draw()` seeds the
  cache. References: `ch_clock.cpp`, `ch_weather.cpp`.
- **No animated transitions** — every switch is an instant cut, with exactly
  two exceptions (P-2026-11-26.16, XP-Open, user-approved): restoring a
  minimized window / minimizing one (the app's `_`, `/api/channel
  {"zoom":"min"}`) zooms the title bar between its taskbar button and the top
  (`XP::zoom`, 4 × 40 ms, **blocks loop ~160 ms**, `delay()` yields to Wi-Fi);
  and a window that just came up (not from a card / the night face, not a
  repaint) shows its empty frame + the wait cursor (`XP::emptyFrame`,
  `XPCore::frameOf`) for 200 ms, the content drawn from `loop()`
  (`drawDueContent`; no `tick()` meanwhile). Its taskbar button presses first:
  with the taskbar on screen `drawActive()` only `Taskbar::update`s changed
  buttons (full draw after Night / a system screen,
  `Display::systemScreenShown()`). Loading screens (Claude, Weather) = XP File Download: `XP::loading(label, source)` globe → flying paper →
  folder + "từ claude.ai" …, `loadingStep` moves paper / marquee / hourglass.
- **XP look** (P-2026-11-26.8/.9, `screen_specs.md` §17): every channel but
  Night is an XP window — `XP::window(title, icon, status)` (`xp.{h,cpp}`):
  title bar y 0–21, frame, body `Theme::XP::BODY` x 2–237 y 22–213 (content
  x 10–229, `Layout::XP_*`), optional status bar y 196–213. Components:
  `XP::progress` (9 blocks, pixelBar rule), `groupBox`, `field`, `dialog`,
  `loading`/`loadingStep`, `infoStrip`, `titleMeta` (`· cũ 14P`). `tick()`
  clear bands fill `XP::BODY`, never `BG`. Night + system screens stay black.
  The □ caption button is drawn off (`CAPTION_OFF`): windows never resize.
- **Clawd on the Claude window** (`ch_claude.cpp`, P-2026-11-26.13): top project Đang chạy → the GIF
  Clawd at work in x 132..229, y 22..83 — intro once (12 frames, GIF timings rounded up to the 200 ms
  tick: 3.0 s), then 3 typing frames × 200 ms (`clawd_work_core.h`, tested); bitmaps `src/ui/clawd_work.h`
  generated by `tools/clawdwork.py` from token `themeXP.clawdWork.frames`. Xong / empty board → asleep
  at (156, 44) + Zz squeezed into y 24..38; approval / error → the mood Clawd at (156, 36). The reset
  countdown never moves (TR 229, 84); the hero clears only x 10..131.
- **Christmas on the Claude window** (P-2026-12-22.48, `xmas.{h,cpp}`, pure `xmas_core.h`, hats `src/ui/xmas_bits.h` from
  `tools/xmasbits.py`): 1/12 to the end of 1/1 by the device's clock once SNTP synced, no setting. Lights y 22..28 in
  every state, a Santa hat on Clawd (typing / awake / asleep; it follows his head in the intro, `workHat`), on the title
  icon and the taskbar button (`BarState.xmas`). Static: whoever clears Clawd's region / the Zz box paints them again.
  `paintWorkFrame` repaints only the rows that differ from the frame on screen (else the hat flickers).
  A generated header with a `#ifndef PROGMEM` fallback must come after `<Arduino.h>`, or its tables land in RAM.
- **Home = the XP desktop** (`ch_home.cpp`, P-2026-11-26.12), no window:
  wallpaper y 0–213 (`/wallpaper.jpg`, else the fallback pixel wallpaper,
  `src/ui/desk_wallpaper.h` generated by `tools/deskwall.py`). **As XP (P-2026-11-29.44 XP-DeskXP, replaces the
  per-pack icons of P-.17 / .36 / .40)**: the system icons Tài liệu của tôi · Máy tính · Nơi mạng (`XPCore::kDeskDocs`
  / `kDeskComputer` / `kDeskNet`, 32×28 in `xp_icons.h`), then the **shortcut** Claude (a Claude key) with XP's
  9×9 shortcut arrow; grid x 40 / 112, rows y 4 / 64 / 116 / 166; Thùng rác in the corner; no Ảnh / Dò mìn icon
  (Start opens them); Sắp xếp › Tên sorts only the shortcuts. Double click: Tài liệu của tôi / Máy tính / Nơi mạng
  (→ Kết nối mạng) / Thùng rác = Explorer there (`InputCore::openIcon`); a system icon's menu has Thuộc tính dim.
  Labels **just the name** (P-2026-11-26.18), + 31 under a system icon, > 10 letters → 2 lines; selected = xpSelect
  behind the label (widest line + 4), no shadow. Label bands are kept in heap only over a JPEG wallpaper.
  Thùng rác is an XP colour bitmap 32×23 at real pixels
  (P-2026-11-26.19, `src/ui/desk_icons.h` generated by `tools/deskicons.py`
  from the source SVGs; transparent cells keep the wallpaper); the app's
  selected icon (`windows.sel`): Clawd xpSelectClawd, bitmaps dithered
  xpSelectIcon on (x+y)-even cells. Nothing changes by itself: `tick()` is
  empty. No taskbar button pressed.
- **XP-Real windows** (P-2026-11-26.17, §17 XP-Real): Clock = "Date and Time
  Properties" (`XP::tabs`, month calendar from Monday, analog face from a
  60-entry flash sine table — **no `sinf`/`cosf`**, libm's tables cost ~800 B
  RAM — repainted once a second, read-only time field, `Múi giờ: GMT+7 · <place>`),
  **touched from the app** (P-2026-11-26.22, `clock_core.h`): 3 tabs (Ngày và
  giờ / Múi giờ / Internet), month + year fields, month list, a chosen day,
  zone list + 27×11 world map, Internet = SNTP last / next sync
  (`settimeofday_cb`), "Cập nhật ngay" = `configTime` again;
  Weather = property sheet tab "Hiện tại" (32-px `XP::weatherIcon`, 6 rows, no
  status bar); **Forecast = tab "Dự báo" of the same window**:
  `XPCore::progOf("Forecast") == PROG_WEATHER` (one program, one taskbar
  button, title "Thời tiết"), ListView Details. The place name is the
  setting `weatherPlace` (`weather_place`), sent by the app with its location.
- **No tray balloon** (P-2026-11-26.21): the weather tray icon (180, 220)
  stays; the app taps it to open the Weather window.
- **Taskbar** y 214–239 (`taskbar.{h,cpp}`, pure `xp_core.h`): painted by
  `main.cpp` after `draw()`, never by a channel; `Taskbar::update` ~4 Hz
  repaints only a changed slot + the tray clock per minute. Start button,
  one 28-px button per **open window** (P-2026-11-26.14: the app's list,
  opening order, last 4, from x 71; nothing open → start + tray only; weather
  skill on → tray from x 176 with the weather icon at (180, 220) and only the
  last **3** buttons, P-2026-11-26.15), the
  top window's pressed while it shows, no slide progress. AMBER badge = agents
  waiting and the orange "needs you" look sit on the **Claude window's**
  button only (no Claude window open → no taskbar signal; the card itself
  still interrupts). Night has no taskbar.
- **Context menus** (`xp_menu.{h,cpp}`, P-2026-11-26.14 XP-Menu): desktop
  (166×127) / window (128×113) menu drawn by `main.cpp` over the screen on
  `POST /api/menu`; the channel's `tick()` is paused while one is open;
  closing (`kind:none`, any `/api/channel`, a card) repaints with `draw()`.
  Since the device is the computer (stage 3+) **the device opens menus on a right click and acts on their items**
  (`InputCore::menuChoose`); `POST /api/menu` only draws one for an HTTP caller, which then sends the command itself.
  Kinds: `desktop`, `window`, `taskbar`, `start`, `turnoff`, `alttab`, `file` (+ `menu_place`). **Start menu** (`xp_start.{h,cpp}`, P-2026-11-26.20 XP-Start):
  `kind:"start"` (+ `all` = All Programs open) draws the XP two-column Start
  menu over (0, 0)–(239, 213) with the start button pressed
  (`BarState.startDown`); its 16-px icons are in `src/ui/start_icons.h`
  (`tools/deskicons.py`). The device lights the row under the pointer and acts on a click / Enter.
- System screens (`display.cpp`, after real XP, P-2026-11-26.9): boot
  (black, flag, logo, 3-block box — `splashStep(ms/200)` / `splashWait`
  repaint only the box), welcome = connecting, log-on = setup AP, "đang cập
  nhật..." = OTA. No info lines: the ssid / attempt / pct / line arguments
  are ignored. Each paints its chrome once; call
  `Display::resetSystemScreens()` from non-system entry points.

## Photos (skill `photo`, `src/data/photos.{h,cpp}`, `photos_core.h`)

- **The app's library** (app plan `app/docs/tasks/2026-11-27-kho-anh-tren-app.md`, R-AK-*;
  `photo_source_core.h`, tested in `test/test_photo_source`): the app is the memory, the device points at it.
  `POST /api/photos/source {host, port, key}` (RAM; `{clear}`) — each slide asks
  `GET http://host:port/p/<key>/next?after=<id on screen>` (plain HTTP, 3 s timeout; 200 = JPEG + `X-Photo-Id /
  -Index / -Count`, 204 = empty), written to `/photos/cur.jpg` then drawn (repaints never ask again). The device keeps
  only the pointer (id). A failed ask → the cache (the `p<N>.jpg` user photos = the app's 8 newest, then samples),
  asked again after 60 s. A slide moves only when `main.cpp` calls `chPhotoRequestStep()` (slideshow tick); any
  other `draw()` shows the photo on screen again. `/api/state` `photo_source {state, remote, index, count}`.

- Baseline JPEG, exactly 188×188 (the device never scales), ≤ 8 photos, ≤ 40
  KB each, upload refused if LittleFS would keep < 64 KB + 1 block free. The
  header is checked while the upload streams (`JpegSniffer`); chunks go straight
  to `/photos/up.tmp`, renamed on success.
- Decode: TJpgDec's C core (`tjpgd.c`, not the `TJpgDec` class, whose 3.5 KB
  workspace would be static) with a malloc'd workspace freed after each draw;
  MCU blocks are `pushImage`d with swap bytes on. Peak ≈ 3.7 KB; the font is
  released first if the largest block is short.
- Wallpaper (`src/data/wallpaper.{h,cpp}`): same rules, one baseline JPEG of
  exactly 240×214 at `/wallpaper.jpg` (`/api/wallpaper`, field `wallpaper`);
  `JpegSniffer(Wallpaper::kW, kH)`. A file that fails to decode is latched
  broken → fallback until the next upload / delete. P-2026-11-29.39 (XP's Đặt làm hình nền, Explorer › a photo's menu):
  `wallpaperMode` 3 = `MODE_STRETCH` (P-2026-11-29.43, was Center in .39) — the photo of Ảnh của tôi named by setting
  `wallpaperPhoto` (`wallpaper_photo`) stretched 188 → 240 nearest while it decodes (`Wallpaper::stretchBlock`: a 16-px
  MCU → ≤ 21 px, 13 rows cut top and bottom → 240 × 214); the Display Properties preview the same at 1/4 (47 → 60,
  `JpegThumb::draw(..., to, crop)`), listed "<tệp> (kéo giãn)"; sending that photo to Thùng rác puts the desktop back on
  Đồi xanh (`photoGone`).

## Fetch scheduler & heap gate

- No blocking "refresh all". `main.cpp` job table: claude, weather, status-claude (no Codex since 2026-11-29). At
  most one
  job per loop pass, starts ≥ 3 s apart.
- A TLS job starts only when `FetchPolicy::tlsHeapOk(freeHeap, maxBlock)`:
  largest block ≥ 12 000 **and** free heap ≥ 20 000 (L-4, 2026-11-26 — the
  old "largest block ≥ 20 000" refused forever after an OTA soft restart split
  the heap into 15–19 KB blocks, though TLS with 4 K / 1 K buffers then works
  and the heap re-coalesces); otherwise deferred 5 s and counted in
  `heap_refusals` — never an upstream failure. Weather is plain HTTP and skips the gate.
- `FetchPolicy::State` (`fetch_policy.h`): backoff 60→120→240→300 s,
  `Retry-After` honoured (≤ 6 h), credential latched bad only after **two**
  consecutive JSON 401/403. Errors surface only after 3 failures or a latched
  credential; until then stale data stays up.
- A job triggers a full redraw only when the data's *shape* changes
  (loading → valid → error); value changes are `tick()`'s job.
- Bodies are streamed into a filtered ArduinoJson parse (`tlsGetStream`) —
  never `getString()`.
- Claude per-model windows come from `limits[]` (`weekly_scoped`) or a fixed
  allowlist (`seven_day_opus`/`seven_day_sonnet`/`extra_usage`) — never a sweep
  of top-level keys (rotating internal codenames). Reset credits: `grants[]`
  under any top-level key (filter wildcard `"*"`).

## Credential states (`src/data/cred_state.h`)

- `NOT_SET / CHECKING / OK / EXPIRING / EXPIRED / REJECTED / BLOCKED`, derived
  by `Api::refreshCred()` after each fetch, on settings change, and every 10 s
  (a JWT crossing `exp` is noticed).
- **HTML 401/403 = an edge (Cloudflare) challenging the device, not a dead
  key** → `BLOCKED` after two in a row, never fed to the auth latch, retried
  every 15 min. Only JSON 401/403 ×2 → `REJECTED`.
- Claude's sessionKey has no expiry — it only fails (`EXPIRING` / `EXPIRED` stay for a credential with a JWT).
- Surfaces, all in `src/channels/chrome.{h,cpp}`: `credCard` (no data),
  dimmed values + `credBanner` (data), `credLine` (Home/AI rows), `usageMeta`
  (status-bar meta).
- Device notices (`notice()` in `main.cpp`): 12 s `sys:*` cards through the
  attention queue, rate-limited per provider/reason (`CredState::NoticeLog`),
  not raised at night.
- No keys at all → `Setup` channel (hidden once either key is set, or both
  usage channels are off).

## Stale data & night modes

- `Api::isStale`: older than 3 × refresh interval (15 min floor) → dimmed hero
  + amber `STALE 14M` meta, never a takeover.
- `nightMode` 0 none, 1 dim, 2 clock (Night face only, no rotation), 3 dark
  (backlight off). Window = minutes past midnight; start == end disables. The
  Night face is an XP screen saver (P-2026-11-26.17): the 170×100 time + date
  block jumps every minute (`XPCore::saverSpot`, x 6–64, y 6–134, ≥ 30 px).
- **Idle dim** (`idleDim`, default on): no agent activity (hook event,
  pushed card, queue change — `AttentionQueue::lastActivityMs()`) for 15 min
  → backlight ≤ 15 %; a card holding the screen counts as activity; checked
  every 1 s in `loop()`. Night rules apply first. `showAgents` hides the
  Agents list channel (approval cards still interrupt).
- On the night face only these cards show (and wake a dark panel): `urgent`,
  a user's error card (agent `other`, not `sys:*`), and approvals/questions if
  `agentNightShow`. Others wait (no taskbar on the night face).
- **App remote** (design 2026-11-26.5 → .7, `control_core.h`, RAM only). **Superseded for the app** by "the device is
  the computer" below (stage 6, 2026-11-29: the app sends only mouse / key datagrams, `POST /api/power`, and brightness /
  night mode via `/api/settings`; firmware without `input.stage` ≥ 5 → the app locks its controls, R-DK-21). The HTTP
  commands still answer (scripts, MCP, tests) and are what the device's own input calls: `POST /api/channel {name}`
  opens a window (adopted into the list if the app did not send it),
  `POST /api/windows {open, top, min, sel}` = the app's open windows (whole
  list each time), `POST /api/menu` (`desktop` / `window` / `start`),
  `POST /api/clock {tab, year, month, day, list, top, sync}` (Clock window),
  `POST /api/screen {"on"}`; `/api/state` `windows`, `menu`, `clock`,
  `ntp_last` / `ntp_next`, `paused` (still reported: the app detects the remote
  firmware by it), `screen_on`, `slide_ms` / `slide_left_ms` (always 0).
  `prev` / `pause` / `resume` still answer but nothing rotates. Screen off = backlight 0 on top of the night rules until an urgent /
  approval / question / user-error card holds the screen
  (`chAttentionWakesScreen`).
- **The device is the computer** (app plan `app/docs/tasks/2026-11-28-thiet-bi-la-may-tinh.md`, in stages): mouse
  datagram **v2** `'G' 'C' 2 buttons seq16 x y` (buttons bit 0 left / 1 right; a change sent 3× with one seq) →
  `Cursor` queues the presses, `main.cpp inputTick()` works out what a click does with `input_core.h` (pure, tested:
  `leftClick(Scene, x, y, dbl)`, XP double click ≤ 500 ms / ≤ 4 px, `shapeAt` = the device picks the cursor shape) and
  applies it with the same functions the HTTP commands use; windows keep an activation order (`Control::Windows::z`,
  `closeWindow` brings the previous one back). `/api/state` `input {mouse, stage}`; stage 1 = desktop (click selects,
  double click opens, Recycle Bin → Explorer › Thùng rác), taskbar (start, buttons, tray icon / clock), _ / ×, Start
  (Ảnh → Ảnh của tôi, Máy tính, Cài đặt, Trợ giúp — P-.36 / .42), Tắt máy tính. Stage 3
  (`input.stage` 3): right click → the device opens the desktop / window menu (`Control::Menu::prog` = its window),
  lights the item under the pointer, acts on a click / Enter (`InputCore::menuChoose`); key datagram
  `'G' 'K' 1 seq16 mods key` (text datagram `'G' 'T' 1 seq16 len bytes` from the app's keyboard, R-DK-34: parsed by
  `InputCore::parseText`, rides the key queue as `KEY_TEXT` in order, its bytes in `Cursor::takeText`; dropped until
  not ready / no box with a caret; `input.stage` 6 since P-2026-11-29.45 — Chạy... / Kết quả tìm kiếm; `InputCore::keyAction`: Win, Esc, Alt+F4 — desktop = Tắt máy tính, Alt+Tab box committed
  1 s after the last press or by another key, arrows / Tab / Enter in menus, Start, the box and the desktop,
  Ctrl+Alt+Del → Trình quản lý tác vụ). Stage 4: Thời tiết's tabs, Ngày và Giờ (`ClockCore::hitAt` / `apply`; a zone
  picked is saved as `tzMinutes`) and Dò mìn (`Mines::Game` in RAM, `reveal` / `flag` / `viewOf`; the device's RNG) are
  worked on the device (`InputCore::inside` → `ACT_INSIDE`). Stage 5: Trình quản lý tác vụ (`Perf::hitAt`), Thuộc tính
  màn hình (`DisplayCore::hitAt` / `edit`, OK / Áp dụng save the settings on the device), Máy tính bỏ túi
  (`CalcCore::State` / `press` / `format` — no libm: Newton sqrt, integer digits) and Explorer (`ExplorerCore::hitAt` /
  `move`) too, with XP's keys (`ACT_INSIDE_KEY`: Delete = Kết thúc tác vụ / CE / Xác nhận xoá, Backspace = up).
  Taskbar menu (`MENU_TASKBAR`, P-2026-11-29.33, 177×161, XP's: right click on the taskbar's empty part, opening
  upwards from the click; Thanh công cụ ▸ · Xếp chồng / ngang / dọc · Hiện màn nền · Trình quản lý tác vụ · ✓ Khoá
  thanh tác vụ · Thuộc tính — only Hiện màn nền and Trình quản lý tác vụ work). v1 packets (the app works clicks out)
  still work. Stage 6 (app): no hit-testing left in the app; the app is mouse, keyboard (Windows, Alt+Tab, Alt+F4, Esc, Tab, Enter, arrows, Ctrl+Alt+Del, Shift+Tab — Tab backwards, one tile back in the Alt+Tab box —, Backspace, Delete) and power button. Stage 7: docs.
- **Mouse, keyboard, power** (app plan `app/docs/tasks/2026-11-27-app-la-chuot-ban-phim-nguon.md`,
  R-DK-17…21): the app is the mouse / keyboard / power button, the device
  only the screen. **Cursor** (`cursor_core.h` pure + glyphs, `channels/cursor.cpp`):
  the app sends `'G' 'C' 1 shape seq16 x y` over **UDP :4210** (~30 / s, on
  change; a big backwards seq jump = the app reopened); `/api/state` `cursor`
  `{port, x, y, shape, shown, repaint_ms, repaint_max}`. The panel has **no
  MISO — no pixel read-back, no save-under**: moving the cursor calls
  `repaintRect()` (`main.cpp`) = tick() first, then the window's `draw()` +
  `Taskbar::repaint()` + the open menu under `Display::beginRepaint()` — drawn
  into a sprite of the clip box (L-8: `tft` is `(*g_tft)`, the panel or that
  sprite; JPEG blocks via `Display::pushImage`), pushed in one go, screen coords. So every `draw()` must be **repaint-safe**:
  under `Display::repainting()` keep caches / timers / slideshow (Photo,
  Claude's Clawd T0, Attention cycle) and guard blocks with
  `Display::clipHits(x, y, w, h)` — a font load is ~30 ms, a missed guard
  makes the cursor crawl (measured: Claude 193 → 4–80 ms, Home 8 ms).
  Anything that paints calls `Cursor::overlay()` after. No cursor on Night,
  system screens, screen off, power off. Shapes (P-2026-11-27.24 XP-Pointer):
  arrow 12×19, hand 16×19, wait = arrow + XP-Open's hourglass (21×22, 4 ×
  200 ms); in mouse mode (`Cursor::mouseMode()`) `XP::waitCursor` turns the
  cursor into wait where it is (`Cursor::busy`, 300 ms per call) instead of
  the fixed cell (132, 160). **Menu hover**: `/api/menu {…, hover}` (item
  index without separators) lights it xpSelect, dim items too (as XP); same
  menu + new hover repaints only the menu. **Start menu / Tắt máy tính light
  the row under the cursor themselves** (`pointer_core.h` geometry, the app's
  `hover` / `sub` wins: Start = left column, right column, bottom band; `sub`
  = All Programs rows); another row lit repaints only two rows. **Hot**
  (device-computed): the taskbar button / title-bar _ / × under the cursor
  lights (`XP::setHot`, repaintRect of its box); none while a menu is open.
  `/api/state` `menu_hover`, `menu_sub`, `hot`. **Tắt máy tính**
  (`xp_turnoff.{h,cpp}`, menu kind `turnoff`): Start › `Tắt máy` or Alt+F4
  on the desktop (the app opens it); dotted shade over all 240×240 + XP's
  Turn off computer box; no taskbar update under it; Chờ / Tắt / Khởi động
  lại / Hủy are the app's `/api/screen off` (closes it) / `/api/power off` /
  `/api/power {restart}` / `/api/menu none`. **Power**: `POST /api/power
  {on}` → `shutting` ("đang tắt máy..." screen, `Display::drawShutDown`, 1.5
  s) → `off` (= screen off, windows cleared) / `booting` (boot splash 2.4 s →
  welcome 1 s, still reported `booting`) → `on` (desktop, no windows);
  `{restart:true}` = shutting → booting. The power screens own the panel
  (`Control::powerScreen`: no drawActive, tick, taskbar, cursor);
  `/api/state` `power`.

## Attention queue (agents, push, device notices)

- One queue (`attention_core.h`, 5 slots) behind `POST /push`, `GET /push`,
  `/push/clear`, `/hook`, MCP `push_card`/`clear_card`/`list_cards`, and the
  device's own `sys:*` notices. Upsert by id updates in place (no new
  interrupt unless the kind escalates); kind order = priority; a full queue
  never evicts an approval/input for something less important (push → 409).
- `/hook` takes the **trimmed** event from `tools/agents/glimmer-hook.sh`,
  never raw hook JSON (PostToolUse carries whole tool output; bodies > 2 KB
  are ignored). It always answers 200 so a hook can't block an agent.
- Items can be **hidden until `showAfter`** (a pushed card may say so). Use
  `ordered(q, ord, now)` / `countWaiting(q, now)` for anything on screen.
- `Attention` channel = the full-screen card (holds ≤ 30 s, or until answered
  for approvals/inputs when `pinApprovals`; several holders cycle every 6 s).
  `Agents` channel = the list (≤ 3 rows; more → 2 rows + "+ N more").
- Card layout (`ch_attention.cpp`): centred `■ AGENT · project`, one VT323
  focal word/value (64, steps to 44), one muted detail line, kind-coloured
  status (`NEEDS YOU · 2M` / `WAITING · 2M`), queue dots or a time-left
  hairline.
- Enums are `K_*` / `SHOW_*` — `INPUT` is an Arduino macro.
- **Project board** (`projects_core.h`, owned in `attention.cpp`): latest
  state per project from every `/hook` event + pushed cards with a
  `project`; drawn in the Claude screen's bottom rows (replaced resets and
  per-model rows). Persisted (`/projects.bin`), so a wait (approval / input)
  whose session went silent — e.g. on a computer that left the network —
  must not live forever (L-5): it yields to a newer session of the same
  project + agent ≥ 10 min later, and expires after 2 h with no event.
  Hooks are installed per computer with
  `node tools/agents/install.mjs` (Node only; finds the display with `tools/agents/discover.mjs` — an HTTP sweep
  of the /24, mDNS browse from Node is dropped by Windows' firewall — and pins `http://glimmer-xxxx.local`).
- Keep `docs/AGENTS-GLIMMER.md` in sync with `attention_json.h`,
  `attention_core.h` and the MCP schema in `web.cpp`.

## Settings round-trip — four files

(`trayClock` / `tray_clock`, P-2026-11-29.39 = Thuộc tính Thanh tác vụ › Hiện đồng hồ — not the old `showClock`, which
is the Clock window. `XPCore::trayClock()` follows it: off → `trayX` + 43, no tray clock to click, buttons keep their place.
P-2026-11-29.40: `deskSort` (0 Loại, 1 Tên), `deskIcons`, `quickLaunch` → `XPCore::deskByName()` / `deskShow()` /
`quickLaunch()`; Khởi chạy nhanh moves the window buttons to x 99 with one slot less (`buttonX`, `slotsFor`).)

1. `src/core/storage.h` — field + default in `Settings`.
2. `src/core/storage.cpp` — `doc["snake_key"] | default` on load,
   `doc["snake_key"] = s.field` on save. Renaming a key needs a load-time
   fallback (see `tz_min`, `night_mode`).
3. `src/core/web.cpp` — `handleApiGetSettings` + `applyIfPresent` (camelCase).
   Runtime values are applied by `mainSettingsChanged()` after `Storage::save`.
4. `data/web/index.html` — input with `x-model="settings.fieldName"`.

## pixelBar

9 discrete segments with 1-px BG gaps, each fully lit or empty — **no partial
fills** (92% and 99% bars used to look like they crossed). Segment i lights
when `pct > i * 11.11`, so anything ≥ 89% is full.

## Common pitfalls

- **clangd noise** (missing `Arduino.h`, `uint16_t`…): no PlatformIO context.
  `pio run` is the truth.
- **Filesystem flash wipes config** unless baked in (see Flashing).
- **`ESP.restart()` doesn't reset the Wi-Fi RF** — after it the connect fails
  and the device strands in AP mode. Wi-Fi recovery is in-place, STA retries
  forever. At boot: 2 × 30 s attempts, then the setup AP, which retries the
  saved network every 180 s.
- **`Auth -1` / `Auth -2`** from a fetch = BearSSL handshake failed under heap
  pressure, not a bad key. Check `/api/state` `maxblk` / `heap_refusals`.
- **4 KB loop stack**: no big local buffers in a draw path, above all in TJpgDec output callbacks — a click
  (`inputTick`'s `Scene`) → `drawActive` → the desktop → `jd_decomp` → `jdOut` is ~3.5 KB deep. A 968 B stretch
  block there (P-.43) overflowed it: selecting a desktop icon over a stretched wallpaper rebooted (Software /
  Hardware Watchdog, a hang in the next `malloc`). Put such buffers in the decoder's heap block (`wallpaper.cpp`,
  `jpeg_thumb.cpp`). To find a hang without serial: breadcrumbs in `ESP.rtcUserMemoryWrite` (survive the reset).
- **No sleep loops** in build/flash scripts; for "wait for the device" a short
  poll with `curl --max-time` is fine.

## Where the design lives

`design/` at the repo root is the **Android app's** design (see above), except
`design/panel/`: the **panel's** 240×240 design. Same design-first flow as the
app: drawn on the canvas https://claude.ai/artifact/Kkt5gUfTSSTjxKBZ6mPuZA by
`/panel-design` (outside VS Code), exported to `design/panel/` (CHANGELOG codes
`P-YYYY-MM-DD.N`), applied to firmware by `/panel-apply` (progress in
`.panel_design_sync.json`); tickets in `docs/phieu_panel/`. Don't hand-edit
`design/panel/`. The old `/tmp/smalltv-design` archive is gone; until the first
redraw is chốt, the code is the reference — `tools/screens.py` renders it with
the real fonts (`--compare` puts each `design/panel/screens/@2x/XP*.png` beside it). Tokens live in `src/core/theme.h` (RGB565) and
`data/fonts/*.vlw` (design-spec pixel sizes).
