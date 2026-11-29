# Phiếu màn thiết bị: Trò chơi / phụ kiện XP mới

- Trạng thái: đã vẽ (P-2026-11-29.41, FreeCell) — chờ áp
- Đã vẽ: P-2026-11-29.41
- Ngày: 2026-11-29 · Nguồn: yêu cầu người dùng "làm tiếp chương trình XP còn thiếu"; người dùng 2026-11-28: tính năng mới
  phải dùng trọn, giống hệt Windows XP

## Dán vào canvas

**Kênh / màn:** chương trình XP mới trong Start › Tất cả chương trình › `Trò chơi ▸` / `Phụ kiện ▸` (skill Giải trí
`fun`, như Dò mìn / Xếp bài / Máy tính bỏ túi / Ghi chú). Phiên vẽ chọn **1–2** cái vừa màn 240×240 và chơi / dùng trọn
bằng chuột + phím của app:
- *FreeCell* — 8 cột, 4 ô trống + 4 ô đích; nhấp chọn / nhấp đặt như Xếp bài; luật XP, ván số (#1–32000), thắng / hết
  nước. Gợi ý số 1 (cùng cách vẽ lá bài P-.35).
- *Hearts* — 4 người (3 máy), chuyền 3 lá, ăn điểm; nhiều luật + AI đơn giản.
- *Paint* — vẽ bằng chuột (bút chì, tẩy, đổ màu, 16 màu XP), Tệp › Lưu thành hình nền? Lưu ý: không có framebuffer
  (heap ~25 KB) → hình lưu từng nét trên LittleFS / kích thước nhỏ; phiên vẽ cân nhắc.
- *Bảng ký tự*, *Âm lượng* (máy không có loa → bỏ), *Pinball* (bóng chạy liên tục — tốn CPU, không nên).

**Cần:** dùng trọn như XP (menu Trò chơi / Tệp đúng XP, Trợ giúp › Giới thiệu, thắng / thua / ván mới), có biểu tượng 16
và 32 (Start, thanh tác vụ, Alt+Tab, Thuộc tính).

**Trạng thái phải vẽ:** ván mới, đang chơi (một lá / công cụ chọn), thắng, hết nước; menu Trò chơi; Start › Trò chơi ▸
có thêm mục (menu con cao hơn).

**Luật phải theo:** thiết bị giữ ván (RAM nhỏ, ~100 B như Xếp bài), tự hiểu chuột / phím; không kéo thả (nhấp chọn /
nhấp đặt); vẽ lại từng vùng, không hoạt ảnh chạy liên tục; thanh menu + menu thả (P-.36 / .37); cửa sổ không đổi cỡ.

**Dữ liệu từ firmware:** không có sẵn — luật trò chơi trong `src/data/<trò>_core.h` (thuần, có test) do firmware viết.

**Chữ:** tên Việt (`FreeCell` → `Xếp bài FreeCell`?, `Hearts` → `Bài cơ`?, `Paint` → `Vẽ`), menu theo XP tiếng Việt.

**Dùng lại:** lá bài 30×40 của Xếp bài, nỉ xanh, hộp Có / Không, thanh menu, Giới thiệu.

**Máy đang có:** Trò chơi ▸ Dò mìn, Xếp bài; Phụ kiện ▸ Ghi chú, Máy tính bỏ túi.
