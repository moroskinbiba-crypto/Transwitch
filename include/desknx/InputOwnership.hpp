#pragma once

#include <cstdint>

namespace desknx::input {

// Independent touch surfaces use separate state machines, but all active
// gestures must obey the same controller-lock policy. Keep the domains
// explicit so adding a new gesture cannot silently bypass input arbitration.
struct TouchGestureOwners {
    bool workspaceDrag{false};
    bool catalogueGesture{false};
    bool modalListGesture{false};
    bool settingsGesture{false};
    bool steamGridDbGesture{false};

    constexpr bool anyActive() const noexcept {
        return workspaceDrag || catalogueGesture || modalListGesture ||
               settingsGesture || steamGridDbGesture;
    }
};

constexpr bool controllerInputAllowed(TouchGestureOwners owners) noexcept {
    return !owners.anyActive();
}

constexpr bool shouldCancelTouchCapture(bool tracking,
                                        bool owningSurfaceIsTop) noexcept {
    return tracking && !owningSurfaceIsTop;
}

// An active pointer capture is exclusive until its initiating finger releases.
// Templated to accept SDL_FingerID without coupling this policy header to SDL.
template <typename FingerId>
constexpr bool isCapturedFinger(FingerId captured, FingerId incoming) noexcept {
    return captured == incoming;
}

} // namespace desknx::input
