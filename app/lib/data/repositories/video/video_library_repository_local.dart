import 'dart:io';
import 'dart:typed_data';

import '../../../domain/models/app_error.dart';
import '../../../domain/models/video_folder.dart';
import '../../../domain/models/video_item.dart';
import '../../../domain/rules/video_rules.dart';
import '../../../utils/result.dart';
import '../../services/video_extract_service.dart';
import '../../services/video_picker_service.dart';
import '../../services/video_store_service.dart';
import 'video_library_repository.dart';

class VideoLibraryRepositoryLocal implements VideoLibraryRepository {
  VideoLibraryRepositoryLocal({
    required VideoStoreService store,
    required VideoExtractService extract,
    VideoPickerService? picker,
    DateTime Function()? now,
  }) : _store = store,
       _extract = extract,
       _picker = picker,
       _now = now ?? DateTime.now;

  final VideoStoreService _store;
  final VideoPickerService? _picker;

  @override
  Future<({String path, String name})?> pick() async => _picker?.pick();

  @override
  Future<VideoFolder?> pickFolder() async {
    final f = await _extract.pickFolder();
    if (f == null) return null;
    return VideoFolder(
      name: f.name,
      files: [for (final x in f.files) FolderFile(uri: x.uri, name: x.name, mime: x.mime)],
    );
  }
  final VideoExtractService _extract;
  final DateTime Function() _now;
  String? _job;
  bool _swept = false;

  Future<(int, List<VideoItem>)> _read() async {
    if (!_swept) {
      _swept = true;
      await _store.sweep();
    }
    final j = await _store.readIndex();
    final list = (j['videos'] is List ? j['videos'] as List : const [])
        .whereType<Map<String, dynamic>>()
        .map(VideoItem.fromJson)
        .where((v) => v.id > 0)
        .toList();
    return ((j['lastId'] as num?)?.toInt() ?? 0, list);
  }

  Future<void> _write(int lastId, List<VideoItem> list) =>
      _store.writeIndex({'lastId': lastId, 'videos': [for (final v in list) v.toJson()]});

  @override
  Future<List<VideoItem>> list() async => videoOrder((await _read()).$2);

  @override
  Future<Result<VideoItem>> add({required String path, required String title, void Function(int pct)? onProgress}) async {
    final job = '${_now().microsecondsSinceEpoch}';
    _job = job;
    try {
      await _read();   // the first read sweeps leftovers of earlier adds: before this add's folder exists
      final dir = await _store.tmpDir(job);
      final VideoProbe probe;
      final String src;
      if (path.startsWith('content://')) {
        // A folder's document (R-VD-8): Android reads it only through its resolver — copy first, then read the copy.
        src = await _extract.copyIn(path, dir, job: job);
        if (_job != job) throw const ExtractException(ExtractFailure.cancelled);
        probe = await _extract.probe(src);
      } else {
        probe = await _extract.probe(path);
        src = await _extract.copyIn(path, dir);
      }
      if (_job != job) throw const ExtractException(ExtractFailure.cancelled);
      final cut = await _extract.extract(job: job, src: src, dir: dir, onProgress: onProgress);
      final bytes = await _store.bytesOf(dir);
      final (lastId, list) = await _read();
      final id = nextVideoId(list, lastId);
      await _store.commit(job, id);
      final v = VideoItem(
        id: id,
        title: title.trim().isEmpty ? 'Video $id' : title.trim(),
        added: _now(),
        durationMs: probe.durationMs,
        bytes: bytes,
        frames: cut.frames,
      );
      await _write(id, [...list, v]);
      return Result.ok(v);
    } on ExtractException catch (e) {
      await _store.discard(job);
      return Result.error(AppError(switch (e.failure) {
        ExtractFailure.format => AppErrorKind.videoFormat,
        ExtractFailure.full => AppErrorKind.videoFull,
        ExtractFailure.cancelled => AppErrorKind.cancelled,
        ExtractFailure.broken => AppErrorKind.videoBroken,
      }));
    } on FileSystemException catch (e) {
      await _store.discard(job);
      return Result.error(AppError((e.osError?.errorCode ?? 0) == 28 ? AppErrorKind.videoFull : AppErrorKind.other,
          detail: '$e'));
    } finally {
      if (_job == job) _job = null;
    }
  }

  @override
  Future<void> cancelAdd() async {
    final job = _job;
    _job = null;
    if (job != null) await _extract.cancel(job);
  }

  @override
  Future<void> remove(int id) async {
    final (lastId, list) = await _read();
    await _store.delete(id);
    await _write(lastId < id ? id : lastId, [for (final v in list) if (v.id != id) v]);
  }

  @override
  Future<Uint8List?> thumb(int id) => _store.thumb(id);

  @override
  Future<int?> freeSpace() => _extract.freeSpace();

  @override
  Future<int> fileSize(String path) async {
    final f = File(path);
    return await f.exists() ? f.length() : 0;
  }

  @override
  Future<String?> thumbPath(int id) async {
    final p = '${await _store.dirOf(id)}/thumb.jpg';
    return File(p).existsSync() ? p : null;
  }

  @override
  Future<String?> source(int id) => _store.source(id);

  @override
  Future<Uint8List?> frame(int id, int index) => _store.frame(id, index);
}
