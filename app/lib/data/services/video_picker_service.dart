import 'package:image_picker/image_picker.dart';

/// Android's video picker (videos only, design 2026-11-29.17 "+ Thêm video"); no extra permission.
class VideoPickerService {
  VideoPickerService() : _picker = ImagePicker();

  final ImagePicker _picker;

  /// The picked video's path and name; null when the user backed out.
  Future<({String path, String name})?> pick() async {
    final f = await _picker.pickVideo(source: ImageSource.gallery);
    if (f == null) return null;
    var name = f.name;
    final dot = name.lastIndexOf('.');
    if (dot > 0) name = name.substring(0, dot);
    return (path: f.path, name: name);
  }
}
