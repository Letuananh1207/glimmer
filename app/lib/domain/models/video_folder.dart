// Kho video › Thêm cả thư mục (design 2026-11-29.19, R-VD-8): a folder picked on the phone, its files, and how the
// import goes.

/// Why a file of the folder was not added (R-VD-8): `videoSkipFormat` / `videoSkipBroken` / `videoSkipNotVideo` /
/// `videoSkipNoSpace`.
enum SkipReason { format, broken, notVideo, noSpace }

/// One file of the picked folder: its document uri (Android's folder picker), name with extension, MIME type.
class FolderFile {
  const FolderFile({required this.uri, required this.name, this.mime});

  final String uri;
  final String name;
  final String? mime;
}

/// The folder the user picked: its name ("Mèo Mun") and the files right in it (no sub-folders).
class VideoFolder {
  const VideoFolder({required this.name, required this.files});

  final String name;
  final List<FolderFile> files;
}

/// A file left out, with why.
typedef SkippedFile = ({String name, SkipReason reason});

/// The import in progress (`folderAdding`): episode [index] of [total] (from 1), [filePct] of its frames, [done]
/// episodes already in the store.
class FolderProgress {
  const FolderProgress({
    required this.folder,
    required this.index,
    required this.total,
    required this.file,
    required this.filePct,
    required this.done,
  });

  final String folder;
  final int index, total;
  final String file;
  final int filePct;
  final int done;

  /// The whole folder, 0–100 ("18% cả thư mục").
  int get percent => total <= 0 ? 0 : (((index - 1) * 100 + filePct) / total).floor().clamp(0, 100);
}

/// How an import ended: [added] episodes kept, [skipped] files with why, [cancelled] = Huỷ.
class FolderImportResult {
  const FolderImportResult({required this.added, required this.skipped, required this.cancelled});

  final int added;
  final List<SkippedFile> skipped;
  final bool cancelled;
}
