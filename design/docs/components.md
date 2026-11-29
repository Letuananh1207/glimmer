# Widget dùng chung — app glimmer

> **2026-11-25.1 — Bản đầu:** ghi lại các widget app đang dùng. Màu theo tên token.

| Widget | Mô tả |
|---|---|
| `Clawd` | Linh vật 18 × 10 ô, màu `clawd`, vẽ sắc cạnh; rộng tùy chỗ (144 / 120 / 72), cao = rộng × 10/18. Biểu cảm: `open`, `wide`, `happy`, `sad`, `sleep`; `walking` đổi chân mỗi 450 ms; chớp mắt mỗi ~4 s khi mắt mở. |
| Nút chính (FilledButton) | Cao ≥ 40, bo 20, nền `clawd`, chữ `bg` 14/500, icon 18 cách 8, đệm 16 trái 24 phải. Tắt: nền ink 12%, chữ ink 38%. Nhãn dài xuống dòng, nút cao lên. |
| Nút viền (OutlinedButton) | Như nút chính, nền trong, viền 1 `outline`, chữ `clawd`. |
| Nút tonal | Như nút chính, nền mint, chữ đen (mặc định Flutter, chưa chọn có chủ đích). |
| Nút chữ (TextButton) | Cao 40, đệm ngang 12, chữ `clawd` (12 trong tiêu đề thẻ, 14 ở chỗ khác). |
| Thẻ (Card) | Nền `panel`, bo 14, lề 16 ngang 6 dọc, không bóng. Thẻ nhấn mạnh: nền `panel2`. |
| Nhãn thẻ | `label` IN HOA (MỨC DÙNG CLAUDE, PROJECT…). |
| Dòng danh sách (ListTile) | Cao 56 (1 dòng) / 72 (2 dòng); icon đầu 24 ink cách 16; tiêu đề 16 ink; phụ 12 muted; đệm 16 trái 24 phải. Tắt: mờ 38%. |
| Công tắc (Switch) | 52 × 32. Bật: rãnh `clawd`, nút 24 màu `bg`. Tắt: rãnh `panel`, viền 2 `outline`, nút 16 `outline`. |
| Thanh trượt | Rãnh 4, phần đã chọn `clawd`, phần còn lại `clawd` 24%, nút 20. |
| Chọn (Dropdown) | Chữ 16 + mũi tên 24, gạch dưới 1 #BDBDBD. |
| Ô nhập | Viền 1 `outline`, bo 4, cao 56, chữ 16; nhãn nổi 12 `inkDim` khi có giá trị. Ô mật khẩu có nút mắt 48. |
| Thanh % mức dùng | Bo 3, nền `panel2`; cao 8 (tuần) / 5 (phiên); màu theo % còn lại. |
| Thanh điều hướng dưới | **2026-11-29.19:** tab 2 = **Kho** (`navLibrary`, `icons/nav-library.svg`) thay Skill. Khi máy đang phát video, `NowPlayingBar` dính ngay trên thanh này ở mọi tab. **2026-11-26.5:** tab 1 = **Điều khiển** (`navControl`, `icons/nav-control.svg`), huy hiệu agent chờ như cũ. **2026-11-25.3:** tab 1 = **Màn hình** (`navHome`, icon `icons/nav-home.svg`) cho mọi skill, huy hiệu amber 16×16 bo 4 số agent chờ ở góc icon (ẩn khi 0). Còn lại như dưới. **2026-11-25.2:** cao 80, nền `panel`, **4 tab** chia đều: (1) màn chính của skill đang dùng — nhãn = tên skill, icon = icon skill (Agent: Clawd 24 không mắt; khi chọn tô `clawd`); (2) `navSkills`, icon apps; (3) `navSettings`, tune; (4) `navDevice`, memory. Tab đang chọn: viên 64 × 32 bo 16 nền `panel2`, icon ink (bỏ icon đen của bản đầu), nhãn 12/700 ink; tab khác: nhãn 12/500 inkDim. |
| Hộp thoại | Nền `panel`, bo 28, đệm 24, tiêu đề 24/400, nút căn phải. Lớp phủ `scrim`. |
| Vòng xoay | 40, nét 4, `clawd`. |
| `SkillTile` | **2026-11-25.3: bỏ** — thay bằng `SkillRow`. **2026-11-25.2:** ô skill trong lưới màn Skill — 4 kiểu: đang dùng / chọn được / đang đổi / sắp có. Số đo ở `screen_specs.md` §6. Màu nhấn theo skill: `skillAgent`, `skillMusic`, `skillSocial`, `skillFun`. |
| Thanh báo trạng thái | **2026-11-25.2:** thẻ `panel2` đầu màn: tiêu đề 14/700 màu loại (coral lỗi, amber cảnh báo) hoặc vòng xoay 24 + chữ 14 ink; thân 13 inkDim; nút căn phải hoặc nút viền. |
| `DockTabBar` | **2026-11-25.4:** ≥ 4 tab → icon trên, nhãn 12 dưới, ô 56 (`dockTabStacked`); tab Ảnh (`dock-photo`, vạch mint). **2026-11-25.3:** thanh tab của Màn hình, giống dock thiết bị nằm ngang. Số đo `screen_specs.md` §2. Tab = skill đang bật theo thứ tự dock; tab đang chọn nền `panel2` + vạch màu nhấn 20×3; tab Agent mang huy hiệu amber. Ẩn khi chỉ một skill bật. |
| `SkillRow` | **2026-11-25.4:** thêm kiểu "cần firmware" (mô tả amber + nút viền "Cập nhật" → Thiết bị) và mô tả gợi ý màu mint. **2026-11-25.3:** dòng skill trong thẻ danh sách màn Skill: ô icon 44 + tên / mô tả + `SkillSwitch` (hoặc vòng xoay khi đang gửi, ổ khoá khi firmware cũ). §6. |
| `SkillSwitch` | **2026-11-25.3:** công tắc tô theo màu nhấn của skill (không phải `clawd` chung): rãnh 52×32, vùng chạm 60×48. §6. |
| `ShowOnDeviceButton` | **2026-11-25.3:** nút cuối mỗi tab của Màn hình — rộng hết, cao 48, bo 14, nền `panel2`, icon tv + "Hiện {skill} trên thiết bị". Thay hai nút xanh đặc. §2. |
| Icon dock | **2026-11-25.4:** + `icons/dock-photo.svg` (16×11). **2026-11-25.3:** `icons/dock-clawd.svg`, `dock-weather.svg`, `dock-clock.svg`, `dock-chat.svg` — bitmap đúng của dock thiết bị (`panel/tokens/panel_tokens.json` → `component.dock.icon`), tô `currentColor`, vẽ sắc cạnh (crispEdges), phóng ×1–×3.5. |
| `PhotoGrid` | **2026-11-25.4:** lưới ảnh tab Ảnh — 3 cột cách 8, ô vuông bo 10; ô ảnh (bấm → `DeletePhotoDialog`), ô không có bản xem, ô `AddPhotoTile` cuối. `screen_specs.md` §2. |
| `AddPhotoTile` | **2026-11-25.4:** ô "+ Thêm ảnh" viền đứt mint nền mint 8 %; đủ ảnh → khoá (viền `line`, ổ khoá, `photoFullTile`). §2. |
| `PhotoSourceSheet` | **2026-11-25.4:** bảng dưới chọn nguồn ảnh: thư viện / chụp ảnh / huỷ. Bo trên 20 (`sheet`). §2. |
| `DeletePhotoDialog` | **2026-11-25.4:** hộp thoại 312 hỏi xoá ảnh, có hình ảnh 96; nút Xoá coral. §2. |
| `CropFrame` | **2026-11-25.4:** vùng cắt vuông kéo / phóng: khung 260 trong vùng 340, phủ ngoài 60 %, lưới chia ba, 4 góc L. §7. |
| `DevicePhotoPreview` | **2026-11-25.4:** ô 180 vẽ lại màn Ảnh của thiết bị (×0.75): tiêu đề, dock, ảnh 141 tại (30, 21), vạch mint. §7. |
| `DeviceMirror` | **2026-11-26.6:** thay bằng `TouchMirror` (×1.5, chạm được). **2026-11-26.5:** ô màn thiết bị trên app: vỏ 312 bo 22 gradient, màn 288 = 240 px × 1.2, vẽ đúng từng px màn XP của `design/panel`; chạm / vuốt. `screen_specs.md` §8. |
| `ChannelProgress` | **2026-11-26.6: bỏ.** **2026-11-26.5:** tên kênh + ghi chú + thanh 3 px màu nhấn kênh (thời gian slide). §8. |
| `ControlPad` | **2026-11-26.6: bỏ.** **2026-11-26.5:** 3 nút ≥ 64 bo 18 (kênh trước / dừng–tiếp tục / kênh sau), trạng thái sáng amber, mờ, ổ khoá. §8. |
| `JumpTabBar` | **2026-11-26.6: bỏ.** **2026-11-26.5:** `DockTabBar` kiểu xếp dọc dùng làm nút nhảy kênh; sáng theo kênh thiết bị đang hiện. §8. |
| `BrightnessSlider` | **2026-11-26.5:** thẻ độ sáng, núm 20 (kéo 28 + bong bóng %), phần sáng amber. §8. |
| `RoundToggle` | **2026-11-27.10: bỏ.** **2026-11-26.5:** nút tròn 56 + nhãn; bật = tint + viền màu nhấn. §8. |
| `HoldCardPanel` | **2026-11-26.5:** thẻ amber "thẻ agent đang chiếm màn" + nút "Bỏ thẻ khỏi màn"; không duyệt hộ. §8. |
| `CommandSnackbar` | **2026-11-26.5:** thanh báo nổi trên thanh dưới khi thiết bị không nhận lệnh, có Thử lại. §8. |
| `TouchMirror` | **2026-11-27.10: bỏ.** **2026-11-26.7:** thanh tác vụ trên ô màn = cửa sổ đang mở (lõm = trên cùng, nổi = thu nhỏ / phía sau), mới vào trống; không vòng chạm, không chip. **2026-11-26.6:** ô màn thiết bị 360 dp (240 px × 1.5) chạm được như chuột: nút cửa sổ, thanh tác vụ, start, biểu tượng desktop; giữ = chuột phải; vùng trúng nới 44. `screen_specs.md` §8. |
| `TapRipple` | **2026-11-26.7: bỏ.** **2026-11-26.6:** vòng 44 tại điểm chạm, viền trắng + viền ngoài `tapRing`. §8. |
| `StatusChip` | **2026-11-26.7: bỏ.** **2026-11-26.6:** chip 28 trên góc trái vỏ máy: vòng xoay / dấu tích + chữ trạng thái lệnh. §8. |
| `TouchLegend` | **2026-11-26.8: bỏ.** **2026-11-26.6:** thẻ "Chạm màn như dùng chuột", 6 ký hiệu 2 cột. §8. |
| `DesktopIcon` | **2026-11-27.10: bỏ.** **2026-11-26.6:** biểu tượng skill trên desktop (icon dock trắng ×1.6 + nhãn bóng đen); chọn = nhãn nền `xpSelect` + viền chấm. §8. |
| `StartMenuSheet` | **2026-11-27.10: bỏ.** **2026-11-26.6:** Start menu kiểu XP trong bảng dưới: đầu Clawd, 2 cột (ghim / hệ thống), Tất cả chương trình, Tắt màn · Khởi động lại. §8. |
| `AllProgramsSheet` | **2026-11-27.10: bỏ.** **2026-11-26.6:** lưới chương trình theo skill, chấm mint = đang mở, cuối là Thêm / gỡ chương trình. §8. |
| `LocationGpsButton` | **2026-11-26.9:** nút "Dùng vị trí hiện tại" — cao ≥ 68, bo 14, nền `skillWeatherWash`, viền 1 `skillWeather`, ô icon 40 + chữ 15/500 + phụ 12 + chevron; kiểu đang lấy có vòng xoay. Số đo `screen_specs.md` §9. |
| `LocationSearchField` | **2026-11-26.9:** ô tìm cao 52 bo 12 nền `panel`, viền `line` / `skillWeather` khi có chữ, icon search, nút × 44, ghi chú quyền riêng tư dưới ô. |
| `LocationConfirmSheet` | **2026-11-26.9:** bảng dưới xác nhận vị trí: ô tên ≤ 16 ký tự có bộ đếm, khung xem trước dòng trên thiết bị, nút Hủy + nút chính `skillWeather`; kiểu đang gửi / thiết bị không nhận / firmware cũ / sửa tên. |
| `Trackpad` | **2026-11-27.10:** bàn rê 358 × 280 bo 20 trên, gradient tối, icon chuột mờ giữa; rê = di con trỏ trên thiết bị, chạm nhẹ = click; đang rê viền + vệt mint. `screen_specs.md` §8. |
| `MouseButtons` | **2026-11-27.10:** hai nút Trái / Phải cao 60 liền dưới bàn rê (bo dưới 20); đang bấm lõm. §8. |
| `KeyPad` | **2026-11-27.10:** phím vật lý cao 52 bo 10 có gờ dưới: Windows · Alt+Tab · Alt+F4 · Esc / Tab · Enter · Chữ (mờ) / ← ↑ ↓ →. §8. **2026-11-29.15:** thêm hàng 4 Ctrl+Alt+Del · Shift+Tab · ⌫ Backspace · Delete (flex 1.45 / 1.2 / 0.75 / 1). **2026-11-29.16:** "Chữ (sắp có)" thành phím **Bàn phím** (mở bàn phím điện thoại). |
| `PowerButton` | **2026-11-27.10:** nút nguồn tròn 48 góc phải đầu màn: viền mint (bật) / coral (tắt) / vòng quay (đang tắt, đang khởi động); máy tắt → nút "Bật máy" 120 giữa bàn rê. §8. |
| `LibraryTile` | **2026-11-28.11:** ô ảnh của Kho ảnh — như `PhotoTile`, thêm dấu "trên máy" (ô 22 bo 6, icon tv 14 mint, góc phải dưới) cho 8 ảnh mới nhất, viền mint + nhãn ĐANG CHIẾU cho ảnh thiết bị đang chiếu, phủ vòng xoay khi đang thêm / xoá. Số đo `screen_specs.md` §2. |
| `PhotoSourceStatus` | **2026-11-28.11:** dòng nguồn ảnh trong thẻ kho — nền `panel2` bo 10, chấm 8 mint (online) / muted (offline, none), chữ 12, bên phải "đang chiếu x/n", dòng phụ lý do khi offline. |
| `WifiScanEntry` | **2026-11-28.12:** nút lớn "Quét mã trên màn thiết bị" — cao ≥ 64, bo 14, viền `clawd`, nền `clawd` 8 %, ô icon 40 + chữ 15/500 + phụ 12 + chevron. §5. |
| `ScanViewfinder` | **2026-11-28.12:** khung ngắm 240 bo 12, góc 34 nét 4, phủ ngoài 50 %; màu góc theo trạng thái (ink / mint / coral), vạch quét `clawd`. §10. |
| `SavedPasswordsSheet` | **2026-11-28.12:** bảng dưới liệt kê mạng có mật khẩu đã nhớ, mỗi dòng nút Quên (hỏi lại trước khi quên). §5. |
| `TypingStrip` | **2026-11-29.16:** dải trên bàn phím điện thoại khi gõ chữ: gợi ý + nút Xong, ô "ĐÃ GỬI" chữ vừa gửi (giữ phần cuối) + con trỏ. §8. |
| `VideoRow` | **2026-11-29.17:** dòng kho video — hình nhỏ 96×72 + thời lượng, tên 2 dòng, thời lượng · dung lượng, nút ▶ tròn 44 (`skillVideoTint`) và nút xoá 44; kiểu đang phát (viền + nhãn ĐANG PHÁT, nút đặc pause), kiểu firmware cũ (▶ mờ), kiểu đang chép (phủ + vòng xoay + thanh %). §11. |
| `NowPlayingBar` | **2026-11-29.17:** thanh trình phát dính đáy khi máy đang phát video — vạch tiến độ 3, hình nhỏ 64×48, nhãn + tên + thời gian, nút âm lượng 44, nút chính 48; kiểu tạm dừng / đệm / mất máy. Chạm → `PlayerSheet`. §11. |
| `PlayerSheet` | **2026-11-29.17:** bảng dưới trình phát: hình trên máy 240×180, thanh tua, lùi / phát / tới, âm lượng, Dừng phát. §11. |
| Icon dock | **2026-11-29.17:** + `icons/dock-video.svg` (phim 16×11). |
| `LibrarySegments` | **2026-11-29.19:** thanh chọn 2 mục Ảnh · Video của tab Kho — `panel` bo 14, ô ≥ 48 bo 10, icon pixel + nhãn 14 + số mục 12, ô chọn nền `panel2` + vạch màu của mục. §12. |
| `AddVideoButtons` | **2026-11-29.19:** hàng hai nút viền đứt `skillVideo` cao ≥ 52: "+ Thêm video" · "Thêm cả thư mục". §12. |
| `FolderImportProgress` | **2026-11-29.19:** hộp tiến độ thêm cả thư mục — vòng xoay, tên thư mục, Tập i/n · % chung, Huỷ, thanh 4, tệp đang làm. §12. |
| `SkippedFilesCard` | **2026-11-29.19:** thẻ amber sau khi thêm thư mục: "Đã thêm n tập · bỏ qua m tệp" + danh sách tên — lý do, Đóng. §12. |
