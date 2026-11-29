// Kho video (design 2026-11-29.17, R-VD-*): the phone is the memory and the speaker of the device's Windows Media Player
// (panel P-2026-11-29.46; protocol firmware src/data/media_core.h).
import 'dart:typed_data';

/// The answer to the device's `/v/<key>/...` (R-VD-4 / R-VD-5).
class ServedVideo {
  ServedVideo({required this.status, this.headers = const {}, Uint8List? body, this.type = 'text/plain'})
    : body = body ?? _empty;

  static final _empty = Uint8List(0);

  final int status;
  final Map<String, String> headers;
  final Uint8List body;
  final String type;
}

/// One video of the library: copied into the app's store with its frames extracted (R-VD-3).
class VideoItem {
  const VideoItem({
    required this.id,
    required this.title,
    required this.added,
    required this.durationMs,
    required this.bytes,
    required this.frames,
  });

  factory VideoItem.fromJson(Map<String, dynamic> j) => VideoItem(
    id: (j['id'] as num?)?.toInt() ?? 0,
    title: j['title'] is String ? j['title'] as String : '',
    added: DateTime.fromMillisecondsSinceEpoch((j['added'] as num?)?.toInt() ?? 0),
    durationMs: (j['durationMs'] as num?)?.toInt() ?? 0,
    bytes: (j['bytes'] as num?)?.toInt() ?? 0,
    frames: (j['frames'] as num?)?.toInt() ?? 0,
  );

  /// ≥ 1, never reused (R-VD-2).
  final int id;
  final String title;
  final DateTime added;
  final int durationMs;

  /// The copy in the store + its frames, on the phone.
  final int bytes;

  /// Frames extracted (10 a second, R-VD-3).
  final int frames;

  Map<String, Object?> toJson() => {
    'id': id,
    'title': title,
    'added': added.millisecondsSinceEpoch,
    'durationMs': durationMs,
    'bytes': bytes,
    'frames': frames,
  };

  @override
  bool operator ==(Object other) =>
      other is VideoItem &&
      other.id == id &&
      other.title == title &&
      other.added == added &&
      other.durationMs == durationMs &&
      other.bytes == bytes &&
      other.frames == frames;

  @override
  int get hashCode => Object.hash(id, title, added, durationMs, bytes, frames);

  @override
  String toString() => 'VideoItem($id, $title)';
}

/// What plays (R-VD-5): the state names are the protocol's `X-State`.
enum PlayState { stop, play, pause, buffer, end, error }

/// The playback the device and the app share (R-VD-5).
class Playback {
  const Playback({
    this.id = 0,
    this.state = PlayState.stop,
    this.posMs = 0,
    this.durMs = 0,
    this.volume = 80,
    this.muted = false,
    this.loop = false,
    this.deviceLost = false,
  });

  /// The video (0 = none).
  final int id;
  final PlayState state;
  final int posMs, durMs;

  /// 0–100 (the app's player).
  final int volume;
  final bool muted, loop;

  /// R-VD-6: the device stopped asking for frames while it played.
  final bool deviceLost;

  bool get active => id != 0 && (state == PlayState.play || state == PlayState.pause || state == PlayState.buffer);

  Playback copyWith({
    int? id,
    PlayState? state,
    int? posMs,
    int? durMs,
    int? volume,
    bool? muted,
    bool? loop,
    bool? deviceLost,
  }) => Playback(
    id: id ?? this.id,
    state: state ?? this.state,
    posMs: posMs ?? this.posMs,
    durMs: durMs ?? this.durMs,
    volume: volume ?? this.volume,
    muted: muted ?? this.muted,
    loop: loop ?? this.loop,
    deviceLost: deviceLost ?? this.deviceLost,
  );

  @override
  bool operator ==(Object other) =>
      other is Playback &&
      other.id == id &&
      other.state == state &&
      other.posMs == posMs &&
      other.durMs == durMs &&
      other.volume == volume &&
      other.muted == muted &&
      other.loop == loop &&
      other.deviceLost == deviceLost;

  @override
  int get hashCode => Object.hash(id, state, posMs, durMs, volume, muted, loop, deviceLost);
}

/// A command from the device's window (`/v/<key>/cmd`, R-VD-5).
sealed class VideoCommand {
  const VideoCommand();
}

class PlayCommand extends VideoCommand {
  const PlayCommand(this.id);
  final int id;
}

class PauseCommand extends VideoCommand {
  const PauseCommand();
}

class ResumeCommand extends VideoCommand {
  const ResumeCommand();
}

class StopCommand extends VideoCommand {
  const StopCommand();
}

class SeekCommand extends VideoCommand {
  const SeekCommand(this.posMs);
  final int posMs;
}

class VolumeCommand extends VideoCommand {
  const VolumeCommand(this.volume);
  final int volume;
}

class MuteCommand extends VideoCommand {
  const MuteCommand(this.on);
  final bool on;
}

class LoopCommand extends VideoCommand {
  const LoopCommand(this.on);
  final bool on;
}
