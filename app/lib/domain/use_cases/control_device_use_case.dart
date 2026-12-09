import 'dart:math';

import '../../data/repositories/device/device_repository.dart';
import '../../utils/result.dart';
import '../models/app_error.dart';
import '../models/control.dart';
import '../models/cursor.dart';
import '../rules/control_rules.dart';
import '../rules/cursor_rules.dart';
import '../rules/typing_rules.dart';

/// The app remote (tab Điều khiển): the device is the computer (plan docs/tasks/2026-11-28-thiet-bi-la-may-tinh.md,
/// R-DK-30…33) — this sends the mouse and keys over UDP, the power button, and the few settings the screen has
/// (brightness, night mode); a command the firmware lacks is refused without sending (R-DK-3); no automatic retry
/// (R-DK-1).
class ControlDeviceUseCase {
  ControlDeviceUseCase({required DeviceRepository device, Random? random}) : _device = device {
    final r = random ?? Random();
    _cursorSeq = r.nextInt(0x10000);
    _keySeq = r.nextInt(0x10000);
  }

  final DeviceRepository _device;
  // L-16: the seqs start anywhere, not at 0. The device drops a datagram up to 255 behind the last one it took (a late
  // copy) and takes one further behind as "the app reopened" — counting from 0 again after a restart landed in that
  // window, and the first keys / clicks of the new session were dropped without a word.
  late int _cursorSeq;
  late int _keySeq;

  /// R-DK-3: what the connected firmware supports.
  ControlCaps get caps => controlCaps(_device.state);

  /// R-DK-30…33: the firmware works out the mouse, the keys and every window itself (`input.stage` ≥ 5) — the only
  /// way the app drives the device (older firmware: update it, R-DK-21).
  bool get deviceInput => (_device.state?.inputStage ?? 0) >= 5 && caps.mouse;

  Result<ControlOutcome>? _refuse(ControlCommand c) =>
      caps.supports(c) ? null : Result.error(AppError(AppErrorKind.controlUnsupported, detail: c.name));

  /// R-DK-7: the device never rotates — `autoRotate` off (sent only when [settings] still have it on).
  Future<Result<ControlOutcome>> stopRotation(Map<String, dynamic>? settings) async {
    if (!rotationOn(settings)) return const Result.ok(ControlOutcome());
    return _setting({'autoRotate': false});
  }

  /// R-DK-30: the pointer at [c] with [buttons] held (mouse v2). A button change goes out [mouseRepeats] times with
  /// one seq. False = not sent.
  Future<bool> mouse(Cursor c, {int buttons = 0, bool change = false}) async {
    if (!deviceInput) return false;
    _cursorSeq = (_cursorSeq + 1) & 0xFFFF;
    final p = mousePacket(_cursorSeq, c, buttons);
    var ok = false;
    for (var i = 0; i < (change ? mouseRepeats : 1); i++) {
      ok = await _device.sendCursor(p) || ok;
    }
    return ok;
  }

  /// R-DK-30: a click of button [button] (1 left, 2 right) at [c]: pressed, then let go.
  Future<bool> click(Cursor c, {int button = 1}) async {
    final down = await mouse(c, buttons: button, change: true);
    final up = await mouse(c, change: true);
    return down && up;
  }

  /// R-DK-31: key [key] to the device, [mouseRepeats] copies with one seq.
  Future<bool> key(ControlKey key) async {
    if (!deviceInput) return false;
    _keySeq = (_keySeq + 1) & 0xFFFF;
    final p = keyPacket(_keySeq, key);
    var ok = false;
    for (var i = 0; i < mouseRepeats; i++) {
      ok = await _device.sendCursor(p) || ok;
    }
    return ok;
  }

  /// R-DK-34: the device understands text (`input.stage` ≥ [textStage]).
  bool get textInput => deviceInput && (_device.state?.inputStage ?? 0) >= textStage;

  /// R-DK-34: [text] to the device as text datagrams (≤ [textChunk] bytes each), [mouseRepeats] copies with one seq.
  Future<bool> text(String text) async {
    if (!textInput || text.isEmpty) return false;
    var ok = true;
    for (final chunk in textChunks(text)) {
      _keySeq = (_keySeq + 1) & 0xFFFF;
      final p = textPacket(_keySeq, chunk);
      var sent = false;
      for (var i = 0; i < mouseRepeats; i++) {
        sent = await _device.sendCursor(p) || sent;
      }
      ok = ok && sent;
    }
    return ok;
  }

  /// R-DK-20: the power button. Refused without the firmware for it (R-DK-21).
  Future<Result<PowerState>> power(bool on) async {
    if (!deviceInput) return Result.error(AppError(AppErrorKind.controlUnsupported, detail: 'power'));
    return _device.setPower(on);
  }

  /// R-DK-2: take card [id] off the device screen; nothing is answered for the agent.
  Future<Result<ControlOutcome>> dismissCard(String id) async {
    final refused = _refuse(ControlCommand.dismissCard);
    if (refused != null) return refused;
    final r = await _device.clearCard(id);
    if (r is Error<void>) return Result.error(r.error);
    await _device.refresh();
    return const Result.ok(ControlOutcome());
  }

  /// R-DK-5: brightness 5…100, sent once on release like Cài đặt.
  Future<Result<ControlOutcome>> brightness(int pct) => _setting({'brightness': pct.clamp(5, 100)});

  /// Night mode of Cài đặt (`nightMode`): 0 off, 1 dim, 2 clock face, 3 dark.
  Future<Result<ControlOutcome>> nightMode(int mode) => _setting({'nightMode': mode});

  Future<Result<ControlOutcome>> _setting(Map<String, dynamic> change) async {
    final r = await _device.saveSettings(change);
    return switch (r) {
      Ok() => const Result.ok(ControlOutcome()),
      Error(:final error) => Result.error(error),
    };
  }
}
