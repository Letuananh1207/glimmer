# Phiếu màn thiết bị: Trò chơi thêm (Trò chơi ▸), Notepad (Phụ kiện ▸)

- Trạng thái: đã vẽ (P-2026-11-29.35) — chờ áp
- Đã vẽ: P-2026-11-29.35
- Ngày: 2026-11-29 · Nguồn: yêu cầu người dùng "làm tiếp chương trình XP còn thiếu" (bạn chọn: Trò chơi thêm, Notepad);
  người dùng 2026-11-28: tính năng mới phải dùng trọn, giống hệt Windows XP

## Dán vào canvas

**Kênh / màn:** (1) cửa sổ mới **một trò chơi XP nữa** trong Start › Tất cả chương trình › `Trò chơi ▸` (cạnh Dò mìn,
P-2026-11-29.33); (2) cửa sổ mới **Notepad** (`Ghi chú`) trong `Phụ kiện ▸` (cạnh Máy tính bỏ túi). Cả hai thuộc skill
Giải trí (`fun`), mở được từ Start, có nút thanh tác vụ, vào danh sách "hay dùng".

**Cần:**
1. **Trò chơi** — chơi trọn ván bằng chuột / bàn phím của app trên màn 240×240 như XP. Phiên vẽ chọn trò vừa màn nhất:
   - *Solitaire (Xếp bài)*: 7 cột + 4 ô đích + chồng rút; XP kéo thả lá bài — ở đây không có kéo, nên **nhấp chọn lá rồi
     nhấp chỗ đặt** (XP cũng cho nhấp đúp đưa lá lên ô đích). Lá bài phải đủ to để đọc số / chất trên 240 px.
   - *Pinball* khó (cần bóng chạy liên tục — tốn CPU, vẽ lại nhiều) → không nên.
   - *Hearts / FreeCell / Spider*: chỉ chọn nếu vừa màn hơn Solitaire.
   Thắng / thua, ván mới (menu Trò chơi › Ván mới hoặc nút), điểm hoặc giờ như XP. Thiết bị tự giữ ván (như Dò mìn).
2. **Notepad** — cửa sổ chữ XP: thanh menu (Tệp · Sửa · Định dạng · Xem · Trợ giúp, mờ phần chưa làm), vùng chữ trắng
   chữ JBMono-11, thanh cuộn khi dài. Bản đầu **chỉ xem** (app chưa có phím Chữ — "sắp có"): xem **ghi chú** — đề xuất
   các tin nhắn / tóm tắt cuối của agent (Claude / Codex) theo từng project, mỗi project một "tệp" (Tệp › Mở…), hoặc một
   tệp ghi chú cố định. Gõ chữ là đợt sau, khi bàn phím app có chữ.

**Trạng thái phải vẽ:**
- Trò chơi: ván mới, đang chơi (một lá được chọn, dưới con trỏ có nút / lá sáng), thắng (XP: các lá nảy — ở đây chỉ
  hộp "Bạn thắng!" + Ván mới), không còn nước đi.
- Notepad: có chữ (dài hơn màn, thanh cuộn), rỗng ("Chưa có ghi chú"), menu Tệp mở, tiêu đề `<tên> - Ghi chú`.
- Start › Trò chơi ▸ có 2 mục; Phụ kiện ▸ có 2 mục (menu con cao hơn: 2 hàng).

**Luật phải theo:**
- Thiết bị là máy tính: thiết bị tự hiểu click / phím (`input_core`), app chỉ là chuột / bàn phím; không kéo.
- Vẽ lại từng vùng (chỉ ô / lá đổi), không vẽ cả màn mỗi nước; không hiệu ứng chạy liên tục (CPU, ~20 KB heap).
- Cửa sổ không đổi cỡ; không vẽ ngoài y 0–213 trừ thanh tác vụ.
- Bộ nhớ: ván / chữ trong RAM nhỏ (Dò mìn ~100 B); chữ Notepad đọc từ flash / LittleFS từng đoạn, không giữ cả tệp.

**Dữ liệu từ firmware:** skill `fun`; danh sách Start (`PointerCore::startLayout`, thư mục `folderProg`); Notepad cần
nguồn chữ — đề xuất bảng project (`projects_core.h`: project, agent, trạng thái, thời gian) hoặc tệp `/notes.txt` trên
LittleFS (app gửi lên). Phiên vẽ chọn; firmware làm phần dữ liệu sau.

**Chữ:** `Xếp bài` (hoặc tên trò chọn), `Ván mới`, `Bạn thắng!`, `Ghi chú`, menu XP tiếng Việt như Máy tính bỏ túi.

**Dùng lại:** `XP::window`, menu XP (P-.33), hộp xác nhận (P-.32), thanh cuộn (nếu đã có, nếu chưa: vẽ mới kiểu XP),
icon Start 16 (cần icon trò chơi + Notepad 16).

**Máy đang có:** chưa có. Trò chơi ▸ chỉ có Dò mìn; Phụ kiện ▸ chỉ có Máy tính bỏ túi.

## Ghi chú phía code
- Menu con thư mục hiện 1 mục (`folderItem`, P-2026-11-29.33) → 2 mục cần đổi `folderBox` / `folderHit` theo số mục.
- Kế hoạch: `app/docs/tasks/2026-11-29-xp-con-thieu-dot-2.md` (đợt sau).
