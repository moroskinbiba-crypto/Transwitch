#include <desknx/WidgetSnapshot.hpp>
#include <cassert>
#include <cstdio>

int main() {
    using namespace desknx::widgets;

    ValueSnapshot<int> loading{};
    assert(!loading.usable());
    assert(!loading.fresh());

    ValueSnapshot<int> ready{};
    ready.meta.availability = Availability::Ready;
    ready.meta.source = Source::PowerService;
    ready.meta.hasValue = true;
    ready.value = 42;
    assert(ready.usable() && ready.fresh() && ready.value == 42);

    ready.meta.availability = Availability::Stale;
    assert(ready.usable() && !ready.fresh());

    ready.meta.availability = Availability::Error;
    ready.meta.hasValue = false;
    assert(!ready.usable());
    assert(isTerminal(Availability::Empty));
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
