import 'dart:convert';
import 'dart:io';
import 'dart:typed_data';

import 'package:path_provider/path_provider.dart';

/// Files of Kho video (R-VD-2, docs/backend): `videos/ID/` (`src.EXT`, `thumb.jpg`, `frames.bin`, `frames.idx`) under the
/// app documents + `videos/videos.json` (`lastId`, `videos`). A video being added lives in `videos/tmp-JOB/` until it is
/// done (then renamed), so a cancel / crash leaves nothing behind.
class VideoStoreService {
  /// [root] = folder to use instead of the app documents folder (tests).
  VideoStoreService({Directory? root}) : _root = root;

  final Directory? _root;

  /// frames.idx of the videos read lately (one at a time plays): id → offsets.
  final _idx = <int, Uint32List>{};

  Future<Directory> _dir() async {
    final base = _root ?? await getApplicationDocumentsDirectory();
    final d = Directory('${base.path}/videos');
    if (!await d.exists()) await d.create(recursive: true);
    return d;
  }

  Future<String> dirOf(int id) async => '${(await _dir()).path}/$id';

  /// A fresh folder for a video being added (job = its add's id).
  Future<String> tmpDir(String job) async {
    final d = Directory('${(await _dir()).path}/tmp-$job');
    if (await d.exists()) await d.delete(recursive: true);
    await d.create(recursive: true);
    return d.path;
  }

  /// The video being added becomes video [id].
  Future<void> commit(String job, int id) async {
    final to = Directory(await dirOf(id));
    if (await to.exists()) await to.delete(recursive: true);
    await Directory('${(await _dir()).path}/tmp-$job').rename(to.path);
  }

  Future<void> discard(String job) async {
    final d = Directory('${(await _dir()).path}/tmp-$job');
    if (await d.exists()) await d.delete(recursive: true);
  }

  /// Leftovers of adds that never finished (the app was killed): gone at start.
  Future<void> sweep() async {
    await for (final e in (await _dir()).list()) {
      if (e is Directory && e.path.split(Platform.pathSeparator).last.startsWith('tmp-')) {
        await e.delete(recursive: true);
      }
    }
  }

  /// `{lastId, videos}` as stored; empty when there is none or it is unreadable.
  Future<Map<String, dynamic>> readIndex() async {
    final f = File('${(await _dir()).path}/videos.json');
    if (!await f.exists()) return {};
    try {
      final j = jsonDecode(await f.readAsString());
      return j is Map<String, dynamic> ? j : {};
    } on FormatException {
      return {};
    }
  }

  /// Replace the index (a temp file, then renamed).
  Future<void> writeIndex(Map<String, Object?> index) async {
    final d = await _dir();
    final tmp = File('${d.path}/videos.json.tmp');
    await tmp.writeAsString(jsonEncode(index), flush: true);
    await tmp.rename('${d.path}/videos.json');
  }

  Future<void> delete(int id) async {
    _idx.remove(id);
    final d = Directory(await dirOf(id));
    if (await d.exists()) await d.delete(recursive: true);
  }

  Future<Uint8List?> thumb(int id) async {
    final f = File('${await dirOf(id)}/thumb.jpg');
    return await f.exists() ? f.readAsBytes() : null;
  }

  /// The copy of the video (for the sound), null when gone.
  Future<String?> source(int id) async {
    final d = Directory(await dirOf(id));
    if (!await d.exists()) return null;
    await for (final e in d.list()) {
      if (e is File && e.path.split(Platform.pathSeparator).last.startsWith('src.')) return e.path;
    }
    return null;
  }

  /// Bytes of the folder (the row's size).
  Future<int> bytesOf(String dir) async {
    var n = 0;
    await for (final e in Directory(dir).list()) {
      if (e is File) n += await e.length();
    }
    return n;
  }

  /// Frame [i] of video [id] (JPEG), null when there is none.
  Future<Uint8List?> frame(int id, int i) async {
    final base = await dirOf(id);
    var idx = _idx[id];
    if (idx == null) {
      final f = File('$base/frames.idx');
      if (!await f.exists()) return null;
      final b = await f.readAsBytes();
      idx = Uint32List(b.length ~/ 4);
      final v = ByteData.sublistView(b);
      for (var k = 0; k < idx.length; k++) {
        idx[k] = v.getUint32(k * 4, Endian.little);
      }
      if (_idx.length > 2) _idx.clear();
      _idx[id] = idx;
    }
    if (i < 0 || i + 1 >= idx.length) return null;
    final raf = await File('$base/frames.bin').open();
    try {
      await raf.setPosition(idx[i]);
      return await raf.read(idx[i + 1] - idx[i]);
    } finally {
      await raf.close();
    }
  }
}
