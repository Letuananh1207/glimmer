// R-DK-34: typing into the device with the phone's keyboard — what changed in the hidden field, and the text datagram
// (firmware src/data/input_core.h — keep the two in step).
import 'dart:convert';
import 'dart:typed_data';

/// The device understands text from `input.stage` ≥ [textStage].
const textStage = 6;

/// At most this many UTF-8 bytes in one text datagram.
const textChunk = 32;

/// What the keyboard did to the hidden field: erase [erase] letters at its end, then type [insert].
class TypingEdit {
  const TypingEdit(this.erase, this.insert);

  final int erase;
  final String insert;

  bool get isEmpty => erase == 0 && insert.isEmpty;

  @override
  bool operator ==(Object other) => other is TypingEdit && other.erase == erase && other.insert == insert;

  @override
  int get hashCode => Object.hash(erase, insert);

  @override
  String toString() => 'TypingEdit($erase, "$insert")';
}

/// [before] → [after]: the letters past their common start are erased and typed again — a Telex keyboard turning
/// `a` into `â` replaces the letter it just typed (one Backspace, then `â`).
TypingEdit diffTyping(String before, String after) {
  final a = before.runes.toList(), b = after.runes.toList();
  var same = 0;
  while (same < a.length && same < b.length && a[same] == b[same]) {
    same++;
  }
  return TypingEdit(a.length - same, String.fromCharCodes(b.sublist(same)));
}

/// [text] in UTF-8 chunks of ≤ [textChunk] bytes, never splitting a letter.
List<Uint8List> textChunks(String text) {
  final out = <Uint8List>[];
  var cur = <int>[];
  for (final r in text.runes) {
    final bytes = utf8.encode(String.fromCharCode(r));
    if (cur.length + bytes.length > textChunk) {
      out.add(Uint8List.fromList(cur));
      cur = <int>[];
    }
    cur.addAll(bytes);
  }
  if (cur.isNotEmpty) out.add(Uint8List.fromList(cur));
  return out;
}

/// R-DK-34: text datagram `'G' 'T' 1 seqHi seqLo len bytes…`.
Uint8List textPacket(int seq, Uint8List bytes) =>
    Uint8List.fromList([0x47, 0x54, 1, (seq >> 8) & 0xFF, seq & 0xFF, bytes.length, ...bytes]);

/// The tail of what was sent, kept to [max] letters (the ĐÃ GỬI box shows its end).
String sentTail(String sent, TypingEdit e, {int max = 40}) {
  final r = sent.runes.toList();
  final kept = r.sublist(0, e.erase > r.length ? 0 : r.length - e.erase);
  final all = [...kept, ...e.insert.replaceAll('\n', ' ').runes];
  return String.fromCharCodes(all.length > max ? all.sublist(all.length - max) : all);
}
