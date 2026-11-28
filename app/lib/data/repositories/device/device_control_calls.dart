part of 'device_repository_local.dart';

/// The remote's calls (tab Điều khiển, design 2026-11-26.5): one try each, no automatic retry (R-DK-1); a good
/// answer patches [DeviceRepository.state] at once so the screen mirror follows the device before the next poll.
mixin _ControlCalls on DeviceRepository {
  abstract DeviceState? _state;

  Future<Result<T>> _call<T>(Future<T> Function() f);

  Future<Map<String, dynamic>> _json(String method, String path, {Object? body, int tries});

  CursorService get _cursor;

  @override
  Future<Result<ChannelAnswer>> channel({String? name, String? action, bool zoomMin = false}) => _call(() async {
    final a = ChannelAnswer.fromJson(
      await _json(
        'POST',
        '/api/channel',
        body: {if (action != null) 'action': action else 'name': name ?? '', if (zoomMin) 'zoom': 'min'},
        tries: 1,
      ),
    );
    final s = _state;
    if (s != null && a.active.isNotEmpty) {
      _state = s.withControl(activeChannel: a.active, paused: a.paused);
      notifyListeners();
    }
    return a;
  });

  @override
  Future<bool> sendCursor(Uint8List datagram) async {
    final port = _state?.cursorPort;
    final host = Uri.tryParse(url)?.host ?? '';
    if (port == null || host.isEmpty) return false;
    return _cursor.send(host, port, datagram);
  }

  @override
  Future<Result<PowerState>> setPower(bool on) => _call(() async {
    final j = await _json('POST', '/api/power', body: {'on': on}, tries: 1);
    final p = PowerState.fromName(j['power']) ?? (on ? PowerState.booting : PowerState.shutting);
    final s = _state;
    if (s != null) {
      _state = s.withControl(power: p);
      notifyListeners();
    }
    return p;
  });
}
