# Phiếu màn thiết bị: Trợ giúp và hỗ trợ (XP Help and Support)

- Trạng thái: đã vẽ (P-2026-11-29.42) — chờ áp
- Đã vẽ: P-2026-11-29.42
- Ngày: 2026-11-29 · Nguồn: yêu cầu người dùng "làm tiếp chương trình XP còn thiếu" (bạn chọn: Trợ giúp và hỗ trợ, Menu
  chuột phải còn mờ, Chạy... và Tìm kiếm, Trò chơi / phụ kiện mới); người dùng 2026-11-28: tính năng mới phải dùng trọn,
  giống hệt Windows XP

## Dán vào canvas

**Kênh / màn:** cửa sổ mới **Trợ giúp và hỗ trợ** (XP *Help and Support Center* / *Windows Help* của từng chương trình,
`winhlp32` / HTML Help). Mở từ: Trợ giúp › `Chủ đề trợ giúp` của Máy tính bỏ túi, Trình quản lý tác vụ, Ghi chú, Xếp bài,
Dò mìn; Explorer › Trợ giúp › `Trợ giúp và hỗ trợ`; Start (XP có mục *Help and Support* ở cột phải — nay cột phải là Ảnh
· Máy tính · Cài đặt, phiên vẽ chọn có thêm không). Hiện các mục này đang **mờ** (P-2026-11-29.37).

**Cần:** người dùng đọc được cách dùng máy ngay trên màn: mỗi chương trình một trang (Dò mìn: luật, cờ; Xếp bài: cách
nhấp chọn / đặt, nhấp đúp; Máy tính bỏ túi: phím; Explorer: Quay lại / Thùng rác; Trình quản lý tác vụ: tab, tốc độ…),
cộng trang chung "Dùng app glimmer làm chuột và bàn phím". XP: cửa sổ hai khung — mục lục bên trái, nội dung bên phải;
240 px hẹp → phiên vẽ chọn (gợi ý: một khung, trang Mục lục là danh sách liên kết, nhấp vào → trang nội dung có
Quay lại, như *Windows Help* kiểu cũ). Mở từ một chương trình → thẳng trang của chương trình đó.

**Trạng thái phải vẽ:** Mục lục; một trang nội dung dài (cuộn); trang mở thẳng từ Dò mìn; liên kết dưới con trỏ (XP:
gạch chân, xanh); nút / thanh công cụ Quay lại · Mục lục.

**Luật phải theo:**
- Thiết bị là máy tính (tự hiểu chuột / phím của app); cửa sổ có nút thanh tác vụ, Alt+Tab; không đổi cỡ.
- Chữ trong flash, đọc từng đoạn (không giữ cả trang trong RAM, heap ~25 KB); cuộn bằng thanh cuộn XP (`XP::vScroll`)
  / ↑ ↓ (app không gửi bánh xe).
- Chữ tiếng Việt JBMono-11 / 12B (font đã có; không có `×` `…`); bọc dòng theo px như Ghi chú (30 ký tự).
- Vẽ lại từng vùng.

**Dữ liệu từ firmware:** không cần dữ liệu mới — nội dung tĩnh (phiên vẽ viết chữ; firmware chép vào flash). Cần danh
sách trang + chữ từng trang.

**Chữ:** `Trợ giúp và hỗ trợ`, `Mục lục`, `Quay lại`, tiêu đề từng trang; nội dung ngắn gọn (mỗi trang ≤ ~25 dòng 30 ký
tự).

**Dùng lại:** khung cửa sổ XP, thanh menu (P-.36) nếu cần, thanh cuộn của Ghi chú, liên kết kiểu `Hiển thị` của Cài đặt.

**Máy đang có:** chưa có; mọi mục Trợ giúp trừ `Giới thiệu …` đang mờ.
