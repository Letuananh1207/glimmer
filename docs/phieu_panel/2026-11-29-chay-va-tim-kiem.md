# Phiếu màn thiết bị: Chạy... và Tìm kiếm

- Trạng thái: đã áp (P-2026-11-29.45) — thiếu Windows+R (gói phím của app chưa có phím chữ)
- Đã vẽ: P-2026-11-29.45
- Ngày: 2026-11-29 · Nguồn: yêu cầu người dùng "làm tiếp chương trình XP còn thiếu"; người dùng 2026-11-28: tính năng mới
  phải dùng trọn, giống hệt Windows XP
- Cần kèm: phiếu app `app/docs/phieu_thiet_ke/2026-11-29-ban-phim-chu.md` (bàn phím chữ — không có thì không gõ được)

## Dán vào canvas

**Kênh / màn:**
1. **Chạy...** — hộp XP *Run* (Start › Chạy..., Windows+R): biểu tượng, "Gõ tên chương trình, thư mục..." , ô `Mở:` có
   danh sách thả các lệnh đã gõ, OK / Hủy / Duyệt... Gõ `calc`, `taskmgr`, `notepad`, `winmine`, `sol`, `explorer`,
   `control`, tên Việt (`dò mìn`)… → mở chương trình; sai → hộp lỗi XP "Không tìm thấy '<tên>'...".
2. **Tìm kiếm** — XP *Search Results* (Start › Tìm kiếm, F3): ô "Tất cả hoặc một phần tên tệp", nút Tìm, danh sách kết
   quả (ảnh trong Ảnh của tôi, Thùng rác, ghi chú `/notes/*.txt`, chương trình) — nhấp đúp mở như Explorer. XP có chú chó
   Rover — không cần.
3. Start cần thêm `Chạy...` và `Tìm kiếm` (XP: cột phải dưới) — Start cột phải hiện là Ảnh · Máy tính · — · Cài đặt
   (P-.36): phiên vẽ đặt chỗ.

**Cần:** gõ chữ từ app (bàn phím chữ, có dấu tiếng Việt nếu được), thấy chữ hiện trong ô với con trỏ nhấp nháy,
Backspace / ← → / Enter / Esc như XP.

**Trạng thái phải vẽ:** Run trống, đang gõ (có gợi ý cũ thả xuống), lỗi không tìm thấy; Tìm kiếm trống, có kết quả, không
có kết quả ("Không tìm thấy..."); Start có 2 mục mới.

**Luật phải theo:**
- Thiết bị là máy tính: app chỉ gửi phím; thiết bị giữ chữ đang gõ (RAM nhỏ, ≤ 32 ký tự), tự hiểu Enter.
- Gói tin phím hiện chỉ có phím điều khiển (`'G' 'K' 1 seq mods key`) → cần gói tin chữ mới (UTF-8) — firmware làm,
  app gửi.
- Chữ tiếng Việt: cắt theo `Utf8::copy`, đo theo px (JBMono-11); font không có `×` `…`.
- Lịch sử Run (≤ 5 lệnh) có thể lưu config (hỏi).

**Dữ liệu từ firmware:** tên chương trình (`XPCore::progName` + tên Việt), ảnh (`Photos::name`), Thùng rác
(`Trash::at`), ghi chú (`Notes::list`).

**Chữ:** `Chạy`, `Mở:`, `Gõ tên chương trình, thư mục, tài liệu và hệ thống sẽ mở nó.`, `Tìm kiếm`, `Kết quả tìm
kiếm`, `Tất cả hoặc một phần tên tệp:`, `Tìm`, `Không tìm thấy '<tên>'...`.

**Dùng lại:** khung hộp XP (Xác nhận xoá, Mở của Ghi chú), ô `XP::field`, danh sách Chi tiết của Explorer, nút XP.

**Máy đang có:** chưa có.
