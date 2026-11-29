import 'package:flutter_test/flutter_test.dart';
import 'package:glimmer_app/domain/models/app_error.dart';
import 'package:glimmer_app/domain/models/video_folder.dart';
import 'package:glimmer_app/domain/models/video_item.dart';
import 'package:glimmer_app/domain/use_cases/video_library_use_case.dart';
import 'package:glimmer_app/domain/use_cases/video_playback_use_case.dart';
import 'package:glimmer_app/utils/result.dart';

import '../../../testing/fakes/fake_repositories.dart';

FolderFile _f(String name, [String? mime = 'video/mp4']) => FolderFile(uri: 'content://f/$name', name: name, mime: mime);

void main() {
  late DeviceRig rig;
  late FakeVideoLibraryRepository lib;
  late VideoPlaybackUseCase pb;
  late VideoLibraryUseCase videos;

  setUp(() async {
    rig = await DeviceRig.create();
    lib = FakeVideoLibraryRepository();
    pb = VideoPlaybackUseCase(
      device: rig.repo,
      library: lib,
      player: FakeVideoPlayerRepository(),
      server: FakePhotoServerRepository(),
    );
    videos = VideoLibraryUseCase(library: lib, playback: pb);
  });
  tearDown(() async {
    await pb.dispose();
    rig.repo.dispose();
  });

  test('R-VD-8 every video in natural name order, one after the other; others left out as "không phải video"', () async {
    final folder = VideoFolder(name: 'Mèo Mun', files: [
      _f('Tập 10.mp4'),
      _f('ghi chú.txt', 'text/plain'),
      _f('Tập 2.mkv', 'video/x-matroska'),
      _f('Tập 1.mp4'),
    ]);
    final progress = <String>[];
    final shown = <List<String>>[];
    final r = await videos.importFolder(
      folder,
      onProgress: (p) => progress.add('${p.index}/${p.total} ${p.file} ${p.filePct} ${p.done} ${p.percent}'),
      onAdded: (_) async => shown.add([for (final v in await videos.list()) v.title]),
    );
    expect(lib.added, ['content://f/Tập 1.mp4', 'content://f/Tập 2.mkv', 'content://f/Tập 10.mp4']);
    expect(progress.first, '1/3 Tập 1.mp4 0 0 0');
    expect(progress, contains('2/3 Tập 2.mkv 50 1 50'));
    expect(progress.last, '3/3 Tập 10.mp4 100 2 100');
    // Each episode shows at the top of the list as soon as it is done.
    expect(shown, [
      ['Tập 1'],
      ['Tập 2', 'Tập 1'],
      ['Tập 10', 'Tập 2', 'Tập 1'],
    ]);
    expect((r.added, r.cancelled), (3, false));
    expect(r.skipped, [(name: 'ghi chú.txt', reason: SkipReason.notVideo)]);
  });

  test('R-VD-8 a file that fails is left out with why; the rest go on', () async {
    lib.answers['content://f/Tập 2.mp4'] = const Result.error(AppError(AppErrorKind.videoFormat));
    lib.answers['content://f/Tập 3.mp4'] = const Result.error(AppError(AppErrorKind.videoBroken));
    final r = await videos.importFolder(VideoFolder(name: 'x', files: [
      _f('Tập 1.mp4'),
      _f('Tập 2.mp4'),
      _f('Tập 3.mp4'),
      _f('Tập 4.mp4'),
    ]));
    expect(r.added, 2);
    expect(r.skipped, [
      (name: 'Tập 2.mp4', reason: SkipReason.format),
      (name: 'Tập 3.mp4', reason: SkipReason.broken),
    ]);
    expect(lib.videos.map((v) => v.title), ['Tập 1', 'Tập 4']);
  });

  test('R-VD-8 no room part-way: stop; the episodes left go to the skipped list as "hết chỗ"', () async {
    lib.answers['content://f/Tập 2.mp4'] = const Result.error(AppError(AppErrorKind.videoFull));
    final r = await videos.importFolder(VideoFolder(name: 'x', files: [
      _f('Tập 10.mp4'),
      _f('Tập 1.mp4'),
      _f('Tập 2.mp4'),
    ]));
    expect(lib.added, ['content://f/Tập 1.mp4', 'content://f/Tập 2.mp4'], reason: 'Tập 10 never tried');
    expect(r.added, 1);
    expect(r.skipped, [
      (name: 'Tập 2.mp4', reason: SkipReason.noSpace),
      (name: 'Tập 10.mp4', reason: SkipReason.noSpace),
    ]);
  });

  test('R-VD-8 Huỷ stops the episode in progress (its part goes) and keeps those done', () async {
    lib.beforeAdd = (path) async {
      if (path.endsWith('Tập 3.mp4')) {
        await videos.cancelFolder();
        lib.addAnswer = const Result.error(AppError(AppErrorKind.cancelled));
      }
    };
    final r = await videos.importFolder(VideoFolder(name: 'x', files: [
      for (var i = 1; i <= 5; i++) _f('Tập $i.mp4'),
    ]));
    expect(lib.cancelled, isTrue);
    expect((r.added, r.cancelled), (2, true));
    expect(r.skipped, isEmpty);
    expect(lib.videos.map((v) => v.title), ['Tập 1', 'Tập 2']);
    expect(lib.added.length, 3, reason: 'nothing after Huỷ');
  });

  test('R-VD-8 the folder picker: null when backed out', () async {
    expect(await videos.pickFolder(), isNull);
    lib.folder = const VideoFolder(name: 'Mèo Mun', files: []);
    expect((await videos.pickFolder())!.name, 'Mèo Mun');
    expect(await videos.list(), isA<List<VideoItem>>());
  });
}
