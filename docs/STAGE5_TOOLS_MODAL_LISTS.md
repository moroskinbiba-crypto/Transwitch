> **HISTORICAL UX STAGE:** This snapshot predates removal of the Nextendo surface. Any Nextendo dialog/list mentions below describe an obsolete implementation and are not current UI requirements. Current modal contracts live in the global UX spec and current source.

# UX Stage 5 — Tools navigation and modal list parity

## Scope

This increment follows the DeskNX UX specification: it closes known interaction defects in Tools, Recent and Favorites before proceeding to the next screen family. The 6×3 desktop, catalogue model, launch routing and persistence formats are unchanged.

## Implemented

- Expanded Tools from six to eight real destinations in a 4×2 layout: Library, Recent, Power, Arrange Mode, Widgets, Quick Settings, Favorites and Runtime Diagnostics.
- Added one shared `ToolsMenuLayout` contract for card positions, touch hit areas, the Back target and controller index mapping. Controller navigation is spatially consistent across four columns and two rows.
- Added direct Tools access to Favorites and read-only Runtime Diagnostics.
- Favorites is now a reachable empty-state screen with a direct route to Library instead of silently failing to open.
- Added a shared `ModalListLayout` for Recent and Favorites. Rows now have 44×44 interaction surfaces with a common nine-row viewport, selection visibility and scroll-offset calculations.
- Fixed Favorites touch selection on scrolled pages: row taps and the remove-star target now resolve through the visible offset rather than incorrectly addressing the first page.
- Fixed Recent rendering and touch selection to use the same selected index and scroll offset. Lists longer than one viewport can be reached with controller navigation or touch swipe.
- Favorites removal by touch is deferred until finger-up and cancelled when the gesture becomes a scroll, preventing a swipe that begins over the star from unintentionally removing an item.
- Added an explicit empty-state action to open Library.
- Localized the updated Tools, Recent and Favorites surfaces in Russian and English.

## Regression protection

`tests/tools_modal_list_layout_test.cpp` validates the eight-card geometry, action mapping, non-overlap, 44 px targets, list row bounds, viewport indexing and scroll-offset rules. The test is registered in the standalone and experimental HOME CI workflows.

## Unchanged behavior

- Existing A launch, B back, Minus remove-favorite and L3 Tools controller mappings are preserved.
- Removing a favorite only changes the favorites list; it does not uninstall or remove the game.
- No new I/O, network calls, SDL texture operations or persistence formats were introduced.
- `main` remains untouched. This branch is based on UX Stage 4.

## Remaining specification work

This stage does not claim complete UX acceptance. Settings still needs category navigation; Nextendo, Media Picker, Workspace Picker, SteamGridDB, Power and the remaining dialogs still need screen-by-screen touch geometry and RU/EN parity. Standalone and experimental HOME capabilities must continue to be distinguished explicitly. Physical Switch validation remains outstanding.
