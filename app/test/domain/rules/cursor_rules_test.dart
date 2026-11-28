import 'package:flutter_test/flutter_test.dart';
import 'package:glimmer_app/domain/models/cursor.dart';
import 'package:glimmer_app/domain/rules/cursor_rules.dart';

void main() {
  group('R-DK-17 pointer moves', () {
    test('a fresh app puts it in the middle', () {
      expect(Cursor.home.px, 120);
      expect(Cursor.home.py, 120);
      expect(Cursor.home.shape, CursorShape.arrow);
    });

    test('kept on the screen: (230, 100) + 40 to the right → (239, 100)', () {
      final c = moveCursor(const Cursor(x: 230, y: 100), 40, 0, const Duration(milliseconds: 16));
      expect(c.px, 239);
      expect(c.py, 100);
      final d = moveCursor(const Cursor(x: 3, y: 3), -50, -50, const Duration(milliseconds: 16));
      expect((d.px, d.py), (0, 0));
    });

    test('a quick swipe goes further than the same distance slowly', () {
      final slow = moveCursor(Cursor.home, 10, 0, const Duration(milliseconds: 100));
      final fast = moveCursor(Cursor.home, 10, 0, const Duration(milliseconds: 5));
      expect(fast.x - 120, greaterThan(slow.x - 120));
      expect(slow.x - 120, closeTo(10 * cursorGain, 0.7)); // slow ≈ the resting gain
    });

    test('slow moves add up as fractions', () {
      var c = Cursor.home;
      for (var i = 0; i < 4; i++) {
        c = moveCursor(c, 0.6, 0, const Duration(milliseconds: 50));
      }
      expect(c.px, 121);
    });
  });

  group('R-DK-17 pointer shape', () {

  });

  group('R-DK-18 menu hover index', () {
  });

  group('R-DK-17 datagram', () {
  });

  test('R-DK-30 mouse v2: G C 2 buttons seq16 x y (firmware input_core.h)', () {
    expect(mousePacket(0x0102, const Cursor(x: 10, y: 20), 3), [0x47, 0x43, 2, 3, 1, 2, 10, 20]);
    expect(mouseRepeats, 3);
  });

  test('R-DK-31 keys: G K 1 seq16 mods key', () {
    expect(keyPacket(5, ControlKey.altF4), [0x47, 0x4B, 1, 0, 5, 2, 8]);
    expect(keyPacket(6, ControlKey.windows), [0x47, 0x4B, 1, 0, 6, 0, 11]);
    expect(keyPacket(7, ControlKey.altTab), [0x47, 0x4B, 1, 0, 7, 2, 1]);
    // Design 2026-11-29.15: Ctrl+Alt+Del = Ctrl|Alt + Delete, Shift+Tab = Shift + Tab, Backspace 10, Delete 9.
    expect(keyPacket(8, ControlKey.ctrlAltDel), [0x47, 0x4B, 1, 0, 8, 3, 9]);
    expect(keyPacket(9, ControlKey.shiftTab), [0x47, 0x4B, 1, 0, 9, 4, 1]);
    expect(keyPacket(10, ControlKey.backspace), [0x47, 0x4B, 1, 0, 10, 0, 10]);
    expect(keyPacket(11, ControlKey.delete), [0x47, 0x4B, 1, 0, 11, 0, 9]);
  });
}
