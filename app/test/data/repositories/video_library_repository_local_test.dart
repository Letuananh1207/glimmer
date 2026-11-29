import 'dart:io';
import 'dart:typed_data';

import 'package:flutter/services.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:glimmer_app/data/repositories/video/video_library_repository_local.dart';
import 'package:glimmer_app/data/services/video_extract_service.dart';
import 'package:glimmer_app/data/services/video_store_service.dart';
import 'package:glimmer_app/domain/models/app_error.dart';
import 'package:glimmer_app/domain/models/video_item.dart';
import 'package:glimmer_app/utils/result.dart';

void main() {
  TestWidgetsFlutterBinding.ensureInitialized();
  const ch = MethodChannel('glimmer/video');
  late Directory root;
  late File picked;
  late VideoLibraryRepositoryLocal repo;
  String probeError = '';
  String extractError = '';

  // The Android side: probe answers, extract writes 3 frames of 4 bytes (FF D8 i i) + the index.
  Future<Object?> android(MethodCall c) async {
    final a = (c.arguments as Map).cast<String, Object?>();
    switch (c.method) {
      case 'probe':
        if (probeError.isNotEmpty) throw PlatformException(code: probeError);
        return {'durationMs': 300, 'width': 640, 'height': 360};
      case 'extract':
        if (extractError.isNotEmpty) throw PlatformException(code: extractError);
        final dir = a['dir'] as String;
        final bin = BytesBuilder();
        final idx = ByteData(16);
        for (var i = 0; i < 3; i++) {
          idx.setUint32(i * 4, bin.length, Endian.little);
          bin.add([0xFF, 0xD8, i, i]);
        }
        idx.setUint32(12, bin.length, Endian.little);
        await File('$dir/frames.bin').writeAsBytes(bin.toBytes());
        await File('$dir/frames.idx').writeAsBytes(idx.buffer.asUint8List());
        await File('$dir/thumb.jpg').writeAsBytes([1, 2, 3]);
        return {'frames': 3, 'bytes': 12};
      default:
        return null;
    }
  }

  setUp(() async {
    root = await Directory.systemTemp.createTemp('vid');
    picked = File('${root.path}/Mèo con.mp4')..writeAsBytesSync(List.filled(100, 7));
    probeError = extractError = '';
    TestDefaultBinaryMessengerBinding.instance.defaultBinaryMessenger.setMockMethodCallHandler(ch, android);
    var t = DateTime(2026, 11, 29, 20);
    repo = VideoLibraryRepositoryLocal(
      store: VideoStoreService(root: root),
      extract: VideoExtractService(),
      now: () => t = t.add(const Duration(minutes: 1)),
    );
  });
  tearDown(() async {
    TestDefaultBinaryMessengerBinding.instance.defaultBinaryMessenger.setMockMethodCallHandler(ch, null);
    await root.delete(recursive: true);
  });

  test('R-VD-2 / R-VD-3 an add copies the video, keeps its frames; ids grow and are never reused', () async {
    final a = await repo.add(path: picked.path, title: 'Mèo con');
    expect(a, isA<Ok<VideoItem>>());
    final v = (a as Ok<VideoItem>).value;
    expect((v.id, v.title, v.durationMs, v.frames), (1, 'Mèo con', 300, 3));
    expect(v.bytes, 100 + 12 + 16 + 3);   // the copy + frames.bin + frames.idx + thumb
    expect(await repo.frame(1, 2), [0xFF, 0xD8, 2, 2]);
    expect(await repo.frame(1, 3), isNull);
    expect(await repo.source(1), endsWith('src.mp4'));
    await repo.add(path: picked.path, title: 'Biển');
    expect((await repo.list()).map((e) => e.id), [2, 1]);   // newest first
    await repo.remove(2);
    final c = (await repo.add(path: picked.path, title: 'Đà Lạt') as Ok<VideoItem>).value;
    expect(c.id, 3);
    expect(Directory('${root.path}/videos/2').existsSync(), isFalse);
  });

  test('R-VD-3 an undecodable / too big / cancelled add leaves nothing', () async {
    probeError = 'format';
    final f = await repo.add(path: picked.path, title: 'x');
    expect(((f as Error).error as AppError).kind, AppErrorKind.videoFormat);
    probeError = '';
    extractError = 'full';
    final g = await repo.add(path: picked.path, title: 'x');
    expect(((g as Error).error as AppError).kind, AppErrorKind.videoFull);
    extractError = 'cancelled';
    final h = await repo.add(path: picked.path, title: 'x');
    expect(((h as Error).error as AppError).kind, AppErrorKind.cancelled);
    expect(await repo.list(), isEmpty);
    final left = Directory('${root.path}/videos').listSync().map((e) => e.path.split(Platform.pathSeparator).last);
    expect(left.where((n) => n.startsWith('tmp-')), isEmpty);
  });
}
