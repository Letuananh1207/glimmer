import 'dart:typed_data';

import '../domain/models/device_photo.dart';

/// What tab Kho's Ảnh hands PhotoCrop: the picked image file and the device's limits.
/// [library]: the firmware points at the phone's library (design 2026-11-28.11) — "Thêm vào kho" closes PhotoCrop
/// with the cropped pixels and the Ảnh tab adds them.
typedef PhotoCropArgs = ({Uint8List image, PhotoInfo info, bool library});

/// Đường dẫn trong app (design/docs/navigation.json).
abstract final class Routes {
  static const connect = '/connect';

  /// Tab 1: Điều khiển (remote của thiết bị, 2026-11-26.5).
  static const control = '/control';

  /// Tab 2: Kho — Ảnh · Video trên điện thoại (2026-11-29.19).
  static const library = '/library';

  static const settings = '/settings';
  static const device = '/device';

  /// Cài Wi-Fi: mở từ Kết nối hoặc Thiết bị, nằm trên khung tab.
  static const wifiSetupName = 'wifi';
  static const connectWifi = '$connect/$wifiSetupName';
  static const deviceWifi = '$device/$wifiSetupName';

  /// Quét mã (2026-11-28.12): đẩy từ Kết nối, thanh báo glimmer-setup của Điều khiển và nút quét ở Cài Wi-Fi; đóng với
  /// mã đọc được, '' = "Nhập tay", null = ×. Cài Wi-Fi nhận mã qua `extra`.
  static const scan = '/scan';

  /// Cắt ảnh: push từ mục Ảnh của tab Kho, ngoài khung tab; `extra` = [PhotoCropArgs].
  static const photoCrop = '/photo';

  /// Vị trí thời tiết (2026-11-26.9): đẩy từ Cài đặt › THỜI TIẾT, ngoài khung tab.
  static const weatherLocationName = 'weather';
  static const weatherLocation = '$settings/$weatherLocationName';

  /// Tab 2–4 (tab 2 Kho thay Skill, 2026-11-29.19).
  static const sharedTabs = [library, settings, device];

  /// Tab đang chọn theo đường dẫn: 0 = Điều khiển, 1 Kho, 2 Cài đặt, 3 Thiết bị.
  static int tabOf(String location) {
    final i = sharedTabs.indexWhere(location.startsWith);
    return i < 0 ? 0 : i + 1;
  }
}
