#pragma once

#include <algorithm>
#include <cstdint>

namespace desknx::widgets::network {

enum class State : std::uint8_t {
    Loading,
    Unavailable,
    Unknown,
    Stale,
    AirplaneMode,
    Checking,
    Connected,
    NoInternet
};

enum class LinkType : std::uint8_t {
    Unknown,
    WiFi,
    Ethernet
};

enum class ConnectionState : std::uint8_t {
    Unknown,
    Checking,
    Connected,
    Disconnected
};

struct Snapshot {
    bool loaded{false};
    bool providerAvailable{false};
    bool internetAvailable{false};
    bool internetConnected{false};
    ConnectionState connectionState{ConnectionState::Unknown};
    bool airplaneAvailable{false};
    bool airplaneMode{false};
    bool wifiAvailable{false};
    bool wifiEnabled{false};
    LinkType linkType{LinkType::Unknown};
    std::uint8_t wifiStrength{0};
    std::uint64_t updatedAtMs{0};
};

struct Presentation {
    State state{State::Loading};
    LinkType linkType{LinkType::Unknown};
    bool linkTypeAvailable{false};
    bool wifiAvailable{false};
    bool wifiEnabled{false};
    bool airplaneAvailable{false};
    bool airplaneMode{false};
    bool signalAvailable{false};
    std::uint8_t wifiStrength{0};
};

constexpr std::uint64_t DefaultMaxAgeMs = 12000;

inline bool freshAt(std::uint64_t updatedAtMs, std::uint64_t nowMs,
                    std::uint64_t maxAgeMs = DefaultMaxAgeMs) noexcept {
    return updatedAtMs != 0 && nowMs >= updatedAtMs &&
           nowMs - updatedAtMs <= maxAgeMs;
}

// Derives presentation state without pretending that missing service data means
// "offline". A fresh offline result is different from an unavailable query.
inline Presentation evaluate(const Snapshot& snapshot, std::uint64_t nowMs,
                             std::uint64_t maxAgeMs = DefaultMaxAgeMs) noexcept {
    Presentation out{};
    out.linkType = snapshot.linkType;
    out.linkTypeAvailable = snapshot.internetAvailable;
    out.wifiAvailable = snapshot.wifiAvailable;
    out.wifiEnabled = snapshot.wifiEnabled;
    out.airplaneAvailable = snapshot.airplaneAvailable;
    out.airplaneMode = snapshot.airplaneMode;
    out.wifiStrength = std::min<std::uint8_t>(snapshot.wifiStrength, 3u);
    out.signalAvailable = snapshot.internetAvailable &&
        snapshot.linkType == LinkType::WiFi && snapshot.wifiAvailable &&
        snapshot.wifiEnabled;

    if (!snapshot.loaded) {
        out.state = State::Loading;
        return out;
    }
    if (!snapshot.providerAvailable) {
        out.state = State::Unavailable;
        out.linkTypeAvailable = false;
        out.signalAvailable = false;
        return out;
    }
    if (snapshot.updatedAtMs == 0 || nowMs < snapshot.updatedAtMs) {
        out.state = State::Unknown;
        out.linkTypeAvailable = false;
        out.signalAvailable = false;
        return out;
    }
    if (!freshAt(snapshot.updatedAtMs, nowMs, maxAgeMs)) {
        out.state = State::Stale;
        out.signalAvailable = false;
        return out;
    }
    if (snapshot.airplaneAvailable && snapshot.airplaneMode) {
        out.state = State::AirplaneMode;
        return out;
    }
    if (snapshot.internetAvailable) {
        switch (snapshot.connectionState) {
            case ConnectionState::Connected:
                out.state = State::Connected;
                break;
            case ConnectionState::Checking:
                out.state = State::Checking;
                break;
            case ConnectionState::Disconnected:
                out.state = State::NoInternet;
                break;
            case ConnectionState::Unknown:
            default:
                out.state = State::Unknown;
                out.linkTypeAvailable = false;
                out.signalAvailable = false;
                break;
        }
        return out;
    }
    out.state = State::Unknown;
    out.linkTypeAvailable = false;
    out.signalAvailable = false;
    return out;
}

} // namespace desknx::widgets::network
