/// What the sound is doing (its position is the clock that picks the device's frame, R-VD-4).
typedef SoundState = ({bool playing, bool loading, bool completed, bool stopped, int positionMs});

/// The sound of a video on the phone's speaker, with Android's player notification (design 2026-11-29.17).
abstract class VideoPlayerRepository {
  Stream<SoundState> get changes;

  /// Now (ms).
  int get positionMs;

  Future<void> load({
    required String path,
    required String title,
    required String subtitle,
    required int durationMs,
    String? artPath,
  });

  Future<void> play();
  Future<void> pause();
  Future<void> seek(int ms);
  Future<void> stop();
  Future<void> setVolume(int volume, {bool muted = false});
  Future<void> setLoop(bool on);
}
