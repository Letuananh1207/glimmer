import 'package:flutter/material.dart';

import '../../../domain/models/app_error.dart';
import '../../../domain/models/video_item.dart';
import '../../../l10n/app_localizations.dart';
import '../../../utils/result.dart';
import '../../core/labels.dart';
import '../../core/themes/app_colors.dart';
import '../../core/themes/app_text.dart';
import '../../core/widgets/status_banner.dart';
import '../view_models/video_tab_view_model.dart';
import 'video_rows.dart';
import 'video_tab_parts.dart';

/// Tab Video — Kho video (screen_specs §11, design 2026-11-29.17; R-VD-1…7): thẻ báo firmware cũ / lỗi thêm, thẻ
/// "KHO VIDEO" (dòng trạng thái, "+ Thêm video", các dòng mới nhất trên / kho trống) và ghi chú.
class VideoTab extends StatefulWidget {
  const VideoTab({super.key, required this.viewModel, required this.onUpdateFirmware});

  final VideoTabViewModel viewModel;

  /// `videoOldFwAction` → Thiết bị.
  final VoidCallback onUpdateFirmware;

  @override
  State<VideoTab> createState() => _VideoTabState();
}

class _VideoTabState extends State<VideoTab> {
  VideoTabViewModel get _vm => widget.viewModel;

  static const _loading = 120.0, _barRoom = 96.0;

  @override
  void initState() {
    super.initState();
    Future.microtask(_vm.load);
  }

  Future<void> _delete(VideoItem v) async {
    if (await showDeleteVideoDialog(context, v, _vm.thumb(v.id), _vm.size(v.bytes))) {
      _vm.askDelete(v);
      await _vm.confirmDeleteNow();
    }
  }

  Future<void> _play(VideoItem v) async {
    final r = await _vm.playOnDevice(v);
    if (r case Error(:final error) when mounted) {
      ScaffoldMessenger.of(context)
          .showSnackBar(SnackBar(content: Text(AppLocalizations.of(context).error(AppError.from(error)))));
    }
  }

  Widget? _errorBanner(AppLocalizations l) {
    final err = _vm.addError;
    if (err == null) return null;
    final full = err.kind == AppErrorKind.videoFull;
    return StatusBanner(
      title: full ? l.videoAddFullTitle : l.videoAddFormatTitle,
      titleColor: AppColors.coral,
      body: full ? l.videoAddFullBody(_vm.size(err.needBytes), err.name) : l.videoAddFormatBody(err.name),
      trailing: TextButton(
        onPressed: () {
          _vm.dismissAddError();
          _vm.add();
        },
        child: Text(full ? l.commonRetry : l.videoAddPickOther, style: const TextStyle(color: AppColors.clawd)),
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    return ListenableBuilder(
      listenable: _vm,
      builder: (context, _) {
        final items = _vm.items;
        final adding = _vm.adding;
        final empty = items != null && _vm.count == 0;
        final p = _vm.playback;
        final error = _errorBanner(l);
        return Column(crossAxisAlignment: CrossAxisAlignment.stretch, children: [
          if (_vm.oldFirmware)
            StatusBanner(
              title: l.videoOldFwTitle,
              titleColor: AppColors.amber,
              body: l.videoOldFwBody,
              trailing: TextButton(onPressed: widget.onUpdateFirmware, child: Text(l.videoOldFwAction)),
            ),
          ?error,
          Card(
            child: Padding(
              padding: const EdgeInsets.fromLTRB(AppSpace.l, AppSpace.l, AppSpace.l, AppSpace.s),
              child: Column(crossAxisAlignment: CrossAxisAlignment.stretch, children: [
                Row(children: [
                  Text(l.videoLibraryLabel, style: AppFonts.label),
                  const SizedBox(width: AppSpace.s),
                  Expanded(
                    child: Text(
                      items == null
                          ? ''
                          : empty
                          ? l.videoLibraryEmptyMeta
                          : l.videoLibraryMeta('${_vm.count}', _vm.size(_vm.bytes)),
                      textAlign: TextAlign.right,
                      maxLines: 1,
                      overflow: TextOverflow.ellipsis,
                      style: AppFonts.label,
                    ),
                  ),
                ]),
                if (items == null)
                  const SizedBox(height: _loading, child: Center(child: CircularProgressIndicator()))
                else if (empty)
                  VideoEmpty(onAdd: _vm.add)
                else ...[
                  const SizedBox(height: AppSpace.m),
                  VideoStatusLine(vm: _vm),
                  const SizedBox(height: AppSpace.m),
                  VideoAddButton(onAdd: adding == null ? _vm.add : null),
                  const SizedBox(height: AppSpace.m),
                  if (adding != null)
                    VideoAddingRow(name: adding.name, percent: adding.percent, onCancel: _vm.cancelAdd),
                  for (final v in items)
                    VideoRow(
                      video: v,
                      thumb: _vm.thumb(v.id),
                      duration: _vm.clock(v.durationMs),
                      meta: l.videoRowMeta(_vm.clock(v.durationMs), _vm.size(v.bytes)),
                      state: p.id == v.id ? p.state : null,
                      canPlay: _vm.deviceCanPlay,
                      onPlay: () => _play(v),
                      onDelete: () => _delete(v),
                    ),
                ],
              ]),
            ),
          ),
          if (items != null && !empty) const VideoNote(),
          // The NowPlayingBar sits over the bottom: room for it (screen_specs §11 "Thân tab chừa 96").
          if (p.active) const SizedBox(height: _barRoom),
        ]);
      },
    );
  }
}
