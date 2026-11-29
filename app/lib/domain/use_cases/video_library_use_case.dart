// Kho video (design 2026-11-29.17 / .19, R-VD-2 / R-VD-3 / R-VD-8): adding (one video or a whole folder), cancelling and
// deleting videos of the phone's store.
import 'dart:typed_data';

import '../../data/repositories/video/video_library_repository.dart';
import '../../utils/result.dart';
import '../models/app_error.dart';
import '../models/video_folder.dart';
import '../models/video_item.dart';
import '../rules/video_rules.dart';
import 'video_playback_use_case.dart';

class VideoLibraryUseCase {
  VideoLibraryUseCase({required VideoLibraryRepository library, required VideoPlaybackUseCase playback})
    : _library = library,
      _playback = playback;

  final VideoLibraryRepository _library;
  final VideoPlaybackUseCase _playback;
  bool _folderCancelled = false;

  /// Android's video picker (videos only); null = backed out.
  Future<({String path, String name})?> pick() => _library.pick();

  /// Newest first (R-VD-2).
  Future<List<VideoItem>> list() => _library.list();

  Future<Uint8List?> thumb(int id) => _library.thumb(id);

  Future<int?> freeSpace() => _library.freeSpace();

  /// R-VD-3: about what adding [path] takes (its copy + ~10 % for its frames and thumbnail).
  Future<int> roomFor(String path) async => (await _library.fileSize(path)) * 11 ~/ 10;

  /// R-VD-3: copy + cut its frames; [onProgress] 0–100.
  Future<Result<VideoItem>> add({required String path, required String title, void Function(int pct)? onProgress}) =>
      _library.add(path: path, title: title, onProgress: onProgress);

  Future<void> cancelAdd() => _library.cancelAdd();

  /// R-VD-2: the copy in the store goes (the original stays); playing it → stopped first.
  Future<void> remove(int id) async {
    await _playback.forget(id);
    await _library.remove(id);
  }

  /// Android's folder picker (Thêm cả thư mục); null = backed out.
  Future<VideoFolder?> pickFolder() => _library.pickFolder();

  /// R-VD-8: every video of [folder] in natural name order, copied + cut one after the other. Each one done →
  /// [onAdded] (awaited: the list shows it at the top at once). Huỷ ([cancelFolder]) stops the one in progress (its
  /// part goes) and keeps those done. A file that fails is left out with why; no room → stop, the rest left out as
  /// "hết chỗ". The skipped list comes back in natural name order.
  Future<FolderImportResult> importFolder(
    VideoFolder folder, {
    void Function(FolderProgress p)? onProgress,
    Future<void> Function(VideoItem v)? onAdded,
  }) async {
    _folderCancelled = false;
    final videos = naturalSorted(folder.files.where((f) => isVideoFile(f.name, f.mime)), (f) => f.name);
    final skipped = <SkippedFile>[
      for (final f in folder.files)
        if (!isVideoFile(f.name, f.mime)) (name: f.name, reason: SkipReason.notVideo),
    ];
    var added = 0;
    var full = false;
    var cancelled = false;
    for (var i = 0; i < videos.length; i++) {
      final f = videos[i];
      if (full) {
        skipped.add((name: f.name, reason: SkipReason.noSpace));
        continue;
      }
      if (_folderCancelled) {
        cancelled = true;
        break;
      }
      void report(int pct) => onProgress?.call(FolderProgress(
        folder: folder.name,
        index: i + 1,
        total: videos.length,
        file: f.name,
        filePct: pct,
        done: added,
      ));
      report(0);
      final r = await _library.add(path: f.uri, title: videoTitleOf(f.name), onProgress: report);
      switch (r) {
        case Ok(:final value):
          added++;
          await onAdded?.call(value);
        case Error(:final error):
          switch (AppError.from(error).kind) {
            case AppErrorKind.cancelled:
              cancelled = true;
            case AppErrorKind.videoFull:
              full = true;
              skipped.add((name: f.name, reason: SkipReason.noSpace));
            case AppErrorKind.videoFormat:
              skipped.add((name: f.name, reason: SkipReason.format));
            default:
              skipped.add((name: f.name, reason: SkipReason.broken));
          }
      }
      if (cancelled) break;
    }
    return FolderImportResult(
      added: added,
      skipped: naturalSorted(skipped, (s) => s.name),
      cancelled: cancelled,
    );
  }

  /// R-VD-8 Huỷ: the episode in progress stops and goes; those done stay.
  Future<void> cancelFolder() async {
    _folderCancelled = true;
    await _library.cancelAdd();
  }
}
