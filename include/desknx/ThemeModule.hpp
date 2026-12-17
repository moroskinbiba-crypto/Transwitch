#pragma once
#include <desknx/DesignSystem.hpp>
#include <desknx/ThemeVisualPolicy.hpp>
#include <desknx/TypographyTokens.hpp>
#include <cstddef>
#include <cstdint>
namespace desknx::ui {
enum class ThemeId : std::uint8_t { Windows98=0, SOCOMA=1 };
enum class ThemeComponentRole : std::uint8_t { Panel,Modal,SidePanel,Button,Chip,Widget,Tile,Dock };
enum class ThemeColorRole : std::uint8_t { SurfaceFill, SurfaceEdge };
enum class ThemeAccentLinePlacement : std::uint8_t { Top, Bottom, OutsideBottom, Offset };
enum class ThemeChromeRole : std::uint8_t {
    HeaderBand, HeaderBrand, HeaderTool, HeaderProfile, WorkspaceFrame,
    WorkspaceTitlebar, WorkspaceGrid, EmptyCell, WidgetSurface, WidgetMetricSurface, LibrarySurface, LibraryHeader, LibraryToolbarChip,
    LibraryListSurface, LibraryDetailSurface, SettingsCategory, SettingsRow,
    SettingsBackButton, DialogDestructiveAction,
    ToolsMenuCard, ToolsMenuIconBadge, ToolsMenuBackButton,
    LauncherBackdrop, WorkspaceFooter, DockBackdrop, DockSurface, DockTab
};
struct ThemeChromeStyle {
    ColorToken fill{0,0,0,0};
    ColorToken edge{0,0,0,0};
    ColorToken primaryText{255,255,255,255};
    ColorToken icon{255,255,255,255};
    ColorToken secondaryText{185,204,216,255};
    ColorToken accent{91,177,210,255};
    SurfaceMaterial material{SurfaceMaterial::Solid};
    int radius{0};
    bool drawSurface{false};
    bool bevel{false};
    bool sunken{false};
    bool fullBleed{false};
    bool accentLine{false};
    int accentLineInset{0};
    int accentLineHeight{2};
    ThemeAccentLinePlacement accentLinePlacement{ThemeAccentLinePlacement::Top};
    int accentLineOffsetY{0};
    int visualOffsetY{0};
    int visualHeight{0};
};
struct ThemeComponentStyle {
    SurfaceMaterial material{SurfaceMaterial::Glass};
    int radius{12};
    bool shadow{false}, bevel{false}, sunken{false}, accentRail{false}, focusGlow{false};
    ColorToken idleEdge{0,0,0,0};
};
struct ThemeModule {
    ThemeId id{ThemeId::Windows98};
    const char* key{"windows98"};
    const char* displayName{"Windows 98"};
    DesignSystem (*createDesignSystem)(ColorToken) noexcept{nullptr};
    ThemeVisualPolicy (*visualPolicy)() noexcept{nullptr};
    ThemeComponentStyle (*componentStyle)(ThemeComponentRole,bool,bool) noexcept{nullptr};
    ColorToken (*colorTreatment)(ThemeColorRole,ColorToken) noexcept{nullptr};
    bool (*shouldUseBeveledSurface)(ColorToken,int,int) noexcept{nullptr};
    ThemeChromeStyle (*chromeStyle)(ThemeChromeRole,int,bool,ColorToken) noexcept{nullptr};
    TypographyStyle (*typography)(TextRole) noexcept{nullptr};
};
const ThemeModule& Windows98ThemeModule() noexcept;
const ThemeModule& SocomaThemeModule() noexcept;
class ThemeRegistry final {
public:
    static std::size_t count() noexcept;
    static const ThemeModule& at(std::size_t index) noexcept;
    static const ThemeModule& byId(ThemeId id) noexcept;
    static const ThemeModule& fromLegacyIndex(int index) noexcept;
    static int legacyIndexFor(ThemeId id) noexcept;
};
} // namespace desknx::ui
