import '../../../domain/models/library_photo.dart';
import '../../../domain/models/video_item.dart';

/// R-AK-4: the photo library served on the home network (plain HTTP) so the device can point at it.
abstract class PhotoServerRepository {
  bool get running;

  /// The port served on (0 = not running).
  int get port;

  /// Serve on [port] (another free one when it is taken); [next] answers "the photo after id", [prev] "the photo
  /// before id" (Picture Viewer's Ảnh trước). Returns the port.
  Future<int> start({
    required int port,
    required String key,
    required Future<ServedPhoto?> Function(int after) next,
    Future<ServedPhoto?> Function(int before)? prev,
  });

  Future<void> stop();

  /// Kho video (R-VD-4 / R-VD-5): the device's Windows Media Player asks the same server under `/v/<key>/`.
  set video(Future<ServedVideo> Function(String what, Map<String, String> query)? route);
}
