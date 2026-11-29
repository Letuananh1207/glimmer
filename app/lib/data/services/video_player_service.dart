import 'dart:async';

import 'package:audio_service/audio_service.dart';
import 'package:just_audio/just_audio.dart';

/// What the player is doing, as the app needs it (its position is the clock that picks the device's frame, R-VD-4).
typedef PlayerSnapshot = ({bool playing, bool loading, bool completed, bool stopped, int positionMs});

/// The sound of a video on the phone's speaker (just_audio) with Android's player notification and background play
/// (audio_service, design 2026-11-29.17 `background`: ⟲ 10 s · tạm dừng / phát · ⟳ 10 s · dừng, progress).
class VideoPlayerService {
  _Handler? _h;
  Future<_Handler>? _starting;
  final _changes = StreamController<PlayerSnapshot>.broadcast();

  Stream<PlayerSnapshot> get changes => _changes.stream;

  /// Where the sound is now (ms) — read for every frame the device asks.
  int get positionMs => _h?.player.position.inMilliseconds ?? 0;

  Future<_Handler> _handler() {
    final h = _h;
    if (h != null) return Future.value(h);
    return _starting ??= AudioService.init(
      builder: () => _Handler(_changes),
      config: const AudioServiceConfig(
        androidNotificationChannelId: 'glimmer.video',
        androidNotificationChannelName: 'glimmer',
        androidNotificationOngoing: true,
        androidStopForegroundOnPause: true,
      ),
    ).then((v) => _h = v);
  }

  /// Load [path] (paused at 0); the notification shows [title] / [subtitle] / the thumbnail at [artPath].
  Future<void> load({
    required String path,
    required String title,
    required String subtitle,
    required int durationMs,
    String? artPath,
  }) async {
    final h = await _handler();
    h.mediaItem.add(MediaItem(
      id: path,
      title: title,
      artist: subtitle,
      duration: Duration(milliseconds: durationMs),
      artUri: artPath == null ? null : Uri.file(artPath),
    ));
    await h.player.setFilePath(path);
  }

  Future<void> play() async => (await _handler()).play();
  Future<void> pause() async => (await _handler()).pause();
  Future<void> seek(int ms) async => (await _handler()).seek(Duration(milliseconds: ms));
  Future<void> stop() async => _h?.stop();

  /// 0–100, [muted] = silent (the app's own volume, design `player`).
  Future<void> setVolume(int volume, {bool muted = false}) async =>
      (await _handler()).player.setVolume(muted ? 0 : volume / 100);

  Future<void> setLoop(bool on) async => (await _handler()).player.setLoopMode(on ? LoopMode.one : LoopMode.off);
}

class _Handler extends BaseAudioHandler with SeekHandler {
  _Handler(this._out) {
    player.playbackEventStream.listen((_) => _publish());
    player.playingStream.listen((_) => _publish());
  }

  final StreamController<PlayerSnapshot> _out;
  final player = AudioPlayer();
  bool _stopped = false;

  void _publish() {
    final ps = player.processingState;
    final playing = player.playing;
    playbackState.add(playbackState.value.copyWith(
      controls: [
        MediaControl.rewind,
        if (playing) MediaControl.pause else MediaControl.play,
        MediaControl.fastForward,
        MediaControl.stop,
      ],
      systemActions: const {MediaAction.seek},
      androidCompactActionIndices: const [0, 1, 2],
      processingState: switch (ps) {
        ProcessingState.idle => AudioProcessingState.idle,
        ProcessingState.loading => AudioProcessingState.loading,
        ProcessingState.buffering => AudioProcessingState.buffering,
        ProcessingState.ready => AudioProcessingState.ready,
        ProcessingState.completed => AudioProcessingState.completed,
      },
      playing: playing,
      updatePosition: player.position,
      bufferedPosition: player.bufferedPosition,
    ));
    _out.add((
      playing: playing,
      loading: ps == ProcessingState.loading || ps == ProcessingState.buffering,
      completed: ps == ProcessingState.completed,
      stopped: _stopped,
      positionMs: player.position.inMilliseconds,
    ));
  }

  @override
  Future<void> play() {
    _stopped = false;
    return player.play();
  }

  @override
  Future<void> pause() => player.pause();

  @override
  Future<void> seek(Duration position) => player.seek(position);

  @override
  Future<void> rewind() => player.seek(player.position - const Duration(seconds: 10) < Duration.zero
      ? Duration.zero
      : player.position - const Duration(seconds: 10));

  @override
  Future<void> fastForward() => player.seek(player.position + const Duration(seconds: 10));

  @override
  Future<void> stop() async {
    _stopped = true;
    await player.stop();
    _publish();
    await super.stop();
  }
}
