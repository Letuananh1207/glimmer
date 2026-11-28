// The mouse pointer and keys (R-DK-17, R-DK-30…31): moving the pointer from the trackpad, and the UDP datagrams the
// device works the mouse / keys out from (firmware src/data/input_core.h — keep the two in step).
import 'dart:math' as math;
import 'dart:typed_data';

import '../models/cursor.dart';

/// Last device pixel each way.
const cursorMax = 239.0;

/// Device pixels per dp of finger travel at rest, how much a quick swipe adds, and the speed (dp per ms) past which
/// it adds no more: a slow drag aims, a flick crosses the screen (R-DK-17).
const cursorGain = 0.5, cursorAccel = 1.2, cursorFastDpPerMs = 2.0;

/// The pointer after the finger moved ([dx], [dy]) dp in [dt]; kept on the screen.
Cursor moveCursor(Cursor c, double dx, double dy, Duration dt) {
  final ms = math.max(dt.inMicroseconds / 1000, 1.0);
  final speed = math.min(math.sqrt(dx * dx + dy * dy) / ms, cursorFastDpPerMs);
  final gain = cursorGain * (1 + cursorAccel * speed);
  return c.copyWith(x: (c.x + dx * gain).clamp(0.0, cursorMax), y: (c.y + dy * gain).clamp(0.0, cursorMax));
}

/// R-DK-30: mouse datagram v2 (firmware `input_core.h`) — the buttons held instead of the shape (the device picks
/// it): `'G' 'C' 2 buttons seqHi seqLo x y`; [buttons] bit 0 left, bit 1 right.
Uint8List mousePacket(int seq, Cursor c, int buttons) =>
    Uint8List.fromList([0x47, 0x43, 2, buttons & 3, (seq >> 8) & 0xFF, seq & 0xFF, c.px, c.py]);

/// R-DK-31: key datagram (firmware `input_core.h`): `'G' 'K' 1 seqHi seqLo mods key`; mods bit 0 Ctrl, 1 Alt, 2 Shift.
Uint8List keyPacket(int seq, ControlKey key) {
  final (mods, code) = keyCode(key);
  return Uint8List.fromList([0x47, 0x4B, 1, (seq >> 8) & 0xFF, seq & 0xFF, mods, code]);
}

/// R-DK-31: the app's key → (mods, the firmware's key code).
(int, int) keyCode(ControlKey key) => switch (key) {
  ControlKey.tab => (0, 1),
  ControlKey.enter => (0, 2),
  ControlKey.escape => (0, 3),
  ControlKey.up => (0, 4),
  ControlKey.down => (0, 5),
  ControlKey.left => (0, 6),
  ControlKey.right => (0, 7),
  ControlKey.altF4 => (2, 8),
  ControlKey.altTab => (2, 1),
  ControlKey.windows => (0, 11),
  ControlKey.ctrlAltDel => (3, 9),
  ControlKey.shiftTab => (4, 1),
  ControlKey.backspace => (0, 10),
  ControlKey.delete => (0, 9),
};

/// R-DK-30: a button change goes out this many times with one seq (UDP may drop one; the device takes it once).
const mouseRepeats = 3;

