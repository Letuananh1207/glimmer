import 'dart:async';
import 'dart:io';
import 'dart:typed_data';

/// One photo to serve: its id, place in the library (headers X-Photo-Id / -Index / -Count) and JPEG.
typedef ServedJpeg = ({int id, int index, int count, Uint8List jpeg});

/// Kho video's answer (R-VD-4 / R-VD-5, `/v/<key>/list | frame | cmd`): status, headers, body and its type.
typedef ServedBytes = ({int status, Map<String, String> headers, Uint8List body, String type});
typedef VideoRoute = Future<ServedBytes> Function(String what, Map<String, String> query);

/// The photo library on the home network (R-AK-4; firmware src/data/photo_source_core.h): plain HTTP, only
/// `GET /p/<key>/next?after=<id>` and `GET /p/<key>/prev?before=<id>` (Picture Viewer's Ảnh trước, panel
/// P-2026-11-29.36) → 200 JPEG + headers, 204 when the library is empty; anything else 404.
class PhotoServerService {
  HttpServer? _server;
  String _key = '';
  Future<ServedJpeg?> Function(int after)? _next;
  Future<ServedJpeg?> Function(int before)? _prev;
  VideoRoute? _video;

  /// Kho video (R-VD-4): the device's Windows Media Player asks the same server (null = no video route).
  set video(VideoRoute? route) => _video = route;

  bool get running => _server != null;

  /// The port served on (0 = not running).
  int get port => _server?.port ?? 0;

  /// Serve on [port] (any free port when it is taken). [next] answers "the photo after id", [prev] "the photo before".
  Future<int> start({
    required int port,
    required String key,
    required Future<ServedJpeg?> Function(int after) next,
    Future<ServedJpeg?> Function(int before)? prev,
  }) async {
    _key = key;
    _next = next;
    _prev = prev;
    if (_server != null) return _server!.port;
    HttpServer s;
    try {
      s = await HttpServer.bind(InternetAddress.anyIPv4, port);
    } on SocketException {
      s = await HttpServer.bind(InternetAddress.anyIPv4, 0);
    }
    _server = s;
    s.listen(_handle, onError: (_) {});
    return s.port;
  }

  Future<void> stop() async {
    final s = _server;
    _server = null;
    await s?.close(force: true);
  }

  Future<void> _handle(HttpRequest req) async {
    final res = req.response;
    try {
      final seg = req.uri.pathSegments;
      final video = _video;
      if (req.method == 'GET' && seg.length == 3 && seg[0] == 'v' && seg[1] == _key && video != null) {
        final r = await video(seg[2], req.uri.queryParameters);
        res.statusCode = r.status;
        r.headers.forEach(res.headers.set);
        if (r.body.isNotEmpty || r.status == HttpStatus.ok) {
          res.headers.contentType = ContentType.parse(r.type);
          res.headers.contentLength = r.body.length;
          res.add(r.body);
        }
        return;
      }
      final next = _next, prev = _prev;
      final back = seg.length == 3 && seg[2] == 'prev';
      if (req.method != 'GET' ||
          seg.length != 3 ||
          seg[0] != 'p' ||
          seg[1] != _key ||
          (seg[2] != 'next' && !back) ||
          next == null ||
          (back && prev == null)) {
        res.statusCode = HttpStatus.notFound;
        return;
      }
      final q = req.uri.queryParameters;
      final p = back
          ? await prev!(int.tryParse(q['before'] ?? '0') ?? 0)
          : await next(int.tryParse(q['after'] ?? '0') ?? 0);
      if (p == null) {
        res.statusCode = HttpStatus.noContent;
        return;
      }
      res.statusCode = HttpStatus.ok;
      res.headers
        ..contentType = ContentType('image', 'jpeg')
        ..contentLength = p.jpeg.length
        ..set('X-Photo-Id', '${p.id}')
        ..set('X-Photo-Index', '${p.index}')
        ..set('X-Photo-Count', '${p.count}');
      res.add(p.jpeg);
    } on Exception {
      res.statusCode = HttpStatus.internalServerError;
    } finally {
      await res.close();
    }
  }
}
