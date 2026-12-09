import 'dart:io';
import 'dart:typed_data';

import 'package:flutter_test/flutter_test.dart';
import 'package:glimmer_app/data/services/cursor_service.dart';

/// A socket whose send fails the way a socket the OS closed does (throws), or writes nothing (returns 0).
class _FakeSocket extends Fake implements RawDatagramSocket {
  _FakeSocket({this.throws = false, this.writes = 8});

  final bool throws;
  final int writes;
  int sent = 0;
  bool closed = false;

  @override
  int send(List<int> buffer, InternetAddress address, int port) {
    if (throws) throw const SocketException('Socket has been closed');
    sent++;
    return writes;
  }

  @override
  void close() => closed = true;
}

void main() {
  final packet = Uint8List.fromList([0x47, 0x43, 2, 1, 0, 1, 120, 120]);

  test('R-DK-17 (L-16): a socket that broke is dropped — the next datagram goes out on a new one', () async {
    final sockets = [_FakeSocket(throws: true), _FakeSocket()];
    var binds = 0;
    final s = CursorService(bind: () async => sockets[binds++]);

    expect(await s.send('192.168.10.72', 4210, packet), isFalse);
    expect(await s.send('192.168.10.72', 4210, packet), isTrue);
    expect(binds, 2);
    expect(sockets[0].closed, isTrue);
    expect(sockets[1].sent, 1);
  });

  test('R-DK-17 (L-16): a socket that writes nothing is dropped too', () async {
    final sockets = [_FakeSocket(writes: 0), _FakeSocket()];
    var binds = 0;
    final s = CursorService(bind: () async => sockets[binds++]);

    expect(await s.send('192.168.10.72', 4210, packet), isFalse);
    expect(await s.send('192.168.10.72', 4210, packet), isTrue);
    expect(binds, 2);
  });

  test('R-DK-17 (L-16): a bind that failed is tried again on the next datagram', () async {
    var binds = 0;
    final ok = _FakeSocket();
    final s = CursorService(
      bind: () async {
        if (binds++ == 0) throw const SocketException('Network is unreachable');
        return ok;
      },
    );

    expect(await s.send('192.168.10.72', 4210, packet), isFalse);
    expect(await s.send('192.168.10.72', 4210, packet), isTrue);
    expect(ok.sent, 1);
  });

  test('R-DK-17: a working socket is kept (one bind for many datagrams)', () async {
    var binds = 0;
    final ok = _FakeSocket();
    final s = CursorService(
      bind: () async {
        binds++;
        return ok;
      },
    );

    for (var i = 0; i < 5; i++) {
      expect(await s.send('192.168.10.72', 4210, packet), isTrue);
    }
    expect(binds, 1);
    expect(ok.sent, 5);
  });
}
