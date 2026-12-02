#pragma once

#include <cstdint>

namespace desknx::ui {

enum class ButtonVariant : std::uint8_t {
    Glass,
    Rail,
    Minimal,
    Chip,
    Solid
};

struct ButtonState {
    bool active{false};
    bool focused{false};
    bool disabled{false};
    bool hovered{false};
    bool pressed{false};
};

struct ButtonPaintRules {
    bool drawFill{true};
    bool drawEdge{false};
    bool drawAccentRail{false};
    bool drawFocusRing{false};
    std::uint8_t alphaScale{255};
};

// Pure presentation rules: the same state always resolves to the same paint.
// Disabled controls cannot appear active, hovered, pressed or focused. Hit
// rectangles, input ownership and key mappings remain outside this layer.
constexpr ButtonPaintRules resolveButtonPaint(
    ButtonVariant variant, ButtonState state) {
    const bool active = state.active && !state.disabled;
    const bool focused = state.focused && !state.disabled;
    const bool hovered = state.hovered && !state.disabled;
    const bool pressed = state.pressed && !state.disabled;

    ButtonPaintRules result{};
    switch (variant) {
        case ButtonVariant::Glass:
            result.drawFill = true;
            result.drawEdge = active || focused || hovered;
            result.drawFocusRing = focused;
            break;
        case ButtonVariant::Rail:
            result.drawFill = active || hovered;
            result.drawAccentRail = active;
            result.drawFocusRing = focused;
            break;
        case ButtonVariant::Minimal:
            result.drawFill = active || hovered;
            result.drawAccentRail = active;
            result.drawFocusRing = focused;
            break;
        case ButtonVariant::Chip:
            result.drawFill = true;
            result.drawEdge = true;
            result.drawFocusRing = focused;
            break;
        case ButtonVariant::Solid:
            result.drawFill = true;
            result.drawEdge = active || focused;
            result.drawFocusRing = focused;
            break;
    }
    if (state.disabled) result.alphaScale = 112;
    else if (pressed) result.alphaScale = 224;
    return result;
}

} // namespace desknx::ui
