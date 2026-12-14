#pragma once

#include <cstdint>
#include <limits>

namespace desknx::font_raster {

enum class FailureKind : std::uint8_t { Raster, TextureUpload, TextureCopy };

struct RetryPlan {
    std::uint32_t delayFrames{0};
    bool terminal{false};
};

// A third consecutive failure is terminal for this renderer/font generation.
// Device recreation clears this ledger so a new renderer gets a clean attempt.
constexpr RetryPlan planNextRetry(FailureKind kind,
                                  std::uint8_t failureCount) noexcept {
    if (failureCount >= 3) return {0, true};
    switch (kind) {
        case FailureKind::Raster:
            return {failureCount == 1 ? 6u : 24u, false};
        case FailureKind::TextureUpload:
            return {failureCount == 1 ? 2u : 8u, false};
        case FailureKind::TextureCopy:
            return {failureCount == 1 ? 1u : 4u, false};
    }
    return {0, true};
}

constexpr std::uint64_t retryFrame(std::uint64_t currentFrame,
                                   std::uint32_t delayFrames) noexcept {
    const auto maximum = std::numeric_limits<std::uint64_t>::max();
    return maximum - currentFrame < delayFrames
        ? maximum : currentFrame + delayFrames;
}

constexpr bool shouldAttempt(std::uint64_t currentFrame,
                             std::uint64_t retryAtFrame,
                             bool terminal) noexcept {
    return !terminal && currentFrame >= retryAtFrame;
}

constexpr bool isCurrentRendererGeneration(std::uint64_t jobGeneration,
                                           std::uint64_t currentGeneration) noexcept {
    return jobGeneration == currentGeneration;
}

} // namespace desknx::font_raster
