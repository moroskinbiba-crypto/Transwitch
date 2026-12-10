#include <desknx/ThemeModule.hpp>
namespace desknx::ui {
std::size_t ThemeRegistry::count() noexcept { return 2; }
const ThemeModule& ThemeRegistry::at(std::size_t i) noexcept { return i==1?SocomaThemeModule():Windows98ThemeModule(); }
const ThemeModule& ThemeRegistry::byId(ThemeId id) noexcept { return id==ThemeId::SOCOMA?SocomaThemeModule():Windows98ThemeModule(); }
const ThemeModule& ThemeRegistry::fromLegacyIndex(int i) noexcept { return i==1?SocomaThemeModule():Windows98ThemeModule(); }
int ThemeRegistry::legacyIndexFor(ThemeId id) noexcept { return id==ThemeId::SOCOMA?1:0; }
DesignSystem CreateDesignSystem(int index,ColorToken accent) noexcept {
 const auto& m=ThemeRegistry::fromLegacyIndex(index);
 return normalizeDesignSystem(m.createDesignSystem?m.createDesignSystem(accent):Windows98ThemeModule().createDesignSystem(accent));
}
ThemeVisualPolicy ThemePolicyForIndex(int index) noexcept {
 const auto& m=ThemeRegistry::fromLegacyIndex(index);
 return m.visualPolicy?m.visualPolicy():ThemeVisualPolicy{};
}
int WorkspaceDockStyleForTheme(int index) noexcept { return ThemePolicyForIndex(index).glassChrome?1:0; }
} // namespace desknx::ui
