#include <desknx/FontLoadPolicy.hpp>

#include <cassert>
#include <cstdint>
#include <limits>

using namespace desknx::font_load;

int main() {
    assert(NextRevision(0u) == 1u);
    assert(NextRevision(1u) == 2u);
    assert(NextRevision(0x7FFFFFFEu) == 0x7FFFFFFFu);
    assert(NextRevision(0x7FFFFFFFu) == 1u);

    assert(IsCurrent(1u, 1u, false, true));
    assert(!IsCurrent(0u, 0u, false, true));
    assert(!IsCurrent(1u, 2u, false, true));
    assert(!IsCurrent(1u, 1u, true, true));
    assert(!IsCurrent(1u, 1u, false, false));

    assert(ReadChunkBytes == 64u * 1024u);
    assert(MaxCustomFontBytes == 16u * 1024u * 1024u);
    assert(NextReadChunk(1u) == 1u);
    assert(NextReadChunk(ReadChunkBytes) == ReadChunkBytes);
    assert(NextReadChunk(ReadChunkBytes + 1u) == ReadChunkBytes);

    return 0;
}
