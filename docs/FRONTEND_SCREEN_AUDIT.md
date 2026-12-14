# DeskNX Frontend — source-level screen audit

**Audit date:** 2026-12-14  
**Repository:** moroskinbiba-crypto/Transwitch  
**Audited source checkpoint:** `source/main.cpp` blob `e46b6bff973a2df088e60861ea7afce09e2f974e`  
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
| Home footer / action hints | 6032–6090 | Status/help text and Edit Mode controls | LEGACY COMPOSITION |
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

## 6. First Home typography pass (PR #103)

- Header navigation labels now use Body typography (scale 2) rather than the old 6 px metadata tier. Russian labels are compact and localized (`АЛЬБОМ`, `НАСТР.`, `ПАДЫ`) so the existing 100 px controls and touch/controller geometry remain unchanged.
- Network status in the header and the Home footer status line now use Body typography. The 1280×720 layout and hitboxes are unchanged.
- This is a first, deliberately narrow visual improvement, not a full Home redesign. It must pass native CI and be reviewed on the console for font metrics and clipping.

## 7. Next source audit tasks

- Inspect the complete `FontRenderer` startup/shutdown and PL shared-font path, including failure handling and last-known-good behavior.
- Trace every `text()`/ `textCentered()` scale and `TextRole` mapping; identify screens that render all content at Caption/Metadata size.
- Inventory direct theme identity checks and direct SDL calls in screen code; route only appearance into theme modules.
- Record a reproducible current visual baseline before changing Home.
- After Home acceptance, repeat the same process for Library, Tools, Settings, Quick Settings and modal families.
