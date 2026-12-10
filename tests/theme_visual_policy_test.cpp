#include <desknx/ThemeVisualPolicy.hpp>

#include <cassert>
#include <cstdio>

int main() {
    const auto windows98 = desknx::ui::ThemePolicyForIndex(0);
    assert(windows98.windowsClassic);
    assert(!windows98.flatSurfaces);
    assert(!windows98.squareButtons);
    assert(!windows98.persistentWorkspaceGrid);
    assert(!windows98.accentRails);
    assert(windows98.beveledControls);
    assert(windows98.classicTaskbar);
    assert(windows98.maximumButtonRadius == 0);
    assert(windows98.maximumSurfaceRadius == 0);

    const auto socoma = desknx::ui::ThemePolicyForIndex(1);
    assert(!socoma.windowsClassic);
    assert(socoma.flatSurfaces);
    assert(!socoma.squareButtons);
    assert(socoma.persistentWorkspaceGrid);
    assert(socoma.accentRails);
    assert(!socoma.beveledControls);
    assert(!socoma.classicTaskbar);
    assert(socoma.maximumButtonRadius == 8);
    assert(socoma.maximumSurfaceRadius == 16);

    const auto unknown = desknx::ui::ThemePolicyForIndex(99);
    assert(unknown.windowsClassic);
    assert(unknown.beveledControls);

    assert(desknx::ui::WorkspaceDockStyleForTheme(0) == 0);
    assert(desknx::ui::WorkspaceDockStyleForTheme(1) == 1);
    assert(desknx::ui::WorkspaceDockStyleForTheme(99) == 0);
    std::puts("theme_visual_policy_test: ok");
    return 0;
}
