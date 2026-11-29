import 'dart:convert';

import 'package:flutter_test/flutter_test.dart';
import 'package:glimmer_app/domain/models/app_error.dart';
import 'package:glimmer_app/domain/models/video_item.dart';
import 'package:glimmer_app/domain/use_cases/video_library_use_case.dart';
import 'package:glimmer_app/domain/use_cases/video_playback_use_case.dart';
import 'package:glimmer_app/utils/result.dart';

import '../../../testing/fakes/fake_repositories.dart';

const _url = 'http://192.168.1.50';

Map<String, dynamic> _state({bool media = true}) => {
  'fw': '0.26.0',
  'ip': '192.168.1.50',
  'skills': ['agent', 'fun'],
  'skills_on': ['agent', 'fun'],
  'photo_source': {'state': 'online', 'remote': false, 'index': 0, 'count': 0},
  if (media) 'media': {'state': 'none'},
};

void main() {
  late DeviceRig rig;
  late FakeVideoLibraryRepository lib;
  late FakeVideoPlayerRepository player;
  late FakePhotoServerRepository server;
  late VideoPlaybackUseCase pb;
  late VideoLibraryUseCase videos;
  var now = DateTime(2026, 11, 29, 20);

  setUp(() async {
    rig = await DeviceRig.create();
    lib = FakeVideoLibraryRepository();
    player = FakeVideoPlayerRepository();
    server = FakePhotoServerRepository();
    now = DateTime(2026, 11, 29, 20);
    pb = VideoPlaybackUseCase(device: rig.repo, library: lib, player: player, server: server, now: () => now);
    videos = VideoLibraryUseCase(library: lib, playback: pb);
    rig.api.on(_url, 'POST', '/api/media', {'ok': true});
    await videos.add(path: '/a.mp4', title: 'Mèo con');
    await videos.add(path: '/b.mp4', title: 'Biển');
  });
  tearDown(() async {
    await pb.dispose();
    rig.repo.dispose();
  });

  Future<ServedVideo> ask(String what, [Map<String, String> q = const {}]) async {
    final r = await server.videoRoute!(what, q);
    await Future<void>.delayed(Duration.zero);   // a command runs after its answer
    await Future<void>.delayed(Duration.zero);
    return r;
  }

  test('R-VD-4 the device lists the videos and gets the frame of the sound\'s position', () async {
    await rig.connect(_url, _state());
    expect(utf8.decode((await ask('list')).body), '2\t30\tBiển\n1\t30\tMèo con\n');
    final none = await ask('frame');
    expect(none.status, 204);
    expect(none.headers['X-State'], 'stop');
    await pb.play(1);
    player.positionMs = 12340;
    final f = await ask('frame');
    expect(f.status, 200);
    expect(f.type, 'image/jpeg');
    expect(f.body.sublist(2), [123, 0]);   // frame 123 of video 1
    expect(f.headers, {'X-State': 'play', 'X-Id': '1', 'X-Pos': '12340', 'X-Dur': '30000', 'X-Buffer': '100'});
  });

  test('R-VD-7 ▶ in the app plays and tells the device; a firmware without media is not asked', () async {
    await rig.connect(_url, _state());
    expect(pb.deviceCanPlay, isTrue);
    await pb.play(2);
    expect(player.log, ['load /videos/2/src.mp4', 'play']);
    expect(rig.posts('/api/media').single.body, {'play': 2});
    await rig.connect(_url, _state(media: false));
    expect(pb.deviceCanPlay, isFalse);
    await pb.play(1);
    expect(rig.posts('/api/media'), hasLength(1));
  });

  test('R-VD-5 the device\'s commands and the app\'s change one playback', () async {
    await rig.connect(_url, _state());
    expect((await ask('cmd', {'do': 'play', 'id': '1'})).status, 200);
    expect(rig.posts('/api/media'), isEmpty);   // the device asked: it already shows it
    expect(pb.playback.state, PlayState.play);
    await ask('cmd', {'do': 'pause'});
    expect(pb.playback.state, PlayState.pause);
    expect(player.playing, isFalse);
    await pb.resume();   // the app's button
    expect(pb.playback.state, PlayState.play);
    await ask('cmd', {'do': 'seek', 'pos': '999999'});
    expect(player.positionMs, 30000);   // kept in the video
    await ask('cmd', {'do': 'vol', 'v': '40'});
    expect((player.volume, pb.playback.volume), (40, 40));
    await ask('cmd', {'do': 'mute', 'on': '1'});
    expect(player.muted, isTrue);
    await ask('cmd', {'do': 'loop', 'on': '1'});
    expect(player.looping, isTrue);
    expect((await ask('cmd', {'do': 'jump'})).status, 400);
    await ask('cmd', {'do': 'stop'});
    expect(pb.playback.id, 0);
    expect((await ask('frame')).status, 204);
  });

  test('R-VD-5 the end: without Lặp lại the device gets end, then nothing', () async {
    await rig.connect(_url, _state());
    await pb.play(1);
    player.positionMs = 30000;
    player.emit(playing: false, completed: true);
    expect(pb.playback.state, PlayState.end);
    final f = await ask('frame');
    expect((f.status, f.headers['X-State']), (204, 'end'));
  });

  test('R-VD-6 the device stops asking while it plays → lost after 5 s, the sound pauses; Thử lại', () async {
    await rig.connect(_url, _state());
    await pb.play(1);
    await ask('frame');
    now = now.add(const Duration(seconds: 4));
    await Future<void>.delayed(const Duration(milliseconds: 1100));
    expect(pb.playback.deviceLost, isFalse);
    now = now.add(const Duration(seconds: 2));
    await Future<void>.delayed(const Duration(milliseconds: 1100));
    expect(pb.playback.deviceLost, isTrue);
    expect(player.playing, isFalse);
    expect(await pb.retry(), isA<Ok<void>>());
    expect(pb.playback.deviceLost, isFalse);
    expect(player.playing, isTrue);
    expect(rig.posts('/api/media'), hasLength(2));
  });

  test('R-VD-6 the device heartbeat (peek) while it draws nothing keeps it found, no picture sent', () async {
    await rig.connect(_url, _state());
    await pb.play(1);
    for (var i = 0; i < 3; i++) {
      now = now.add(const Duration(seconds: 3));
      final h = await ask('frame', {'peek': '1'});
      expect((h.status, h.body.length, h.headers['X-State']), (204, 0, 'play'));
    }
    await Future<void>.delayed(const Duration(milliseconds: 1100));
    expect(pb.playback.deviceLost, isFalse);
    expect(player.playing, isTrue);
  });

  test('R-VD-2 deleting the video that plays stops it first; R-VD-3 errors pass through', () async {
    await rig.connect(_url, _state());
    await pb.play(2);
    await videos.remove(2);
    expect(pb.playback.id, 0);
    expect(player.log.last, 'stop');
    expect(lib.removed, [2]);
    lib.addAnswer = const Result.error(AppError(AppErrorKind.videoFormat));
    final r = await videos.add(path: '/x.avi', title: 'x');
    expect(((r as Error).error as AppError).kind, AppErrorKind.videoFormat);
    expect((await videos.list()).map((v) => v.id), [1]);
  });
}
