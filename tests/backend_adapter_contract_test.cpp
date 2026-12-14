#include <desknx/BackendAdapterContract.hpp>

#include <cassert>
#include <cstdio>
#include <cstring>

using namespace desknx::backend::contract;

int main() {
    // The selected account identity and launch flags survive the adapter
    // boundary; a missing UID is explicit rather than an implicit zero user.
    TitleLaunchRequest selected{};
    selected.request_id = 17;
    selected.title_id = 0x0100000000001000ULL;
    selected.launch_flags = 0xA5ULL;
    selected.user = {0x1122334455667788ULL, 0x8877665544332211ULL};
    selected.has_user = true;
    selected.origin = LaunchOrigin::MenuCommand;
    assert(IsValidTitleLaunch(selected));
    assert(selected.request_id == 17);
    assert(selected.launch_flags == 0xA5ULL);
    assert(selected.user.low == 0x1122334455667788ULL);
    assert(selected.user.high == 0x8877665544332211ULL);

    TitleLaunchRequest no_user{};
    no_user.title_id = 0x0100000000002000ULL;
    no_user.origin = LaunchOrigin::MenuCommand;
    assert(IsValidTitleLaunch(no_user));

    TitleLaunchRequest external{};
    external.request_id = 91;
    external.title_id = 0x0100000000003000ULL;
    external.user = {1, 0};
    external.has_user = true;
    external.origin = LaunchOrigin::ExternalAmRequest;
    external.allow_background_start = true;
    assert(IsValidTitleLaunch(external));
    external.allow_background_start = false;
    assert(IsValidTitleLaunch(external));

    TitleLaunchRequest invalid_title = no_user;
    invalid_title.title_id = 0;
    assert(!IsValidTitleLaunch(invalid_title));
    TitleLaunchRequest invalid_uid = selected;
    invalid_uid.has_user = false;
    assert(!IsValidTitleLaunch(invalid_uid));
    TitleLaunchRequest invalid_background = selected;
    invalid_background.allow_background_start = true;
    assert(!IsValidTitleLaunch(invalid_background));

    // Homebrew path and argv are a single bounded request. The adapter must
    // not silently drop argv or reuse a path from another request.
    HomebrewLaunchRequest homebrew{};
    homebrew.request_id = 22;
    std::strcpy(homebrew.path, "sdmc:/switch/tools/example.nro");
    std::strcpy(homebrew.argv, "--profile default --safe");
    assert(IsValidHomebrewLaunch(homebrew));
    assert(std::strcmp(homebrew.path, "sdmc:/switch/tools/example.nro") == 0);
    assert(std::strcmp(homebrew.argv, "--profile default --safe") == 0);

    HomebrewLaunchRequest traversal{};
    std::strcpy(traversal.path, "sdmc:/switch/../payload.nro");
    assert(!IsValidHomebrewLaunch(traversal));
    HomebrewLaunchRequest wrong_extension{};
    std::strcpy(wrong_extension.path, "sdmc:/switch/payload.elf");
    assert(!IsValidHomebrewLaunch(wrong_extension));
    HomebrewLaunchRequest wrong_root{};
    std::strcpy(wrong_root.path, "romfs:/switch/payload.nro");
    assert(!IsValidHomebrewLaunch(wrong_root));

    HomebrewLaunchRequest unterminated{};
    std::memset(unterminated.path, 'a', sizeof(unterminated.path));
    unterminated.path[0] = 's';
    assert(!IsValidHomebrewLaunch(unterminated));

    // Power actions are distinct commands, not aliases for Sleep.
    assert(IsValidPowerAction(PowerAction::Sleep));
    assert(IsValidPowerAction(PowerAction::Reboot));
    assert(IsValidPowerAction(PowerAction::Shutdown));
    assert(!IsValidPowerAction(static_cast<PowerAction>(99)));

    // Deferred operations are committed only after confirmed holder closure.
    HolderStopResult stopped{HolderStopStatus::Closed, 0};
    HolderStopResult still_alive{HolderStopStatus::StillAlive, 0};
    HolderStopResult failed{HolderStopStatus::Failed, 0x1234};
    assert(MayCommitAfterHolderStop(stopped));
    assert(!MayCommitAfterHolderStop(still_alive));
    assert(!MayCommitAfterHolderStop(failed));

    // Terminal cleanup reasons are enumerated so each path can release the
    // pending-operation gate exactly once without running deferred side effects.
    assert(IsTerminalGateRelease(GateReleaseReason::MenuClosed));
    assert(IsTerminalGateRelease(GateReleaseReason::Cancelled));
    assert(IsTerminalGateRelease(GateReleaseReason::Rejected));
    assert(IsTerminalGateRelease(GateReleaseReason::TimedOut));
    assert(IsTerminalGateRelease(GateReleaseReason::SdRemoved));
    assert(IsTerminalGateRelease(GateReleaseReason::SleepStarted));
    assert(IsTerminalGateRelease(GateReleaseReason::StopFailed));

    ActionExecutionResult success{ActionId::LaunchHomebrew, ActionOutcome::Succeeded, 0};
    ActionExecutionResult reject{ActionId::LaunchHomebrew, ActionOutcome::Rejected, 0x2345};
    ActionExecutionResult timeout{ActionId::StopMenu, ActionOutcome::TimedOut, 0x3456};
    assert(Succeeded(success));
    assert(!Succeeded(reject));
    assert(!Succeeded(timeout));
    assert(reject.native_result == 0x2345);
    assert(timeout.native_result == 0x3456);

    std::puts("backend_adapter_contract_test: ok");
    return 0;
}
