import 'package:file_picker/file_picker.dart';

/// Android's file picker for videos only (design 2026-11-29.17 "+ Thêm video"); no extra permission. It keeps the
/// video's own name (the photo picker hands back a numbered copy: "1000033324").
class VideoPickerService {
  /// The picked video's path and name (no extension); null when the user backed out.
  Future<({String path, String name})?> pick() async {
    final picked = await FilePicker.pickFiles(type: FileType.video);
    if (picked.isEmpty) return null;
    final f = picked.first;
    final path = f.path;
    if (path == null) return null;
    var name = f.name;
    final dot = name.lastIndexOf('.');
    if (dot > 0) name = name.substring(0, dot);
    return (path: path, name: name);
  }
}
