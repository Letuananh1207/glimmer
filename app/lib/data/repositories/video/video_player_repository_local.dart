import '../../services/video_player_service.dart';
import 'video_player_repository.dart';

class VideoPlayerRepositoryLocal implements VideoPlayerRepository {
  VideoPlayerRepositoryLocal({required VideoPlayerService player}) : _p = player;

  final VideoPlayerService _p;

  @override
  Stream<SoundState> get changes => _p.changes;

  @override
  int get positionMs => _p.positionMs;

  @override
  Future<void> load({
    required String path,
    required String title,
    required String subtitle,
    required int durationMs,
    String? artPath,
  }) => _p.load(path: path, title: title, subtitle: subtitle, durationMs: durationMs, artPath: artPath);

  @override
  Future<void> play() => _p.play();

  @override
  Future<void> pause() => _p.pause();

  @override
  Future<void> seek(int ms) => _p.seek(ms);

  @override
  Future<void> stop() => _p.stop();

  @override
  Future<void> setVolume(int volume, {bool muted = false}) => _p.setVolume(volume, muted: muted);

  @override
  Future<void> setLoop(bool on) => _p.setLoop(on);
}
