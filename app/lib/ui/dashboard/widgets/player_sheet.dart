import 'dart:async';
import 'dart:typed_data';

import 'package:flutter/material.dart';

import '../../../domain/models/video_item.dart';
import '../../../l10n/app_localizations.dart';
import '../../core/themes/app_colors.dart';
import '../../core/themes/app_text.dart';
import '../view_models/video_tab_view_model.dart';

/// `player` (screen_specs §11): a bottom sheet over `scrim` — the frame the device shows (240×180), the title, seek,
/// ⟲ 10 s · pause / play 64 · ⟳ 10 s, the app's volume, `videoStop`.
Future<void> showPlayerSheet(BuildContext context, VideoTabViewModel vm) =>
    showModalBottomSheet<void>(
      context: context,
      isScrollControlled: true,
      backgroundColor: AppColors.panel,
      barrierColor: AppColors.scrim,
      shape: const RoundedRectangleBorder(
        borderRadius: BorderRadius.vertical(top: Radius.circular(20)),
      ),
      builder: (_) => PlayerSheet(viewModel: vm),
    );

class PlayerSheet extends StatefulWidget {
  const PlayerSheet({super.key, required this.viewModel});

  final VideoTabViewModel viewModel;

  @override
  State<PlayerSheet> createState() => _PlayerSheetState();
}

class _PlayerSheetState extends State<PlayerSheet> {
  VideoTabViewModel get _vm => widget.viewModel;
  Uint8List? _frame;
  Timer? _t;
  double? _drag;

  static const _frameW = 240.0,
      _frameH = 180.0,
      _title = 16.0,
      _small = 11.0,
      _sub = 12.0;
  static const _side = 48.0,
      _main = 64.0,
      _stopH = 48.0,
      _iconSide = 32.0,
      _iconMain = 36.0,
      _vol = 20.0;

  @override
  void initState() {
    super.initState();
    _grab();
    _t = Timer.periodic(const Duration(milliseconds: 200), (_) => _grab());
  }

  Future<void> _grab() async {
    final f = await _vm.frameNow();
    if (mounted && f != null) setState(() => _frame = f);
  }

  @override
  void dispose() {
    _t?.cancel();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    return ListenableBuilder(
      listenable: _vm,
      builder: (context, _) {
        final p = _vm.playback;
        final v = _vm.playing;
        if (!p.active || v == null) {
          WidgetsBinding.instance.addPostFrameCallback((_) {
            if (mounted && Navigator.canPop(context)) Navigator.pop(context);
          });
          return const SizedBox.shrink();
        }
        final pos = _drag?.round() ?? _vm.positionMs;
        final dur = p.durMs <= 0 ? 1 : p.durMs;
        return SafeArea(
          child: Padding(
            padding: const EdgeInsets.fromLTRB(
              AppSpace.xl,
              AppSpace.s,
              AppSpace.xl,
              AppSpace.xxl,
            ),
            child: Column(
              mainAxisSize: MainAxisSize.min,
              crossAxisAlignment: CrossAxisAlignment.stretch,
              children: [
                Center(
                  child: Container(
                    width: 36,
                    height: 4,
                    decoration: BoxDecoration(
                      color: AppColors.line,
                      borderRadius: BorderRadius.circular(2),
                    ),
                  ),
                ),
                Row(
                  children: [
                    Expanded(
                      child: Text(
                        l.videoNowPlaying.toUpperCase(),
                        style: AppFonts.label,
                      ),
                    ),
                    IconButton(
                      tooltip: l.videoCollapse,
                      onPressed: () => Navigator.pop(context),
                      icon: const Icon(
                        Icons.keyboard_arrow_down,
                        color: AppColors.inkDim,
                      ),
                    ),
                  ],
                ),
                const SizedBox(height: 14),
                Center(
                  child: Container(
                    width: _frameW,
                    height: _frameH,
                    decoration: BoxDecoration(
                      color: AppColors.bg,
                      borderRadius: BorderRadius.circular(10),
                      border: Border.all(color: AppColors.line),
                    ),
                    clipBehavior: Clip.antiAlias,
                    child: _frame == null
                        ? const SizedBox.shrink()
                        : Image.memory(
                            _frame!,
                            fit: BoxFit.cover,
                            gaplessPlayback: true,
                            filterQuality: FilterQuality.none, errorBuilder: (_, _, _) => const SizedBox.shrink(),
                          ),
                  ),
                ),
                const SizedBox(height: AppSpace.xs),
                Text(
                  l.videoDeviceFrame,
                  textAlign: TextAlign.center,
                  style: const TextStyle(
                    fontFamily: AppFonts.family,
                    fontSize: _small,
                    color: AppColors.muted,
                  ),
                ),
                const SizedBox(height: 14),
                Text(
                  v.title,
                  style: const TextStyle(
                    fontFamily: AppFonts.family,
                    fontSize: _title,
                    fontWeight: FontWeight.w700,
                    color: AppColors.ink,
                  ),
                ),
                Text(
                  l.videoPlayerSub(_vm.deviceName),
                  style: const TextStyle(
                    fontFamily: AppFonts.family,
                    fontSize: _sub,
                    color: AppColors.muted,
                  ),
                ),
                Slider(
                  value: pos.clamp(0, dur).toDouble(),
                  max: dur.toDouble(),
                  activeColor: AppColors.skillVideo,
                  inactiveColor: AppColors.panel2,
                  thumbColor: AppColors.ink,
                  onChanged: (x) => setState(() => _drag = x),
                  onChangeEnd: (x) {
                    _drag = null;
                    _vm.seek(x.round());
                  },
                ),
                Row(
                  children: [
                    Text(
                      _vm.clock(pos),
                      style: const TextStyle(
                        fontFamily: AppFonts.family,
                        fontSize: _small,
                        color: AppColors.muted,
                      ),
                    ),
                    const Spacer(),
                    Text(
                      _vm.clock(p.durMs),
                      style: const TextStyle(
                        fontFamily: AppFonts.family,
                        fontSize: _small,
                        color: AppColors.muted,
                      ),
                    ),
                  ],
                ),
                const SizedBox(height: 14),
                Row(
                  mainAxisAlignment: MainAxisAlignment.center,
                  children: [
                    SizedBox.square(
                      dimension: _side,
                      child: IconButton(
                        tooltip: l.videoBack10,
                        onPressed: () => _vm.skip(-_vm.seekStep),
                        icon: const Icon(
                          Icons.fast_rewind,
                          size: _iconSide,
                          color: AppColors.ink,
                        ),
                      ),
                    ),
                    const SizedBox(width: AppSpace.xxl),
                    Semantics(
                      button: true,
                      label: p.state == PlayState.play
                          ? l.videoPause
                          : l.videoPlay,
                      child: InkResponse(
                        onTap: _vm.toggle,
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
                            size: _iconMain,
                            color: AppColors.bg,
                          ),
                        ),
                      ),
                    ),
                    const SizedBox(width: AppSpace.xxl),
                    SizedBox.square(
                      dimension: _side,
                      child: IconButton(
                        tooltip: l.videoForward10,
                        onPressed: () => _vm.skip(_vm.seekStep),
                        icon: const Icon(
                          Icons.fast_forward,
                          size: _iconSide,
                          color: AppColors.ink,
                        ),
                      ),
                    ),
                  ],
                ),
                const SizedBox(height: 14),
                Row(
                  children: [
                    const Icon(
                      Icons.volume_mute,
                      size: _vol,
                      color: AppColors.inkDim,
                    ),
                    Expanded(
                      child: Semantics(
                        label: l.videoVolume,
                        child: Slider(
                          value: p.volume.toDouble(),
                          max: 100,
                          activeColor: AppColors.skillVideo,
                          inactiveColor: AppColors.panel2,
                          thumbColor: AppColors.ink,
                          onChanged: (x) => _vm.setVolume(x.round()),
                        ),
                      ),
                    ),
                    const Icon(
                      Icons.volume_up,
                      size: _vol,
                      color: AppColors.inkDim,
                    ),
                    const SizedBox(width: AppSpace.m),
                    Text(
                      '${p.volume}%',
                      style: const TextStyle(
                        fontFamily: AppFonts.family,
                        fontSize: _sub,
                        color: AppColors.inkDim,
                      ),
                    ),
                  ],
                ),
                const SizedBox(height: 14),
                OutlinedButton.icon(
                  onPressed: _vm.stop,
                  style: OutlinedButton.styleFrom(
                    minimumSize: const Size.fromHeight(_stopH),
                    foregroundColor: AppColors.ink,
                    side: const BorderSide(color: AppColors.line),
                    shape: RoundedRectangleBorder(
                      borderRadius: BorderRadius.circular(24),
                    ),
                  ),
                  icon: const Icon(Icons.stop, size: 18),
                  label: Text(l.videoStop, style: AppFonts.button),
                ),
              ],
            ),
          ),
        );
      },
    );
  }
}
