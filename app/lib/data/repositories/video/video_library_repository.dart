import 'dart:typed_data';

import '../../../domain/models/video_folder.dart';
import '../../../domain/models/video_item.dart';
import '../../../utils/result.dart';

/// Kho video on the phone (R-VD-2, R-VD-3): the videos the user added, their device frames cut once when added.
abstract class VideoLibraryRepository {
  /// Android's video picker: the picked file's path and name (no extension); null = backed out.
  Future<({String path, String name})?> pick();

  /// Thêm cả thư mục (R-VD-8): Android's folder picker — the folder's name and files; null = backed out.
  Future<VideoFolder?> pickFolder();

  /// All videos, newest first.
  Future<List<VideoItem>> list();

  /// Copy the video at [path] (a file, or a folder's `content://` document) into the store and cut its frames;
  /// [onProgress] 0–100. Errors: `videoFormat`, `videoFull`, `videoBroken`, `cancelled` (nothing left behind).
  Future<Result<VideoItem>> add({required String path, required String title, void Function(int pct)? onProgress});

  /// Stop the add in progress (it ends with `cancelled`).
  Future<void> cancelAdd();

  /// Remove video [id] (its copy, thumbnail and frames).
  Future<void> remove(int id);

  Future<Uint8List?> thumb(int id);

  /// Bytes free on the phone (null = unknown), the size of a picked file.
  Future<int?> freeSpace();
  Future<int> fileSize(String path);

  /// The thumbnail's file (the player notification's art), null when gone.
  Future<String?> thumbPath(int id);

  /// The copy of the video (for the sound), null when gone.
  Future<String?> source(int id);

  /// Frame [index] of video [id] (JPEG 160×120), null when there is none.
  Future<Uint8List?> frame(int id, int index);
}
