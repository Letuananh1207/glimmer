# Phiếu màn thiết bị: Các mục menu chuột phải còn mờ

- Trạng thái: đã vẽ (P-2026-11-29.40) — chờ áp
- Đã vẽ: P-2026-11-29.40
- Ngày: 2026-11-29 · Nguồn: yêu cầu người dùng "làm tiếp chương trình XP còn thiếu" (bạn chọn cùng đợt: Trợ giúp và hỗ
  trợ, Chạy... và Tìm kiếm, Trò chơi / phụ kiện mới); người dùng 2026-11-28: tính năng mới phải dùng trọn, giống hệt XP

## Dán vào canvas

**Kênh / màn:** các menu XP đã có (XP-Menu P-.14 / P-.33 / P-.34), những mục còn **mờ**:
1. Desktop › `Sắp xếp biểu tượng ▸` — XP: Tên · Kích thước · Loại · Sửa đổi · — · ✓ Tự sắp xếp · ✓ Căn theo lưới · —
   · Hiện biểu tượng desktop · Khoá thanh web. Ở đây: sắp lại cột biểu tượng (Claude / Codex / Ảnh / Dò mìn…) theo tên /
   loại; Tự sắp xếp luôn bật (máy không kéo biểu tượng); "Hiện biểu tượng desktop" bỏ → desktop trống.
2. Desktop › `Mới ▸` — XP: Thư mục · Lối tắt · tài liệu…; ở đây gợi ý: `Ghi chú` (tạo một ghi chú trống? Ghi chú hiện chỉ
   xem — cần bàn phím chữ, phiếu Chạy...) hoặc để mờ có lý do; phiên vẽ quyết.
3. Desktop › `Dán` / `Dán lối tắt`, biểu tượng › `Tạo lối tắt` / `Xoá` / `Đổi tên` — có làm được không (đổi tên cần bàn
   phím chữ); vẽ cái nào làm, cái nào giữ mờ.
4. Thanh tác vụ › `Thanh công cụ ▸` (XP: Address, Links, Desktop, Quick Launch) — gợi ý: **Khởi chạy nhanh** (Quick
   Launch: 2–3 biểu tượng nhỏ cạnh nút start) hoặc giữ mờ; `Xếp chồng / ngang / dọc` (cửa sổ không đổi cỡ → mờ, như
   nay?).
5. Cửa sổ › `Di chuyển` / `Kích thước` / `Phóng to` — cửa sổ luôn đầy màn: giữ mờ (ghi rõ) hay có cách XP nào khác.

**Cần:** mỗi mục hoặc làm đúng như XP (vẽ trạng thái sau khi chọn), hoặc chốt giữ mờ kèm lý do. Không mục nào "sáng mà
không làm gì".

**Trạng thái phải vẽ:** menu con `Sắp xếp biểu tượng ▸` mở; desktop sau sắp theo tên / sau tắt "Hiện biểu tượng
desktop"; thanh tác vụ có Khởi chạy nhanh (nếu chọn); các menu sau thay đổi (mục nào sáng / mờ).

**Luật phải theo:** XP-Menu (mục 17, vạch 7, ▸ mở menu con sau 400 ms / nhấp); desktop một cột x 40 + Thùng rác góc
phải dưới (P-.36); thanh tác vụ: 3–4 nút cửa sổ từ x 71 (Khởi chạy nhanh sẽ chiếm chỗ → nói rõ số nút còn lại); setting
mới phải lưu config.

**Dữ liệu từ firmware:** biểu tượng desktop `XPCore::deskIcons`; thứ tự cần setting mới (vd `deskSort`, `deskIcons on`).

**Chữ:** theo XP tiếng Việt (Tên, Loại, Tự sắp xếp, Căn theo lưới, Hiện biểu tượng desktop, Khởi chạy nhanh…).

**Dùng lại:** menu XP, menu con (Start › Tất cả chương trình), biểu tượng 16 của Start.

**Máy đang có:** các mục trên mờ (desktop menu: Sắp xếp ▸, Dán, Dán lối tắt, Mới ▸; menu biểu tượng: Tạo lối tắt / Xoá
/ Đổi tên; menu thanh tác vụ: Thanh công cụ ▸, Xếp ×3, ✓ Khoá; menu cửa sổ: Di chuyển, Kích thước, Phóng to).
