#include <desknx/ThemeModule.hpp>

#include <cassert>
#include <cstring>
#include <cstdio>
#include <cmath>


namespace {

using desknx::ui::ColorToken;

double linearChannel(std::uint8_t channel) {
    const double value = static_cast<double>(channel) / 255.0;
    return value <= 0.04045 ? value / 12.92
                           : std::pow((value + 0.055) / 1.055, 2.4);
}

double luminance(ColorToken color) {
    return 0.2126 * linearChannel(color.r) +
           0.7152 * linearChannel(color.g) +
           0.0722 * linearChannel(color.b);
}

ColorToken composite(ColorToken foreground, ColorToken background) {
    const double alpha = static_cast<double>(foreground.a) / 255.0;
    auto channel = [alpha](std::uint8_t front, std::uint8_t back) {
        return static_cast<std::uint8_t>(std::lround(
            static_cast<double>(front) * alpha +
            static_cast<double>(back) * (1.0 - alpha)));
    };
    return {channel(foreground.r, background.r),
            channel(foreground.g, background.g),
            channel(foreground.b, background.b), 255};
}

double contrastRatio(ColorToken first, ColorToken second) {
    const double a = luminance(first);
    const double b = luminance(second);
    const double lighter = a > b ? a : b;
    const double darker = a > b ? b : a;
    return (lighter + 0.05) / (darker + 0.05);
}

void assertRoleContrast(const desknx::ui::ThemeModule& theme,
                        const desknx::ui::DesignSystem& design,
                        desknx::ui::ThemeChromeRole role,
                        bool active) {
    using namespace desknx::ui;
    const auto style = theme.chromeStyle(
        role, 0, active, design.colors.accent);
    if (!style.drawSurface) return;

    const ColorToken effectiveSurface = composite(
        style.fill, design.colors.canvas);
    assert(contrastRatio(style.primaryText, effectiveSurface) >= 4.5);
    assert(contrastRatio(style.secondaryText, effectiveSurface) >= 4.5);
}

} // namespace

int main() {
    using namespace desknx::ui;

    // Persisted theme IDs/keys are stable: existing user settings must survive
    // this visual replacement without a migration or a theme-index swap.
    assert(ThemeRegistry::count() == 2);
    const auto& windows = ThemeRegistry::at(0);
    const auto& socoma = ThemeRegistry::at(1);
    assert(windows.id == ThemeId::Windows98);
    assert(std::strcmp(windows.key, "windows98") == 0);
    assert(socoma.id == ThemeId::SOCOMA);
    assert(std::strcmp(socoma.key, "socoma") == 0);
    assert(&ThemeRegistry::fromLegacyIndex(99) == &windows);
    assert(&ThemeRegistry::byId(static_cast<ThemeId>(99)) == &windows);
    assert(ThemeRegistry::legacyIndexFor(ThemeId::SOCOMA) == 1);

    const auto classic = windows.createDesignSystem(ColorToken{0,0,0,0});
    const auto glass = socoma.createDesignSystem(ColorToken{0,0,0,0});
    assert(classic.classicChrome && !classic.glassSurfaces);
    assert(!classic.colors.glassMaterials);
    assert(classic.colors.canvas.r == 0 && classic.colors.canvas.g == 104);
    assert(classic.colors.radiusXs == 0 && classic.colors.radiusXl == 0);
    assert(classic.layout.cardRadius == 0 && classic.layout.modalRadius == 0);
    assert(classic.colors.accent.r == 0 && classic.colors.accent.b == 128);

    assert(!glass.classicChrome && glass.glassSurfaces);
    assert(glass.colors.glassMaterials);
    assert(glass.colors.canvas.r == 8 && glass.colors.canvas.g == 14);
    assert(glass.colors.surface.a < 255);
    assert(glass.colors.radiusSm == 10 && glass.colors.radiusLg == 16);
    assert(glass.layout.cardRadius == 16 && glass.layout.modalRadius == 20);
    assert(glass.colors.accent.r == 111 && glass.colors.accent.g == 190);

    const ColorToken customAccent{200, 80, 40, 255};
    assert(windows.createDesignSystem(customAccent).colors.accent.r == 200);
    assert(socoma.createDesignSystem(customAccent).colors.accent.g == 80);

    // Independent grammar: Windows 98 is opaque, square and bevelled.
    const auto wPanel = windows.componentStyle(ThemeComponentRole::Panel, false, false);
    const auto wModal = windows.componentStyle(ThemeComponentRole::Modal, false, false);
    const auto wButton = windows.componentStyle(ThemeComponentRole::Button, true, false);
    const auto wChip = windows.componentStyle(ThemeComponentRole::Chip, false, false);
    const auto wWidget = windows.componentStyle(ThemeComponentRole::Widget, false, true);
    const auto wTile = windows.componentStyle(ThemeComponentRole::Tile, true, true);
    assert(wPanel.bevel && wPanel.material == SurfaceMaterial::Solid && wPanel.radius == 0);
    assert(wModal.bevel && !wModal.shadow);
    assert(wButton.bevel && wButton.sunken);
    assert(wChip.bevel && !wChip.sunken);
    assert(wWidget.bevel && wWidget.sunken && !wWidget.focusGlow);
    assert(wTile.bevel && wTile.radius == 0 && !wTile.focusGlow);

    // SOCOMA is a distinct, dark, elevated glass system with restrained rails.
    const auto sPanel = socoma.componentStyle(ThemeComponentRole::Panel, false, false);
    const auto sModal = socoma.componentStyle(ThemeComponentRole::Modal, false, false);
    const auto sSide = socoma.componentStyle(ThemeComponentRole::SidePanel, false, false);
    const auto sButton = socoma.componentStyle(ThemeComponentRole::Button, true, false);
    const auto sWidget = socoma.componentStyle(ThemeComponentRole::Widget, false, true);
    const auto sTile = socoma.componentStyle(ThemeComponentRole::Tile, true, true);
    assert(!sPanel.bevel && sPanel.material == SurfaceMaterial::Glass && sPanel.radius == 18);
    assert(sPanel.shadow);
    assert(!sModal.bevel && sModal.material == SurfaceMaterial::ElevatedGlass && sModal.radius == 20);
    assert(sSide.material == SurfaceMaterial::ElevatedGlass && sSide.radius == 18);
    assert(!sButton.bevel && sButton.sunken && sButton.radius == 10);
    assert(sWidget.accentRail && sWidget.focusGlow);
    assert(sTile.focusGlow && sTile.radius == 12);

    // Chrome styles are complete for the main screen families.
    const auto wHeader = windows.chromeStyle(
        ThemeChromeRole::HeaderBand, 0, false, customAccent);
    const auto sHeader = socoma.chromeStyle(
        ThemeChromeRole::HeaderBand, 0, false, customAccent);
    assert(wHeader.drawSurface && wHeader.bevel && !wHeader.accentLine);
    assert(sHeader.drawSurface && !sHeader.bevel && sHeader.accentLine);
    assert(sHeader.accentLinePlacement == ThemeAccentLinePlacement::Bottom);

    const auto wTitle = windows.chromeStyle(
        ThemeChromeRole::WorkspaceTitlebar, 0, false, customAccent);
    const auto sTitle = socoma.chromeStyle(
        ThemeChromeRole::WorkspaceTitlebar, 0, false, customAccent);
    assert(wTitle.drawSurface && wTitle.fill.b == 128 && wTitle.primaryText.r == 255);
    // SOCOMA renders a distinct glass title strip; it must stay readable and
    // must never fall back to the classic navy fill.
    assert(sTitle.drawSurface && sTitle.fill.b < 100 &&
           sTitle.primaryText.r == 245 && sTitle.radius == 12);

    const auto wSelected = windows.chromeStyle(
        ThemeChromeRole::SettingsRow, 0, true, customAccent);
    const auto sSelected = socoma.chromeStyle(
        ThemeChromeRole::SettingsRow, 0, true, customAccent);
    const auto wDestructive = windows.chromeStyle(
        ThemeChromeRole::DialogDestructiveAction, 0, true, customAccent);
    const auto sDestructive = socoma.chromeStyle(
        ThemeChromeRole::DialogDestructiveAction, 0, true, customAccent);
    assert(wSelected.bevel && wSelected.sunken && wSelected.primaryText.r == 255);
    assert(!sSelected.bevel && sSelected.sunken && sSelected.drawSurface);
    assert(wDestructive.bevel && wDestructive.sunken &&
           wDestructive.fill.r == 128 && wDestructive.fill.g == 0);
    assert(!sDestructive.bevel && sDestructive.sunken &&
           sDestructive.fill.r == 91 && sDestructive.accent.r == 245);

    const auto wMetric = windows.chromeStyle(
        ThemeChromeRole::WidgetMetricSurface, 0, false, customAccent);
    const auto sMetric = socoma.chromeStyle(
        ThemeChromeRole::WidgetMetricSurface, 0, false, customAccent);
    assert(wMetric.drawSurface && wMetric.bevel && wMetric.sunken &&
           wMetric.fill.r == 255 && wMetric.primaryText.r == 0);
    assert(sMetric.drawSurface && !sMetric.bevel && sMetric.sunken == false &&
           sMetric.material == SurfaceMaterial::Inset && sMetric.radius == 10);
    assert(socoma.chromeStyle(
        ThemeChromeRole::WidgetMetricSurface, 0, true, customAccent).accentLine);

    const auto wWorkspace = windows.chromeStyle(
        ThemeChromeRole::WorkspaceFrame, 0, false, customAccent);
    const auto sWorkspace = socoma.chromeStyle(
        ThemeChromeRole::WorkspaceFrame, 0, false, customAccent);
    assert(wWorkspace.bevel && wWorkspace.fill.r == 192);
    assert(sWorkspace.drawSurface && !sWorkspace.bevel);
    assert(sWorkspace.material == SurfaceMaterial::ElevatedGlass);

    const auto wGrid = windows.chromeStyle(
        ThemeChromeRole::WorkspaceGrid, 0, false, customAccent);
    const auto sGrid = socoma.chromeStyle(
        ThemeChromeRole::WorkspaceGrid, 0, false, customAccent);
    assert(wGrid.drawSurface && wGrid.fill.a == 120);
    // SOCOMA's grid is a low-contrast alignment hint, not a cage around covers.
    assert(sGrid.drawSurface && sGrid.fill.a <= 80);

    const auto wLibrary = windows.chromeStyle(
        ThemeChromeRole::LibrarySurface, 0, false, customAccent);
    const auto sLibrary = socoma.chromeStyle(
        ThemeChromeRole::LibrarySurface, 0, false, customAccent);
    assert(wLibrary.bevel && wLibrary.fill.r == 192);
    assert(sLibrary.drawSurface && !sLibrary.bevel);
    assert(sLibrary.material == SurfaceMaterial::ElevatedGlass);

    const auto wFooter = windows.chromeStyle(
        ThemeChromeRole::WorkspaceFooter, 0, false, customAccent);
    const auto sFooter = socoma.chromeStyle(
        ThemeChromeRole::WorkspaceFooter, 0, false, customAccent);
    assert(wFooter.bevel && wFooter.fill.r == 192);
    assert(sFooter.drawSurface && !sFooter.bevel && sFooter.accentLine);

    const auto wDock = windows.chromeStyle(
        ThemeChromeRole::DockTab, 0, true, customAccent);
    const auto sDock = socoma.chromeStyle(
        ThemeChromeRole::DockTab, 0, true, customAccent);
    assert(wDock.bevel && wDock.sunken);
    assert(sDock.drawSurface && !sDock.bevel && sDock.accentLine);

    const ColorToken source{100, 120, 140, 123};
    const ColorToken winFill = windows.colorTreatment(ThemeColorRole::SurfaceFill, source);
    const ColorToken winEdge = windows.colorTreatment(ThemeColorRole::SurfaceEdge, source);
    assert(winFill.r == source.r && winFill.g == source.g &&
           winFill.b == source.b && winFill.a == source.a);
    assert(winEdge.r == source.r && winEdge.g == source.g &&
           winEdge.b == source.b && winEdge.a == source.a);

    const ColorToken socomaFill = socoma.colorTreatment(ThemeColorRole::SurfaceFill, source);
    const ColorToken socomaEdge = socoma.colorTreatment(ThemeColorRole::SurfaceEdge, source);
    assert(socomaFill.a == source.a && socomaEdge.a == source.a);
    assert(socomaFill.r != source.r || socomaFill.g != source.g || socomaFill.b != source.b);
    assert(socomaEdge.r != source.r || socomaEdge.g != source.g || socomaEdge.b != source.b);

    assert(windows.shouldUseBeveledSurface(ColorToken{20,20,20,255}, 24, 16));
    assert(!windows.shouldUseBeveledSurface(ColorToken{20,20,20,255}, 23, 16));
    assert(!windows.shouldUseBeveledSurface(ColorToken{255,0,0,255}, 64, 32));
    assert(!socoma.shouldUseBeveledSurface(ColorToken{20,20,20,255}, 64, 32));

    for (const auto role : {TextRole::Display, TextRole::Heading,
                            TextRole::Subheading, TextRole::Body,
                            TextRole::Caption, TextRole::Metadata}) {
        const auto expected = TypographyFor(role);
        const auto win = windows.typography(role);
        const auto modern = socoma.typography(role);
        assert(win.fontScale == expected.fontScale);
        assert(win.lineHeight == expected.lineHeight);
        assert(modern.fontScale == expected.fontScale);
        assert(modern.lineHeight == expected.lineHeight);
    }

    const auto classicPolicy = windows.visualPolicy();
    const auto socomaPolicy = socoma.visualPolicy();
    assert(classicPolicy.windowsClassic && classicPolicy.beveledControls);
    assert(!classicPolicy.glassChrome && classicPolicy.classicTaskbar);
    assert(socomaPolicy.glassChrome && socomaPolicy.accentRails);
    assert(!socomaPolicy.windowsClassic && !socomaPolicy.beveledControls);

    // Every visible text-bearing chrome role must keep readable foreground
    // contrast after the translucent surface is composited over its canvas.
    const ThemeChromeRole textChromeRoles[] = {
        ThemeChromeRole::HeaderBand,
        ThemeChromeRole::HeaderBrand,
        ThemeChromeRole::HeaderTool,
        ThemeChromeRole::HeaderProfile,
        ThemeChromeRole::WorkspaceTitlebar,
        ThemeChromeRole::WorkspaceFooter,
        ThemeChromeRole::WidgetMetricSurface,
        ThemeChromeRole::LibraryHeader,
        ThemeChromeRole::LibraryToolbarChip,
        ThemeChromeRole::LibraryListSurface,
        ThemeChromeRole::LibraryDetailSurface,
        ThemeChromeRole::SettingsCategory,
        ThemeChromeRole::SettingsRow,
        ThemeChromeRole::SettingsBackButton,
        ThemeChromeRole::DialogDestructiveAction,
        ThemeChromeRole::ToolsMenuCard,
        ThemeChromeRole::ToolsMenuBackButton,
        ThemeChromeRole::DockSurface,
        ThemeChromeRole::DockTab
    };
    const auto contrastClassic = windows.createDesignSystem(customAccent);
    const auto contrastSocoma = socoma.createDesignSystem(customAccent);
    for (const auto role : textChromeRoles) {
        assertRoleContrast(windows, contrastClassic, role, false);
        assertRoleContrast(windows, contrastClassic, role, true);
        assertRoleContrast(socoma, contrastSocoma, role, false);
        assertRoleContrast(socoma, contrastSocoma, role, true);
    }

    std::puts("theme_modules_test: ok");
    return 0;
}
