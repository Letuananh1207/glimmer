import '../../services/local_store_service.dart';
import 'ui_prefs_repository.dart';

class UiPrefsRepositoryLocal implements UiPrefsRepository {
  UiPrefsRepositoryLocal({required LocalStoreService store}) : _store = store;

  final LocalStoreService _store;

  @override
  String get librarySegment => _store.librarySegment;

  @override
  set librarySegment(String v) => _store.librarySegment = v;
}
