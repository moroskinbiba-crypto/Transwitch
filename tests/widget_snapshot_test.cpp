#include <desknx/WidgetSnapshot.hpp>
#include <cassert>
#include <cstdio>

int main() {
    using namespace desknx::widgets;

    ValueSnapshot<int> loading{};
    assert(!loading.usable());
    assert(!loading.fresh());
    assert(!loading.freshAt(1000, 1000));
    assert(!loading.staleAt(1000, 1000));

    ValueSnapshot<int> ready{};
    ready.meta.availability = Availability::Ready;
    ready.meta.source = Source::PowerService;
    ready.meta.hasValue = true;
    ready.value = 42;
    assert(ready.usable() && ready.fresh() && ready.value == 42);
    assert(!ready.freshAt(1000, 1000)); // no timestamp is never fresh
    ready.meta.updatedAtMs = 900;
    assert(ready.freshAt(1000, 100));
    assert(!ready.freshAt(1000, 99));
    assert(!ready.freshAt(899, 100)); // monotonic clock cannot go backwards
    assert(ready.staleAt(1000, 99));

    ready.meta.availability = Availability::Partial;
    assert(ready.usable() && ready.freshAt(1000, 100));
    ready.meta.availability = Availability::Empty;
    assert(ready.usable() && ready.freshAt(1000, 100));
    assert(isTerminal(Availability::Empty));

    ready.meta.availability = Availability::Offline;
    assert(ready.usable() && ready.freshAt(1000, 100));
    ready.meta.availability = Availability::Stale;
    assert(ready.usable() && !ready.fresh());
    assert(ready.staleAt(1000, 1000));

    ready.meta.availability = Availability::Error;
    ready.meta.hasValue = false;
    assert(!ready.usable());

    ValueSnapshot<int> inconsistent{};
    inconsistent.meta.availability = Availability::Ready;
    inconsistent.meta.hasValue = false;
    assert(!inconsistent.fresh());
    assert(isTerminal(Availability::Unavailable));
    assert(!isTerminal(Availability::Refreshing));

    CommandSnapshot command{};
    assert(command.state == CommandState::Idle);
    command.commandId = 7;
    command.state = CommandState::Pending;
    assert(command.commandId == 7 && command.state == CommandState::Pending);

    std::puts("widget_snapshot_test: ok");
    return 0;
}
