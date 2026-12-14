#pragma once

// Host-testable data contract for the Horizon/qlaunch adapter.
// This file deliberately owns no runtime state, service handles, IPC reads,
// applet holders, watchdogs or filesystem operations. It defines the payloads
// that must survive translation between production Horizon observations and
// the pure BackendMachine policy model.

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace desknx::backend::contract {

constexpr std::uint32_t Version = 1;
constexpr std::size_t MaxHomebrewPath = 512;
constexpr std::size_t MaxHomebrewArgv = 512;

struct UserIdentity {
    std::uint64_t low{0};
    std::uint64_t high{0};

    constexpr bool empty() const noexcept {
        return low == 0 && high == 0;
    }
};

enum class LaunchOrigin : std::uint8_t {
    MenuCommand = 0,
    ExternalAmRequest = 1,
};

enum class PowerAction : std::uint8_t {
    Sleep = 0,
    Reboot = 1,
    Shutdown = 2,
};

enum class DeferredOperation : std::uint8_t {
    None = 0,
    LaunchTitle,
    LaunchHomebrew,
    ReturnToGame,
    CloseApp,
    PowerAction,
};

// One request envelope keeps launch origin and identity metadata attached to
// the title ID. A title chosen inside DeskNX and an external AM request are
// different intents even when they target the same title.
struct TitleLaunchRequest {
    std::uint64_t request_id{0};
    std::uint64_t title_id{0};
    std::uint64_t launch_flags{0};
    UserIdentity user{};
    LaunchOrigin origin{LaunchOrigin::MenuCommand};
    bool has_user{false};
    bool allow_background_start{false};
};

struct HomebrewLaunchRequest {
    std::uint64_t request_id{0};
    char path[MaxHomebrewPath]{};
    char argv[MaxHomebrewArgv]{};
};

struct PendingRequest {
    DeferredOperation operation{DeferredOperation::None};
    TitleLaunchRequest title{};
    HomebrewLaunchRequest homebrew{};
    PowerAction power{PowerAction::Sleep};
};

enum class HolderStopStatus : std::uint8_t {
    NotAttempted = 0,
    Closed,
    StillAlive,
    Failed,
};

struct HolderStopResult {
    HolderStopStatus status{HolderStopStatus::NotAttempted};
    std::uint32_t native_result{0};
};

// A deferred title/Homebrew/return/close/power side effect may run only after
// Horizon confirms that the HOME applet holder is closed. A failed stop is
// not equivalent to a close, even if an error code happens to be zero.
constexpr bool MayCommitAfterHolderStop(const HolderStopResult& result) noexcept {
    return result.status == HolderStopStatus::Closed;
}

enum class GateReleaseReason : std::uint8_t {
    MenuClosed = 0,
    Cancelled,
    Rejected,
    TimedOut,
    SdRemoved,
    SleepStarted,
    StopFailed,
};

constexpr bool IsTerminalGateRelease(GateReleaseReason reason) noexcept {
    switch (reason) {
        case GateReleaseReason::MenuClosed:
        case GateReleaseReason::Cancelled:
        case GateReleaseReason::Rejected:
        case GateReleaseReason::TimedOut:
        case GateReleaseReason::SdRemoved:
        case GateReleaseReason::SleepStarted:
        case GateReleaseReason::StopFailed:
            return true;
        default:
            return false;
    }
}

enum class ActionId : std::uint8_t {
    StopMenu = 0,
    LaunchTitle,
    LaunchHomebrew,
    FocusGame,
    TerminateApp,
    Sleep,
    Reboot,
    Shutdown,
    RegisterEcs,
    UnregisterEcs,
};

enum class ActionOutcome : std::uint8_t {
    NotAttempted = 0,
    Succeeded,
    Rejected,
    Failed,
    TimedOut,
};

struct ActionExecutionResult {
    ActionId action{ActionId::StopMenu};
    ActionOutcome outcome{ActionOutcome::NotAttempted};
    std::uint32_t native_result{0};
};

constexpr bool Succeeded(const ActionExecutionResult& result) noexcept {
    return result.outcome == ActionOutcome::Succeeded;
}

constexpr bool IsValidLaunchOrigin(LaunchOrigin origin) noexcept {
    return origin == LaunchOrigin::MenuCommand ||
           origin == LaunchOrigin::ExternalAmRequest;
}

constexpr bool IsValidPowerAction(PowerAction action) noexcept {
    return action == PowerAction::Sleep ||
           action == PowerAction::Reboot ||
           action == PowerAction::Shutdown;
}

constexpr bool IsValidTitleLaunch(const TitleLaunchRequest& request) noexcept {
    if (request.title_id == 0 || !IsValidLaunchOrigin(request.origin))
        return false;
    if (request.has_user == request.user.empty())
        return false;
    // The production qlaunch backend may background-start only an external
    // request. An in-menu command must wait for the confirmed close barrier.
    if (request.allow_background_start &&
        request.origin != LaunchOrigin::ExternalAmRequest)
        return false;
    return true;
}

inline std::size_t BoundedLength(const char* value, std::size_t capacity) noexcept {
    if (value == nullptr) return capacity;
    std::size_t length = 0;
    while (length < capacity && value[length] != '\0') ++length;
    return length;
}

inline bool IsSafeHomebrewPath(const char* path) noexcept {
    if (path == nullptr) return false;
    const std::size_t length = BoundedLength(path, MaxHomebrewPath);
    if (length < 11 || length >= MaxHomebrewPath) return false;
    if (std::memcmp(path, "sdmc:/", 6) != 0) return false;

    for (std::size_t i = 0; i + 1 < length; ++i) {
        if (path[i] == '.' && path[i + 1] == '.') return false;
    }

    const char* extension = path + length - 4;
    const auto lower = [](char value) constexpr {
        return value >= 'A' && value <= 'Z'
            ? static_cast<char>(value + ('a' - 'A')) : value;
    };
    return extension[0] == '.' &&
           lower(extension[1]) == 'n' &&
           lower(extension[2]) == 'r' &&
           lower(extension[3]) == 'o';
}

inline bool IsValidHomebrewLaunch(const HomebrewLaunchRequest& request) noexcept {
    const std::size_t path_length = BoundedLength(request.path, sizeof(request.path));
    const std::size_t argv_length = BoundedLength(request.argv, sizeof(request.argv));
    return path_length < sizeof(request.path) &&
           argv_length < sizeof(request.argv) &&
           IsSafeHomebrewPath(request.path);
}

static_assert(std::is_standard_layout<TitleLaunchRequest>::value,
              "adapter request must remain a plain transfer record");
static_assert(std::is_trivially_copyable<TitleLaunchRequest>::value,
              "adapter request must remain trivially copyable");
static_assert(std::is_standard_layout<HomebrewLaunchRequest>::value,
              "Homebrew payload must remain a plain transfer record");
static_assert(std::is_trivially_copyable<HomebrewLaunchRequest>::value,
              "Homebrew payload must remain trivially copyable");
static_assert(sizeof(HomebrewLaunchRequest::path) == MaxHomebrewPath);
static_assert(sizeof(HomebrewLaunchRequest::argv) == MaxHomebrewArgv);

} // namespace desknx::backend::contract
