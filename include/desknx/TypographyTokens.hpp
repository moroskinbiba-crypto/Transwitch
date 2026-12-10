#pragma once
#include <cstdint>

namespace desknx::ui {

enum class TextRole : std::uint8_t {
    Display, Heading, Subheading, Body, Caption, Metadata
};

struct TypographyStyle {
    int fontScale;
    int lineHeight;
    int maxLines;
};

constexpr TypographyStyle TypographyFor(TextRole role) noexcept {
    switch(role) {
        case TextRole::Display: return {5,52,2};
        case TextRole::Heading: return {4,42,1};
        case TextRole::Subheading: return {3,34,2};
        case TextRole::Body: return {2,26,3};
        case TextRole::Caption: return {1,18,2};
        case TextRole::Metadata: return {1,16,1};
    }
    return {2,26,4};
}

constexpr int TypographyFontPixelSize(TextRole role) noexcept {
    return 10+(TypographyFor(role).fontScale-1)*8;
}

} // namespace desknx::ui
