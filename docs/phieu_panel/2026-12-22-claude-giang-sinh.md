# Phiếu màn thiết bị: cửa sổ Claude mùa Giáng sinh

- Trạng thái: đã áp (P-2026-12-22.48)
- Đã vẽ: P-2026-12-22.48 (hướng A: dây đèn + mũ Noel)
- Ngày: 2026-12-22 · Nguồn: yêu cầu người dùng ("mùa lễ hội, Giáng sinh, giao diện phần Claude trên thiết bị nên có gì
  đó đẹp hơn"). Bạn chốt: tự bật theo ngày; trang trí tĩnh, nhẹ nhàng.

## Dán vào canvas

**Kênh / màn:** `Claude` (cửa sổ XP "Claude": XPClaudeA, XPClaudeDone, XPClaudeNoProject, XPClaudeLoading,
XPClaudeStale, XPClaudeOffline, XPClaudeKeyExpired, XPClaudeRejected, XPClaudeLaptop).
**Cần:** Trong mùa lễ hội, nhìn vào cửa sổ Claude thấy ngay không khí Giáng sinh, nhưng vẫn đọc được mọi thứ như cũ:
hạn mức tuần, phiên 5 giờ, bảng project, trạng thái cần duyệt. Trang trí là lớp phụ, không che số liệu hay trạng thái.
**Khi nào hiện:** tự theo ngày trên máy, không có công tắc. Đề xuất 1/12 – 1/1 (ngày cuối do thiết kế chốt). Ngoài mùa,
hoặc khi máy chưa đồng bộ giờ (SNTP), cửa sổ y như hiện nay.
**Trạng thái phải vẽ:** bản Giáng sinh của từng trạng thái Claude:
- bình thường, có project Đang chạy (Clawd đang gõ máy)
- đã xong hết (Clawd ngủ, Zz)
- cần duyệt hoặc lỗi (Clawd theo tâm trạng)
- chưa có project
- đang tải (XP File Download)
- STALE
- offline
- khoá hết hạn hoặc bị từ chối
- sắp hết hạn mức (ClaudeLow)

Nếu trạng thái nào không trang trí (vd đang tải), ghi rõ.
**Luật phải theo:**
- Không chuyển động, không hiệu ứng chuyển cảnh. Trang trí tĩnh, chỉ vẽ trong `draw()`.
- `tick()` 5 Hz chỉ vẽ lại dải có số đổi. Dải đó (số %, thanh, dòng project, đếm ngược `4NG`) phải xoá được bằng một màu
  nền phẳng (`XP::BODY`), nên trang trí không nằm dưới các dải này.
- Hoạt ảnh Clawd đang gõ (x 132..229, y 22..83, 3 khung × 200 ms) giữ nguyên nhịp. Mũ hoặc phụ kiện của Clawd phải nằm
  sẵn trong từng khung bitmap, hoặc nằm ngoài vùng khung vẽ lại.
- Khung cửa sổ XP giữ đúng XP: thanh tiêu đề y 0–21, nút _ □ ×, viền, thân x 2–237 y 22–213. XP thật không có giao
  diện theo mùa; gần nhất là Desktop Themes của gói Microsoft Plus!. Vì vậy trang trí nằm trong thân cửa sổ (và nếu
  muốn thì trên icon cửa sổ hoặc nút taskbar), không đổi màu hay hình dạng khung XP.
- RGB565, đúng px thật trên màn 240×240. Bitmap vào flash, RAM không tăng. Màu đỏ và xanh lá phải tách bạch với màu
  trạng thái hiện có: AMBER = Cần duyệt, tím = Đang chạy, xanh = Xong, thanh hạn mức xanh / vàng / đỏ.
- Chữ chỉ dùng các font VLW đã đóng gói. Chữ mới phải viết đúng dấu tiếng Việt.

**Dữ liệu từ firmware:** ngày giờ đã có (SNTP, múi giờ `tzMinutes`), cùng biết máy đã đồng bộ giờ hay chưa. Không cần
API hay setting mới.
**Chữ:** không bắt buộc. Nếu thêm lời chúc (vd "Giáng sinh vui vẻ"), nêu khe đặt chữ và cỡ font. Thân cửa sổ hiện
gần kín chỗ.
**Dùng lại:** cửa sổ XP Claude hiện có, các Clawd (đang gõ, ngủ, tâm trạng), icon 16 px của Claude trên thanh tiêu đề
và nút taskbar.
**Gợi ý (không bắt buộc):**
- Clawd đội mũ ông già Noel, ở mọi tư thế.
- Dây đèn nhỏ hoặc cành thông dọc mép trên của thân cửa sổ (dưới thanh tiêu đề) hoặc ở góc trống.
- Vài bông tuyết tĩnh ở chỗ trống quanh Clawd.
- Icon Claude 16 px đội mũ trên thanh tiêu đề và taskbar.

**Máy đang có:** cửa sổ XP Claude như `design/panel/screens/@2x/XPClaudeA.png`. Không có trang trí theo mùa nào.
