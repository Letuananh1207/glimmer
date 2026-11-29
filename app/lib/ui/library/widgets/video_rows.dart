import 'dart:typed_data';

import 'package:flutter/material.dart';

import '../../../domain/models/video_item.dart';
import '../../../l10n/app_localizations.dart';
import '../../core/themes/app_colors.dart';
import '../../core/themes/app_text.dart';

/// Kho video's sizes (screen_specs §11).
abstract final class VideoSizes {
  static const thumbW = 96.0, thumbH = 72.0, thumbRadius = 8.0, badge = 9.0, durText = 10.0, border = 2.0, tag = 4.0;
  static const rowMinH = 88.0, name = 14.0, meta = 12.0, play = 44.0, icon = 24.0, dim = 0.38, spin = 24.0;
  static const cancel = 13.0, bar = 4.0, barRadius = 2.0, overlay = 0.62;
}

TextStyle _mono(double size, {FontWeight weight = FontWeight.w400, Color color = AppColors.ink}) =>
    TextStyle(fontFamily: AppFonts.family, fontSize: size, fontWeight: weight, color: color);

/// Hình nhỏ 96×72 bo 8 (khung ở giây thứ 1) + thời lượng góc dưới phải (10/700 ink trên `bg` 80 %, bo 4); đang phát:
/// viền trong 2 `skillVideo` + nhãn `videoPlayingBadge` (9/700 `bg` trên `skillVideo`, góc trên trái).
class VideoThumb extends StatelessWidget {
  const VideoThumb({
    super.key,
    required this.thumb,
    this.duration,
    this.playing = false,
    this.w = VideoSizes.thumbW,
    this.h = VideoSizes.thumbH,
  });

  final Uint8List? thumb;
  final String? duration;
  final bool playing;
  final double w, h;

  Widget _tag(String text, Color bg, TextStyle style) => Container(
    padding: const EdgeInsets.symmetric(horizontal: VideoSizes.tag, vertical: 1),
    decoration: BoxDecoration(color: bg, borderRadius: BorderRadius.circular(VideoSizes.tag)),
    child: Text(text, style: style),
  );

  @override
  Widget build(BuildContext context) {
    final t = thumb;
    return SizedBox(
      width: w,
      height: h,
      child: ClipRRect(
        borderRadius: BorderRadius.circular(VideoSizes.thumbRadius),
        child: Stack(fit: StackFit.expand, children: [
          if (t != null && t.isNotEmpty)
            Image.memory(t,
                fit: BoxFit.cover,
                gaplessPlayback: true,
                errorBuilder: (_, _, _) => const ColoredBox(color: AppColors.panel2))
          else
            const ColoredBox(color: AppColors.panel2),
          if (playing)
            DecoratedBox(
              decoration: BoxDecoration(
                border: Border.all(color: AppColors.skillVideo, width: VideoSizes.border),
                borderRadius: BorderRadius.circular(VideoSizes.thumbRadius),
              ),
            ),
          if (playing)
            Positioned(
              left: VideoSizes.tag,
              top: VideoSizes.tag,
              child: _tag(AppLocalizations.of(context).videoPlayingBadge, AppColors.skillVideo,
                  _mono(VideoSizes.badge, weight: FontWeight.w700, color: AppColors.bg)),
            ),
          if (duration != null)
            Positioned(
              right: VideoSizes.tag,
              bottom: VideoSizes.tag,
              child: _tag(duration!, AppColors.bg.withValues(alpha: 0.8),
                  _mono(VideoSizes.durText, weight: FontWeight.w700)),
            ),
        ]),
      ),
    );
  }
}

/// `VideoRow` (cao ≥ 88, đệm 8 0, kẻ trên 1 `line`): hình nhỏ, tên 14/700 ≤ 2 dòng, [meta] 12 muted (`skillVideo` khi
/// đang phát), nút ▶ tròn 44 (`skillVideoTint`; đặc `skillVideo` khi đang phát), nút xoá 44. [canPlay] false
/// (firmware cũ / chưa nối máy): ▶ mờ 38 % nền `panel2`, [noDevice] = chưa nối máy (nhãn đọc `videoNoDevicePlayA11y`).
class VideoRow extends StatelessWidget {
  const VideoRow({
    super.key,
    required this.video,
    required this.thumb,
    required this.duration,
    required this.meta,
    required this.state,
    required this.canPlay,
    required this.onPlay,
    required this.onDelete,
    this.noDevice = false,
  });

  final VideoItem video;
  final Uint8List? thumb;
  final String duration, meta;

  /// Its playback when it is the one playing (null = not).
  final PlayState? state;
  final bool canPlay, noDevice;
  final VoidCallback onPlay, onDelete;

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    final current = state != null && state != PlayState.stop && state != PlayState.end;
    final playing = current && (state == PlayState.play || state == PlayState.buffer);
    return Container(
      constraints: const BoxConstraints(minHeight: VideoSizes.rowMinH),
      padding: const EdgeInsets.symmetric(vertical: AppSpace.s),
      decoration: const BoxDecoration(border: Border(top: BorderSide(color: AppColors.line))),
      child: Row(children: [
        VideoThumb(thumb: thumb, duration: duration, playing: current),
        const SizedBox(width: AppSpace.m),
        Expanded(
          child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
            Text(video.title,
                maxLines: 2, overflow: TextOverflow.ellipsis, style: _mono(VideoSizes.name, weight: FontWeight.w700)),
            const SizedBox(height: AppSpace.xs),
            Text(meta, style: _mono(VideoSizes.meta, color: current ? AppColors.skillVideo : AppColors.muted)),
          ]),
        ),
        Opacity(
          opacity: canPlay ? 1 : VideoSizes.dim,
          child: Semantics(
            button: true,
            label: canPlay
                ? l.videoPlayOnDeviceA11y(video.title)
                : noDevice
                ? l.videoNoDevicePlayA11y(video.title)
                : l.videoOldFwPlayA11y(video.title),
            child: InkResponse(
              onTap: canPlay ? onPlay : null,
              child: Container(
                width: VideoSizes.play,
                height: VideoSizes.play,
                decoration: BoxDecoration(
                  shape: BoxShape.circle,
                  color: !canPlay ? AppColors.panel2 : current ? AppColors.skillVideo : AppColors.skillVideoTint,
                ),
                child: Icon(playing ? Icons.pause : Icons.play_arrow,
                    size: VideoSizes.icon, color: current ? AppColors.bg : AppColors.skillVideo),
              ),
            ),
          ),
        ),
        IconButton(
          tooltip: l.videoDeleteA11y(video.title),
          onPressed: onDelete,
          icon: const Icon(Icons.delete, size: VideoSizes.icon, color: AppColors.muted),
        ),
      ]),
    );
  }
}

/// `adding`: hình nhỏ phủ `bg` 62 % + vòng xoay 24 `skillVideo`; tên 1 dòng; `videoExtracting` 12 inkDim (§12: chép +
/// tách khung là một bước); thanh 4 bo 2;
/// nút chữ `commonCancel` 13 inkDim.
class VideoAddingRow extends StatelessWidget {
  const VideoAddingRow({super.key, required this.name, required this.percent, required this.onCancel});

  final String name;
  final int percent;
  final VoidCallback onCancel;

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    return Container(
      constraints: const BoxConstraints(minHeight: VideoSizes.rowMinH),
      padding: const EdgeInsets.symmetric(vertical: AppSpace.s),
      decoration: const BoxDecoration(border: Border(top: BorderSide(color: AppColors.line))),
      child: Row(children: [
        SizedBox(
          width: VideoSizes.thumbW,
          height: VideoSizes.thumbH,
          child: ClipRRect(
            borderRadius: BorderRadius.circular(VideoSizes.thumbRadius),
            child: ColoredBox(
              color: AppColors.bg.withValues(alpha: VideoSizes.overlay),
              child: const Center(
                child: SizedBox.square(
                  dimension: VideoSizes.spin,
                  child: CircularProgressIndicator(strokeWidth: 2.5, color: AppColors.skillVideo),
                ),
              ),
            ),
          ),
        ),
        const SizedBox(width: AppSpace.m),
        Expanded(
          child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: [
            Text(name, maxLines: 1, overflow: TextOverflow.ellipsis, style: _mono(VideoSizes.name, weight: FontWeight.w700)),
            const SizedBox(height: AppSpace.xs),
            Text(l.videoExtracting('$percent'), style: _mono(VideoSizes.meta, color: AppColors.inkDim)),
            const SizedBox(height: AppSpace.s),
            ClipRRect(
              borderRadius: BorderRadius.circular(VideoSizes.barRadius),
              child: LinearProgressIndicator(
                value: percent / 100,
                minHeight: VideoSizes.bar,
                backgroundColor: AppColors.panel2,
                color: AppColors.skillVideo,
              ),
            ),
          ]),
        ),
        TextButton(
          onPressed: onCancel,
          child: Text(l.commonCancel, style: _mono(VideoSizes.cancel, color: AppColors.inkDim)),
        ),
      ]),
    );
  }
}

/// `delete`: hộp thoại 312 bo 20 đệm 24 — `videoDeleteTitle` 18/700; hình nhỏ + `videoDeleteBody` 13 inkDim;
/// `commonCancel` inkDim / `videoDeleteConfirm` coral 700. [size] = what it gives back ("48,2 MB"). True = xoá.
Future<bool> showDeleteVideoDialog(BuildContext context, VideoItem v, Uint8List? thumb, String size) async {
  final l = AppLocalizations.of(context);
  const title = 18.0, body = 13.0, width = 312.0, radius = 20.0;
  final r = await showDialog<bool>(
    context: context,
    barrierColor: AppColors.scrim,
    builder: (c) => Dialog(
      backgroundColor: AppColors.panel,
      insetPadding: const EdgeInsets.symmetric(horizontal: AppSpace.xxl),
      shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(radius)),
      child: ConstrainedBox(
        constraints: const BoxConstraints(maxWidth: width),
        child: Padding(
          padding: const EdgeInsets.all(AppSpace.xxl),
          child: Column(mainAxisSize: MainAxisSize.min, crossAxisAlignment: CrossAxisAlignment.start, children: [
            Text(l.videoDeleteTitle, style: _mono(title, weight: FontWeight.w700)),
            const SizedBox(height: AppSpace.l),
            Row(crossAxisAlignment: CrossAxisAlignment.start, children: [
              VideoThumb(thumb: thumb),
              const SizedBox(width: AppSpace.m),
              Expanded(child: Text(l.videoDeleteBody(v.title, size), style: _mono(body, color: AppColors.inkDim))),
            ]),
            const SizedBox(height: AppSpace.l),
            Row(mainAxisAlignment: MainAxisAlignment.end, children: [
              TextButton(
                onPressed: () => Navigator.pop(c, false),
                child: Text(l.commonCancel, style: AppFonts.button.copyWith(color: AppColors.inkDim)),
              ),
              TextButton(
                onPressed: () => Navigator.pop(c, true),
                child: Text(l.videoDeleteConfirm,
                    style: AppFonts.button.copyWith(color: AppColors.coral, fontWeight: FontWeight.w700)),
              ),
            ]),
          ]),
        ),
      ),
    ),
  );
  return r ?? false;
}
