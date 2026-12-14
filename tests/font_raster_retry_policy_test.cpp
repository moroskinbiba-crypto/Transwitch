#include <desknx/FontRasterRetryPolicy.hpp>

#include <cassert>
#include <cstdint>
#include <limits>

int main() {
    using namespace desknx::font_raster;

    const auto raster1 = planNextRetry(FailureKind::Raster, 1);
    const auto raster2 = planNextRetry(FailureKind::Raster, 2);
    const auto raster3 = planNextRetry(FailureKind::Raster, 3);
    assert(raster1.delayFrames == 6 && !raster1.terminal);
    assert(raster2.delayFrames == 24 && !raster2.terminal);
    assert(raster3.terminal);

    const auto upload1 = planNextRetry(FailureKind::TextureUpload, 1);
    const auto upload2 = planNextRetry(FailureKind::TextureUpload, 2);
    assert(upload1.delayFrames == 2 && !upload1.terminal);
    assert(upload2.delayFrames == 8 && !upload2.terminal);

    const auto copy1 = planNextRetry(FailureKind::TextureCopy, 1);
    const auto copy2 = planNextRetry(FailureKind::TextureCopy, 2);
    assert(copy1.delayFrames == 1 && !copy1.terminal);
    assert(copy2.delayFrames == 4 && !copy2.terminal);

    const auto retryAt = retryFrame(100, upload1.delayFrames);
    assert(retryAt == 102);
    assert(!shouldAttempt(101, retryAt, false));
    assert(shouldAttempt(102, retryAt, false));
    assert(!shouldAttempt(500, retryAt, true));

    assert(retryFrame(std::numeric_limits<std::uint64_t>::max() - 1, 8) ==
           std::numeric_limits<std::uint64_t>::max());
    assert(isCurrentRendererGeneration(9, 9));
    assert(!isCurrentRendererGeneration(8, 9));
    return 0;
}
