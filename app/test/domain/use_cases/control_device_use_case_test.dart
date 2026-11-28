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
