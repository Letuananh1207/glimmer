// Dựng mỗi màn kèm ViewModel — router và test widget gọi cùng các hàm này.
import '../data/repositories/location/location_repository.dart';
import '../ui/weather_location/view_models/weather_location_view_model.dart';
import '../ui/weather_location/widgets/weather_location_screen.dart';
import 'package:flutter/widgets.dart';
import 'package:provider/provider.dart';

import '../data/repositories/backup/backup_repository.dart';
import '../data/repositories/camera/camera_repository.dart';
import '../data/repositories/device/device_repository.dart';
import '../data/repositories/photo/photo_repository.dart';
import '../data/repositories/release/release_repository.dart';
import '../data/repositories/wifi/wifi_password_repository.dart';
import '../domain/use_cases/control_device_use_case.dart';
import '../domain/models/device_photo.dart';
import '../domain/use_cases/send_photo_use_case.dart';
import '../ui/connect/view_models/connect_view_model.dart';
import '../ui/connect/widgets/connect_screen.dart';
import '../ui/control/view_models/control_view_model.dart';
import '../ui/control/widgets/control_screen.dart';
import '../ui/core/widgets/view_model_host.dart';
import '../ui/device/view_models/device_view_model.dart';
import '../ui/device/widgets/device_screen.dart';
import '../data/repositories/prefs/ui_prefs_repository.dart';
import '../domain/use_cases/delete_photo_use_case.dart';
import '../domain/use_cases/load_photos_use_case.dart';
import '../domain/use_cases/photo_library_use_case.dart';
import '../ui/library/view_models/library_tab_view_model.dart';
import '../ui/library/view_models/library_view_model.dart';
import '../ui/library/view_models/photo_tab_view_model.dart';
import '../ui/library/view_models/video_tab_view_model.dart';
import '../ui/library/widgets/library_screen.dart';
import '../ui/library/widgets/now_playing_bar.dart';
import '../domain/use_cases/video_library_use_case.dart';
import '../domain/use_cases/video_playback_use_case.dart';
import '../ui/home/view_models/home_view_model.dart';
import '../ui/photo_crop/view_models/photo_crop_view_model.dart';
import '../ui/photo_crop/widgets/photo_crop_screen.dart';
import '../ui/home/widgets/home_shell.dart';
import '../ui/settings/view_models/settings_view_model.dart';
import '../ui/settings/widgets/settings_screen.dart';
import '../ui/wifi_setup/view_models/wifi_setup_view_model.dart';
import '../ui/wifi_setup/view_models/wifi_scan_view_model.dart';
import '../ui/wifi_setup/widgets/wifi_scan_screen.dart';
import '../ui/wifi_setup/widgets/wifi_setup_screen.dart';
import 'routes.dart';

Widget connectScreen({required VoidCallback onNewDevice}) => ViewModelHost(
      create: (c) => ConnectViewModel(device: c.read<DeviceRepository>()),
      builder: (_, vm) => ConnectScreen(viewModel: vm, onNewDevice: onNewDevice),
    );

/// Cài Wi-Fi (screen_specs §5); [scanned] = the display's code read on Quét mã before it opened, [onScan] opens Quét mã.
Widget wifiSetupScreen({String? scanned, Future<String?> Function()? onScan}) => ViewModelHost(
      create: (c) => WifiSetupViewModel(device: c.read<DeviceRepository>(), passwords: c.read<WifiPasswordRepository>()),
      builder: (_, vm) => WifiSetupScreen(viewModel: vm, scanned: scanned, onScan: onScan),
    );

/// Quét mã (screen_specs §10, 2026-11-28.12).
Widget wifiScanScreen({
  required ValueChanged<String> onFound,
  required VoidCallback onManual,
  required VoidCallback onClose,
}) =>
    ViewModelHost(
      create: (c) => WifiScanViewModel(camera: c.read<CameraRepository>()),
      builder: (_, vm) => WifiScanScreen(viewModel: vm, onFound: onFound, onManual: onManual, onClose: onClose),
    );

/// Điều khiển (tab 1, screen_specs §8).
Widget controlScreen({
  required VoidCallback onUpdateFirmware,
  required VoidCallback onSetupWifi,
  required VoidCallback onOpenSettings,
}) =>
    ViewModelHost(
      create: (c) => ControlViewModel(
        device: c.read<DeviceRepository>(),
        control: c.read<ControlDeviceUseCase>(),
      ),
      builder: (_, vm) => ControlScreen(
        viewModel: vm,
        onUpdateFirmware: onUpdateFirmware,
        onSetupWifi: onSetupWifi,
        onOpenSettings: onOpenSettings,
      ),
    );

/// Cắt ảnh (screen_specs §7); [onClose] = back to tab Kho's Ảnh.
Widget photoCropScreen(PhotoCropArgs args, {required VoidCallback onClose, ValueChanged<PhotoPixels>? onAdd}) =>
    ViewModelHost(
      create: (c) => PhotoCropViewModel(
        image: args.image,
        info: args.info,
        send: c.read<SendPhotoUseCase>(),
        photos: c.read<PhotoRepository>(),
        library: args.library,
      ),
      builder: (_, vm) => PhotoCropScreen(viewModel: vm, onClose: onClose, onAdd: onAdd),
    );

/// Kho (tab 2, screen_specs §12): [onCropPhoto] opens PhotoCrop and completes when it closes.
Widget libraryScreen({
  required Future<PhotoPixels?> Function(PhotoCropArgs args) onCropPhoto,
  required VoidCallback onUpdateFirmware,
}) =>
    ViewModelHost(
      create: (c) => LibraryViewModel(device: c.read<DeviceRepository>(), prefs: c.read<UiPrefsRepository>()),
      builder: (_, vm) => ViewModelHost(
        create: (c) => PhotoTabViewModel(
          loadPhotos: c.read<LoadPhotosUseCase>(),
          deletePhoto: c.read<DeletePhotoUseCase>(),
          photos: c.read<PhotoRepository>(),
        ),
        builder: (_, photos) => ViewModelHost(
          create: (c) => LibraryTabViewModel(
            library: c.read<PhotoLibraryUseCase>(),
            send: c.read<SendPhotoUseCase>(),
            photos: c.read<PhotoRepository>(),
          ),
          builder: (_, library) => ViewModelHost(
            create: (c) => VideoTabViewModel(
              videos: c.read<VideoLibraryUseCase>(),
              playback: c.read<VideoPlaybackUseCase>(),
              device: c.read<DeviceRepository>(),
            ),
            builder: (_, video) => LibraryScreen(
              viewModel: vm,
              photos: photos,
              library: library,
              video: video,
              onCropPhoto: onCropPhoto,
              onUpdateFirmware: onUpdateFirmware,
            ),
          ),
        ),
      ),
    );

Widget settingsScreen({required Future<void> Function() onOpenWeatherLocation}) => ViewModelHost(
      create: (c) => SettingsViewModel(device: c.read<DeviceRepository>()),
      builder: (_, vm) => SettingsScreen(viewModel: vm, onOpenWeatherLocation: onOpenWeatherLocation),
    );

/// Vị trí thời tiết (screen_specs §9).
Widget weatherLocationScreen({required VoidCallback onBack}) => ViewModelHost(
      create: (c) => WeatherLocationViewModel(device: c.read<DeviceRepository>(), location: c.read<LocationRepository>()),
      builder: (_, vm) => WeatherLocationScreen(viewModel: vm, onBack: onBack),
    );

Widget deviceScreen({required VoidCallback onChangeWifi}) => ViewModelHost(
      create: (c) => DeviceViewModel(
        device: c.read<DeviceRepository>(),
        releases: c.read<ReleaseRepository>(),
        backups: c.read<BackupRepository>(),
      ),
      builder: (_, vm) => DeviceScreen(viewModel: vm, onChangeWifi: onChangeWifi),
    );

/// Khung tab (tab 1 = Điều khiển); [onSelect] nhận chỉ số tab.
/// Kho video's NowPlayingBar sits above the bottom bar while the device plays (design 2026-11-29.17).
Widget homeShell({required int index, required ValueChanged<int> onSelect, required Widget child}) => ViewModelHost(
      create: (c) => HomeViewModel(device: c.read<DeviceRepository>()),
      builder: (_, vm) => ViewModelHost(
        create: (c) => VideoTabViewModel(
          videos: c.read<VideoLibraryUseCase>(),
          playback: c.read<VideoPlaybackUseCase>(),
          device: c.read<DeviceRepository>(),
        ),
        builder: (_, video) => ListenableBuilder(
          listenable: vm,
          builder: (_, _) => HomeShell(
            waiting: vm.waiting,
            badge: vm.badge,
            index: index,
            onSelect: onSelect,
            player: _ShellPlayer(video: video),
            child: child,
          ),
        ),
      ),
    );

/// The NowPlayingBar of the shell: its video list loaded once (the bar shows the playing video's title / thumbnail).
class _ShellPlayer extends StatefulWidget {
  const _ShellPlayer({required this.video});

  final VideoTabViewModel video;

  @override
  State<_ShellPlayer> createState() => _ShellPlayerState();
}

class _ShellPlayerState extends State<_ShellPlayer> {
  @override
  void initState() {
    super.initState();
    Future.microtask(widget.video.load);
  }

  @override
  Widget build(BuildContext context) => NowPlayingBar(viewModel: widget.video);
}
