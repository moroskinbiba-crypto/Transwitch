#include <desknx/InputOwnership.hpp>

#include <cassert>
#include <cstdint>

using desknx::input::TouchGestureOwners;
using desknx::input::controllerInputAllowed;
using desknx::input::isCapturedFinger;

int main() {
    // No gesture: normal controller input must remain available.
    assert(controllerInputAllowed({}));

    // Every production touch owner independently suppresses controller input.
    assert(!controllerInputAllowed({true, false, false, false, false}));
    assert(!controllerInputAllowed({false, true, false, false, false}));
    assert(!controllerInputAllowed({false, false, true, false, false}));
    assert(!controllerInputAllowed({false, false, false, true, false}));
    assert(!controllerInputAllowed({false, false, false, false, true}));

    // Combined gestures are also blocking; releasing all owners restores input.
    assert(!controllerInputAllowed({true, false, false, false, true}));
    assert(!controllerInputAllowed({false, true, true, true, false}));
    assert(controllerInputAllowed({false, false, false, false, false}));

    // Captures remain active only while their owning surface is still topmost.
    assert(!desknx::input::shouldCancelTouchCapture(false, false));
    assert(!desknx::input::shouldCancelTouchCapture(false, true));
    assert(!desknx::input::shouldCancelTouchCapture(true, true));
    assert(desknx::input::shouldCancelTouchCapture(true, false));

    // Pointer events are accepted only from the finger that claimed the gesture.
    constexpr std::int64_t firstFinger = 0x123456789LL;
    constexpr std::int64_t secondFinger = 0x12345678ALL;
    assert(isCapturedFinger(firstFinger, firstFinger));
    assert(!isCapturedFinger(firstFinger, secondFinger));
    assert(isCapturedFinger(std::int64_t{0}, std::int64_t{0}));
}
