# Chương trình XP còn thiếu — đợt 2 (phím trong Tất cả chương trình, phiếu vẽ)

- Yêu cầu: "làm tiếp chương trình XP còn thiếu" (2026-11-29); bạn chọn soạn phiếu cho: menu chuột phải biểu tượng
  desktop, Cài đặt (Control Panel), Thêm / gỡ chương trình. Số liệu chưa làm.
- Loại: thêm · Cỡ: vừa
- Trạng thái: xong (phần vẽ chờ phiếu `docs/phieu_panel/2026-11-29-cai-dat-them-go-menu-bieu-tuong.md`)

## Phạm vi
**Sẽ sửa**
- `src/data/input_core.h` (firmware): phím trong Start › Tất cả chương trình và thư mục như XP — `Scene.sub` /
  `fitem`, hành động mới `ACT_START_NAV` (mở / đóng Tất cả chương trình, dời hàng, mở / đóng thư mục).
- `src/main.cpp`: `inputScene()` điền `sub` / `fitem` (hàng đang sáng, cả do con trỏ), `applyClick` làm
  `ACT_START_NAV`.
- `test/test_logic/test_main.cpp`: test phím.
- `docs/phieu_panel/2026-11-29-cai-dat-them-go-menu-bieu-tuong.md` (mới): phiếu vẽ 3 phần.
- `docs/phieu_panel/2026-11-27-calculator.md`, `2026-11-27-task-manager.md`: phần còn thiếu đã có ở P-2026-11-29.33 →
  ghi "đã áp" đủ.
- `CLAUDE.md` (mục Start lists): phím.

**Cần kiểm tra** — `xp_start.cpp` `relight` (hàng sáng do phím vẽ lại như do chuột), `pointerTick` (chuột rời hàng thì
lấy lại quyền từ phím, như cột trái).

**Không đụng** — app (phím đã có đủ: mũi tên, Enter, Esc, Tab, Shift+Tab); `/api/*`; dữ liệu lưu.

## Giả định (theo XP thật)
- Cột trái: **→** hoặc **Enter** trên "Tất cả chương trình" → mở, sáng hàng đầu (Phụ kiện / Claude).
- Trong Tất cả chương trình: **↑ ↓** (Tab / Shift+Tab) dời hàng, vòng; **→** / **Enter** trên thư mục → mở, sáng mục
  của nó; **Enter** trên chương trình → mở; **←** / **Esc** → đóng Tất cả chương trình, về hàng "Tất cả chương trình".
- Trong thư mục: **Enter** / **→** → mở chương trình; **←** / **Esc** → đóng thư mục, hàng thư mục vẫn sáng.
- Esc chỉ đóng một cấp (XP); Esc ở cột trái vẫn đóng Start.

## Nhiệm vụ
- [x] 1. (101/101 native, RAM +8 B) Firmware phím Tất cả chương trình + thư mục — `input_core.h`, `main.cpp` · test: `test_start_keys` · xong khi:
  native qua, build RAM không tăng quá ~16 B.
- [x] 2. Phiếu vẽ panel: Thêm / gỡ chương trình (XP Add or Remove Programs: bật / tắt skill trên thiết bị, R-SK-1), Cài
  đặt (XP Control Panel: mở các cửa sổ đã có + cài đặt thiết bị), menu chuột phải biểu tượng desktop — `/panel-apply
  phieu` · xong khi: phiếu ghi `chờ thiết kế`, khối "Dán vào canvas" đưa bạn.
- [x] 3. Dọn trạng thái 2 phiếu cũ, `CLAUDE.md`.

## Kiểm tra cuối
pio test -e native · pio run -e nodemcuv2 (so RAM 46 892 B)
