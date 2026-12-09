import 'dart:math';

import 'package:flutter_test/flutter_test.dart';
import 'package:glimmer_app/domain/models/control.dart';
import 'package:glimmer_app/domain/models/cursor.dart';
import 'package:glimmer_app/domain/use_cases/control_device_use_case.dart';
import 'package:glimmer_app/utils/result.dart';

import '../../../testing/fakes/fake_repositories.dart';

const _url = 'http://192.168.1.50';

Map<String, dynamic> _state({int stage = 5}) => {
  'fw': '0.33.0',
  'wifi': 'connected',
  'active_channel': 'Home',
  'paused': false,
  'screen_on': true,
  'cursor': {'port': 4210, 'x': 120, 'y': 120, 'shape': 1, 'shown': false},
  'power': 'on',
  if (stage > 0) 'input': {'mouse': 2, 'stage': stage},
};

void main() {
  late DeviceRig rig;
  late ControlDeviceUseCase control;
  setUp(() async {
    rig = await DeviceRig.create();
    control = ControlDeviceUseCase(device: rig.repo);
  });
  tearDown(() => rig.repo.dispose());

  test('R-DK-30 the device works the input out only from input.stage 5 (+ the mouse)', () async {
    await rig.connect(_url, _state(stage: 4));
    expect(control.deviceInput, isFalse);
    expect(await control.click(Cursor.home), isFalse);
    expect(rig.cursor.sent, isEmpty);
    await rig.connect(_url, _state());
    expect(control.deviceInput, isTrue);
  });

  test('R-DK-30 a click = 3 presses + 3 releases, one seq each; a move = one datagram', () async {
    await rig.connect(_url, _state());
    await control.mouse(const Cursor(x: 20, y: 225));
    await control.click(const Cursor(x: 20, y: 225), button: 2);
    final d = rig.cursor.sent.map((p) => p.datagram).toList();
    expect(d.map((p) => p[3]), [0, 2, 2, 2, 0, 0, 0]);
    expect({for (final p in d.sublist(1, 4)) (p[4] << 8) | p[5]}, hasLength(1));
    expect((d.first[6], d.first[7]), (20, 225));
  });

  test('R-DK-31 a key: 3 copies of G K 1 seq mods key', () async {
    await rig.connect(_url, _state());
    await control.key(ControlKey.altTab);
    final d = rig.cursor.sent.map((p) => p.datagram).toList();
    expect(d, hasLength(3));
    expect((d.first[0], d.first[1], d.first[5], d.first[6]), (0x47, 0x4B, 2, 1));
  });

  // The firmware's rule (cursor_core.h stillCurrent): a datagram counts when its seq is newer than the last one taken,
  // or ≥ 256 behind it (the app reopened); 0…255 behind = a late copy, dropped.
  bool deviceTakes(int seq, int last) {
    final ahead = (seq - last) & 0xFFFF;
    return (ahead != 0 && ahead < 0x8000) || ((last - seq) & 0xFFFF) >= 256;
  }

  int seqOf(List<int> d, {required bool key}) => key ? (d[3] << 8) | d[4] : (d[4] << 8) | d[5];

  test('R-DK-30 (L-16): the app reopened — its first key and click still count on the device', () async {
    await rig.connect(_url, _state());
    // Session 1: 40 keys and 40 clicks; the device remembers the last seq of each.
    final first = ControlDeviceUseCase(device: rig.repo, random: Random(1));
    for (var i = 0; i < 40; i++) {
      await first.key(ControlKey.escape);
      await first.click(Cursor.home);
    }
    final s1 = rig.cursor.sent.map((p) => p.datagram).toList();
    final lastKey = seqOf(s1.lastWhere((d) => d[1] == 0x4B), key: true);
    final lastMouse = seqOf(s1.lastWhere((d) => d[1] == 0x43), key: false);
    rig.cursor.sent.clear();

    // Session 2 (the app killed in the background and opened again): a new use case.
    final second = ControlDeviceUseCase(device: rig.repo, random: Random(2));
    await second.key(ControlKey.windows);
    await second.click(Cursor.home);
    final s2 = rig.cursor.sent.map((p) => p.datagram).toList();
    expect(deviceTakes(seqOf(s2.first, key: true), lastKey), isTrue, reason: 'the key is dropped as a late copy');
    expect(deviceTakes(seqOf(s2[3], key: false), lastMouse), isTrue, reason: 'the click is dropped as a late copy');
  });

  test('R-DK-5 brightness / night mode go to /api/settings; R-DK-21 power refused without the input firmware', () async {
    await rig.connect(_url, _state());
    rig.api.on(_url, 'POST', '/api/settings', {'ok': true});
    expect(await control.brightness(200), isA<Ok<ControlOutcome>>());
    await control.nightMode(2);
    expect(rig.posts('/api/settings').map((c) => c.body), [
      {'brightness': 100},
      {'nightMode': 2},
    ]);
    await rig.connect(_url, _state(stage: 0));
    expect(await control.power(false), isA<Error<PowerState>>());
  });
}
