// Kho video (design 2026-11-29.17, R-VD-4…7): the phone plays the sound and serves the device's Windows Media Player
// its frames (panel P-2026-11-29.46; protocol firmware src/data/media_core.h).
import 'dart:async';
import 'dart:convert';
import 'dart:io' show HttpStatus;
import 'dart:typed_data';

import '../../data/repositories/device/device_repository.dart';
import '../../data/repositories/photo/photo_server_repository.dart';
import '../../data/repositories/video/video_library_repository.dart';
import '../../data/repositories/video/video_player_repository.dart';
import '../../utils/result.dart';
import '../models/video_item.dart';
import '../rules/video_rules.dart';

/// One playback shared by the device and the app (R-VD-5): the sound is the clock; each frame the device asks is the
/// frame of the sound's position (R-VD-4); the device stopping its asks while it plays = lost (R-VD-6).
class VideoPlaybackUseCase {
  VideoPlaybackUseCase({
    required DeviceRepository device,
    required VideoLibraryRepository library,
    required VideoPlayerRepository player,
    required PhotoServerRepository server,
    DateTime Function()? now,
  }) : _device = device,
       _library = library,
       _player = player,
       _now = now ?? DateTime.now {
    server.video = serve;
    _sub = _player.changes.listen(_onSound);
  }

  final DeviceRepository _device;
  final VideoLibraryRepository _library;
  final VideoPlayerRepository _player;
  final DateTime Function() _now;
  StreamSubscription<SoundState>? _sub;
  Timer? _watch;
  DateTime? _lastAsk;
  bool _loading = false;

  final _changes = StreamController<Playback>.broadcast();
  Playback _p = const Playback();

  /// What plays now (R-VD-5).
  Playback get playback => _p;
  Stream<Playback> get changes => _changes.stream;

  /// R-VD-7: the device can play (firmware with `media`).
  bool get deviceCanPlay => _device.connected && (_device.state?.mediaApi ?? false);

  void _set(Playback p) {
    if (p == _p) return;
    _p = p;
    _changes.add(p);
  }

  /// The position now (the sound's clock while it plays).
  int get positionMs => _p.state == PlayState.play ? _player.positionMs : _p.posMs;

  void _onSound(SoundState s) {
    if (_p.id == 0) return;
    if (s.stopped) {   // the notification's Dừng
      _stopLocal();
      return;
    }
    if (s.completed && _p.state == PlayState.play) {
      _set(atEnd(_p).copyWith(posMs: 0));   // the player loops by itself when Lặp lại is on
      _watch?.cancel();
      return;
    }
    _loading = s.loading;
    _set(_p.copyWith(posMs: s.positionMs, state: s.playing ? PlayState.play : (_p.state == PlayState.play ? PlayState.pause : null)));
  }

  /// Play video [id] from the start; [fromDevice] = the device's window asked (it is already showing).
  Future<Result<void>> play(int id, {bool fromDevice = false}) async {
    final v = (await _library.list()).where((e) => e.id == id).firstOrNull;
    final src = await _library.source(id);
    if (v == null || src == null) return const Result.ok(null);
    // Buffering at once (the first start of the player + loading the file take seconds): the device sees `buffer`.
    _set(Playback(id: id, state: PlayState.buffer, durMs: v.durationMs, volume: _p.volume, muted: _p.muted, loop: _p.loop));
    _lastAsk = _now();
    await _player.load(
      path: src,
      title: v.title,
      subtitle: 'glimmer ${_device.state?.ip ?? ''}'.trim(),
      durationMs: v.durationMs,
      artPath: await _library.thumbPath(id),
    );
    await _player.setLoop(_p.loop);
    await _player.setVolume(_p.volume, muted: _p.muted);
    _set(Playback(id: id, state: PlayState.play, durMs: v.durationMs, volume: _p.volume, muted: _p.muted, loop: _p.loop));
    await _player.play();
    _lastAsk = _now();
    _armWatch();
    if (!fromDevice && deviceCanPlay) return _device.playMedia(id);
    return const Result.ok(null);
  }

  Future<void> pause() async {
    if (_p.state != PlayState.play) return;
    await _player.pause();
    _set(_p.copyWith(state: PlayState.pause, posMs: _player.positionMs));
  }

  Future<void> resume() async {
    if (_p.id == 0) return;
    if (_p.state == PlayState.end || _p.state == PlayState.stop) {
      await play(_p.id, fromDevice: true);
      return;
    }
    await _player.play();
    _lastAsk = _now();
    _set(_p.copyWith(state: PlayState.play, deviceLost: false));
    _armWatch();
  }

  Future<void> toggle() => _p.state == PlayState.play ? pause() : resume();

  Future<void> seek(int ms) async {
    if (_p.id == 0) return;
    final to = clampSeek(ms, _p.durMs);
    await _player.seek(to);
    _set(_p.copyWith(posMs: to));
  }

  Future<void> skip(int deltaMs) => seek(positionMs + deltaMs);

  Future<void> setVolume(int v, {bool? muted}) async {
    final m = muted ?? (v > 0 ? false : _p.muted);
    await _player.setVolume(v.clamp(0, 100), muted: m);
    _set(_p.copyWith(volume: v.clamp(0, 100), muted: m));
  }

  Future<void> setLoop(bool on) async {
    await _player.setLoop(on);
    _set(_p.copyWith(loop: on));
  }

  /// Dừng phát (the app's button / the device's Dừng): the sound stops, the bar goes; the device sees `stop`.
  Future<void> stop() async {
    await _player.stop();
    _stopLocal();
  }

  void _stopLocal() {
    _watch?.cancel();
    _set(Playback(volume: _p.volume, muted: _p.muted, loop: _p.loop));
  }

  /// R-VD-6: Thử lại — the sound goes on and the device is asked to show it again.
  Future<Result<void>> retry() async {
    if (_p.id == 0) return const Result.ok(null);
    await resume();
    return deviceCanPlay ? _device.playMedia(_p.id) : const Result.ok(null);
  }

  /// The video [id] is being deleted (R-VD-2): stopped first when it plays.
  Future<void> forget(int id) async {
    if (_p.id == id) await stop();
  }

  void _armWatch() {
    _watch?.cancel();
    _watch = Timer.periodic(const Duration(seconds: 1), (_) {
      if (deviceLost(_p, _lastAsk, _now())) {
        unawaited(_player.pause());
        _set(_p.copyWith(state: PlayState.pause, deviceLost: true, posMs: _player.positionMs));
      }
    });
  }

  /// The frame the device shows now, for the app's player (not an ask of the device: R-VD-6 is not touched).
  Future<Uint8List?> frameNow() async {
    if (_p.id == 0) return null;
    final v = (await _library.list()).where((e) => e.id == _p.id).firstOrNull;
    return v == null ? null : _library.frame(_p.id, frameIndex(positionMs, v.frames));
  }

  /// The device's `/v/<key>/list | frame | cmd` (R-VD-4 / R-VD-5).
  Future<ServedVideo> serve(String what, Map<String, String> q) async {
    switch (what) {
      case 'list':
        return ServedVideo(status: HttpStatus.ok, body: utf8.encode(listText(await _library.list())));
      case 'frame':
        return q['peek'] == '1' ? _peek() : _frame();
      case 'cmd':
        final c = parseCommand(q);
        if (c == null) return ServedVideo(status: HttpStatus.badRequest);
        // Answered at once (the device waits 3 s at most; starting the player can take longer), done after.
        unawaited(_command(c));
        return ServedVideo(status: HttpStatus.ok, body: utf8.encode('ok'));
      default:
        return ServedVideo(status: HttpStatus.notFound);
    }
  }

  /// The device's heartbeat while it draws nothing (Thư viện, minimized, a card over it): it still plays it (R-VD-6).
  Future<ServedVideo> _peek() async {
    _lastAsk = _now();
    if (_p.deviceLost) _set(_p.copyWith(deviceLost: false));
    return ServedVideo(status: HttpStatus.noContent, headers: frameHeaders(_p.copyWith(posMs: positionMs)));
  }

  Future<ServedVideo> _frame() async {
    _lastAsk = _now();
    if (_p.deviceLost) _set(_p.copyWith(deviceLost: false));
    if (_p.id == 0) return ServedVideo(status: HttpStatus.noContent, headers: frameHeaders(const Playback()));
    final pos = positionMs;
    final shown = _loading && _p.state == PlayState.play ? _p.copyWith(state: PlayState.buffer, posMs: pos) : _p.copyWith(posMs: pos);
    final headers = frameHeaders(shown, buffer: _loading ? 50 : 100);
    if (_p.state == PlayState.end || _p.state == PlayState.stop) {
      return ServedVideo(status: HttpStatus.noContent, headers: headers);
    }
    final v = (await _library.list()).where((e) => e.id == _p.id).firstOrNull;
    final jpeg = v == null ? null : await _library.frame(_p.id, frameIndex(pos, v.frames));
    if (jpeg == null) return ServedVideo(status: HttpStatus.noContent, headers: headers);
    return ServedVideo(status: HttpStatus.ok, headers: headers, body: jpeg, type: 'image/jpeg');
  }

  Future<void> _command(VideoCommand c) async {
    switch (c) {
      case PlayCommand(:final id):
        await play(id, fromDevice: true);
      case PauseCommand():
        await pause();
      case ResumeCommand():
        await resume();
      case StopCommand():
        await stop();
      case SeekCommand(:final posMs):
        await seek(posMs);
      case VolumeCommand(:final volume):
        await setVolume(volume, muted: _p.muted);
      case MuteCommand(:final on):
        await setVolume(_p.volume, muted: on);
      case LoopCommand(:final on):
        await setLoop(on);
    }
  }

  Future<void> dispose() async {
    _watch?.cancel();
    await _sub?.cancel();
    await _changes.close();
  }
}
