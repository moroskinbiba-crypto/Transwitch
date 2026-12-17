> **HISTORICAL UX STAGE:** The modal-list modes in this snapshot include the retired Nextendo surface. That route, renderer and hit targets were removed in PR #96; only current handlers/surfaces in `source/main.cpp` and `SurfaceManager` are authoritative.

# Stage 9 — Interaction and integration hardening

## Baseline and safety boundary

- Base: `ux-stage-8-media-picker-overlays`.
- Work is isolated on `stage9/interaction-integration-hardening-20261207`.
- `main` remains untouched.
- No persistence schema, launch routing, title enumeration, IPC protocol, or HOME installation behavior is changed in this stage.
- CI is not a substitute for testing on a physical Switch.

## Increment 1 — shared input ownership

The controller-input ownership guard previously covered workspace dragging, catalogue gestures, modal lists, and Settings, but omitted the independent SteamGridDB touch tracker. A controller event could therefore mutate the artwork picker while its pointer gesture was still active.

The SteamGridDB capture also lacked stale-owner cleanup after the picker stopped being the top input surface.

Implemented:
- SDL-independent `InputOwnership.hpp` policy with an explicit inventory of all five production gesture owners.
- Controller input is now suppressed during SteamGridDB touch gestures too.
- Secondary-finger events are rejected while SteamGridDB owns the pointer.
- Orphaned SteamGridDB captures are cleared when the picker is no longer topmost.
- Added a host regression test wired into both CI workflows.

## Increment 2 — modal geometry and stale capture

The interaction audit found two additional consistency gaps:
- A Library card gesture could remain marked active after the Library stopped being the top surface; the old release path required the Library to remain topmost and could leave controller input blocked.
- Power Menu, Diagnostics, User Picker and Quick Settings still used independent hard-coded paint and touch rectangles. Several Back/Execute controls were shorter than the 44 px target used by the newer surfaces.

Implemented:
- Library touch capture is cancelled when its owning surface is no longer topmost; the stale double-tap candidate is cleared with it.
- Added shared layout contracts for Power Menu, Runtime Diagnostics, User Picker and Quick Settings.
- Rendering and touch dispatch now use the same rectangles for these surfaces.
- Power Menu Back/Execute and User Picker/Quick Settings Back targets are at least 44 px high.
- Quick Settings brightness uses a dedicated enlarged slider target; tapping elsewhere in the row no longer jumps the brightness to an endpoint.
- Added layout regression tests to both native and experimental HOME CI workflows.

## Remaining Stage 9 audit sequence

1. Re-audit all controller dispatch branches against the current top surface and confirm every modal consumes or deliberately ignores every relevant button.
2. Re-audit all pointer handlers for exclusive finger ownership, tap-on-release semantics, stale capture cleanup, and gesture cancellation on surface changes.
3. Verify renderer composition order, SurfaceManager z-order, and input routing remain equivalent for every parent/child modal combination.
4. Add integration-level regression cases for parent restoration, focus/selection restoration, and safe cancellation.
5. Exercise cross-feature journeys: Library → Favorites → Workspace, Settings → Media Picker → Settings, Workspace Picker → Workspace, and SteamGridDB → apply/restore/cancel.
6. Review state persistence and async completion boundaries without changing deployed formats.
7. Run native and experimental CI on the final Stage 9 head. Keep physical Switch acceptance as an explicit release gate.

## Hardware-only checks

- Long-running controller/touch use and rapid modal open/close sequences.
- Sleep/wake while a modal or async artwork operation is active.
- SD removal/reinsertion during media browsing and artwork cache operations.
- Real-device touch calibration and simultaneous controller/pointer input.


## Increment 3 — lifecycle-bound pointer capture

The earlier fixes covered the independent Library and SteamGridDB captures. A second pass found that Settings and the shared modal-list tracker also relied on receiving the matching finger-up event to release ownership. If their owning surface disappeared first, those flags could remain set and suppress controller input indefinitely.

Implemented:
- The Settings capture is cleared when Launcher Settings stops being the top input surface.
- The shared modal-list capture resolves its owning surface from its mode (Recent, Favorites, Workspace Picker, Media Picker or Nextendo) and is cleared if that exact surface is no longer topmost.
- Capture cleanup resets the associated finger id, movement state and mode, not only the active flag.
- Added a reusable stale-capture predicate and host tests.

The workspace drag capture remains governed by the existing drag/drop lifecycle. It is not force-cleared on an arbitrary surface transition because a partially applied tile move must not be silently discarded or leave the workspace model and persisted layout out of sync.


## Increment 4 — surface inventory and stack safety

The production surface list currently contains 20 IDs and the fixed SurfaceManager array also had capacity 20. Although the current inventory fits, adding one more surface without updating that constant could make a visible modal fail to register; callers intentionally ignore individual `push` return values because the inventory is expected to fit.

Implemented:
- Added a `SurfaceId::Count` sentinel.
- Derived the fixed stack capacity from the declared surface count, so the inventory and storage cannot drift apart.
- Rejected the Count sentinel and malformed enum values before they can enter the stack or take focus.
- Strengthened the existing stack regression test.
- Corrected the Power Menu geometry test so it asserts actual rectangle separation rather than only non-containment.


## Increment 5 — focus/background lifecycle

Pointer-release events are not guaranteed to arrive across every application focus or background transition. A lost release could leave a gesture owner active even while the screen was visible again. A tile drag is special: the model may already have moved the tile before the release arrives, so simply clearing flags could leave the current layout unsaved.

Implemented:
- On SDL window focus loss or app background entry, all pointer captures are retired before normal input resumes.
- If a touch-driven tile drag has already changed the layout, its current valid placement is committed through the existing save path; it is not silently reverted.
- Catalogue double-tap and workspace dock double-tap candidates are cleared so a tap before suspension cannot combine with one after resume.
- Held analog-stick navigation/repeat timing is reset against the currently held stick state, avoiding a synthetic navigation burst when the app returns.
- Controller-driven drag state is not modified by a pointer focus-loss event.

This lifecycle path is covered by the native compile and the same host input-ownership tests; target sleep/wake remains a physical-device acceptance check.


## Increment 6 — parent/child navigation regression

The surface inventory audit confirmed that all production surfaces participate in the same declared push/render order and that each blocking surface has controller and touch routing. The remaining weak point was regression depth for nested parent/child restoration: the existing stack test covered a couple of cases but not the common Settings and artwork-picker journeys.

Implemented:
- Expanded SurfaceManager host coverage for Settings → Media Picker → Settings.
- Added Settings → Diagnostics → Settings.
- Added Workspace Settings → Media Picker → Workspace Settings.
- Added a standalone desktop → SteamGridDB → desktop dismissal case.
- Added the SurfaceManager regression executable to the experimental HOME CI workflow. The native workflow already executes it.


## Increment 7 — primary launcher hit-target unification

A final pass over the remaining raw coordinate checks found a stale second Empty Desktop hit path. Its coordinates did not match the currently rendered Empty Desktop buttons and it could still open the Library from the gap between the visible buttons. The persistent header and Library selected-item action row also used touch rectangles separate from their painted controls. The tile-to-dock drag path duplicated tab arithmetic instead of using the dock layout.

Implemented:
- Added shared contracts for the persistent header, Empty Desktop and Library detail actions.
- Header drawing and touch routing now resolve from the same tool/profile/button layout, while the full header band consumes unused taps instead of forwarding them to the workspace below.
- Empty Desktop visible actions and touch actions share exact bounds; removed the stale fallback rectangles.
- Library detail Add/Favorite/Edit/Name/Cover controls share visible bounds and enlarged, disjoint hit targets. Hidden controls are no longer actionable when the selection is not a game or the current edit mode does not display them.
- Workspace dock tile-drag switching uses one theme-aware tab target contract.
- Added regression coverage for button size, visible/target containment, gaps, action eligibility and all three dock styles.


## Increment 8 — compile regression correction

The first CI run after centralizing the primary launcher geometry caught a simple but real enum-qualifier error in the Controller Support header action. The action now refers to the declared `LauncherHeaderAction` enum. This was corrected before the stage can advance; the next CI run must verify both build paths on this corrected head.


## Increment 9 — exclusive multi-touch arbitration

A further review found the older workspace-tile and Library touch handlers did not reject a second finger. In those paths a secondary finger could generate motion or finger-up that moved/dropped the first finger's tile or ended a Library gesture. Settings, modal lists and SteamGridDB had local ownership checks, but they were duplicated and easy to forget for future surfaces.

Implemented:
- Added a reusable `FingerCapture` descriptor and one SDL-independent `fingerEventAllowed` arbiter.
- Every finger down/motion/up is checked against all active gesture captures before any screen handler runs.
- The arbiter covers workspace drag/tap, Library selection, modal lists, Settings and SteamGridDB.
- The older local per-surface checks were removed so there is one authoritative policy.
- Tests cover inactive captures, a single owner, multiple same-owner captures, and inconsistent simultaneous owners. Inconsistent capture states fail closed.


## Increment 10 — global pointer ownership

The previous central arbiter correctly protected gestures with explicit state, but immediate tap actions (such as Back, toolbar actions and simple modal buttons) did not always create such a state. A second finger could therefore act on another control before the first finger's release.

Implemented:
- The first `SDL_FINGERDOWN` owns the global UI pointer until its matching `SDL_FINGERUP`.
- All other finger-down/motion/up events are ignored while another finger owns the pointer.
- The owner is released on matching finger-up and on focus/background transitions.
- Per-surface gesture ownership remains in place as a defensive check for long-running gestures and stale state.


## Increment 11 — dock render-count compile correction

The primary header refactor removed several legacy constants, but the workspace dock painter still referenced the local `VisibleDeskTabs` name. The compiler caught the stale use. The name is now restored as an alias of `WorkspaceDockLayout::VisibleTabCount`, so there is still only one authoritative value.


## Increment 12 — controller and global pointer lockstep

The global pointer owner introduced in increment 10 protected touch against other fingers, but direct one-tap actions such as Back and header shortcuts do not create a screen-local tracker. A controller event could still arrive between their finger-down and finger-up unless the controller guard also observed the global owner.

Implemented:
- The shared controller ownership model now includes the global pointer owner.
- Controller input is blocked during every touch contact, including immediate actions without a local gesture tracker.
- Added a dedicated regression assertion for the global-pointer-only state.


## Increment 13 — tested pointer-capture state machine

To avoid leaving the global pointer owner as a loosely-coupled boolean/ID pair, the state is now an SDL-independent `ExclusivePointerCapture` type. Its API owns the entire lifecycle: first finger claims, only the matching finger may continue, only the matching finger may release, and focus loss cancels the capture. This state machine is directly covered by host tests.


## Increment 14 — synchronous applet interruption

The focus/background event handler covers normal SDL lifecycle notifications, but libnx software-keyboard, Gallery and Controller Support applets take the foreground synchronously. A transition like this must not rely solely on receiving an SDL focus event: the applet may return to the launcher before SDL has delivered a corresponding pointer release.

Implemented:
- The shared touch-capture cleanup is now called immediately after `swkbdShow` returns, including both native and system-applet wrappers.
- Controller Support and Album/Gallery applet return paths also retire any pointer ownership and double-tap state.
- This is safe for both controller- and touch-initiated applets and ensures the first deliberate input after return starts a fresh gesture.
