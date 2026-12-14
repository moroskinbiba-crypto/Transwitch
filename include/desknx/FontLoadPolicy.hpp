#pragma once

#include <cstddef>
#include <cstdint>

namespace desknx::font_load {

// A custom-font request is tied to both its own revision and the SD mount
// generation from which its bytes were read. The renderer must discard the
// result if either changes or shutdown requests cancellation.
constexpr std::uint32_t NextRevision(std::uint32_t current) noexcept {
    return current == 0x7FFFFFFFu || current == 0u ? 1u : current + 1u;
}

constexpr bool IsCurrent(std::uint32_t expectedRevision,
                         std::uint32_t activeRevision,
                         bool cancellationRequested,
                         bool storageGenerationCurrent) noexcept {
    return expectedRevision != 0u &&
           expectedRevision == activeRevision &&
           !cancellationRequested &&
           storageGenerationCurrent;
}

constexpr std::size_t ReadChunkBytes = 64u * 1024u;
constexpr std::size_t MaxCustomFontBytes = 16u * 1024u * 1024u;

constexpr std::size_t NextReadChunk(std::size_t remaining) noexcept {
    return remaining < ReadChunkBytes ? remaining : ReadChunkBytes;
}

} // namespace desknx::font_load
