import 'dart:convert';
import 'dart:io';
import 'dart:typed_data';

import 'package:flutter_test/flutter_test.dart';
import 'package:glimmer_app/data/services/photo_server_service.dart';

void main() {
  test('R-VD-4 the device asks /v/<key>/… on the photo library\'s server (kept-alive), other keys are refused', () async {
    final s = PhotoServerService();
    final port = await s.start(port: 0, key: 'k3y', next: (_) async => null);
    s.video = (what, q) async => what == 'frame'
        ? (status: 200, headers: {'X-State': 'play', 'X-Pos': '1200'}, body: Uint8List.fromList([0xFF, 0xD8, 1]),
              type: 'image/jpeg')
        : (status: 204, headers: {'X-State': 'stop'}, body: Uint8List(0), type: 'text/plain');
    final c = HttpClient();
    try {
      for (var i = 0; i < 2; i++) {   // the same socket twice (HTTP/1.1 keep-alive)
        final r = await (await c.get('127.0.0.1', port, '/v/k3y/frame')).close();
        expect(r.statusCode, 200);
        expect(r.headers.value('X-State'), 'play');
        expect(r.headers.contentLength, 3);
        expect(await r.fold<List<int>>([], (a, b) => a..addAll(b)), [0xFF, 0xD8, 1]);
      }
      final none = await (await c.get('127.0.0.1', port, '/v/k3y/list')).close();
      expect(none.statusCode, 204);
      await none.drain<void>();
      final wrong = await (await c.get('127.0.0.1', port, '/v/other/frame')).close();
      expect(wrong.statusCode, 404);
      await wrong.transform(utf8.decoder).join();
    } finally {
      c.close(force: true);
      await s.stop();
    }
  });
}
