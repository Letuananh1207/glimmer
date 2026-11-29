import 'package:flutter/material.dart';

import '../../../domain/models/video_item.dart';
import '../../../l10n/app_localizations.dart';
import '../../core/themes/app_colors.dart';
import '../../core/themes/app_text.dart';
import '../view_models/video_tab_view_model.dart';
import 'player_sheet.dart';
import 'video_rows.dart';

/// `NowPlayingBar` (screen_specs §11): while the device plays — at the bottom, over everything; progress 3 px, the
/// thumbnail 64×48 + label + title + `videoTime`, volume 44, the main button 48 (pause / play; spinner while
/// buffering; dim when the device is lost + `commonRetry`). A tap → `PlayerSheet`.
class NowPlayingBar extends StatelessWidget {
  const NowPlayingBar({super.key, required this.viewModel});

  final VideoTabViewModel viewModel;

  static const _progress = 3.0,
      _main = 48.0,
      _label = 11.0,
      _title = 13.0,
      _icon = 24.0;

  @override
  Widget build(BuildContext context) => ListenableBuilder(
    listenable: viewModel,
    builder: (context, _) {
      final l = AppLocalizations.of(context);
      final p = viewModel.playback;
      final v = viewModel.playing;
      if (!p.active || v == null) return const SizedBox.shrink();
      final lost = p.deviceLost;
      final buffering = p.state == PlayState.buffer;
      final pos = viewModel.positionMs;
      final (String label, Color labelColor) = lost
          ? (l.videoDeviceLost, AppColors.coral)
          : buffering
          ? (l.videoBuffering, AppColors.amber)
          : p.state == PlayState.pause
          ? (l.videoPaused, AppColors.muted)
          : (l.videoNowPlaying, AppColors.muted);
      return Material(
        color: AppColors.panel,
        child: DecoratedBox(
          decoration: const BoxDecoration(
            border: Border(top: BorderSide(color: AppColors.line)),
          ),
          child: Column(
            mainAxisSize: MainAxisSize.min,
            children: [
              LinearProgressIndicator(
                value: p.durMs > 0 ? (pos / p.durMs).clamp(0.0, 1.0) : 0,
                minHeight: _progress,
                backgroundColor: AppColors.panel2,
                color: lost ? AppColors.muted : AppColors.skillVideo,
              ),
              Padding(
                padding: const EdgeInsets.fromLTRB(
                  AppSpace.l,
                  10,
                  AppSpace.m,
                  14,
                ),
                child: Row(
                  children: [
                    Expanded(
                      child: InkWell(
                        onTap: () => showPlayerSheet(context, viewModel),
                        child: Row(
                          children: [
                            VideoThumb(
                              thumb: viewModel.thumb(v.id),
                              w: 64,
                              h: 48,
                            ),
                            const SizedBox(width: AppSpace.m),
                            Expanded(
                              child: Column(
                                crossAxisAlignment: CrossAxisAlignment.start,
                                children: [
                                  Text(
                                    label,
                                    style: TextStyle(
                                      fontFamily: AppFonts.family,
                                      fontSize: _label,
                                      color: labelColor,
                                    ),
                                  ),
                                  Text(
                                    v.title,
                                    maxLines: 1,
                                    overflow: TextOverflow.ellipsis,
                                    style: const TextStyle(
                                      fontFamily: AppFonts.family,
                                      fontSize: _title,
                                      fontWeight: FontWeight.w700,
                                      color: AppColors.ink,
                                    ),
                                  ),
                                  Text(
                                    l.videoTime(
                                      viewModel.clock(pos),
                                      viewModel.clock(p.durMs),
                                    ),
                                    style: const TextStyle(
                                      fontFamily: AppFonts.family,
                                      fontSize: _label,
                                      color: AppColors.muted,
                                    ),
                                  ),
                                ],
                              ),
                            ),
                          ],
                        ),
                      ),
                    ),
                    if (lost)
                      TextButton(
                        onPressed: viewModel.retry,
                        child: Text(
                          l.commonRetry,
                          style: const TextStyle(color: AppColors.clawd),
                        ),
                      )
                    else
                      IconButton(
                        tooltip: l.videoVolume,
                        onPressed: () => showPlayerSheet(context, viewModel),
                        icon: const Icon(
                          Icons.volume_up,
                          size: _icon,
                          color: AppColors.inkDim,
                        ),
                      ),
                    const SizedBox(width: AppSpace.xs),
                    if (buffering && !lost)
                      const SizedBox.square(
                        dimension: _main,
                        child: Padding(
                          padding: EdgeInsets.all(10),
                          child: CircularProgressIndicator(
                            strokeWidth: 3,
                            color: AppColors.skillVideo,
                          ),
                        ),
                      )
                    else
                      Opacity(
                        opacity: lost ? 0.38 : 1,
                        child: Semantics(
                          button: true,
                          label: p.state == PlayState.play
                              ? l.videoPause
                              : l.videoPlay,
                          child: InkResponse(
                            onTap: lost ? null : viewModel.toggle,
                            child: Container(
                              width: _main,
                              height: _main,
                              decoration: const BoxDecoration(
                                shape: BoxShape.circle,
                                color: AppColors.skillVideo,
                              ),
                              child: Icon(
                                p.state == PlayState.play
                                    ? Icons.pause
                                    : Icons.play_arrow,
                                size: _icon,
                                color: AppColors.bg,
                              ),
                            ),
                          ),
                        ),
                      ),
                  ],
                ),
              ),
            ],
          ),
        ),
      );
    },
  );
}
