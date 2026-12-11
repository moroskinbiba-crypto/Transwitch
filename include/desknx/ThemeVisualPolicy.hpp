#pragma once
namespace desknx::ui {
struct ThemeVisualPolicy {
    bool windowsClassic{false};
    bool glassChrome{false};
    bool squareButtons{false};
    bool persistentWorkspaceGrid{false};
    bool accentRails{false};
    bool beveledControls{false};
    bool classicTaskbar{false};
    int maximumButtonRadius{16};
    int maximumSurfaceRadius{16};
};
ThemeVisualPolicy ThemePolicyForIndex(int index) noexcept;
int WorkspaceDockStyleForTheme(int themeIndex) noexcept;
} // namespace desknx::ui
