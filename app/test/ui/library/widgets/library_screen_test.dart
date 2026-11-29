import 'dart:typed_data';

import 'package:flutter/material.dart';
import 'package:flutter_localizations/flutter_localizations.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:glimmer_app/data/repositories/photo/photo_repository_local.dart';
import 'package:glimmer_app/domain/use_cases/delete_photo_use_case.dart';
import 'package:glimmer_app/domain/use_cases/load_photos_use_case.dart';
import 'package:glimmer_app/domain/use_cases/photo_library_use_case.dart';
import 'package:glimmer_app/domain/use_cases/photo_source_use_case.dart';
import 'package:glimmer_app/domain/use_cases/send_photo_use_case.dart';
import 'package:glimmer_app/domain/use_cases/video_library_use_case.dart';
import 'package:glimmer_app/domain/use_cases/video_playback_use_case.dart';
import 'package:glimmer_app/l10n/app_localizations.dart';
import 'package:glimmer_app/routing/routes.dart';
import 'package:glimmer_app/ui/core/themes/app_theme.dart';
import 'package:glimmer_app/ui/library/view_models/library_tab_view_model.dart';
import 'package:glimmer_app/ui/library/view_models/library_view_model.dart';
import 'package:glimmer_app/ui/library/view_models/photo_tab_view_model.dart';
import 'package:glimmer_app/ui/library/view_models/video_tab_view_model.dart';
import 'package:glimmer_app/ui/library/widgets/library_screen.dart';
import 'package:glimmer_app/ui/library/widgets/library_segments.dart';

import '../../../../testing/fakes/fake_repositories.dart';
import '../../../../testing/fakes/fake_services.dart';

const _url = 'http://192.168.1.50';
final _vi = lookupAppLocalizations(const Locale('vi'));

void main() {
  late DeviceRig rig;
  late FakeUiPrefsRepository prefs;
  late FakePhotoLibraryRepository photoLib;
  late FakeVideoLibraryRepository videoLib;
  late VideoPlaybackUseCase pb;

  setUp(() async {
    rig = await DeviceRig.create();
    prefs = FakeUiPrefsRepository();
    photoLib = FakePhotoLibraryRepository();
    videoLib = FakeVideoLibraryRepository();
    pb = VideoPlaybackUseCase(
      device: rig.repo,
      library: videoLib,
      player: FakeVideoPlayerRepository(),
      server: FakePhotoServerRepository(),
    );
  });
  tearDown(() async {
    await pb.dispose();
    rig.repo.dispose();
  });

  Future<void> open(WidgetTester t) async {
    rig.api.device(_url, {
      'fw': '0.27.0',
      'wifi': 'connected',
      'photos': 2,
      'photo_source': {'state': 'online', 'remote': true, 'index': 1, 'count': 3},
      'media': {'state': 'none'},
    });
    rig.api.on(_url, 'GET', '/api/photos', {'photos': <Object>[], 'free': 300000});
    rig.api.on(_url, 'POST', '/api/photos/source', {'ok': true});
    await t.runAsync(() async {
      for (var i = 1; i <= 3; i++) {
        await photoLib.add(Uint8List.fromList([i, i, i]));
      }
      await videoLib.add(path: '/a', title: 'Mèo con');
      await rig.repo.connectTo(_url);
      await rig.repo.refresh();
    });
    final photos = PhotoRepositoryLocal(store: FakePhotoStoreService(), picker: FakePhotoPickerService());
    final source = PhotoSourceUseCase(
      device: rig.repo,
      library: photoLib,
      server: FakePhotoServerRepository(),
      phoneIps: () async => ['192.168.1.20'],
      key: 'k',
    );
    final vm = LibraryViewModel(device: rig.repo, prefs: prefs);
    final photoVm = PhotoTabViewModel(
      loadPhotos: LoadPhotosUseCase(device: rig.repo, photos: photos),
      deletePhoto: DeletePhotoUseCase(device: rig.repo, photos: photos, library: photoLib, source: source),
      photos: photos,
    );
    final libraryVm = LibraryTabViewModel(
      library: PhotoLibraryUseCase(device: rig.repo, library: photoLib, photos: photos, source: source),
      send: SendPhotoUseCase(device: rig.repo, photos: photos, library: photoLib, source: source),
      photos: photos,
    );
    final videoVm = VideoTabViewModel(
      videos: VideoLibraryUseCase(library: videoLib, playback: pb),
      playback: pb,
      device: rig.repo,
    );
    addTearDown(() {
      vm.dispose();
      photoVm.dispose();
      libraryVm.dispose();
      videoVm.dispose();
    });
    await t.pumpWidget(MaterialApp(
      theme: AppTheme.dark(),
      locale: const Locale('vi'),
      supportedLocales: AppLocalizations.supportedLocales,
      localizationsDelegates: const [
        AppLocalizations.delegate,
        GlobalMaterialLocalizations.delegate,
        GlobalWidgetsLocalizations.delegate,
        GlobalCupertinoLocalizations.delegate,
      ],
      home: Scaffold(
        body: LibraryScreen(
          viewModel: vm,
          photos: photoVm,
          library: libraryVm,
          video: videoVm,
          onCropPhoto: (_) async => null,
          onUpdateFirmware: () {},
        ),
      ),
    ));
    await t.runAsync(() => Future<void>.delayed(const Duration(milliseconds: 30)));
    await t.pump();
  }

  testWidgets('R-KHO-1 Kho always has Ảnh and Video with their counts; Ảnh first; the choice is remembered',
      (t) async {
    await open(t);
    expect(find.text(_vi.libraryTitle), findsOneWidget);
    expect(find.text(_vi.librarySubtitle), findsOneWidget);
    final seg = t.widget<LibrarySegments>(find.byType(LibrarySegments));
    expect((seg.selected, seg.photos, seg.videos), (LibrarySegment.photo, 3, 1));
    expect(find.text(_vi.photoLibraryTitle), findsOneWidget);
    expect(find.text(_vi.videoLibraryLabel), findsNothing);
    await t.tap(find.text(_vi.librarySegVideo));
    await t.runAsync(() => Future<void>.delayed(const Duration(milliseconds: 30)));
    await t.pump();
    expect(find.text(_vi.videoLibraryLabel), findsOneWidget);
    expect(find.text('Mèo con'), findsOneWidget);
    expect(prefs.librarySegment, 'video');
    // Opened again: Video.
    expect(LibraryViewModel(device: rig.repo, prefs: prefs).segment, LibrarySegment.video);
  });

  test('R-KHO-1 the first time → Ảnh; a remembered Video → Video', () async {
    expect(LibraryViewModel(device: rig.repo, prefs: prefs).segment, LibrarySegment.photo);
    prefs.librarySegment = 'video';
    expect(LibraryViewModel(device: rig.repo, prefs: prefs).segment, LibrarySegment.video);
  });

  test('tab Kho is tab 2 of the bottom bar', () {
    expect(Routes.tabOf(Routes.library), 1);
    expect(Routes.tabOf(Routes.settings), 2);
    expect(Routes.tabOf(Routes.device), 3);
    expect(Routes.tabOf(Routes.control), 0);
  });
}
