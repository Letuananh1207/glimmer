import 'dart:async';
import 'dart:io';

import 'package:flutter/services.dart';

/// Why a video could not be added (R-VD-3).
enum ExtractFailure { format, full, cancelled }

class ExtractException implements Exception {
  const ExtractException(this.failure);
  final ExtractFailure failure;
}

/// What the Android side read of a video (`probe`).
typedef VideoProbe = ({int durationMs, int width, int height});

/// Kho video's Android side (channel `glimmer/video`, VideoExtractor.kt): reads a video and cuts it into the device's
/// frames (10 a second, JPEG 160×120) + a thumbnail, once, when it is added (R-VD-3).
class VideoExtractService {
  VideoExtractService({MethodChannel? channel}) : _ch = channel ?? const MethodChannel('glimmer/video') {
    _ch.setMethodCallHandler((call) async {
      if (call.method != 'progress') return;
      final a = (call.arguments as Map).cast<String, Object?>();
      _progress[a['job']]?.call(((a['pct'] as num?) ?? 0).toInt());
    });
  }

  final MethodChannel _ch;
  final _progress = <String, void Function(int pct)>{};

  ExtractException _failure(PlatformException e) => ExtractException(switch (e.code) {
    'full' => ExtractFailure.full,
    'cancelled' => ExtractFailure.cancelled,
    _ => ExtractFailure.format,
  });

  /// Throws [ExtractException] (format) when Android cannot decode it.
  Future<VideoProbe> probe(String path) async {
    try {
      final r = (await _ch.invokeMethod<Map<Object?, Object?>>('probe', {'path': path}))!.cast<String, Object?>();
      return (
        durationMs: (r['durationMs'] as num).toInt(),
        width: (r['width'] as num).toInt(),
        height: (r['height'] as num).toInt(),
      );
    } on PlatformException catch (e) {
      throw _failure(e);
    }
  }

  /// Cut [src] into [dir] (thumb.jpg, frames.bin, frames.idx); [onProgress] 0–100. Returns (frames, bytes of frames).
  Future<({int frames, int bytes})> extract({
    required String job,
    required String src,
    required String dir,
    void Function(int pct)? onProgress,
  }) async {
    if (onProgress != null) _progress[job] = onProgress;
    try {
      final r = (await _ch.invokeMethod<Map<Object?, Object?>>('extract', {'job': job, 'src': src, 'dir': dir}))!
          .cast<String, Object?>();
      return (frames: (r['frames'] as num).toInt(), bytes: (r['bytes'] as num).toInt());
    } on PlatformException catch (e) {
      throw _failure(e);
    } finally {
      _progress.remove(job);
    }
  }

  Future<void> cancel(String job) => _ch.invokeMethod<void>('cancel', {'job': job});

  /// Bytes free on the phone where the store is (null = unknown).
  Future<int?> freeSpace() async {
    try {
      return (await _ch.invokeMethod<num>('space'))?.toInt();
    } on PlatformException {
      return null;
    } on MissingPluginException {
      return null;
    }
  }

  /// Copy the picked file into the store's folder (`src.<ext>`); throws [ExtractException] (full) without room.
  Future<String> copyIn(String from, String dir) async {
    final ext = from.contains('.') ? from.substring(from.lastIndexOf('.') + 1).toLowerCase() : 'mp4';
    final to = '$dir/src.${ext.length <= 5 ? ext : 'mp4'}';
    try {
      await File(from).copy(to);
    } on FileSystemException catch (e) {
      throw ExtractException(
        (e.osError?.errorCode ?? 0) == 28 ? ExtractFailure.full : ExtractFailure.format,   // ENOSPC
      );
    }
    return to;
  }
}
