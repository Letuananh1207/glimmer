/// What the screens remember between launches (on the phone only).
abstract class UiPrefsRepository {
  /// R-KHO-1: tab Kho's section ('photo' / 'video'); '' = never chosen.
  String get librarySegment;
  set librarySegment(String v);
}
