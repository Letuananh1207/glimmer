import 'dart:async';
import 'dart:typed_data';

import 'package:flutter/material.dart';

import '../../../domain/models/device_photo.dart';
import '../../../l10n/app_localizations.dart';
import '../../../routing/routes.dart';
import '../../core/themes/app_colors.dart';
import '../../core/themes/app_text.dart';
import '../view_models/library_tab_view_model.dart';
import '../view_models/library_view_model.dart';
import '../view_models/photo_tab_view_model.dart';
import '../view_models/video_tab_view_model.dart';
import 'library_segments.dart';
import 'library_tab.dart';
import 'photo_tab.dart';
import 'video_tab.dart';

/// Kho (screen_specs §12, design 2026-11-29.19; tab 2 of the bottom bar): đầu màn "Kho" + dòng phụ, `LibrarySegments`
/// Ảnh · Video (R-KHO-1: luôn có, nhớ mục đang chọn), rồi Kho ảnh (`LibraryTab`; firmware không có `photo_source` →
/// ảnh trên thiết bị, R-AK-5) hoặc Kho video (`VideoTab`). The `NowPlayingBar` sits above the bottom bar (the shell).
class LibraryScreen extends StatefulWidget {
  const LibraryScreen({
    super.key,
    required this.viewModel,
    required this.photos,
    required this.library,
    required this.video,
    required this.onCropPhoto,
    required this.onUpdateFirmware,
  });

  final LibraryViewModel viewModel;

  /// Ảnh of a firmware without `photo_source`: the device's own photos (R-AK-5).
  final PhotoTabViewModel photos;

  /// Ảnh = Kho ảnh (R-AK-1…5).
  final LibraryTabViewModel library;

  /// Video = Kho video (R-VD-2…9).
  final VideoTabViewModel video;

  /// Open PhotoCrop (above the tabs); completes when it closes — with the crop when it was "Thêm vào kho".
  final Future<PhotoPixels?> Function(PhotoCropArgs args) onCropPhoto;

  /// `videoOldFwAction` → Thiết bị.
  final VoidCallback onUpdateFirmware;

  @override
  State<LibraryScreen> createState() => _LibraryScreenState();
}

class _LibraryScreenState extends State<LibraryScreen> {
  LibraryViewModel get _vm => widget.viewModel;

  static const _headPad = EdgeInsets.fromLTRB(AppSpace.xl, AppSpace.l, AppSpace.xl, AppSpace.s);

  @override
  void initState() {
    super.initState();
    // Both counts of the segments, whichever section shows.
    Future.microtask(() {
      unawaited(widget.video.load());
      unawaited(_vm.photoSource != null ? widget.library.load() : widget.photos.load());
    });
  }

  Future<void> _crop(Uint8List image, PhotoInfo info) => widget.onCropPhoto((image: image, info: info, library: false));

  Future<PhotoPixels?> _cropForLibrary(Uint8List image) =>
      widget.onCropPhoto((image: image, info: const PhotoInfo(), library: true));

  Future<void> _refresh() => switch (_vm.segment) {
    LibrarySegment.video => widget.video.load(),
    LibrarySegment.photo => _vm.photoSource != null ? widget.library.load() : widget.photos.load(),
  };

  int? _photoCount() {
    if (_vm.photoSource != null) return widget.library.items == null ? null : widget.library.count;
    return widget.photos.gallery?.items.length ?? _vm.devicePhotos;
  }

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    return RefreshIndicator(
      onRefresh: _refresh,
      child: ListenableBuilder(
        listenable: _vm,
        builder: (context, _) {
          final source = _vm.photoSource;
          return ListView(padding: const EdgeInsets.only(bottom: AppSpace.l), children: [
            Padding(
              padding: _headPad,
              child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
                Text(l.libraryTitle, style: AppFonts.screenTitle.copyWith(color: AppColors.ink)),
                const SizedBox(height: AppSpace.xs),
                Text(l.librarySubtitle, maxLines: 1, overflow: TextOverflow.ellipsis, style: AppFonts.label),
              ]),
            ),
            ListenableBuilder(
              listenable: Listenable.merge([widget.library, widget.photos, widget.video]),
              builder: (context, _) => LibrarySegments(
                selected: _vm.segment,
                photos: _photoCount(),
                videos: widget.video.items == null ? null : widget.video.count,
                onSelect: _vm.select,
              ),
            ),
            switch (_vm.segment) {
              LibrarySegment.photo when source != null =>
                LibraryTab(viewModel: widget.library, source: source, onCrop: _cropForLibrary),
              LibrarySegment.photo =>
                PhotoTab(viewModel: widget.photos, deviceCount: _vm.devicePhotos, onCrop: _crop),
              LibrarySegment.video => VideoTab(
                viewModel: widget.video,
                onUpdateFirmware: widget.onUpdateFirmware,
                onFindDevice: _vm.findDevice,
              ),
            },
          ]);
        },
      ),
    );
  }
}
