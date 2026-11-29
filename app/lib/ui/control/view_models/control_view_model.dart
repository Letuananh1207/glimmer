import 'dart:async';

import 'package:flutter/foundation.dart';

import '../../../data/repositories/device/device_repository.dart';
import '../../../domain/models/app_error.dart';
import '../../../domain/models/attention_card.dart';
import '../../../domain/models/control.dart';
import '../../../domain/models/cursor.dart';
import '../../../domain/models/device_state.dart';
import '../../../domain/rules/board_rules.dart';
import '../../../domain/rules/control_rules.dart' as rules;
import '../../../domain/rules/cursor_rules.dart';
import '../../../domain/rules/typing_rules.dart';
import '../../../domain/use_cases/control_device_use_case.dart';
import '../../../utils/result.dart';
import '../../../utils/safe_notifier.dart';

/// Whole-screen situation of the remote (screen_specs §8 `setup` / `offline`).
enum ControlMode { normal, setup, offline }

/// Điều khiển (tab 1, screen_specs §8, design 2026-11-27.10): the device is the computer (plan
/// docs/tasks/2026-11-28-thiet-bi-la-may-tinh.md, R-DK-30…33) — the app is its mouse, keyboard and power button. The
/// pointer moves here and goes down over UDP; clicks and keys go down as they are; the device works out what they do.
/// Besides: brightness, the night mode, the agent card holding the screen (R-DK-2), the Số liệu screen.
class ControlViewModel extends ChangeNotifier with SafeNotifier {
  ControlViewModel({
    required DeviceRepository device,
    required ControlDeviceUseCase control,
    DateTime Function() now = DateTime.now,
    this.failureFor = const Duration(seconds: 6),
  }) : _device = device,
       _control = control,
       _now = now {
    _device.addListener(_onDevice);
    _onDevice();
    unawaited(reload());
  }

  final DeviceRepository _device;
  final ControlDeviceUseCase _control;
  final DateTime Function() _now;

  /// How long the "not done" snackbar stays.
  final Duration failureFor;

  /// ~30 datagrams a second at most (R-DK-17).
  static const pointerSendEvery = Duration(milliseconds: 33);

  /// How soon after a click / key the app reads what the device did (its menu, the power, the card).
  static const syncAfterInput = Duration(milliseconds: 250);

  Map<String, dynamic>? _settings;
  int? _pendingNight;
  int? _brightness;
  double? _drag;
  ControlCommand? _sending;
  ControlCommand? _failed;
  Future<void> Function()? _retry;
  Timer? _failureTimer;
  DateTime? _lastOk;
  int _lastNight = 2;
  bool _rotationStopped = false;

  Cursor _cursor = Cursor.home;
  PowerState? _pendingPower;
  DateTime? _cursorSentAt;
  Timer? _cursorTimer;
  Timer? _syncTimer;

  // ── what the device shows ──

  DeviceState? get state => _device.state;
  ControlCaps get caps => _control.caps;

  ControlMode get mode {
    final s = _device.state;
    if (s != null && _device.error?.kind == AppErrorKind.unreachable) return ControlMode.offline;
    if (s != null && s.inSetupMode) return ControlMode.setup;
    return ControlMode.normal;
  }

  /// Seconds since the device last answered (offline banner).
  int get offlineForS => _lastOk == null ? 0 : _now().difference(_lastOk!).inSeconds;

  String get _channel => _device.state?.activeChannel ?? '';

  /// Skill of the window on the device (Số liệu opens at its tab); null = desktop / system window.
  String? get channelSkill => _channel.isEmpty || _channel == 'Home' ? null : rules.channelSkill(_channel);

  bool get _screenOff => !(_device.state?.screenOn ?? true);
  bool get _nightFace => _device.state?.nightFace ?? false;

  /// `nightMode` of Cài đặt ≠ 0 (the Chế độ đêm toggle).
  bool get nightOn => (_pendingNight ?? (_settings?['nightMode'] as num?)?.toInt() ?? 0) != 0;

  /// The agent card holding the device screen (HoldCardPanel), or null.
  AttentionCard? get holding => rules.holdingCard(_device.state, _device.cards);

  String? get badge => badgeText(agentsWaiting(_device.cards));

  /// A command is on its way.
  bool get sending => _sending != null;

  /// The last command the device did not take (snackbar), or null.
  ControlCommand? get failed => _failed;

  /// Brightness shown (5…100): the dragged value while dragging, else the device's.
  int get brightness =>
      (_drag ?? (_brightness ?? (_settings?['brightness'] as num?)?.toInt() ?? 50).toDouble()).round();
  bool get dragging => _drag != null;

  String get firmware => _device.state?.fw ?? '';

  /// A context menu / Start is open on the device (the right mouse half drawn pressed).
  bool get menuOpen => (_device.state?.menu ?? 'none') != 'none';

  Cursor get cursor => _cursor;

  /// The "computer": the power button pressed and on its way, else the device's (old firmware: always on).
  PowerState get power => _pendingPower ?? _device.state?.power ?? PowerState.on;

  /// R-DK-30…33: the firmware works out the mouse and keys itself — the only way the app drives it now (older firmware
  /// → banner "update the firmware", everything locked, R-DK-21).
  bool get deviceInput => _control.deviceInput;

  /// R-DK-21: the mouse, keyboard and power button work (firmware with them, connected).
  bool get mouseReady => mode == ControlMode.normal && deviceInput;

  /// Pointer and keys do something: the computer on, the screen lit, not the night face.
  bool get pointerUsable => mouseReady && power.running && !_screenOff && !_nightFace;

  /// R-DK-19 (design 2026-11-29.15): Ctrl+Alt+Del, Backspace, Delete work — the firmware has Trình quản lý tác vụ and
  /// Explorer (`taskmgr`, `explorer` in `/api/state`).
  bool get programKeys {
    final p = _device.state?.xpPrograms;
    return p != null && p.taskMgr && p.explorer;
  }

  /// R-DK-34: the device understands text (`input.stage` ≥ 6); else the Bàn phím key is dim "cần cập nhật".
  bool get textReady => _control.textInput;

  bool _typing = false;
  String _sent = '';

  /// R-DK-34: the phone's keyboard is up (TypingStrip shown) — only while the pointer works.
  bool get typing => _typing && pointerUsable && textReady;

  /// The end of what was sent (the ĐÃ GỬI box).
  String get sentText => _sent;

  // ── the device's state ──

  void _onDevice() {
    final s = _device.state;
    if (s != null && _device.error == null) _lastOk = _now();
    notifyListeners();
  }

  /// R-DK-6: read the device state and its settings now.
  Future<void> reload() async {
    await _device.refresh();
    final r = await _device.settings();
    if (r is Ok<Map<String, dynamic>>) {
      _settings = r.value;
      final n = (r.value['nightMode'] as num?)?.toInt() ?? 0;
      if (n != 0) _lastNight = n;
      await _stopRotation();
    }
    notifyListeners();
  }

  /// R-DK-7: the device never rotates — `autoRotate` off (sent only when the settings still have it on).
  Future<void> _stopRotation() async {
    if (_rotationStopped || mode != ControlMode.normal || !rules.rotationOn(_settings)) return;
    _rotationStopped = true;
    final r = await _control.stopRotation(_settings);
    if (r is Ok<ControlOutcome>) _settings = {...?_settings, 'autoRotate': false};
  }

  // ── mouse, keyboard, power (R-DK-17, R-DK-20, R-DK-30…33) ──

  /// The finger moved ([dx], [dy]) dp on the trackpad in [dt]: the pointer follows; the device lights what is under it.
  void movePointer(double dx, double dy, Duration dt) {
    if (!pointerUsable) return;
    _cursor = moveCursor(_cursor, dx, dy, dt);
    _sendPointer();
  }

  /// The latest pointer now, or once [pointerSendEvery] has passed since the last datagram.
  void _sendPointer() {
    final last = _cursorSentAt;
    final wait = last == null ? Duration.zero : pointerSendEvery - _now().difference(last);
    if (wait <= Duration.zero) {
      _cursorTimer?.cancel();
      _cursorTimer = null;
      _cursorSentAt = _now();
      unawaited(_control.mouse(_cursor));
    } else {
      _cursorTimer ??= Timer(wait, () {
        _cursorTimer = null;
        _sendPointer();
      });
    }
  }

  /// R-DK-30: a left click (a tap on the trackpad or its left button) where the pointer is.
  Future<void> clickLeft() async {
    if (!pointerUsable) return;
    await _control.click(_cursor);
    _syncSoon();
  }

  /// R-DK-31: a right click.
  Future<void> clickRight() async {
    if (!pointerUsable) return;
    await _control.click(_cursor, button: 2);
    _syncSoon();
  }

  /// R-DK-31: a key of the KeyPad.
  Future<void> pressKey(ControlKey key) async {
    if (!pointerUsable || (key.needsPrograms && !programKeys)) return;
    await _control.key(key);
    _syncSoon();
  }

  /// R-DK-34: the Bàn phím key — opens the phone's keyboard, or closes it.
  void toggleKeyboard() {
    if (typing) return closeKeyboard();
    if (!pointerUsable || !textReady) return;
    _typing = true;
    _sent = '';
    notifyListeners();
  }

  /// R-DK-34: Xong, or the keyboard went down.
  void closeKeyboard() {
    if (!_typing) return;
    _typing = false;
    notifyListeners();
  }

  /// R-DK-34: the hidden field went from [before] to [after] — Backspace for what was taken back, the new letters as
  /// text, a new line as Enter.
  Future<void> typed(String before, String after) async {
    if (!typing) return;
    final e = diffTyping(before, after);
    if (e.isEmpty) return;
    _sent = sentTail(_sent, e);
    notifyListeners();
    for (var i = 0; i < e.erase; i++) {
      await _control.key(ControlKey.backspace);
    }
    final lines = e.insert.split('\n');
    for (var i = 0; i < lines.length; i++) {
      if (i > 0) await _control.key(ControlKey.enter);
      if (lines[i].isNotEmpty) await _control.text(lines[i]);
    }
    _syncSoon();
  }

  void _syncSoon() {
    _syncTimer?.cancel();
    _syncTimer = Timer(syncAfterInput, () => unawaited(_device.refresh()));
  }

  /// R-DK-20: the power button. Off → the device shuts down, the pointer and keys stop. On → it boots, the pointer in
  /// the middle.
  Future<void> pressPower() async {
    if (!mouseReady) return;
    final on = !(power == PowerState.on || power == PowerState.booting);
    _pendingPower = on ? PowerState.booting : PowerState.shutting;
    if (on) {
      _cursor = Cursor.home;
      _cursorSentAt = null;
    }
    notifyListeners();
    await _control.power(on);
    _pendingPower = null;
    notifyListeners();
  }

  // ── commands ──

  /// Runs [send]; a miss (refused / no answer) shows the snackbar with "Thử lại" (R-DK-1: no automatic retry).
  Future<void> _run(ControlCommand c, Future<Result<ControlOutcome>> Function() send) async {
    _sending = c;
    _clearFailure();
    notifyListeners();
    final r = await send();
    _sending = null;
    final miss = switch (r) {
      Ok(:final value) => !value.matched,
      Error() => true,
    };
    if (miss) {
      _pendingNight = null;
      _brightness = null;
      _failed = c;
      _retry = () => _run(c, send);
      _failureTimer?.cancel();
      _failureTimer = Timer(failureFor, () {
        _clearFailure();
        notifyListeners();
      });
    }
    notifyListeners();
  }

  void _clearFailure() {
    _failureTimer?.cancel();
    _failureTimer = null;
    _failed = null;
    _retry = null;
  }

  /// Snackbar "Thử lại": the user sends the failed command again.
  Future<void> retry() async {
    final r = _retry;
    if (r != null) await r();
  }

  void dismissFailure() {
    _clearFailure();
    notifyListeners();
  }

  bool _can(ControlCommand c) => caps.supports(c) && !sending;

  /// Chế độ đêm: `nightMode` 0 ↔ the last mode used (default 2, clock face).
  Future<void> toggleNight() async {
    if (!_can(ControlCommand.night)) return;
    final mode = nightOn ? 0 : _lastNight;
    _pendingNight = mode;
    await _run(ControlCommand.night, () async {
      final r = await _control.nightMode(mode);
      if (r is Ok<ControlOutcome>) {
        _settings = {...?_settings, 'nightMode': mode};
        _pendingNight = null;
      }
      return r;
    });
  }

  /// Brightness thumb moved (only the app changes, R-DK-5).
  void dragBrightness(double pct) {
    _drag = pct.clamp(5, 100).toDouble();
    notifyListeners();
  }

  /// Thumb released: send once (R-DK-5); a refusal puts the old value back.
  Future<void> releaseBrightness() async {
    final v = _drag?.round();
    _drag = null;
    if (v == null || sending) {
      notifyListeners();
      return;
    }
    _brightness = v;
    await _run(ControlCommand.brightness, () async {
      final r = await _control.brightness(v);
      if (r is Ok<ControlOutcome>) _settings = {...?_settings, 'brightness': v};
      return r;
    });
    _brightness = null;
  }

  /// "Bỏ thẻ khỏi màn" (R-DK-2): removes the holding card from the device screen only.
  Future<void> dismissCard() async {
    final card = holding;
    if (card == null || !_can(ControlCommand.dismissCard)) return;
    await _run(ControlCommand.dismissCard, () => _control.dismissCard(card.id));
  }

  @override
  void dispose() {
    _device.removeListener(_onDevice);
    _failureTimer?.cancel();
    _cursorTimer?.cancel();
    _syncTimer?.cancel();
    super.dispose();
  }
}
