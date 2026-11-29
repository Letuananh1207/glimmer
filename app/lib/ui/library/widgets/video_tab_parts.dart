import 'package:flutter/material.dart';

import '../../../domain/models/video_item.dart';
import '../../../l10n/app_localizations.dart';
import '../../core/widgets/pixel_icon.dart';
import '../../core/themes/app_colors.dart';
import '../../core/themes/app_text.dart';
import '../view_models/video_tab_view_model.dart';

abstract final class _S {
  static const addH = 52.0, addRadius = 12.0, plus = 22.0, dash = 5.0, gap = 4.0, stroke = 1.5, label = 13.0;
  static const folder = 18.0, addGap = 6.0, addPadV = 6.0;
  static const dot = 8.0, status = 12.0, statusRadius = 10.0, statusV = 10.0;
  static const emptyIcon = 3.0, emptyTitle = 16.0, emptyBody = 13.0, emptyButtonH = 48.0, emptyRadius = 24.0;
  static const emptyTop = 28.0, emptyGap = 10.0, note = 12.0, noteTop = 6.0, noteIconTop = 2.0;
}

/// Dòng trạng thái (`panel2` bo 10, đệm 10 12): chấm 8 + chữ 12 ink — `videoFreeSpace` (muted), `videoStatusPlaying`
/// (mint), `videoStatusPaused` (amber), `videoStatusOldFw` (amber), `videoStatusNoDevice` (coral, R-VD-9).
class VideoStatusLine extends StatelessWidget {
  const VideoStatusLine({super.key, required this.vm});

  final VideoTabViewModel vm;

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    final p = vm.playback;
    final free = vm.free;
    final (Color dot, String text) = vm.noDevice
        ? (AppColors.coral, l.videoStatusNoDevice)
        : vm.oldFirmware
        ? (AppColors.amber, l.videoStatusOldFw)
        : p.state == PlayState.play || p.state == PlayState.buffer
        ? (AppColors.mint, l.videoStatusPlaying)
        : p.state == PlayState.pause
        ? (AppColors.amber, l.videoStatusPaused(vm.clock(vm.positionMs), vm.clock(p.durMs)))
        : (AppColors.muted, free == null ? l.videoLibraryEmptyMeta : l.videoFreeSpace(vm.size(free)));
    return Container(
      padding: const EdgeInsets.symmetric(horizontal: AppSpace.m, vertical: _S.statusV),
      decoration: BoxDecoration(color: AppColors.panel2, borderRadius: BorderRadius.circular(_S.statusRadius)),
      child: Row(children: [
        Container(width: _S.dot, height: _S.dot, decoration: BoxDecoration(color: dot, shape: BoxShape.circle)),
        const SizedBox(width: AppSpace.s),
        Expanded(
          child: Text(text, style: const TextStyle(fontFamily: AppFonts.family, fontSize: _S.status, color: AppColors.ink)),
        ),
      ]),
    );
  }
}

/// `AddVideoButtons` (§12): hàng hai nút chia đều, cách nhau 8 — "+ `videoAdd`" và icon thư mục 18 + `videoAddFolder`;
/// mỗi nút cao ≥ 52, bo 12, viền đứt 1,5 `skillVideo`, nền `skillVideoWash`, chữ 13/700 `skillVideo`, 1 dòng. Null
/// callbacks (an add running) = the buttons wait.
class AddVideoButtons extends StatelessWidget {
  const AddVideoButtons({super.key, required this.onAdd, required this.onAddFolder});

  final VoidCallback? onAdd, onAddFolder;

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    return Row(children: [
      Expanded(
        child: _DashedButton(
          onTap: onAdd,
          icon: const Text('+',
              style: TextStyle(fontFamily: AppFonts.family, fontSize: _S.plus, height: 1, color: AppColors.skillVideo)),
          label: l.videoAdd,
        ),
      ),
      const SizedBox(width: AppSpace.s),
      Expanded(
        child: _DashedButton(
          onTap: onAddFolder,
          icon: const Icon(Icons.folder, size: _S.folder, color: AppColors.skillVideo),
          label: l.videoAddFolder,
        ),
      ),
    ]);
  }
}

class _DashedButton extends StatelessWidget {
  const _DashedButton({required this.onTap, required this.icon, required this.label});

  final VoidCallback? onTap;
  final Widget icon;
  final String label;

  @override
  Widget build(BuildContext context) => InkWell(
    onTap: onTap,
    borderRadius: BorderRadius.circular(_S.addRadius),
    child: CustomPaint(
      painter: _Dashed(),
      child: Container(
        constraints: const BoxConstraints(minHeight: _S.addH),
        padding: const EdgeInsets.symmetric(horizontal: AppSpace.s, vertical: _S.addPadV),
        alignment: Alignment.center,
        decoration: BoxDecoration(color: AppColors.skillVideoWash, borderRadius: BorderRadius.circular(_S.addRadius)),
        child: Row(mainAxisSize: MainAxisSize.min, children: [
          icon,
          const SizedBox(width: _S.addGap),
          Flexible(
            child: Text(label,
                maxLines: 1,
                overflow: TextOverflow.ellipsis,
                style: const TextStyle(
                    fontFamily: AppFonts.family,
                    fontSize: _S.label,
                    fontWeight: FontWeight.w700,
                    color: AppColors.skillVideo)),
          ),
        ]),
      ),
    ),
  );
}

class _Dashed extends CustomPainter {
  @override
  void paint(Canvas canvas, Size size) {
    final paint = Paint()
      ..color = AppColors.skillVideo
      ..style = PaintingStyle.stroke
      ..strokeWidth = _S.stroke;
    final path = Path()..addRRect(RRect.fromRectAndRadius(Offset.zero & size, const Radius.circular(_S.addRadius)));
    for (final m in path.computeMetrics()) {
      for (var d = 0.0; d < m.length; d += _S.dash + _S.gap) {
        canvas.drawPath(m.extractPath(d, d + _S.dash), paint);
      }
    }
  }

  @override
  bool shouldRepaint(_Dashed old) => false;
}

/// `videosEmpty`: phim pixel 48 muted, `videoEmptyTitle` 16/700, `videoEmptyBody` 13 inkDim, nút chính cao 48 bo 24
/// `skillVideo` chữ `bg`; dưới nó nút viền cao 48 bo 24 (viền 1 `line`, icon thư mục 18 + `videoAddFolder` 500
/// `skillVideo`).
class VideoEmpty extends StatelessWidget {
  const VideoEmpty({super.key, required this.onAdd, required this.onAddFolder});

  final VoidCallback? onAdd, onAddFolder;

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    return Padding(
      padding: const EdgeInsets.fromLTRB(AppSpace.s, _S.emptyTop, AppSpace.s, AppSpace.s),
      child: Column(children: [
        PixelIcon('assets/icons/dock-video.svg', color: AppColors.muted, scale: _S.emptyIcon),
        const SizedBox(height: _S.emptyGap),
        Text(l.videoEmptyTitle,
            textAlign: TextAlign.center,
            style: const TextStyle(
                fontFamily: AppFonts.family, fontSize: _S.emptyTitle, fontWeight: FontWeight.w700, color: AppColors.ink)),
        const SizedBox(height: _S.emptyGap),
        Text(l.videoEmptyBody,
            textAlign: TextAlign.center,
            style: const TextStyle(fontFamily: AppFonts.family, fontSize: _S.emptyBody, color: AppColors.inkDim)),
        const SizedBox(height: _S.emptyGap),
        FilledButton(
          onPressed: onAdd,
          style: FilledButton.styleFrom(
            backgroundColor: AppColors.skillVideo,
            foregroundColor: AppColors.bg,
            minimumSize: const Size(0, _S.emptyButtonH),
            padding: const EdgeInsets.symmetric(horizontal: AppSpace.xxl),
            shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(_S.emptyRadius)),
            textStyle: AppFonts.button.copyWith(fontWeight: FontWeight.w700),
          ),
          child: Text('+  ${l.videoAdd}'),
        ),
        const SizedBox(height: _S.emptyGap),
        OutlinedButton.icon(
          onPressed: onAddFolder,
          icon: const Icon(Icons.folder, size: _S.folder, color: AppColors.skillVideo),
          label: Text(l.videoAddFolder),
          style: OutlinedButton.styleFrom(
            foregroundColor: AppColors.skillVideo,
            minimumSize: const Size(0, _S.emptyButtonH),
            padding: const EdgeInsets.symmetric(horizontal: AppSpace.xl),
            side: const BorderSide(color: AppColors.line),
            shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(_S.emptyRadius)),
            textStyle: AppFonts.button,
          ),
        ),
      ]),
    );
  }
}

/// Icon tv 12 `skillVideo` + `videoNote` 12 muted.
class VideoNote extends StatelessWidget {
  const VideoNote({super.key});

  @override
  Widget build(BuildContext context) => Padding(
    padding: const EdgeInsets.fromLTRB(AppSpace.xl, _S.noteTop, AppSpace.xl, 0),
    child: Row(crossAxisAlignment: CrossAxisAlignment.start, children: [
      const Padding(
        padding: EdgeInsets.only(top: _S.noteIconTop),
        child: Icon(Icons.tv, size: _S.note, color: AppColors.skillVideo),
      ),
      const SizedBox(width: AppSpace.s),
      Expanded(child: Text(AppLocalizations.of(context).videoNote, style: AppFonts.label.copyWith(letterSpacing: 0))),
    ]),
  );
}
