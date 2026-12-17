# UX Stage 4 — Library and Widget Editor touch parity

## Scope

This increment removes several hard-coded touch rectangles from the native UI and brings the Library toolbar and Widget Editor into the same geometry contract as their painted controls.

## Implemented

- Seven Library toolbar controls share one geometry definition for both painting and touch dispatch. Their visible button height is now 44 px, and the theme-specific vertical position is resolved from the selected visual theme.
- Library 3×3 card positions are shared by the renderer and touch handler. The favorite-star target is 44×44 and remains inside the card bounds.
- Widget Editor row positions, close bounds and +/- control positions are shared by paint and touch dispatch.
- The compact Widget Editor +/- buttons receive 44×44 targets inside the row. The 8 px gaps between rows no longer select a row.
- Controller key mappings and model actions are unchanged.

## Validation

- `tests/library_widget_touch_geometry_test.cpp` checks both theme toolbar layouts, all action hit targets, card bounds, favorite target containment, Widget Editor close/row/button geometry and row-gap rejection.
- The test runs in the standalone and experimental HOME CI workflows.
- A successful CI run is required before this stage is considered code-validated.
- Physical Switch validation is still required for touch ergonomics and theme-specific positioning.

## Explicit non-goals

This stage does not change library search/filter semantics, app launch behavior, widget configuration persistence, artwork loading or controller shortcuts.
