#pragma once

#include <algorithm>
#include <cstddef>
#include <utility>

namespace desknx::jobs {

// Keep maintenance work bounded without allowing it to occupy every slot in
// the queue needed by interactive requests. At most one queued maintenance
// request is retained; interactive work may evict maintenance when necessary.
template <typename Queue, typename Job, typename IsMaintenance>
bool enqueueWithMaintenancePriority(Queue& queue, Job&& job,
                                    std::size_t maximum,
                                    IsMaintenance isMaintenance) {
    if (maximum == 0)
        return false;

    if (isMaintenance(job)) {
        queue.erase(std::remove_if(queue.begin(), queue.end(), isMaintenance),
                    queue.end());
        if (queue.size() >= maximum)
            return false;
    } else {
        while (queue.size() >= maximum) {
            const auto maintenance =
                std::find_if(queue.begin(), queue.end(), isMaintenance);
            if (maintenance == queue.end())
                return false;
            queue.erase(maintenance);
        }
    }

    queue.push_back(std::forward<Job>(job));
    return true;
}

} // namespace desknx::jobs
