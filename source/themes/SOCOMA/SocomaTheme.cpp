#include <desknx/ThemeModule.hpp>

#include <algorithm>
#include <cstdint>

namespace desknx::ui {
namespace {

constexpr ColorToken Ink{8, 14, 25, 255};
constexpr ColorToken Panel{18, 30, 47, 236};
constexpr ColorToken Elevated{25, 42, 63, 246};
constexpr ColorToken MutedEdge{118, 157, 189, 78};
constexpr ColorToken PrimaryText{245, 249, 255, 255};
constexpr ColorToken SecondaryText{184, 201, 220, 255};

std::uint8_t mixChannel(std::uint8_t from, std::uint8_t to,
                        unsigned amount) noexcept {
    return static_cast<std::uint8_t>(
        (static_cast<unsigned>(from) * (255u - amount) +
         static_cast<unsigned>(to) * amount + 127u) / 255u);
}

DesignSystem makeDesign(ColorToken accent) noexcept {
    DesignSystem system{};
    auto& c = system.colors;

    c.accent = accent.a == 0 ? ColorToken{111, 190, 225, 255} : accent;
    c.focus = {240, 249, 255, 255};
    c.edge = {137, 178, 207, 72};
    c.cornerRadius = 16;
    c.canvas = Ink;
    c.canvasGradientStart = {18, 31, 51, 255};
    c.canvasGradientEnd = {7, 12, 22, 255};

    c.surface = Panel;
    c.surfaceElevated = Elevated;
    c.surfaceInset = {9, 18, 31, 224};
    c.divider = {145, 177, 204, 40};
    c.textPrimary = PrimaryText;
    c.textSecondary = SecondaryText;
    c.textTertiary = {127, 149, 173, 255};
    c.success = {95, 211, 159, 255};
    c.warning = {246, 190, 104, 255};
    c.danger = {245, 112, 126, 255};
    c.shadow = {0, 0, 0, 104};
    c.scrim = {2, 7, 16, 192};

    c.radiusXs = 6;
    c.radiusSm = 10;
    c.radiusLg = 16;
    c.radiusXl = 22;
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
    c.glowOpacity = 34;
    c.surfaceHighlightStart = {255, 255, 255, 30};
    c.surfaceHighlightEnd = {255, 255, 255, 0};
    c.surfaceInnerEdge = {224, 242, 255, 22};
    c.glassMaterials = true;

    system.glassSurfaces = true;
    system.classicChrome = false;
    system.layout.cardRadius = 16;
    system.layout.panelRadius = 18;
    system.layout.modalRadius = 20;
    system.layout.buttonRadius = 10;
    return normalizeDesignSystem(system);
}

ThemeVisualPolicy policy() noexcept {
    return {false, true, false, true, true, false, false, 10, 22};
}

ThemeComponentStyle component(ThemeComponentRole role,
                              bool active, bool focused) noexcept {
    ThemeComponentStyle style{};
    style.material = SurfaceMaterial::Glass;
    style.radius = 16;

    switch (role) {
        case ThemeComponentRole::Panel:
            style.material = SurfaceMaterial::Glass;
            style.radius = 18;
            style.shadow = true;
            break;
        case ThemeComponentRole::Modal:
            style.material = SurfaceMaterial::ElevatedGlass;
            style.radius = 20;
            style.shadow = true;
            break;
        case ThemeComponentRole::SidePanel:
            style.material = SurfaceMaterial::ElevatedGlass;
            style.radius = 18;
            style.shadow = true;
            break;
        case ThemeComponentRole::Button:
        case ThemeComponentRole::Chip:
            style.material = SurfaceMaterial::Glass;
            style.radius = 10;
            style.sunken = active;
            style.idleEdge = {137, 178, 207, 78};
            break;
        case ThemeComponentRole::Widget:
            style.material = SurfaceMaterial::Glass;
            style.radius = 16;
            style.accentRail = true;
            style.focusGlow = focused;
            break;
        case ThemeComponentRole::Tile:
            style.material = SurfaceMaterial::Glass;
            style.radius = 12;
            style.focusGlow = focused;
            break;
        case ThemeComponentRole::Dock:
            style.material = SurfaceMaterial::ElevatedGlass;
            style.radius = 14;
            style.shadow = true;
            break;
    }
    return style;
}

ColorToken colorTreatment(ThemeColorRole role, ColorToken source) noexcept {
    ColorToken target{};
    unsigned amount = 0;
    switch (role) {
        case ThemeColorRole::SurfaceFill:
            target = {34, 55, 79, 255};
            amount = 18;
            break;
        case ThemeColorRole::SurfaceEdge:
            target = {139, 184, 215, 255};
            amount = 28;
            break;
    }
    source.r = mixChannel(source.r, target.r, amount);
    source.g = mixChannel(source.g, target.g, amount);
    source.b = mixChannel(source.b, target.b, amount);
    return source;
}

bool shouldUseBeveledSurface(ColorToken, int, int) noexcept {
    return false;
}

ThemeChromeStyle chrome(ThemeChromeRole role, int variant, bool active,
                        ColorToken accent) noexcept {
    ThemeChromeStyle style{};
    style.fill = Panel;
    style.edge = MutedEdge;
    style.primaryText = PrimaryText;
    style.secondaryText = SecondaryText;
    style.icon = {212, 229, 244, 255};
    style.accent = accent;
    style.material = SurfaceMaterial::Glass;
    style.radius = 14;

    switch (role) {
        case ThemeChromeRole::HeaderBand:
            style.fill = {10, 19, 33, 224};
            style.edge = {133, 173, 201, 86};
            style.radius = 18;
            style.drawSurface = true;
            style.accentLine = true;
            style.accentLineInset = 28;
            style.accentLineHeight = 2;
            style.accentLinePlacement = ThemeAccentLinePlacement::Bottom;
            style.accent.a = 210;
            break;
        case ThemeChromeRole::HeaderBrand:
            style.fill = {18, 34, 53, 242};
            style.edge = {135, 178, 207, 100};
            style.radius = 14;
            style.drawSurface = true;
            style.icon = {231, 244, 255, 255};
            break;
        case ThemeChromeRole::HeaderTool:
            style.fill = active ? ColorToken{37, 69, 104, 242}
                                : ColorToken{18, 32, 49, 194};
            style.edge = active ? ColorToken{121, 190, 231, 174}
                                : ColorToken{132, 169, 194, 58};
            style.radius = variant == 2 ? 14 : 10;
            style.drawSurface = true;
            style.primaryText = active ? PrimaryText
                                       : ColorToken{185, 204, 222, 255};
            style.icon = active ? ColorToken{245, 251, 255, 255}
                                : ColorToken{181, 207, 226, 255};
            if (active) {
                style.accentLine = true;
                style.accentLineInset = variant == 1 ? 0 : 12;
                style.accentLineHeight = 2;
                style.accentLinePlacement = ThemeAccentLinePlacement::Bottom;
                style.accent.a = 255;
            }
            break;
        case ThemeChromeRole::HeaderProfile:
            style.fill = {20, 38, 58, 240};
            style.edge = {128, 170, 198, 78};
            style.radius = 14;
            style.drawSurface = true;
            style.icon = {221, 238, 251, 255};
            break;
        case ThemeChromeRole::WorkspaceFrame:
            style.fill = {9, 19, 33, 176};
            style.edge = {101, 153, 190, 104};
            style.radius = 18;
            style.material = SurfaceMaterial::ElevatedGlass;
            style.drawSurface = true;
            style.accentLine = true;
            style.accentLineInset = 18;
            style.accentLineHeight = 2;
            style.accentLinePlacement = ThemeAccentLinePlacement::Top;
            style.accent.a = 154;
            break;
        case ThemeChromeRole::WorkspaceTitlebar:
            // A distinct title strip keeps the workspace hierarchy readable in
            // the glass grammar without reverting to the classic navy bar.
            style.fill = {15, 29, 46, 232};
            style.edge = {118, 160, 196, 70};
            style.radius = 12;
            style.drawSurface = true;
            style.primaryText = PrimaryText;
            style.secondaryText = {168, 192, 214, 255};
            style.icon = {212, 229, 244, 255};
            break;
        case ThemeChromeRole::WorkspaceGrid:
            // Keep the 6x3 grid as a quiet alignment guide; artwork remains
            // the strongest visual element on the desktop.
            style.fill = {46, 68, 92, 64};
            style.edge = {126, 169, 201, 72};
            style.primaryText = {232, 240, 247, 255};
            style.secondaryText = {168, 192, 214, 255};
            style.icon = {200, 216, 230, 255};
            style.drawSurface = true;
            style.radius = 0;
            break;
        case ThemeChromeRole::EmptyCell:
            style.fill = {30, 54, 80, 118};
            style.edge = {138, 179, 207, 74};
            style.radius = 14;
            style.drawSurface = true;
            break;
        case ThemeChromeRole::WidgetSurface:
            style.fill = {15, 29, 46, 238};
            style.edge = {117, 164, 196, 74};
            style.radius = 16;
            style.drawSurface = true;
            break;
        case ThemeChromeRole::WidgetMetricSurface:
            style.fill = active ? ColorToken{14, 33, 52, 244}
                                : ColorToken{10, 21, 34, 224};
            style.edge = active ? ColorToken{112, 174, 211, 132}
                                : ColorToken{104, 154, 187, 68};
            style.radius = 10;
            style.material = SurfaceMaterial::Inset;
            style.drawSurface = true;
            style.sunken = active;
            style.primaryText = {235, 242, 250, 255};
            style.secondaryText = {171, 195, 216, 255};
            style.icon = {202, 224, 242, 255};
            if(active) {
                style.accentLine = true;
                style.accentLineInset = 10;
                style.accentLineHeight = 1;
                style.accentLinePlacement = ThemeAccentLinePlacement::Bottom;
            }
            break;
        case ThemeChromeRole::LibrarySurface:
            style.fill = {9, 19, 33, 248};
            style.edge = {111, 160, 196, 110};
            style.radius = 20;
            style.material = SurfaceMaterial::ElevatedGlass;
            style.drawSurface = true;
            break;
        case ThemeChromeRole::LibraryHeader:
            style.fill = {18, 34, 53, 246};
            style.edge = {125, 172, 202, 76};
            style.radius = 14;
            style.drawSurface = true;
            style.accentLine = true;
            style.accentLineInset = 14;
            style.accentLineHeight = 1;
            style.accentLinePlacement = ThemeAccentLinePlacement::Bottom;
            style.accent.a = 184;
            break;
        case ThemeChromeRole::LibraryToolbarChip:
            style.fill = {29, 50, 72, 236};
            style.edge = {135, 179, 207, 96};
            style.radius = 10;
            style.drawSurface = true;
            style.sunken = active;
            break;
        case ThemeChromeRole::LibraryListSurface:
            style.fill = {10, 19, 32, 236};
            style.edge = {132, 169, 194, 44};
            style.radius = 16;
            style.material = SurfaceMaterial::Inset;
            style.drawSurface = true;
            break;
        case ThemeChromeRole::LibraryDetailSurface:
            style.fill = {24, 42, 62, 244};
            style.edge = {137, 181, 210, 82};
            style.radius = 18;
            style.material = SurfaceMaterial::ElevatedGlass;
            style.drawSurface = true;
            break;
        case ThemeChromeRole::SettingsCategory:
            style.fill = active ? ColorToken{38, 72, 109, 246}
                                : ColorToken{18, 32, 49, 224};
            style.edge = active ? ColorToken{124, 191, 232, 180}
                                : ColorToken{131, 167, 193, 46};
            style.radius = 13;
            style.drawSurface = true;
            style.sunken = active;
            style.primaryText = active ? PrimaryText
                                       : ColorToken{190, 207, 224, 255};
            style.secondaryText = {178, 200, 222, 255};
            style.icon = active ? PrimaryText
                                : ColorToken{151, 185, 211, 255};
            break;
        case ThemeChromeRole::SettingsRow:
            style.fill = active ? ColorToken{33, 62, 94, 242}
                                : ColorToken{17, 30, 46, 214};
            style.edge = active ? ColorToken{116, 179, 219, 148}
                                : ColorToken{128, 164, 190, 38};
            style.radius = 11;
            style.drawSurface = true;
            style.sunken = active;
            style.primaryText = active ? PrimaryText
                                       : ColorToken{190, 207, 224, 255};
            style.secondaryText = {145, 168, 190, 255};
            break;
        case ThemeChromeRole::SettingsBackButton:
            style.fill = {31, 51, 73, 240};
            style.edge = {137, 177, 205, 72};
            style.radius = 12;
            style.drawSurface = true;
            break;
        case ThemeChromeRole::DialogDestructiveAction:
            style.fill = active ? ColorToken{91, 39, 50, 246}
                                : ColorToken{39, 28, 39, 226};
            style.edge = active ? ColorToken{245, 112, 126, 188}
                                : ColorToken{178, 103, 120, 78};
            style.radius = 10;
            style.drawSurface = true;
            style.sunken = active;
            style.primaryText = PrimaryText;
            style.secondaryText = {226, 190, 197, 255};
            style.icon = PrimaryText;
            style.accent = {245, 112, 126, 255};
            break;
        case ThemeChromeRole::ToolsMenuCard:
            style.fill = active ? ColorToken{38, 72, 109, 246}
                                : ColorToken{18, 32, 49, 236};
            style.edge = active ? ColorToken{126, 191, 232, 176}
                                : ColorToken{132, 171, 199, 48};
            style.radius = 16;
            style.drawSurface = true;
            style.sunken = active;
            style.primaryText = PrimaryText;
            style.secondaryText = {186, 208, 230, 255};
            break;
        case ThemeChromeRole::ToolsMenuIconBadge:
            style.fill = active ? ColorToken{47, 88, 130, 248}
                                : ColorToken{30, 49, 71, 246};
            style.edge = {134, 180, 211, 88};
            style.radius = 14;
            style.drawSurface = true;
            style.icon = PrimaryText;
            break;
        case ThemeChromeRole::ToolsMenuBackButton:
            style.fill = {28, 45, 65, 244};
            style.edge = {128, 167, 195, 64};
            style.radius = 12;
            style.drawSurface = true;
            break;
        case ThemeChromeRole::LauncherBackdrop:
            style.fullBleed = true;
            break;
        case ThemeChromeRole::WorkspaceFooter:
            style.fill = {11, 22, 38, 224};
            style.edge = {117, 164, 194, 92};
            style.radius = 16;
            style.material = SurfaceMaterial::ElevatedGlass;
            style.drawSurface = true;
            style.accentLine = true;
            style.accentLineInset = 16;
            style.accentLineHeight = 2;
            style.accentLinePlacement = ThemeAccentLinePlacement::Top;
            style.accent.a = 174;
            style.primaryText = PrimaryText;
            style.secondaryText = {176, 196, 215, 255};
            break;
        case ThemeChromeRole::DockBackdrop:
            break;
        case ThemeChromeRole::DockSurface:
            style.fill = {11, 23, 39, 226};
            style.edge = {118, 163, 194, 105};
            style.radius = 18;
            style.material = SurfaceMaterial::ElevatedGlass;
            style.drawSurface = true;
            style.accentLine = true;
            style.accentLineInset = 24;
            style.accentLineHeight = 1;
            style.accentLinePlacement = ThemeAccentLinePlacement::Top;
            style.accent.a = 160;
            break;
        case ThemeChromeRole::DockTab:
            style.fill = active ? ColorToken{41, 75, 111, 244}
                                : ColorToken{17, 31, 48, 204};
            style.edge = active ? ColorToken{132, 194, 232, 168}
                                : ColorToken{128, 165, 190, 46};
            style.radius = 10;
            style.drawSurface = true;
            style.sunken = active;
            style.accentLine = active;
            style.accentLineInset = 12;
            style.accentLineHeight = 2;
            style.accentLinePlacement = ThemeAccentLinePlacement::OutsideBottom;
            style.accent.a = 230;
            style.primaryText = active ? PrimaryText
                                       : ColorToken{158, 180, 202, 255};
            break;
    }
    return style;
}

TypographyStyle typography(TextRole role) noexcept {
    return TypographyFor(role);
}

const ThemeModule module{
    ThemeId::SOCOMA,
    "socoma",
    "SOCOMA",
    &makeDesign,
    &policy,
    &component,
    &colorTreatment,
    &shouldUseBeveledSurface,
    &chrome,
    &typography
};

} // namespace

const ThemeModule& SocomaThemeModule() noexcept {
    return module;
}

} // namespace desknx::ui
