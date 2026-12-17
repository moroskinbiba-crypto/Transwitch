# UX Stage 7 — Workspace navigation and customization

## Scope

Completes workspace modal navigation without changing persistence formats, the
fixed 6×3 tile grid, the 12-workspace model, tile placement, launch routing or
system IPC.

## Interaction

- Workspace menu has one action enum and shared geometry for drawing,
  controller input and touch.
- The unavailable “Move tile” option leaves the menu open and explains why.
- Workspace Picker shows eight 44 px rows with a 48 px step, scrolls across all
  twelve workspaces, and defers touch activation until finger-up. A swipe only
  scrolls and changes selection.
- Appearance value rows have shared 44×44 left/right hit targets.
- Reset is scoped to the current workspace and protected by a confirmation;
  it leaves global theme/font settings and media files untouched.
- Workspace deletion starts with Cancel selected; A only deletes when Delete
  is explicitly focused, and B always cancels.

## Localization and validation

Workspace menu, picker, customization and confirmations have RU/EN copy.
Host tests cover geometry, row gaps, picker offsets, hit sizes, default focus,
and SurfaceManager child-modal ownership. Physical Switch verification is
separate from CI.
