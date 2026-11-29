import 'dart:convert';

import 'package:flutter_test/flutter_test.dart';
import 'package:glimmer_app/domain/models/control.dart';
import 'package:glimmer_app/domain/models/cursor.dart';
import 'package:glimmer_app/domain/use_cases/control_device_use_case.dart';
import 'package:glimmer_app/ui/control/view_models/control_view_model.dart';

import '../../../../testing/fakes/fake_repositories.dart';

const _url = 'http://192.168.1.50';

Map<String, dynamic> _state({int stage = 5, String menu = 'none', String power = 'on', String channel = 'Home'}) => {
  'fw': '0.33.0',
  'wifi': 'connected',
  'ip': '192.168.1.50',
  'time': 1795500000,
  'active_channel': channel,
  'skills_on': ['agent', 'weather', 'clock'],
  'paused': false,
  'screen_on': true,
  'menu': menu,
  'cursor': {'port': 4210, 'x': 120, 'y': 120, 'shape': 1, 'shown': false},
  'power': power,
  if (stage > 0) 'input': {'mouse': 2, 'stage': stage},
};

void main() {
  late DeviceRig rig;
  late ControlViewModel vm;
  var created = false;
  var now = DateTime(2026, 11, 29, 10);

  Future<ControlViewModel> make(Map<String, dynamic> state, {Map<String, dynamic>? settings}) async {
    await rig.connect(_url, state);
    rig.api.on(_url, 'GET', '/api/settings', settings ?? {'brightness': 50, 'nightMode': 0});
    final v = ControlViewModel(device: rig.repo, control: ControlDeviceUseCase(device: rig.repo), now: () => now);
    await v.reload();
    created = true;
    return v;
  }

  List<List<int>> sent() => [for (final p in rig.cursor.sent) p.datagram];

  setUp(() async {
    now = DateTime(2026, 11, 29, 10);
    rig = await DeviceRig.create();
  });
  tearDown(() {
    if (created) vm.dispose();
    created = false;
    rig.repo.dispose();
  });

  test('R-DK-17 the pointer starts in the middle; moves go as mouse v2, paced ~33 ms', () async {
    vm = await make(_state());
    expect((vm.cursor.px, vm.cursor.py), (120, 120));
    vm.movePointer(10, 0, const Duration(milliseconds: 100));
    vm.movePointer(10, 0, const Duration(milliseconds: 100));
    await Future<void>.delayed(Duration.zero);
    expect(sent(), hasLength(1), reason: 'paced');
    expect((sent().single[2], sent().single[3]), (2, 0));
    now = now.add(const Duration(milliseconds: 40));
    await Future<void>.delayed(const Duration(milliseconds: 50));
    expect(sent(), hasLength(2));
    expect(sent().last[6], vm.cursor.px);
  });

  test('R-DK-30 R-DK-31 clicks and keys go down as they are; nothing over HTTP', () async {
    vm = await make(_state());
    final posts = rig.api.calls.where((c) => c.method == 'POST').length;
    await vm.clickLeft();
    await vm.clickRight();
    await vm.pressKey(ControlKey.windows);
    expect(sent().where((d) => d[1] == 0x43).map((d) => d[3]), [1, 1, 1, 0, 0, 0, 2, 2, 2, 0, 0, 0]);
    expect(sent().where((d) => d[1] == 0x4B), hasLength(3));
    expect(rig.api.calls.where((c) => c.method == 'POST').length, posts);
  });

  test('menuOpen follows the device (the right mouse half drawn pressed)', () async {
    vm = await make(_state(menu: 'taskbar'));
    expect(vm.menuOpen, isTrue);
    rig.api.device(_url, _state());
    await rig.repo.refresh();
    expect(vm.menuOpen, isFalse);
  });

  test('R-DK-21 firmware that does not work the input out (stage < 5): locked, nothing sent', () async {
    vm = await make(_state(stage: 4));
    expect((vm.mouseReady, vm.pointerUsable), (false, false));
    vm.movePointer(10, 0, const Duration(milliseconds: 100));
    await vm.clickLeft();
    await vm.pressKey(ControlKey.enter);
    await vm.pressPower();
    expect(sent(), isEmpty);
    expect(rig.posts('/api/power'), isEmpty);
  });

  test('R-DK-20 power off: POST {on: false}; then the pointer sends nothing', () async {
    vm = await make(_state());
    rig.api.on(_url, 'POST', '/api/power', {'ok': true, 'power': 'shutting'});
    await vm.pressPower();
    expect(rig.posts('/api/power').single.body, {'on': false});
    expect(vm.pointerUsable, isFalse);
    vm.movePointer(10, 0, const Duration(milliseconds: 100));
    await vm.clickLeft();
    expect(sent(), isEmpty);
  });

  test('R-DK-5 brightness: sent once on release; R-DK-1 a refused night toggle shows the snackbar', () async {
    vm = await make(_state());
    rig.api.on(_url, 'POST', '/api/settings', {'ok': true});
    vm.dragBrightness(73);
    expect((vm.brightness, vm.dragging), (73, true));
    await vm.releaseBrightness();
    expect(rig.posts('/api/settings').single.body, {'brightness': 73});
    rig.api.gone(_url);
    rig.api.device(_url, _state());
    await vm.toggleNight();
    expect(vm.failed, ControlCommand.night);
    expect(vm.nightOn, isFalse);
  });

  test('R-DK-7 autoRotate still on is turned off once', () async {
    rig.api.on(_url, 'POST', '/api/settings', {'ok': true});
    vm = await make(_state(), settings: {'autoRotate': true, 'brightness': 50});
    expect(rig.posts('/api/settings').single.body, {'autoRotate': false});
    await vm.reload();
    expect(rig.posts('/api/settings'), hasLength(1));
  });

  test('R-DK-6 opening the tab reads the state and the settings at once', () async {
    vm = await make(_state());
    expect(rig.api.calls.where((c) => c.method == 'GET' && c.path == '/api/state'), isNotEmpty);
    expect(rig.api.calls.where((c) => c.method == 'GET' && c.path == '/api/settings'), isNotEmpty);
  });

  test('R-DK-34 the Bàn phím key is locked before input.stage 6', () async {
    vm = await make(_state());
    expect(vm.textReady, isFalse);
    vm.toggleKeyboard();
    expect(vm.typing, isFalse);
    await vm.typed('', 'a');
    expect(sent(), isEmpty);
  });

  test('R-DK-34 typing: letters go as G T, a Telex change as Backspace + text, a new line as Enter', () async {
    vm = await make(_state(stage: 6));
    expect(vm.textReady, isTrue);
    vm.toggleKeyboard();
    expect(vm.typing, isTrue);
    await vm.typed('', 'co');
    await vm.typed('co', 'cô');
    await vm.typed('cô', 'cô\n');
    final d = sent();
    expect(d.map((p) => String.fromCharCode(p[1])).join(), 'TTTKKKTTTKKK');
    expect(utf8.decode(d[0].sublist(6)), 'co');
    expect(d[3].sublist(5), [0, 10], reason: 'Backspace');
    expect(utf8.decode(d[6].sublist(6)), 'ô');
    expect(d[9].sublist(5), [0, 2], reason: 'Enter');
    expect(vm.sentText, 'cô ');
    vm.toggleKeyboard();
    expect(vm.typing, isFalse);
  });

  test('R-DK-34 the keyboard closes when the pointer stops working', () async {
    vm = await make(_state(stage: 6));
    vm.toggleKeyboard();
    expect(vm.typing, isTrue);
    await rig.connect(_url, _state(stage: 6, power: 'off'));
    expect(vm.typing, isFalse);
  });
}
