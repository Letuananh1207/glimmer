import 'dart:convert';

import 'package:flutter_test/flutter_test.dart';
import 'package:glimmer_app/domain/rules/typing_rules.dart';

void main() {
  test('R-DK-34 diffTyping: new letters typed, a Telex change = Backspace + the new letter', () {
    expect(diffTyping('', 'ab'), const TypingEdit(0, 'ab'));
    expect(diffTyping('co', 'cô'), const TypingEdit(1, 'ô'));
    expect(diffTyping('tiếng', 'tiến'), const TypingEdit(1, ''));
    expect(diffTyping('viet', 'việt'), const TypingEdit(2, 'ệt'));
    expect(diffTyping('a', 'a').isEmpty, isTrue);
  });

  test('R-DK-34 textChunks: ≤ 32 bytes, never a letter cut in two', () {
    final s = 'ệ' * 20; // 3 bytes each
    final chunks = textChunks(s);
    expect(chunks.map((c) => c.length), [30, 30]);
    expect(chunks.map(utf8.decode).join(), s);
    expect(textChunks('abc').single, utf8.encode('abc'));
    expect(textChunks(''), isEmpty);
  });

  test("R-DK-34 textPacket: 'G' 'T' 1 seqHi seqLo len bytes", () {
    final p = textPacket(0x0102, utf8.encode('hé'));
    expect(p, [0x47, 0x54, 1, 1, 2, 3, 0x68, 0xC3, 0xA9]);
  });

  test('R-DK-34 sentTail keeps the end, a new line shown as a space', () {
    expect(sentTail('xin', const TypingEdit(0, ' chào\nbạn')), 'xin chào bạn');
    expect(sentTail('co', const TypingEdit(1, 'ô')), 'cô');
    expect(sentTail('abc', const TypingEdit(0, 'def'), max: 4), 'cdef');
    expect(sentTail('a', const TypingEdit(5, '')), '');
  });
}
