#pragma once

#include <algorithm>
#include <cstdint>
#include <limits>

namespace desknx::widgets::storage {

struct CapacitySnapshot {
    std::uint64_t totalBytes{0};
    std::uint64_t freeBytes{0};
    bool available{false};
};

// Pure conversion of statvfs counts. A corrupt/unsupported count or a
// multiplication overflow is reported as unavailable rather than wrapped.
inline CapacitySnapshot calculateCapacity(std::uint64_t blocks,
                                          std::uint64_t availableBlocks,
                                          std::uint64_t fragmentSize) noexcept {
    if (blocks == 0 || fragmentSize == 0 ||
        blocks > std::numeric_limits<std::uint64_t>::max() / fragmentSize)
        return {};

    const std::uint64_t total = blocks * fragmentSize;
    const std::uint64_t boundedFreeBlocks = std::min(availableBlocks, blocks);
    // This multiplication cannot overflow because boundedFreeBlocks <= blocks
    // and the total multiplication above was proven safe.
    const std::uint64_t free = boundedFreeBlocks * fragmentSize;
    return CapacitySnapshot{total, free, total > 0};
}

// Monotonic time only. Zero/future timestamps are invalid; equality at the
// age boundary is still fresh.
inline bool freshAt(std::uint64_t updatedAtMs, std::uint64_t nowMs,
                    std::uint64_t maxAgeMs) noexcept {
    return updatedAtMs != 0 && nowMs >= updatedAtMs &&
           nowMs - updatedAtMs <= maxAgeMs;
}

inline int percentUsed(std::uint64_t totalBytes,
                       std::uint64_t freeBytes) noexcept {
    if (totalBytes == 0 || freeBytes > totalBytes) return -1;
    const long double used =
        static_cast<long double>(totalBytes - freeBytes);
    const long double total = static_cast<long double>(totalBytes);
    const int value = static_cast<int>((used * 100.0L) / total);
    return std::max(0, std::min(100, value));
}

} // namespace desknx::widgets::storage
