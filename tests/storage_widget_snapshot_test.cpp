#include <desknx/StorageStats.hpp>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <limits>

int main() {
    using namespace desknx::widgets::storage;

    const auto sample = calculateCapacity(1000, 250, 4096);
    assert(sample.available);
    assert(sample.totalBytes == 4096000);
    assert(sample.freeBytes == 1024000);

    const auto clamped = calculateCapacity(10, 20, 512);
    assert(clamped.available);
    assert(clamped.totalBytes == 5120);
    assert(clamped.freeBytes == clamped.totalBytes);

    assert(!calculateCapacity(0, 0, 512).available);
    assert(!calculateCapacity(10, 5, 0).available);
    assert(!calculateCapacity(std::numeric_limits<std::uint64_t>::max(),
                              1, 2).available);

    assert(freshAt(1000, 4000, 3000));
    assert(!freshAt(999, 4000, 3000));
    assert(!freshAt(0, 4000, 3000));
    assert(!freshAt(4001, 4000, 3000));

    assert(percentUsed(1000, 250) == 75);
    assert(percentUsed(1000, 1000) == 0);
    assert(percentUsed(1000, 0) == 100);
    assert(percentUsed(0, 0) == -1);
    assert(percentUsed(100, 101) == -1);
    assert(percentUsed(std::numeric_limits<std::uint64_t>::max(),
                       std::numeric_limits<std::uint64_t>::max() / 2) >= 49);
    assert(percentUsed(std::numeric_limits<std::uint64_t>::max(),
                       std::numeric_limits<std::uint64_t>::max() / 2) <= 50);

    std::puts("storage_widget_snapshot_test: ok");
    return 0;
}
