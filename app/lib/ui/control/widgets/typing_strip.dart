import 'package:flutter/material.dart';

import '../../../l10n/app_localizations.dart';
import '../../core/themes/app_colors.dart';
import '../../core/themes/app_text.dart';

/// `TypingStrip` (§8, design 2026-11-29.16, R-DK-34): over the phone's keyboard — background `panel`, a 1-px `line` on
/// top, padding 10 16 12, gap 8. Row: keyboard icon 16 `clawd` + `keyKeyboardHint` 12 muted + `keyKeyboardDone` 14/700
/// `clawd` (44 tall). Box ≥ 44, radius 10, `bg`, padding 0 12: "ĐÃ GỬI" 10 muted + [sent] 16 ink (one line, its end
/// kept) + a 2×20 `clawd` caret. A hidden field holds the keyboard; each change goes to [onChanged] (before, after).
class TypingStrip extends StatefulWidget {
  const TypingStrip({super.key, required this.sent, required this.onChanged, required this.onDone});

  final String sent;
  final void Function(String before, String after) onChanged;
  final VoidCallback onDone;

  @override
  State<TypingStrip> createState() => _TypingStripState();
}

class _TypingStripState extends State<TypingStrip> {
  final _field = TextEditingController();
  final _focus = FocusNode();
  String _last = '';

  static const _padTop = 10.0, _caretW = 2.0, _caretH = 20.0, _hint = 12.0, _done = 14.0, _sentLabel = 10.0;
  static const _sentText = 16.0, _icon = 16.0, _hidden = 1.0, _advance = 0.6;
  static const _keep = 64;

  @override
  void dispose() {
    _field.dispose();
    _focus.dispose();
    super.dispose();
  }

  void _changed(String now) {
    final before = _last;
    _last = now;
    widget.onChanged(before, now);
    // A long field only slows the keyboard: start again after a word ends (the device already has it).
    if (now.length > _keep && (now.endsWith(' ') || now.endsWith('\n'))) {
      _field.clear();
      _last = '';
    }
  }

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    return Container(
      decoration: const BoxDecoration(
        color: AppColors.panel,
        border: Border(top: BorderSide(color: AppColors.line)),
      ),
      padding: const EdgeInsets.fromLTRB(AppSpace.l, _padTop, AppSpace.l, AppSpace.m),
      child: Column(
        mainAxisSize: MainAxisSize.min,
        children: [
          SizedBox(
            height: AppSize.tapMin,
            child: Row(
              children: [
                const Icon(Icons.keyboard_outlined, size: _icon, color: AppColors.clawd),
                const SizedBox(width: AppSpace.s),
                Expanded(
                  child: Text(
                    l.keyKeyboardHint,
                    maxLines: 1,
                    overflow: TextOverflow.ellipsis,
                    style: const TextStyle(fontFamily: AppFonts.family, fontSize: _hint, color: AppColors.muted),
                  ),
                ),
                // The hidden field the phone's keyboard types into.
                SizedBox.square(
                  dimension: _hidden,
                  child: Opacity(
                    opacity: 0,
                    child: TextField(
                      controller: _field,
                      focusNode: _focus,
                      autofocus: true,
                      keyboardType: TextInputType.multiline,
                      maxLines: null,
                      autocorrect: false,
                      enableSuggestions: false,
                      onChanged: _changed,
                    ),
                  ),
                ),
                TextButton(
                  onPressed: widget.onDone,
                  style: TextButton.styleFrom(minimumSize: const Size(AppSize.tapMin, AppSize.tapMin)),
                  child: Text(
                    l.keyKeyboardDone,
                    style: const TextStyle(
                      fontFamily: AppFonts.family,
                      fontSize: _done,
                      fontWeight: FontWeight.w700,
                      color: AppColors.clawd,
                    ),
                  ),
                ),
              ],
            ),
          ),
          const SizedBox(height: AppSpace.s),
          GestureDetector(
            onTap: _focus.requestFocus,
            child: Container(
              constraints: const BoxConstraints(minHeight: AppSize.tapMin),
              padding: const EdgeInsets.symmetric(horizontal: AppSpace.m),
              decoration: BoxDecoration(
                color: AppColors.bg,
                borderRadius: BorderRadius.circular(AppSize.radiusKey),
              ),
              child: Row(
                children: [
                  Text(
                    l.keyKeyboardSent,
                    style: const TextStyle(fontFamily: AppFonts.family, fontSize: _sentLabel, color: AppColors.muted),
                  ),
                  const SizedBox(width: AppSpace.s),
                  // One line; a long one keeps its end (JetBrains Mono: every letter 0.6 em wide).
                  Expanded(
                    child: LayoutBuilder(
                      builder: (context, box) {
                        final fit = ((box.maxWidth - _caretW) / (_sentText * _advance)).floor();
                        final r = widget.sent.runes.toList();
                        final tail = r.length > fit && fit > 0 ? String.fromCharCodes(r.sublist(r.length - fit)) : widget.sent;
                        return Row(
                          children: [
                            Flexible(
                              child: Text(
                                tail,
                                maxLines: 1,
                                softWrap: false,
                                overflow: TextOverflow.clip,
                                style: const TextStyle(
                                  fontFamily: AppFonts.family,
                                  fontSize: _sentText,
                                  color: AppColors.ink,
                                ),
                              ),
                            ),
                            Container(width: _caretW, height: _caretH, color: AppColors.clawd),
                          ],
                        );
                      },
                    ),
                  ),
                ],
              ),
            ),
          ),
        ],
      ),
    );
  }
}
