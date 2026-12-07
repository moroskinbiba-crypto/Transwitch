#pragma once

// Shared, value-only contract for widget providers.
// Providers own all platform/SD/network work; renderers consume copied snapshots.
// No service handles, pointers, callbacks, or secrets may cross this boundary.

#include <cstdint>
#include <string>
#include <vector>

namespace desknx::widgets {

enum class Availability : std::uint8_t {
    Cold, Loading, Ready, Refreshing, Stale, Partial, Empty,
    Offline, Unavailable, SetupRequired, Error
};

enum class Source : std::uint8_t {
    None, SystemClock, PowerService, Hid, SystemTelemetry, LaunchHistory,
    Storage, CalendarStore, Nextendo, FavoritesStore, GameCatalogue,
    QuickSettings, NetworkService, PlayStatistics, AccountService,
    Album, TaskRegistry, ReleaseMetadata, FriendsApi, AudioEngine, EventBus
};

enum class ErrorCode : std::uint16_t {
    None, NotInitialized, NotSupported, PermissionDenied, Disconnected,
    Timeout, Io, Parse, Authentication, Cancelled, Unknown
};

struct SnapshotMeta {
    Availability availability{Availability::Cold};
    Source source{Source::None};
    ErrorCode error{ErrorCode::None};
    std::uint64_t updatedAtMs{0};
    std::uint64_t revision{0};
    bool hasValue{false};
};

template <typename T>
struct ValueSnapshot {
    SnapshotMeta meta{};
    T value{};

    bool usable() const noexcept {
        return meta.hasValue &&
            (meta.availability == Availability::Ready ||
             meta.availability == Availability::Refreshing ||
             meta.availability == Availability::Stale ||
             meta.availability == Availability::Partial ||
             meta.availability == Availability::Empty ||
             meta.availability == Availability::Offline);
    }

    // "Fresh" always implies a usable value. This prevents a Ready state with
    // hasValue=false from being accidentally rendered as a valid reading.
    bool fresh() const noexcept {
        return usable() &&
            (meta.availability == Availability::Ready ||
             meta.availability == Availability::Refreshing ||
             meta.availability == Availability::Partial ||
             meta.availability == Availability::Empty ||
             meta.availability == Availability::Offline);
    }

    // Timestamps use the same monotonic millisecond clock as the provider.
    // A zero/future timestamp is invalid; subtraction is done only after the
    // ordering check to avoid unsigned underflow.
    bool freshAt(std::uint64_t nowMs, std::uint64_t maxAgeMs) const noexcept {
        return fresh() && meta.updatedAtMs != 0 &&
               nowMs >= meta.updatedAtMs &&
               nowMs - meta.updatedAtMs <= maxAgeMs;
    }

    bool staleAt(std::uint64_t nowMs, std::uint64_t maxAgeMs) const noexcept {
        return usable() && !freshAt(nowMs, maxAgeMs);
    }
};

struct CollectionMeta {
    SnapshotMeta state{};
    std::uint32_t totalCount{0};
    bool truncated{false};
    bool emptyIsValid{true};
};

enum class CommandState : std::uint8_t {
    Idle, Pending, Confirmed, Rejected, Timeout, Disabled
};

struct CommandSnapshot {
    std::uint64_t commandId{0};
    CommandState state{CommandState::Idle};
    ErrorCode error{ErrorCode::None};
};

// A provider must publish complete snapshots atomically. UI code copies one
// snapshot per frame and never calls provider/platform methods while drawing.
// Collection limits are enforced by providers, not by renderers.
inline bool isTerminal(Availability state) noexcept {
    return state == Availability::Empty ||
           state == Availability::Unavailable ||
           state == Availability::SetupRequired ||
           state == Availability::Error;
}

} // namespace desknx::widgets
