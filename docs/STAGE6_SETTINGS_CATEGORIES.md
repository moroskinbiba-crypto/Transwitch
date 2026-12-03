# UX Stage 6 — Categorized Settings

## Scope

Replace the flat 19-row Settings list with the four categories specified in the UX requirements while preserving the existing setting IDs, actions and persistence format. Add a safe, scoped confirmation for Reset Appearance.

## Category structure

| Category | Existing setting IDs |
|---|---|
| Appearance | 0, 1, 2, 3, 4, 12, 14, 15, 16, 17, 18 |
| Workspaces | 6, 7, 8, 19 (non-persisted current-workspace shortcut) |
| Library & Artwork | 5, 9 |
| System | 11, 13, 10 |

All 19 existing setting IDs are retained and appear exactly once. ID 19 is an in-memory navigation shortcut, not a persisted setting: it displays the active workspace name and opens that workspace's existing personalization screen. Fixed header/dock styles remain informational because the active theme owns them. Surface opacity is read-only under Windows 98 and adjustable only under SOCOMA.

## Navigation

- Controller L/R changes category; D-pad Up/Down changes the selected row; Left/Right adjusts values; A opens/activates; B closes.
- Touch tabs change category. Row interaction uses one-finger ownership, touch swipe scrolls the active category, and row actions are delayed until finger-up so a drag cannot accidentally open a picker.
- The active category, selected setting and local scroll offset are retained when Settings is closed and reopened.
- Workspaces includes the active workspace name and a direct row into its existing personal-settings screen; Back/Done returns to Settings with the same category and row selected. Workspace Management still retains rename/delete and other workspace actions.
- Media Picker and Runtime Diagnostics are presented above Settings; returning from those child screens returns to the same category and selection. Library and Workspace Management replace Settings because of their existing screen paint order.

## Reset Appearance safety

Reset Appearance now opens a confirmation dialog. Cancel receives the initial controller focus. The dialog states the exact scope: wallpaper, font, icon pack, theme, accent, icon style, header/dock appearance, opacity, selection effect and motion settings are reset. Workspace definitions and layout, installed content, launch history, favorites and user files are not changed.

When a custom font is still loading, the reset leaves that in-flight operation alone and reports that the user should repeat the font reset after it completes. It does not silently clear the saved font path while the active renderer is still applying it.

## Regression tests

`tests/settings_categories_layout_test.cpp` validates:
- exhaustive one-to-one mapping of all 19 existing setting IDs plus the non-persisted current-workspace shortcut;
- category item counts and tab geometry;
- row, scroll viewport and 44×44 carousel target geometry;
- carousel availability per theme;
- reset confirmation button bounds.

The test runs in standalone DeskNX and experimental HOME backend workflows.

## Guardrails

- No changes to persistence formats, theme count, workspace model, launch behavior, IPC or system backend.
- Existing `LauncherSettingsLayout` remains for compatibility with the earlier Stage 3 geometry tests; production Settings uses `SettingsCategoryLayout`.
- Physical Switch validation is still required for touch and controller ergonomics.
