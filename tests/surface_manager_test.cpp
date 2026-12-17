#include <desknx/SurfaceManager.hpp>
#include <cassert>
#include <cstdint>
#include <iostream>

using desknx::ui::SurfaceId;
using desknx::ui::SurfaceManager;

int main() {
    SurfaceManager surfaces;
    assert(!surfaces.backdropActive());
    assert(!surfaces.hasBlockingSurface());
    assert(surfaces.top() == nullptr);

    surfaces.beginFrame();
    assert(surfaces.push(SurfaceId::EmptyDesktop, false, false, 0));
    assert(surfaces.contains(SurfaceId::EmptyDesktop));
    assert(!surfaces.backdropActive());
    assert(!surfaces.hasBlockingSurface());
    assert(surfaces.top() == nullptr);
    assert(surfaces.dimAlpha() == 0);

    // The last registered modal owns input; a lower surface cannot steal it.
    assert(surfaces.push(SurfaceId::Library, true, true, 120));
    assert(surfaces.push(SurfaceId::QuickSettings, true, true, 190));
    assert(surfaces.contains(SurfaceId::Library));
    assert(surfaces.contains(SurfaceId::QuickSettings));
    assert(surfaces.isTop(SurfaceId::QuickSettings));
    assert(!surfaces.isTop(SurfaceId::Library));
    // Parent panels remain visible in the stack; only the top surface owns input.
    assert(surfaces.top() && surfaces.top()->id == SurfaceId::QuickSettings);
    assert(surfaces.hasBlockingSurface());
    assert(surfaces.dimAlpha() == 190);

    // Updating an existing id does not duplicate it or change the z-order.
    assert(surfaces.push(SurfaceId::Library, true, true, 80));
    assert(surfaces.size() == 3);
    assert(surfaces.isTop(SurfaceId::QuickSettings));
    assert(surfaces.dimAlpha() == 190);

    // Updating an existing non-input surface does not duplicate it or steal focus.
    assert(surfaces.push(SurfaceId::EmptyDesktop, false, false, 0));
    assert(surfaces.size() == 3);
    assert(surfaces.isTop(SurfaceId::QuickSettings));

    // Closing a child modal removes it from the next frame. The parent becomes
    // both visible and the sole input owner again.
    surfaces.beginFrame();
    assert(surfaces.push(SurfaceId::Library, true, true, 120));
    assert(surfaces.contains(SurfaceId::Library));
    assert(!surfaces.contains(SurfaceId::QuickSettings));
    assert(surfaces.isTop(SurfaceId::Library));
    assert(surfaces.top() && surfaces.top()->id == SurfaceId::Library);

    surfaces.beginFrame();
    assert(surfaces.push(SurfaceId::WorkspaceSettings, true, true, 174));
    assert(surfaces.push(SurfaceId::ResetWorkspaceAppearanceConfirmation, true, true, 190));
    assert(surfaces.contains(SurfaceId::WorkspaceSettings));
    assert(surfaces.isTop(SurfaceId::ResetWorkspaceAppearanceConfirmation));
    assert(surfaces.dimAlpha() == 190);
    surfaces.beginFrame();
    assert(surfaces.push(SurfaceId::WorkspaceSettings, true, true, 174));
    assert(!surfaces.contains(SurfaceId::ResetWorkspaceAppearanceConfirmation));
    assert(surfaces.isTop(SurfaceId::WorkspaceSettings));
    // Exercise the common parent/child flows as complete frame transitions.
    // The parent remains visible underneath; closing the child restores the
    // exact parent as the sole input owner on the next frame.
    const auto verifyParentChildRoute=[&](SurfaceId parent,SurfaceId child) {
        surfaces.beginFrame();
        assert(surfaces.push(parent,true,true,174));
        assert(surfaces.push(child,true,true,190));
        assert(surfaces.contains(parent));
        assert(surfaces.contains(child));
        assert(surfaces.isTop(child));
        surfaces.beginFrame();
        assert(surfaces.push(parent,true,true,174));
        assert(surfaces.contains(parent));
        assert(!surfaces.contains(child));
        assert(surfaces.isTop(parent));
    };
    verifyParentChildRoute(SurfaceId::LauncherSettings,SurfaceId::MediaPicker);
    verifyParentChildRoute(SurfaceId::LauncherSettings,SurfaceId::Diagnostics);
    verifyParentChildRoute(SurfaceId::WorkspaceSettings,SurfaceId::MediaPicker);

    // Dismissing a picker opened from the desktop returns to a non-modal frame.
    surfaces.beginFrame();
    assert(surfaces.push(SurfaceId::EmptyDesktop,false,false,0));
    assert(surfaces.push(SurfaceId::SteamGridDb,true,true,174));
    assert(surfaces.isTop(SurfaceId::SteamGridDb));
    surfaces.beginFrame();
    assert(surfaces.push(SurfaceId::EmptyDesktop,false,false,0));
    assert(surfaces.top()==nullptr);
    assert(!surfaces.hasBlockingSurface());

    surfaces.beginFrame();
    assert(surfaces.size() == 0);
    assert(!surfaces.backdropActive());
    assert(!surfaces.hasBlockingSurface());
    assert(surfaces.top() == nullptr);

    // The capacity is derived from the declared surface inventory; the Count
    // sentinel and malformed ids are rejected and cannot take input ownership.
    assert(static_cast<std::size_t>(SurfaceId::Count)==SurfaceManager::Capacity);
    for (std::size_t i = 0; i < SurfaceManager::Capacity; ++i) {
        const auto id = static_cast<SurfaceId>(i);
        assert(surfaces.push(id, true, false));
    }
    assert(surfaces.size() == SurfaceManager::Capacity);
    assert(!surfaces.push(SurfaceId::Count, true, true));
    assert(!surfaces.push(static_cast<SurfaceId>(255), true, true));
    assert(surfaces.size() == SurfaceManager::Capacity);
    assert(surfaces.isTop(static_cast<SurfaceId>(SurfaceManager::Capacity-1)));

    std::cout << "Surface manager tests passed\n";
    return 0;
}
