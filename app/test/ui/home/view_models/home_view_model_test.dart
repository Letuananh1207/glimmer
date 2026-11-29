import 'package:flutter_test/flutter_test.dart';
import 'package:glimmer_app/ui/home/view_models/home_view_model.dart';

import '../../../../testing/fakes/fake_repositories.dart';

const _url = 'http://192.168.1.50';

void main() {
  test('badge = agents waiting; notifies only when the count changes', () async {
    final rig = await DeviceRig.create();
    await rig.connect(_url);
    final vm = HomeViewModel(device: rig.repo);
    var notified = 0;
    vm.addListener(() => notified++);
    expect(vm.waiting, 0);
    rig.api.on(_url, 'GET', '/push', {
      'cards': [
        {'id': 'a', 'kind': 'approval'},
        {'id': 'b', 'kind': 'input'},
      ],
    });
    await rig.repo.refresh();
    expect((vm.waiting, notified), (2, 1));
    await rig.repo.refresh();
    expect(notified, 1);
    vm.dispose();
    rig.repo.dispose();
  });
}
