# Bỏ Codex, bỏ bật/tắt skill, tab Kho thay tab Skill

- Yêu cầu: "Xóa codex và những thứ liên quan đi tôi chỉ dùng claude … bỏ quy tắc tắt bật skill tôi coi tất cả các chức
  năng cơ bản của window xp luôn có, bỏ tab skill và số liệu trên điện thoại, thay skill thành cái gì đó để nạp bộ nhớ
  ví dụ như ảnh, video" — bạn chốt 2026-11-29: một firmware, Claude ẩn khi không có khoá; Kho = Ảnh + Video; bỏ hẳn
  Thêm / gỡ chương trình; phim do bạn tự tải (app thêm "Thêm cả thư mục").
- Loại: xóa + sửa hành vi · Cỡ: lớn
- Trạng thái: đang làm

## Phạm vi
**Firmware** (gốc repo)
- Bỏ Codex: `ch_codex.cpp`, job codex / codex-resets / status-openai, `codexToken`, lối tắt Codex trên màn nền, Start
  (ghim Codex), AI / Xu hướng phần Codex, hook Codex (`tools/agents/codex-hooks.json`, `install.mjs`), thẻ agent `codex`.
- Claude chỉ khi có khoá (`sessionKey` đặt): lối tắt Claude, ghim Start, cửa sổ Claude / AI / Xu hướng / Agents.
- Bỏ skill: mọi gói luôn bật (`skills_on` bỏ; `/api/state` vẫn báo `skills` + `skills_on` = tất cả cho app cũ); bỏ
  Thêm / gỡ chương trình (`PROG` của nó, mục trong Cài đặt / Start / Chạy...).
**App** (`app/`)
- Bỏ Codex mọi nơi; bỏ tab Skill + luật R-SK-*; bỏ màn Số liệu (`detailsTitle`) và lối vào của nó; các tab Tổng quan
  không còn theo skill (Ảnh, Video luôn có).
- Tab Kho (Ảnh + Video, "Thêm cả thư mục") — đã áp thiết kế 2026-11-29.19 (phiếu `docs/phieu_thiet_ke/2026-11-29-tab-kho.md`).

## Nhiệm vụ
- [x] 1. Firmware: bỏ Codex — pio run + pio test
- [x] 2. Firmware: Claude chỉ khi có khoá
- [x] 3. Firmware: bỏ skill + Thêm / gỡ chương trình; CLAUDE.md
- [x] 4. App: bỏ Codex, bỏ tab Skill + R-SK, bỏ màn Số liệu — check / analyze / test
- [x] 5. Tab Kho (app) — thiết kế 2026-11-29.19 đã áp: `LibraryScreen` (Ảnh · Video, R-KHO-1), "Thêm cả thư mục" (R-VD-8), chưa nối máy (R-VD-9)
- [ ] 6. Nạp máy, thử thật

## Kiểm tra cuối
pio run -e nodemcuv2 · pio test -e native · dart tool/check.dart --changed · flutter analyze · flutter test -r failures-only
