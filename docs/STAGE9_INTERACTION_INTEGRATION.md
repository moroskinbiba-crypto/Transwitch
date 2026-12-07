# Stage 9 — Interaction and integration hardening

## Baseline and safety boundary

- Base: `ux-stage-8-media-picker-overlays` at the reviewed Stage 8 head.
- Work remains isolated on `stage9/interaction-integration-hardening-20261207`.
- `main` is not modified.
- No persistence schema, launch routing, title enumeration, IPC protocol, or HOME installation behavior is changed in this increment.
- Successful host/CI checks are not a substitute for testing on a physical Switch.

## Audit finding fixed in increment 1

The controller-input ownership guard in `keyInput()` covered workspace dragging, catalogue gestures, modal lists, and Settings, but omitted the independent SteamGridDB touch tracker. A controller event arriving while a SteamGridDB pointer gesture was still active could therefore navigate the picker, apply artwork, or close the modal before the finger was released.

The SteamGridDB tracker also lacked the same top-level stale-capture cleanup used by the other pointer owners. If the picker stopped being the top input surface during an in-flight gesture, its capture could remain active longer than the owning surface.

## Implemented

- Added an SDL-independent `InputOwnership.hpp` policy with an explicit inventory of all five production gesture owners.
- Routed controller gating through that policy; SteamGridDB now suppresses controller input while its finger is captured.
- Added a shared captured-finger comparison and reject events from secondary fingers while SteamGridDB owns the pointer.
- Added stale SteamGridDB capture cleanup when the picker is no longer the top input-owning surface. This avoids orphaned ownership after an async completion or parent-surface transition.
- Added a focused host regression test and wired it into both native and experimental HOME CI workflows.

## Validation in this increment

The host test verifies each gesture owner independently, combinations of owners, restoration after release, and exclusive finger identity. The two existing CI workflows compile the same test with warnings treated as errors.

## Remaining Stage 9 audit sequence

1. Re-audit all controller dispatch branches against the current top surface and confirm every modal consumes or deliberately ignores every relevant button.
2. Re-audit all pointer handlers for exclusive finger ownership, tap-on-release semantics, stale capture cleanup, and gesture cancellation on surface changes.
3. Verify renderer composition order, SurfaceManager z-order, and input routing remain equivalent for every parent/child modal combination.
4. Add integration-level regression cases for parent restoration, focus/selection restoration, and safe cancellation.
5. Exercise cross-feature journeys: Library → Favorites → Workspace, Settings → Media Picker → Settings, Workspace Picker → Workspace, and SteamGridDB → apply/restore/cancel.
6. Review state persistence and async completion boundaries without changing deployed formats.
7. Run native and experimental CI on the final Stage 9 head. Keep physical Switch acceptance as an explicit release gate.

## Known hardware-only checks

- Long-running controller/touch use and rapid modal open/close sequences.
- Sleep/wake while a modal or async artwork operation is active.
- SD removal/reinsertion during media browsing and artwork cache operations.
- Real-device touch calibration and simultaneous controller/pointer input.
