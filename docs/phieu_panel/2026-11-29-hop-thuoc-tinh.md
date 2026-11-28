# Phiếu màn thiết bị: Hộp Thuộc tính (tệp, biểu tượng, Thùng rác, thanh tác vụ) + Đặt làm hình nền

- Trạng thái: đã vẽ (P-2026-11-29.39) — chờ áp
- Đã vẽ: P-2026-11-29.39
- Ngày: 2026-11-29 · Nguồn: yêu cầu người dùng "làm tiếp chương trình XP còn thiếu" (bạn chọn: Hoàn thiện menu, Hộp
  Thuộc tính, Giới thiệu + Trợ giúp); người dùng 2026-11-28: tính năng mới phải dùng trọn, giống hệt Windows XP

## Dán vào canvas

**Kênh / màn:** hộp *Properties* của XP, mở từ các mục `Thuộc tính` đang mờ:
1. menu tệp ảnh (Explorer › Ảnh của tôi, chuột phải, `MENU_FILE_PHOTO`) → **Thuộc tính của p3.jpg**;
2. menu dòng Thùng rác (`MENU_FILE_TRASH`) → **Thuộc tính** của tệp đã xoá;
3. menu biểu tượng desktop (`MENU_ICON_PROG`: Claude / Codex / Ảnh / Dò mìn…) → **Thuộc tính** của lối tắt / chương trình;
4. menu biểu tượng Thùng rác (`MENU_ICON_TRASH`) → **Thuộc tính Thùng rác**;
5. menu thanh tác vụ (`MENU_TASKBAR`) › Thuộc tính → **Thuộc tính Thanh tác vụ và menu Start**.
Thêm mục **Đặt làm hình nền** (menu tệp ảnh, đang mờ): làm thật — ảnh thành hình nền desktop.

**Cần:** xem thông tin như XP; hộp có OK / Hủy (/ Áp dụng khi có ô sửa được). Đề xuất nội dung (theo XP, phiên vẽ chốt):
- Tệp ảnh — tab Chung: icon + tên, Loại tệp (Ảnh JPEG), Vị trí (Ảnh của tôi), Cỡ (32 KB), Kích thước 188 × 188, Ngày tạo /
  sửa (nếu có), Thuộc tính: ☐ Chỉ đọc (dim). Ảnh mẫu (mau<N>.jpg): như trên.
- Tệp trong Thùng rác — tên, Gốc (Ảnh của tôi), Đã xoá (giờ), Cỡ.
- Biểu tượng chương trình — tab Chung / Lối tắt: tên, Loại (Chương trình), Gói (skill), Phiên bản firmware.
- Thùng rác — Dung lượng tối đa (16 mục), đang dùng (N mục · KB), ☐ Không chuyển vào Thùng rác, xoá hẳn (dim), ☑ Hỏi trước
  khi xoá (dim — luôn hỏi).
- Thanh tác vụ — ☑ Khoá thanh tác vụ (dim), ☑ Hiện đồng hồ, ☐ Ẩn biểu tượng khay (dim), xem trước thanh tác vụ nhỏ; tab
  Menu Start (dim hoặc bỏ).
- Đặt làm hình nền: ảnh 188 × 188 trên desktop 240 × 214 — XP có Giữa / Lát / Kéo giãn; phiên vẽ chọn (gợi ý: Giữa trên
  nền #004E98, không cần giải mã lại cỡ khác); hình nền cũ bị thay (hỏi trước?).

**Trạng thái phải vẽ:** mỗi hộp trên; hộp Thanh tác vụ có ô đánh dấu đổi được + Áp dụng sáng; desktop sau Đặt làm hình nền.

**Luật phải theo:**
- Thiết bị là máy tính (tự hiểu click / phím, app chỉ chuột / bàn phím); hộp mở trong cửa sổ hay là cửa sổ riêng có nút
  thanh tác vụ? XP: hộp Thuộc tính là cửa sổ riêng (có nút thanh tác vụ). Phiên vẽ chốt.
- Cửa sổ không đổi cỡ, vẽ lại từng vùng; không vẽ ngoài y 0–213 trừ thanh tác vụ.
- Hình nền: JPEG baseline đúng 240 × 214 (`/wallpaper.jpg`); ảnh 188 × 188 không đổi cỡ được trên máy (không scale) → cách
  "Giữa" vẽ ảnh lên nền màu, phải lưu kiểu (setting mới) hoặc chép tệp.
- RAM / flash ít (hộp là bảng hằng; số liệu đọc lúc vẽ).

**Dữ liệu từ firmware:** có: tên / cỡ ảnh (`Photos::name/size`), Thùng rác (`Trash::at`: tên, cỡ, giờ xoá), skill, phiên bản
firmware, `wallpaperMode` (0 Không / 1 Đồi xanh / 2 Ảnh của bạn), cài đặt đồng hồ khay (`clock24h`). Không có: ngày tạo ảnh
(LittleFS có giờ sửa nếu bật — hỏi phía code), thuộc tính chỉ đọc.

**Chữ:** `Thuộc tính của <tên>`, `Chung`, `Loại tệp:`, `Vị trí:`, `Cỡ:`, `Kích thước:`, `Đã xoá:`, `Gốc:`, `Đặt làm hình nền`,
`Thuộc tính Thanh tác vụ và menu Start` (dài — đo khe tiêu đề ~180 px; có thể rút `Thuộc tính Thanh tác vụ`).

**Dùng lại:** khung hộp thoại + tab (`XP::tabs`, Thuộc tính màn hình P-2026-11-28.30), ô đánh dấu (Thẻ agent P-.34), nút
OK / Hủy / Áp dụng, icon 32 (desk_icons).

**Máy đang có:** mọi mục Thuộc tính trên (trừ desktop › Thuộc tính = Thuộc tính màn hình) và Đặt làm hình nền đều mờ.

## Ghi chú phía code
- Phiếu cùng đợt: `2026-11-29-menu-tha-thanh-menu.md` (Tệp › Thuộc tính của Explorer mở hộp ở phiếu này),
  `2026-11-29-gioi-thieu-tro-giup.md`.
