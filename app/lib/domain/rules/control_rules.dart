// Pure rules of the app remote (tab Điều khiển, design 2026-11-26.5; R-DK-*). Channel names and order follow the
// firmware's `kChannels[]` (src/main.cpp).
import '../models/attention_card.dart';
import '../models/control.dart';
import '../models/device_state.dart';

/// Every channel of the firmware, in its rotation order (`kChannels[]`).
const deviceChannels = [
  'Attention',
  'Night',
  'Setup',
  'Home',
  'Agents',
  'Claude',
  'AI',
  'Trend', //
  'Photo', 'Weather', 'Forecast', 'Clock', 'Info', 'Mines',
];

/// Channels that are not programs (never counted as open on the device).
const systemChannels = {'Attention', 'Night', 'Info'};

/// `/api/settings` flag that turns an agent channel on (`show*`).
const _agentFlag = {
  'Home': 'showHome',
  'Agents': 'showAgents',
  'Claude': 'showClaude',
  'AI': 'showAiDash',
  'Trend': 'showTrend',
};

/// Channels the device can show (the Info window's channel count): every program channel — all features are always
/// on (2026-11-29, no skills) — agent ones by their `show*` flag when [settings] are known, plus Info when on.
List<String> rotationGuess(DeviceState s, Map<String, dynamic>? settings) {
  bool rotates(String c) {
    if (c == 'Info') return settings?['showInfo'] == true;
    if (systemChannels.contains(c) || c == 'Setup') return false;
    final flag = _agentFlag[c];
    return flag == null || settings == null || settings[flag] == true;
  }

  return [
    for (final c in deviceChannels)
      if (rotates(c)) c,
  ];
}

/// R-DK-3: commands this firmware has, from the fields `/api/state` reports.
/// Touches (R-DK-10) come with the firmware of the app remote, which reports `paused`.
ControlCaps controlCaps(DeviceState? s) => s == null
    ? ControlCaps.all
    : ControlCaps(
        touch: s.paused != null,
        dismissCard: s.paused != null,
        screen: s.screenOn != null,
        windows: s.windowsApi,
        clock: s.clockApi,
        balloon: s.balloon != null,
        mouse: s.cursorPort != null,
        mines: s.minesApi,
      );

/// The agent card holding the device screen (approval / input on the Attention channel), or null.
AttentionCard? holdingCard(DeviceState? s, List<AttentionCard> cards) {
  if (s == null || s.activeChannel != 'Attention') return null;
  for (final c in cards) {
    if (c.showsInS <= 0 && (c.kind == 'approval' || c.kind == 'input')) return c;
  }
  return null;
}

/// R-DK-7: the device's `autoRotate` must be off (the device shows what the user opened, never rotates).
bool rotationOn(Map<String, dynamic>? settings) => settings?['autoRotate'] == true;
