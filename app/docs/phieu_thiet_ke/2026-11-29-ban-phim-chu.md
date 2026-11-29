# Phiếu thiết kế: Bàn phím chữ trong màn Điều khiển

- Trạng thái: đã áp (2026-11-29.16) — app gửi chữ; firmware chưa có ô nhận (Run / Tìm kiếm chưa vẽ), máy giữ input.stage 5 nên phím hiện "cần cập nhật"
- Đã vẽ: 2026-11-29.16
- Ngày: 2026-11-29 · Nguồn: phiếu màn thiết bị `docs/phieu_panel/2026-11-29-chay-va-tim-kiem.md` (Chạy... và Tìm kiếm
  cần gõ chữ); yêu cầu người dùng "làm tiếp chương trình XP còn thiếu"

## Dán vào canvas

**Màn / widget:** Điều khiển › `KeyPad` (screen_specs §8, components.md `KeyPad`) — thêm cách **gõ chữ**.

**Cần:** gõ được chữ (cả tiếng Việt có dấu) vào ô đang mở trên thiết bị: hộp Chạy..., ô Tìm kiếm (và sau này Đổi tên,
Ghi chú). Gợi ý: một nút "Bàn phím" trên KeyPad mở bàn phím hệ thống của Android (ô nhập ẩn, mỗi ký tự / Backspace / Enter
gửi xuống ngay), thay vì vẽ bàn phím riêng.

**Trạng thái phải vẽ:** KeyPad có nút Bàn phím; đang gõ (bàn phím hệ thống mở, chữ vừa gõ hiện nhỏ phía trên để biết đã
gửi); thiết bị cũ chưa hiểu chữ (nút mờ + lý do, như R-DK-21 khoá điều khiển với firmware cũ).

**Luật phải theo:** R-DK-17…21 (app chỉ là chuột / bàn phím / nút nguồn, thiết bị tự hiểu); gói tin gửi 3 lần cùng seq
như phím; Enter / Backspace / Esc vẫn là phím điều khiển.

**Dữ liệu từ thiết bị:** cần firmware thêm gói tin chữ (UTF-8, vd `'G' 'T' 1 seq len bytes`) và `/api/state input.stage`
mới để app biết thiết bị hiểu chữ.

**Chuỗi:** `Bàn phím`, `Gõ chữ vào ô đang mở trên máy`, `Máy cần cập nhật để gõ chữ`.

**Dùng lại:** KeyPad, nút phím hiện có, token màu điều khiển.

**App đang có (dựng tạm):** chưa có.

## Ghi chú phía code
- Chặn việc: phiếu màn thiết bị `2026-11-29-chay-va-tim-kiem.md`.
