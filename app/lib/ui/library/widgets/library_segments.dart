import 'package:flutter/material.dart';

import '../../../l10n/app_localizations.dart';
import '../../core/themes/app_colors.dart';
import '../../core/themes/app_text.dart';
import '../../core/widgets/pixel_icon.dart';
import '../view_models/library_view_model.dart';

abstract final class _S {
  static const margin = EdgeInsets.fromLTRB(AppSpace.l, AppSpace.xs, AppSpace.l, 6);
  static const cellH = 48.0, cellRadius = 10.0, iconScale = 1.25, label = 14.0, count = 12.0;
  static const mark = 20.0, markH = 3.0, markRadius = 2.0, markBottom = 4.0;
}

/// `LibrarySegments` (components.md, screen_specs §12): `panel` bo 14 đệm 4, hai ô chia đều cao ≥ 48 bo 10 — icon pixel
/// `dock-photo` / `dock-video` ×1,25 (màu của mục khi chọn, muted khi không) + nhãn 14 (chọn: 700 ink nền `panel2`;
/// không: 500 inkDim) + số mục 12 muted; vạch 20×3 bo 2 cách đáy 4 (mint / lilac) ở ô đang chọn. Nhãn đọc
/// `librarySegA11y`. [photos] / [videos] null = not counted yet.
class LibrarySegments extends StatelessWidget {
  const LibrarySegments({
    super.key,
    required this.selected,
    required this.photos,
    required this.videos,
    required this.onSelect,
  });

  final LibrarySegment selected;
  final int? photos, videos;
  final ValueChanged<LibrarySegment> onSelect;

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    return Semantics(
      label: l.libraryTitle,
      container: true,
      child: Container(
        margin: _S.margin,
        padding: const EdgeInsets.all(AppSpace.xs),
        decoration: BoxDecoration(color: AppColors.panel, borderRadius: BorderRadius.circular(AppSize.radiusCard)),
        child: Row(children: [
          Expanded(
            child: _Cell(
              icon: 'assets/icons/dock-photo.svg',
              label: l.librarySegPhoto,
              count: photos,
              accent: AppColors.skillPhoto,
              selected: selected == LibrarySegment.photo,
              onTap: () => onSelect(LibrarySegment.photo),
            ),
          ),
          const SizedBox(width: AppSpace.xs),
          Expanded(
            child: _Cell(
              icon: 'assets/icons/dock-video.svg',
              label: l.librarySegVideo,
              count: videos,
              accent: AppColors.skillVideo,
              selected: selected == LibrarySegment.video,
              onTap: () => onSelect(LibrarySegment.video),
            ),
          ),
        ]),
      ),
    );
  }
}

class _Cell extends StatelessWidget {
  const _Cell({
    required this.icon,
    required this.label,
    required this.count,
    required this.accent,
    required this.selected,
    required this.onTap,
  });

  final String icon, label;
  final int? count;
  final Color accent;
  final bool selected;
  final VoidCallback onTap;

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    final n = count == null ? '' : '$count';
    return Semantics(
      button: true,
      selected: selected,
      label: l.librarySegA11y(label, n),
      excludeSemantics: true,
      child: Material(
        color: selected ? AppColors.panel2 : Colors.transparent,
        borderRadius: BorderRadius.circular(_S.cellRadius),
        child: InkWell(
          onTap: onTap,
          borderRadius: BorderRadius.circular(_S.cellRadius),
          child: ConstrainedBox(
            constraints: const BoxConstraints(minHeight: _S.cellH),
            child: Stack(alignment: Alignment.center, children: [
              Row(mainAxisAlignment: MainAxisAlignment.center, children: [
                PixelIcon(icon, scale: _S.iconScale, color: selected ? accent : AppColors.muted),
                const SizedBox(width: AppSpace.s),
                Text(label,
                    style: TextStyle(
                      fontFamily: AppFonts.family,
                      fontSize: _S.label,
                      fontWeight: selected ? FontWeight.w700 : FontWeight.w500,
                      color: selected ? AppColors.ink : AppColors.inkDim,
                    )),
                if (n.isNotEmpty) ...[
                  const SizedBox(width: AppSpace.s),
                  Text(n,
                      style: const TextStyle(
                          fontFamily: AppFonts.family,
                          fontSize: _S.count,
                          fontWeight: FontWeight.w500,
                          color: AppColors.muted)),
                ],
              ]),
              if (selected)
                Positioned(
                  bottom: _S.markBottom,
                  child: Container(
                    width: _S.mark,
                    height: _S.markH,
                    decoration: BoxDecoration(color: accent, borderRadius: BorderRadius.circular(_S.markRadius)),
                  ),
                ),
            ]),
          ),
        ),
      ),
    );
  }
}
