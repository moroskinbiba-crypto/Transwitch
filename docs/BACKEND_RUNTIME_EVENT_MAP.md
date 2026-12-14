# Production Backend Runtime Event Map

Status: integration design / audit artifact. This document does **not** claim that
`BackendMachine` is wired into the production qlaunch sysmodule.

## 1. Current ownership

The live production state machine is still owned by
`projects/sSystem/source/main.cpp`:

- `BackendState` / `g_BackendState` and `TransitionTo()` are the current
  canonical state and transition logger.
- `PumpAppletMessages()` owns Horizon system-applet notifications.
- `DrainMenuCommands()` validates and consumes DeskNX IPC.
- `HandleMenuClosed()` owns the post-applet-close handoff, including holder
  teardown, queued launch execution, ECS/hbloader restoration and recovery.
- `RunMainLoop()` orders lifecycle messages, menu IPC, launch-request polling,
  application exit detection, watchdogs, menu-close detection and recovery.
- `MenuLiveness` owns the production heartbeat and Busy watchdog.
- `PendingOperationGate` serializes operations while a menu holder is alive.

The host-testable policy model in
`projects/common/source/BackendMachine.cpp` is not part of the production
sysmodule link yet. `projects/sSystem/Makefile` currently compiles only
`projects/sSystem/source/*.cpp`; merely including the common header does not
link the model or transfer state ownership.

**Do not replace `TransitionTo()` with calls to `Machine::OnEvent()` in one
mechanical pass.** Production code has Horizon-specific ownership and side
effects that are not represented by the pure model. Running both state
machines as independent owners would be worse than the current split.

## 1.1. Adapter transfer contract foundation (PR #97)

`projects/common/include/desknx/BackendAdapterContract.hpp` now defines plain,
host-testable data records for the information that must survive a Horizon
adapter boundary:

- Title ID, request ID, AccountUid low/high, launch flags and origin
  (`MenuCommand` vs `ExternalAmRequest`);
- explicit background-start eligibility, limited to external AM requests;
- bounded Homebrew NRO path and argv payload in one request;
- distinct Sleep, Reboot and Shutdown values;
- explicit Applet Holder stop status and action outcome/native result code.

The companion host test is
`tests/backend_adapter_contract_test.cpp`. It validates payload preservation,
title/user consistency, path traversal/extension/terminator checks, power-kind
separation and the holder-close commit barrier.

**This is not yet a Horizon adapter and does not change current ownership.**
The records are not linked to the qlaunch runtime, do not consume AM/IPC events,
do not execute Horizon actions and do not replace the real `PendingOperationGate`
or `MenuLiveness`. The current `BackendMachine` still lacks the full production
event and lifecycle semantics. PR #97 is a foundation for the adapter/parity
work, not a production migration.


## 2. Existing production event sources

| Production source | Existing handling | Candidate model mapping | Required side-effect boundary |
| --- | --- | --- | --- |
| `Command::MenuReady` | Validates payload and duplicate, calls `g_MenuLiveness.MarkReady()`, sets `g_MenuReady`, transitions to `MenuActive`. | `OnMenuReady(now)` | Keep IPC validation in sysmodule. Do not start a second heartbeat timer. |
| `Command::Heartbeat` | Refreshes `MenuLiveness`; may end Busy pause. | `OnHeartbeat(now)` | The production liveness controller remains the sole watchdog until a proven replacement is complete. |
| `Command::Busy` | Validates payload; `MenuLiveness.HandleBusy()` starts/ends bounded pause. | `OnBusyStart(deadline)` / `OnBusyEnd()` | Preserve existing duration validation and watchdog pause semantics. |
| `Command::LaunchTitle` | Validates title / uid / flags, starts PendingOperationGate, may background-start, otherwise stores a pending title. | `RequestLaunchTitle(titleId)` | Preserve early background launch, selected AccountUid, launch flags, and request retry semantics. The pure model currently does not carry uid or launch flags. |
| `Command::LaunchHomebrew` | Validates NUL termination, SD path, NRO and file existence; queues path/argv. | `RequestLaunchHomebrew(path)` | Keep path/file validation in sysmodule. Preserve argv and ECS/hbloader lifecycle; current model stores only a path. |
| `Command::ReturnToGame` | Queues return request via PendingOperationGate. | `RequestReturnToGame()` | Execute only after menu holder has closed successfully. |
| `Command::CloseApp` | Queues close request. | `RequestCloseApp()` | Preserve app termination policy (soft then hard timeout) and failure recovery. |
| `Command::PowerAction` | Queues Sleep/Reboot/Shutdown. | `PowerRequested` only for a true sleep transition | Reboot/shutdown are not equivalent to Sleep; keep the explicit power-kind branch. |
| HOME system-applet message | `OpenMenuForHomePress()` branches for hbloader, visible menu and game foreground. | `HomeShort` | Keep `StopMenuSafely`, operation cancellation, focus arbitration and title-holder ownership in sysmodule. |
| Sleep/power notifications | `HandleSleepMessage()`; transitions to Sleeping and stops menu where possible. | `PowerRequested` | Model cannot replace menu-stop result handling or sleep-start-failure recovery. |
| Finished sleep | Rejects stale wake unless state is Sleeping; calls `DecideSleepWakeRecovery()` using live holder and app state. | `SleepFinished` | Keep the richer recovery policy until the model has equivalent observable inputs and transition tests. |
| SD-card removed | Cancels pending operation, marks degraded, notifies live menu, stops it safely and restores hbloader Album override when needed. | `SdRemoved` | Filesystem may already be gone. Notify-before-stop ordering and ECS restoration remain production responsibilities. |
| Menu holder exits | Main loop observes `la::g_MenuRunning && !la::IsMenuAlive()`, then calls `HandleMenuClosed()`. | `MenuClosed` | Do not emit before holder state is confirmed and the safe stop/join path has succeeded. |
| Application exits | Main loop polls `app::Update()`, notifies live menu and transitions according to menu / hbloader state. | `AppExited` | Preserve captured exit title ID and IPC notification; do not treat an app exit as a menu close. |
| Ready timeout / heartbeat timeout | Production watchdog uses `MenuLiveness`, stops applet, cancels pending op, tries fallback slot or recovery wait. | `MenuReadyTimeout` / `HeartbeatTimeout` | Exactly one watchdog owner; Busy pause and holder-liveness semantics must be equivalent first. |
| Periodic loop | Retry services, unregister ECS, poll app and recover slots. | `Tick` | Keep hardware/service work in the sysmodule adapter; the policy model stays side-effect-free. |

## 3. Material contract gaps before integration

1. **State representation differs.** Production distinguishes `HomebrewStarting`
   from `HomebrewRunning`; the host model currently uses `MenuState::Hb` plus
   a running flag. The mapping must preserve both startup watchdog and NRO
   hand-off.
2. **The model lacks launch metadata.** Production carries AccountUid, launch
   flags and Homebrew argv. Do not silently drop these when adopting the model.
3. **Menu close is a transaction boundary.** Production must confirm the
   applet holder is dead, stop/join it safely, release the pending-operation
   gate, then execute launch / return / close / power priority. A generic
   `MenuClosed` callback cannot perform these steps itself.
4. **Watchdog ownership must be singular.** `MenuLiveness` currently owns
   heartbeat deadline and Busy extension. Enabling `Machine::needsHeartbeatTimer()`
   at the same time would create competing watchdogs and false restarts.
5. **Sleep recovery is richer in production.** Wake behaviour depends on
   whether the menu was open, whether its holder survived, whether a title was
   running before sleep and the state observed after wake.
6. **SD removal is ordered teardown, not only a boolean state change.** A
   notification is attempted before stopping the applet; if it is hbloader,
   ECS/Album registration restoration is required.
7. **External application-launch requests are a separate source.** AM launch
   requests may be background-started behind a live menu or queued while the
   applet closes. They need a distinct adapter event and must not overwrite
   an explicit in-menu request.
8. **Operation-gate semantics are not in the model.** PendingOperationGate
   guards accepted menu commands until close/cancellation. Its begin/release/
   cancel lifecycle must be mapped atomically with the model's deferred intent.

## 4. Safe integration sequence

### Runtime A — freeze the adapter contract

- Add a small sysmodule-only adapter which owns one `Machine` instance and
  translates already-validated observations into model inputs.
- Keep all libnx/Atmosphère calls, ECS operations, applet-holder operations,
  IPC reads/writes, account resolution and filesystem calls outside the model.
- Define explicit result translation for every `ActionKind`; unknown or
  impossible actions must log and fail closed, not be silently ignored.
- Extend the model for missing title metadata, Homebrew argv, external launch
  requests, sleep-recovery observations and holder-stop outcomes before using
  it as canonical state.

### Runtime B — establish parity tests

- For each row in section 2, add a mapping test using the same ordered event
  sequence and expected actions/state.
- Add adversarial sequences: duplicate and delayed messages, menu holder still
  alive, holder stop failure, app exits while a title/homebrew request is
  queued, HOME during launch, SD removal during hbloader, sleep request failure,
  stale wake, Busy overlapping a queued heartbeat timeout, and external
  launch while an in-menu operation is pending.
- Verify that pending-operation gate release occurs once on close, cancellation,
  timeout, SD removal and failed stop.
- Require the host model to pass with `-Wall -Wextra -Werror`.

### Runtime C — switch canonical ownership only after parity

- Link the common implementation explicitly in `projects/sSystem/Makefile`
  only when its API is fully used by the adapter.
- Replace direct state writes through one controlled migration; never keep
  `g_BackendState` and `Machine` as independently mutable state owners.
- Preserve the current production close/teardown sequence and make adapter
  actions return explicit success/failure results.
- Keep feature flag / rollback path until the qlaunch build and test matrix
  is green.

### Runtime D — hardware acceptance

Test on the target Atmosphère/libnx pair and a physical Switch:
- HOME open/dismiss with no title and with a suspended title;
- title launch with selected/default user and failed launch;
- Homebrew launch, normal NRO exit, HOME interruption and SD removal;
- duplicate, delayed and stale IPC notifications;
- Busy pauses and heartbeat loss;
- sleep success, refusal, wake with surviving/dead menu holder;
- app exit while menu remains visible;
- qlaunch fallback slot exhaustion, recovery chord and emergency rollback.

Record firmware, Atmosphère/libnx commit IDs, SD format, installed package
manifest, daemon logs and outcomes for every case.

## 5. Acceptance rule

Until Runtime A–D are complete, `BackendMachine` is a host-tested policy
component, **not** the production qlaunch backend. The existing production
sysmodule remains authoritative. No production integration or Switch runtime
success is claimed by this document.
