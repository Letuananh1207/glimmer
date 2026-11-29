import 'dart:async';
import 'dart:typed_data';

import 'package:glimmer_app/data/repositories/backup/backup_repository.dart';
import 'package:glimmer_app/data/repositories/device/device_repository_local.dart';
import 'package:glimmer_app/data/repositories/location/location_repository.dart';
import 'package:glimmer_app/data/repositories/photo/photo_library_repository.dart';
import 'package:glimmer_app/data/repositories/prefs/ui_prefs_repository.dart';
import 'package:glimmer_app/data/repositories/photo/photo_server_repository.dart';
import 'package:glimmer_app/data/repositories/release/release_repository.dart';
import 'package:glimmer_app/data/repositories/video/video_library_repository.dart';
import 'package:glimmer_app/data/repositories/video/video_player_repository.dart';
import 'package:glimmer_app/domain/models/app_error.dart';
import 'package:glimmer_app/domain/models/config_backup.dart';
import 'package:glimmer_app/domain/models/library_photo.dart';
import 'package:glimmer_app/domain/models/video_folder.dart';
import 'package:glimmer_app/domain/models/video_item.dart';
import 'package:glimmer_app/domain/models/release.dart';
import 'package:glimmer_app/domain/models/weather_location.dart';
import 'package:glimmer_app/domain/rules/video_rules.dart';
import 'package:glimmer_app/utils/result.dart';

import 'fake_services.dart';

/// A real [DeviceRepositoryLocal] over fake services — the ViewModel tests drive the device through
/// [api] (answers) and [wifi] (phone Wi-Fi), with instant delays.
class DeviceRig {
  DeviceRig._(this.api, this.nsd, this.wifi, this.delay, this.repo, this.cursor);

  final FakeDeviceApiService api;
  final FakeCursorService cursor;
  final FakeDiscoveryService nsd;
  final FakeWifiService wifi;
  final FakeDelay delay;
  final DeviceRepositoryLocal repo;

  static Future<DeviceRig> create({Map<String, Object> saved = const {}}) async {
    final api = FakeDeviceApiService(), nsd = FakeDiscoveryService(), wifi = FakeWifiService();
    final delay = FakeDelay();
    final cursor = FakeCursorService();
    final repo = DeviceRepositoryLocal(
      api: api,
      discovery: nsd,
      store: await fakeStore(saved),
      wifi: wifi,
      cursor: cursor,
      delay: delay.call,
      pollEvery: const Duration(hours: 1),
    );
    return DeviceRig._(api, nsd, wifi, delay, repo, cursor);
  }

  /// Device answering at [url] with [state]; connected.
  Future<void> connect(String url, [Map<String, dynamic> state = const {'fw': '1.0', 'wifi': 'connected'}]) async {
    api.device(url, state);
    await repo.connectTo(url);
    await repo.refresh();
  }

  List<ApiCall> posts([String? path]) =>
      api.calls.where((c) => c.method == 'POST' && (path == null || c.path == path)).toList();
}

class FakeReleaseRepository implements ReleaseRepository {
  Result<Release> latestAnswer = Result.ok(Release(DateTime(2026, 11, 25, 12), 'abc1234', const {
    'firmware.bin': 'https://x/firmware.bin',
    'littlefs.bin': 'https://x/littlefs.bin',
  }));
  final downloaded = <String>[];

  @override
  String get repo => 'owner/glimmer';

  @override
  Future<Result<Release>> latest() async => latestAnswer;

  @override
  Future<Result<Uint8List>> download(Release release, String name, {void Function(double)? onProgress}) async {
    downloaded.add(name);
    onProgress?.call(1);
    return Result.ok(Uint8List(4));
  }
}

class FakeBackupRepository implements BackupRepository {
  final saved = <Map<String, dynamic>>[];
  final shared = <String>[];
  Result<ConfigBackup?> pickAnswer = const Result.ok(null);

  @override
  Future<Result<String>> save(Map<String, dynamic> config) async {
    saved.add(config);
    return const Result.ok('/docs/glimmer-config.json');
  }

  @override
  Future<Result<void>> share(String path, String text) async {
    shared.add(path);
    return const Result.ok(null);
  }

  @override
  Future<Result<ConfigBackup?>> pick() async => pickAnswer;

  static Result<ConfigBackup?> invalid() =>
      const Result.error(AppError(AppErrorKind.invalidBackup, detail: 'no wifi_ssid'));
}

/// [LocationRepository] with scripted answers; [searches] / [gpsCalls] record what was asked.
class FakeLocationRepository implements LocationRepository {
  GpsOutcome gpsAnswer = const GpsOutcome.failed(GpsFailure.failed);
  Result<List<PlaceResult>> searchAnswer = const Result.ok([]);
  final searches = <String>[];
  int gpsCalls = 0, appSettings = 0, locationSettings = 0;

  @override
  Future<GpsOutcome> currentPlace() async {
    gpsCalls++;
    return gpsAnswer;
  }

  @override
  Future<Result<List<PlaceResult>>> search(String query) async {
    searches.add(query);
    return searchAnswer;
  }

  @override
  Future<void> openAppSettings() async => appSettings++;

  @override
  Future<void> openLocationSettings() async => locationSettings++;
}


/// The phone's photo library in memory (R-AK-1).
class FakePhotoLibraryRepository implements PhotoLibraryRepository {
  final photos = <LibraryPhoto>[];
  final jpegs = <int, Uint8List>{};
  var _next = 1;
  var _clock = DateTime(2026, 11, 28, 9);

  @override
  Future<List<LibraryPhoto>> list() async => List.of(photos);

  @override
  Future<Result<LibraryPhoto>> add(Uint8List jpeg, {String? cachedAs}) async {
    _clock = _clock.add(const Duration(minutes: 1));
    final p = LibraryPhoto(id: _next++, added: _clock, size: jpeg.length, cachedAs: cachedAs);
    photos.add(p);
    jpegs[p.id] = jpeg;
    return Result.ok(p);
  }

  @override
  Future<void> remove(int id) async {
    photos.removeWhere((p) => p.id == id);
    jpegs.remove(id);
  }

  @override
  Future<LibraryPhoto?> byDeviceName(String deviceName) async =>
      photos.where((p) => p.cachedAs == deviceName).firstOrNull;

  @override
  Future<Uint8List?> bytes(int id) async => jpegs[id];

  @override
  Future<void> setCached(int id, String? deviceName) async {
    final i = photos.indexWhere((p) => p.id == id);
    if (i >= 0) photos[i] = photos[i].withCache(deviceName);
  }
}

/// R-AK-4 without a socket: "serves" on the port asked.
class FakePhotoServerRepository implements PhotoServerRepository {
  @override
  bool running = false;
  @override
  int port = 0;

  @override
  Future<int> start({
    required int port,
    required String key,
    required Future<ServedPhoto?> Function(int after) next,
    Future<ServedPhoto?> Function(int before)? prev,
  }) async {
    running = true;
    return this.port = port;
  }

  @override
  Future<void> stop() async {
    running = false;
    port = 0;
  }

  /// Kho video's route as set (R-VD-4) — tests call it as the device would.
  Future<ServedVideo> Function(String what, Map<String, String> query)? videoRoute;

  @override
  set video(Future<ServedVideo> Function(String what, Map<String, String> query)? route) => videoRoute = route;
}

/// Kho video in memory (R-VD-2 / R-VD-3): [addAnswer] decides an add; frames are 1-byte JPEG stand-ins = the index.
class FakeVideoLibraryRepository implements VideoLibraryRepository {
  final videos = <VideoItem>[];
  Result<VideoItem>? addAnswer;
  bool cancelled = false;
  final removed = <int>[];

  ({String path, String name})? picked;

  @override
  Future<({String path, String name})?> pick() async => picked;

  /// Thêm cả thư mục (R-VD-8): what the folder picker hands back; [answers] decide each file's add by its uri;
  /// [beforeAdd] runs as an add starts (a test cancels there); [added] = the paths asked, in order.
  VideoFolder? folder;
  final answers = <String, Result<VideoItem>>{};
  Future<void> Function(String path)? beforeAdd;
  final added = <String>[];

  @override
  Future<VideoFolder?> pickFolder() async => folder;

  @override
  Future<List<VideoItem>> list() async => videoOrder(videos);

  @override
  Future<Result<VideoItem>> add({required String path, required String title, void Function(int pct)? onProgress}) async {
    added.add(path);
    await beforeAdd?.call(path);
    onProgress?.call(50);
    onProgress?.call(100);
    final a = answers[path] ?? addAnswer;
    if (a != null) return a;
    final v = VideoItem(
      id: nextVideoId(videos, 0),
      title: title,
      added: DateTime(2026, 11, 29).add(Duration(minutes: videos.length)),
      durationMs: 30000,
      bytes: 1000,
      frames: 300,
    );
    videos.add(v);
    return Result.ok(v);
  }

  @override
  Future<void> cancelAdd() async => cancelled = true;

  @override
  Future<void> remove(int id) async {
    removed.add(id);
    videos.removeWhere((v) => v.id == id);
  }

  @override
  Future<Uint8List?> thumb(int id) async => Uint8List.fromList([id]);

  int? free = 8 * 1024 * 1024 * 1024;

  @override
  Future<int?> freeSpace() async => free;

  @override
  Future<int> fileSize(String path) async => 50 * 1024 * 1024;

  @override
  Future<String?> thumbPath(int id) async => '/thumb/$id.jpg';

  @override
  Future<String?> source(int id) async => videos.any((v) => v.id == id) ? '/videos/$id/src.mp4' : null;

  @override
  Future<Uint8List?> frame(int id, int index) async => Uint8List.fromList([0xFF, 0xD8, index & 0xFF, index >> 8]);
}

/// The sound without a speaker: [positionMs] moves when tests say so; [changes] fed by [emit].
class FakeVideoPlayerRepository implements VideoPlayerRepository {
  final _c = StreamController<SoundState>.broadcast(sync: true);
  @override
  int positionMs = 0;
  bool playing = false, looping = false;
  int volume = 80;
  bool muted = false;
  String? loaded;
  final log = <String>[];

  void emit({bool playing = true, bool loading = false, bool completed = false, bool stopped = false}) =>
      _c.add((playing: playing, loading: loading, completed: completed, stopped: stopped, positionMs: positionMs));

  @override
  Stream<SoundState> get changes => _c.stream;

  @override
  Future<void> load({
    required String path,
    required String title,
    required String subtitle,
    required int durationMs,
    String? artPath,
  }) async {
    loaded = path;
    positionMs = 0;
    log.add('load $path');
  }

  @override
  Future<void> play() async {
    playing = true;
    log.add('play');
  }

  @override
  Future<void> pause() async {
    playing = false;
    log.add('pause');
  }

  @override
  Future<void> seek(int ms) async {
    positionMs = ms;
    log.add('seek $ms');
  }

  @override
  Future<void> stop() async {
    playing = false;
    log.add('stop');
  }

  @override
  Future<void> setVolume(int v, {bool muted = false}) async {
    volume = v;
    this.muted = muted;
  }

  @override
  Future<void> setLoop(bool on) async => looping = on;
}

/// What the screens remember, in memory (R-KHO-1).
class FakeUiPrefsRepository implements UiPrefsRepository {
  @override
  String librarySegment = '';
}
