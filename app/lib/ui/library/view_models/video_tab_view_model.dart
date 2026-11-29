import 'dart:async';

import 'package:flutter/foundation.dart';

import '../../../data/repositories/device/device_repository.dart';
import '../../../domain/models/app_error.dart';
import '../../../domain/models/video_folder.dart';
import '../../../domain/models/video_item.dart';
import '../../../domain/rules/video_rules.dart';
import '../../../domain/use_cases/video_library_use_case.dart';
import '../../../domain/use_cases/video_playback_use_case.dart';
import '../../../utils/result.dart';
import '../../../utils/safe_notifier.dart';

/// The video being added (`adding`): its name and how far.
typedef VideoAdding = ({String name, int percent});

/// A failed add (`errFormat` / `errFull`): why, the picked name, the room it needs.
typedef VideoAddError = ({AppErrorKind kind, String name, int needBytes});

/// Mục Video của tab Kho — Kho video (screen_specs §12 / §11, design 2026-11-29.17 / .19): the phone's videos newest
/// first, adding one (copy + its device frames, %, Huỷ) or a whole folder (R-VD-8), the add's error cards, the skipped
/// files, deleting (asked first), and the playback on the device — `NowPlayingBar` and `PlayerSheet` read [playback]
/// (R-VD-5 / R-VD-6 / R-VD-7 / R-VD-9).
class VideoTabViewModel extends ChangeNotifier with SafeNotifier {
  VideoTabViewModel({
    required VideoLibraryUseCase videos,
    required VideoPlaybackUseCase playback,
    required DeviceRepository device,
  }) : _videos = videos,
       _playback = playback,
       _device = device {
    _sub = _playback.changes.listen((_) => _onPlayback());
    _device.addListener(_notify);
    _onPlayback();
  }

  final VideoLibraryUseCase _videos;
  final VideoPlaybackUseCase _playback;
  final DeviceRepository _device;
  StreamSubscription<Playback>? _sub;
  Timer? _tick;

  List<VideoItem>? _items;
  final _thumbs = <int, Uint8List?>{};
  int? _free;
  VideoAdding? _adding;
  VideoAddError? _addError;
  VideoItem? _confirmDelete;
  bool _loading = false;
  bool _reloadAfter = false;
  FolderProgress? _folder;
  bool _folderStarting = false;
  FolderImportResult? _folderDone;

  /// Newest first; null until loaded.
  List<VideoItem>? get items => _items;

  /// The thumbnail of [id] (null = none / not loaded yet).
  Uint8List? thumb(int id) => _thumbs[id];

  /// Videos (the one being added counted) and the bytes they take.
  int get count => (_items?.length ?? 0) + (_adding != null ? 1 : 0);
  int get bytes => _items?.fold<int>(0, (a, v) => a + v.bytes) ?? 0;

  /// The phone's free space (null = unknown).
  int? get free => _free;

  VideoAdding? get adding => _adding;

  /// `folderAdding`: the folder import in progress (null = none).
  FolderProgress? get folder => _folder;

  /// `folderSkipped`: the last folder import left files out (null = none / closed).
  FolderImportResult? get folderSkipped => _folderDone;

  /// An add (one video or a folder) is running: the add buttons wait.
  bool get busy => _adding != null || _folder != null || _folderStarting;
  VideoAddError? get addError => _addError;

  /// `delete`: the video asked about (its dialog is up).
  VideoItem? get confirmDelete => _confirmDelete;

  /// R-VD-9: the app does not reach the device (not connected, or it stopped answering).
  bool get noDevice => !_device.connected || _device.error?.kind == AppErrorKind.unreachable;

  /// R-VD-7 / R-VD-9: ▶ works — the device answers and has Windows Media Player.
  bool get deviceCanPlay => !noDevice && _playback.deviceCanPlay;
  bool get oldFirmware => !noDevice && !_playback.deviceCanPlay;

  Playback get playback => _playback.playback;

  /// The video playing (null = none).
  VideoItem? get playing =>
      _items?.where((v) => v.id == playback.id).firstOrNull;

  /// The position now (the sound's clock).
  int get positionMs => _playback.positionMs;

  /// The device's host name for the player's sub line (`glimmer-3f2a`).
  String get deviceName => _device.state?.ip ?? 'glimmer';

  void _notify() => notifyListeners();

  void _onPlayback() {
    // Another screen added the video that plays now (the shell's bar has its own list): load it.
    if (playback.id != 0 && _items != null && playing == null && !_loading) unawaited(load());
    final on = playback.state == PlayState.play;
    if (on && _tick == null) {
      _tick = Timer.periodic(
        const Duration(milliseconds: 500),
        (_) => _notify(),
      );
    } else if (!on) {
      _tick?.cancel();
      _tick = null;
    }
    _notify();
  }

  Future<void> load() async {
    if (_loading) {
      _reloadAfter = true;   // an episode of a folder finished meanwhile: read again once this one ends
      return;
    }
    _loading = true;
    try {
      final list = await _videos.list();
      for (final v in list) {
        if (!_thumbs.containsKey(v.id)) {
          _thumbs[v.id] = await _videos.thumb(v.id);
        }
      }
      _items = list;
      _free = await _videos.freeSpace();
    } finally {
      _loading = false;
      _notify();
    }
    if (_reloadAfter) {
      _reloadAfter = false;
      await load();
    }
  }

  /// "+ Thêm video": Android's picker, then copy + cut (R-VD-3).
  Future<void> add() async {
    if (busy) return;
    final picked = await _videos.pick();
    if (picked == null) return;
    _addError = null;
    _adding = (name: picked.name, percent: 0);
    _notify();
    final r = await _videos.add(
      path: picked.path,
      title: picked.name,
      onProgress: (pct) {
        _adding = (name: picked.name, percent: pct);
        _notify();
      },
    );
    _adding = null;
    if (r case Error(:final error)) {
      final kind = AppError.from(error).kind;
      if (kind == AppErrorKind.videoFormat || kind == AppErrorKind.videoFull || kind == AppErrorKind.videoBroken) {
        _addError = (
          kind: kind,
          name: picked.name,
          needBytes: await _videos.roomFor(picked.path),
        );
      }
    }
    await load();
  }

  Future<void> cancelAdd() => _videos.cancelAdd();

  /// "Thêm cả thư mục" (R-VD-8): Android's folder picker, then every video in natural name order, one after the other;
  /// each one done shows at the top of the list at once. Files left out → `folderSkipped`.
  Future<void> addFolder() async {
    if (busy) return;
    _folderStarting = true;
    final VideoFolder? picked;
    try {
      picked = await _videos.pickFolder();
    } finally {
      _folderStarting = false;
    }
    if (picked == null) {
      _notify();
      return;
    }
    _addError = null;
    _folderDone = null;
    _folder = FolderProgress(folder: picked.name, index: 1, total: 0, file: '', filePct: 0, done: 0);
    _notify();
    final r = await _videos.importFolder(
      picked,
      onProgress: (p) {
        _folder = p;
        _notify();
      },
      onAdded: (_) => load(),
    );
    _folder = null;
    if (r.skipped.isNotEmpty) _folderDone = r;
    await load();
  }

  /// Huỷ of the folder box: the episode in progress goes, those done stay (R-VD-8).
  Future<void> cancelFolder() => _videos.cancelFolder();

  void dismissSkipped() {
    _folderDone = null;
    _notify();
  }

  void dismissAddError() {
    _addError = null;
    _notify();
  }

  void askDelete(VideoItem v) {
    _confirmDelete = v;
    _notify();
  }

  void cancelDelete() {
    _confirmDelete = null;
    _notify();
  }

  /// R-VD-2: the copy in the store goes (playing it → stopped first).
  Future<void> confirmDeleteNow() async {
    final v = _confirmDelete;
    _confirmDelete = null;
    if (v == null) return;
    _thumbs.remove(v.id);
    await _videos.remove(v.id);
    await load();
  }

  /// A row's ▶ / ⏸: plays it on the device (R-VD-7), or pauses / goes on when it is the one playing.
  Future<Result<void>> playOnDevice(VideoItem v) async {
    if (playback.id == v.id && playback.active) {
      await _playback.toggle();
      return const Result.ok(null);
    }
    return _playback.play(v.id);
  }

  Future<void> toggle() => _playback.toggle();
  Future<void> skip(int deltaMs) => _playback.skip(deltaMs);
  Future<void> seek(int ms) => _playback.seek(ms);
  Future<void> setVolume(int v) => _playback.setVolume(v);
  Future<void> stop() => _playback.stop();
  Future<Result<void>> retry() => _playback.retry();

  /// The frame the device shows now (the player sheet's picture; R-VD-4).
  Future<Uint8List?> frameNow() => _playback.frameNow();

  int get seekStep => seekStepMs;

  /// "04:56" / "1:02:03" and "12 MB" for the widgets (the rules stay out of the view layer).
  String clock(int ms) => clockText(ms);
  String size(int bytes) => sizeText(bytes);

  @override
  void dispose() {
    _tick?.cancel();
    unawaited(_sub?.cancel());
    _device.removeListener(_notify);
    super.dispose();
  }
}
