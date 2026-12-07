# DeskNX widget implementation roadmap

Status: active implementation plan  
Scope: the 10 existing widget kinds and 11 proposed widget kinds (21 total)  
Target: native DeskNX NRO; this plan does not authorize changes to `main` or a release merge.

## 1. Delivery principles

1. A widget is complete only when its data source, failure modes, refresh policy, all six sizes, input actions, persistence and host tests are implemented. A tile that only renders a label is not an implemented widget.
2. Rendering consumes one copied, bounded snapshot. It must not call Horizon services, perform filesystem/network I/O, enumerate the catalogue, parse files, allocate unbounded collections or wait for a worker.
3. No synthetic telemetry. Unknown, unsupported, offline, empty and stale are different states and must remain visually distinguishable.
4. Existing layout/type codes and user configuration are persistent data. New kinds are appended, never inserted into or renumbered with existing enum values. Unknown future kinds survive a load/save cycle.
5. The single existing owner for each domain is reused. Do not fork a second battery/network/SD/audio/account service just because a widget needs the same information.
6. Every refresh and command is bounded: one in-flight request per key, finite queue capacity, timeout, cancellation, retry backoff and observable completion.
7. A new widget is opt-in until it has a real source and an honest unavailable/setup state. The launcher must still boot and draw if any optional provider fails.

## 2. Current baseline (do not overstate completion)

| Existing kind | Current source in production | Remaining implementation work |
|---|---|---|
| Clock | Local system clock | Publish a once-per-frame time snapshot; remove repeated local-time conversion from tile drawing; test 12/24-hour, date and midnight rollover. |
| Battery | Existing `SystemTelemetry` worker (PSM + HID Joy-Con) | The worker now invalidates an old value before a failed PSM retry. Add explicit timestamp/availability to the widget-facing snapshot, test resume/session loss and detach/reconnect on hardware. |
| System | `SystemTelemetry` temperatures/clocks + libnx HOS version | Atmosphère config sampling is now invoked outside drawing, throttled and retryable; show Atmosphère on the System tile. Verify SPL behavior on supported firmware and wake. |
| Recent | In-memory launch history loaded from persistent history | Publish a bounded immutable list before drawing; avoid rebuilding the list/temporary tiles per frame; test empty history, deleted titles and renamed titles. |
| Storage | Background `storageStatsThreadMain()` using `statvfs`; mutex-protected copy | Timestamped snapshot, monotonic freshness, overflow-safe capacity math and mount-generation rejection are implemented in PR #86. Verify real SD removal/reinsert and worker creation failure on hardware. |
| Calendar | System time + in-memory calendar notes | Move date conversion to a frame snapshot; define timezone/DST rollover behavior; test month boundaries, leap years, empty notes and corrupted notes. |
| Nextendo | Existing network worker + `PresenceFeed` TTL/expiry + bounded popular-title cache | 1×1 now prioritizes the total online count. Keep UNKNOWN separate from zero; test expiry, opt-out, failed refresh, unknown title IDs and no installed-title breakdown. |
| Favorites | Local favorites store + catalogue | Bounded six-entry widget cache keyed by catalogue/favorites revisions is implemented in PR #86; verify persistence/reload and deleted-title reconciliation on hardware. |
| Game Library | Local installed-title catalogue | Bounded recent/alphabetical caches keyed by catalogue, favorites and launch-history revisions are implemented in PR #86; verify rescan invalidation and game/homebrew separation. No SD scan is performed by a widget. |
| Quick Settings | Existing `SystemTelemetry` worker and bounded command queue | Render path no longer requests a service refresh. Finish command-state/timeout presentation, verify actual system state after writes and test docked Bluetooth rejection, sleep/resume and service loss. |

The existing 10 kinds are not all complete. The current PR is foundation + targeted corrections, not a declaration that all ten are finished.

## 3. Shared data and execution architecture

### 3.1 Snapshot contract

`include/desknx/WidgetSnapshot.hpp` is the shared value-only contract. A provider publishes a complete value plus:
- availability: Cold, Loading, Ready, Refreshing, Stale, Partial, Empty, Offline, Unavailable, SetupRequired or Error;
- source and typed error reason;
- monotonic update time and monotonically increasing revision;
- explicit `hasValue` so numeric zero is never confused with “not loaded”.

A valid empty collection may have `hasValue=true` and `Availability::Empty`; an empty result is not automatically an error. `Partial` means the provider has usable but incomplete data. `Stale` means the retained value may be displayed only with an age/stale indication. A future timestamp, zero timestamp or backwards monotonic clock must never be treated as fresh.

Snapshots contain copied values only. They must not carry service handles, pointers into provider memory, callbacks, credentials or SDL objects.

### 3.2 Ownership and update flow

- Horizon/system telemetry: one `SystemTelemetry` owner; no parallel `SensorService`.
- SD capacity: existing storage worker; no `statvfs` in drawing.
- Network presence: existing Nextendo worker/feed; no requests from tile rendering.
- Launch activity: launch history/play-statistics owners; no NS/PDM service calls from drawing.
- Artwork: existing icon/artwork caches and bounded request queues; no texture creation from a provider thread.
- Calendar/favorites/notes: local stores load and commit outside drawing; UI receives copied collections.
- UI update loop: pump completed provider results once, then render. A widget draw may read a frame snapshot but may not schedule synchronous work.
- Commands use IDs and Pending/Confirmed/Rejected/Timeout/Disabled outcomes. A button is not “successful” merely because it was clicked.

### 3.3 Refresh and resource policy

- Respect each widget's configured refresh interval, but apply domain minimum/maximum limits. A 5-second visual refresh must not cause a 5-second remote API poll when the service policy is 180 seconds.
- Coalesce duplicate refreshes. If a refresh is already pending, do not enqueue another.
- Apply exponential backoff with a ceiling to repeated failures; reset backoff only after a successful result or explicit retry.
- Cancel work when its widget is removed or its workspace loses relevance, unless the provider is shared by another consumer.
- Cap collection size, string length, decoded artwork size, queue length and cache memory. Truncation must be indicated in snapshot metadata.
- SDL texture creation/upload and font rasterization remain on the renderer thread and obey existing per-frame budgets.
- Suspend/resume invalidates sessions and schedules bounded service reinitialization. A stale service result must not overwrite a newer revision.
- SD removal changes the mount generation; results from an older generation are discarded.
- Use monotonic time for TTLs, not wall-clock time. Wall-clock time is only for calendar/clock display.
- Logs may contain error codes and timings, never OAuth credentials, session tokens or private account data.

## 4. Implementation waves

### Wave A — Foundation and correctness (active)

- Remove prototype/mock values from factories.
- Add snapshot metadata contract and host tests.
- Harden numeric, enum and navigation input validation.
- Make Quick Settings render read-only.
- Correct the compact Nextendo metric and keep presence unknown when its feed expires.
- Restore Atmosphère sampling for the System widget without calling SPL from drawing.
- Add sensor decoding tests and CI coverage.
- Add Network Status (P0) backed by the existing NIFM/SetSys snapshot; distinguish unavailable, unknown, checking, online, airplane and stale states.
- Add Controller Status (P1) to the existing HID poller; report player-slot style and handheld mode without adding a second polling service.
- Register all 10 existing widget kinds and both new kinds in the widget chooser/catalogue.

Exit criteria: strict host tests pass; both NRO build targets compile; no new warning is hidden by relaxed compiler flags; the production main branch remains untouched.

### Wave B — Complete existing widgets

Implement one provider/snapshot adapter for each of the ten existing kinds, with a single documented owner and tested freshness rules.

1. Clock + Calendar: one frame time sample, locale-aware formatting, timezone/DST policy, calendar-note snapshot.
2. Battery + System: typed projection of SystemTelemetry, per-field availability, timestamps, wake recovery and explicit unsupported values.
3. Storage: sample timestamp, SD generation, unavailable/error state, capacity arithmetic overflow checks and remove/reinsert recovery.
4. Recent + Playtime data source: history revision, title reconciliation, bounded result count, honest unknown playtime.
5. Favorites + Game Library: revisioned catalogue/favorites snapshots, no per-frame catalogue copies, stable sort and removal behavior.
6. Nextendo: separate total presence from installed-title breakdown, expiry and API error states, refresh coalescing.
7. Quick Settings: command lifecycle and read-back confirmation, independent availability per setting, input ownership and resume recovery.

Exit criteria: all ten kinds have meaningful content in 1×1, 2×1, 3×1, 2×2, 3×2 and 2×3; each has loading, valid-empty, stale, unavailable and error behavior where applicable; all inputs/actions are tested.

### Wave C — New P0/P1 widgets

| New kind | Owner / source | Delivery notes |
|---|---|---|
| Network Status (P0) | Existing `SystemTelemetry` + NIFM/SetSys snapshot | First production implementation and all-size renderer added in PR #86 with state/freshness/persistence tests. It deliberately shows Unknown when NIFM cannot confirm a result; hardware checks still required for captive/no-Internet and radio-off cases. |
| Controller Status (P1) | Existing `SystemTelemetry` HID poller | First production implementation added in PR #86: connected player slots, player-zero handheld context, controller styles, handheld mode, bounded nine-entry snapshots, stale/unavailable states and native 0–4 battery/charging details for battery-capable Bluetooth controllers. Wired/retro styles do not claim a battery value. Detach/reconnect and device-style mapping still need hardware validation. |
| Playtime (P1) | Existing NS/PDM play statistics + launch history cache | Distinguish queried-zero from not queried/unsupported; bounded title aggregation and monotonic cache revision. |
| Notes (P1) | Local notes store | Atomic writes, backup/recovery, size and count caps, stable IDs, UTF-8 validation and conflict-safe editor lifecycle. |
| Profile (P1) | Explicitly selected console user | Show current active user from existing user selection; no account scraping or unconsented personal-data display; safe fallback when profile image/name is unavailable. |

Exit criteria: these widgets operate without another widget being installed; all optional platform APIs fail closed; no blocking UI operations.

### Wave D — New P2 widgets

| New kind | Owner / source | Delivery notes |
|---|---|---|
| Screenshot Gallery | Album applet / existing artwork cache | Let the platform album applet own privileged access; don't recursively scan private album storage. Decode thumbnails asynchronously and cap texture memory. |
| Update Center | Release metadata + installed title metadata | Display available/current/unknown distinctly. Verify metadata integrity and compatibility; never silently install, downgrade or overwrite user data. |
| Downloads & Transfers | Bounded task registry / storage jobs | Only show tasks DeskNX actually owns or can query. Progress is indeterminate when total size is unknown; retries/cancel must have explicit outcomes. |
| Friends | User-consented authentication + Friends API | OAuth consent, short-lived tokens where possible, secure storage, revocation, strict timeouts, rate limits and data minimization. No token in snapshots or logs. |
| Music | Dedicated audio-engine ownership | Do only after focus, audio-session lifecycle, suspend/resume, decoder limits and coexistence with game audio are specified. Never imply playback exists when engine is absent. |

Exit criteria: privacy/security review, API failure tests, secure secret lifecycle where applicable, bounded network/cache resources and Switch hardware validation.

### Wave E — New P3 widget

| New kind | Owner / source | Delivery notes |
|---|---|---|
| System Alerts | Internal event bus + telemetry/task providers | Deduplicate, prioritize and expire alerts; avoid persistent noisy repeats; dismissing a message must not suppress a safety-critical system fault. |

Exit criteria: alert ownership, severity policy, dedupe key and retention are testable; event storms cannot grow memory without bound.

## 5. All-six-sizes presentation contract

The size is a content contract, not simply a larger drawing rectangle:

- 1×1: one primary metric or one clear next action. No tiny multi-row dashboard.
- 2×1: primary metric plus one high-value secondary fact.
- 3×1: primary metric plus up to two supporting facts or a short horizontal list.
- 2×2: balanced overview with up to four cells.
- 3×2: dashboard with up to six compact cells.
- 2×3: portrait detail view with a vertical hierarchy; it must not be a stretched 3×2 dashboard.

Each state (loading/empty/offline/stale/error/setup required) must preserve the same hierarchy. Text truncation must be deterministic and UTF-8 safe. Russian and English labels must be checked at actual Switch font sizes. Focus outline is separate from the widget surface fill; focused widgets must not become visually filled merely because they are selected.

The existing 6×3 workspace is unchanged. Widget resizing must continue to use the six legal model sizes and existing collision/placement rules.

## 6. Persistent format and migration rules

- Append new `Kind` values after existing values; do not reorder the enum.
- Allocate new unique, stable type codes; never reuse an old code or the existing unknown-kind fallback.
- Keep existing `W1` widget config and existing layout TSV records readable. Add a versioned `W2` only when new fields cannot safely default.
- Unknown kind codes and unknown optional fields must survive load/save without destructive normalization.
- A failed parse must retain the previous valid file/backup; never rewrite user data merely because a newer build does not understand a field.
- Schema migration must be idempotent and tested against old, current, malformed and future-version fixtures.
- New data stores use temp-write, flush/close, atomic replace and backup/recovery paths; inject failures at each step in host tests.

## 7. Failure and regression matrix

| Failure | Required behavior |
|---|---|
| Provider has not started | Loading/Unavailable; never a plausible default number. |
| Service initialization fails | Show exact unavailable state; retry with backoff; no busy loop. |
| Service session expires after sleep | Invalidate old data, reinitialize in worker, then publish a higher revision. |
| Network loss / API timeout | Keep data only as explicitly stale until TTL; after TTL show unknown/offline, never false zero. |
| SD removed during scan/write | Discard old mount-generation results; preserve last committed file and recover after remount. |
| Empty library / no notes / no favorites | Valid empty state with a useful action, not an error. |
| Partial API payload | Mark Partial and show only verified fields. |
| Out-of-range/NaN/Inf input | Reject or clamp by field contract; never propagate to layout or rendering. |
| Queue full / duplicate command | Reject visibly, coalesce refreshes and keep input responsive. |
| Renderer texture/font pressure | Defer or use existing fallback; no unbounded upload burst or worker-side SDL calls. |
| Widget deleted during async request | Cancel or discard by widget/config revision; never update a newly reused tile by stale identity. |
| Workspace switched during async request | Shared providers may finish; workspace-specific UI consumes only current revision/identity. |
| Future schema or unknown widget | Preserve unknown serialized data; do not turn it into a fabricated generic widget. |
| API auth revoked | Clear protected data from UI snapshots, expose SetupRequired/Authentication and allow revocation. |
| System/app shutdown | Stop accepting work, cancel/finish bounded jobs, join workers before destroying mutexes/services. |

## 8. Required automated and device validation

### Host/CI
- Snapshot state transition, freshness/TTL, future/zero timestamp and unsigned-underflow boundaries.
- Valid empty vs unavailable vs partial vs stale vs error.
- Per-provider parsing, clamping, overflow, cancellation, retry and revision ordering.
- All six layout sizes, bounds, collisions, long labels and Russian UTF-8.
- Old/current/future persistent config and layout fixtures, including unknown widget preservation.
- Fake clock, fake filesystem, fake API and fake service adapters; do not require a live account or external network for unit tests.
- Max workspace occupancy and max configured widgets: bounded memory, queues and render-time data preparation.
- Strict warning build for host tests and both supported native build targets.

### Nintendo Switch hardware
- Cold start with each provider unavailable and with SD absent.
- Sleep/wake after battery, system, Wi-Fi and Bluetooth services are used.
- Joy-Con disconnect/reconnect, handheld/docked and Pro Controller states.
- Network disabled, captive/no Internet, API timeout, Nextendo expiry and retry.
- SD removal/reinsert during idle and during a background operation.
- All 21 widget kinds and all six sizes, Russian/English, quick workspace switching and maximum workspace contents.
- Check 60 FPS interaction, first-open latency, frame-time spikes, memory/texture growth and shutdown worker joins.

CI success is necessary but does not replace physical Switch testing. No merge to `main` until the native build and the device matrix pass.

## 9. Current implementation boundary

Wave A and the first P0/P1 provider slices are being implemented on `implementation/widgets-wave-a-20261207` in draft PR #86, based on the widget-spec branch. Network Status and Controller Status now have production data paths, responsive renderers, catalogue entries and host test coverage, but still require clean native CI and physical Switch validation. Existing-widget collection caching and Storage freshness hardening are also included. `main` remains untouched. The PR must stay draft until code review, CI and the hardware matrix are complete. This roadmap is an execution contract, not evidence that all 21 widgets are complete.
