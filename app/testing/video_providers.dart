import 'package:glimmer_app/domain/use_cases/video_library_use_case.dart';
import 'package:glimmer_app/domain/use_cases/video_playback_use_case.dart';
import 'package:provider/provider.dart';

import 'fakes/fake_repositories.dart';

/// Kho video's use cases over [rig] with the store and the sound faked (the dashboard needs them for its Video tab
/// and its NowPlayingBar, design 2026-11-29.17).
List<Provider<Object>> videoProviders(DeviceRig rig, {FakeVideoLibraryRepository? library}) {
  final lib = library ?? FakeVideoLibraryRepository();
  final playback = VideoPlaybackUseCase(
    device: rig.repo,
    library: lib,
    player: FakeVideoPlayerRepository(),
    server: FakePhotoServerRepository(),
  );
  return [
    Provider<VideoPlaybackUseCase>.value(value: playback),
    Provider<VideoLibraryUseCase>.value(value: VideoLibraryUseCase(library: lib, playback: playback)),
  ];
}
