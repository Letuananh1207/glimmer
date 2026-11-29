import 'dart:async';

import 'package:flutter/foundation.dart';

import '../../../data/repositories/device/device_repository.dart';
import '../../../data/repositories/prefs/ui_prefs_repository.dart';
import '../../../domain/models/library_photo.dart';

/// The two sections of tab Kho (R-KHO-1).
enum LibrarySegment { photo, video }

/// Tab Kho (screen_specs §12, design 2026-11-29.19): which section shows — always both, the choice remembered on the
/// phone (R-KHO-1) — and what the device says about photos. The sections' own work is in `LibraryTabViewModel` /
/// `PhotoTabViewModel` (Ảnh) and `VideoTabViewModel` (Video), handed to the screen next to this one.
class LibraryViewModel extends ChangeNotifier {
  LibraryViewModel({required DeviceRepository device, required UiPrefsRepository prefs})
    : _device = device,
      _prefs = prefs {
    _segment = prefs.librarySegment == LibrarySegment.video.name ? LibrarySegment.video : LibrarySegment.photo;
    _device.addListener(_onDevice);
    _source = _device.state?.photoSource;
    _devicePhotos = _device.state?.photos;
  }

  final DeviceRepository _device;
  final UiPrefsRepository _prefs;
  late LibrarySegment _segment;
  PhotoSourceInfo? _source;
  int? _devicePhotos;

  /// R-KHO-1: the section on screen (Ảnh the first time).
  LibrarySegment get segment => _segment;

  /// `photo_source` of `/api/state`: the device points at the phone's library → Ảnh = Kho ảnh (R-AK-5: else the
  /// device's own photos).
  PhotoSourceInfo? get photoSource => _source;

  /// Photos on the device (`photos` of `/api/state`) — the Ảnh section of a firmware without `photo_source`.
  int? get devicePhotos => _devicePhotos;

  void select(LibrarySegment s) {
    if (s == _segment) return;
    _segment = s;
    _prefs.librarySegment = s.name;
    notifyListeners();
  }

  /// `videoNoDeviceAction` (R-VD-9): back to Kết nối, which looks for the device again.
  void findDevice() {
    _device.forget();
    unawaited(_device.discover());
  }

  // Rebuild only when what this screen shows changes, not on every poll.
  void _onDevice() {
    final source = _device.state?.photoSource;
    final photos = _device.state?.photos;
    if (source == _source && photos == _devicePhotos) return;
    _source = source;
    _devicePhotos = photos;
    notifyListeners();
  }

  @override
  void dispose() {
    _device.removeListener(_onDevice);
    super.dispose();
  }
}
