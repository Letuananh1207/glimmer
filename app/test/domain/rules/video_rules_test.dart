import 'package:flutter_test/flutter_test.dart';
import 'package:glimmer_app/domain/models/video_folder.dart';
import 'package:glimmer_app/domain/models/video_item.dart';
import 'package:glimmer_app/domain/rules/video_rules.dart';

VideoItem _v(int id, {String title = 'v', int dur = 30000}) => VideoItem(
  id: id,
  title: title,
  added: DateTime(2026, 11, 29).add(Duration(minutes: id)),
  durationMs: dur,
  bytes: 1000,
  frames: frameCount(dur),
);

void main() {
  test('R-VD-2 newest first; ids never reused', () {
    expect(videoOrder([_v(1), _v(3), _v(2)]).map((v) => v.id), [3, 2, 1]);
    expect(nextVideoId([_v(1), _v(2)], 0), 3);
    expect(nextVideoId([_v(1)], 7), 8); // 2..7 were deleted: not given again
  });

  test('R-VD-3 10 frames a second, 160×120 ≤ 10 KB', () {
    expect(frameCount(30000), 300);
    expect(frameCount(30050), 301);
    expect(frameCount(0), 0);
    expect((frameWidth, frameHeight, frameMaxBytes), (160, 120, 10240));
  });

  test('R-VD-4 the list for the device and the frame of now', () {
    final t = listText([_v(1, title: 'Mèo con', dur: 72000), _v(2, title: 'Biển\tNha Trang', dur: 296400)]);
    expect(t, '2\t296\tBiển Nha Trang\n1\t72\tMèo con\n');
    expect(listText([for (var i = 1; i <= 20; i++) _v(i)]).split('\n').where((l) => l.isNotEmpty).length, 16);
    expect(frameIndex(12340, 300), 123);
    expect(frameIndex(99999, 300), 299);
    expect(frameIndex(-5, 300), 0);
    expect(frameIndex(100, 0), -1);
    final h = frameHeaders(const Playback(id: 3, state: PlayState.play, posMs: 1200, durMs: 30000));
    expect(h, {'X-State': 'play', 'X-Id': '3', 'X-Pos': '1200', 'X-Dur': '30000', 'X-Buffer': '100'});
  });

  test('R-VD-5 commands from the device; seek clamped; the end with / without Lặp lại', () {
    expect((parseCommand({'do': 'play', 'id': '7'}) as PlayCommand).id, 7);
    expect(parseCommand({'do': 'play'}), isNull);
    expect(parseCommand({'do': 'pause'}), isA<PauseCommand>());
    expect((parseCommand({'do': 'seek', 'pos': '15000'}) as SeekCommand).posMs, 15000);
    expect((parseCommand({'do': 'vol', 'v': '140'}) as VolumeCommand).volume, 100);
    expect((parseCommand({'do': 'mute', 'on': '1'}) as MuteCommand).on, isTrue);
    expect((parseCommand({'do': 'loop', 'on': '0'}) as LoopCommand).on, isFalse);
    expect(parseCommand({'do': 'dance'}), isNull);
    expect(clampSeek(999999, 30000), 30000);
    expect(clampSeek(-3, 30000), 0);
    const p = Playback(id: 1, state: PlayState.play, posMs: 30000, durMs: 30000);
    expect(atEnd(p).state, PlayState.end);
    expect(atEnd(p.copyWith(loop: true)).state, PlayState.play);
    expect(atEnd(p.copyWith(loop: true)).posMs, 0);
  });

  test('R-VD-6 the device is lost after 5 s without asking while it plays', () {
    final t0 = DateTime(2026, 11, 29, 20);
    const play = Playback(id: 1, state: PlayState.play);
    expect(deviceLost(play, t0, t0.add(const Duration(seconds: 4))), isFalse);
    expect(deviceLost(play, t0, t0.add(const Duration(seconds: 6))), isTrue);
    expect(deviceLost(play.copyWith(state: PlayState.pause), t0, t0.add(const Duration(seconds: 60))), isFalse);
    expect(deviceLost(play, null, t0), isFalse);
  });

  test('clock and size texts', () {
    expect(clockText(296000), '04:56');
    expect(clockText(3723000), '1:02:03');
    expect(sizeText(840 * 1024), '840 KB');
    expect(sizeText(12 * 1024 * 1024), '12 MB');
    expect(sizeText(1536 * 1024), '1.5 MB');
  });

  group('R-VD-8 Thêm cả thư mục', () {
    test('natural name order: Tập 2 before Tập 10, leading zeros and case do not matter', () {
      final names = ['Tập 10.mp4', 'tập 2.mp4', 'Tập 1.mp4', 'Tập 02b.mp4', 'Mèo Mun – Tập 03.mp4', 'Mèo Mun – Tập 12.mp4'];
      expect(naturalSorted(names, (n) => n), [
        'Mèo Mun – Tập 03.mp4',
        'Mèo Mun – Tập 12.mp4',
        'Tập 1.mp4',
        'tập 2.mp4',
        'Tập 02b.mp4',
        'Tập 10.mp4',
      ]);
      expect(naturalCompare('a9', 'a10'), lessThan(0));
      expect(naturalCompare('x', 'x'), 0);
    });

    test('a video by its MIME type, else by its extension when the type says nothing', () {
      expect(isVideoFile('Tập 1.mkv', 'video/x-matroska'), isTrue);
      expect(isVideoFile('ghi chú.txt', 'text/plain'), isFalse);
      expect(isVideoFile('bìa.jpg', 'image/jpeg'), isFalse);
      expect(isVideoFile('Tập 2.mp4', null), isTrue);
      expect(isVideoFile('Tập 3.webm', 'application/octet-stream'), isTrue);
      expect(isVideoFile('README', null), isFalse);
    });

    test('a title is the name without its extension; the folder % counts the episodes done', () {
      expect(videoTitleOf('Mèo Mun – Tập 02.mp4'), 'Mèo Mun – Tập 02');
      expect(videoTitleOf('.hidden'), '.hidden');
      const p = FolderProgress(folder: 'Mèo Mun', index: 3, total: 13, file: 'Tập 03.mp4', filePct: 42, done: 2);
      expect(p.percent, 18);   // (2 × 100 + 42) / 13
    });
  });
}
