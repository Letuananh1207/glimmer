# Phiếu màn thiết bị: Windows Media Player (xem video lưu trên điện thoại)

- Trạng thái: đã áp (P-2026-11-29.46) — firmware xong, thử bằng máy chủ giả; chờ app (phiếu kho-video)
- Đã vẽ: P-2026-11-29.46
- Ngày: 2026-11-29 · Nguồn: yêu cầu người dùng "tạo chức năng xem video, lưu trữ, loa... do bên điện thoại lưu trữ";
  bạn đồng ý mức 160×120, ~10 hình/giây trong cửa sổ
- Cần kèm: phiếu app `app/docs/phieu_thiet_ke/2026-11-29-kho-video.md` (kho video, giải mã, loa trên điện thoại)

## Dán vào canvas

**Kênh / màn:** kênh mới `Media` — XP's **Windows Media Player** (bản 9/10 của XP: giao diện Đầy đủ, khung Đang phát +
Thư viện). Mở từ Start › Tất cả chương trình (và Start "hay dùng"), Chạy... `wmplayer`, Explorer › Tài liệu của tôi ›
Video của tôi (thư mục mới, như My Videos của XP).

**Cần:** xem video đang nằm trên điện thoại, ngay trong cửa sổ trên máy; chọn video, phát / tạm dừng / dừng / tua, chỉnh
âm lượng (tiếng ra loa điện thoại). Giống XP thật: thanh điều khiển dưới cùng (Phát/Tạm dừng to, Dừng, Trước, Sau,
thanh tua, âm lượng), danh sách phát bên phải hoặc tab Thư viện.

**Trạng thái phải vẽ:**
- Thư viện: danh sách video (tên, thời lượng, hình nhỏ nếu được), video đang chọn; rỗng ("Chưa có video — thêm trên app").
- Đang phát: khung hình **160×120** trong cửa sổ (vị trí do thiết kế chọn), thanh tua chạy, thời gian `01:23 / 04:56`,
  nút Tạm dừng; đang tải / đệm (XP: "Đang đệm: 45%"); tạm dừng; hết video (về khung đầu, nút Phát).
- Toàn màn (XP: nhấp đúp vào hình): 240×240 đen, hình phóng giữa màn (~4–6 hình/giây, chậm hơn); một cú nhấp / Esc thoát.
- Không có điện thoại: "Không kết nối được thư viện trên điện thoại" + cách sửa (mở app, cùng Wi-Fi).
- Lỗi phát (video hỏng / app dừng giữa chừng).
- Thu nhỏ: nút trên thanh tác vụ (XP: video vẫn phát, tiếng vẫn ra).

**Luật phải theo:**
- Mọi cửa sổ là cửa sổ XP (`XP::window`, thanh tiêu đề y 0–21, thân x 2–237 y 22–213, thanh tác vụ y 214–239).
- Không hiệu ứng chuyển cảnh (trừ thu nhỏ / phóng đã có); `tick()` chỉ vẽ lại vùng đổi — khung video chỉ vẽ lại ô
  160×120, thanh tua / thời gian chỉ vẽ lại dải của nó.
- Con trỏ chuột đè lên được; menu chuột phải / Start mở ra thì video tạm không vẽ (như tick bị dừng dưới menu).
- Thẻ agent cần duyệt vẫn chen ngang; quay lại thì phát tiếp (XP: Media Player không tự dừng).
- Chỉ font VLW đã có (JBMono-11 / 12B / 13 / 16B, VT323); màu RGB565.

**Dữ liệu từ firmware:** chưa có. Cần thêm: nguồn video của app (giống nguồn ảnh `POST /api/photos/source`), mỗi khung là
một JPEG baseline 160×120 xin từ app; danh sách video, thời lượng, vị trí phát do app trả; lệnh phát / dừng / tua / âm
lượng gửi về app; `/api/state media {state, title, pos, dur}`.

**Chữ:** `Windows Media Player` (tiêu đề), `Đang phát`, `Thư viện`, `Video của tôi`, `Đang đệm: N%`, `Đã dừng`,
`Tạm dừng`, `Chưa có video`, `Không kết nối được thư viện trên điện thoại`, nhãn nút (tooltip không cần).

**Dùng lại:** `XP::window`, `XP::pushButton`, `XP::vScroll`, thanh trạng thái 2 ô như Explorer, `XP::progress` (thanh
đệm), danh sách như Kết quả tìm kiếm (`Tên | Thời lượng`), cách vẽ JPEG từng khối như Xem ảnh.

**Gợi ý (không bắt buộc):** khung video ở giữa phía trên (x 40–199), dải điều khiển kiểu XP Media Player 9 (nút Phát tròn
to xanh); thanh menu XP (Tệp · Xem · Phát · Trợ giúp) như các chương trình khác; Phát › Lặp lại.

**Máy đang có:** chưa có (Xem ảnh / Trình chiếu là thứ gần nhất).

## Ghi chú phía code
- Gói chương trình: đề xuất skill mới `video` (mặc định tắt, như `photo`) — luật R-SK mới, cần bạn chốt khi áp.
- Khi đang phát: tạm dừng việc lấy số liệu Claude / Codex qua HTTPS (Wi-Fi bận), chạy tiếp khi dừng.
- Mỗi khung giải bằng TJpgDec từng MCU (không cần bộ nhớ ảnh toàn màn); trạng thái chỉ trên heap khi cửa sổ mở.
