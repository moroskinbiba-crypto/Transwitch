# DeskNX Frontend — source-level screen audit

**Audit date:** 2026-12-14  
**Repository:** moroskinbiba-crypto/Transwitch  
**Audited source checkpoint:** `source/main.cpp` blob `adddc803915dc9463f26e9287c6400731759d58e`  
**Status:** initial source map; not a visual acceptance report. No claim is made that these screens look good or that the migration is complete.

## 1. Main finding

The project has a shared SDL2 renderer, semantic design tokens, `UiComponents`, `TileRenderer`, `ThemeRegistry` and static Windows 98/SOCOMA modules. However, the actual screen composition is still concentrated in one very large function:

- `drawScreen()`: `source/main.cpp:5702–7796` (about 2,095 lines).
- `drawTile()`: `source/main.cpp:4610+`; it contains both artwork-tile composition and the inline widget rendering/layout branches.
- Text wrappers `text()` and `textCentered()` call `FontRenderer` first and fall back to the bitmap renderer when the TTF path cannot draw the text.
- The active theme is applied at the start of `drawScreen()`, but screen composition, layout choices and many direct rendering decisions remain in `main.cpp`.

This is the concrete reason the shared engine work did not automatically produce a visibly new frontend: the rendering foundation exists, while the screen-level composition and typography have not been comprehensively redesigned.

## 2. Screen-to-source map

Line ranges below refer to the audited source blob above. They are orientation points for the next implementation pass; re-check after code changes.

| Screen / region | Source range | Current composition path | Initial status |
|---|---:|---|---|
| Home header / status | 5833–5940 | HeaderBand + HeaderTool/Profile chrome, status labels and clock/network/battery | PARTIAL: shared theme chrome, legacy screen composition |
| Workspace frame / grid | 5943–6024 | WorkspaceFrame, titlebar, empty cells, tile traversal | PARTIAL |
| Home footer / action hints | 6032–6100 | Theme-owned WorkspaceFooter chrome; RU/EN action chips and edit/widget controls use semantic primary/secondary/accent text roles | PARTIAL: theme treatment and labels integrated; screenshot and hardware acceptance remain |
| Workspace dock / desktop tabs | 6095–6163 | DockBackdrop, DockSurface, DockTab theme roles | PARTIAL |
| Empty desktop state | 6181–6193 | Empty-state panel and add/create actions | LEGACY COMPOSITION |
| Library | 6217–6561 | LibrarySurface/Header/Toolbar/List/Detail semantic chrome | PARTIAL: theme surfaces exist, information hierarchy still screen-owned |
| Workspace menu / appearance | 6579–6664 | Workspace actions and appearance settings rows | LEGACY COMPOSITION |
| Workspace picker / delete | 6671–6729 | List rows and confirmation dialog | LEGACY COMPOSITION |
| Recent / Favorites | 6741–6832 | Application lists and empty states | LEGACY COMPOSITION |
| Widget editor | 6860–6894 | Inline row/value controls | LEGACY COMPOSITION |
| Tools | 6942–6960 | Tool cards and help footer | PARTIAL: theme role exists |
| Settings | 6979–7197 | Category cards, setting rows, values and carousel controls | PARTIAL: category structure exists, visual execution remains in main |
| Diagnostics | 7223–7393 | Storage, network, catalogue, cache, workers and frame metrics | LEGACY COMPOSITION |
| Media picker | 7406–7453 | File rows, type labels, preview/help | LEGACY COMPOSITION |
| Power / profile | 7471–7513 | Power rows and profile list | LEGACY COMPOSITION |
| SteamGridDB | 7520–7656 | Search, match list, artwork types, preview and restore | PARTIAL |
| Quick Settings | 7668–7712 | Status, toggles, brightness and footer | LEGACY COMPOSITION |
| Appearance reset prompt | 7736+ | Confirmation controls | LEGACY COMPOSITION |

## 3. Typography observations

The audited source contains explicit text-scale call sites across many screens. A source scan found at least 129 literal scale-1 text calls, compared with 49 scale-2, 12 scale-3, 3 scale-4 and 2 scale-5 calls in the scanned direct-call pattern. This is an approximate static count, not a runtime measurement, but it confirms that much of the interface is authored around the smallest 10 px font tier.

The design system defines Body as 18 px and Caption/Metadata as 10 px. The next visual pass must stop using the smallest tier as the default for useful content. Each screen needs a clear hierarchy: screen title, section title, primary value/title, body/supporting copy, compact metadata. Text must be measured and drawn with the same face and role.

The font reliability issue has an initial code-level mitigation in PR #103: glyph availability is checked before rasterization and missing glyphs fall back to the Cyrillic bitmap renderer. A separate packaging gap was also found: the old DeskNX-native-nro artifact contained only DeskNX.nro, while the auto-selected Noto Sans/Open Sans assets were present only in the SD-card package. Startup looks for them under sdmc:/switch/DeskNX/media/fonts; copying only the NRO therefore guarantees the less polished system/bitmap fallback path. PR #103 changes both native build workflows so the native NRO artifact includes the full runtime media folder and the tag release publishes DeskNX-native-runtime.tar.gz. This does not yet prove the whole font lifecycle or the actual Switch result.

## 4. Screen acceptance checklist

Each screen slice must include:

1. Before/after capture at 1280×720.
2. Windows 98 RU and EN; SOCOMA RU and EN.
3. Idle, focused, pressed, selected and disabled states.
4. Long Russian and English titles; punctuation, numbers and supported symbols.
5. Empty/loading/stale/unavailable/error states relevant to that screen.
6. Modal open/close and focus restoration.
7. Controller and touch parity; hitbox diff or explicit proof of unchanged geometry.
8. No filesystem/network/platform calls or SDL texture creation in draw traversal.
9. Exact-head host and native target CI.
10. Physical Switch review for frame pacing, memory, font rendering and touch/controller feel.

## 5. First implementation slice: Home

Do not redraw the entire launcher in one pass. The first screen slice is Home and should be delivered end-to-end:

- Header: readable brand/navigation/status hierarchy; no tiny all-caps labels as the primary UI.
- Workspace: stronger separation between wallpaper, desktop frame, grid and tile content; keep cover artwork dominant.
- Tiles: consistent cover crop/title gradient, clear focus outline, no opaque fill over artwork; widgets use their own content hierarchy.
- Dock: deliberate separation from the workspace, clear active desktop, useful action labels and stable touch targets.
- Empty state: concise explanation and one obvious primary action.
- Footer/help: context-specific and legible, with no duplicate or contradictory button hints.
- Both themes keep their own visual grammar; the shared Home layout and input model remain common.

Do not change workspace geometry or controller mappings merely to improve appearance. Any geometry change requires paired controller/touch tests and updated visual fixtures.

## 6. Implemented frontend typography slices (PR #103)

The current source pass has moved beyond the original header-only change:

- Home header: brand mark now identifies DeskNX; Album, Settings and Pads labels use localized Body typography. Battery and network status use separate bounded text columns; the battery label no longer has a right edge that overlaps the network label. Unknown battery state is neutral, low battery is warning red and normal state is green.
- Workspace: active desktop name, item count, status/footer text, page counter and dock tab labels use a larger semantic role. The edit action is localized.
- Empty desktop: title, description and both primary actions are now localized and use readable semantic roles.
- Library: both theme-specific headers have a readable title and supporting line; toolbar shortcuts are RU/EN; empty/loading/error states and selected-item details have a stronger hierarchy; filter/sort/search status is localized.
- Tools and Settings: primary card/category/setting labels use Body roles while compact helper metadata remains Caption; category rail uses short labels so it fits the existing 168 px tabs.
- Quick Settings: row labels and values now share a consistent readable role, with the title, back action and footer localized.
- Recent and Favorites: primary action and empty-state copy are more legible; Favorites uses a short “Open” action so the larger label fits its 88 px control.
- No screen or hit-target dimensions were changed by these typography edits. Controller/touch mapping remains on the existing layout contracts.

Font hardening in the same branch:
- The selected custom font is promoted only after the face opens and covers a mandatory Latin/Russian probe string, including Ё. A bad candidate is closed and the active last-known-good custom face is left intact.
- Individual strings still pass per-codepoint glyph coverage before TTF rasterization; missing or non-BMP glyphs route to the deterministic bitmap fallback.
- Packaged Noto Sans/Open Sans/Noto Sans Mono assets are pinned to an immutable upstream revision, validated for Russian cmap coverage, and included with the native runtime artifact instead of being omitted from the NRO-only artifact.
- This substantially narrows the known font failure surface, but does not prove a complete lifecycle fix. PL/TTF startup failures, renderer/device reset behavior, SDL texture upload failure injection, and real SD-removal/reinsert behavior still require dedicated tests.

No before/after screenshots or physical Switch acceptance have been recorded yet. Build success alone cannot close those gates.

## 6.1 Home footer — readable action hints

The Home footer now uses the same fixed `WorkspaceFooterLayout` rectangles and existing controller/touch actions, but no longer renders its primary action labels as 10 px all-caps text:

- Normal, resume, arrange and drag states now have RU/EN action labels. The active action set follows the selected tile and existing mode state.
- Primary action text uses the semantic Body role; physical button names remain compact Caption badges so users can scan the actual controller mapping.
- Tile size, remove-tile and widget-settings controls use the same label/key hierarchy. Their existing 44 px hit targets and coordinates are unchanged.
- The change is paint-only: no new I/O, data queries, allocations or texture creation were introduced into the render traversal.

This is a focused readability slice, not final Home acceptance. The footer surface and other Home regions still need full theme-module composition and reproducible Windows 98/SOCOMA × RU/EN captures.

## 6.1 Home footer — readable action hints

The Home footer now uses the same fixed `WorkspaceFooterLayout` rectangles and existing controller/touch actions, but no longer renders its primary action labels as 10 px all-caps text:

- Normal, resume, arrange and drag states now have RU/EN action labels. The active action set follows the selected tile and existing mode state.
- Primary action text uses the semantic Body role; physical button names remain compact Caption badges so users can scan the actual controller mapping.
- Tile size, remove-tile and widget-settings controls use the same label/key hierarchy. Their existing 44 px hit targets and coordinates are unchanged.
- Footer shell now uses the semantic `WorkspaceFooter` role: Win98 is an opaque raised gray panel with dark text, SOCOMA is an elevated tinted-glass panel with a top accent rail. Primary/secondary/accent text colors come from the active theme contract. The resume warning label also reads its foreground from the active theme's semantic warning token instead of using a hard-coded color. Compact Russian action verbs are intentionally abbreviated in the 140/120 px hint chips so Body-role labels remain inside the existing hit rectangles.
- The change is paint-only: no new I/O, data queries, allocations or texture creation were introduced in the render traversal.

This is a focused readability/theme slice, not final Home acceptance. The surrounding Home composition, per-theme captures and physical Switch verification remain open.

## 7. Remaining source audit and acceptance tasks

- Complete the failure-injection matrix for PL/TTF init, renderer replacement/reset, texture upload/raster errors, SD generation invalidation, worker cancellation and shutdown ordering.
- Trace remaining `text()` / `textCentered()` direct scale calls; migrate other screen families only after their bounds, line spacing and four-way theme/language matrix are checked.
- Audit direct theme identity checks and remaining screen-level SDL drawing; extract shared painters incrementally without creating another rendering/input engine.
- Capture reproducible 1280×720 baselines for Home, Library, Tools, Settings, Quick Settings and dialogs in Windows 98/SOCOMA × RU/EN, including focused/pressed/disabled states.
- Run exact-head host, standalone NRO, HOME applet and native target CI; review clipping/performance on the physical Switch before marking screens accepted.


## 8. Visual rebuild V0 checkpoint — 2026-12-14

The Windows 98 and SOCOMA theme-module profiles have been replaced on branch
`frontend/visual-rebuild-reset-20261214` (PR #104). Their stable IDs and saved
indices remain unchanged. The new appearance contract is documented in
`docs/VISUAL_REBUILD_2026-12-14.md`.

This does **not** close the screen audit. `drawScreen()` / `drawTile()`
still contain legacy screen composition, and several areas still paint
directly from fixed colors and local layout decisions. The next acceptance
step is to migrate one complete screen slice at a time, beginning with Home,
then Library, Tools/Settings, Quick Settings/Diagnostics, dialogs/pickers and
widgets. No screen is accepted without the four-way theme/language fixture,
real controller/touch parity and an exact-head build.
