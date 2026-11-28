# Phiếu màn thiết bị: Hộp Giới thiệu (Trợ giúp › Giới thiệu …)

- Trạng thái: đã vẽ (P-2026-11-29.38) — chờ áp
- Đã vẽ: P-2026-11-29.38
- Ngày: 2026-11-29 · Nguồn: yêu cầu người dùng "làm tiếp chương trình XP còn thiếu" (bạn chọn: Hoàn thiện menu, Hộp
  Thuộc tính, Giới thiệu + Trợ giúp); người dùng 2026-11-28: tính năng mới phải dùng trọn, giống hệt Windows XP

## Dán vào canvas

**Kênh / màn:** hộp *About Windows* của XP (`Giới thiệu Windows`), mở từ mục cuối menu **Trợ giúp** của mọi chương trình
có thanh menu (Explorer, Máy tính bỏ túi, Trình quản lý tác vụ, Ghi chú, Xếp bài, Dò mìn — phiếu menu thả cùng đợt). XP
dùng chung một hộp (ShellAbout): biểu ngữ Windows XP trên cùng, tên chương trình, phiên bản, bản quyền, "Bộ nhớ vật lý
dùng được cho Windows: … KB", nút OK.

**Cần:** người dùng xem được máy đang chạy firmware nào và còn bao nhiêu bộ nhớ, từ chính chương trình đang mở — như XP.
Đề xuất nội dung (phiên vẽ chốt):
- tiêu đề `Giới thiệu <chương trình>` (vd `Giới thiệu Máy tính bỏ túi`);
- biểu ngữ trên cùng (logo cờ XP + `glimmer` / `Windows XP` — chọn tên không giả mạo thương hiệu thật; gợi ý cờ 4 màu
  đã có `XP::drawFlag` + chữ `glimmer`);
- icon 32 của chương trình + tên chương trình;
- `Phiên bản 0.23.0` (firmware), `máy glimmer-5769` (host), `ESP8266 · 160 MHz`;
- `Bộ nhớ trống: 24 KB / 80 KB`, `Bộ nhớ flash: … KB trống`;
- nút OK (Enter / Esc đóng).

**Trạng thái phải vẽ:** hộp mở trên một cửa sổ (vd Máy tính bỏ túi), OK dưới con trỏ (hot).

**Luật phải theo:**
- Thiết bị là máy tính; hộp là hộp thoại của cửa sổ (không thêm nút thanh tác vụ — XP có, nhưng hộp nhỏ; phiên vẽ chốt).
- Vẽ lại từng vùng: đóng hộp chỉ vẽ lại phần bị che; không chạy hiệu ứng.
- Không ghi tên / logo thương hiệu thật (Microsoft) như thể là thật — dùng `glimmer`.

**Dữ liệu từ firmware:** có: `FW_VERSION`, `deviceHost()`, heap trống / lớn nhất (`/api/state` `heap`, `maxblk`), flash trống
(`Photos::fsFree/fsTotal`), thời gian chạy (`uptime`). Không cần dữ liệu mới.

**Chữ:** `Giới thiệu <tên>`, `Phiên bản`, `Bộ nhớ trống:`, `OK`.

**Dùng lại:** khung hộp xác nhận (P-2026-11-28.32), `XP::drawFlag`, icon 32 chương trình, nút XP.

**Máy đang có:** chưa có; menu Trợ giúp chưa mở (phiếu menu thả).

## Ghi chú phía code
- Phiếu cùng đợt: `2026-11-29-menu-tha-thanh-menu.md`, `2026-11-29-hop-thuoc-tinh.md`.
