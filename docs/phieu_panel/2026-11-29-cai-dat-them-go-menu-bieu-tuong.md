# Phiếu màn thiết bị: Thêm / gỡ chương trình, Cài đặt (Control Panel), menu chuột phải biểu tượng desktop

- Trạng thái: đã vẽ (P-2026-11-29.34) — chờ áp
- Đã vẽ: P-2026-11-29.34
- Ngày: 2026-11-29 · Nguồn: yêu cầu người dùng "làm tiếp chương trình XP còn thiếu" (kế hoạch
  `app/docs/tasks/2026-11-29-xp-con-thieu-dot-2.md`); người dùng 2026-11-28: tính năng mới phải dùng trọn, giống hệt
  Windows XP

## Dán vào canvas

**Kênh / màn:** (1) cửa sổ mới **Thêm hoặc gỡ chương trình** (Start › cột phải `Thêm / gỡ`); (2) cửa sổ mới **Cài đặt**
= XP Control Panel (Start › cột phải `Cài đặt`); (3) lớp vẽ đè mới: **menu chuột phải trên một biểu tượng desktop**.
Cả ba là cửa sổ / menu XP như các chương trình P-.28–.33 (khung `XP::window`, thanh tác vụ có nút của nó).

**Cần:**
1. **Thêm hoặc gỡ chương trình** (XP: Add or Remove Programs). Người nhìn thấy các gói chức năng (skill) của thiết bị —
   Agent (Claude, Codex, AI hôm nay, Xu hướng, Agents), Ảnh, Thời tiết, Đồng hồ, Giải trí (Dò mìn, Máy tính bỏ túi) — cái
   nào đang cài, và **gỡ / thêm ngay trên thiết bị bằng chuột / phím**. XP thật: cột trái các nút lớn (Thay đổi hoặc gỡ
   chương trình · Thêm chương trình mới · Thêm/gỡ thành phần Windows), giữa là danh sách, chọn một dòng thì dòng mở rộng có
   nút `Gỡ` / `Thay đổi`, "Cỡ" + "Dùng: thường xuyên"; hộp hỏi lại trước khi gỡ. Gỡ chương trình đang mở → cửa sổ của nó
   đóng; biểu tượng desktop / hàng Start / khay thời tiết theo đó mà mất / hiện.
2. **Cài đặt** (XP: Control Panel, dạng biểu tượng — Classic view hoặc Category view, bạn chọn). Mỗi biểu tượng mở một
   cửa sổ **đã có**: Hiển thị → Thuộc tính màn hình (P-.30), Ngày và giờ → Đồng hồ (P-.26.17/.22), Thêm hoặc gỡ chương
   trình → (1); cộng các cài đặt thiết bị chưa có cửa sổ (cần vẽ hộp riêng hoặc gộp): Chế độ đêm (tắt / mờ / đồng hồ /
   tối + giờ bắt đầu, kết thúc), Tự mờ khi rảnh, Đồng hồ 24 giờ, Thẻ duyệt giữ màn, Thẻ ban đêm. Nhấp đúp = mở (XP).
3. **Menu chuột phải biểu tượng desktop** (XP: chuột phải icon cũng chọn icon). Biểu tượng chương trình: **Mở** (đậm,
   = nhấp đúp) · — · Tạo lối tắt / Xoá / Đổi tên (mờ: desktop do thiết bị dựng) · — · Thuộc tính. Thùng rác: **Mở** ·
   Dọn sạch Thùng rác (mờ khi rỗng → hộp xác nhận như P-.32) · — · Thuộc tính. Máy tính / Ảnh nếu có trên desktop: Mở ·
   Khám phá.

**Trạng thái phải vẽ:**
- Thêm / gỡ: danh sách, một dòng đang chọn (mở rộng có nút Gỡ), hộp hỏi gỡ, trạng thái "skill cuối cùng không gỡ được"
  (nút Gỡ mờ), mục `Thêm chương trình mới` (danh sách skill chưa cài, nút Thêm); có mục dưới con trỏ (nút hot).
- Cài đặt: cửa sổ biểu tượng (một biểu tượng đang chọn), hộp / cửa sổ cài đặt đêm.
- Menu biểu tượng: trên một chương trình, trên Thùng rác đầy / rỗng, có mục sáng; vị trí sát mép phải / dưới.

**Luật phải theo:**
- R-SK-1: nhiều skill bật cùng lúc, **ít nhất một**; mặc định Agent + Thời tiết + Đồng hồ. Thiết bị lưu `skills_on`;
  app đọc lại `/api/state` `skills_on` (R-SK-2).
- Thiết bị là máy tính: thiết bị tự hiểu click / phím (input_core), app chỉ là chuột / bàn phím; mọi cửa sổ vẽ lại được
  từng vùng dưới con trỏ (repaint-safe); không vẽ ngoài y 0–213 trừ thanh tác vụ.
- Cửa sổ không đổi cỡ (nút □ tắt), không kéo.

**Dữ liệu từ firmware:** đã có `Settings::skillsOn` (CSV theo `Skill::kAll`: agent, photo, weather, clock, fun),
`XPCore::installedOf`, các cài đặt `nightMode`, `nightStartMin` / `nightEndMin`, `nightBright`, `idleDim`, `clock24h`, `pinApprovals`,
`agentNightShow` (`/api/settings`). Cần thêm: Prog mới (AddRemove, Control Panel), icon 32 / 16 cho từng skill và mỗi
biểu tượng Control Panel; menu kind `icon`.

**Chữ:** tiếng Việt như các cửa sổ trước — `Thêm hoặc gỡ chương trình`, `Gỡ`, `Thêm`, `Cài đặt`, tên skill như app
(Agent, Ảnh, Thời tiết, Đồng hồ, Giải trí). Đo khe 11 px JBMono (chữ dài như `Thêm hoặc gỡ chương trình` = tiêu đề cửa sổ,
có thể phải rút gọn).

**Dùng lại:** `XP::window`, `XP::pushButton`, `XP::tabs`, ListView Details (Thùng rác P-.32), hộp xác nhận (P-.32), menu XP
(`xp_menu`, P-.33 menu tệp), icon desktop / Start sẵn có (`desk_icons.h`, `start_icons.h`, `mines_icons.h`, `xp_icons.h`).

**Gợi ý (không bắt buộc):** Thêm / gỡ có thể theo bố cục XP thu nhỏ (thanh nút trái 40 px, danh sách bên phải); Cài đặt
dạng Classic view lưới biểu tượng 32 với nhãn dưới như Explorer › Máy tính.

**Máy đang có:** chưa có. Start › `Cài đặt` / `Thêm / gỡ` bấm không làm gì; chuột phải biểu tượng desktop chỉ chọn nó.

## Ghi chú phía code
- Chặn việc: kế hoạch `app/docs/tasks/2026-11-29-xp-con-thieu-dot-2.md` (phần vẽ); `input_core.h` `startClick`
  (`S_SETTINGS` / `S_ADDREMOVE` → chưa làm gì), `rightClick` trên icon (chỉ chọn).
- Start › `Số liệu` chưa phiếu (bạn chưa chọn).
