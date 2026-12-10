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

// The two themes intentionally have separate surface grammars. SOCOMA uses
// translucent layered materials; Windows 98 keeps its opaque bevelled chrome.
inline DesignSystem CreateDesignSystem(
    int themeIndex, ColorToken accent = ColorToken{91,177,210,255}) noexcept {
    DesignSystem system{};
    ThemeTokens& c = system.colors;
    c.accent = accent;

    if (themeIndex == 1) {
        system.glassSurfaces = true;
        system.classicChrome = false;
        c.focus = {236,248,255,236};
        c.edge = {157,207,228,82};
        c.cornerRadius = 14;
        c.surface = {12,27,40,164};
        c.surfaceElevated = {16,36,52,198};
        c.surfaceInset = {5,17,27,126};
        c.divider = {176,216,232,48};
        c.textPrimary = {244,249,252,255};
        c.textSecondary = {185,204,216,255};
        c.textTertiary = {132,157,174,255};
        c.success = {108,214,169,255};
        c.warning = {245,190,108,255};
        c.danger = {242,116,124,255};
        c.shadow = {0,0,0,92};
        c.scrim = {2,8,14,176};
        c.surfaceHighlightStart = {255,255,255,38};
        c.surfaceHighlightEnd = {255,255,255,0};
        c.surfaceInnerEdge = {225,245,255,24};
        c.glassMaterials = true;
        c.radiusXs = 4;
        c.radiusSm = 8;
        c.radiusLg = 14;
        c.radiusXl = 20;
        c.spaceXs = 4;
        c.spaceSm = 8;
        c.spaceMd = 12;
        c.spaceLg = 20;
        c.spaceXl = 28;
        c.minimumTouchTarget = 44;
        c.iconSm = 16;
        c.iconMd = 24;
        c.iconLg = 32;
        c.focusRingWidth = 2;
        c.glowOpacity = 38;
        system.layout.cardRadius = 14;
        system.layout.panelRadius = 16;
        system.layout.modalRadius = 18;
        system.layout.buttonRadius = 8;
    } else {
        system.glassSurfaces = false;
        system.classicChrome = true;
        c.focus = {0,0,0,255};
        c.edge = {255,255,255,255};
        c.cornerRadius = 0;
        c.surface = {192,192,192,255};
        c.surfaceElevated = {223,223,223,255};
        c.surfaceInset = {128,128,128,255};
        c.divider = {128,128,128,255};
        c.textPrimary = {0,0,0,255};
        c.textSecondary = {64,64,64,255};
        c.textTertiary = {96,96,96,255};
        c.success = {0,128,0,255};
        c.warning = {128,96,0,255};
        c.danger = {128,0,0,255};
        c.shadow = {0,0,0,0};
        c.scrim = {0,0,0,128};
        c.surfaceHighlightStart = {255,255,255,0};
        c.surfaceHighlightEnd = {255,255,255,0};
        c.surfaceInnerEdge = {255,255,255,0};
        c.glassMaterials = false;
        c.radiusXs = 0;
        c.radiusSm = 0;
        c.radiusLg = 0;
        c.radiusXl = 0;
        c.spaceXs = 4;
        c.spaceSm = 8;
        c.spaceMd = 12;
        c.spaceLg = 16;
        c.spaceXl = 24;
        c.minimumTouchTarget = 44;
        c.iconSm = 16;
        c.iconMd = 24;
        c.iconLg = 32;
        c.focusRingWidth = 2;
        c.glowOpacity = 0;
        system.layout.cardRadius = 0;
        system.layout.panelRadius = 0;
        system.layout.modalRadius = 0;
        system.layout.buttonRadius = 0;
    }

    return normalizeDesignSystem(system);
}

} // namespace desknx::ui
