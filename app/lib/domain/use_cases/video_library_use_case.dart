// Kho video (design 2026-11-29.17, R-VD-2 / R-VD-3): adding, cancelling and deleting videos of the phone's store.
import 'dart:typed_data';

import '../../data/repositories/video/video_library_repository.dart';
import '../../utils/result.dart';
import '../models/video_item.dart';
import 'video_playback_use_case.dart';

class VideoLibraryUseCase {
  VideoLibraryUseCase({required VideoLibraryRepository library, required VideoPlaybackUseCase playback})
    : _library = library,
      _playback = playback;

  final VideoLibraryRepository _library;
  final VideoPlaybackUseCase _playback;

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
}
