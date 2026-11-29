# Phiếu màn thiết bị: Menu thả cho mọi thanh menu XP (+ thanh menu Dò mìn, ▾ của Explorer)

- Trạng thái: đã áp (P-2026-11-29.37) — mục Trợ giúp › Giới thiệu mở hộp khi áp P-2026-11-29.38
- Đã vẽ: P-2026-11-29.37
- Ngày: 2026-11-29 · Nguồn: yêu cầu người dùng "làm tiếp chương trình XP còn thiếu" (bạn chọn: Hoàn thiện menu, Hộp
  Thuộc tính, Giới thiệu + Trợ giúp); người dùng 2026-11-28: tính năng mới phải dùng trọn, giống hệt Windows XP

## Dán vào canvas

**Kênh / màn:** menu thả (dropdown) dưới thanh menu XP (`XP::menuBar`, P-2026-11-29.36) của các cửa sổ đã có:
**Explorer** (Tệp · Sửa · Xem · Công cụ · Trợ giúp), **Máy tính bỏ túi** (Sửa · Xem · Trợ giúp), **Trình quản lý tác vụ**
(Tệp · Tùy chọn · Xem · Cửa sổ · Trợ giúp), **Ghi chú** (Sửa · Định dạng · Xem · Trợ giúp — Tệp đã có), **Xếp bài**
(Trợ giúp — Trò chơi đã có). Thêm **thanh menu cho Dò mìn** (XP: Trò chơi · Trợ giúp) và hai nút ▾ của thanh nút Explorer
(▾ cạnh Quay lại, Xem ▾).

**Cần:** mỗi mục thanh menu bấm vào mở menu thả như XP, mỗi mục trong đó làm đúng việc XP làm — hoặc mờ (dim) nếu thiết bị
không làm được. Mục nào làm được phải làm trọn. Danh sách mục theo XP thật, đề xuất (phiên vẽ chốt):
- **Explorer** — Tệp: Mở · Xoá · Đổi tên (dim) · Thuộc tính · — · Đóng. Sửa: Cắt / Chép / Dán (dim) · Chọn hết. Xem:
  Hình thu nhỏ · Chi tiết (đổi cách xem Ảnh của tôi / Thùng rác — XP có cả hai) · — · Làm mới. Công cụ: Tùy chọn thư mục
  (dim). Trợ giúp: Giới thiệu Windows (→ phiếu Giới thiệu). ▾ Quay lại = danh sách tối đa 4 chỗ đã qua (XP), Xem ▾ = như
  menu Xem.
- **Máy tính bỏ túi** — Sửa: Chép · Dán (dim). Xem: Chuẩn ✓ · Khoa học (dim) · — · Nhóm chữ số. Trợ giúp: Giới thiệu.
- **Trình quản lý tác vụ** — Tệp: Tác vụ mới... (dim) · Thoát. Tùy chọn: Luôn ở trên ✓ (dim). Xem: Làm mới ngay · Tốc độ
  cập nhật ▸ (Cao / Thường / Thấp / Tạm dừng). Cửa sổ: Xếp chồng / ngang / dọc (dim) · Thu nhỏ. Trợ giúp: Giới thiệu.
- **Ghi chú** — Sửa: Tìm... (dim) · Chọn hết (dim). Định dạng: Tự xuống dòng ✓ (dim — luôn bật). Xem: Thanh trạng thái.
  Trợ giúp: Giới thiệu.
- **Xếp bài** — Trợ giúp: Giới thiệu Xếp bài.
- **Dò mìn** — thanh menu mới; Trò chơi: Ván mới · — · Sơ cấp ✓ / Trung cấp / Cao cấp (dim nếu không vừa 240 px) · — ·
  Dấu hỏi (dim) · — · Thoát. Trợ giúp: Giới thiệu. Bàn mìn dời xuống 18 px như Xếp bài / Máy tính bỏ túi.

**Trạng thái phải vẽ:** mỗi menu thả mở (mục đầu sáng dưới con trỏ), mục dim, mục có ✓, menu con ▸ (Tốc độ cập nhật);
Explorer ▾ Quay lại mở với 2 chỗ; Dò mìn có thanh menu (ván đang chơi) + menu Trò chơi mở.

**Luật phải theo:**
- Thiết bị là máy tính: thiết bị tự hiểu click / phím; app chỉ chuột / bàn phím (`input_core`). Phím như XP: Alt hoặc
  F10 vào thanh menu? (app không có F10 — chỉ chuột + ← → ↑ ↓ Enter Esc trong menu đang mở).
- Menu thả dùng khung menu XP đã có (P-2026-11-26.14 / P-2026-11-29.33: cao mục 18, vạch 7, đệm 3); thanh menu sáng mục
  đang mở (như Trò chơi của Xếp bài, P-2026-11-29.36).
- Vẽ lại từng vùng: đóng menu chỉ vẽ lại phần bị che. Không vẽ ngoài y 0–213; menu giữ trong màn (phải ≤ 236).
- RAM: mỗi menu là bảng hằng trong flash.

**Dữ liệu từ firmware:** có sẵn: thanh menu (`XP::menuBar`, `XPCore::menuBarHit`), menu `MENU_SOL_GAME` / `MENU_NOTE_FILE`
làm mẫu, lịch sử Explorer (`View.back[4]`). Cần thêm: cách xem Chi tiết cho Ảnh của tôi (danh sách Tên | Cỡ như Thùng rác),
tốc độ cập nhật Trình quản lý tác vụ, cỡ bàn Dò mìn (nếu vẽ được Trung cấp).

**Chữ:** như trên; mỗi menu ≤ 140 px rộng (đo JBMono-11, 7 px / ký tự).

**Dùng lại:** khung menu XP, ✓ và ▸ của menu thanh tác vụ (P-2026-11-29.33), `XP::menuBar`.

**Máy đang có:** thanh menu vẽ sẵn ở Explorer, Máy tính bỏ túi, Trình quản lý tác vụ, Ghi chú, Xếp bài; chỉ Tệp (Ghi
chú) và Trò chơi (Xếp bài) mở menu; các mục khác bấm không làm gì. Dò mìn chưa có thanh menu. ▾ của Explorer không làm gì.

## Ghi chú phía code
- Phiếu cùng đợt: `2026-11-29-hop-thuoc-tinh.md`, `2026-11-29-gioi-thieu-tro-giup.md` (mục Trợ giúp › Giới thiệu mở hộp ở
  phiếu đó).
