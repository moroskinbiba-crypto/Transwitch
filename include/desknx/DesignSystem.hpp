#pragma once

#include <desknx/VisualTokens.hpp>

#include <algorithm>
#include <cstdint>

namespace desknx::ui {

enum class SurfaceMaterial : std::uint8_t {
    Glass,
    ElevatedGlass,
    Inset,
    Solid
};

// Geometry tokens are logical 1280x720 pixels. They describe visual bounds;
// input hit targets continue to come from the existing layout contracts.
struct DesignLayoutTokens {
    int unit{4};
    int pageInset{56};
    int headerHeight{76};
    int workspaceTop{96};
    int workspaceHeight{454};
    int cardGap{14};
    int panelPadding{20};
    int rowHeight{48};
    int controlHeight{44};
    int cardRadius{14};
    int panelRadius{16};
    int modalRadius{18};
    int buttonRadius{8};
};

struct DesignSystem {
    ThemeTokens colors{};
    DesignLayoutTokens layout{};
    bool glassSurfaces{true};
    bool classicChrome{false};
};

inline DesignSystem normalizeDesignSystem(DesignSystem system) noexcept {
    system.colors = normalizeThemeTokens(system.colors);
    system.layout.unit = clampToken(system.layout.unit, 2, 8);
    system.layout.pageInset = clampToken(system.layout.pageInset, 16, 96);
    system.layout.headerHeight = clampToken(system.layout.headerHeight, 56, 112);
    system.layout.workspaceTop = clampToken(system.layout.workspaceTop, 72, 160);
    system.layout.workspaceHeight = clampToken(system.layout.workspaceHeight, 320, 560);
    system.layout.cardGap = clampToken(system.layout.cardGap, 4, 32);
    system.layout.panelPadding = clampToken(system.layout.panelPadding, 8, 40);
    system.layout.rowHeight = clampToken(system.layout.rowHeight, 36, 72);
    system.layout.controlHeight = clampToken(system.layout.controlHeight, 44, 64);
    system.layout.cardRadius = clampToken(system.layout.cardRadius, 0, 20);
    system.layout.panelRadius = clampToken(
        system.layout.panelRadius, system.layout.cardRadius, 22);
    system.layout.modalRadius = clampToken(
        system.layout.modalRadius, system.layout.panelRadius, 24);
    system.layout.buttonRadius = clampToken(system.layout.buttonRadius, 0, 12);
    if (system.classicChrome) {
        system.glassSurfaces = false;
        system.colors.glassMaterials = false;
    }
    return system;
}

// Compatibility factory implemented by the static ThemeRegistry.
DesignSystem CreateDesignSystem(
    int themeIndex,
    ColorToken accent = ColorToken{91,177,210,255}) noexcept;

} // namespace desknx::ui
