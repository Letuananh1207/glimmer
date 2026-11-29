import 'package:flutter/foundation.dart';

import '../../../data/repositories/device/device_repository.dart';
import '../../../domain/rules/board_rules.dart';

/// Khung 3 tab (tab 1 = Điều khiển): huy hiệu agent chờ trên tab 1.
class HomeViewModel extends ChangeNotifier {
  HomeViewModel({required DeviceRepository device}) : _device = device {
    _device.addListener(_onDevice);
    _waiting = agentsWaiting(_device.cards);
  }

  final DeviceRepository _device;
  int _waiting = 0;

  /// Agents waiting on the user (approval + input) — badge on the Màn hình tab.
  int get waiting => _waiting;

  /// Badge text: null at 0, "9+" above 9.
  String? get badge => badgeText(_waiting);

  // Rebuild only when the count changes, not on every poll.
  void _onDevice() {
    final n = agentsWaiting(_device.cards);
    if (n == _waiting) return;
    _waiting = n;
    notifyListeners();
  }

  @override
  void dispose() {
    _device.removeListener(_onDevice);
    super.dispose();
  }
}
