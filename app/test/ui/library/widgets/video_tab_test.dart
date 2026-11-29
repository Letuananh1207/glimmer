import 'dart:async';

import 'package:flutter/material.dart';
import 'package:flutter_localizations/flutter_localizations.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:glimmer_app/domain/models/app_error.dart';
import 'package:glimmer_app/domain/models/video_folder.dart';
import 'package:glimmer_app/domain/use_cases/video_library_use_case.dart';
import 'package:glimmer_app/domain/use_cases/video_playback_use_case.dart';
import 'package:glimmer_app/l10n/app_localizations.dart';
import 'package:glimmer_app/ui/core/themes/app_theme.dart';
import 'package:glimmer_app/ui/library/view_models/video_tab_view_model.dart';
import 'package:glimmer_app/ui/library/widgets/now_playing_bar.dart';
import 'package:glimmer_app/ui/library/widgets/video_tab.dart';
import 'package:glimmer_app/ui/home/widgets/home_shell.dart';
import 'package:glimmer_app/utils/result.dart';

import '../../../../testing/fakes/fake_repositories.dart';

const _url = 'http://192.168.1.50';
final _vi = lookupAppLocalizations(const Locale('vi'));

Map<String, dynamic> _state({bool media = true}) => {
  'fw': '0.26.0',
  'ip': '192.168.1.50',
  'skills': ['agent', 'fun'],
  'skills_on': ['agent', 'fun'],
  if (media) 'media': {'state': 'none'},
};

void main() {
  late DeviceRig rig;
  late FakeVideoLibraryRepository lib;
  late FakeVideoPlayerRepository player;
  late VideoPlaybackUseCase pb;
  late VideoTabViewModel vm;
  var updates = 0;
  var finds = 0;

  setUp(() async {
    rig = await DeviceRig.create();
    lib = FakeVideoLibraryRepository();
    player = FakeVideoPlayerRepository();
    pb = VideoPlaybackUseCase(device: rig.repo, library: lib, player: player, server: FakePhotoServerRepository());
    vm = VideoTabViewModel(videos: VideoLibraryUseCase(library: lib, playback: pb), playback: pb, device: rig.repo);
    rig.api.on(_url, 'POST', '/api/media', {'ok': true});
    updates = 0;
    finds = 0;
  });
  tearDown(() async {
    vm.dispose();
    await pb.dispose();
    rig.repo.dispose();
  });

  Future<void> pump(WidgetTester t, {bool media = true}) async {
    await t.runAsync(() => rig.connect(_url, _state(media: media)));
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
        body: Column(children: [
          Expanded(child: ListView(children: [VideoTab(viewModel: vm, onUpdateFirmware: () => updates++, onFindDevice: () => finds++)])),
          NowPlayingBar(viewModel: vm),
        ]),
      ),
    ));
    await t.runAsync(() => Future<void>.delayed(const Duration(milliseconds: 30)));
    await t.pump();
  }

  testWidgets('empty: "chưa có video", title, the add button; no note', (t) async {
    await pump(t);
    expect(find.text(_vi.videoLibraryEmptyMeta), findsOneWidget);
    expect(find.text(_vi.videoEmptyTitle), findsOneWidget);
    expect(find.text(_vi.videoNote), findsNothing);
  });

  testWidgets('R-VD-2 rows newest first with meta; R-VD-7 old firmware: amber card, ▶ dim, Cập nhật → Thiết bị',
      (t) async {
    await t.runAsync(() async {
      await lib.add(path: '/a', title: 'Mèo con');
      await lib.add(path: '/b', title: 'Biển');
    });
    await pump(t, media: false);
    expect(find.text(_vi.videoOldFwTitle), findsOneWidget);
    expect(find.text(_vi.videoStatusOldFw), findsOneWidget);
    final names = find.textContaining(RegExp(r'^(Biển|Mèo con)$'));
    expect(t.widgetList<Text>(names).map((w) => w.data), ['Biển', 'Mèo con']);
    expect(find.text(_vi.videoRowMeta('00:30', '1 KB')), findsNWidgets(2));
    await t.tap(find.text(_vi.videoOldFwAction));
    expect(updates, 1);
    await t.tap(find.bySemanticsLabel(_vi.videoOldFwPlayA11y('Biển')));
    await t.pump();
    expect(rig.posts('/api/media'), isEmpty);
  });

  testWidgets('R-VD-7 ▶ plays on the device: the row turns, NowPlayingBar shows; R-VD-3 a format error card', (t) async {
    await t.runAsync(() => lib.add(path: '/a', title: 'Mèo con'));
    await pump(t);
    await t.runAsync(() async {
      await vm.playOnDevice(lib.videos.single);
    });
    await t.pump();
    expect(rig.posts('/api/media').single.body, {'play': 1});
    expect(find.text(_vi.videoPlayingBadge), findsOneWidget);
    expect(find.text(_vi.videoNowPlaying), findsOneWidget);
    expect(find.text(_vi.videoStatusPlaying), findsOneWidget);
    lib.addAnswer = const Result.error(AppError(AppErrorKind.videoFormat));
    lib.picked = (path: '/x.avi', name: 'phim');
    await t.runAsync(vm.add);
    await t.pump();
    expect(find.text(_vi.videoAddFormatTitle), findsOneWidget);
    expect(find.text(_vi.videoAddFormatBody('phim')), findsOneWidget);
    await t.runAsync(vm.stop);
    await t.pump();
    expect(find.text(_vi.videoNowPlaying), findsNothing);
  });

  testWidgets('the main tabs: the bar above the bottom bar while the device plays, nothing once it stops', (t) async {
    await t.runAsync(() async {
      await rig.connect(_url, _state());
      await lib.add(path: '/a', title: 'Mèo con');
      await vm.load();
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
      home: HomeShell(
        waiting: 0,
        badge: null,
        index: 0,
        onSelect: (_) {},
        player: NowPlayingBar(viewModel: vm),
        child: const SizedBox(),
      ),
    ));
    expect(find.text(_vi.videoNowPlaying), findsNothing);
    await t.runAsync(() => vm.playOnDevice(lib.videos.single));
    await t.pump();
    expect(find.text(_vi.videoNowPlaying), findsOneWidget);
    expect(find.text('Mèo con'), findsOneWidget);
    expect(find.byType(NavigationBar), findsOneWidget);
    await t.runAsync(vm.stop);
    await t.pump();
    expect(find.text(_vi.videoNowPlaying), findsNothing);
  });

  testWidgets('R-VD-8 Thêm cả thư mục: progress box, episodes at the top as they finish, Huỷ, then the skipped card',
      (t) async {
    await t.runAsync(() => lib.add(path: '/old', title: 'Chuyến đi'));
    await pump(t);
    expect(find.text(_vi.videoAdd), findsOneWidget);
    expect(find.text(_vi.videoAddFolder), findsOneWidget);
    lib.folder = const VideoFolder(name: 'Mèo Mun', files: [
      FolderFile(uri: 'content://f/2', name: 'Tập 2.mp4', mime: 'video/mp4'),
      FolderFile(uri: 'content://f/1', name: 'Tập 1.mp4', mime: 'video/mp4'),
      FolderFile(uri: 'content://f/x', name: 'bìa.jpg', mime: 'image/jpeg'),
      FolderFile(uri: 'content://f/3', name: 'Tập 3.mkv', mime: 'video/x-matroska'),
    ]);
    lib.answers['content://f/3'] = const Result.error(AppError(AppErrorKind.videoFormat));
    final gate = Completer<void>();
    lib.beforeAdd = (path) async {
      if (path == 'content://f/2') await gate.future;
    };
    await t.runAsync(() async {
      unawaited(vm.addFolder());
      await Future<void>.delayed(const Duration(milliseconds: 30));
    });
    await t.pump();
    expect(find.text(_vi.videoFolderTitle('Mèo Mun')), findsOneWidget);
    expect(find.text(_vi.videoFolderProgress('2', '3', '33')), findsOneWidget);
    expect(find.text(_vi.videoFolderFile('Tập 2.mp4', '0', '1')), findsOneWidget);
    // Tập 1 is done: at the top of the list, counted.
    final names = find.textContaining(RegExp(r'^(Tập 1|Chuyến đi)$'));
    expect(t.widgetList<Text>(names).map((w) => w.data), ['Tập 1', 'Chuyến đi']);
    expect(find.text(_vi.videoLibraryMeta('2', '2 KB')), findsOneWidget);
    gate.complete();
    await t.runAsync(() => Future<void>.delayed(const Duration(milliseconds: 30)));
    await t.pump();
    expect(find.text(_vi.videoFolderTitle('Mèo Mun')), findsNothing);
    expect(find.text(_vi.videoFolderDoneSkipped('2', '2')), findsOneWidget);
    expect(find.text('• ${_vi.videoSkipLine('bìa.jpg', _vi.videoSkipNotVideo)}'), findsOneWidget);
    expect(find.text('• ${_vi.videoSkipLine('Tập 3.mkv', _vi.videoSkipFormat)}'), findsOneWidget);
    await t.tap(find.text(_vi.commonClose));
    await t.pump();
    expect(find.text(_vi.videoFolderDoneSkipped('2', '2')), findsNothing);
  });

  testWidgets('R-VD-8 Huỷ of the folder box keeps the episodes done; no skipped card when nothing was left out',
      (t) async {
    await pump(t);
    lib.folder = const VideoFolder(name: 'Phim', files: [
      FolderFile(uri: 'content://f/1', name: 'Tập 1.mp4', mime: 'video/mp4'),
      FolderFile(uri: 'content://f/2', name: 'Tập 2.mp4', mime: 'video/mp4'),
    ]);
    final gate = Completer<void>();
    lib.beforeAdd = (path) async {
      if (path == 'content://f/2') {
        await gate.future;
        lib.addAnswer = const Result.error(AppError(AppErrorKind.cancelled));
      }
    };
    await t.runAsync(() async {
      unawaited(vm.addFolder());
      await Future<void>.delayed(const Duration(milliseconds: 30));
    });
    await t.pump();
    expect(find.text(_vi.videoFolderTitle('Phim')), findsOneWidget);
    await t.tap(find.text(_vi.commonCancel));
    gate.complete();
    await t.runAsync(() => Future<void>.delayed(const Duration(milliseconds: 30)));
    await t.pump();
    expect(lib.cancelled, isTrue);
    expect(lib.videos.map((v) => v.title), ['Tập 1']);
    expect(find.text('Tập 1'), findsOneWidget);
    expect(find.text(_vi.videoFolderTitle('Phim')), findsNothing);
    expect(find.textContaining(_vi.videoFolderDoneSkipped('1', '0')), findsNothing);
  });

  testWidgets('R-VD-9 no device: coral card + status, ▶ dim; adding still works; Tìm thiết bị → Kết nối', (t) async {
    await t.runAsync(() => lib.add(path: '/a', title: 'Mèo con'));
    await pump(t);
    await t.runAsync(() async {
      rig.api.gone(_url);
      await rig.repo.refresh();
    });
    await t.pump();
    expect(find.text(_vi.videoNoDeviceTitle), findsOneWidget);
    expect(find.text(_vi.videoStatusNoDevice), findsOneWidget);
    expect(find.text(_vi.videoOldFwTitle), findsNothing);
    await t.tap(find.bySemanticsLabel(_vi.videoNoDevicePlayA11y('Mèo con')));
    await t.pump();
    expect(rig.posts('/api/media'), isEmpty);
    lib.picked = (path: '/b.mp4', name: 'Biển');
    await t.tap(find.text(_vi.videoAdd));
    await t.runAsync(() => Future<void>.delayed(const Duration(milliseconds: 30)));
    await t.pump();
    expect(find.text('Biển'), findsOneWidget);
    await t.tap(find.text(_vi.videoNoDeviceAction));
    expect(finds, 1);
  });
}
