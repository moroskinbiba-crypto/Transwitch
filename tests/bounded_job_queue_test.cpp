#include <desknx/BoundedJobQueue.hpp>

#include <cassert>
#include <deque>

int main() {
    using desknx::jobs::enqueueWithMaintenancePriority;
    const auto maintenance = [](int job) { return job == 0; };

    // Repeated cache maintenance requests collapse into one queued job.
    std::deque<int> queue{1, 0, 2};
    assert(enqueueWithMaintenancePriority(queue, 0, 4, maintenance));
    assert((queue == std::deque<int>{1, 2, 0}));

    // Interactive requests can reclaim a slot occupied by maintenance.
    queue = {1, 0, 2, 3};
    assert(enqueueWithMaintenancePriority(queue, 4, 4, maintenance));
    assert((queue == std::deque<int>{1, 2, 3, 4}));

    // A queue full of interactive work is never silently reordered/dropped.
    queue = {1, 2, 3, 4};
    assert(!enqueueWithMaintenancePriority(queue, 5, 4, maintenance));
    assert((queue == std::deque<int>{1, 2, 3, 4}));

    // Maintenance cannot displace interactive work when no slot is free.
    assert(!enqueueWithMaintenancePriority(queue, 0, 4, maintenance));
    assert((queue == std::deque<int>{1, 2, 3, 4}));

    // A zero-capacity queue rejects all work.
    queue.clear();
    assert(!enqueueWithMaintenancePriority(queue, 1, 0, maintenance));
    assert(queue.empty());
    return 0;
}
