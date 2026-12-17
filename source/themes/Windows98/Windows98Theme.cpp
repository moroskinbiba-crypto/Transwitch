#include <desknx/ThemeModule.hpp>

#include <algorithm>
#include <cstdint>

namespace desknx::ui {
namespace {

constexpr ColorToken Silver{192, 192, 192, 255};
constexpr ColorToken LightSilver{223, 223, 223, 255};
constexpr ColorToken White{255, 255, 255, 255};
constexpr ColorToken MidGrey{128, 128, 128, 255};
constexpr ColorToken DarkGrey{64, 64, 64, 255};
constexpr ColorToken Navy{0, 0, 128, 255};
constexpr ColorToken Teal{0, 104, 112, 255};

DesignSystem makeDesign(ColorToken accent) noexcept {
    DesignSystem system{};
    auto& c = system.colors;

    c.accent = accent.a == 0 ? Navy : accent;
    c.focus = White;
    c.edge = MidGrey;
    c.cornerRadius = 0;
    c.canvas = Teal;
    c.canvasGradientStart = {0, 128, 128, 255};
    c.canvasGradientEnd = {0, 72, 88, 255};

    c.surface = Silver;
    c.surfaceElevated = LightSilver;
    c.surfaceInset = White;
    c.divider = MidGrey;
    c.textPrimary = {0, 0, 0, 255};
    c.textSecondary = DarkGrey;
    c.textTertiary = {96, 96, 96, 255};
    c.success = {0, 128, 0, 255};
    c.warning = {128, 80, 0, 255};
    c.danger = {160, 0, 0, 255};
    c.shadow = {0, 0, 0, 76};
    c.scrim = {0, 0, 0, 144};

    c.radiusXs = c.radiusSm = c.radiusLg = c.radiusXl = 0;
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
    c.surfaceHighlightStart = {255, 255, 255, 0};
    c.surfaceHighlightEnd = {255, 255, 255, 0};
    c.surfaceInnerEdge = {255, 255, 255, 0};
    c.glassMaterials = false;

    system.glassSurfaces = false;
    system.classicChrome = true;
    system.layout.cardRadius = 0;
    system.layout.panelRadius = 0;
    system.layout.modalRadius = 0;
    system.layout.buttonRadius = 0;
    return normalizeDesignSystem(system);
}

ThemeVisualPolicy policy() noexcept {
    return {true, false, true, false, false, true, true, 0, 0};
}

ThemeComponentStyle component(ThemeComponentRole role,
                              bool active, bool focused) noexcept {
    ThemeComponentStyle style{};
    style.material = SurfaceMaterial::Solid;
    style.radius = 0;
    style.bevel = true;

    switch (role) {
        case ThemeComponentRole::Panel:
            style.shadow = false;
            break;
        case ThemeComponentRole::Modal:
        case ThemeComponentRole::SidePanel:
            style.sunken = false;
            break;
        case ThemeComponentRole::Button:
        case ThemeComponentRole::Chip:
            style.sunken = active;
            style.idleEdge = MidGrey;
            break;
        case ThemeComponentRole::Widget:
            style.sunken = focused;
            break;
        case ThemeComponentRole::Tile:
            style.sunken = false;
            break;
        case ThemeComponentRole::Dock:
            style.sunken = active;
            break;
    }
    return style;
}

ColorToken colorTreatment(ThemeColorRole, ColorToken source) noexcept {
    // The classic palette is intentionally literal. A theme never recolours
    // status values, artwork or user-selected accent colours.
    return source;
}

bool shouldUseBeveledSurface(ColorToken fill, int width, int height) noexcept {
    if (width < 24 || height < 16 || fill.a < 160) return false;

    const int maximum = std::max({static_cast<int>(fill.r),
                                  static_cast<int>(fill.g),
                                  static_cast<int>(fill.b)});
    const int minimum = std::min({static_cast<int>(fill.r),
                                  static_cast<int>(fill.g),
                                  static_cast<int>(fill.b)});
    const int luminance = (static_cast<int>(fill.r) * 3 +
                           static_cast<int>(fill.g) * 6 +
                           static_cast<int>(fill.b)) / 10;
    const bool saturatedAccent = maximum - minimum >= 42 &&
        ((fill.r > fill.g + 24 && fill.r > fill.b + 24) ||
         (fill.g > fill.r + 24 && fill.g > fill.b + 24) ||
         (fill.b > fill.r + 24 && fill.b > fill.g + 24));
    return luminance < 112 && !saturatedAccent;
}

ThemeChromeStyle chrome(ThemeChromeRole role, int, bool active,
                        ColorToken accent) noexcept {
    ThemeChromeStyle style{};
    style.fill = Silver;
    style.edge = MidGrey;
    style.primaryText = {0, 0, 0, 255};
    style.secondaryText = DarkGrey;
    style.icon = {64, 64, 64, 255};
    style.accent = accent;
    style.material = SurfaceMaterial::Solid;
    style.radius = 0;

    switch (role) {
        case ThemeChromeRole::HeaderBand:
            style.drawSurface = true;
            style.bevel = true;
            break;
        case ThemeChromeRole::HeaderBrand:
            style.drawSurface = true;
            style.bevel = true;
            style.icon = Navy;
            break;
        case ThemeChromeRole::HeaderTool:
            style.drawSurface = true;
            style.bevel = true;
            style.sunken = active;
            style.fill = active ? Navy : Silver;
            style.edge = active ? White : MidGrey;
            style.primaryText = active ? White : ColorToken{0, 0, 0, 255};
            style.secondaryText = active ? LightSilver : DarkGrey;
            style.icon = active ? White : Navy;
            break;
        case ThemeChromeRole::HeaderProfile:
            style.drawSurface = true;
            style.bevel = true;
            style.icon = Navy;
            break;
        case ThemeChromeRole::WorkspaceFrame:
            style.drawSurface = true;
            style.bevel = true;
            break;
        case ThemeChromeRole::WorkspaceTitlebar:
            style.drawSurface = true;
            style.fill = Navy;
            style.edge = Navy;
            style.primaryText = White;
            style.secondaryText = LightSilver;
            style.icon = White;
            break;
        case ThemeChromeRole::WorkspaceGrid:
            style.drawSurface = true;
            style.fill = {96, 96, 96, 120};
            style.edge = MidGrey;
            break;
        case ThemeChromeRole::EmptyCell:
            style.drawSurface = true;
            style.bevel = true;
            style.fill = LightSilver;
            style.edge = MidGrey;
            break;
        case ThemeChromeRole::WidgetSurface:
            style.drawSurface = true;
            style.bevel = true;
            style.fill = Silver;
            style.edge = MidGrey;
            break;
        case ThemeChromeRole::WidgetMetricSurface:
            style.drawSurface = true;
            style.bevel = true;
            style.sunken = true;
            style.fill = White;
            style.edge = MidGrey;
            style.primaryText = {0,0,0,255};
            style.secondaryText = DarkGrey;
            style.icon = Navy;
            break;
        case ThemeChromeRole::LibrarySurface:
            style.drawSurface = true;
            style.bevel = true;
            break;
        case ThemeChromeRole::LibraryHeader:
            style.drawSurface = true;
            style.fill = Navy;
            style.edge = Navy;
            style.primaryText = White;
            style.secondaryText = LightSilver;
            style.icon = White;
            break;
        case ThemeChromeRole::LibraryToolbarChip:
            style.drawSurface = true;
            style.bevel = true;
            style.sunken = active;
            break;
        case ThemeChromeRole::LibraryListSurface:
            style.drawSurface = true;
            style.bevel = true;
            style.sunken = true;
            style.fill = White;
            style.edge = MidGrey;
            break;
        case ThemeChromeRole::LibraryDetailSurface:
            style.drawSurface = true;
            style.bevel = true;
            style.fill = LightSilver;
            break;
        case ThemeChromeRole::SettingsCategory:
        case ThemeChromeRole::SettingsRow:
            style.drawSurface = true;
            style.bevel = true;
            style.sunken = active;
            style.fill = active ? Navy : Silver;
            style.edge = active ? White : MidGrey;
            style.primaryText = active ? White : ColorToken{0, 0, 0, 255};
            style.secondaryText = active ? LightSilver : DarkGrey;
            style.icon = active ? White : Navy;
            style.accent = active ? accent : Navy;
            break;
        case ThemeChromeRole::SettingsBackButton:
            style.drawSurface = true;
            style.bevel = true;
            style.icon = Navy;
            break;
        case ThemeChromeRole::DialogDestructiveAction:
            style.drawSurface = true;
            style.bevel = true;
            style.sunken = active;
            style.fill = active ? ColorToken{128, 0, 0, 255}
                                : ColorToken{255, 224, 224, 255};
            style.edge = active ? White : ColorToken{128, 0, 0, 255};
            style.primaryText = active ? White : ColorToken{128, 0, 0, 255};
            style.secondaryText = active ? LightSilver : ColorToken{96, 0, 0, 255};
            style.icon = style.primaryText;
            break;
        case ThemeChromeRole::ToolsMenuCard:
            style.drawSurface = true;
            style.bevel = true;
            style.sunken = active;
            style.fill = active ? Navy : Silver;
            style.edge = active ? White : MidGrey;
            style.primaryText = active ? White : ColorToken{0, 0, 0, 255};
            style.secondaryText = active ? LightSilver : DarkGrey;
            style.icon = active ? White : Navy;
            break;
        case ThemeChromeRole::ToolsMenuIconBadge:
            style.drawSurface = true;
            style.bevel = true;
            style.icon = Navy;
            break;
        case ThemeChromeRole::ToolsMenuBackButton:
            style.drawSurface = true;
            style.bevel = true;
            style.icon = Navy;
            break;
        case ThemeChromeRole::LauncherBackdrop:
            style.fullBleed = true;
            break;
        case ThemeChromeRole::WorkspaceFooter:
            style.drawSurface = true;
            style.bevel = true;
            style.primaryText = {0, 0, 0, 255};
            style.secondaryText = DarkGrey;
            style.icon = Navy;
            break;
        case ThemeChromeRole::DockBackdrop:
            style.fullBleed = true;
            style.drawSurface = true;
            style.fill = Silver;
            style.edge = MidGrey;
            break;
        case ThemeChromeRole::DockSurface:
            style.drawSurface = true;
            style.bevel = true;
            break;
        case ThemeChromeRole::DockTab:
            style.drawSurface = true;
            style.bevel = true;
            style.sunken = active;
            style.fill = active ? Navy : Silver;
            style.edge = active ? White : MidGrey;
            style.primaryText = active ? White : ColorToken{0, 0, 0, 255};
            style.secondaryText = active ? LightSilver : DarkGrey;
            style.icon = active ? White : Navy;
            break;
    }
    return style;
}

TypographyStyle typography(TextRole role) noexcept {
    return TypographyFor(role);
}

const ThemeModule module{
    ThemeId::Windows98,
    "windows98",
    "Windows 98",
    &makeDesign,
    &policy,
    &component,
    &colorTreatment,
    &shouldUseBeveledSurface,
    &chrome,
    &typography
};

} // namespace

const ThemeModule& Windows98ThemeModule() noexcept {
    return module;
}

} // namespace desknx::ui
