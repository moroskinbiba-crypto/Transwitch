#pragma once
#include <desknx/DesignSystem.hpp>
#include <desknx/ThemeVisualPolicy.hpp>
#include <cstddef>
#include <cstdint>
namespace desknx::ui {
enum class ThemeId : std::uint8_t { Windows98=0, SOCOMA=1 };
enum class ThemeComponentRole : std::uint8_t { Panel,Modal,SidePanel,Button,Chip,Widget,Tile,Dock };
enum class ThemeColorRole : std::uint8_t { SurfaceFill, SurfaceEdge };
struct ThemeComponentStyle {
    SurfaceMaterial material{SurfaceMaterial::Glass};
    int radius{12};
    bool shadow{false}, bevel{false}, sunken{false}, accentRail{false}, focusGlow{false};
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
