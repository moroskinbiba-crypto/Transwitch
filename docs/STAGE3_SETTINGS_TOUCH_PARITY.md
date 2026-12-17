# UX Stage 3 — Launcher Settings touch parity

## Scope

This increment addresses a concrete input-parity gap in the 19-row Launcher Settings screen. Controller Left/Right could move values in both directions, while touch users could only advance a value by tapping its row.

## Implemented

- A shared pure geometry contract in `include/desknx/VisualContracts.hpp` defines the eight visible row positions, row-to-index mapping, value text limit and previous/next controls.
- Adjustable settings display previous/next buttons: theme, accent colour, icon style, SOCOMA surface opacity, selection style and motion mode.
- Each painted 36×36 button has a 44×44 touch target. The two targets remain separated horizontally and have a 3 px vertical gap between adjacent settings rows.
- Controller Left/Right and touch arrows share `adjustAppSettingsRow`; there is no separate touch-only settings mutation path.
- Tapping the rest of an adjustable row retains the existing one-step-forward behavior.
- Read-only theme-owned chrome rows do not show carousel arrows. Surface opacity is adjustable only under SOCOMA.

## Validation

- `tests/settings_layout_test.cpp` covers row lookup, scrolling offsets, bounds, hit-target dimensions and non-overlap, plus theme-dependent carousel availability.
- The new test is registered in the standalone build workflow and the experimental HOME backend workflow.
- CI build and host-test results are required before the stage is considered code-validated.
- Physical Switch validation is still required for touch ergonomics, font glyph appearance, and controller/touch parity.

## Explicit non-goals

This stage does not reorganize Settings into category tabs, change controller mappings, alter settings persistence formats, or modify any game launch, workspace, catalogue or HOME backend behavior.
