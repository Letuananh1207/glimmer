# glimmer — ứng dụng Android

Ứng dụng đi kèm màn hình glimmer (GeekMagic SmallTV-Ultra chạy firmware này):
cài Wi-Fi cho thiết bị, xem mức dùng Claude và bảng project, chỉnh cài đặt,
cập nhật firmware và sao lưu cấu hình. Giao diện tiếng Việt, cùng bảng màu và
linh vật Clawd như trên màn hình.

## Chức năng

| Màn | Làm gì |
|---|---|
| **Kết nối** | Tự tìm thiết bị: địa chỉ lần trước → NSD/mDNS (`_http._tcp` "glimmer") → `glimmer.local` → `192.168.4.1` (khi điện thoại đang ở glimmer-setup). Hoặc nhập IP + API token. |
| **Điều khiển** | App là chuột, bàn phím và nút nguồn của thiết bị (thiết bị là máy tính XP); độ sáng, chế độ đêm; thẻ agent đang giữ màn. Tự làm mới mỗi 5 s khi app đang mở. Chỉ dùng Claude (bỏ Codex 2026-11-29); không còn bật / tắt skill — mọi chức năng luôn có; màn Số liệu và tab Skill bỏ 2026-11-29. |
| **Kho** | Điện thoại là bộ nhớ của máy (2026-11-29.19): **Ảnh** (Kho ảnh — thêm / xoá, 8 ảnh mới nhất giữ trên máy) và **Video** (Kho video cho Windows Media Player — thêm một video hoặc **cả thư mục**, phát trên máy, xoá). Nhớ mục đang chọn. |
| **Cài đặt** | Độ sáng, tự giảm sáng, số lớn (tuần/phiên), ban đêm, khóa Claude, tần suất tải, tên, các tùy chọn agent, API token. Chỉ gửi những mục đã đổi. |
| **Thiết bị** | Thông tin; **đổi Wi-Fi**; khởi động lại; **cập nhật firmware** (giữ cấu hình); **cập nhật đầy đủ** (firmware + font/giao diện web: tự sao lưu → nạp → khôi phục qua glimmer-setup); **sao lưu / khôi phục cấu hình**. |

Cài Wi-Fi khi thiết bị đang hiện **KẾT NỐI WI-FI · glimmer-setup**: app vào
mạng đó *chỉ cho riêng app* (Android hỏi xác nhận một lần, các app khác vẫn
dùng Wi-Fi bình thường), gửi tên + mật khẩu Wi-Fi, rồi tìm lại thiết bị trên
mạng mới. Thiết bị chỉ dùng Wi-Fi 2,4 GHz và không vào được mạng phải đăng
nhập qua trang web.

Bản cập nhật lấy từ bản phát hành `latest` mà CI đăng lên repo
`Letuananh1207/glimmer` (đổi được trong mã: `Store.repo`).

## Build

```bash
cd app
flutter pub get
flutter build apk --release     # → build/app/outputs/flutter-apk/app-release.apk
flutter test                    # test logic
GLIMMER_LIVE=http://<ip> flutter test test/device_live_test.dart   # với thiết bị thật
```

APK được ký bằng khóa debug (đủ để cài thẳng lên điện thoại). Muốn đưa lên
Play Store thì cần tạo khóa ký riêng.

## API thiết bị dùng tới

`GET /api/state` (có `claude_usage`, `projects`, `time`, `weather`, `photos` = số
ảnh, `wallpaper` = có hình nền riêng, `paused`, `screen_on`, `slide_ms`, `slide_left_ms`), `GET/POST
/api/settings`, `GET /api/export`, `POST /api/import`, `POST /api/reboot`,
`POST /api/refresh`, `POST /api/channel`, `GET /push`, `POST /push/clear`,
`POST /update` (multipart `firmware` / `filesystem`). Token (nếu đặt) gửi qua
`Authorization: Bearer …`.

Ảnh: `GET /api/photos` → `{photos: [{name, size}], free, total, max_count: 8, max_bytes: 40960,
reserve: 65536, side: 188}`; `POST /api/photos` multipart, trường `photo` = JPEG **baseline** đúng **188×188**,
≤ 40 KB (app cắt vuông + thu nhỏ trước khi gửi) → 200 `{ok, name, count}`; lỗi `{error}` với mã `full` / `too_big`
(413), `no_space` (507), `not_jpeg` / `progressive` / `bad_size` / `truncated` / `empty` / `field` (400), `fs` (500);
`DELETE /api/photos?name=p3.jpg` → `{ok, count}` / 404. Upload và xoá cần token (nếu đặt).

Điều khiển — **thiết bị là máy tính** (kế hoạch `docs/tasks/2026-11-28-thiet-bi-la-may-tinh.md`, R-DK-30…33): app
chỉ là chuột, bàn phím, nút nguồn. Gửi qua **UDP** tới cổng `/api/state` `cursor.port` (4210):
- Chuột: `'G' 'C' 2 nút seqHi seqLo x y` (nút bit 0 trái, bit 1 phải; x, y 0…239), ~30 gói / s khi rê; nhấn / nhả
  gửi 3 bản cùng seq.
- Phím: `'G' 'K' 1 seqHi seqLo mods key` (mods 1 Ctrl · 2 Alt · 4 Shift; key 1 Tab · 2 Enter · 3 Esc · 4 ↑ · 5 ↓ · 6 ← ·
  7 → · 8 F4 · 9 Delete · 10 Backspace · 11 Windows), 3 bản cùng seq. Ví dụ Alt+Tab = (2, 1), Ctrl+Alt+Del = (3, 9),
  Shift+Tab = (4, 1).
- Thiết bị tự tính click / phím làm gì (Start, menu chuột phải, cửa sổ, Explorer…) như Windows XP. `/api/state`
  `input {mouse: 2, stage: 5}` — thiếu hoặc `stage` < 5 → app khoá chuột / phím / nguồn và báo cập nhật firmware
  (R-DK-21). `menu` = menu đang mở (`desktop` / `window` / `taskbar` / `start` / `turnoff` / `alttab` / `file` +
  `menu_place`), `power` = `on` / `shutting` / `off` / `booting`.
- Nguồn: `POST /api/power {"on":bool}` / `{"restart":true}`; độ sáng, chế độ đêm: `POST /api/settings`.

Các lệnh HTTP dưới đây **app không còn gửi** (từ đợt 6, 2026-11-29); thiết bị vẫn trả lời (script, MCP, test). Cần token
nếu đặt; firmware cũ thiếu → `400 unknown action` / 404:
- `POST /api/channel {"name":"Claude"}` (thêm `"zoom":"min"` khi app bấm `_`: máy cho thanh tiêu đề bay xuống nút, panel
  P-2026-11-26.16) | `{"action":"next"}` | `{"action":"prev"}` → `{ok, active, paused}`;
  tên lạ → 404, action lạ → 400.
- `POST /api/channel {"action":"pause"}` / `{"action":"resume"}` → `{ok, active, paused}`: vẫn trả lời nhưng từ panel
  P-2026-11-26.14 thiết bị **không xoay kênh** nữa (app vẫn dùng `paused` có mặt để biết firmware nhận chạm).
- `POST /api/windows {"open":[…],"top":…|null,"min":[…],"sel":…|null}` → `{ok}` (panel P-2026-11-26.14): danh sách cửa sổ
  app đang giữ (R-DK-7), cả danh sách mỗi lần; tên như `/api/channel`, tên lạ bỏ qua; RAM. Thanh tác vụ máy = các cửa sổ
  này (4 nút cuối), `sel` = biểu tượng desktop đang chọn. `/api/channel {name}` của một chương trình chưa có trong danh
  sách → máy tự thêm.
- `POST /api/menu {"kind":"desktop"|"window"|"none","x","y","minimized"}` → `{ok}` (R-DK-11): vẽ / đóng menu chuột phải
  (góc trên trái, máy giữ trong y ≤ 213); `409` khi màn không có menu (đêm, thẻ). Menu mở bằng lệnh này thì người gọi
  chọn mục rồi gửi lệnh; menu thiết bị tự mở (chuột phải) thì thiết bị tự làm theo mục. Mọi `/api/channel` đóng menu.
- `/api/balloon` **bỏ** từ firmware P-2026-11-26.21 (không còn bong bóng thời tiết); `/api/state.balloon` vẫn báo `false`
  để app biết firmware có biểu tượng thời tiết ở khay (R-DK-13: chạm khay → mở cửa sổ Thời tiết).
- `POST /api/menu {"kind":"start","all":bool}` (R-DK-15, firmware P-2026-11-26.20): thiết bị vẽ Start menu XP (all = Tất
  cả chương trình mở), nút start lún; `{"kind":"none"}` đóng. `/api/state.menu` = `start`.
- `POST /api/clock {"tab","year","month","day","list":"none"|"month"|"zone","top","sync"}` → `{ok}` (R-DK-16, firmware
  P-2026-11-26.22): cửa sổ Ngày và Giờ như app chạm (RAM); `sync: true` = đồng bộ giờ lại ngay. `/api/state`: `clock {…}`,
  `ntp_last` / `ntp_next` (epoch, 0 = chưa đồng bộ). Đổi múi giờ: `tzMinutes` qua `/api/settings` như cũ.
- `POST /api/screen {"on":false|true}` → `{ok, screen_on}`. Tắt / bật đèn nền ngay, không theo giờ đêm, RAM. Thẻ urgent /
  cần duyệt / câu hỏi / lỗi của người dùng vẫn làm sáng màn lúc nó giữ màn; `screen_on` vẫn là `false` (lệnh của app).
- `/api/state`: `paused` (bool), `screen_on` (bool), `windows {open, top, min, sel}` + `menu` (`desktop` / `window` /
  `none`) khi firmware có P-2026-11-26.14; `slide_ms` / `slide_left_ms` luôn `0` (không xoay).
- Bỏ một thẻ: `POST /push/clear {"id":"…"}` → `{cleared: 1|0}` (như MCP `clear_card`); id lấy từ `GET /push`.

Hình nền desktop (màn đầu, P-2026-11-26.12): `GET /api/wallpaper` → `{set, size, w: 240, h: 214, max_bytes: 40960, free,
reserve}`; `POST /api/wallpaper` multipart, trường `wallpaper` = JPEG **baseline** đúng **240×214**, ≤ 40 KB → 200
`{ok, size}`; lỗi `{error}`: `too_big` (413), `no_space` (507), `not_jpeg` / `progressive` / `bad_size` / `truncated` /
`empty` / `field` (400), `fs` (500); `DELETE /api/wallpaper` → `{ok}` / 404 (đang dùng nền mặc định). Cần token (nếu đặt).
