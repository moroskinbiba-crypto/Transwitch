#pragma once

#include <desknx/BitmapFont.hpp>

#include <cstdint>
#include <string>

namespace desknx::font_glyph {

// SDL_ttf may successfully rasterize a string while substituting .notdef for
// missing codepoints. Treat that as a font miss so the caller can use the
// deterministic bitmap fallback instead of displaying tofu boxes.
template <typename HasGlyph>
bool AllGlyphsProvided(const std::string& text, HasGlyph hasGlyph) noexcept {
    for (std::size_t offset = 0; offset < text.size();) {
        const auto decoded = desknx::ui::DecodeUtf8Codepoint(text, offset);
        if (decoded.length == 0 || !decoded.valid) return false;
        offset += decoded.length;
        const std::uint32_t codepoint = decoded.codepoint;
        if (codepoint == '\r' || codepoint == '\n' || codepoint == '\t')
            continue;
        // SDL2_ttf's portable SDL 2 API checks BMP codepoints. Non-BMP glyphs
        // use the bitmap fallback until a versioned 32-bit glyph path exists.
        if (codepoint > 0xFFFFu || !hasGlyph(codepoint)) return false;
    }
    return true;
}

// A selectable UI font must cover both launcher languages before promotion.
// Per-string checks still handle extra symbols and user-provided artwork text.
template <typename HasGlyph>
bool HasRequiredInterfaceGlyphs(HasGlyph hasGlyph) noexcept {
    return AllGlyphsProvided("DeskNX 0123456789 ABC xyz Привет Ёж",
                             hasGlyph);
}

} // namespace desknx::font_glyph
