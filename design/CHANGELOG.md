# Nhật ký thay đổi thiết kế — app glimmer

Mỗi mục có mã `YYYY-MM-DD.N` (N tăng liên tục). Mục mới nhất ở trên cùng. "Việc cần làm trong code" chỉ ghi tên màn /
widget và việc cần làm — không ghi đường dẫn file hay cách code. Phía code ghi mục đã áp ở `app/.design_sync.json`.

---

## 2026-11-29.19 — Tab Kho: Ảnh và Video trên điện thoại, thêm cả thư mục video

- **Kho · `LibraryScreen`** (màn mới, tab 2 của thanh dưới; `source/Library.dc.html`, `screen_specs.md` §12; ảnh `Library*.png`,
  14 ảnh):
  - Thanh dưới thành Điều khiển · **Kho** · Cài đặt · Thiết bị (`navLibrary`, `icons/nav-library.svg`). Đầu màn "Kho" + dòng
    phụ; thanh chọn **Ảnh · Video** (số mục bên cạnh, vạch mint / lilac).
  - **Ảnh** = Kho ảnh đã chốt (2026-11-28.11), bỏ nút "Hiện Ảnh trên thiết bị".
  - **Video** = Kho video đã chốt (2026-11-29.17) + nút **"Thêm cả thư mục"** cạnh "+ Thêm video": hộp tiến độ "Tập 3/13 · 18% cả
    thư mục", tệp đang làm + % tách khung, Huỷ (giữ tập đã xong); xong mà có tệp bị bỏ → thẻ amber "Đã thêm 11 tập · bỏ qua 2 tệp"
    + danh sách tên — lý do.
  - Trạng thái: ảnh / video trống, 5 và 16 video, đang thêm một video, lỗi định dạng / hết chỗ, đang phát (thanh trình phát ngay
    trên thanh dưới), **chưa nối máy** (thẻ coral, ▶ mờ, "Tìm thiết bị"), firmware cũ, hỏi trước khi xoá.
- **Màn bỏ** (theo 2026-11-29: không còn gói chức năng): Skill (§6) và Số liệu (§2) — đặc tả giữ làm lịch sử, ghi "Màn bỏ" ở đầu
  mục; Kho video §11 thành mục con Video của Kho. Trên canvas các hàng cũ có ghi chú xám "Cũ".
- **Chuỗi**: 23 khoá mới (`navLibrary`, `library…`, `videoAddFolder`, `videoFolder…`, `videoSkip…`, `videoExtracting`,
  `videoNoDevice…`, `videoStatusNoDevice`). `navSkills` ghi bỏ. Token không đổi.
- Phiếu: `app/docs/phieu_thiet_ke/2026-11-29-tab-kho.md`
- Không cần firmware mới (`/api/state` `media`, `photo_source`, `POST /api/media {play}`, `/api/photos/source` đã có).

**Việc cần làm trong code:**
- Thanh dưới: tab 2 = Kho thay Skill; `NowPlayingBar` ngay trên thanh dưới ở mọi tab khi máy phát.
- `LibraryScreen`: thanh chọn Ảnh · Video (nhớ mục đang chọn), lắp lại khối Kho ảnh và Kho video đã có (bỏ nút Hiện Ảnh trên thiết bị).
- Thêm cả thư mục: bộ chọn thư mục của Android, lấy video theo tên tự nhiên, chép + tách khung lần lượt; hộp tiến độ (tập i/n, %
  chung, tệp đang làm), Huỷ giữ tập đã xong; thẻ tệp bị bỏ với lý do; hết chỗ giữa chừng → dừng, phần còn lại vào danh sách bỏ.
- Chưa nối máy → thẻ coral + ▶ mờ (thêm / xoá vẫn được); "Tìm thiết bị" → Kết nối.

## 2026-11-29.18 — Kho video thuộc gói Giải trí: bỏ dòng Video ở màn Skill

- **Skill · `SkillsScreen`** (`source/Skills.dc.html`, `screen_specs.md` §6; ảnh `Skills*.png`): bỏ dòng **Video** thêm ở
  2026-11-29.17 — source và ảnh về như trước. Chuỗi `skillVideoDesc` bỏ.
- **Kho video · tab Video** (`screen_specs.md` §2, §11): tab Video hiện khi gói **Giải trí** bật (Media Player trên máy thuộc
  Giải trí), không có gói `video` riêng. `skillVideoName` chỉ còn là nhãn tab; token `skillVideo*` giữ cho tab / Kho video.
- Khớp luật đã chốt R-VD-1 (`app/docs/testing/gui_thiet_ke_2026-11-29.md`): thiết kế giờ ghi đúng như app làm.

**Việc cần làm trong code:**
- Không có việc mới — app đã làm theo R-VD-1. Có thể xoá chuỗi `skillVideoDesc` nếu không còn dùng, và dòng 2026-11-29.17 trong
  danh sách "thiết kế ghi khác app".

## 2026-11-29.17 — Kho video: điện thoại là bộ nhớ và loa cho Windows Media Player trên máy

- **Kho video · tab Video của `DashboardScreen`** (màn mới; `source/Video.dc.html`, `screen_specs.md` §11; ảnh `Video*.png`, 13 ảnh):
  - Tab **Video** ngay sau Ảnh khi skill Video bật (5 tab → chữ 11, lưới 5 cột). Thẻ KHO VIDEO: dòng trạng thái (chỗ trống /
    máy đang phát / tạm dừng / firmware cũ), nút "+ Thêm video", mỗi video một dòng: hình nhỏ 96×72 + thời lượng, tên, dung
    lượng, nút ▶ phát trên máy, nút xoá.
  - Trạng thái: trống, đang chép vào kho (%, Huỷ), lỗi "Video này không mở được", lỗi "Điện thoại hết chỗ", hỏi trước khi xoá
    (chỉ xoá bản trong kho).
  - **Thanh trình phát** dính đáy khi máy đang phát (cũng trên thanh điều hướng dưới ở các tab chính): đang phát / tạm dừng /
    đang đệm / máy mất kết nối (tiếng dừng, Thử lại). Chạm → **trình phát mở rộng**: hình đang gửi sang máy, tua, lùi / tới
    10 s, âm lượng, Dừng phát.
  - App ở nền → **thông báo trình phát** cố định của Android (lùi / tạm dừng / tới / dừng, tiến độ).
  - Firmware chưa có `media` → thẻ amber "Máy cần cập nhật để xem video" + Cập nhật → Thiết bị; nút ▶ mờ, kho vẫn dùng được.
- **Skill · `SkillsScreen`** (§6; ảnh `Skills*.png` trừ `SkillsLegacy`): dòng **Video** (mặc định tắt) cuối danh sách, icon
  `icons/dock-video.svg`.
- **Token**: `skillVideo` (= lilac, trùng `skillMusic` — Nhạc chưa có gói; đổi nếu Nhạc làm thật), `skillVideoTint`,
  `skillVideoWash`. **Chuỗi**: 45 khoá mới (`skillVideo…`, `video…`).
- Phiếu: `app/docs/phieu_thiet_ke/2026-11-29-kho-video.md` (đi cùng `docs/phieu_panel/2026-11-29-windows-media-player.md`, panel P-2026-11-29.46)
- Đổi luật: skill / gói mới `video`, mặc định tắt (R-SK-1: thêm video vào danh sách mặc định tắt, như photo / fun); kho video
  theo cách R-AK (app là bộ nhớ, thiết bị không giữ video, không giới hạn số video — chỉ chỗ trống điện thoại) — phía code chốt
  mã R-…
- Cần firmware: `/api/state` `media {state, title, pos, dur}` (có = firmware có Windows Media Player); nhận nguồn video của app
  (host / port / key như nguồn ảnh) và lấy khung JPEG 160×120 (`/v/<key>/list`, `/v/<key>/frame`); lệnh phát / tạm dừng / tua /
  âm lượng / dừng từ cửa sổ trên máy gửi về app; `skills_on` nhận `video`.

**Việc cần làm trong code:**
- Kho video (tab Video): chép video chọn từ thư viện vào kho của app (tiến độ, huỷ), hình nhỏ ở giây thứ 1, thời lượng, dung
  lượng; từ chối định dạng không giải mã được / thiếu chỗ bằng thẻ báo; xoá có hỏi (chỉ bản trong kho).
- Phát trên máy: giải mã trên điện thoại thành chuỗi JPEG 160×120 ~10 hình/giây phục vụ cho máy, tiếng ra loa điện thoại, hình
  theo tiếng; nhận lệnh từ máy (phát / tua / âm lượng) và gửi lệnh từ app.
- `NowPlayingBar` (tab Video + trên thanh điều hướng dưới), `PlayerSheet`, thông báo trình phát Android khi ở nền; đệm / mất máy.
- `SkillsScreen`: dòng Video; tab Video chỉ khi skill bật; firmware cũ → nút ▶ mờ + thẻ cập nhật.

## 2026-11-29.16 — Gõ chữ vào máy bằng bàn phím điện thoại

- **Điều khiển · `KeyPad`** (`source/Control.dc.html`, `screen_specs.md` §8; ảnh `Control*.png`, 2 ảnh mới):
  - Phím "Chữ · sắp có" thành phím **Bàn phím**: chạm mở bàn phím của điện thoại, gõ chữ (có dấu) gửi xuống ô đang mở trên
    máy (Chạy..., Tìm kiếm…); chạm lại / Xong để đóng.
  - Khi gõ: dải `TypingStrip` trên bàn phím điện thoại — "Gõ chữ vào ô đang mở trên máy", nút Xong, ô "ĐÃ GỬI" hiện chữ vừa gửi.
  - Máy chưa hiểu chữ: phím mờ "cần cập nhật".
  - Hiện app: phím mờ "sắp có".
- **Chuỗi**: 8 khoá mới `keyKeyboard…`; `keyText`, `keyTextSoon` thôi dùng.
- Phiếu: `app/docs/phieu_thiet_ke/2026-11-29-ban-phim-chu.md`
- Cần firmware: gói tin chữ (UTF-8, gửi 3 lần cùng seq như phím, vd `'G' 'T' 1 seq len bytes`) và một mức `input.stage` mới
  trong `/api/state` để app biết thiết bị hiểu chữ (phiếu màn thiết bị `docs/phieu_panel/2026-11-29-chay-va-tim-kiem.md`).

**Việc cần làm trong code:**
- `KeyPad`: phím Bàn phím mở / đóng bàn phím hệ thống (ô nhập ẩn); mỗi ký tự gửi ngay; Enter / Backspace / Esc vẫn đi như phím
  điều khiển; khoá + "cần cập nhật" khi thiết bị chưa báo hiểu chữ.
- `TypingStrip`: dải gợi ý + Xong + ô chữ đã gửi (giữ phần cuối) phía trên bàn phím điện thoại.

## 2026-11-29.15 — Bàn phím điều khiển thêm Ctrl+Alt+Del, Shift+Tab, Backspace, Delete

- **Điều khiển · `KeyPad`** (`source/Control.dc.html`, `screen_specs.md` §8; ảnh `Control*.png`, 2 ảnh mới):
  - Hàng phím thứ 4 dưới hàng mũi tên: Ctrl+Alt+Del · Shift+Tab · Backspace (icon ⌫) · Delete, cùng kiểu phím vật lý.
  - Bàn rê thấp đi 60 ở mọi trạng thái để màn vẫn 844.
  - Trạng thái mới: đang bấm Ctrl+Alt+Del; firmware chưa có Trình quản lý tác vụ / Explorer → ba phím XP mờ.
  - Hiện app: bàn phím 3 hàng, không có 4 phím này.
- **Chuỗi**: 8 khoá mới `keyCtrlAltDel`, `keyShiftTab`, `keyBackspace`, `keyDelete` + `…A11y`.
- Phiếu: `app/docs/phieu_thiet_ke/2026-11-28-phim-xp-con-thieu.md`
- Không cần firmware mới (`taskmgr`, `explorer`, `alttab` đã có).

**Việc cần làm trong code:**
- `KeyPad`: thêm hàng 4 như trên; Ctrl+Alt+Del mở / đưa lên Trình quản lý tác vụ; Delete = hỏi xoá trong Explorer / Thùng rác,
  Kết thúc tác vụ trong Trình quản lý tác vụ; Backspace = Explorer lên một cấp; Shift+Tab = lùi một ô trong Alt+Tab, mục trên
  trong menu. Khoá Ctrl+Alt+Del / Backspace / Delete khi firmware không có `taskmgr` / `explorer`.
- `ControlScreen`: bàn rê thấp đi 60 (280 → 220, các trạng thái có thanh báo cũng −60).

## 2026-11-28.14 — Màn Skill: bỏ chữ cũ về dock và xoay tab

- **Skill · `SkillsScreen`** (`source/Skills.dc.html`, `screen_specs.md` §6; ảnh `Skills*.png` chụp lại):
  - `skillsSubtitle`: "Mỗi skill bật là một tab trên dock thiết bị." → "Mỗi skill bật là một chương trình trên máy."
  - `skillsOrderNote`: "Thiết bị xoay các tab theo thứ tự trên…" → "Mỗi skill bật thêm chương trình vào desktop và Start của
    thiết bị. Thẻ cần duyệt vẫn chen ngang mọi màn." (thiết bị không còn dock / tự xoay từ P-2026-11-26.14).
  - Bố cục, số đo không đổi.

**Việc cần làm trong code:**
- `SkillsScreen`: lấy chữ mới của hai khoá trên.

## 2026-11-28.13 — Skill Giải trí (Dò mìn) bật / tắt được trên màn Skill

- **Skill · `SkillsScreen`** (`source/Skills.dc.html`, `screen_specs.md` §6; ảnh `Skills*.png`, 4 ảnh mới `SkillsFun*.png`):
  - Hàng `SkillRow` Giải trí cuối danh sách, mặc định tắt, icon quả mìn pixel `icons/dock-fun.svg` (màu `skillFun` khi bật),
    mô tả "Dò mìn, chơi bằng app". Bỏ chip "Giải trí" khỏi "Sắp có".
  - Trạng thái: tắt, bật, đang gửi, cần firmware mới (không có `fun` trong `skills`), skill cuối còn bật (công tắc khoá).
  - Hiện app: hàng dùng icon tay cầm Material của chip cũ.
- **Chuỗi**: `skillFunDesc` đổi chữ; còn lại dùng khoá có sẵn (`skillsSending`, `skillsNeedFirmware`, `skillsUpdateFirmware`,
  `skillsLastOne`). Token không đổi (`skillFun` = amber, trùng Đồng hồ — giữ).
- Phiếu: `app/docs/phieu_thiet_ke/2026-11-27-skill-giai-tri.md`
- Không cần firmware mới: `skills` có `fun` khi firmware có Dò mìn (P-2026-11-27.25).

**Việc cần làm trong code:**
- `SkillRow` Giải trí: icon `dock-fun.svg` (thay icon chip `videogame_asset`), mô tả mới; bật / tắt / đang gửi / khoá khi là skill
  cuối như các hàng khác; thiết bị không báo `fun` → kiểu "Cần firmware mới" + nút Cập nhật.

## 2026-11-28.12 — Quét mã QR trên màn thiết bị để cài Wi-Fi

- **Quét mã · `WifiScanScreen`** (màn mới; `source/WifiScan.dc.html`, `screen_specs.md` §10; ảnh `WifiScan*.png`, 4 trạng thái):
  - Camera toàn màn, khung ngắm 240 giữa, bảng dưới có ảnh nhỏ màn cài Wi-Fi thật của thiết bị (`images/panel-setup-qr.png`) +
    hướng dẫn + "Không có mã? Nhập tay".
  - Đọc được mã glimmer-setup → khung mint, rung nhẹ, tự đóng sang Cài Wi-Fi đúng bước. Mã lạ → báo coral, không làm gì
    (R-WF-4), "Quét lại". Chưa có quyền camera → xin quyền / mở cài đặt điện thoại.
- **Cài Wi-Fi · `WifiSetupScreen`** (`screen_specs.md` §5; mọi ảnh `WifiSetup*.png`):
  - `form`: nút lớn "Quét mã trên màn thiết bị" ở đầu, vạch "HOẶC NHẬP TAY", nút "Mật khẩu đã nhớ (n)" dưới cùng. Khung 900.
  - Mới `password` (chỉ hỏi mật khẩu, tên mạng chỉ đọc + "Đổi mạng", ghi chú app sẽ nhớ), `formScanned` (điện thoại không ở Wi-Fi
    nào → form đầy đủ), `saved` (bảng mật khẩu đã nhớ, nút Quên), `forget` (hỏi trước khi quên) — R-WF-5.
  - Mạng đã nhớ mật khẩu → quét xong vào thẳng `working`. Chữ `working` / `done` / `failed` cập nhật.
- **Kết nối** (§1): nút thứ ba → "Quét mã QR trên màn thiết bị" (icon qr) mở màn Quét mã. **Điều khiển** (§8): nút trên thanh báo
  glimmer-setup → "Quét mã trên màn". Ảnh `Connect*.png`, `ControlSetup.png` chụp lại.
- **Chuỗi**: 32 khoá mới (`wifiScan…`, `wifiSaved…`, `wifiForget…`, `wifiPassFor`…), đổi chữ `connectNewDevice`,
  `controlSetupAction`, `wifiStepJoinApDetail`, `wifiDoneDetail`, `wifiNotFound`. Token không đổi.
- Phiếu: `app/docs/phieu_thiet_ke/2026-11-28-quet-qr-cai-wifi.md`
- Không cần firmware mới: mã QR do firmware vẽ (panel P-2026-11-28.26, `WIFI:T:nopass;S:glimmer-setup;;`).

**Việc cần làm trong code:**
- `WifiScanScreen` (mới): camera + khung ngắm, đọc mã theo R-WF-4 (`scanned()`); đọc được → rung, đóng, vào bước `working` /
  `password` / `formScanned` theo mạng điện thoại và kho mật khẩu; mã lạ → báo, quét lại; không có quyền camera → xin quyền /
  mở cài đặt.
- `WifiSetupScreen`: nút quét ở đầu `form`; bước `password` (chỉ ô mật khẩu, tên mạng chỉ đọc + Đổi mạng); `formScanned`; bảng
  mật khẩu đã nhớ + hộp thoại quên (`rememberedNetworks`, `forgetPassword()`).
- `ConnectScreen`, `ControlScreen` (thanh báo setup): nút mới mở màn Quét mã.

## 2026-11-28.11 — Kho ảnh: ảnh nằm trên điện thoại, thiết bị giữ 8 ảnh mới nhất

- **Số liệu · tab Ảnh · `DashboardScreen`** (`source/Dashboard.dc.html`, `screen_specs.md` §2; ảnh `DashboardLibrary*.png`,
  10 trạng thái):
  - Firmware có `photo_source` → tab Ảnh thành **Kho ảnh**: thẻ `KHO ẢNH` + meta "23 ảnh · 8 trên máy"; dòng nguồn ảnh
    (`PhotoSourceStatus`): chấm mint "Thiết bị đang lấy ảnh từ điện thoại · đang chiếu 5/23" hoặc chấm xám "Thiết bị chỉ chiếu
    8 ảnh đã giữ" + lý do.
  - Lưới: ô "+ Thêm ảnh" đầu tiên, rồi ảnh mới nhất trước. 8 ảnh mới nhất có dấu màn hình nhỏ mint (không bấm, không ghim);
    ảnh đang chiếu có viền mint + nhãn ĐANG CHIẾU. Bấm ảnh → "Xoá ảnh khỏi kho?".
  - Trạng thái: 5 ảnh, 8 ảnh, 23 ảnh, trống, thiết bị chỉ chiếu bộ đệm, đang thêm, thêm lỗi, hỏi xoá, đang xoá, xoá lỗi.
  - Ghi chú dưới thẻ đổi: "8 ảnh mới nhất được giữ trên thiết bị…" (bỏ câu cập nhật đầy đủ xoá ảnh).
  - Firmware không có `photo_source`: tab Ảnh giữ nguyên các trạng thái `photo*` (R-AK-5).
- **Cắt ảnh · `PhotoCropScreen`** (`screen_specs.md` §7): firmware có kho → nút "Thêm vào kho", về tab Ảnh ngay; chưa vẽ lại
  artboard, ảnh `PhotoCrop*.png` giữ nguyên.
- **Chuỗi**: 23 khoá mới `photoLibrary…`, `photoSource…`, `photoCropAddToLibrary`. Token không đổi (mint = `skillPhoto`).
- Phiếu: `app/docs/phieu_thiet_ke/2026-11-27-kho-anh.md`
- Không cần firmware mới: dùng `photo_source {state, index, count}` đã có.

**Việc cần làm trong code:**
- Tab Ảnh: chọn giao diện theo firmware (có `photo_source` → Kho ảnh, không → như cũ). Kho: lưới mới nhất trước, ô thêm đầu,
  dấu "trên máy" cho 8 ảnh mới nhất của kho (R-AK-3), dòng nguồn ảnh theo `photo_source.state`, ảnh đang chiếu từ
  `photo_source.index` (thứ tự thêm, cũ trước) khi `online`.
- Thêm ảnh: "Thêm vào kho" ở Cắt ảnh → về tab Ảnh, ô mới hiện đang thêm; thiết bị không nhận bản đệm → ảnh không vào kho,
  thanh báo + thử lại với vùng cắt đã giữ.
- Xoá: hỏi "Xoá ảnh khỏi kho?" → xoá khỏi kho (và bản đệm trên thiết bị nếu có); lỗi → thanh báo, ảnh còn trong kho.
- `LibraryTile`, `PhotoSourceStatus`: widget mới theo `components.md`.

## 2026-11-27.10 — Màn Điều khiển: app là chuột, bàn phím, nút nguồn; bỏ ô màn trên app

- **Điều khiển · `ControlScreen`** (`source/Control.dc.html`, `screen_specs.md` §8; ảnh 14 `Control*.png`, mới `ControlDragging.png`,
  `ControlKeyAlt.png`, `ControlClickRight.png`, `ControlPoweringOff.png`, `ControlOff.png`, `ControlPoweringOn.png`; bỏ `ControlOpened`,
  `ControlTwoOpen`, `ControlMinimized`, `ControlClosed`, `ControlInstalled`, `ControlStart`, `ControlAllPrograms`, `ControlScreenOff` và mọi
  `source/DeviceXP*.dc.html`):
  - Bỏ ô màn (`TouchMirror`) và mọi thứ vẽ màn XP trên app; bỏ `StartMenuSheet` / `AllProgramsSheet` (Start mở trên thiết bị bằng
    phím Windows hoặc click nút start trên màn thật); bỏ nút tròn "Tắt màn" (trùng nút nguồn).
  - `Trackpad` 280 cao + `MouseButtons` Trái / Phải liền dưới (như touchpad laptop); `KeyPad` phím vật lý: Windows, Alt+Tab, Alt+F4
    (phím có sẵn, một chạm), Esc, Tab, Enter, Chữ (mờ, sắp có), 4 mũi tên; `PowerButton` ⏻ góc trên. Hàng cuối: độ sáng + đêm + Số liệu.
  - Trạng thái nguồn: đang tắt / đã tắt (bàn rê thành nút "Bật máy" to) / đang khởi động; thẻ agent, đêm, độ sáng, lỗi lệnh,
    firmware chưa có chuột, glimmer-setup, mất kết nối. Rung nhẹ khi click / bấm phím.
- **Token:** mới `trackpadTop/Bottom`, `keyFaceTop/Bottom`, `keyEdge`, `keyPressed`; size `trackpad` 280, `mouseButton` 60, `key` 52,
  `powerButton` 48, `controlSquare` 52; radius `trackpad` 20, `key` 10. **Bỏ** `deviceShellTop/Bottom`, `screenOff`, `xpStartTop/Bottom`,
  `xpSelect`, size `deviceShell` / `deviceScreen` / `deviceScale`, radius `deviceShell`. **Chuỗi:** 26 khoá mới / đổi (`control…`,
  `key…`, `power…`); `start…`, `allPrograms…`, `app…`, `controlScreen…` đánh dấu không dùng.
- Phiếu: `app/docs/phieu_thiet_ke/2026-11-27-dieu-khien-chuot-ban-phim-nguon.md`
- Đổi luật: theo R-DK-17…21 (phiếu); đề xuất ghi thêm: "Tắt màn" bỏ khỏi app (tắt = nút nguồn, R-DK-20); Start / Tất cả chương trình
  của app bỏ (R-DK-19: phím Windows); rung nhẹ mỗi click / phím.
- Cần firmware: `cursor` (UDP :4210) và `power` trong `/api/state`, phím qua lệnh thiết bị — firmware đang làm (phiếu). Màn thiết bị:
  con trỏ, mục menu sáng, màn "đang tắt máy" — phiếu panel `docs/phieu_panel/2026-11-27-con-tro-va-tat-may.md`.

**Việc cần làm trong code:**
- `ControlScreen`: thay ô màn bằng `Trackpad` + `MouseButtons` + `KeyPad` + `PowerButton` + hàng độ sáng / đêm / Số liệu, đủ 14 trạng thái.
- Xoá `TouchMirror`, `StartMenuSheet`, `AllProgramsSheet`, nút "Tắt màn"; token và chuỗi theo trên.

## 2026-11-26.9 — Đặt vị trí thời tiết từ điện thoại

- **Vị trí thời tiết · `WeatherLocationScreen`** (màn mới; `source/WeatherLocation.dc.html`, `screen_specs.md` §9; ảnh
  `WeatherLocation*.png`, 16 trạng thái):
  - Thẻ "Thiết bị đang dùng": tên nơi + toạ độ, nút Sửa tên / Xoá vị trí; chưa đặt → thẻ trống.
  - Nút "Dùng vị trí hiện tại" (GPS chỉ khi bấm): đang lấy · chưa cho quyền (mở cài đặt điện thoại) · định vị tắt · không lấy được.
  - Tìm thành phố (Open-Meteo, có ghi chú dưới ô): đang tìm · kết quả (tên + vùng, nước, toạ độ) · không có kết quả · lỗi mạng.
  - Chọn GPS / kết quả → bảng xác nhận: sửa tên hiện trên thiết bị (≤ 16 ký tự), xem trước hai dòng trên thiết bị →
    "Đặt cho thiết bị"; đang gửi · thiết bị không nhận (thử lại) · đã đặt (thông báo nhỏ).
  - Xoá có hỏi trước; firmware cũ: chỉ gửi toạ độ, không ô tên.
- **Cài đặt · `SettingsScreen`** (`screen_specs.md` §3; ảnh `Settings.png`, `SettingsChanged.png`): nhóm THỜI TIẾT mới giữa BAN ĐÊM
  và SỐ LIỆU CLAUDE, một dòng "Vị trí thời tiết" (phụ = tên nơi) → màn mới. Không tính vào nút Lưu. Khung 1400 → 1520.
- **Số liệu · tab Thời tiết chưa đặt** (`screen_specs.md` §2; ảnh `DashboardWeatherNoLocation.png`): nút "Đặt vị trí trong Cài đặt"
  → "Đặt vị trí thời tiết", icon place, mở thẳng màn mới.
- **Token**: `skillWeatherWash`, `size.searchField`, `size.locationNameMax`, `radius.searchField`. **Chuỗi**: 51 khoá mới
  (`settingsSectionWeather`, `settingsWeatherLocation…`, `weatherLocation…`); `weatherSetLocation` đổi chữ.
- Phiếu: `app/docs/phieu_thiet_ke/2026-11-26-vi-tri-thoi-tiet.md`
- Không cần firmware mới: dùng `weatherLat`, `weatherLon`, `weatherPlace` sẵn có. Xoá = gửi 0, 0, "" (firmware coi là chưa đặt).

**Việc cần làm trong code:**
- `WeatherLocationScreen` (mới, màn đẩy): đọc / ghi vị trí qua `/api/settings`, không lưu trên app; GPS chỉ khi bấm (xin quyền,
  phân biệt từ chối / tắt định vị / lỗi), tên nơi từ dịch vụ tra địa chỉ của điện thoại; tìm Open-Meteo geocoding sau khi ngừng gõ;
  bảng xác nhận có ô tên ≤ 16 ký tự; gửi rồi chờ thiết bị nhận (lỗi → giữ vị trí cũ, thử lại); xoá có hỏi; firmware không có
  `weatherPlace` → chỉ gửi toạ độ.
- `SettingsScreen`: nhóm THỜI TIẾT + dòng Vị trí thời tiết (phụ = tên nơi / "chưa đặt" / toạ độ khi firmware cũ) → màn mới.
- Tab Thời tiết (`weatherNoLoc`): nút mới mở thẳng màn Vị trí thời tiết.
- Kiểm tra trên máy thật: sau khi xoá vị trí, cửa sổ Thời tiết của thiết bị có còn hiện bản thời tiết cũ đã lưu hay không;
  nếu còn → ghi phiếu panel.

## 2026-11-26.8 — Bỏ thẻ hướng dẫn chạm: không chữ nào về chuyển, thu nhỏ, tắt app

- **Điều khiển · `ControlScreen`** (`source/Control.dc.html`, `screen_specs.md` §8; ảnh 16 `Control*.png` chụp lại):
  - Bỏ `TouchLegend` ("Chạm màn như dùng chuột": thu nhỏ, phóng to, tắt app, đổi app, mở Start, chuột phải). Dưới ô màn chỉ còn
    thẻ độ sáng và ba nút tròn. Cùng với 2026-11-26.7: không vòng chạm, không chip "Đang mở… / Thu nhỏ…", không dòng chữ dưới ô màn.
- **Chuỗi:** các khoá `controlLegend…` đánh dấu không dùng.

**Việc cần làm trong code:**
- `ControlScreen`: bỏ thẻ hướng dẫn chạm; bỏ mọi chip / dòng chữ trạng thái khi chuyển, thu nhỏ, tắt app (áp cả mục 2026-11-26.7).

## 2026-11-26.7 — Thanh tác vụ theo cửa sổ đang mở, bỏ vòng chạm và chữ trạng thái

- **Điều khiển · `ControlScreen` / `TouchMirror`** (`source/Control.dc.html`, `screen_specs.md` §8; ảnh 16 `Control*.png`, mới
  `ControlOpened.png`, `ControlTwoOpen.png`, `ControlClosed.png`; bỏ `ControlTapMin.png`, `ControlTapIcon.png`, `ControlTapClose.png`,
  `ControlSending.png`):
  - Bỏ vòng tròn chỗ chạm (`TapRipple`), chip "Đang mở… / Thu nhỏ… / Đang tắt…" (`StatusChip`) và dòng chữ dưới ô màn; màn đổi
    ngay là phản hồi, chỉ báo khi thiết bị không nhận lệnh.
  - Thanh tác vụ trên màn chỉ có **cửa sổ đang mở**: mới vào trống; mở app → thêm nút (lõm = đang ở trên); `_` → nút nổi, về
    desktop; `×` → bỏ nút, hiện cửa sổ trước đó; hết → desktop, thanh trống. Không vạch tiến độ.
- **Token:** bỏ `tapRing`, `tapRipple`. **Chuỗi:** 12 khoá chip / ghi chú đánh dấu không dùng; `controlOldFwBody` đổi chữ.
- Đổi luật (phía code chốt): R-DK-7 thêm "mới mở app → không cửa sổ nào, thanh tác vụ trống"; R-DK-8 thêm "thanh tác vụ = đúng
  danh sách cửa sổ đang mở, theo thứ tự mở".
- Cần firmware: thanh tác vụ vẽ theo danh sách cửa sổ đang mở (không còn một nút cố định cho mỗi skill), nút lõm = cửa sổ trên
  cùng, nút nổi = thu nhỏ / phía sau; khởi động xong ở desktop với thanh trống; bỏ vạch tiến độ slide.
- Cần thiết kế màn thiết bị (`/panel-design`): thanh tác vụ theo cửa sổ đang mở (trống, 1, nhiều nút; lõm / nổi), desktop lúc mới bật.

**Việc cần làm trong code:**
- `ControlScreen`: bỏ vòng chạm, chip trạng thái, dòng chữ dưới ô màn (trừ màn tắt / đêm).
- `TouchMirror`: vẽ thanh tác vụ từ danh sách cửa sổ app đang giữ (thứ tự mở, cửa sổ trên cùng, thu nhỏ); mới mở app = desktop, thanh trống.

## 2026-11-26.6 — Màn thiết bị chạm được như Windows XP, không tự xoay, desktop theo skill

- **Điều khiển · `ControlScreen`** (`source/Control.dc.html`, `screen_specs.md` §8; ảnh 17 `Control*.png`, mới `ControlTapMin.png`,
  `ControlMinimized.png`, `ControlInstalled.png`, `ControlTapIcon.png`, `ControlTapClose.png`, `ControlStart.png`, `ControlAllPrograms.png`;
  bỏ `ControlPaused.png`, `ControlSingle.png`):
  - Mô hình XP: app = máy tính (xử lý, nhớ cửa sổ đang mở, chương trình đã cài), thiết bị = màn hình.
  - `TouchMirror`: ô màn ×1.5 (360 dp) **chạm được như chuột** — `_` thu nhỏ, `□` phóng to, `×` tắt app, nút thanh tác vụ = đổi
    app, start = Start menu, biểu tượng desktop = mở app, giữ = chuột phải. Vùng trúng nới 44 × 44. Phản hồi `TapRipple` + `StatusChip`.
  - **Bỏ** nút kênh trước / sau, dừng / tiếp tục xoay, hàng nút tab (`JumpTabBar`), thanh tiến độ slide; thay bằng `TouchLegend`.
  - `StartMenuSheet` (ghim, Desktop, Số liệu, Bảng điều khiển → Cài đặt, Thêm / gỡ → Skill, Thiết bị, Tắt màn, Khởi động lại)
    và `AllProgramsSheet` (chương trình theo skill, chấm = đang mở, Thêm / gỡ chương trình).
  - Desktop: mỗi skill đã cài = một `DesktopIcon`; vừa cài → biểu tượng mới ở trạng thái chọn + chip "Đã cài …".
- **Token:** `xpStartTop/Bottom`, `xpSelect`, `tapRing`; size `deviceShell` 376, `deviceScreen` 360, `deviceScale` 1.5, `tapRipple` 44;
  radius `deviceShell` 20; bỏ `padButton`, `controlTab`. **Chuỗi:** 57 khoá mới / đổi (`control…`, `start…`, `allPrograms…`, `app…`);
  10 khoá của nút kênh / xoay đánh dấu không dùng.
- Phiếu: `app/docs/phieu_thiet_ke/2026-11-26-app-dieu-khien-thiet-bi.md` (yêu cầu thêm trong phiên thiết kế)
- Đổi luật (phía code chốt): **bỏ xoay vòng** — thiết bị hiện đúng cửa sổ người dùng mở tới khi mở cái khác (thẻ agent vẫn chen
  ngang, R-SK-3). R-SK-2 "thiết bị xoay mọi tab dock đang bật" → "mỗi skill bật có biểu tượng desktop + mục trong Tất cả chương
  trình". R-DK-4 (dừng xoay tạm) bỏ. Luật mới đề xuất: R-DK-7 app giữ danh sách cửa sổ đang mở + cửa sổ trên cùng, gửi xuống
  thiết bị; R-DK-8 `×` bỏ cửa sổ khỏi thanh tác vụ, về cửa sổ trước đó (hết → desktop), `_` giữ nút; R-DK-9 cài skill → thêm
  biểu tượng desktop + mục Tất cả chương trình, gỡ → bỏ; R-DK-10 chạm khi firmware chưa nhận chạm → không gửi, báo cập nhật.
- Cần firmware: tắt tự xoay; nhận chạm theo toạ độ màn (`x, y`, chạm / giữ) hoặc lệnh theo nghĩa (thu nhỏ / phóng to / đóng /
  mở app); danh sách cửa sổ đang mở + cửa sổ trên cùng + trạng thái thu nhỏ trong `/api/state`; desktop vẽ biểu tượng mọi skill
  đã cài; khởi động lại = `/api/reboot` (có sẵn).
- Cần thiết kế màn thiết bị (`/panel-design`): desktop có biểu tượng cho mọi skill đã cài (cột, trạng thái chọn); cửa sổ thu nhỏ /
  phóng to; menu chuột phải; bỏ vạch tiến độ slide trên thanh tác vụ (không xoay nữa). Start menu chỉ ở app.

**Việc cần làm trong code:**
- `ControlScreen`: thay d-pad, hàng tab, thanh tiến độ bằng `TouchMirror` + `TouchLegend`; đổi toạ độ chạm ÷ 1.5 → lệnh thiết bị;
  phản hồi lạc quan + `StatusChip`, lỗi → về như máy + `CommandSnackbar`.
- `StartMenuSheet`, `AllProgramsSheet` (mới) với điều hướng như đặc tả; Khởi động lại → `/api/reboot` (hỏi lại trước).
- Trạng thái cửa sổ đang mở / thu nhỏ do app giữ; desktop theo danh sách skill đã cài.
- Chuỗi, token theo trên.

## 2026-11-26.5 — App thành điều khiển thiết bị: tab 1 là remote có màn thiết bị

- **Điều khiển · `ControlScreen`** — màn mới, tab 1 (`source/Control.dc.html`, `screen_specs.md` §8; ảnh `Control.png` +
  11 trạng thái `Control*.png`):
  - `DeviceMirror`: vỏ máy 312, màn 288 = màn thiết bị 240 px × 1.2, vẽ đúng từng px màn XP của `design/panel` (bản chép
    `source/DeviceXP*.dc.html`) từ `/api/state`. Chạm → Số liệu đúng tab kênh; vuốt trái / phải = kênh sau / trước.
  - `ChannelProgress` (kênh · đổi sau N s + thanh màu kênh), `ControlPad` (kênh trước · dừng / tiếp tục xoay · kênh sau),
    `JumpTabBar` (Agent / Ảnh / Thời tiết / Đồng hồ, sáng theo kênh thiết bị), `BrightnessSlider`, `RoundToggle` (tắt màn,
    chế độ đêm, số liệu). Nút refresh đầu màn = làm mới số liệu.
  - Trạng thái: đang gửi (ô màn đổi ngay + chip), không nhận lệnh (`CommandSnackbar` + Thử lại), thẻ agent chiếm màn
    (`HoldCardPanel` + "Bỏ thẻ khỏi màn", không duyệt hộ), dừng xoay, màn tắt, chế độ đêm, đang kéo độ sáng, một skill,
    firmware cũ (nút thiếu có ổ khoá), glimmer-setup, mất kết nối.
- **Số liệu · `DashboardScreen`** (`source/Dashboard.dc.html`, §2; ảnh mọi `Dashboard*.png` chụp lại): thành màn phụ đẩy từ
  Điều khiển — thanh trên "← Số liệu" + refresh thay đầu màn Clawd, bỏ thanh dưới. Thân và các tab giữ nguyên.
- **Khung · thanh dưới** (ảnh Skill, Cài đặt, Thiết bị chụp lại): tab 1 "Điều khiển" (`navControl`, `icons/nav-control.svg`).
- **Token:** màu `deviceShellTop/Bottom`, `snackbar`, `screenOff`; size `deviceShell` 312, `deviceScreen` 288, `deviceScale` 1.2,
  `padButton` 64, `roundButton` 56, `controlTab` 56; radius `deviceShell` 22, `padButton` 18, `snackbar` 12. **Chuỗi:** 42
  khoá mới (`navControl`, `control…`, `details…`); `navHome` không dùng.
- Phiếu: `app/docs/phieu_thiet_ke/2026-11-26-app-dieu-khien-thiet-bi.md`
- Đổi luật: R-SK-6 "Tab Ảnh trên Màn hình" → "trên Số liệu". Đề xuất luật mới (phía code chốt):
  R-DK-1 bấm nút → ô màn đổi ngay, gửi lệnh; thiết bị trả kênh khác / không trả lời → về theo thiết bị + báo, không thử lại tự động;
  R-DK-2 "Bỏ thẻ" chỉ gỡ thẻ khỏi màn thiết bị, app không duyệt / trả lời hộ;
  R-DK-3 lệnh firmware chưa có → nút khoá + gợi ý cập nhật, không gửi;
  R-DK-4 dừng xoay là tạm (không đổi `autoRotate` lưu), mất khi thiết bị khởi động lại;
  R-DK-5 độ sáng gửi khi thả tay, như cài đặt; R-DK-6 ô màn vẽ theo `/api/state`, mở app / về tab 1 thì đọc lại ngay.
- Cần firmware: `POST /api/channel {"action":"prev"}`; dừng / tiếp tục xoay tạm (`{"action":"pause"|"resume"}`, `/api/state`
  báo đang dừng); tắt / bật màn ngay (không đợi giờ đêm, `/api/state` báo màn tắt); `slide_left_ms` (và độ dài slide) trong
  `/api/state`; bỏ một thẻ theo id qua HTTP (như MCP `clear_card`). Màn thiết bị: biểu tượng "tạm dừng" ở khay khi xoay đang
  dừng — cần `/panel-design` vẽ theo Windows XP thật (ô màn trên app chưa vẽ).

**Việc cần làm trong code:**
- `ControlScreen` (mới, tab 1): bố cục và trạng thái như đặc tả; gọi các lệnh `/api/channel`, `/api/settings`, `/api/refresh`,
  bỏ thẻ; phản hồi lạc quan + chip đang gửi + thanh báo lỗi; khoá nút khi firmware chưa có lệnh.
- `DeviceMirror`: vẽ lại màn XP của từng kênh đúng px theo `design/panel` (240 px × 1.2) từ `/api/state`, đổi theo kênh hiện;
  chạm → Số liệu, vuốt → kênh sau / trước.
- `DashboardScreen` → màn phụ "Số liệu": thanh trên có nút quay lại, bỏ thanh dưới, mở ở tab của kênh đang hiện.
- Thanh dưới: tab 1 "Điều khiển", icon `nav-control`.
- Chuỗi, token, icon theo trên.

## 2026-11-25.4 — Skill Ảnh: gửi ảnh từ điện thoại lên thiết bị

- **Màn hình · `DashboardScreen`** (`source/Dashboard.dc.html`, `screen_specs.md` §2; ảnh mới `DashboardPhoto.png`,
  `DashboardPhotoEmpty.png`, `DashboardPhotoFull.png`, `DashboardPhotoAdd.png`, `DashboardPhotoDelete.png`,
  `DashboardPhotoDeleting.png`, `DashboardPhotoDeleteError.png`):
  - Tab **Ảnh** thứ 2 của `DockTabBar` (khi skill Ảnh bật). Bốn tab → nhãn xuống dưới icon, ô 56; 2–3 tab như cũ.
  - Thẻ "ẢNH TRÊN THIẾT BỊ" + "5/8 · còn 3 chỗ", `PhotoGrid` 3 cột: hình thu nhỏ, ô "không có bản xem" cho ảnh không do
    app gửi, ô `AddPhotoTile` cuối (đủ 8 → khoá + dòng giải thích). Bấm ảnh → `DeletePhotoDialog`; đang xoá phủ vòng xoay
    trên ô; xoá lỗi → thanh báo + Thử lại. Chưa có ảnh → giữa thẻ + nút mint "+ Thêm ảnh".
  - "+ Thêm ảnh" → `PhotoSourceSheet` (thư viện / chụp ảnh) → màn Cắt ảnh. Chú thích: cập nhật đầy đủ xoá hết ảnh.
  - Nút cuối `ShowOnDeviceButton` "Hiện Ảnh trên thiết bị" (kênh `Photo`).
- **Cắt ảnh · `PhotoCropScreen`** — màn mới (`source/PhotoCrop.dc.html`, §7; ảnh `PhotoCrop.png`,
  `PhotoCropSending.png`, `PhotoCropDone.png`, `PhotoCropFull.png`, `PhotoCropTooBig.png`, `PhotoCropNoSpace.png`,
  `PhotoCropRejected.png`, `PhotoCropOffline.png`):
  - `CropFrame` vuông 260 kéo / phóng; `DevicePhotoPreview` 180 vẽ lại đúng màn Ảnh của thiết bị (ảnh 188 tại 40, 28 có dock).
  - Gửi: tiến độ %, xong (thêm ảnh khác / xong), lỗi `full`, `too_big` (sau khi app đã tự giảm chất lượng), `no_space`,
    từ chối (`not_jpeg` / `progressive` / `bad_size` / `truncated` / `empty` — báo chung), mất kết nối.
- **Skill · `SkillsScreen`** (`source/Skills.dc.html`, §6; ảnh `Skills.png`, `SkillsSwitching.png`, `SkillsError.png`,
  `SkillsLastOne.png` chụp lại, mới `SkillsPhotoHint.png`, `SkillsPhotoFirmware.png`):
  - Dòng **Ảnh** thứ 2 (thứ tự dock), mặc định tắt. Tắt mà thiết bị có ảnh → mô tả mint "N ảnh đã có trên thiết bị. Bật
    để xoay." Firmware chưa có ảnh → "Cần firmware mới" + nút "Cập nhật" sang Thiết bị.
- **Token:** `skillPhoto` (#8FE574 = mint), `skillPhotoTint`; size `dockTabStacked` 56, `cropStage`, `cropFrame`,
  `devicePreview`, `devicePreviewPhoto`; radius `photoTile` 10, `sheet` 20. **Icon:** `icons/dock-photo.svg`.
  **Chuỗi:** 53 khoá mới (`skillPhoto…`, `skills…`, `photo…`, `photoCrop…`).
- Phiếu: `app/docs/phieu_thiet_ke/2026-11-25-gui-anh-len-thiet-bi.md`
- Đổi luật: không — theo R-SK-1 (Ảnh mặc định tắt), R-SK-2, R-SK-3. Đề xuất ghi thêm: tab Ảnh chỉ có khi skill Ảnh bật;
  quản lý ảnh khi skill tắt = bật skill trước (màn Skill gợi ý).
- Cần firmware: không bắt buộc. Hình thu nhỏ lấy từ **bản sao app giữ** khi gửi; ảnh gửi từ nơi khác hiện ô "không có
  bản xem". Nếu muốn hình thật cho mọi ảnh → firmware thêm `GET /api/photos/<name>`; muốn đánh dấu ảnh đang chiếu →
  `/api/state` trả ảnh hiện tại (chưa vẽ).

**Việc cần làm trong code:**
- `DockTabBar`: thêm tab Ảnh (thứ 2, icon `dock-photo`, vạch mint); ≥ 4 tab dùng bố cục icon trên nhãn dưới, ô 56.
- `DashboardScreen` tab Ảnh: tải `GET /api/photos`, hiện `PhotoGrid` (bản sao app làm hình thu nhỏ, ghép theo tên
  file; không có → ô không có bản xem), meta số ảnh / chỗ trống (`max_count`), các trạng thái chưa có / đủ 8 / xoá.
  Xoá: `DeletePhotoDialog` → `DELETE /api/photos?name=` → đang xoá trên ô → lỗi thì thanh báo + Thử lại.
- `PhotoSourceSheet` → trình chọn ảnh / máy ảnh hệ thống → `PhotoCropScreen`.
- `PhotoCropScreen` (mới, ngoài khung tab): cắt vuông kéo / phóng, xem trước kiểu màn thiết bị cập nhật theo; gửi
  JPEG baseline 188 × 188 ≤ 40 KB (giảm chất lượng dần), tiến độ, xong, 5 lỗi như đặc tả; gửi xong giữ bản sao ảnh.
- `SkillsScreen`: dòng Ảnh (mặc định tắt), gợi ý bật khi `photos` > 0, kiểu "cần firmware" khi `/api/state` không có `photos`.
- Chuỗi, token, icon mới theo trên.

## 2026-11-25.3 — Skill bật / tắt theo dock, Màn hình chia tab như thiết bị

- **Skill · `SkillsScreen`** (`source/Skills.dc.html`, `screen_specs.md` §6; ảnh `Skills.png`, `SkillsSwitching.png`,
  `SkillsError.png`, `SkillsLegacy.png`, mới `SkillsLastOne.png`):
  - Lưới chọn một skill → **danh sách công tắc** `SkillRow` + `SkillSwitch`: Agent, Thời tiết, Đồng hồ; mỗi skill bật là
    một tab dock thiết bị, thứ tự dòng = thứ tự dock. Icon pixel lấy đúng dock thiết bị, công tắc tô màu nhấn từng skill.
  - Đang gửi: vòng xoay ngay trên dòng (`skillsSending`), không thanh báo. Lỗi: thanh báo + `commonRetry`, công tắc về như
    thiết bị. Còn một skill: công tắc khoá, mô tả `skillsLastOne`. Firmware cũ: Agent ổ khoá, Thời tiết / Đồng hồ "Luôn có".
  - Bỏ thẻ "Màn thiết bị đang xoay"; thay bằng một dòng chú thích. "Sắp có" thành chip (Tin nhắn, Nhạc, Mạng xã hội, Giải trí).
  - Hiện app: lưới 2 cột `SkillTile` chọn một skill.
- **Màn hình · `DashboardScreen`** (`source/Dashboard.dc.html`, §2; ảnh 5 trạng thái cũ chụp lại, mới `DashboardWeather.png`,
  `DashboardWeatherNoLocation.png`, `DashboardClock.png`, `DashboardSingle.png`):
  - Thanh tab `DockTabBar` dưới đầu màn: Agent · Thời tiết · Đồng hồ (skill đang bật); tab Agent có huy hiệu amber số
    agent chờ. Một skill bật → không có thanh.
  - Tab Thời tiết (hôm nay + 3 ngày; chưa có vị trí → nút sang Cài đặt), tab Đồng hồ (giờ, múi giờ, kiểu giờ, ban đêm).
  - Đầu màn gọn: Clawd 44, nút icon refresh thay "Tải số liệu ngay". Hai nút xanh đặc cuối → một `ShowOnDeviceButton`
    nền `panel2` "Hiện {skill} trên thiết bị".
- **Khung · thanh dưới** (`components.md`; ảnh Cài đặt, Thiết bị mọi trạng thái chụp lại): tab 1 thành "Màn hình"
  (`navHome`, `icons/nav-home.svg`) với huy hiệu amber số agent chờ.
- **Token:** `skillWeather`, `skillClock` + `…Tint`; size `dockTab`, `skillRow`, `skillIcon`, `switchW/H`, `chip`, `headerClawd`;
  radius `dockBar`, `dockTab`, `chip`, `badge`. **Icon:** `icons/dock-*.svg`, `nav-home.svg`. **Chuỗi:** 40 khoá mới / đổi;
  16 khoá cũ đánh dấu "Không dùng từ 2026-11-25.3".
- Phiếu: `app/docs/phieu_thiet_ke/2026-11-25-skill-theo-dock.md`
- Đổi luật:
  - R-SK-1 → "Nhiều skill bật cùng lúc, **ít nhất một**; mặc định Agent + Thời tiết + Đồng hồ (giữ đúng thứ đang xoay trên
    thiết bị khi nâng cấp)". Phiếu đề xuất "mặc định chỉ Agent"; thiết kế đổi vì Thời tiết / Đồng hồ giờ là skill.
  - R-SK-2 → "Bật / tắt trên app → gửi thiết bị danh sách skill bật; thiết bị xoay mọi tab dock đang bật + Thông tin, Ban đêm".
  - Thời tiết, Đồng hồ **thành skill tắt được** (không còn là kênh hệ thống luôn có). R-SK-3/4/5 giữ.
- Cần firmware:
  - Setting dạng danh sách skill bật (ví dụ `skills_on`), `/api/state` báo lại; dock thiết bị chỉ hiện tab của skill bật.
    Tắt Thời tiết = tắt Weather + Forecast, tắt Đồng hồ = tắt Clock (Night vẫn là hệ thống).
  - `/api/state` thêm thời tiết hiện tại + 3 ngày (nhiệt, mô tả, cao / thấp, cảm giác, tuổi số liệu; tên nơi nếu có) — hiện
    app không có dữ liệu này. Giờ / ban đêm đã có (`time`, `/api/settings`).
- Cài đặt chưa có ô vị trí thời tiết (`weatherLat/Lon` đã có trong `/api/settings`) — cần một mục vẽ sau; tạm thời nút
  `weatherSetLocation` mở tab Cài đặt.

**Việc cần làm trong code:**
- Sổ quy tắc: chốt R-SK-1, R-SK-2 mới (và Thời tiết / Đồng hồ thành skill) trước khi làm; test theo luật mới.
- `SkillsScreen`: thay lưới bằng thẻ danh sách `SkillRow` có `SkillSwitch`; trạng thái đang gửi / lỗi / còn một / firmware cũ
  như §6; chip "Sắp có"; dòng chú thích. Bỏ thẻ kênh và thanh báo đang đổi.
- `SkillRepository` / use case: từ một skill thành danh sách bật (ít nhất một), gửi thiết bị, theo thiết bị khi khác (R-SK-5).
- `DashboardScreen` → Màn hình: đầu màn gọn + nút refresh icon; `DockTabBar` (ẩn khi một skill); tab Agent = thân cũ +
  `ShowOnDeviceButton`; tab Thời tiết, tab Đồng hồ như §2; huy hiệu agent chờ trên tab Agent.
- Thanh điều hướng dưới: tab 1 "Màn hình" + icon mới + huy hiệu agent chờ, ở mọi màn có thanh.
- Firmware: setting danh sách skill + dock theo đó; thời tiết trong `/api/state` (bốn file, `CLAUDE.md` gốc mục Settings round-trip).

## 2026-11-25.2 — Chọn skill: màn Skill và thanh điều hướng 4 tab

- **Skill · `SkillsScreen`** (màn mới; `source/Skills.dc.html`, `screen_specs.md` §6; ảnh `Skills.png`, `SkillsSwitching.png`,
  `SkillsError.png`, `SkillsLegacy.png`):
  - Lưới 2 cột ô skill (`SkillTile`): Agent (đang dùng, viền `skillAgent`), Nhạc / Mạng xã hội / Giải trí "Sắp có" — hiện mờ,
    không bấm được. Chạm ô chọn được → đổi skill ngay; chạm ô đang dùng → mở màn chính của skill.
  - Đang đổi: thanh báo + ô đích viền nét đứt có vòng xoay; ô đang dùng giữ tới khi thiết bị nhận.
  - Đổi lỗi: thanh báo coral `skillsErrorTitle` / `skillsErrorBody` + `commonRetry`; skill vẫn như cũ.
  - Firmware cũ: thanh báo amber `skillsLegacyTitle` / `skillsLegacyBody` + nút viền `deviceUpdateFw` → tab Thiết bị; chỉ Agent.
  - Thẻ kênh thiết bị của skill đang dùng + kênh hệ thống + dòng nhắc thẻ duyệt (R-SK-3).
  - Trạng thái đang đổi / lỗi trên canvas minh họa bằng Nhạc như đã có gói.
- **Khung điều hướng · thanh dưới** (`components.md` "Thanh điều hướng dưới"; `screen_specs.md` §2–4; ảnh mọi trạng thái
  Tổng quan, Cài đặt, Thiết bị chụp lại):
  - 4 tab: tab 1 = màn chính của skill đang dùng (nhãn = tên skill, icon = icon skill; Agent → Tổng quan, icon Clawd),
    tab 2 Skill, tab 3 Cài đặt, tab 4 Thiết bị. Cài đặt / Thiết bị dùng chung; Kết nối, Cài Wi-Fi ngoài khung tab.
  - Tab đang chọn: icon ink (bỏ icon đen của bản đầu), nhãn 12/700; tab khác nhãn inkDim.
  - Hiện app: 3 tab Tổng quan · Cài đặt · Thiết bị.
- **Token**: màu nhấn `skillAgent/Music/Social/Fun` + nền `…Tint`. **Chuỗi**: `navSkills`, `skill…Name/Desc`, `skills…`
  (26 khoá mới). `navDashboard` không còn trên thanh dưới.
- Phiếu: `app/docs/phieu_thiet_ke/2026-11-25-chon-skill.md`
- Id `music` / `social` / `fun` là id đặt tạm cho ô "sắp có"; firmware và app hiện chỉ có `agent` — không cần đổi firmware.

**Việc cần làm trong code:**
- `SkillsScreen` (mới): lưới ô skill từ danh mục app; trạng thái theo R-SK-1…5 — đang dùng theo thiết bị, đổi gửi thiết bị,
  đang đổi / lỗi (thử lại), firmware cũ → thanh báo + nút sang Thiết bị, không đổi được. Ô "sắp có" hiện nhưng không bấm.
- Thanh điều hướng dưới: 4 tab như trên; tab 1 lấy tên + icon + màn chính từ skill đang dùng; icon tab đang chọn màu ink.
- `SkillTile`, thanh báo trạng thái: widget dùng chung theo `components.md`.

## 2026-11-25.1 — Bản đầu: vẽ lại app hiện có

- **Cả 5 màn** (`source/*.dc.html`, `screen_specs.md` §1–5; ảnh `screens/@3x/*.png`): vẽ lại đúng giao diện app đang có
  để làm nền chung, chưa đổi gì:
  - Kết nối `ConnectScreen` — đang tìm, không thấy thiết bị, hộp thoại nhập IP.
  - Tổng quan `DashboardScreen` — có dữ liệu, chưa có khóa / trống, số liệu cũ, thiết bị ở glimmer-setup, đang tải.
  - Cài đặt `SettingsScreen` — bình thường, có thay đổi chưa lưu, lỗi tải.
  - Thiết bị `DeviceScreen` — bình thường, đang nạp firmware.
  - Cài Wi-Fi `WifiSetupScreen` — nhập mạng, đang gửi, xong, lỗi.
- **Token** (`tokens/design_tokens.json`): bảng màu `G` (trùng `src/core/theme.h`), cỡ chữ, khoảng cách, bo góc đang dùng.
- **Chuỗi** (`l10n/app_vi.arb`): mọi chuỗi đang hiện trong app, đặt khóa theo tiền tố màn.
- Ghi nhận (từ màu mặc định Flutter, chưa xem trên máy thật; chưa sửa trong bản này): icon tab đang chọn ở thanh điều
  hướng có thể màu đen trên `panel2`; hai nút ở Tổng quan nền mint chữ đen; viền nút viền và ô nhập màu trắng; thanh tiến độ
  nạp firmware nền mint.

**Việc cần làm trong code:**
- Không đổi giao diện. Ghi `2026-11-25.1` là đã áp trong bản ghi đồng bộ thiết kế.
- Nếu muốn dùng ngay: sinh `AppColors` từ `color` của token và chuyển chuỗi cứng sang `app_vi.arb` (cùng khóa); màn phải
  trông y như ảnh.
