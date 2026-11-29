import 'package:flutter/material.dart';

import '../../../domain/models/video_folder.dart';
import '../../../l10n/app_localizations.dart';
import '../../core/themes/app_colors.dart';
import '../../core/themes/app_text.dart';

abstract final class _S {
  static const radius = 12.0, spin = 20.0, stroke = 2.5, gap = 10.0, title = 13.0, sub = 12.0, file = 11.0;
  static const bar = 4.0, barRadius = 2.0, cancel = 13.0, cancelPad = 10.0;
  static const skipPad = EdgeInsets.symmetric(horizontal: AppSpace.l, vertical: 14);
  static const skipMargin = EdgeInsets.symmetric(horizontal: AppSpace.l, vertical: 6);
  static const skipTitle = 14.0, skipLine = 13.0, skipLineH = 19 / 13, skipIndent = 16.0, skipTop = 6.0;
  static const maxLines = 5;
}

TextStyle _mono(double size, {FontWeight weight = FontWeight.w400, Color color = AppColors.ink, double? height}) =>
    TextStyle(fontFamily: AppFonts.family, fontSize: size, fontWeight: weight, color: color, height: height);

/// `FolderImportProgress` (§12 `folderAdding`): hộp `panel2` bo 12 đệm 12, cách 8 — vòng xoay 20 `skillVideo` +
/// `videoFolderTitle` 13/700 ink (1 dòng) + `videoFolderProgress` 12 inkDim; nút chữ Huỷ 13 inkDim
/// (`videoFolderCancelA11y`); thanh 4 (% cả thư mục); `videoFolderFile` 11 muted.
class FolderImportProgress extends StatelessWidget {
  const FolderImportProgress({super.key, required this.progress, required this.onCancel});

  final FolderProgress progress;
  final VoidCallback onCancel;

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    final p = progress;
    return Semantics(
      container: true,
      liveRegion: true,
      child: Container(
        padding: const EdgeInsets.all(AppSpace.m),
        decoration: BoxDecoration(color: AppColors.panel2, borderRadius: BorderRadius.circular(_S.radius)),
        child: Column(crossAxisAlignment: CrossAxisAlignment.stretch, children: [
          Row(children: [
            const SizedBox.square(
              dimension: _S.spin,
              child: CircularProgressIndicator(strokeWidth: _S.stroke, color: AppColors.skillVideo),
            ),
            const SizedBox(width: _S.gap),
            Expanded(
              child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
                Text(l.videoFolderTitle(p.folder),
                    maxLines: 1, overflow: TextOverflow.ellipsis, style: _mono(_S.title, weight: FontWeight.w700)),
                const SizedBox(height: 2),
                if (p.total > 0)
                  Text(l.videoFolderProgress('${p.index}', '${p.total}', '${p.percent}'),
                      style: _mono(_S.sub, color: AppColors.inkDim)),
              ]),
            ),
            Semantics(
              button: true,
              label: l.videoFolderCancelA11y,
              excludeSemantics: true,
              child: TextButton(
                onPressed: onCancel,
                style: TextButton.styleFrom(
                  minimumSize: const Size(AppSize.tapMin, AppSize.tapMin),
                  padding: const EdgeInsets.symmetric(horizontal: _S.cancelPad),
                ),
                child: Text(l.commonCancel, style: _mono(_S.cancel, weight: FontWeight.w500, color: AppColors.inkDim)),
              ),
            ),
          ]),
          const SizedBox(height: AppSpace.s),
          ClipRRect(
            borderRadius: BorderRadius.circular(_S.barRadius),
            child: LinearProgressIndicator(
              value: p.percent / 100,
              minHeight: _S.bar,
              backgroundColor: AppColors.panel2,
              color: AppColors.skillVideo,
            ),
          ),
          if (p.file.isNotEmpty) ...[
            const SizedBox(height: AppSpace.s),
            Text(l.videoFolderFile(p.file, '${p.filePct}', '${p.done}'), style: _mono(_S.file, color: AppColors.muted)),
          ],
        ]),
      ),
    );
  }
}

/// `SkippedFilesCard` (§12 `folderSkipped`): thẻ `role=status` `panel2` bo 14 trên thẻ kho — `videoFolderDoneSkipped`
/// 14/700 amber; danh sách 13 inkDim, mỗi dòng `videoSkipLine` (≤ 5 dòng rồi "+ n tệp khác"); nút chữ `commonClose`
/// `clawd`.
class SkippedFilesCard extends StatelessWidget {
  const SkippedFilesCard({super.key, required this.result, required this.onClose});

  final FolderImportResult result;
  final VoidCallback onClose;

  static String reason(AppLocalizations l, SkipReason r) => switch (r) {
    SkipReason.format => l.videoSkipFormat,
    SkipReason.broken => l.videoSkipBroken,
    SkipReason.notVideo => l.videoSkipNotVideo,
    SkipReason.noSpace => l.videoSkipNoSpace,
  };

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    final skipped = result.skipped;
    final shown = skipped.length > _S.maxLines ? _S.maxLines - 1 : skipped.length;
    final line = _mono(_S.skipLine, color: AppColors.inkDim, height: _S.skipLineH);
    return Semantics(
      container: true,
      liveRegion: true,
      child: Container(
        margin: _S.skipMargin,
        padding: _S.skipPad,
        decoration: BoxDecoration(color: AppColors.panel2, borderRadius: BorderRadius.circular(AppSize.radiusCard)),
        child: Column(crossAxisAlignment: CrossAxisAlignment.stretch, children: [
          Text(l.videoFolderDoneSkipped('${result.added}', '${skipped.length}'),
              style: _mono(_S.skipTitle, weight: FontWeight.w700, color: AppColors.amber)),
          const SizedBox(height: _S.skipTop),
          for (final s in skipped.take(shown))
            Padding(
              padding: const EdgeInsets.only(left: _S.skipIndent),
              child: Text('• ${l.videoSkipLine(s.name, reason(l, s.reason))}', style: line),
            ),
          if (shown < skipped.length)
            Padding(
              padding: const EdgeInsets.only(left: _S.skipIndent),
              child: Text(l.devVideoSkipMore('${skipped.length - shown}'), style: line),
            ),
          Align(
            alignment: Alignment.centerRight,
            child: TextButton(
              onPressed: onClose,
              child: Text(l.commonClose, style: AppFonts.button.copyWith(color: AppColors.clawd)),
            ),
          ),
        ]),
      ),
    );
  }
}
