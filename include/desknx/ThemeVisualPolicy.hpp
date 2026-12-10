#pragma once

namespace desknx::ui {

struct ThemeVisualPolicy {
    bool windowsClassic{false};
    // Legacy selector for the SOCOMA branch; surfaces are now translucent, not flat fills.
    bool flatSurfaces{false};
    bool squareButtons{false};
    bool persistentWorkspaceGrid{false};
    bool accentRails{false};
    bool beveledControls{false};
    bool classicTaskbar{false};
    int maximumButtonRadius{16};
    int maximumSurfaceRadius{16};
};

constexpr ThemeVisualPolicy ThemePolicyForIndex(int index) noexcept {
    if (index == 1)
        return {false, true, false, true, true, false, false, 8, 16};
    return {true, false, false, false, false, true, true, 0, 0};
}

// Chrome geometry and hit testing must always use the same style. Legacy
// headerstyle/dockstyle settings are retained for file compatibility only.
constexpr int WorkspaceDockStyleForTheme(int themeIndex) noexcept {
    return ThemePolicyForIndex(themeIndex).flatSurfaces ? 1 : 0;
}

} // namespace desknx::ui
