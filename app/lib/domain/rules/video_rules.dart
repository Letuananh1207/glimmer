// Kho video (design 2026-11-29.17, R-VD-*; panel P-2026-11-29.46, firmware src/data/media_core.h). Pure, unit-tested.
import '../models/video_item.dart';

/// R-VD-3: frames a second extracted (the device draws ~9–10 a second).
const framesPerSecond = 10;
const frameMs = 1000 ~/ framesPerSecond;

/// R-VD-3: each frame, as the device decodes it.
const frameWidth = 160, frameHeight = 120, frameMaxBytes = 10240;

/// R-VD-4: the device lists at most this many (firmware `MediaCore::kMaxItems`).
const deviceListMax = 16;

/// R-VD-6: playing and no frame asked for this long → the device is lost.
const deviceLostAfter = Duration(seconds: 5);

/// R-VD-5: the device's ← → and the app's ⟲ / ⟳.
const seekStepMs = 10000;

/// R-VD-2: newest first.
List<VideoItem> videoOrder(Iterable<VideoItem> videos) =>
    [...videos]..sort((a, b) => a.added == b.added ? b.id.compareTo(a.id) : b.added.compareTo(a.added));

/// R-VD-2: the next id (never reused): above every id ever given ([lastId] kept by the store).
int nextVideoId(Iterable<VideoItem> videos, int lastId) {
  var top = lastId;
  for (final v in videos) {
    if (v.id > top) top = v.id;
  }
  return top + 1;
}

/// R-VD-4: `GET /v/<key>/list` — `id TAB seconds TAB title` per line, the 16 newest. A tab or a line break in a title
/// would break the line: they become spaces.
String listText(Iterable<VideoItem> videos) {
  final b = StringBuffer();
  for (final v in videoOrder(videos).take(deviceListMax)) {
    final t = v.title.replaceAll(RegExp(r'[\t\r\n]'), ' ');
    b.write('${v.id}\t${(v.durationMs / 1000).round()}\t$t\n');
  }
  return b.toString();
}

/// R-VD-4: the frame shown at [posMs] of a video with [frames] frames (clamped).
int frameIndex(int posMs, int frames) {
  if (frames <= 0) return -1;
  final i = posMs ~/ frameMs;
  return i < 0 ? 0 : (i >= frames ? frames - 1 : i);
}

/// R-VD-3: frames of a video of [durationMs].
int frameCount(int durationMs) => durationMs <= 0 ? 0 : (durationMs + frameMs - 1) ~/ frameMs;

/// R-VD-5: a `/v/<key>/cmd` query → its command (null = not one).
VideoCommand? parseCommand(Map<String, String> q) {
  int? n(String k) => int.tryParse(q[k] ?? '');
  bool on() => (n('on') ?? 0) != 0;
  switch (q['do']) {
    case 'play':
      final id = n('id');
      return id == null || id <= 0 ? null : PlayCommand(id);
    case 'pause':
      return const PauseCommand();
    case 'resume':
      return const ResumeCommand();
    case 'stop':
      return const StopCommand();
    case 'seek':
      final p = n('pos');
      return p == null ? null : SeekCommand(p < 0 ? 0 : p);
    case 'vol':
      final v = n('v');
      return v == null ? null : VolumeCommand(v.clamp(0, 100));
    case 'mute':
      return MuteCommand(on());
    case 'loop':
      return LoopCommand(on());
    default:
      return null;
  }
}

/// R-VD-5: a seek kept in 0…duration.
int clampSeek(int posMs, int durMs) => posMs < 0 ? 0 : (durMs > 0 && posMs > durMs ? durMs : posMs);

/// R-VD-5: at the end of the video — Lặp lại → from the start, else ended.
Playback atEnd(Playback p) =>
    p.loop ? p.copyWith(posMs: 0, state: PlayState.play) : p.copyWith(posMs: 0, state: PlayState.end);

/// R-VD-4: the response headers of a frame.
Map<String, String> frameHeaders(Playback p, {int buffer = 100}) => {
  'X-State': p.state.name,
  'X-Id': '${p.id}',
  'X-Pos': '${p.posMs}',
  'X-Dur': '${p.durMs}',
  'X-Buffer': '$buffer',
};

/// R-VD-6: playing, and the device last asked at [lastAsk] (null = not yet) — lost at [now]?
bool deviceLost(Playback p, DateTime? lastAsk, DateTime now) =>
    p.state == PlayState.play && lastAsk != null && now.difference(lastAsk) > deviceLostAfter;

/// "04:56" / "1:02:03" (the device's clock text).
String clockText(int ms) {
  final t = ms ~/ 1000;
  String two(int v) => v.toString().padLeft(2, '0');
  return t >= 3600 ? '${t ~/ 3600}:${two(t ~/ 60 % 60)}:${two(t % 60)}' : '${two(t ~/ 60)}:${two(t % 60)}';
}

/// "12 MB" / "840 KB" (a row's size, the free space).
String sizeText(int bytes) =>
    bytes >= 1024 * 1024 ? '${(bytes / (1024 * 1024)).toStringAsFixed(bytes >= 10 * 1024 * 1024 ? 0 : 1)} MB' : '${(bytes / 1024).ceil()} KB';

/// R-VD-8: natural name order — runs of digits compare as numbers ("Tập 2" before "Tập 10"), the rest without case;
/// equal → the plain text.
int naturalCompare(String a, String b) {
  final ta = _chunks.allMatches(a).map((m) => m[0]!).toList();
  final tb = _chunks.allMatches(b).map((m) => m[0]!).toList();
  for (var i = 0; i < ta.length && i < tb.length; i++) {
    final x = ta[i], y = tb[i];
    final dx = _digit.hasMatch(x), dy = _digit.hasMatch(y);
    final int c;
    if (dx && dy) {
      final nx = x.replaceFirst(RegExp('^0+(?=.)'), ''), ny = y.replaceFirst(RegExp('^0+(?=.)'), '');
      c = nx.length != ny.length ? nx.length.compareTo(ny.length) : nx.compareTo(ny);
    } else {
      c = x.toLowerCase().compareTo(y.toLowerCase());
    }
    if (c != 0) return c;
  }
  final c = ta.length.compareTo(tb.length);
  return c != 0 ? c : a.compareTo(b);
}

final _chunks = RegExp(r'\d+|\D+');
final _digit = RegExp(r'^\d');

/// R-VD-8: [items] in natural order of [name].
List<T> naturalSorted<T>(Iterable<T> items, String Function(T) name) =>
    [...items]..sort((a, b) => naturalCompare(name(a), name(b)));

/// Extensions taken as video when the folder does not say a MIME type.
const _videoExt = {'mp4', 'm4v', 'mkv', 'mov', 'webm', '3gp', 'avi', 'ts', 'mpg', 'mpeg', 'wmv', 'flv'};

/// R-VD-8: a file of the folder is a video by its MIME type (`video/…`), else by its extension when the type is
/// unknown / generic.
bool isVideoFile(String name, String? mime) {
  final m = (mime ?? '').toLowerCase();
  if (m.startsWith('video/')) return true;
  if (m.isNotEmpty && m != 'application/octet-stream') return false;
  final dot = name.lastIndexOf('.');
  return dot > 0 && _videoExt.contains(name.substring(dot + 1).toLowerCase());
}

/// A file's title in the store: its name without the extension (as "+ Thêm video" names it).
String videoTitleOf(String fileName) {
  final dot = fileName.lastIndexOf('.');
  return dot > 0 ? fileName.substring(0, dot) : fileName;
}
