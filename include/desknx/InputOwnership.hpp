#pragma once

#include <array>
#include <cstddef>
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
    bool globalPointer{false};

    constexpr bool anyActive() const noexcept {
        return workspaceDrag || catalogueGesture || modalListGesture ||
               settingsGesture || steamGridDbGesture || globalPointer;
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

template <typename FingerId>
struct FingerCapture {
    bool active{false};
    FingerId id{};
};

template <typename FingerId>
class ExclusivePointerCapture final {
public:
    constexpr bool begin(FingerId incoming) noexcept {
        if(active_)return id_==incoming;
        active_=true;
        id_=incoming;
        return true;
    }

    constexpr bool allows(FingerId incoming) const noexcept {
        return !active_||id_==incoming;
    }

    constexpr bool release(FingerId incoming) noexcept {
        if(!active_||id_!=incoming)return false;
        cancel();
        return true;
    }

    constexpr void cancel() noexcept {
        active_=false;
        id_=FingerId{};
    }

    constexpr bool active() const noexcept { return active_; }
    constexpr FingerId fingerId() const noexcept { return id_; }

private:
    bool active_{false};
    FingerId id_{};
};

// A pointer event may advance any active gesture only when it belongs to every
// active capture. This deliberately handles the unusual case where two state
// machines are accidentally active at once: the event cannot steal either.
template <typename FingerId, std::size_t Count>
constexpr bool fingerEventAllowed(
    FingerId incoming,
    const std::array<FingerCapture<FingerId>,Count>& captures) noexcept {
    for(const auto& capture:captures) {
        if(capture.active&&!isCapturedFinger(capture.id,incoming))return false;
    }
    return true;
}

} // namespace desknx::input
