import 'dart:io';
import 'dart:typed_data';

/// The mouse pointer to the device over UDP (R-DK-17). Fire and forget: a lost datagram is fixed by the next one, so
/// nothing is awaited or retried. The datagram itself comes from domain/rules/cursor_rules.dart.
///
/// L-16: a send that fails (the OS closed the socket — ColorOS does it to an app in the background —, it wrote
/// nothing, or the bind itself failed) drops the socket; the next datagram binds a new one. Before, the broken socket
/// was kept for the life of the app: every click, key and move after it was lost without a word.
class CursorService {
  CursorService({Future<RawDatagramSocket> Function()? bind})
    : _bind = bind ?? (() => RawDatagramSocket.bind(InternetAddress.anyIPv4, 0));

  final Future<RawDatagramSocket> Function() _bind;
  RawDatagramSocket? _socket;
  Future<RawDatagramSocket>? _opening;
  String? _host;
  InternetAddress? _address;

  /// Send [datagram] to [host] (an IP or a name such as glimmer.local) at [port]. False = not sent (no network,
  /// unknown host); the caller just keeps going.
  Future<bool> send(String host, int port, Uint8List datagram) async {
    try {
      final socket = _socket ??= await (_opening ??= _bind());
      if (host != _host || _address == null) {
        _address = InternetAddress.tryParse(host) ?? (await InternetAddress.lookup(host)).first;
        _host = host;
      }
      if (socket.send(datagram, _address!, port) > 0) return true;
      close();
      return false;
    } catch (_) {
      close();
      return false;
    }
  }

  /// Drops the socket (and the address): the next [send] starts over.
  void close() {
    try {
      _socket?.close();
    } catch (_) {
      // Already closed by the OS: nothing to free.
    }
    _socket = null;
    _opening = null;
    _address = null;
  }
}
