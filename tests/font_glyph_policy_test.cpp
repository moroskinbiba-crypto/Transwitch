#include <desknx/FontGlyphPolicy.hpp>

#include <cassert>
#include <cstdint>
#include <string>

int main() {
    const auto allGlyphs = [](std::uint32_t) { return true; };
    assert(desknx::font_glyph::AllGlyphsProvided("DeskNX 123", allGlyphs));
    assert(desknx::font_glyph::AllGlyphsProvided("Привет Ёж", allGlyphs));
    assert(desknx::font_glyph::AllGlyphsProvided("line\nnext\tvalue", allGlyphs));

    const auto noYo = [](std::uint32_t codepoint) { return codepoint != 0x0401u; };
    assert(!desknx::font_glyph::AllGlyphsProvided("Ёж", noYo));
    assert(!desknx::font_glyph::AllGlyphsProvided("A\xF0\x9F\x8E\xAE", allGlyphs));
    assert(!desknx::font_glyph::AllGlyphsProvided("broken\xC3", allGlyphs));

    const auto latinAndCyrillic = [](std::uint32_t codepoint) {
        return codepoint != 0x0401u;
    };
    assert(!desknx::font_glyph::HasRequiredInterfaceGlyphs(latinAndCyrillic));
    assert(desknx::font_glyph::HasRequiredInterfaceGlyphs(allGlyphs));
    const auto noCyrillic = [](std::uint32_t codepoint) {
        return codepoint < 0x0400u;
    };
    assert(!desknx::font_glyph::HasRequiredInterfaceGlyphs(noCyrillic));
    return 0;
}
