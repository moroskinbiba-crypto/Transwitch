#pragma once

namespace desknx::ui {

struct ThemeVisualPolicy {
    bool windowsClassic{false};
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
        return {false, true, true, true, true, false, false, 4, 0};
    return {true, false, false, false, false, true, true, 0, 0};
}

} // namespace desknx::ui
