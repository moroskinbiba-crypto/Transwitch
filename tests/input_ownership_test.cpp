#include <desknx/InputOwnership.hpp>

#include <array>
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
    // The global single-finger owner also blocks controller events during
    // immediate one-tap controls which have no local gesture tracker.
    assert(!controllerInputAllowed({false, false, false, false, false, true}));

    // Combined gestures are also blocking; releasing all owners restores input.
    assert(!controllerInputAllowed({true, false, false, false, true}));
    assert(!controllerInputAllowed({false, true, true, true, false}));
    assert(!controllerInputAllowed({false, false, false, false, false, true}));
    assert(controllerInputAllowed({false, false, false, false, false, false}));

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

    // The global pointer arbiter keeps each gesture exclusive, including
    // workspace tile drags and Library selection (the two older paths).
    constexpr std::array noCaptures={
        desknx::input::FingerCapture<std::int64_t>{false,firstFinger},
        desknx::input::FingerCapture<std::int64_t>{false,secondFinger}
    };
    assert(desknx::input::fingerEventAllowed(firstFinger,noCaptures));
    constexpr std::array oneCapture={
        desknx::input::FingerCapture<std::int64_t>{true,firstFinger},
        desknx::input::FingerCapture<std::int64_t>{false,secondFinger}
    };
    assert(desknx::input::fingerEventAllowed(firstFinger,oneCapture));
    assert(!desknx::input::fingerEventAllowed(secondFinger,oneCapture));
    constexpr std::array twoSameOwnerCaptures={
        desknx::input::FingerCapture<std::int64_t>{true,firstFinger},
        desknx::input::FingerCapture<std::int64_t>{true,firstFinger}
    };
    assert(desknx::input::fingerEventAllowed(firstFinger,twoSameOwnerCaptures));
    constexpr std::array conflictingCaptures={
        desknx::input::FingerCapture<std::int64_t>{true,firstFinger},
        desknx::input::FingerCapture<std::int64_t>{true,secondFinger}
    };
    assert(!desknx::input::fingerEventAllowed(firstFinger,conflictingCaptures));
    assert(!desknx::input::fingerEventAllowed(secondFinger,conflictingCaptures));

    // Global pointer ownership is a small state machine: secondary fingers
    // cannot claim, move or release the active pointer; focus loss cancels it.
    desknx::input::ExclusivePointerCapture<std::int64_t> pointer;
    assert(!pointer.active());
    assert(pointer.begin(firstFinger));
    assert(pointer.active()&&pointer.fingerId()==firstFinger);
    assert(pointer.allows(firstFinger));
    assert(!pointer.allows(secondFinger));
    assert(!pointer.begin(secondFinger));
    assert(!pointer.release(secondFinger));
    assert(pointer.active()&&pointer.fingerId()==firstFinger);
    assert(pointer.release(firstFinger));
    assert(!pointer.active());
    assert(!pointer.release(firstFinger));
    assert(pointer.begin(secondFinger));
    pointer.cancel();
    assert(!pointer.active());
    assert(pointer.begin(firstFinger));
}
