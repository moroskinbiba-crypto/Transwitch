#include <desknx/WidgetSensors.hpp>
#include <cassert>
#include <cstdio>
#include <cstdint>

int main() {
    using desknx::widget_sensors::decodeAtmosphereConfig;
    using desknx::widget_sensors::joyconPercentFromLevel;

    // Semver occupies exactly the high 24 bits; unrelated lower config bits
    // must not leak into the decoded version.
    const std::uint64_t packed =
        (static_cast<std::uint64_t>(0x010203u) << 40) | 0xA5A5A5A5A5ull;
    const auto version = decodeAtmosphereConfig(packed);
    assert(version.available);
    assert(version.major == 1 && version.minor == 2 && version.patch == 3);

    const auto absent = decodeAtmosphereConfig(0x0000001234567890ull);
    assert(!absent.available);
    assert(absent.major == 0 && absent.minor == 0 && absent.patch == 0);

    assert(joyconPercentFromLevel(0) == 0);
    assert(joyconPercentFromLevel(1) == 25);
    assert(joyconPercentFromLevel(2) == 50);
    assert(joyconPercentFromLevel(3) == 75);
    assert(joyconPercentFromLevel(4) == 100);
    assert(joyconPercentFromLevel(255) == 100); // libnx reports 0..4

    std::puts("widget_sensors_test: ok");
    return 0;
}
