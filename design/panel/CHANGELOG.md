# Nhật ký thay đổi thiết kế — màn thiết bị glimmer (240×240)

Mỗi mục có mã `P-YYYY-MM-DD.N` (N tăng liên tục). Mục mới nhất ở trên cùng. "Việc cần làm trong code" ghi tên kênh /
màn và việc cần làm — không ghi đường dẫn file hay cách code. Phía firmware ghi mục đã áp ở `.panel_design_sync.json`.

---

## P-2026-12-22.50 — Giáng sinh: tuyết phủ và đèn nhấp nháy

- **Kênh Claude** (`source/XP-Claude-XmasB2-*.dc.html` thay `XP-Claude-Xmas2-*`, `screen_specs.md` §6 mục .50; token
  `themeXP.xmasClaude.snow` / `.lights` + màu mới, `garland` bỏ; ảnh `XPClaudeXmas*.png` vẽ lại, pha 0):
  - Vòng hoa thông .49 bỏ (người dùng chưa ưng). Thay bằng **tuyết**: phủ trên thanh tiêu đề, nhũ băng rủ xuống, tuyết
    đọng đáy cửa sổ và trên thanh tác vụ, tuyết rơi lấm tấm ở hai lề.
  - **Đèn nhấp nháy**: bóng 5×7 bốn màu treo dưới lớp tuyết trên thanh tiêu đề (8 bóng; 3 khi tiêu đề có chữ phụ) và
    dọc hai lề khung (11 bóng mỗi lề); hai nhóm chẵn / lẻ thay nhau sáng mỗi 600 ms.
  - Mũ Clawd, mũ icon, cây thông, hộp quà như .49; thêm bông tuyết và tuyết trên tầng cây.
  - Đã thử trên canvas: A (đèn C9 to), B (tuyết), C (chủ đề đỏ–xanh), v3 (vòng hoa trên khung) — người dùng chọn B + đèn.
  - Ảnh ghép từ ảnh trạng thái đã có + đúng từng pixel trang trí (pha 0).
- Phiếu: `docs/phieu_panel/2026-12-22-claude-giang-sinh.md`
- Đổi luật: trong mùa, cửa sổ Claude có chuyển động nhỏ — đèn đổi pha mỗi 600 ms (như Clawd chớp mắt; không phải hiệu ứng
  chuyển màn).
- Cần firmware: màu mới (`themeXP.xmasClaude.color`: tuyết, băng, dây đèn, 4 màu bóng × sáng / vệt / tắt); bitmap bóng,
  bông tuyết vào flash; tuyết tính theo công thức (không bitmap), RAM không tăng.

**Việc cần làm trong code:**
- Kênh `Claude`: thay vòng hoa .49 bằng tuyết + đèn (thanh tiêu đề, hai lề, đáy thân, mép thanh tác vụ) ở mọi trạng
  thái của cửa sổ; `tick()` đổi pha đèn mỗi 3 lần (600 ms), chỉ vẽ lại các ô bóng; đứng yên khi menu / hộp thoại mở.
- Thanh tiêu đề và thanh tác vụ của cửa sổ Claude: mỗi lần vẽ lại (nút sáng khi rê chuột, chữ phụ đổi, nút taskbar, đồng
  hồ khay) vẽ lại phần tuyết / đèn nằm trong vùng đó, đúng pha đang hiện.
- Màn tải về và các màn thông báo của Claude: tuyết + đèn + mũ icon, không cây / quà / bông tuyết.

## P-2026-12-22.49 — Giáng sinh v2: vòng hoa thông, đèn to, cây thông và quà

- **Kênh Claude** (`source/XP-Claude-Xmas2-*.dc.html` thay `XP-Claude-Xmas-*`, `screen_specs.md` §6 mục .49; token
  `themeXP.xmasClaude` (`garland`, `tree`, `gift`, `snow`, màu mới; `lights` bỏ); ảnh `XPClaudeXmas*.png` vẽ lại):
  - Dây đèn mảnh của .48 thay bằng **vòng hoa thông** ôm thân cửa sổ: dải trên y 22–27, hai lề x 2–9 / x 230–237 từ y 28
    xuống 213 — chỗ trống duy nhất trên màn không bị vẽ lại.
  - **Bóng đèn to**: 8×10 ở hai lề (mỗi 18 px, lề phải so le), 7×6 ở dải trên (mỗi 16 px); đỏ / vàng / xanh dương / trắng
    ấm, có chuôi, vệt sáng, mảng tối.
  - **Cây thông** (sao, quả châu, gốc) và **hộp quà** cạnh Clawd, ô 2 px như Clawd; vài bông **tuyết** bên trái Clawd.
  - Mũ Clawd, mũ icon tiêu đề / taskbar, mùa (1/12–hết 1/1): như .48.
  - Người dùng thấy .48 "đèn nhỏ, chưa có không khí Giáng sinh" → v2.
  - Ảnh ghép từ ảnh trạng thái đã có + đúng từng pixel trang trí.
- Phiếu: `docs/phieu_panel/2026-12-22-claude-giang-sinh.md`
- Cần firmware: màu mới (`themeXP.xmasClaude.color`: lá thông 3 sắc, bóng 4 màu × 3 sắc, sao, gốc cây, bóng quà, tuyết);
  bitmap bóng / cây / quà / tuyết vào flash; lá thông tính theo công thức (không bitmap), RAM không tăng.

**Việc cần làm trong code:**
- Kênh `Claude`: thay dây đèn .48 bằng vòng hoa + bóng (dải trên + hai lề) ở mọi trạng thái của cửa sổ; thêm cây thông,
  hộp quà, tuyết theo tư thế Clawd (đang gõ / tỉnh-tâm trạng / ngủ). Xoá vùng Clawd hay Zz thì vẽ lại cây, quà, tuyết,
  vòng hoa trong vùng đó. Không dải tick nào được xoá vào x < 10, x > 229 hay y < 28 (kiểm cả nhóm "Phiên 5 giờ" và
  khung dòng project).
- Màn tải về và các màn thông báo của Claude: vòng hoa + bóng + mũ icon, không cây / quà / tuyết.

## P-2026-12-22.48 — Cửa sổ Claude mùa Giáng sinh: dây đèn + mũ Noel

- **Kênh Claude** (`source/XP-Claude-Xmas-*.dc.html`, `screen_specs.md` §6 mục XP-Xmas; token `themeXP.xmasClaude`; ảnh
  `XPClaudeXmas.png` (đang chạy), `XPClaudeXmasApproval|Done|NoProject|Loading|Stale|Offline|KeyExpired|Rejected.png`):
  - Dây đèn dưới thanh tiêu đề (x 2–237, y 22–29): dây xanh thông đậm võng 2 px mỗi nhịp 24 px, bóng 3×3 đỏ / vàng /
    xanh dương — ở mọi trạng thái.
  - Clawd đội mũ Noel ở mọi tư thế: đang gõ (chóp thõng phải), tỉnh / tâm trạng (vành y 32–35), ngủ (mũ ngủ lệch trái,
    chừa vùng Zz).
  - Icon Claude trên thanh tiêu đề và nút taskbar đội mũ nhỏ (taskbar không quả bông, chừa huy hiệu).
  - Đang tải / mất mạng / khoá bị từ chối: chỉ dây đèn + mũ icon. Sắp hết hạn mức: như đang chạy.
  - Theo XP thật: XP không có giao diện theo mùa (gần nhất là Desktop Themes của Plus!) → khung cửa sổ, thanh tiêu đề,
    nút giữ nguyên; trang trí chỉ trong thân cửa sổ và trên icon.
  - Ảnh ghép từ ảnh trạng thái đã có + đúng từng pixel trang trí.
- Phiếu: `docs/phieu_panel/2026-12-22-claude-giang-sinh.md`
- Đổi luật: cửa sổ Claude tự đổi theo ngày — **1/12 đến hết 1/1** (giờ máy, múi `tzMinutes`), chỉ khi đã đồng bộ SNTP;
  không công tắc, không setting.
- Cần firmware: màu mới (bảng `themeXP.xmasClaude.color`: đỏ mũ #D21F2A, bóng mũ #9E1820, mép lông #C9C5B2, dây #12471F,
  chuôi bóng #6B6B6B, bóng vàng #F2C230, bóng xanh #2F7BE0); bitmap mũ (3 tư thế + icon) và dây đèn vào flash, RAM không tăng.

**Việc cần làm trong code:**
- Kênh `Claude`: trong mùa, `draw()` vẽ dây đèn (y 22–29) và mũ theo tư thế Clawd; icon tiêu đề + nút taskbar Claude đội
  mũ. Mọi lần xoá vùng Clawd (khung gõ 200 ms, đoạn mở đầu, đổi tâm trạng) và vùng Zz (x 194–229, y 22–43) phải vẽ lại
  phần dây đèn / mũ nằm trong vùng đó; dải tick (số %, thanh, `4NG`, phiên 5 giờ, dòng project) không có trang trí.
- Màn tải về của Claude và các màn thông báo (mất mạng, khoá bị từ chối): chỉ thêm dây đèn + mũ icon.
- Ngoài mùa hoặc chưa đồng bộ giờ: vẽ như hiện nay.

## P-2026-11-29.47 — Dọn thiết kế cho khớp máy: không Codex, không gói chương trình

- **Desktop** (`source/XP-Desk-XPIcons|XPSel.dc.html`; `screen_specs.md` §17 mục XP-NoPacks; token `themeXP.noPacks`): bỏ
  lối tắt Codex — Tài liệu của tôi · Máy tính · Nơi mạng · Claude (có khoá) · Thùng rác.
- **Start** (`XP-Start-Final`, mới `XP-Start-NoClaude`): ghim chỉ Claude + Anthropic, vạch y 67, 3 chương trình mở gần đây
  (hàng 30 từ y 71; không khoá: từ y 38); cột phải luôn có Trợ giúp · Tìm kiếm · Chạy....
- **Tất cả chương trình** (`XP-Start-All-Full`, mới `XP-Start-AllNoClaude`, `XP-Start-Acc2`, `XP-Start-AccWMP`,
  `XP-Start-Games3`): Phụ kiện ▸ · Trò chơi ▸ · Claude · Xu hướng · Agents · Ảnh · Thời tiết · Đồng hồ; bỏ Codex, AI hôm nay,
  Thêm / gỡ.
- **Cài đặt** (`XP-Control`): Hiển thị · Ngày và giờ · Vùng · Thẻ agent. **Thuộc tính chương trình** (`XP-Prop-Program`): bỏ
  dòng Gói và nút Thêm / gỡ....
- **Trợ giúp** (`docs/help_pages.txt`): trang Start và trang Thẻ agent không còn nhắc Codex.
- Vẽ lại trên desktop mới: `XP-Run`, `XP-Run-Typing`, `XP-Run-Error`, `XP-WMP-Min`.
- Bỏ khỏi canvas: `XP-AddRemove*`, `XP-Desk-Fun`, `XP-Start-NoFun` (file còn trong `source/`).
- Đổi luật: theo firmware `d87ea73` (bạn chốt 2026-11-29) — thiết kế giờ ghi lại đúng luật đó, không có luật mới.

**Việc cần làm trong code:**
- Trợ giúp: sinh lại trang trợ giúp từ `help_pages.txt` (2 đoạn đổi chữ).
- Còn lại đã có trên máy; so lại Start / Tất cả chương trình / Cài đặt / Thuộc tính / desktop với ảnh mới.

## P-2026-11-29.46 — Windows Media Player: xem video lưu trên điện thoại

- **Chương trình mới `Media`** (`source/XP-WMP-*.dc.html`; `screen_specs.md` §17 mục XP-WMP; token `themeXP.mediaPlayer`):
  XP Windows Media Player 9 thu gọn. **Đang phát**: hình 160×120 tại (4, 42) trên nền đen, danh sách phát bên phải, dải điều
  khiển y 164–213 (trạng thái + `01:23 / 04:56`, thanh tua, Phát / Tạm dừng tròn 24, Dừng · Trước · Sau, âm lượng).
  **Thư viện** = Video của tôi (Tên | Thời lượng). Trạng thái: đệm (thanh 9 khối), tạm dừng, hết video, rỗng, không nối được
  điện thoại (Thử lại / OK), lỗi phát. Menu Xem / Phát (Lặp lại, Âm lượng ▸). **Toàn màn** ×1,5 (240×180) + dải điều khiển
  khi di chuột. **Thu nhỏ**: vẫn phát.
- **Explorer**: Tài liệu của tôi thêm thư mục `Video của tôi` (`XP-Explorer-DocsVideo`, `XP-Explorer-Videos`).
- **Start** › Phụ kiện ▸ `Media Player` (`XP-Start-AccWMP`); Chạy `wmplayer`.
- Phiếu: `docs/phieu_panel/2026-11-29-windows-media-player.md`
- Đổi luật: gói chương trình mới `video` (mặc định tắt, như `photo`) — phía code chốt R-SK; tên trong Start là `Media Player`
  (Windows Media Player không vừa menu), nằm trong Phụ kiện.
- Cần firmware: nguồn video của app (như nguồn ảnh: host / port / key), khung JPEG 160×120, danh sách video + thời lượng,
  vị trí phát; lệnh phát / dừng / tua / âm lượng / lặp lại gửi app; `/api/state media {state, title, pos, dur}`; phóng ×1,5
  lúc giải mã cho toàn màn; biểu tượng wmp16 / video16 / thư mục video 32.

**Việc cần làm trong code:**
- Cửa sổ `Media`: hai khung Đang phát / Thư viện, dải điều khiển, hộp lỗi / không nối được, menu Xem / Phát, phím; chỉ vẽ lại
  ô hình, dải trạng thái, thanh tua; tạm dừng việc lấy số liệu Claude / Codex khi đang phát; trạng thái chỉ trên heap khi mở.
- Toàn màn hình (dải điều khiển ẩn sau 3 s), thu nhỏ vẫn phát.
- Explorer: place `Video của tôi` trong Tài liệu của tôi; Start › Phụ kiện thêm Media Player; lệnh Chạy `wmplayer`.

## P-2026-11-29.45 — Chạy... và Tìm kiếm

- **Chạy** (`source/XP-Run|XP-Run-Typing|XP-Run-Error.dc.html`; `screen_specs.md` §17 mục XP-Run; token `themeXP.run`): hộp
  XP *Run* (Start › Chạy..., Windows+R) — ô `Mở:` gõ chữ từ app (con trỏ chữ nhấp nháy, ≤ 32 ký tự), lệnh cũ chọn sẵn, danh
  sách lệnh cũ khớp đầu chữ, ▾ = cả lịch sử (≤ 5, lưu `/run.txt`); OK / Enter chạy, Hủy / Esc; Duyệt... mờ. Lệnh: calc,
  taskmgr, notepad, winmine, sol, freecell, explorer, control, desk.cpl, timedate.cpl, appwiz.cpl, help, claude, codex,
  tên Việt, tên ảnh. Sai → hộp lỗi `Không tìm thấy '<tên>'.`
- **Tìm kiếm** (`XP-Search|XP-Search-Results|XP-Search-None`): cửa sổ XP *Search Results* một khung — ô tên + `Tìm`, danh
  sách Tên | Trong thư mục (ảnh, Thùng rác, ghi chú, chương trình), nhấp đúp mở; không có → `Đã tìm xong. Không có kết
  quả để hiện.`
- **Start** (`XP-Start-RunSearch`): cột phải thêm `Tìm kiếm` · `Chạy...` dưới `Trợ giúp`.
- Phiếu: `docs/phieu_panel/2026-11-29-chay-va-tim-kiem.md`
- Đổi luật: lịch sử lệnh Chạy lưu tệp `/run.txt` (≤ 5 dòng); ô chữ dùng chung cho mọi chỗ gõ sau này.
- Cần firmware: nhận gói chữ `'G' 'T'` (input.stage 6), ô chữ có con trỏ chữ; so khớp bỏ dấu tiếng Việt; biểu tượng Chạy
  16 / 32, kính lúp 16, lỗi 32.

**Việc cần làm trong code:**
- Gói chữ `'G' 'T'` → chữ vào ô đang có con trỏ chữ; `input.stage` 6.
- Hộp Chạy: ô chữ, danh sách lệnh cũ, bảng lệnh, hộp lỗi; Windows+R mở; lưu `/run.txt`.
- Cửa sổ Kết quả tìm kiếm: ô chữ + Tìm, tìm trong ảnh / Thùng rác / ghi chú / chương trình, danh sách + nhấp đúp mở.
- Start: thêm Tìm kiếm, Chạy... ở cột phải.

## P-2026-11-29.44 — Desktop như Windows XP thật

- **Desktop** (`source/XP-Desk-XPIcons|XPSel.dc.html`; `screen_specs.md` §17 mục XP-DeskXP; token `themeXP.desktopXP`):
  biểu tượng hệ thống XP `Tài liệu của tôi` · `Máy tính` · `Nơi mạng` (+ `Thùng rác` góc), rồi **lối tắt** `Claude` / `Codex`
  có mũi tên lối tắt XP; lưới cột x 40 / 112, hàng y 4 / 64 / 116 / 166, nhãn dài 2 dòng. **Bỏ biểu tượng `Ảnh`** (mở thẳng
  Xem ảnh — không có ở XP).
- **Explorer › Tài liệu của tôi** (`XP-Explorer-Docs`): Ảnh của tôi, Ghi chú. Máy tính › Thư mục: Tài liệu của tôi.
- **Explorer › Kết nối mạng** (`XP-Explorer-Net`, mở từ Nơi mạng): Kết nối không dây (trạng thái, SSID).
- **Trạng thái kết nối** (`XP-Net-Status`, `XP-Net-Support`; XP Wireless Network Connection Status): Chung = trạng thái,
  mạng, thời gian, kênh, tín hiệu 5 vạch; Hỗ trợ = DHCP, IP, mặt nạ, cổng, tên máy + `Sửa chữa` (nối lại Wi-Fi); Đóng.
- Đổi luật: desktop không còn biểu tượng theo gói (Ảnh, Dò mìn...) — chỉ biểu tượng hệ thống + lối tắt Claude / Codex (gói
  agent); Sắp xếp › Tên chỉ sắp lối tắt; người dùng đã duyệt 2026-11-29.
- Cần firmware: Wi-Fi SSID / kênh / RSSI / IP / mặt nạ / cổng / thời gian đã nối; Sửa chữa = nối lại Wi-Fi tại chỗ (không
  `ESP.restart()`); biểu tượng 32 mới (Tài liệu của tôi, Máy tính, Nơi mạng) + mũi tên lối tắt; số tệp Ghi chú.

**Việc cần làm trong code:**
- Desktop: danh sách biểu tượng mới, lưới 2 cột, nhãn 2 dòng, mũi tên lối tắt; nhấp đúp mở đúng nơi; bỏ biểu tượng Ảnh.
- Explorer: place `Tài liệu của tôi` và `Kết nối mạng`; Máy tính › Thư mục trỏ Tài liệu của tôi.
- Cửa sổ `Trạng thái kết nối` (2 tab, Đóng, Sửa chữa), thời gian nối vẽ lại mỗi giây.

## P-2026-11-29.43 — Hình nền từ ảnh kín toàn màn (Kéo giãn)

- **Desktop** (`source/XP-Desk-PhotoStretch.dc.html`; `screen_specs.md` §17 mục XP-WallStretch; ảnh `XPDeskPhotoStretch.png`;
  token `themeXP.wallpaperStretch`): Đặt làm hình nền (P-.39) giờ **kéo giãn** ảnh 188 → 240 (×1,277, giữ tỉ lệ), cắt 13
  hàng trên + 13 hàng dưới → kín 240×214, như Vị trí *Kéo giãn* của XP; bỏ nền `#004E98` quanh ảnh.
  - Máy phóng gần nhất ngay lúc giải mã (mỗi điểm → 1 hoặc 2 điểm; khối 16×16 → ≤ 21×21), không cần app.
- Đổi luật: kiểu hình nền 3 = ảnh **kéo giãn** (thay ảnh ở giữa); Thuộc tính màn hình ghi `<tệp> (kéo giãn)`.

**Việc cần làm trong code:**
- Desktop: vẽ ảnh hình nền kéo giãn kín 240×214 theo công thức trong đặc tả (vẽ lại dưới con trỏ chỉ các khối chạm vùng);
  xem trước trong Thuộc tính màn hình theo cùng cách; nhãn `(kéo giãn)`.

## P-2026-11-29.42 — Trợ giúp và hỗ trợ

- **Cửa sổ Trợ giúp và hỗ trợ** (chương trình hệ thống mới; `source/XP-Help-Contents|Mines|Input.dc.html`;
  `screen_specs.md` §17 mục XP-Help; token `themeXP.help`; chữ `docs/help_pages.txt`): XP *Windows Help* một khung — thanh
  nút Quay lại · Tiến · Mục lục, trang trắng có thanh cuộn XP, tiêu đề 12B xanh đậm, liên kết xanh (gạch chân + con trỏ
  bàn tay khi trỏ vào). 12 trang: Mục lục + 11 trang (app làm chuột / phím, Desktop và Start, Cửa sổ và thanh tác vụ,
  Explorer, Máy tính bỏ túi, Trình quản lý tác vụ, Ghi chú, Dò mìn, Xếp bài, FreeCell, Thẻ agent).
- Mở từ Trợ giúp › `Chủ đề trợ giúp` của từng chương trình → thẳng trang của nó; Explorer › `Trợ giúp và hỗ trợ`, Start ›
  `Trợ giúp` → Mục lục.
- **Start** (`XP-Start-Help`): cột phải thêm `Trợ giúp` dưới Cài đặt.
- Phiếu: `docs/phieu_panel/2026-11-29-tro-giup-va-ho-tro.md`
- Đổi luật: các mục `Chủ đề trợ giúp` / `Trợ giúp và hỗ trợ` (P-.37) không còn mờ; Start cột phải có 4 mục.
- Cần firmware: con trỏ hình bàn tay trên liên kết (đã có hình hand 16×19 P-.24); chữ các trang vào flash.

**Việc cần làm trong code:**
- Chương trình `Trợ giúp và hỗ trợ`: cửa sổ, thanh nút, trang đọc từ flash theo dòng, liên kết (nhấp, gạch chân dưới con
  trỏ, con trỏ bàn tay), lịch sử Quay lại / Tiến, thanh cuộn + ↑ ↓; vẽ lại từng vùng.
- Menu Trợ giúp của mọi chương trình: Chủ đề trợ giúp mở trang của chương trình đó; Start cột phải thêm Trợ giúp.

## P-2026-11-29.41 — FreeCell

- **FreeCell** (chương trình mới, skill Giải trí; `source/XP-FC-New|Play|EmptyCol|Win|Lost|Menu.dc.html`; `screen_specs.md`
  §17 mục XP-FreeCell; token `themeXP.freecell`): XP *FreeCell* — tiêu đề `FreeCell #<ván>`, thanh menu Trò chơi · Trợ giúp
  + `Còn lại: N` bên phải, nỉ xanh không thanh trạng thái; lá 28×38 (kiểu Xếp bài), 8 cột x 4 + 29k; 4 ô trống + 4 ô đích y
  44, bàn y 90 bước 12. Ván chia đúng thuật toán Microsoft (#1–32000). Nhấp chọn / nhấp đặt, nhấp đúp → ô trống, tự lên ô
  đích; cột trống → hộp `Chuyển tới cột trống` (Cả dãy / Một lá); thắng / hết nước → hộp Có / Không.
- Menu Trò chơi: Ván mới · Chọn ván... (mờ) · Chơi lại ván · Thống kê / Tùy chọn (mờ) · Hoàn tác · Thoát; Trợ giúp ›
  Giới thiệu FreeCell.
- **Start › Trò chơi ▸** (`XP-Start-Games3`): Dò mìn · FreeCell · Xếp bài.
- Phiếu: `docs/phieu_panel/2026-11-29-tro-choi-phu-kien-moi.md` (chọn FreeCell; Hearts / Paint / Pinball không làm — lý do
  trong đặc tả)
- Cần firmware: luật FreeCell thuần có test (chia ván Microsoft, nước đi hợp lệ, số lá đi một lần, tự lên ô đích, phát hiện
  hết nước), biểu tượng 16 / 32 FreeCell.

**Việc cần làm trong code:**
- Chương trình `FreeCell` (gói Giải trí): cửa sổ, thanh menu + menu thả, chơi bằng chuột (nhấp / nhấp đúp) và phím (Esc
  bỏ chọn), vẽ lại từng cột / ô; hộp cột trống, thắng, hết nước; Hoàn tác 1 bước; Chơi lại ván; Giới thiệu.
- Start › Tất cả chương trình › Trò chơi có 3 mục; FreeCell vào danh sách hay dùng khi mở, Alt+Tab, Thuộc tính (biểu tượng).

## P-2026-11-29.40 — Menu chuột phải: Sắp xếp biểu tượng, Hiện biểu tượng, Khởi chạy nhanh

- **Desktop** (`source/XP-Menu-DeskArrange.dc.html`, `XP-Desk-SortName`, `XP-Desk-NoIcons`; `screen_specs.md` §17 mục
  XP-CtxMore): `Sắp xếp biểu tượng ▸` mở menu con XP — `Tên` / `Loại` sắp lại cột biểu tượng (lưu); `Kích thước`,
  `Sửa đổi`, `✓ Tự sắp xếp`, `✓ Căn theo lưới` mờ; `✓ Hiện biểu tượng` bật / tắt (tắt = chỉ hình nền, cả Thùng rác).
- **Thanh tác vụ** (`XP-Menu-Toolbars`, `XP-Taskbar-QuickLaunch`): `Thanh công cụ ▸` = Địa chỉ / Liên kết / Màn nền (mờ) ·
  `Khởi chạy nhanh` bật / tắt; bật → tay nắm x 70 / 94 + biểu tượng Hiện màn nền (75, 219), nút cửa sổ từ x 99 (2 nút khi
  khay thời tiết bật, 3 khi tắt).
- **Menu con** không đủ chỗ hai bên → sát mép màn bên rộng hơn, đè menu cha (như XP).
- **Giữ mờ, có lý do** (ghi trong đặc tả): Dán, Dán lối tắt, Mới ▸; Tạo lối tắt, Xoá, Đổi tên; Xếp ×3, Khoá thanh tác vụ;
  menu cửa sổ Khôi phục / Di chuyển / Kích thước / Phóng to (cửa sổ luôn phóng to — XP cũng mờ các mục này).
- Phiếu: `docs/phieu_panel/2026-11-29-menu-chuot-phai-con-mo.md`
- Đổi luật: Khởi chạy nhanh bật thì thanh tác vụ chứa ít nút cửa sổ hơn (2 / 3 thay 3 / 4); Hiện biểu tượng tắt thì
  desktop không có Thùng rác (mở từ Explorer).
- Cần firmware: setting mới `deskSort` (0 Loại, 1 Tên), `deskIcons` (bật), `quickLaunch` (tắt) — lưu config.

**Việc cần làm trong code:**
- Menu desktop: mục Sắp xếp biểu tượng mở menu con; Tên / Loại sắp lại biểu tượng desktop, Hiện biểu tượng bật / tắt;
  lưu setting, vẽ lại desktop.
- Menu thanh tác vụ: Thanh công cụ mở menu con; Khởi chạy nhanh bật / tắt; thanh tác vụ vẽ vùng Khởi chạy nhanh, nút cửa
  sổ dời và giảm số nút; nhấp biểu tượng = Hiện màn nền.
- Menu con: luật đặt chỗ mới (sát mép màn khi hai bên đều thiếu).

## P-2026-11-29.39 — Hộp Thuộc tính và Đặt làm hình nền

- **Hộp Thuộc tính** (`source/XP-Prop-Photo|Trashed|Program|Bin|Taskbar.dc.html`; `screen_specs.md` §17 mục XP-Prop; token
  `themeXP.properties`): XP *Properties* = **cửa sổ riêng** có nút thanh tác vụ, khung như Thuộc tính màn hình (một tab,
  trang white (6, 41, 228×140), OK · Hủy · Áp dụng — Áp dụng mờ tới khi đổi gì).
  - Tệp ảnh: Loại tệp · Mở bằng · Vị trí · Cỡ (`32 KB (32.768 byte)`) · Kích thước · Chỉ đọc (mờ).
  - Tệp trong Thùng rác: Gốc · Đã xoá · Loại tệp · Cỡ · Kích thước.
  - Chương trình (desktop): Loại · Gói · Vị trí · Phiên bản + nút `Thêm / gỡ...`.
  - Thùng rác: Đang có (mục · KB) · Tối đa 16 mục · Xoá hẳn (mờ) · Hỏi trước khi xoá ✓ (mờ).
  - Thanh tác vụ (tiêu đề `Thanh tác vụ` — tên XP đầy đủ đè nút tiêu đề): xem trước thanh + khay, Khoá thanh tác vụ ✓ (mờ),
    **Hiện đồng hồ** đổi được (bỏ → khay không còn giờ).
- **Đặt làm hình nền** (`XP-Menu-SetWall`, `XP-Desk-PhotoCenter`): mục menu tệp ảnh nay sáng; như XP không hỏi; ảnh 188 ở
  giữa (26, 13) trên nền `#004E98` (kiểu Giữa — máy không co giãn), biểu tượng đè lên.
- Phiếu: `docs/phieu_panel/2026-11-29-hop-thuoc-tinh.md`
- Đổi luật: các mục `Thuộc tính` (menu tệp ảnh, dòng Thùng rác, biểu tượng desktop, Thùng rác, thanh tác vụ) và `Đặt làm
  hình nền` không còn mờ; Thuộc tính là cửa sổ (vào danh sách cửa sổ, Alt+Tab), không phải hộp trong cửa sổ.
- Cần firmware: setting mới `showClock` (Hiện đồng hồ, mặc định bật, lưu config); kiểu hình nền mới 3 = ảnh giữa + tên
  tệp ảnh (lưu config); cỡ tệp theo byte.

**Việc cần làm trong code:**
- Cửa sổ Thuộc tính (một chương trình hệ thống, nhiều đối tượng): mở từ Explorer › Tệp / menu tệp › Thuộc tính, menu dòng
  Thùng rác, menu biểu tượng desktop (chương trình / Thùng rác), menu thanh tác vụ › Thuộc tính; vẽ theo XP-Prop; OK /
  Hủy / Áp dụng / ×; Thêm / gỡ... mở Thêm / gỡ chương trình.
- Thanh tác vụ: Hiện đồng hồ tắt → không vẽ giờ ở khay (khay hẹp lại), lưu setting.
- Đặt làm hình nền: desktop vẽ nền `#004E98` + ảnh đã chọn ở (26, 13) (giải mã JPEG 188 như Ảnh); Thuộc tính màn hình ›
  Màn nền hiện mục này; xoá ảnh đó → về Đồi xanh.

## P-2026-11-29.38 — Hộp Giới thiệu (Trợ giúp › Giới thiệu …)

- **Hộp Giới thiệu** (`source/XP-About-Calc.dc.html`, `XP-About-Explorer.dc.html`; `screen_specs.md` §17 mục XP-About;
  ảnh `XPAboutCalc.png`, `XPAboutExplorer.png`; token `themeXP.about`): hộp XP *About* dùng chung (8, 26, 224×184), tiêu đề
  `Giới thiệu <tên>`, chỉ ×; biểu ngữ = logo màn đăng nhập (cờ + Window xp) trên xpWelcome + `glimmer` 16B, vạch cam;
  biểu tượng 32 + tên chương trình 12B, `Phiên bản 0.23.0`, `Máy glimmer-5769`, `ESP8266 · 160 MHz`; dưới vạch khắc
  `Bộ nhớ trống: 24 KB / 80 KB`, `Flash trống: 412 KB / 1 MB`, `Đã chạy: 2NG 3G 14P` (mờ); OK (166, 186) chọn sẵn.
  - Hộp thoại của cửa sổ: không có nút thanh tác vụ, chặn cửa sổ dưới; số đọc khi mở, không tự cập nhật.
- Phiếu: `docs/phieu_panel/2026-11-29-gioi-thieu-tro-giup.md`

**Việc cần làm trong code:**
- Mọi chương trình có menu Trợ giúp (Explorer, Máy tính bỏ túi, Trình quản lý tác vụ, Ghi chú, Xếp bài, Dò mìn): mục
  `Giới thiệu <tên>` mở hộp với tên + biểu tượng của chương trình đó (Explorer: `glimmer` + biểu tượng Máy tính).
- Hộp đọc phiên bản firmware, tên máy, heap trống, flash trống, thời gian chạy lúc mở; OK / Enter / Esc / × đóng và vẽ lại
  phần bị che; nhấp ngoài hộp không làm gì; `/api/state` báo hộp đang mở.

## P-2026-11-29.37 — Menu thả cho mọi thanh menu, Dò mìn có thanh menu

- **Menu thả chung** (`screen_specs.md` §17 mục XP-Drop; token `themeXP.dropMenu`): bấm một mục thanh menu → menu XP
  ngay dưới (y 39), mục 17 / vạch 7, ✓ / • / ▸, mục mờ vẫn sáng dưới con trỏ nhưng không làm gì; tràn phải → dời trái
  (mép ≤ 236); menu con không đủ chỗ → mở sang trái. Không ghi phím tắt. Trợ giúp mọi chương trình: Chủ đề trợ giúp (mờ) ·
  — · Giới thiệu <tên> (hộp ở phiếu Giới thiệu).
- **Explorer** (`source/XP-Ex-MenuFile|MenuEdit|MenuView|MenuTools|MenuHelp`, `XP-Ex-BackDrop`, `XP-Ex-ViewDrop`,
  `XP-Ex-Details`): Tệp Mở · Xoá · Đổi tên (mờ) · Thuộc tính · Đóng; Sửa cả menu mờ; Xem Hình thu nhỏ / Chi tiết + Làm
  mới; Công cụ mờ; ▾ Quay lại = danh sách chỗ đã qua; Xem ▾ = 2 cách xem; **cách xem Chi tiết** cho Ảnh của tôi (Tên | Cỡ |
  Loại, thanh cuộn).
- **Máy tính bỏ túi** (`XP-Calc-MenuEdit|MenuView|MenuHelp`): Chép / Dán (bộ nhớ tạm RAM riêng), Chuẩn • · Khoa học (mờ)
  · Nhóm chữ số ✓.
- **Trình quản lý tác vụ** (`XP-TM-MenuFile|MenuOptions|MenuView|MenuWindow|MenuHelp`): Thoát; Thu nhỏ khi dùng ✓; Làm
  mới ngay · Tốc độ cập nhật ▸ Cao / Thường / Thấp / Tạm dừng; Cửa sổ › Thu nhỏ · Đưa lên trước.
- **Ghi chú** (`XP-Note-MenuEdit|MenuFormat|MenuView|MenuHelp`) và **Xếp bài** (`XP-Sol-MenuHelp`): Sửa / Định dạng / Xem
  mờ (chỉ xem; Tự xuống dòng luôn bật → Thanh trạng thái mờ như XP); Trợ giúp.
- **Dò mìn** (`XP-Mines-Bar`, `XP-Mines-MenuGame`, `XP-Mines-MenuHelp`; token `themeXP.mines.p37`): thanh menu Trò chơi ·
  Trợ giúp; **ô 16 → 15 px** để bàn vẫn vừa: bảng đếm (49, 42, 141×29), bàn (49, 72, 141×141), ô (52 + 15c, 75 + 15r);
  Trò chơi: Ván mới · Sơ cấp ✓ · Trung cấp / Cao cấp / Tùy chỉnh (mờ) · Dấu hỏi (mờ) · Thoát.
- Phiếu: `docs/phieu_panel/2026-11-29-menu-tha-thanh-menu.md`
- Đổi luật: Dò mìn bỏ "không có thanh menu" của P-.25 (ô 15 px); Trợ giúp của Trình quản lý tác vụ ghi `Giới thiệu Quản lý
  tác vụ` (tên đầy đủ quá 236 px).
- Cần firmware: dữ liệu mới — cách xem Chi tiết theo thư mục, bộ nhớ tạm + nhóm chữ số của Máy tính bỏ túi, tốc độ cập nhật
  và "Thu nhỏ khi dùng" của Trình quản lý tác vụ (RAM, không lưu).

**Việc cần làm trong code:**
- Mọi cửa sổ có thanh menu: bấm mục → mở menu thả (bảng hằng trong flash), sáng mục dưới con trỏ, phím ↑ ↓ ← → Enter Esc,
  chọn mục → làm việc như mô tả trong XP-Drop; đóng = vẽ lại phần bị che; `/api/state` báo menu đang mở.
- Explorer: ▾ Quay lại / Xem ▾ (nút lõm + menu), cách xem Chi tiết cho Ảnh của tôi, Làm mới, Đóng; Tệp theo tệp đang chọn.
- Máy tính bỏ túi: Chép / Dán, Nhóm chữ số. Trình quản lý tác vụ: Thoát, Thu nhỏ khi dùng, Làm mới ngay, tốc độ cập nhật
  (0,5 / 1 / 4 s / dừng), Thu nhỏ / Đưa lên trước tác vụ đang chọn.
- Kênh `Mines`: thanh menu, ô 15 px, bố cục mới; Trò chơi › Ván mới / Thoát.
- Mục `Giới thiệu …` mở hộp Giới thiệu khi phiếu đó áp xong (trước đó: không làm gì).

## P-2026-11-29.36 — Soát lại theo Windows XP thật: Ảnh, thanh menu, Explorer, Start, Đăng xuất

- **Ảnh** (`source/XP-Photo-Viewer.dc.html`, `XP-Photo-Slideshow.dc.html`; `screen_specs.md` §17 mục XP-Fix): cửa sổ =
  *Windows Picture and Fax Viewer* — **không tự chuyển ảnh**; thanh nút dưới Ảnh trước · Ảnh sau | Trình chiếu | Xoá; ảnh
  hiện 164 hàng giữa. **Trình chiếu** = chế độ riêng toàn màn đen, tự chuyển, thanh nút nhỏ góc trên phải khi chuột động.
- **Thanh menu XP** cho Máy tính bỏ túi (`Sửa · Xem · Trợ giúp`), Xếp bài (`Trò chơi · Trợ giúp`, Trò chơi › Ván mới),
  Trình quản lý tác vụ (`Tệp · Tùy chọn · Xem · Cửa sổ · Trợ giúp`) — nội dung dời 18 px (`XP-Calc-Menu`, `XP-Sol-Menu`,
  `XP-TaskMgr-Menu`, `XP-TaskMgr-PerfMenu`). Dò mìn chưa (vẽ lại sau).
- **Explorer** (`XP-Explorer-Bar`, `XP-Explorer-PhotosBar`, `XP-Explorer-TrashBar`): menu + thanh Standard Buttons
  (Quay lại ▾ · Tiến · Lên · Xem ▾); Ảnh của tôi 3 cột + cuộn.
- **Start** (`XP-Start-XP`, `XP-Start-Final`): dòng phụ ghim `Anthropic` / `OpenAI`; hay dùng biểu tượng 32, 2 hàng; cột phải
  **Ảnh** · **Máy tính** · Cài đặt; dải dưới trái `Đăng xuất`.
- **Đăng xuất** (`XP-LogOff`, `XP-Welcome`): hộp *Log Off Windows* (Chuyển · Đăng xuất · Hủy) → màn chào XP với ô Clawd.
- **Desktop** (`XP-Desk-BinCorner`): Thùng rác ở góc dưới phải.
- Đổi luật: Ảnh không tự chuyển trong cửa sổ (slideshow chỉ trong Trình chiếu); Start bỏ Desktop / Số liệu / Thêm-gỡ ở cột
  phải, thêm Ảnh / Máy tính; hay dùng còn 2; Đăng xuất thay Khởi động lại (vẫn trong Tắt máy tính); Thùng rác rời cột trái.
- Cần firmware: thanh menu dùng chung + menu thả; thanh nút Explorer (lịch sử Quay lại / Tiến); chế độ Trình chiếu toàn màn;
  hộp Đăng xuất + màn chào có ô người dùng; biểu tượng 32 hay dùng; màu `#003399`, `#F0A030`, `#B8661E`, `#D6D0C5`.

**Việc cần làm trong code:**
- Kênh Photo: thanh nút + nút hot; bỏ tự chuyển; Trình chiếu toàn màn (Esc / đóng về cửa sổ).
- Máy tính bỏ túi, Xếp bài, Trình quản lý tác vụ, Explorer: thanh menu và bố cục mới; Explorer Quay lại / Tiến / Lên.
- Start: bố cục mới; Đăng xuất → hộp → màn chào → nhấp ô → desktop.
- Desktop: Thùng rác góc dưới phải.

## P-2026-11-29.35 — Xếp bài và Ghi chú kiểu Windows XP

- **Kênh mới Xếp bài** (`source/XP-Sol-New|Play|Win|Stuck.dc.html`; `screen_specs.md` §17 mục XP-Sol; ảnh `XPSolNew.png`,
  `XPSolPlay.png`, `XPSolWin.png`, `XPSolStuck.png`) — XP *Solitaire* rút 1 lá: nỉ xanh, lá 30×40, 7 cột bước 33, số + chất
  trong 12 px trên; chọn lá = đảo màu; nhấp chọn / nhấp đặt, nhấp đúp lên ô đích; `Điểm` + `Giờ` ở thanh trạng thái;
  hộp thắng / hết nước đi (Có / Không). Không thanh menu, không hoạt ảnh lá nảy.
- **Kênh mới Ghi chú** (`source/XP-Note*.dc.html`; mục XP-Note; ảnh `XPNote.png`, `XPNoteMenu.png`, `XPNoteOpen.png`,
  `XPNoteEmpty.png`) — XP *Notepad* chỉ xem: thanh menu, chữ JBMono-11 30 ký tự / dòng, thanh cuộn XP; menu Tệp (Mở...,
  Thoát; còn lại mờ); hộp Mở; chưa có ghi chú = `Không tên - Ghi chú` trang trắng.
- **Start** (`source/XP-Start-Acc2.dc.html`, `XP-Start-Games2.dc.html`): Phụ kiện ▸ Ghi chú, Máy tính bỏ túi; Trò chơi ▸
  Dò mìn, Xếp bài — menu con cao 44.
- Máy chưa có.
- Phiếu: `docs/phieu_panel/2026-11-29-tro-choi-them-notepad.md`
- Cần firmware: màu `#008000`, `#00A000`, `#00C000`, `#1C4FBF`, `#00E0E0`, thanh cuộn `#C3D3FD` / `#93A9E0` / `#4D6185`
  / `#7F95CF`; biểu tượng 16 Xếp bài + Ghi chú; ván Xếp bài trong RAM (52 lá); **nguồn chữ Ghi chú**: lưu tin nhắn cuối
  của agent theo project (vd. `/notes/<project>.txt`, từ `/hook` Stop / Notification) và đọc từng đoạn.

**Việc cần làm trong code:**
- Xếp bài: thiết bị giữ ván, hiểu nhấp / nhấp đúp / F2; chỉ vẽ lại cột đổi + ô giờ; phát hiện thắng / hết nước đi.
- Ghi chú: đọc tệp từng đoạn, cuộn (bánh xe / ▲▼ / phím), menu Tệp, hộp Mở chọn project.
- Start: menu con thư mục 2 mục (`folderBox` / `folderHit` theo số mục).

## P-2026-11-29.34 — Thêm / gỡ chương trình, Cài đặt và menu biểu tượng desktop kiểu Windows XP

- **Cửa sổ mới Thêm / gỡ chương trình** (`source/XP-AddRemove*.dc.html`; `screen_specs.md` §17 mục XP-AddRemove; ảnh
  `XPAddRemove.png`, `XPAddRemoveConfirm.png`, `XPAddRemoveLast.png`, `XPAddRemoveAdd.png`) — theo *Add or Remove
  Programs*: thanh trái `Đã cài` / `Thêm`; danh sách gói, dòng chọn mở rộng có mô tả + nút `Gỡ` / `Thêm`; hộp `Gỡ chương
  trình`; gói cuối → `Gỡ` mờ + `Cần giữ ít nhất một chương trình.`
- **Cửa sổ mới Cài đặt** (`source/XP-Control.dc.html`; ảnh `XPControl.png`) — Control Panel Classic view: Hiển thị · Ngày
  và giờ · Thêm / gỡ · Vùng · Thẻ agent (nhấp đúp mở).
- **Hộp mới Vùng và ngôn ngữ** (`source/XP-Region.dc.html`; ảnh `XPRegion.png`): 24 giờ / 12 giờ SA/CH (`clock24h`) + ví dụ.
- **Hộp mới Thẻ agent** (`source/XP-AgentCards.dc.html`; ảnh `XPAgentCards.png`): Giữ màn tới khi trả lời
  (`pinApprovals`), Hiện danh sách Agents (`showAgents`), Ban đêm: Hiện thẻ duyệt, câu hỏi (`agentNightShow`).
- **Menu biểu tượng desktop** (`source/XP-Menu-Icon*.dc.html`; ảnh `XPMenuIconProg.png`, `XPMenuIconTrash.png`,
  `XPMenuIconTrashEmpty.png`): chương trình **Mở** · Tạo lối tắt / Xoá / Đổi tên (mờ) · Thuộc tính (mờ); Thùng rác
  **Mở** · Dọn sạch Thùng rác (mờ khi rỗng) · Thuộc tính (mờ).
- Chế độ đêm, giờ, tối khi rảnh: không vẽ hộp riêng — đã ở Thuộc tính màn hình › Bảo vệ màn hình (P-.30). Độ sáng đêm
  (`nightBright`) chưa có chỗ trên máy.
- Máy chưa có: Start › `Cài đặt` / `Thêm / gỡ` chưa mở gì; chuột phải biểu tượng chỉ chọn.
- Phiếu: `docs/phieu_panel/2026-11-29-cai-dat-them-go-menu-bieu-tuong.md`
- Cần firmware: Prog mới (AddRemove, Control, Region, AgentCards), menu kind `icon`; màu `#6375D6`, `#8DA0EE`, `#B9C8F5`,
  `#DCE6F8`; biểu tượng quả địa cầu 16; gỡ / thêm skill trên máy (lưu `skills_on`, R-SK-1/2).

**Việc cần làm trong code:**
- Start › `Thêm / gỡ` và `Cài đặt` mở 2 cửa sổ mới; biểu tượng Cài đặt mở cửa sổ / hộp tương ứng.
- Thêm / gỡ: chọn dòng, Gỡ → hộp → bỏ skill (đóng cửa sổ của nó), Thêm → bật skill; gói cuối không gỡ được.
- Vùng / Thẻ agent: OK / Áp dụng lưu setting như Thuộc tính màn hình.
- Chuột phải biểu tượng desktop → chọn + menu; Mở = nhấp đúp; Dọn sạch Thùng rác → hộp xác nhận.

## P-2026-11-29.33 — Menu chuột phải thanh tác vụ và tệp, Máy tính bỏ túi trong Start

- **Menu thanh tác vụ** (`source/XP-Menu-Taskbar.dc.html`; `screen_specs.md` §17 mục XP-Menu-Taskbar; ảnh
  `XPMenuTaskbar.png`) — như XP: `Thanh công cụ ▸` · 3 mục xếp cửa sổ · `Hiện màn nền` · `Trình quản lý tác vụ` ·
  ✓ `Khoá thanh tác vụ` · `Thuộc tính`; mờ: thanh công cụ, xếp cửa sổ, khoá, thuộc tính. 177×178, mở lên trên chỗ bấm.
- **Start › Tất cả chương trình** (`source/XP-Start-Folders.dc.html`, `XP-Start-NoFun.dc.html`; ảnh `XPStartFolders.png`,
  `XPStartNoFun.png`) — như XP: thư mục `Phụ kiện ▸` (Máy tính bỏ túi) và `Trò chơi ▸` (Dò mìn) đứng đầu khi Giải trí
  bật; menu con mở sang trái (5, 2 + 20k, 140×24). Bỏ `Thêm / gỡ` khỏi danh sách.
- **Cột hay dùng** (`source/XP-Start-RecentCalc.dc.html`; ảnh `XPStartRecentCalc.png`): Máy tính bỏ túi vào danh sách
  gần nhất như mọi chương trình.
- **Menu tệp** (`source/XP-Menu-FilePhoto.dc.html`, `XP-Menu-FileTrash.dc.html`; ảnh `XPMenuFilePhoto.png`,
  `XPMenuFileTrash.png`): ảnh — **Mở** · `Đặt làm hình nền` (mờ) · `Xoá` · `Thuộc tính` (mờ); Thùng rác — `Khôi phục` ·
  `Cắt` (mờ) · `Xoá` · **Thuộc tính** (mờ). Chuột phải chọn luôn tệp.
- Máy đang: đã có menu thanh tác vụ (vẽ như menu desktop, `b8b032f`) — kiểm lại theo danh sách mục / vị trí ở trên;
  chưa có thư mục Start, chưa có menu tệp.
- Phiếu: `docs/phieu_panel/2026-11-28-menu-thanh-tac-vu-va-start-may-tinh.md`
- Đổi luật: Dò mìn chuyển vào `Trò chơi ▸`, `Thêm / gỡ` rời Tất cả chương trình (P-.25); Máy tính bỏ túi vào danh sách
  hay dùng.
- Cần firmware: menu kind `file` (+ chỗ: ảnh / thùng rác), menu con thư mục (Start `sub` = thư mục + mục trong nó);
  biểu tượng thư mục 16.

**Việc cần làm trong code:**
- Menu thanh tác vụ: đúng mục / mờ / ✓ / vị trí như đặc tả; `Hiện màn nền`, `Trình quản lý tác vụ` làm việc.
- Start: hàng thư mục + menu con bên trái; hover chỉ vẽ lại 2 hàng; Máy tính bỏ túi trong `noteRecent`.
- Explorer: chuột phải trên ảnh / mục Thùng rác → chọn + menu tệp; `Mở` = nhấp đúp, `Xoá` → hộp xác nhận, `Khôi phục`.

## P-2026-11-28.32 — Máy tính, Ảnh của tôi và Thùng rác kiểu Windows XP

- **Kênh mới Explorer** (`source/XP-Explorer-Computer|Photos|Confirm|Trash|TrashEmpty.dc.html`,
  `source/XP-Desk-TrashFull.dc.html`; `screen_specs.md` §17 mục XP-Explorer; ảnh `XPExplorer*.png`, `XPDeskTrashFull.png`)
  — theo *Windows Explorer* / *Recycle Bin*:
  - Một cửa sổ, 3 chỗ xem; bỏ thanh công cụ / địa chỉ / khung tác vụ; thân trắng, thanh trạng thái 2 ô.
  - Máy tính: nhóm `Ổ đĩa` (`Bộ nhớ (C:)`, thanh dung lượng, `trống 412 KB / 1 MB`), nhóm `Thư mục` (`Ảnh của tôi`,
    `Hình nền`).
  - Ảnh của tôi: ảnh thu nhỏ 47 px (1/4), 4 cột, tên dưới; chỉ ảnh trên máy (8 ảnh mới nhất của app + ảnh mẫu).
  - Xoá ảnh: hộp `Xác nhận xoá tệp` (`Có` / `Không`).
  - Thùng rác: `Dọn sạch Thùng rác` / `Khôi phục` + ListView `Tên | Cỡ | Đã xoá`; rỗng → nút mờ.
  - Desktop: Thùng rác có mục → biểu tượng thùng đầy.
  - Máy chưa có; biểu tượng Thùng rác chưa mở được.
- Phiếu: `docs/phieu_panel/2026-11-27-my-computer-thung-rac.md`
- Đổi luật: Start › `Thiết bị` (chỗ My Computer của Start XP) mở cửa sổ Máy tính; không thêm biểu tượng Máy tính lên
  desktop (cột đã đủ 4 ô); biểu tượng Thùng rác mở Thùng rác.
- Cần firmware: dung lượng LittleFS tổng / trống; Thùng rác (xoá = chuyển vào `/trash/`, khôi phục, dọn); giải mã ảnh
  thu 1/4; biểu tượng thùng đầy; màu `#ACA899` (khung ảnh) đã có.

**Việc cần làm trong code:**
- Kênh `Explorer` (hệ thống): 3 chỗ xem theo lệnh app; mục chọn / mở / xoá / khôi phục / dọn do app gửi; hộp xác nhận
  như menu; mỗi ảnh thu nhỏ vẽ riêng (an toàn khi vẽ lại dưới con trỏ).
- Desktop: biểu tượng Thùng rác đổi bản đầy / trống theo số mục.

## P-2026-11-28.31 — Máy tính bỏ túi (Calculator) kiểu Windows XP

- **Kênh mới Calc** (`source/XP-Calc.dc.html`, `XP-Calc-Down.dc.html`, `XP-Calc-Hover.dc.html`, `XP-Calc-Error.dc.html`;
  `screen_specs.md` §17 mục XP-Calc; ảnh `XPCalc.png`, `XPCalcDown.png`, `XPCalcHover.png`, `XPCalcError.png`) — theo
  *Calculator* Standard:
  - Tiêu đề `Máy tính bỏ túi`; bỏ thanh menu (như Dò mìn).
  - Ô hiển thị trắng, số JBMono-16B căn phải (`0.` lúc đầu); ô bộ nhớ `M`; `Backspace` / `CE` / `C` đỏ.
  - Lưới 6 × 4 nút 34×26: MC MR MS M+ · 7 8 9 / sqrt · 4 5 6 * % · 1 2 3 - 1/x · 0 +/- . + =; số xanh, phép tính đỏ.
  - Nút nhấn lõm, nút hot viền cam; lỗi `Không thể chia cho 0.`
  - Máy chưa có.
- Phiếu: `docs/phieu_panel/2026-11-27-calculator.md`
- Đổi luật: Máy tính bỏ túi thuộc skill Giải trí (`fun`, cùng Dò mìn) — có mục Start › Tất cả chương trình, không biểu
  tượng desktop.
- Cần firmware: `POST /api/calc {display, mem, down}` (hoặc tương tự) và `/api/state` `calc`; màu mặt nút nhấn
  `#DCD8CC` / `#A7A495`.

**Việc cần làm trong code:**
- Kênh `Calc`: vẽ theo đặc tả; nhận chuỗi hiển thị, bộ nhớ, nút đang nhấn từ app; chỉ vẽ lại nút đổi + ô hiển thị.
- App: giữ phép tính như XP Standard (trái sang phải, `=` lặp), click nút / phím số gửi trạng thái.

## P-2026-11-28.30 — Thuộc tính màn hình (Display Properties) kiểu Windows XP

- **Kênh mới Display** (`source/XP-Display-Desktop|Saver|SaverList|Settings.dc.html`, `screen_specs.md` §17 mục
  XP-Display; ảnh `XPDisplayDesktop.png`, `XPDisplaySaver.png`, `XPDisplaySaverList.png`, `XPDisplaySettings.png`) — theo
  *Display Properties*:
  - Tiêu đề `Thuộc tính màn hình`; tab `Màn nền` / `Bảo vệ màn hình` / `Cài đặt` (bỏ Themes, Appearance); màn hình CRT
    xem trước mỗi tab; nút `OK` / `Hủy` / `Áp dụng` (mờ tới khi có thay đổi).
  - Màn nền: danh sách (Không) / Đồi xanh / Ảnh của bạn; `Duyệt...` mờ; `Gửi ảnh nền từ app glimmer.`
  - Bảo vệ màn hình: ô chọn chế độ = `nightMode` 0–3, giờ bắt đầu / kết thúc chỉ đọc, ☑ `Tối khi rảnh 15 phút`.
  - Cài đặt: thanh trượt `Độ sáng` (Ít · % · Nhiều), `240 x 240`, ☑ `Đảo màu`.
  - Máy chưa có; mục `Thuộc tính` của menu desktop chưa mở gì.
- Phiếu: `docs/phieu_panel/2026-11-27-display-properties.md`
- Cần firmware: màu vỏ màn hình `#8A8A8A` / `#D4D0C8`, đèn `#21A121`; giải mã hình nền thu 1/4 cho màn xem trước;
  chọn hình nền (Không) = nền một màu, Đồi xanh = nền dự phòng (dù đã có /wallpaper.jpg).

**Việc cần làm trong code:**
- Kênh `Display` (hệ thống): menu desktop › `Thuộc tính` mở nó; tab, mục chọn, danh sách mở, nút do app gửi; đổi giá
  trị qua `/api/settings` (cùng chỗ lưu với app); đổi một mục chỉ vẽ lại mục đó + màn xem trước.
- App: cửa sổ Thuộc tính màn hình trong màn mô phỏng chạm được như Đồng hồ.

## P-2026-11-28.29 — Alt+Tab: đổi qua lại các cửa sổ như Windows XP

- **Lớp vẽ đè Alt+Tab** (`source/XP-AltTab-3|1|6.dc.html`, `screen_specs.md` §17 mục XP-AltTab; ảnh `XPAltTab3.png`,
  `XPAltTab1.png`, `XPAltTab6.png`) — theo hộp chuyển tác vụ của XP:
  - Hộp giữa vùng y 0–213: viền `#0A246A`, nền `#D3E5FA`; hàng biểu tượng 32 px các cửa sổ đang mở (dùng gần nhất
    trước), ô 40×38, tối đa 5 mỗi hàng; ô chọn khung xpSelect 2 px; ô tên trắng dưới cùng, JBMono-11 căn giữa.
  - Mở → chọn sẵn cửa sổ thứ hai; 1 cửa sổ → chính nó; không cửa sổ → không hiện hộp; Shift+Tab lùi.
  - Máy chưa có.
- Phiếu: `docs/phieu_panel/2026-11-27-alt-tab.md`
- Cần firmware: menu kind `alttab` + `sel` trong `/api/menu` và `/api/state` `menu`; màu `#0A246A`, `#D3E5FA` (đã có ở
  Start menu); biểu tượng 32 px cho Ngày và Giờ / Trình quản lý tác vụ (16 px ×2).

**Việc cần làm trong code:**
- Vẽ hộp Alt+Tab như menu (dừng `tick()` kênh dưới); đổi `sel` chỉ vẽ lại 2 ô + ô tên; `kind:none` → `draw()` lại.
- App: giữ Alt + Tab / Shift+Tab → gửi `alttab` + `sel`; nhả Alt → mở cửa sổ đã chọn (như chạm nút thanh tác vụ).

## P-2026-11-28.28 — Trình quản lý tác vụ kiểu Windows XP

- **Kênh mới TaskMgr** (`source/XP-TaskMgr-Apps|Hover|Empty|Perf|Net.dc.html`, `screen_specs.md` §17 mục XP-TaskMgr;
  ảnh `XPTaskMgrApps.png`, `XPTaskMgrHover.png`, `XPTaskMgrEmpty.png`, `XPTaskMgrPerf.png`, `XPTaskMgrNet.png`) — theo
  *Windows Task Manager*:
  - Tiêu đề `Trình quản lý tác vụ` (140 px), biểu tượng cửa sổ có đồ thị xanh; bỏ thanh menu; 3 tab `Ứng dụng` /
    `Hiệu năng` / `Mạng` (bỏ Processes, Users).
  - Ứng dụng: ListView `Tác vụ | Trạng thái` (mỗi cửa sổ đang mở một dòng, `Đang chạy`, dòng chọn xpSelect); nút
    `Kết thúc tác vụ`, `Chuyển tới` (bỏ `Tác vụ mới...`); trống → nút mờ; con trỏ trên nút → viền cam *hot* như XP.
  - Hiệu năng: đo CPU / Bộ nhớ (LED xanh trên đen) + đồ thị lịch sử lưới xanh; `Bộ nhớ (KB)` Còn trống / Khối lớn;
    `Đã chạy`.
  - Mạng: đồ thị cường độ Wi-Fi % + ListView `Mạng | Tín hiệu | IP`.
  - Thanh trạng thái 3 ô: `Tác vụ: N` · `CPU: x%` · `Trống: yK`.
  - Đổi chữ so với phiếu: `Khối lớn nhất` → `Khối lớn`, `Thời gian chạy` → `Đã chạy` (vừa ô).
  - Máy chưa có.
- Phiếu: `docs/phieu_panel/2026-11-27-task-manager.md`
- Cần firmware: màu đồ thị XP — đen `#000000`, xanh `#00FF00`, xanh tối `#007F00`, lưới `#008040`; biểu tượng `#0A4BE0` /
  `#004000`; CPU % (ví dụ tỷ lệ thời gian `loop()` bận); lịch sử 38 điểm CPU / heap và 48 điểm RSSI trong RAM.

**Việc cần làm trong code:**
- Kênh `TaskMgr` (hệ thống, không skill, không biểu tượng desktop): mở từ Ctrl+Alt+Del / menu thanh tác vụ của app; tab,
  dòng chọn, nút do app gửi; Kết thúc tác vụ = app gửi danh sách cửa sổ mới.
- Mỗi giây: cuộn đồ thị tab đang hiện + số đo + ô thanh trạng thái đổi — không vẽ lại cả cửa sổ; lịch sử không xoá khi
  vẽ lại dưới con trỏ.
- Menu chuột phải thanh tác vụ: thêm mục `Trình quản lý tác vụ` (như XP).

## P-2026-11-28.27 — Cửa sổ Ảnh lấy ảnh từ điện thoại

- **Kênh Photo** (mới `source/XP-Photo-Phone.dc.html`, `XP-Photo-Asking.dc.html`, `XP-Photo-Offline.dc.html`; sửa
  `XP-Photo-Empty.dc.html`; `screen_specs.md` mục XP-Photo; ảnh `XPPhotoPhone.png`, `XPPhotoAsking.png`,
  `XPPhotoOffline.png`, `XPPhotoEmpty.png`) — theo *Windows Picture and Fax Viewer*:
  - Từ điện thoại: tiêu đề `Ảnh · 3/40` (70 px) — thứ tự trong kho của app.
  - Đang xin ảnh kế tiếp: giữ ảnh cũ + con trỏ chờ XP-Open (mũi tên (132, 160) + đồng hồ cát (142, 169)); ảnh mới về
    vẽ đè, con trỏ mất. Không hộp tải về, không màn trống.
  - Điện thoại vắng: tiêu đề `Ảnh · 3/8 · đã lưu` (126 px) — vị trí trong ảnh máy đã giữ; không thanh trạng thái.
  - Kho rỗng: `Chưa có ảnh` + `Thêm ảnh trong app glimmer` (182 px); bỏ `hoặc glimmer.local`.
  - Máy đang: vẽ đè ảnh mới ngay khi về, meta `index/count` / `i/n`; chưa có con trỏ chờ khi xin, chưa có `· đã lưu`.
- Phiếu: `docs/phieu_panel/2026-11-27-anh-tu-dien-thoai.md`

**Việc cần làm trong code:**
- Kênh `Photo`: lúc xin ảnh kế tiếp hiện con trỏ chờ trên ảnh cũ (chế độ chuột: con trỏ của app thành chờ); offline thêm
  `· đã lưu` vào tiêu đề; online ↔ offline chỉ vẽ lại tiêu đề; chữ kho rỗng như trên.

## P-2026-11-28.26 — Màn cài Wi-Fi hiện mã QR để quét bằng app

- **Màn hệ thống Đăng nhập** (`source/XP-SetupMode.dc.html`, `screen_specs.md` mục XP-SetupMode; ảnh `XPSetupMode.png`):
  - Mã QR giữa màn: khối trắng (46, 35, 148×148), 29×29 ô × 4 px từ (62, 51), viền trắng 4 ô, đen trên trắng —
    `WIFI:T:nopass;S:glimmer-setup;;` (phiên bản 3, ECC M; `drawSetupQr` có sẵn).
  - Cờ + `Window` nghiêng + `xp` thu vào dải trên (cờ (8, 3), chữ (40, 9), `xp` (110, 8)).
  - Hướng dẫn `Quét mã bằng app glimmer` JBMono-11 white, căn giữa, y 187 (168 px).
  - Dải dưới: nút nguồn + `Cài đặt Wi-Fi` giữ; thêm `glimmer-setup` xpWelcomeSub TL (141, 219), 91 px — dự phòng khi
    không có app (vào Wi-Fi tay).
  - Bỏ bố cục trái / phải (vạch x 116, ô người dùng, `192.168.4.1`).
  - Máy đang vẽ log-on không có QR.
- Phiếu: `docs/phieu_panel/2026-11-28-qr-man-log-on.md`

**Việc cần làm trong code:**
- Màn `SetupMode`: vẽ theo tọa độ trên, QR bằng `drawSetupQr(46, 35, 4, ssid)`; vẽ một lần, không đổi khi đang ở AP.

## P-2026-11-27.25 — Start đủ mọi chương trình, Dò mìn

- **Start › Tất cả chương trình** (`source/XP-Start-All-Full.dc.html`, `screen_specs.md` §17 XP-Start-All; ảnh `XPStartAllFull.png`):
  - Mọi chương trình đã cài: Claude, Codex, **AI hôm nay** 70, **Xu hướng** 56, **Agents** 42 (khi `showAgents`), Ảnh,
    Thời tiết, Đồng hồ, **Dò mìn** 42 (skill Giải trí), vạch, Thêm / gỡ. Menu con rộng 96 từ x 144 (lấn 7 px cột trái như
    XP); cao quá thì dời lên cho đáy ≤ 213 (đủ cả: (144, 2, 96×211)).
  - 4 icon 16 mới: đồng hồ đo, biểu đồ đường, hai người, quả mìn.
  - Máy đang có: menu con (151, 62, 89×131) chỉ Claude, Codex, Ảnh, Thời tiết, Đồng hồ.
- **Start, cột trái** (`source/XP-Start-Recent.dc.html`; ảnh `XPStartRecent.png`): 3 chương trình mở gần nhất (XP *most
  frequently used*), không kể Claude / Codex ghim; chưa đủ thì bù theo thứ tự skill.
- **Desktop** (`source/XP-Desk-Fun.dc.html`; ảnh `XPDeskFun.png`): biểu tượng `Dò mìn` 32×23 (ô xám nổi + mìn); cột 1 đủ →
  cột 2 tâm x 120, ô y 8 (XP Auto Arrange); ít chương trình thì vào cột 1 trước Thùng rác.
- **Kênh Mines — Dò mìn** (`source/XP-Mines*.dc.html`, `screen_specs.md` §17 XP-Mines; ảnh `XPMines.png`, `XPMinesPlay.png`,
  `XPMinesWin.png`, `XPMinesLose.png`): Minesweeper XP mức Beginner 9×9, 10 mìn.
  - Cửa sổ XP `Dò mìn` 42 px, icon mìn; **không thanh menu** (thân 192 px không đủ) — ván mới = click mặt cười.
  - Thân `#C0C0C0`; bảng đếm lõm (45, 26, 150×31): LED 7 đoạn 13×23 vẽ bằng hình (mìn còn lại (51, 30), giây (148, 30),
    `#FF0000` / tắt `#480000`), mặt cười 26×26 tại (107, 29) với 4 vẻ cười / há miệng / kính / mắt X.
  - Bảng lõm (45, 61, 150×150), ô 16 từ (48, 64): chưa mở nổi 2 px, mở phẳng, số JBMono-16B màu XP, cờ, mìn 13×13, mìn nổ
    nền đỏ, cờ sai = mìn gạch chéo.
  - Máy đang có: chưa có.
- Phiếu: `docs/phieu_panel/2026-11-27-start-du-chuong-trinh.md`, `docs/phieu_panel/2026-11-27-minesweeper.md`
- Đổi luật: cột trái Start = 3 chương trình mở gần nhất thay vì cố định theo skill. Menu con Tất cả chương trình dời lên
  khi cao (đỉnh không còn cố định y 62), rộng 96 từ x 144 — luật trúng đích Start của app (R-DK-22) đổi theo. Dò mìn bỏ
  thanh menu và dấu `?` của XP.
- Cần firmware: màu Dò mìn (`#C0C0C0`, `#808080`, `#FFFF00`, LED `#FF0000` / `#480000`, số `#0000FF` `#008000` `#000080`
  `#800000` `#008080`); skill `fun` + chương trình Dò mìn (biểu tượng desktop, mục Start); trạng thái ván (81 ô: mở / cờ /
  số / mìn, giây, mặt) và lệnh click trái / phải / giữ từ app; danh sách 3 chương trình mở gần nhất (RAM). Ảnh `@2x` ghép
  từ ảnh màn nền + chữ VLW thật; artboard = màn nền + điểm ảnh đổi (chữ là điểm ảnh).

**Việc cần làm trong code:**
- Start menu: menu con theo danh sách trên, khung x 144 rộng 96, đỉnh y 62 hoặc dời lên cho đáy ≤ 213; 4 icon 16 mới; cột
  trái = 3 chương trình mở gần nhất.
- Desktop: biểu tượng Dò mìn khi skill Giải trí bật, xếp theo cột như trên.
- Kênh `Mines` (mới): cửa sổ Dò mìn theo XP-Mines — bảng đếm, LED, mặt cười, bảng 9×9; luật XP; vẽ lại từng ô / từng LED;
  `draw()` an toàn dưới con trỏ.
- App (phiếu riêng phía app): luật trúng đích Start theo bố cục mới; skill Giải trí; click trái / phải / giữ trên bảng Dò mìn.

## P-2026-11-27.24 — Con trỏ chuột, mục đang sáng, tắt máy (app là chuột / bàn phím / nút nguồn)

- **Con trỏ** (`source/XP-Cursor-Sheet.dc.html`, `screen_specs.md` §17 XP-Pointer; ảnh `XPCursorSheet.png`):
  - Ba hình của XP thật, pixel thật, đen / trắng, không bóng: mũi tên 12×19 (điểm nóng mũi), bàn tay 16×19 (đầu ngón
    (5, 0)), chờ = mũi tên + đồng hồ cát 21×22 (cát xpAmber, 4 khung × 200 ms như XP-Open).
  - Bàn tay trên link (`XPCursorLink`, `glimmer.local` của Cài đặt) và 3 nút hộp Tắt máy tính; chờ khi cửa sổ vừa mở / đang
    tải — **gộp với con trỏ chờ của XP-Open**: vẽ tại chỗ chuột thay ô cố định (132, 160).
  - Không con trỏ trên Đêm, màn hệ thống, khi tắt màn / tắt máy.
  - Máy đang có: con trỏ tạm (mũi tên, bàn tay, đồng hồ cát 11×15 riêng).
- **Mục sáng** (`XP-Hover-Menu`, `XP-Hover-Start`; ảnh `XPHoverMenu.png`, `XPHoverStart.png`): mục dưới con trỏ / chọn bằng
  phím nền xpSelect chữ white — menu chuột phải (x+2, mục, w−4 × 17), Start cột trái (2, hàng, 149×20), cột phải (154, hàng,
  84×21), menu con Tất cả chương trình. Mục mờ cũng sáng, chữ giữ xám (như XP).
- **Nút hot** (`XP-Hot-Task`, `XP-Hot-Close`; ảnh `XPHotTask.png`, `XPHotClose.png`): nút thanh tác vụ mặt xpBtn → xpTaskHi;
  nút × `#E0523C` → `#F06A50`; nút _ → xpTitleHi. Không màu mới.
- **Đang tắt máy** (`XP-ShutDown`; ảnh `XPShutDown.png`): chrome welcome + chữ nghiêng `đang tắt máy...` 145×18 (JBMono-16B)
  tại (20, 96), bóng (21, 97) — như `đang cập nhật...`; 1,5 s rồi tối. Bật lại: khởi động 2,4 s → welcome 1 s → desktop trống.
- **Hộp Tắt máy tính** (`XP-TurnOff`; ảnh `XPTurnOff.png`; *Turn off computer* của XP): mở bằng Start › `Tắt máy` hoặc
  Alt+F4 trên desktop. Màn sau phủ chấm đen 50 % ((x + y) chẵn). Hộp (14, 50, 212×128): dải tiêu đề `Tắt máy tính` 12B
  84 px + cờ; 3 nút 24×24 `Chờ` 21 / `Tắt` 21 / `Khởi động` 63 + `lại`; nút `Hủy` 21 px. Nút dưới chuột sáng.
- **Start menu** (`XP-Start-Menu`, `XP-Start-All`; ảnh `XPStartMenu.png`, `XPStartAll.png`): `Tắt màn` → `Tắt máy` (49 px).
- Phiếu: `docs/phieu_panel/2026-11-27-con-tro-va-tat-may.md`
- Đổi luật: Start › `Tắt máy` mở hộp Tắt máy tính thay vì tắt màn ngay; tắt màn chuyển thành nút `Chờ` trong hộp.
  Con trỏ chờ của XP-Open đi theo chuột. Mục mờ sáng khi trỏ (khác gợi ý "mục mờ không sáng" của phiếu, theo XP thật).
- Cần firmware: con trỏ tới 21×22 (giới hạn hiện 16×20) + màu cát; con trỏ chờ thay hourglass 11×15; hover cho Start menu,
  menu con và nút hot (thanh tác vụ, × , _); màn đang tắt máy (bitmap nghiêng mới) và welcome 1 s khi bật lại; hộp Tắt máy
  tính + lệnh mở / chọn nút (app gửi). Ảnh `@2x` ghép từ ảnh màn nền + chữ VLW thật.

**Việc cần làm trong code:**
- Con trỏ (mọi màn có XP): 3 hình theo XP-Pointer; hình `wait` = mũi tên + đồng hồ cát 4 khung, tự chạy khung khi đang hiện;
  khi cửa sổ vừa mở / đang tải ở chế độ chuột, vẽ con trỏ chờ tại chỗ con trỏ thay (132, 160).
- Menu chuột phải, Start menu, menu con Tất cả chương trình: hàng `hover` tô xpSelect chữ white (mục mờ: chữ xám); đổi hàng
  chỉ vẽ lại hai hàng.
- Thanh tác vụ, nút tiêu đề: trạng thái hot khi con trỏ đứng trên (app báo, hoặc thiết bị tự tính từ vị trí con trỏ).
- Start menu: chữ `Tắt máy`.
- Màn đang tắt máy khi power `shutting`; bật lại thêm welcome 1 s trước desktop.
- Hộp Tắt máy tính: vẽ theo bảng XP-Pointer, nút sáng theo lệnh của app; Chờ / Tắt / Khởi động lại / Hủy = lệnh của app.
- App (phiếu riêng phía app): nhãn `Tắt màn` → `Tắt máy` trong Start menu của app, mở hộp Tắt máy tính.

## P-2026-11-26.23 — Dọn thiết kế: bỏ màn lỗi thời, cập nhật màn dùng chung

- **Bỏ 76 màn lỗi thời** khỏi canvas và `source/` (73 file; 3 phương án chưa từng chốt):
  - kiểu cũ trước XP (thay từ P-2026-11-26.8/.9): Claude, Codex, AI, Trend, Weather, Forecast, Clock, Info, Setup, Home,
    Agents, Attention, Night, Photo, màn hệ thống, dock dọc (`Dock`, `*-Dock`);
  - XP đã có bản thay: XP-Home (+ KeyBad, NoWeather), XP-Weather, XP-Forecast, XP-Clock, XP-Night, XP-Desktop,
    XP-Desk-Agent / Selected / Tray / Balloon / OneCol, XP-Weather-Loading (→ hộp thoại tải về P-.16), XP-Claude-B, XP-Max-A/B.
  - Ảnh `screens/@2x/` và mục đặc tả của các màn này giữ làm lịch sử; source cũ xem lịch sử git.
- **XP-Desk-All** (`source/XP-Desk-All.dc.html`; ảnh `XPDeskAll.png`): = desktop hiện hành (P-.17–.19: một cột, biểu tượng
  kiểu XP, nhãn không %) + Claude thu nhỏ trên thanh tác vụ. Màn này được nhúng trong XP-Open-1/2, XP-Open-Play,
  XP-Menu-Desktop — giờ các màn đó hiện đúng desktop.
- **Kênh Weather / Forecast** (`source/XP-Weather-Error.dc.html`, `XP-Weather-Stale.dc.html`, `XP-Forecast-Empty.dc.html`;
  `screen_specs.md` mục cùng tên; ảnh `XPWeatherError.png`, `XPWeatherStale.png`, `XPForecastEmpty.png`) vẽ lại theo cửa sổ
  có tab (P-.17): lỗi = tam giác cảnh báo XP + `Chưa có thời tiết` / `Máy chủ trả lỗi 500.` / `Đang tự thử lại...`; cũ =
  tiêu đề `Thời tiết · cũ 2G`, giá trị xpMuted, `Cập nhật: 2 giờ trước` xpAmber; Dự báo chưa có = ListView rỗng + `Chưa có
  dự báo`.

**Việc cần làm trong code:**
- Kênh `Weather`: trạng thái lỗi và dữ liệu cũ vẽ trong trang tab Hiện tại như trên.
- Kênh `Forecast` (tab Dự báo): chưa có dữ liệu → ListView rỗng + `Chưa có dự báo`.
- `tools/screens.py`: bỏ so sánh với các ảnh / source đã gỡ nếu có.

## P-2026-11-26.22 — Ngày và Giờ chạm được như Windows XP

- **Kênh Clock** (`source/XP-Clock-Props.dc.html`, mới `XP-Clock-Month.dc.html`, `XP-Clock-Zone.dc.html`,
  `XP-Clock-Net.dc.html`; `screen_specs.md` §17 mục XP-Real; ảnh `XPClockProps.png`, mới `XPClockMonth.png`,
  `XPClockZone.png`, `XPClockNet.png`) — theo *Date and Time Properties* XP thật:
  - 3 tab: `Ngày và giờ` / `Múi giờ` / `Internet` (*Internet Time*).
  - Tháng và năm tách như XP: ô chọn `Thg 11` (42 px, tên tháng ngắn của Windows tiếng Việt) + ô năm `2026` có ▲▼.
    Danh sách tháng 9 dòng + thanh cuộn. Chạm ngày → ô đó tô xanh (chỉ xem).
  - Ô giờ chỉ đọc (nền xám, ▲▼ mờ) vì giờ tự đồng bộ.
  - Tab Múi giờ: ô chọn `(GMT+07:00) Hà Nội` (126 px) + bản đồ thế giới ô 8 px, cột múi đang chọn sáng hơn; `Tự chỉnh giờ mùa
    hè` mờ (Việt Nam không có).
  - Tab Internet: ☑ `Tự đồng bộ với máy chủ`, `pool.ntp.org`, nút `Cập nhật ngay`, `Đã đồng bộ lúc 14:00 ngày 26/11/2026.`,
    `Lần tới: 15:00.`
  - Không có OK / Hủy / Áp dụng: đổi là áp ngay.
  - Máy đang vẽ 2 tab, ô `11/2026` một khối, không phản hồi chạm.
- Cần firmware: lệnh từ app cho tab / tháng / năm / ngày chọn / danh sách tháng hay múi giờ mở; đổi múi giờ (`tz_min` có
  sẵn) + tên nơi; đồng bộ lại NTP; giờ đồng bộ lần cuối (và lần tới) trong `/api/state`.

**Việc cần làm trong code:**
- Kênh `Clock`: 3 tab; ô tháng + ô năm; danh sách tháng; chọn ngày; ô giờ chỉ đọc; trang Múi giờ (bản đồ từ bảng `landRows`
  trong token) và trang Internet; vẽ lại đúng phần đổi.
- App: chạm trên màn mô phỏng cửa sổ Ngày và Giờ → gửi lệnh tương ứng; danh sách múi giờ chọn được.

## P-2026-11-26.21 — Bỏ bong bóng thời tiết

- **Kênh Home — desktop** (`screen_specs.md` §17 mục XP-Desk-Tray; `source/XP-Desk-Balloon.dc.html` giữ làm lịch sử, không
  áp): desktop không bao giờ hiện bong bóng thời tiết — đã có cửa sổ Thời tiết (tab Hiện tại / Dự báo). Biểu tượng thời tiết
  ở khay giữ (180, 220).
- Đổi luật: bỏ bong bóng (P-2026-11-26.15) — không hiện khi vào desktop, khi thời tiết đổi, hay theo `/api/balloon`; app chạm
  biểu tượng khay → mở cửa sổ Thời tiết (tab Hiện tại). `/api/state` `balloon` bỏ (hoặc luôn false).

**Việc cần làm trong code:**
- Kênh `Home`: bỏ bong bóng và phần vẽ lại hình nền dưới bong bóng.
- App: chạm biểu tượng thời tiết ở khay → mở cửa sổ Thời tiết thay cho bật bong bóng.

## P-2026-11-26.20 — Start menu kiểu Windows XP trên thiết bị

- **Start menu** (`source/XP-Start-Menu.dc.html`, `XP-Start-All.dc.html`, `screen_specs.md` §17 mục XP-Start; ảnh
  `XPStartMenu.png`, `XPStartAll.png`) — Start menu XP 2 cột thu vào (0, 0, 240×214):
  - Dải người dùng xanh Luna: ảnh Clawd 24×24 khung trắng, `Clawd` JBMono-16B (50 px); vạch cam 2 px.
  - Cột trái trắng: ghim Claude / Codex (icon lớn, JBMono-12B, `mức dùng` 56 px); Ảnh / Thời tiết / Đồng hồ (icon 16);
    `Tất cả chương trình` JBMono-12B 133 px + mũi tên xanh lá.
  - Cột phải `#D3E5FA`: `Desktop`, `Số liệu` (đậm); `Cài đặt`, `Thêm / gỡ`, `Thiết bị` (chữ `#0A246A`).
  - Dải dưới: `Khởi động lại` (nút xanh lá, chỗ Log Off) và `Tắt màn` (nút đỏ, chỗ Turn Off Computer).
  - Tất cả chương trình mở: hàng tô xpSelect, menu con (151, 62, 89×131) với chương trình đã cài + `Thêm / gỡ`.
  - Nút start lún (xanh lá đậm) khi menu mở. Mục giống `StartMenuSheet` của app; `Bảng điều khiển` → `Cài đặt` cho vừa cột.
  - Máy hiện chưa vẽ Start menu (chỉ app có).
- Đổi luật: Start menu không còn "chỉ ở app" — app chạm start thì thiết bị cũng hiện menu (như menu chuột phải); thiết bị chỉ
  vẽ, app chọn mục rồi gửi lệnh.
- Cần firmware: lệnh menu kind `start` (và trạng thái Tất cả chương trình mở) trong `/api/menu` + `/api/state` `menu`; màu
  mới trong dải / cột / icon 16 (lấy từ source).

**Việc cần làm trong code:**
- Thiết bị: vẽ Start menu khi app gửi kind `start`, menu con khi app mở Tất cả chương trình; nút start lún khi menu mở; đóng
  như menu chuột phải (vẽ lại màn dưới); danh sách chương trình theo skill bật.
- App: chạm start → gửi lệnh menu `start` song song với `StartMenuSheet`; mở / đóng Tất cả chương trình → gửi trạng thái;
  đóng sheet → `kind:none`.

## P-2026-11-26.19 — Biểu tượng desktop vẽ lại theo kiểu Windows XP

- **Kênh Home — desktop** (`source/XP-Desk-Icons.dc.html`, `screen_specs.md` §17 mục XP-Real; ảnh `XPDeskIcons.png`):
  - Codex = **Command Prompt** của XP: khung xám nổi 3D, thanh tiêu đề gradient xanh đậm → xanh nhạt, thân đen, `C:\_`.
  - Ảnh = **My Pictures**: thư mục vàng chuyển sắc, nắp trước nghiêng, tấm ảnh trời xanh + mặt trời bên trong.
  - Thùng rác = **Recycle Bin** (trống): thùng lưới xám xanh, sáng trái → tối phải, khe dọc, hai vành, miệng bầu dục tối.
  - Cả ba: bitmap màu 32×23 pixel thật tại (24, ô), không phóng ×2; đổ sáng trên-trái, viền là sắc tối của vật; bóng chấm
    #22303F 1 px phải-dưới thay bóng mờ XP. Clawd, nhãn, vị trí không đổi (P-.18).
  - Máy đang vẽ icon nét trắng 16×10 phóng ×2.
- Cần firmware: màu mới chỉ trong bitmap biểu tượng (Codex 14, Ảnh 20, Thùng rác 18 — lấy từ `fill` trong source), lưu
  flash; mặt nạ trong suốt để giữ hình nền.

**Việc cần làm trong code:**
- Kênh `Home`: sinh bitmap 3 biểu tượng từ source (path SVG → RGB565 + mặt nạ), vẽ tại (24, 56) / (24, 104) / (24, 152);
  trạng thái chọn = thay màu bitmap bằng xpSelectIcon theo dither (x+y) chẵn. Vẽ lại phần hình nền dưới icon như nhãn.

## P-2026-11-26.18 — Claude và Codex trên desktop không hiện %

- **Kênh Home — desktop** (`source/XP-Desk-OneCol.dc.html`, `screen_specs.md` §17 mục XP-Real; ảnh `XPDeskOneCol.png`):
  - Nhãn biểu tượng chỉ là tên chương trình, như XP thật (biểu tượng desktop XP không mang số liệu): `Claude` (JBMono-11,
    42 px) và `Codex` (35 px), white TC tại (40, ô+24), bóng đen (+1, +1). Vị trí, biểu tượng, trạng thái chọn không đổi.
  - Máy đang vẽ `Claude <x>%` / `Codex <x>%` và vẽ lại nhãn khi % đổi. % vẫn hiện trong cửa sổ Claude / Codex.

**Việc cần làm trong code:**
- Kênh `Home`: nhãn biểu tượng Claude / Codex = `Claude` / `Codex`, không kèm %; `tick()` không còn vẽ lại nhãn khi số liệu
  đổi (chỉ khi chọn / bỏ chọn biểu tượng hoặc bong bóng ẩn).

## P-2026-11-26.17 — Đồng hồ, Thời tiết, Dự báo, Đêm và desktop theo Windows XP thật

- **Kênh Clock** (`source/XP-Clock-Props.dc.html`; `screen_specs.md` §17 mục XP-Real; ảnh `XPClockProps.png`): thành hộp
  thoại Ngày và Giờ của XP — tiêu đề `Ngày và Giờ` (77 px); tab `Ngày và giờ` / `Múi giờ`; groupbox Ngày (10, 54, 122×128):
  ô tháng `11/2026`, lịch tháng ô 16×13 từ (13, 98), tuần từ thứ Hai, ngày tháng khác xpDim, hôm nay xpSelect chữ white;
  groupbox Giờ (136, 54, 94×128): đồng hồ kim tâm (183, 106), ô giờ `14:32:15` 12B (56 px) có nút tăng giảm; dòng
  `Múi giờ: GMT+7 · Hà Nội` (161 px). Bỏ số VT323 to, câu chào, thanh trạng thái.
- **Kênh Weather** (`source/XP-Weather-Props.dc.html`; ảnh `XPWeatherProps.png`): trang thuộc tính kiểu tab Chung — tab
  `Hiện tại` / `Dự báo`; icon 32×32 (14, 50), `Ít mây` 16B, nơi 11 xpLabel, `29°` VT323-44 TR (226, 45); 6 dòng
  `nhãn:` / giá trị (giá trị x 112), hai vạch khắc. Bỏ groupbox Mai / Kia và thanh trạng thái.
- **Kênh Forecast** (`source/XP-Forecast-Details.dc.html`; ảnh `XPForecastDetails.png`): thành tab `Dự báo` của cửa sổ
  Thời tiết (tiêu đề `Thời tiết`); danh sách dạng Chi tiết (10, 48, 220×157), hàng tiêu đề `Ngày | Trời | Thấp | Cao`,
  dòng 24 px JBMono-13 + icon 16×16, dòng hôm nay xpSelect. Bỏ thanh nhiệt độ.
- **Kênh Night** (`source/XP-Night-Saver.dc.html`, `XP-Night-Saver-Play.dc.html`; ảnh `XPNightSaver.png`): trình bảo vệ
  màn hình — giữ nền đen, chữ xpLabel; khối `23:47` VT323-86 (170 px) + ngày nhảy chỗ mỗi phút trong x 6–64, y 6–134.
- **Desktop** (`source/XP-Desk-OneCol.dc.html`; ảnh `XPDeskOneCol.png`): chỉ chương trình đã cài, một cột x 40 (Claude %,
  Codex %, Ảnh, Thùng rác); bỏ biểu tượng Thời tiết, Đồng hồ (XP thật không có).
- Đổi luật: biểu tượng desktop không còn theo skill `weather` / `clock` (thay phần đó của P-2026-11-26.14); Thời tiết
  mở từ biểu tượng khay, Đồng hồ mở từ giờ ở khay. Forecast thành tab của cửa sổ Thời tiết: một nút thanh tác vụ, một
  cửa sổ (`windows` coi Weather + Forecast là một chương trình). Skill Đồng hồ tắt → khay vẫn hiện giờ.
- Cần firmware: tên nơi của thời tiết (dòng `Hà Nội`) nếu chưa có; dữ liệu lịch tháng (thứ của ngày 1, số ngày) tính từ
  giờ máy; múi giờ dạng `GMT+7` + tên nơi.

**Việc cần làm trong code:**
- Thành phần tab Luna dùng chung (tab chọn / không chọn, trang tab white, groupbox nền white).
- Kênh `Clock`: vẽ lại theo bảng §17 XP-Real; mỗi giây chỉ vẽ lại mặt đồng hồ (147..219, 70..142) và chữ ô giờ; qua
  nửa đêm vẽ lại lịch.
- Kênh `Weather`: trang Hiện tại theo bảng; icon 32×32 theo mã thời tiết (bitmap nắng / ít mây / mưa trong đặc tả).
- Kênh `Forecast`: tab Dự báo trong cửa sổ Thời tiết; danh sách Chi tiết; icon 16×16 từng dòng.
- Kênh `Night`: khối giờ + ngày nhảy chỗ ngẫu nhiên mỗi phút (xóa khung cũ bằng đen).
- Desktop: bỏ biểu tượng Thời tiết và Đồng hồ; cột x 40 dồn lên. Taskbar: Weather và Forecast chung một nút.

## P-2026-11-26.16 — Mở cửa sổ như XP: nút lún, thanh tiêu đề bay, khung trước, con trỏ chờ, hộp tải về

- **Mọi kênh có cửa sổ** (`source/XP-Open-1|2|3.dc.html`, `XP-Open-Play.dc.html`; `screen_specs.md` §17 mục XP-Open;
  ảnh `XPOpen1.png`, `XPOpen2.png`, `XPOpen3.png`):
  - Nút cửa sổ trên thanh tác vụ lún trước; chỉ vẽ lại nút đổi, không vẽ lại cả thanh tác vụ (máy đang vẽ lại cả dải sau cửa sổ).
  - Khôi phục cửa sổ đang thu nhỏ: thanh tiêu đề bay từ nút (71 + 30k, 217, 28×20) lên (0, 0, 240×22), 4 bước × 40 ms,
    dải xpTitle / xpTitleHi / xpTitleLight / xpTitleEdge, vệt giữ lại tới khi cửa sổ phủ. Thu nhỏ: ngược lại. Mở mới /
    chuyển cửa sổ phía sau / thẻ agent: không bay (như XP thật — thành phần "Animate windows").
  - Khung trước: tiêu đề + khung + thân xpBody trống 200 ms, rồi nội dung.
  - Con trỏ "Working in Background" (mũi tên 12×19 mũi (132, 160) + đồng hồ cát 9×12 tại (142, 169), 4 khung × 200 ms) từ
    lúc khung hiện tới khi có nội dung.
- **Đang tải Claude / Codex / Thời tiết / AI** (`source/XP-Load-Claude.dc.html`, `XP-Load-Static.dc.html`; ảnh `XPLoad.png`):
  hộp tải về kiểu XP — quả địa cầu 24×24 (30, 36) → tờ giấy bay 6 vị trí → thư mục 24×20 (186, 38); `Đang tải...` 12B TC
  (120, 92) 77 px và thanh chạy (50, 116) giữ nguyên; thêm `từ claude.ai` JBMono-11 xpMuted TC (120, 140) 84 px
  (`từ chatgpt.com` 98, `từ open-meteo.com` 119); con trỏ chờ.
- Đồng hồ khay: giữ không nhấp nháy dấu `:` (XP thật cũng không).
- Đổi luật: "No animated transitions — every switch is an instant cut" → cho phép đúng một hiệu ứng: thanh tiêu đề bay
  4 bước × 40 ms khi khôi phục / thu nhỏ cửa sổ (~160 ms chặn vòng lặp), và khung trống 200 ms trước nội dung. Các chuyển
  khác vẫn cắt ngay.

**Việc cần làm trong code:**
- Thanh tác vụ: khi đổi cửa sổ trên cùng chỉ vẽ lại nút cũ và nút mới, không vẽ lại cả dải.
- Mở cửa sổ (mọi kênh trừ Night / Attention / màn hệ thống): nút lún → (nếu khôi phục từ thu nhỏ: 4 dải tiêu đề bay theo
  tọa độ trên) → khung + thân trống + con trỏ chờ, đợi 1 nhịp 200 ms → nội dung. Thu nhỏ: 4 dải ngược rồi vẽ desktop.
- Con trỏ chờ: bitmap mũi tên + 4 khung đồng hồ cát (§17 XP-Open), đổi khung mỗi tick, chỉ vẽ lại ô đồng hồ cát; mất khi nội
  dung vẽ.
- Đang tải Claude / Codex / Thời tiết / AI: thêm quả địa cầu, thư mục, tờ giấy bay (xóa ô cũ bằng xpBody) và dòng nguồn
  `từ <host>`; giữ nhãn và thanh chạy.

## P-2026-11-26.15 — Thời tiết thành biểu tượng khay, bong bóng hiện tạm như XP

- **Desktop + thanh tác vụ** (`source/XP-Desk-Tray.dc.html`, `XP-Desk-Balloon.dc.html`; `screen_specs.md` §17 mục XP-Desk-Tray;
  ảnh `XPDeskTray.png`, `XPDeskBalloon.png`):
  - Bỏ bong bóng thời tiết luôn mở trên desktop (XP thật không giữ bong bóng mãi).
  - Khay hệ thống rộng thêm 20 px (x 176–239) với biểu tượng thời tiết 16×14 xpIconWarn tại (180, 220), khi skill Thời tiết bật.
  - Bong bóng XP thật (góc bo, nút ×, đuôi chỉ vào biểu tượng khay) hiện ~10 s khi vào desktop và khi thời tiết đổi, rồi tự ẩn;
    app chạm biểu tượng khay → hiện lại, × → ẩn.
  - Thanh tác vụ còn tối đa 3 nút cửa sổ khi khay có biểu tượng; cột 1 của desktop xếp được 4 biểu tượng.
- Phiếu: `docs/phieu_panel/2026-11-26-desktop-cua-so-xp.md` (người dùng hỏi thêm trong phiên thiết kế)
- Đổi luật: thời tiết trên desktop không còn hiện thường trực — chỉ trong bong bóng tạm và cửa sổ Thời tiết.
- Cần firmware: hẹn giờ ẩn bong bóng (10 s), nhận lệnh "hiện / ẩn bong bóng" từ app (chạm biểu tượng khay, ×).

**Việc cần làm trong code:**
- Thanh tác vụ: khay x 176 khi skill Thời tiết bật, vẽ biểu tượng thời tiết; giới hạn 3 nút cửa sổ.
- Kênh `Home`: bỏ bong bóng thường trực; vẽ bong bóng mới khi vào desktop / thời tiết đổi / app yêu cầu, ẩn sau 10 s bằng cách vẽ lại
  hình nền (giải mã một phần) + biểu tượng dưới vùng hộp và đuôi.
- Bản xem trước màn trên máy tính vẽ theo.

## P-2026-11-26.14 — Desktop theo skill, thanh tác vụ theo cửa sổ đang mở, menu chuột phải

- **Desktop (kênh Home kiểu XP)** (`source/XP-Desk-Agent.dc.html`, `XP-Desk-All.dc.html`, `XP-Desk-Selected.dc.html`, hình nền chung
  `XP-Wall.dc.html`; `screen_specs.md` §17 mục XP-Desk; ảnh `XPDeskAgent.png`, `XPDeskAll.png`, `XPDeskSelected.png`):
  - Một biểu tượng cho mỗi chương trình của skill bật (Agent → Claude, Codex; Ảnh; Thời tiết; Đồng hồ), xếp như XP Auto Arrange: cột tâm
    x 40 rồi x 120, ô 48 từ y 8; Thùng rác giữ ô y 152 cột 0; cột 1 dừng trên bong bóng thời tiết.
  - Biểu tượng đang chọn như XP: icon pha xanh chọn, nhãn nền xpSelect + viền chấm.
- **Thanh tác vụ** (mọi màn có thanh tác vụ; `XP-Win-Open.dc.html`, ảnh `XPWinOpen.png`): nút = cửa sổ đang mở (tối đa 4), cửa sổ trên
  cùng lõm, thu nhỏ thì thường; không mở gì → chỉ start + khay. Bỏ vạch tiến độ slide.
- **Thanh tiêu đề**: nút □ luôn mờ (nét xpCaptionOff) — cửa sổ đầy màn, không đổi cỡ (thành phần XP: nút phóng to bị tắt).
- **Menu chuột phải** (`XP-Menu-Desktop.dc.html`, `XP-Menu-Window.dc.html`; ảnh `XPMenuDesktop.png`, `XPMenuWindow.png`): menu ngữ cảnh desktop
  và menu cửa sổ (system menu) của XP, chữ tiếng Việt; mục không dùng được mờ.
- Phiếu: `docs/phieu_panel/2026-11-26-desktop-cua-so-xp.md`
- Đổi luật: thiết bị không tự xoay kênh; nút thanh tác vụ là cửa sổ đang mở (không còn một nút cố định cho mỗi skill); bấm `×` bỏ nút đó;
  biểu tượng desktop theo skill bật.
- Cần firmware: màu xpSelectIcon `#98B4E2`, xpSelectClawd `#85719E` (xpMenu = white, xpMenuBorder = xpDim, xpCaptionOff = xpWelcomeLine đã
  có); danh sách cửa sổ đang mở + cửa sổ trên cùng + cửa sổ thu nhỏ (app gửi xuống, báo lại trong `/api/state`); lệnh mở / đóng menu
  chuột phải tại toạ độ, chọn mục; tắt tự xoay.

**Việc cần làm trong code:**
- Kênh `Home`: vẽ biểu tượng theo skill bật theo lưới 2 cột (§17 XP-Desk); trạng thái chọn một biểu tượng.
- Thanh tác vụ: nút theo danh sách cửa sổ đang mở, lõm = trên cùng; bỏ vạch tiến độ; badge / nút cam trên nút Claude khi nó đang mở.
- Mọi cửa sổ XP: nút giữa thanh tiêu đề vẽ □ mờ.
- Menu chuột phải: vẽ đè lên màn tại toạ độ (desktop / cửa sổ), đóng khi chọn mục / chạm ngoài / thẻ agent chen ngang.
- Ghi chú cho app: tâm nút □ trên máy là x 210 (app đang tính 207).

## P-2026-11-26.13 — Clawd làm việc theo GIF (lấy laptop, gõ, ngủ)

- **Kênh Claude kiểu XP** (`source/XP-Claude-Laptop.dc.html`, `screen_specs.md` §17 mục XP-Claude-Laptop, token `themeXP.clawdWork`;
  ảnh `XPClaudeLaptop.png`, `XPClaudeLaptopFrames.png`):
  - Project đầu bảng Đang chạy: thay dáng bước chân bằng Clawd chép theo GIF Clawd — đoạn mở đầu một lần (đứng → lắc → lôi laptop
    ra → đặt xuống → nhún → ngồi; 12 khung, 90–300 ms) rồi lặp 3 khung gõ, 200 ms / khung.
  - Laptop là nét xám `#808080` nhìn nghiêng; Clawd quay ¾ sang trái, mắt đen 1 hàng (không nháy).
  - Xong / bảng trống: chuyển thẳng sang ngủ, không cất laptop.
- **Clawd ngủ** (`source/XP-Claude-NoProject.dc.html`, `source/XP-Claude-Done.dc.html`; ảnh `XPClaudeNoProject.png`, `XPClaudeDone.png`):
  Clawd nâng lên y 44, Zz bay trong y 24–38; `4NG` đứng yên TR (229, 84) — sửa lỗi `4NG` bị đẩy sang trái (150, 84).
- Đổi luật: đoạn mở đầu vẽ lại theo nhịp riêng (90–300 ms / khung, nhanh hơn tick 5 Hz) — chỉ vùng 98×80 px.
- Cần firmware: màu xpLaptop `#808080` (token); lưới các khung trong token `themeXP.clawdWork.frames`.

**Việc cần làm trong code:**
- Kênh `Claude`: máy trạng thái Clawd — Đang chạy: phát mở đầu một lần rồi lặp khung gõ; rời Đang chạy → Clawd ngủ ngay.
  Mỗi khung tô vùng 98×80 tại (132, 20) bằng xpBody, vẽ lưới ô 4 px tại (136, 30), vẽ lại `4NG`.
- Clawd ngủ: (156, 44), Zz theo công thức §17; `4NG` luôn ở (229, 84).
- Bản xem trước màn trên máy tính vẽ theo.

## P-2026-11-26.12 — Màn đầu kiểu desktop XP (thay Trang chủ)

- **Màn desktop** — mới (`source/XP-Desktop.dc.html`, `screen_specs.md` §17 mục XP-Desktop, token `themeXP.desktop`; ảnh `XPDesktop.png`):
  - Nền = ảnh JPEG người dùng gửi lên (baseline, đúng 240×214, ≤ 40 KB) vẽ ở (0, 0) một lần khi vào màn. Chưa có / hỏng → nền
    dự phòng vẽ pixel phỏng bố cục hình nền XP (trời xanh đậm → nhạt, mây ti, mây bồng, núi xa, gò cỏ).
  - Biểu tượng desktop cột trái (tâm x 40, bước 48): Claude 38%, Codex 71%, Ảnh, Thùng rác — nhãn trắng có bóng đen.
  - Bong bóng vàng ở khay (136×50 tại (100, 150), đuôi chỉ khay giờ): thời tiết `29° · Ít mây`, `cảm giác 33°`.
  - Thanh tác vụ như mọi màn, không nút nào lõm.
- Đổi luật: kênh Trang chủ (Home) kiểu cửa sổ thay bằng màn desktop; IP và "Còn 9G hôm nay" không còn trên màn đầu.
- Cần firmware: lưu ảnh nền JPEG trên LittleFS + API tải lên / xoá ảnh nền; 24 màu nền dự phòng (token `themeXP.color`, tên `xpDesk_*`).
- Cần app: chọn ảnh nền, cắt / thu nhỏ 240×214, gửi lên máy (phiên `/ui-design`).

**Việc cần làm trong code:**
- Kênh `Home` → màn desktop: vẽ ảnh nền (hoặc nền dự phòng), biểu tượng + nhãn có bóng, bong bóng thời tiết, thanh tác vụ không nút lõm.
  `tick()`: cập nhật % trong nhãn Claude / Codex và chữ bong bóng — chỉ vẽ lại vùng nhãn / bong bóng (vẽ lại phần nền dưới nó từ ảnh hoặc màu dự phòng).
- Ảnh nền: lưu, tải lên, xoá; kiểm tra baseline + đúng 240×214 khi tải.
- Bản xem trước màn trên máy tính vẽ theo.

## P-2026-11-26.11 — Màu theo XP, mắt Clawd đen

- **Mọi màn XP** (`source/XP-*.dc.html`, `screen_specs.md` §17, token `themeXP.color` / `themeXP.rules`; ảnh 44 màn `XP*.png`):
  - Số to — `38%` Claude, `41%` Codex, `38%` / `71%` AI hôm nay — màu đen như chữ hộp thoại XP; màu báo mức chỉ ở thanh tiến độ khối.
  - Chữ / số liệu mờ (dữ liệu cũ, đang tải, chưa có thời tiết): `#ACA899` (trước `#A0A0A0`) — màu chữ mờ của XP.
  - Link `glimmer.local`: `#0066CC` (trước `#0033CC`).
  - Mắt Clawd luôn đen (`#000000`) trên mọi nền — thân be, thanh tiêu đề, nút thanh tác vụ, thẻ agent, ô người dùng; kể cả vạch mắt ngủ,
    mắt to, mắt buồn và mắt `^ ^` + miệng khi vui.
- Cần firmware: đổi giá trị xpDim, xpLink (RGB565 trong token).

**Việc cần làm trong code:**
- Clawd: trước khi vẽ thân, tô `#000000` các ô mắt (và lỗ nửa ô khi vui) thay vì để lộ nền — áp ở mọi chỗ vẽ Clawd trong kiểu XP.
- Kênh Claude / Codex / AI: số to vẽ màu đen; thanh tiến độ giữ màu báo mức.
- Dữ liệu cũ / đang tải: dùng xpDim mới; link dùng xpLink mới. Bản xem trước màn trên máy tính vẽ theo.

## P-2026-11-26.10 — Màn khởi động: góc dưới phải là chữ Clawdsoft

- **Màn khởi động** (`source/XP-Splash.dc.html`, `screen_specs.md` §17, token `themeXP.boot.corner`; ảnh `XPSplash.png`):
  - Góc dưới phải: bỏ Clawd trắng (212, 224); thay bằng chữ `Clawdsoft` trắng nghiêng nhỏ (bitmap từ JBMono-11, nghiêng 1 px / 3
    hàng), căn mép phải x 231, đỉnh y 226 — đúng chỗ tên hãng trên màn khởi động XP.

**Việc cần làm trong code:**
- Màn khởi động: vẽ bitmap `Clawdsoft` (token) ở góc dưới phải thay Clawd. Bản xem trước màn trên máy tính vẽ theo.

## P-2026-11-26.9 — Nút start kiểu XP, màn hệ thống theo XP thật, tên Clawdsoft Window xp

- **Thanh tác vụ** (mọi màn có cửa sổ; `screen_specs.md` §17, token `themeXP.taskbar`):
  - Nút start x 0–67, mép phải bo tròn: cờ 4 ô 14×12 tại (7, 221) + chữ `start` nghiêng trắng có bóng (bitmap trong token).
  - 4 nút skill 28×20 tại x 71 + 30k; Clawd (x+5, 222), icon căn tâm (x+14, 227); huy hiệu (x+18, 215); tiến độ dài 26.
- **Màn hệ thống** (`source/XP-Splash|Connecting|SetupMode|OtaProgress.dc.html`; token `themeXP.boot`, `themeXP.welcome`), vẽ theo ảnh chụp XP:
  - Khởi động: nền đen, cờ ×3, logo `Clawdsoft` / `Window` / `xp` / `Professional` căn giữa, ô 3 khối xanh chạy; bỏ dòng phiên bản.
  - Welcome (đang kết nối Wi-Fi): chỉ chữ `welcome` nghiêng — bỏ tên mạng, lần thử.
  - Đăng nhập (cài đặt Wi-Fi): trái cờ + `Window xp` + "Để bắt đầu, kết nối Wi-Fi"; phải ô `glimmer-setup` + `192.168.4.1`; nút nguồn đỏ.
  - Cập nhật: `đang cập nhật...` nghiêng + "Đừng tắt hay rút điện máy." — bỏ thanh và %.
- Ảnh: 44 màn `XP*.png` vẽ lại.
- Đổi luật: màn kết nối Wi-Fi và cập nhật không còn hiện tên mạng / lần thử / phần trăm (xem trên trang web).
- Cần firmware: 4 màu cờ + màu màn welcome / đăng nhập (token `themeXP.color`); bitmap chữ nghiêng `start`, `welcome`, `Window`,
  `đang cập nhật...` (sinh từ JBMono, nghiêng 1 px / 3 hàng).

**Việc cần làm trong code:**
- Thanh tác vụ: nút start 68 px (cờ + `start` nghiêng), nút skill 28 px tại x 71 + 30k.
- Màn khởi động / kết nối Wi-Fi / chế độ cài đặt / cập nhật: vẽ theo §17 và token `themeXP.boot` / `themeXP.welcome`; thanh 3 khối chạy 0,2 s / bước.
- Bản xem trước màn trên máy tính vẽ theo.

## P-2026-11-26.8 — Giao diện kiểu XP (bản A, thân be)

- **Toàn máy** (`source/XP-*.dc.html`, `screen_specs.md` §17, token `themeXP`; ảnh `XP*.png`, 44 màn):
  - Mỗi kênh là một cửa sổ kiểu XP: thanh tiêu đề xanh 5 dải (y 0–21) có icon + tên kênh + 3 nút, khung xanh 2 px, thân be
    xpBody (x 2–237, y 22–213), thanh trạng thái tuỳ kênh (y 196–213).
  - Thanh tác vụ y 214–239 thay dock dọc: nút bắt đầu xanh lá (Clawd + `glimmer`), 4 nút skill Claude / Ảnh / Thời tiết /
    Đồng hồ (nút đang hiện lõm), huy hiệu agent chờ trên nút Claude, khay giờ. Tiến độ slide = vạch 2 px ở đáy nút đang hiện.
  - Thành phần: thanh tiến độ khối xanh lá (9 khối), groupbox, ô trắng / danh sách, hộp thoại lỗi / cảnh báo / thông tin,
    thanh chạy "đang tải", dải thông báo vàng, tiêu đề `· cũ 14P` cho dữ liệu cũ.
  - Kênh: Claude, Codex, AI, Tác tử, Trang chủ, Xu hướng, Thời tiết, Dự báo, Đồng hồ, Thông tin, Cài đặt, Ảnh + mọi trạng
    thái phụ; 4 thẻ agent (nút Claude sáng cam khi cần bạn); Clawd ngủ dời xuống y 52 (Zz dời theo).
  - Màn hệ thống: khởi động (nền đen, thanh 3 khối xanh chạy), Wi-Fi / cài đặt Wi-Fi (màn chào xanh), cập nhật (thanh
    khối xanh lá), chưa có kênh (hộp thoại). Đêm giữ nền đen, chữ xám tối.
  - Chỉ lấy dáng XP: không logo, tên, ảnh nền hay font của Microsoft.
- Đổi luật: bỏ dock dọc (§15) và vạch chỉ báo y 230; vùng nội dung thành x 2–237, y 22–213 (thân cửa sổ), thanh tác vụ
  y 214–239 vẽ bởi khung chung (không phải kênh). Thẻ agent cần bạn: nút Claude sáng cam thay vạch vàng / xanh liền.
  Nền thân là xpBody (be), không còn `#000000` — trừ màn Đêm và màn hệ thống.
- Cần firmware: 60 màu mới (token `themeXP.color`, có RGB565). Không font mới.

**Việc cần làm trong code:**
- Khung chung: vẽ thanh tiêu đề (tên + icon kênh), khung, thân be, thanh tác vụ (nút skill bật, nút đang hiện lõm, huy
  hiệu agent chờ, giờ ở khay, tiến độ slide ở đáy nút) — vẽ một lần khi đổi kênh; giờ ở khay cập nhật mỗi phút.
- Mọi kênh: bố cục theo §17 (tọa độ trong bảng từng màn); mọi dải xoá của `tick()` tô xpBody, không tô BG.
- Thành phần mới: thanh tiến độ XP, groupbox, ô trắng, hộp thoại 3 loại, thanh chạy đang tải, dải thông báo.
- Thẻ agent: cửa sổ theo loại thẻ; nút Claude sáng cam khi thẻ cần bạn.
- Màn hệ thống: khởi động, Wi-Fi, cài đặt Wi-Fi, cập nhật, chưa có kênh theo §17. Đêm: chữ #4D4D4D trên đen.
- Bản xem trước màn trên máy tính vẽ theo kiểu XP.

## P-2026-11-25.7 — Skill Ảnh: hiện ảnh của người dùng

- **Kênh Ảnh** — mới (`source/Photo.dc.html`, `source/Photo-Empty.dc.html`, `screen_specs.md` §16; ảnh `Photo.png`,
  `PhotoEmpty.png`):
  - Skill thứ 2 sau agent; màu nhấn MINT. Status bar `Ảnh` (21 px), meta `2/5` = ảnh thứ mấy / tổng (21 px).
  - Ảnh 188×188 tại (40, 28) trong bố cục có dock, vẽ thẳng không viền. Mỗi slide một ảnh, lượt sau ảnh kế tiếp.
  - Chưa có ảnh: icon khung ảnh ×3 LINE (110, 56); `Chưa có ảnh` 16B MUTED TC (134, 104) 110 px; `Gửi ảnh từ app
    glimmer` 11 INK_DIM (134, 132) 154 px; `hoặc glimmer.local` 11 MUTED (134, 148) 126 px; vạch y 230 MUTED liền.
- **Dock** (`source/Dock.dc.html`, §15, token `component.dock`): tab 2 = **Ảnh** (icon khung ảnh 16×11 INK_DIM, không
  huy hiệu) thay Tin nhắn. Thứ tự tab: Claude / Ảnh / Thời tiết / Đồng hồ. Ảnh 11 màn có dock vẽ lại phần tab 2.
- Đổi luật: thêm skill `photo` vào `Skill::kAll` sau `agent` (`agent`, `photo`, `weather`, `clock`); kênh `Photo` gắn
  skill `photo`, tab dock Ảnh.
- Cần firmware: lưu ảnh JPEG trên LittleFS (thư mục ảnh, 15–30 KB mỗi ảnh; FS 1 MB → khoảng 5–8 ảnh), giải mã JPEG
  baseline từng khối thẳng ra màn (không framebuffer); API tải ảnh lên / liệt kê / xoá; số ảnh trong `/api/state`.
- Cần app: màn chọn ảnh, cắt vuông, thu nhỏ 188×188, gửi lên máy (phiên `/ui-design`).

**Việc cần làm trong code:**
- Kênh `Photo` (mới, skill `photo`): `draw()` vẽ status bar `Ảnh` + meta `<i>/<n>`, ảnh thứ i tại (40, 28); `tick()`
  không vẽ. Hết slide → lượt sau ảnh kế tiếp. Ảnh hỏng → bỏ qua. Không ảnh → màn chưa có ảnh theo §16.
- Dock: tab 2 Ảnh khi skill `photo` bật; vẽ icon khung ảnh. Tab Ảnh sáng (PANEL2 + vạch MINT) khi kênh `Photo` đang hiện.
- Cài đặt skill: `photo` trong `skills_on` / `skillsOn`; tải ảnh lên / xoá qua web và API.
- Bản xem trước màn trên máy tính: thêm màn Ảnh, Ảnh · chưa có ảnh; dock tab 2 Ảnh.

## P-2026-11-25.6 — Zz động khi Clawd ngủ

- **Kênh Claude** (`source/Claude-NoProject.dc.html`, `source/Claude-Done.dc.html`, `screen_specs.md` §6 mục "Zz động";
  ảnh `ClaudeNoProject.png`, `ClaudeDone.png`, `ClaudeZzFrames.png`):
  - Chữ "Zz" đứng yên (z (202, 46) + Z (214, 30)) thay bằng **một chữ z bay lên**: 12 khung × 0,4 s, nghỉ 1,2 s, chu
    kỳ 6,0 s. Bay ~2 px/khung từ (198, 52) lên (209, 26), lắc ngang 0…2 px, lớn dần `z3` 3×3 → `z4` 4×4 → `Z5` 5×5
    (ô 2 px). Khung 0, 10, 11 màu LINE (hiện ra / tan đi), còn lại MUTED.
  - Mỗi khung chỉ vẽ lại vùng 196, 24, 30×34 (tô BG rồi vẽ chữ). Clawd đứng yên, không chớp.
  - Tọa độ từng khung: token `component.clawd.sleepMark.frames`.

**Việc cần làm trong code:**
- Kênh `Claude`, khi Clawd ngủ (bảng trống hoặc mọi project Xong): bỏ "Zz" tĩnh, vẽ Zz động theo bảng khung — đổi khung
  trong `tick()` mỗi 0,4 s, xoá đúng vùng 196, 24, 30×34; `draw()` bắt đầu khung 0. Bản xem trước màn trên máy tính vẽ
  khung 6.

## P-2026-11-25.5 — Xong hết thì Clawd ngủ; Clawd vui mới cho thẻ xong

- **Kênh Claude** (`source/Claude-Done.dc.html`, `screen_specs.md` §6; ảnh `ClaudeDone.png`):
  - Mới **Claude · đã xong hết**: mọi project trên bảng `Xong` (ô + chữ MINT, tuổi MUTED TR) → Clawd **ngủ** (mắt
    `sleep` + "Zz" MUTED tại (202, 46) / (214, 30)), y như bảng trống.
  - Máy đang vẽ mắt `happy` khi project gấp nhất là P_DONE → đổi sang ngủ. Các trạng thái khác giữ: chờ duyệt `wide`,
    lỗi `sad`, đang chạy `open` + bước đi.
- **Clawd** (`source/Clawd.dc.html`, token `component.clawd`): mắt `happy` vẽ lại — lấp kín lỗ mắt rồi khoét theo
  **nửa ô** (ô 4 px → lỗ 2 px; ô 5 px → lỗ 2 px, vị trí `x + hx·ô/2` làm tròn xuống): mỗi mắt `^` 3×2 nửa ô, miệng cười
  `‿` 4×2 nửa ô. Tọa độ nửa ô trong `happyHoles`. Dùng ở thẻ **Attention · xong** (§1; ảnh `AttentionDone.png`).
- Đổi luật: mặt Clawd trên màn Claude khi mọi project đã xong = ngủ (trước: vui).

**Việc cần làm trong code:**
- Kênh `Claude`: project đứng đầu bảng là P_DONE → Clawd mắt `sleep` + "Zz" (như bảng trống), không chớp.
- Clawd mắt `happy`: lấp lỗ mắt, khoét lỗ nửa ô theo `happyHoles` (mắt `^ ^` + miệng cười); dùng cho thẻ Attention ·
  xong (ô 5 px). Bản xem trước màn trên máy tính vẽ theo.

## P-2026-11-25.4 — Khớp máy, Việt hoá đơn vị, vẽ lại đúng luật khung

- **Mọi màn có vạch chỉ báo** (`screen_specs.md` mọi mục; ảnh mọi màn): vạch y 230 = tiến độ màu kênh + phần chưa chạy
  **PANEL** hết 240 px. Setup, Agents: vạch MUTED; Agents có mục chờ duyệt: **AMBER liền** 240 px (câu hỏi: SKY liền).
  Night không vạch. Áp cả các màn có dock (§15).
- **Đơn vị tiếng Việt** (token `text`): thời lượng `P` / `G` / `NG` — đếm ngược `4NG`, `2G 14P`, `18G 5P`, `14P`, quá hạn
  `ngay`, chưa đồng bộ `--`; meta `CŨ 14P`, `CŨ 18P`; tuổi hàng project `2P`, `5P`, `1G`; danh sách Agents chữ thường `2p`,
  `12p`; thẻ chờ `chờ bạn · 2P`, dưới 1 phút `chờ bạn · 45 giây` (84–119 px, vừa 216). 12 giờ `SA` / `CH` thay `AM` / `PM`
  (Clock, Night, gợi ý mưa `MƯA 60% 4CH`). Trend nhãn thứ `T5 T6 T7 CN T2 T3 T4`. Info `312P`, `1P trước`, `sau 4P`.
- **Kênh Home** (`source/Home*.dc.html`, §4; ảnh `Home`, `HomeKeyBad`, `HomeNoWeather`):
  - Status bar `Trang chủ`, meta thời tiết `29° Ít mây` (70 px) / `--°`. Giờ VT323-86 x 12–182, y 30–100; biểu tượng
    thời tiết ×2 SKY tại (194, 40) — hai vùng không chạm nhau.
  - Ngày (12, 104); `c.giác 33°` / `c.giác --` TR (228, 105); đồng hồ đo y 128 / 146; `HÔM NAY` + `CÒN 9G` y 170; dải 24
    giờ đáy y 198; chấm đang tải x 206 / 215 / 224.
  - Chân trang y 204: thông báo viết theo thẻ đồng hồ đo — `CL BỊ TỪ CHỐI` (91 px), `CL HẾT HẠN`, `CL BỊ CHẶN`,
    `CX CÒN 2NG`, gợi ý mưa; IP TR (228, 204), dài nhất `192.168.100.200` 105 px → khe ≥ 20 px.
  - Mới: **Home · chưa có thời tiết** (`--°`, `c.giác --`, không biểu tượng).
- **Kênh Agents** (§5; ảnh `Agents`, `AgentsMore`, `AgentsIdle`): status bar `Tác tử`, meta `3 MỤC`, gạch MUTED; dòng từ
  y 32 bước 60; `+ N mục khác` TC (120, 152). Mới: **Agents · không mục nào chờ** (vạch MUTED).
- **Kênh Clock** (§12; ảnh `Clock`, `Clock12h`): status bar `Đồng hồ`, meta `tuần 48` (49 px); ngày TC (120, 32); giờ
  căn giữa y 46; mới **Clock · 12 giờ**: giờ ` 2` (`%2d`) + `CH` 12B AMBER tại (209, 95).
- **Kênh Info** (§13): bước 19 từ y 30, dòng cuối y 201–214 (hết tràn đáy).
- **Kênh Forecast** (§11): đoạn nhiệt min→max **màu đặc** — SKY hôm nay, MUTED ngày khác; điểm cuối ≤ x 219.
- **Kênh Weather** (§10): mới **Weather · lỗi** — `Chưa có thời tiết` 16B MUTED MC (120, 100), chi tiết 11 MUTED MC
  (120, 124), chấm kẻ (30, 140), `đang tự thử lại` INK_DIM MC (120, 158).
- **Kênh AI** (§8): đang tải → cột đặt lại `--` (giờ đã đồng bộ mà quá hạn: `ngay`), không đếm ngược.
- Ảnh vẽ bằng font VLW thật; chuỗi phiên bản màn hệ thống `v0.23.0-glimmer`.
- Phiếu: `docs/phieu_panel/2026-11-25-sua-ban-ve-cho-khop-may.md`, `docs/phieu_panel/2026-11-25-ve-lai-dung-luat-khung.md`
- Đổi luật: Home, Agents, Clock có status bar như mọi kênh (bỏ ngoại lệ "toàn khung").

**Việc cần làm trong code:**
- Vạch chỉ báo: phần chưa chạy PANEL hết 240 px — đã đúng trên máy, giữ.
- Thời lượng / đếm ngược / 12 giờ / thứ / Info: đổi chữ theo token `text` (`P`, `G`, `NG`, `ngay`, `--`, `SA`, `CH`,
  `T2`…`CN`); danh sách Agents giữ chữ thường; thẻ chờ dưới 1 phút `<n> giây`.
- Kênh `Home`: bố cục mới theo §4 (status bar, giờ trái, biểu tượng thời tiết phải, chân trang viết tắt `CL` / `CX`);
  xoá vùng giờ và vùng thời tiết riêng (gỡ lỗi chồng phút). Trạng thái chưa có thời tiết.
- Kênh `Agents`, `Clock`: thêm status bar, dời nội dung theo §5 / §12; Clock 12 giờ vẽ `SA` / `CH` cạnh giờ.
- Kênh `Info`: bước 19 px từ y 30.
- Kênh `Forecast`: đoạn nhiệt màu đặc, kẹp điểm cuối trong rãnh.
- Kênh `Weather`: trạng thái lỗi 3 dòng, đổi chuỗi lỗi theo bảng `text.weatherError`.
- Kênh `AI`: đang tải hiện `--` / `ngay` ở cột đặt lại.
- Bản xem trước màn trên máy tính vẽ lại cho khớp.

## P-2026-11-25.3 — Dock dọc nổi bám lề trái (thanh tab kiểu iPad)

- **Thành phần Dock** (`source/Dock.dc.html`, `screen_specs.md` §15; token `component.dock`):
  - Khối 30×150 tại (2, 34), nền PANEL viền LINE, 4 tab dọc bước 36 px: Claude (Clawd), Tin nhắn (bong bóng), Thời tiết
    (mặt trời), Đồng hồ — icon bitmap 16 px nét 2 px, INK_DIM; Clawd màu CLAWD.
  - Tab đang hiện: ô PANEL2 24×24 + vạch 2×10 màu nhấn của kênh ở mép trái. Info: không tab nào sáng.
  - Huy hiệu số 9×9 (vạt góc 1 px, chữ số bitmap 3×5 màu BG; > 9 → `+`; 0 → ẩn): AMBER trên Claude = số agent chờ
    duyệt / câu hỏi; SKY trên Tin nhắn = số tin mới.
- **Bố cục có dock** — 11 kênh xếp lại, nội dung x 40–228 (ảnh `ClaudeDock`, `HomeDock`, `AgentsDock`, `CodexDock`,
  `AIDock`, `TrendDock`, `WeatherDock`, `ForecastDock`, `ClockDock`, `InfoDock`, `SetupDock`; `screen_specs.md` §15):
  - Home: thêm status bar `Trang chủ`, meta `29° Ít mây` (70 px); giờ VT323-86 x 40–210 y 30–100 tách khỏi thời tiết;
    `c.giác 33°` TR (228, 105); IP riêng ở (228, 204) — hết chồng phút / cột thời tiết.
  - Agents: status bar `Tác tử`, meta `3 MỤC`; 3 dòng từ y 32 bước 60, chữ từ x 54.
  - Clock: status bar `Đồng hồ`, meta `tuần 48`; ngày, giờ, lời chào, dải 24 giờ căn giữa x 134.
  - Info: bước 19 px từ y 30 — dòng cuối y 201–214, hết tràn đáy.
  - Weather: 2 ô ngày 92×64 (MAI, KIA); `31°/24°` hôm nay TR (228, 119) cạnh mô tả.
  - Trend: cột 23 px bước 27 từ x 40; chú thích `% hạn mức tuần mỗi ngày` (161 px).
  - Claude, Codex, AI, Forecast, Setup: bố cục cũ dịch sang x 40, co theo bề ngang 188 px; hàng project Claude bỏ phần
    chi tiết khi không vừa (`Cần duyệt` thay `Cần duyệt · Bash`).
  - Chỉ vẽ trạng thái bình thường mỗi kênh; trạng thái đang tải / cũ / lỗi theo cùng lề x 40–228.
- Liên quan phiếu `docs/phieu_panel/2026-11-25-ve-lai-dung-luat-khung.md` mục 1–3 (Home / Agents / Clock status bar, Home
  chồng chữ, Info tràn đáy) — **chỉ giải trong bố cục có dock**; phiếu chưa đánh dấu đã vẽ. Mục 4 (Forecast gradient) và
  phiếu `2026-11-25-sua-ban-ve-cho-khop-may.md` chưa làm.
- Đổi luật: (1) vùng nội dung mọi kênh có dock là x 40–228 (dock chiếm x 2–31, y 34–183); (2) huy hiệu trên dock thay
  vạch vàng / xanh liền y 230 khi agent chờ — vạch y 230 chỉ còn tiến độ slide; (3) tab = skill: Claude, Tin nhắn, Thời
  tiết, Đồng hồ cùng xoay vòng, khác luật hiện tại "một skill chiếm màn" — phía code chốt trước khi áp.
- Cần firmware: bitmap 3 icon dock + chữ số 3×5 (token `component.dock`); đếm số tin mới cho huy hiệu Tin nhắn (gói
  `chat` đang chờ duyệt — tới lúc đó huy hiệu Tin nhắn ẩn).

**Việc cần làm trong code:**
- Chờ chốt 3 dòng "Đổi luật" trên; nếu không chốt, bỏ qua mục này.
- Thành phần dock: vẽ một lần khi vào kênh; khi đổi kênh chỉ vẽ lại ô tab cũ và mới; huy hiệu vẽ lại khi số đổi.
- Mọi kênh có dock: lề trái nội dung x 40, phải x 228; Home / Agents / Clock thêm status bar theo đặc tả §15.
- Attention, Night, màn hệ thống: không vẽ dock (giữ toàn màn).
- Bản xem trước màn trên máy tính vẽ thêm các màn có dock.

## P-2026-11-25.2 — Clawd đang ngủ khi chưa có project

- **Kênh Claude** (`source/Claude-NoProject.dc.html`, `source/Clawd.dc.html`, `screen_specs.md` §6; ảnh `ClaudeNoProject.png`):
  - Bảng project trống: Clawd (72×40, ô 4, tại 156, 58) đổi từ mắt `shut` (lấp kín lỗ mắt, nhìn như khối trơn) sang mắt
    **`sleep`**: hàng mắt trên (hàng 2) lấp, hàng mắt dưới (hàng 3) khoét cột 4–5 và 12–13 → hai vạch ngang 2 ô.
  - Thêm chữ "Zz" bitmap màu MUTED: `z` 4×4 ô × 2 px = 8×8 tại (202, 46); `Z` 5×5 ô × 2 px = 10×10 tại (214, 30). Nằm
    trong vùng nội dung, không chạm `4d` (y 112) hay Clawd (y ≥ 58).
  - Máy hiện vẽ mắt `shut` khi bảng trống — từ xa trông như lỗi, không ra "đang ngủ".
  - Artboard Clawd dùng chung có thêm dáng chân `tuck` (nằm) từ lúc thử phương án — **chưa dùng**, phía code bỏ qua.
- Cần firmware: kiểu mắt `sleep` của Clawd; bitmap "Zz" (2 glyph nhỏ).

**Việc cần làm trong code:**
- Clawd: thêm kiểu mắt `sleep` (hàng mắt trên lấp, hàng mắt dưới thành vạch ngang 2 ô mỗi mắt). Giữ `shut` cho chớp mắt.
- Kênh `Claude`: khi bảng project trống, vẽ Clawd mắt `sleep` thay `shut` và vẽ "Zz" MUTED tại (202, 46) / (214, 30);
  có project trở lại thì xoá vùng "Zz" (khoảng 202–224 × 30–54). Không chớp mắt khi đang ngủ.
- Tuỳ chọn: "Zz" đổi hình mỗi 1 s (chỉ `z` ↔ `z` + `Z`), vẽ lại riêng vùng đó.
- Bản xem trước màn trên máy tính (màn "Claude · chưa có project") vẽ lại cho khớp.

## P-2026-11-25.1 — Bản đầu: vẽ lại màn hiện có

Vẽ lại đúng các màn firmware v0.23.0 đang chạy, làm nền chung cho các lần sửa sau. **Chưa đổi gì so với máy.**
40 màn (13 kênh + màn hệ thống), mỗi trạng thái chính một artboard; tọa độ, chữ, màu lấy từ firmware.

- **Kênh Attention** (`source/Attention-*.dc.html`, `screen_specs.md` §1; ảnh `AttentionApproval/Input/Done/Progress/Error.png`): thẻ cần duyệt, lượt bạn, xong, tiến độ, lỗi.
- **Kênh Night** (§2; `Night.png`), **Setup** (§3; `Setup.png`).
- **Kênh Home** (§4; `Home.png`, `HomeKeyBad.png`): bình thường, khóa Claude lỗi.
- **Kênh Agents** (§5; `Agents.png`, `AgentsMore.png`): 3 mục, 4 mục (`+ 2 mục khác`).
- **Kênh Claude** (§6; `Claude*.png`): bình thường, chưa có project, sắp hết, dữ liệu cũ, khóa hết hạn còn số, đang tải, khóa bị từ chối, mất mạng.
- **Kênh Codex** (§7; `Codex*.png`): bình thường, dữ liệu cũ, đang tải, token hết hạn.
- **Kênh AI** (§8), **Trend** (§9), **Weather** (§10), **Forecast** (§11), **Clock** (§12), **Info** (§13).
- **Màn hệ thống** (§14; `Splash`, `Connecting`, `SetupMode`, `OtaProgress`, `NoChannels`).
- Ảnh vẽ bằng font VLW thật và tọa độ firmware (không chụp từ canvas — canvas dùng Google Fonts, lệch 1–2 px).
- Ghi nhận khi vẽ lại — máy hiện **trái luật khung**, chưa sửa trong bản này (để bản sau quyết định):
  - Home, Agents, Clock không có status bar và vẽ từ y 6–10 (ngoài vùng nội dung y 24–219).
  - Home: phút (VT323-86, x 110–177) chồng lên cột thời tiết phải (x ≥ 154); chân trang `CLAUDE BỊ TỪ CHỐI` chạm sát IP.
  - Info: dòng cuối `Lần tới` ở y 216–229, quá đáy vùng nội dung.
  - Trend: nhãn thứ là chữ Anh 2 ký tự (`TH FR SA SU MO TU WE`).
  - Clock 12 giờ hiện `AM`/`PM` (chữ Anh); `CLAUDE.md` ghi `SA`/`CH`.
  - Forecast: đoạn nhiệt min→max tô chuyển màu xanh → đỏ (luật: không gradient).

**Việc cần làm trong code:**
- Không có thay đổi giao diện. Đánh dấu `P-2026-11-25.1` là đã áp (thiết kế = máy hiện tại).
- Nếu thấy lệch giữa ảnh `screens/@2x/` và máy thật (nhất là chỗ chồng chữ ở Home), báo lại để phiên thiết kế sửa bản vẽ.
