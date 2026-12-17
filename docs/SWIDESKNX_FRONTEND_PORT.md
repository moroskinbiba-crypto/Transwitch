# SWIDESKNX-inspired frontend port

**Reference repository:** https://github.com/truegromle-boop/SWIDESKNX  
**Reference snapshot inspected:** `93e5bfe3c10b319f15a3a98b26610051010fbaa1`  
**Transwitch base:** `588dff060dfc3c98751690c3a488adba4b086ddc`

## Porting decision

SWIDESKNX is a separate application frontend: its screens are rendered through its own `Canvas`/software-renderer and `App` model. Transwitch uses SDL2, Horizon services, an existing native library/backend, and shared `VisualEngine`, `UiComponents`, `TileRenderer`, `SurfaceManager`, and `ModalLayer` contracts.

The port therefore transfers the visual composition and interaction patterns, not the second application's platform/model/rendering stack. Screen presentation is reimplemented against Transwitch's existing SDL2 components. No browser, web runtime, parallel renderer, or second input owner is introduced. The inspected SWIDESKNX repository did not expose a root `LICENSE` file, so this branch does not copy its source files verbatim.

## Non-negotiable compatibility

- Only the existing Transwitch themes remain registered: Windows 98 (ID/index 0) and SOCOMA (ID/index 1).
- Preserve the 1280×720 logical surface, 6×3 workspace model, up to 12 desktops, supported tile spans, saved layout format, and real catalogue data.
- Keep games, homebrew NROs, and widgets as separate object types. Widgets never enter game/NRO launch routing.
- Keep controller focus, touch hit-testing, drag/drop, and visible hit targets on one shared geometry contract.
- All SDL texture creation/upload and rendering remain on the renderer thread. No filesystem, network, Horizon service, or image decode work is added to draw traversal.
- Keep truthful unavailable/stale/error states. Do not synthesize battery, network, storage, user, or playtime data.

## Visual mapping

| SWIDESKNX presentation | Transwitch implementation |
|---|---|
| Desktop composition, cover-first cards, desktop tabs | `drawScreen()`, `drawTile()`, `TileRenderer`, `HomeWorkspaceGridLayout`, `WorkspaceDockLayout` |
| Library grid, filters, details, artwork selection | Existing Library surface, catalogue snapshot, `LibraryCardGridLayout`, `TileRenderer`, SteamGridDB cache |
| Tools launcher and quick actions | Existing `ToolsMenuLayout`, `SurfaceManager`, Quick Settings snapshot and command handlers |
| Settings categories and controls | Existing Settings category/layout contracts and theme chrome roles |
| Dialogs, pickers, focus/transition feedback | Existing `ModalLayer`, `SurfaceManager`, `MotionController`, semantic theme components |
| Wallpaper and glass treatment | Existing workspace background cache and SOCOMA `UiComponents::materialSurface`; Windows 98 remains classic opaque/bevelled |

## Phase 1 — Home grid and cover hierarchy

The previous home cells were 154×112 with 14 px gaps, starting at (141,150). This left the artwork and widgets visually undersized.

The new shared geometry is:

- origin: (65,134);
- cell: 180×128;
- horizontal gap: 14 px; vertical gap: 12 px;
- 6 columns × 3 rows;
- right edge: 1215; bottom edge: 542;
- footer starts at y=548, leaving 6 px clear space;
- dock and all footer/dock hit targets remain unchanged.

The workspace title strip ends above the first row. Tile rectangles, dotted edit cells, tap selection, and drag-to-cell conversion all use these same constants. Existing spans (1×1, 2×1, 3×1, 2×2, 3×2, 2×3) retain their model semantics. SOCOMA's cell outlines are softened so the grid is an alignment guide rather than a cage around the artwork; Windows 98 keeps its classic desktop treatment.

Regression coverage checks the 6×3 bounds, multi-cell spans, invalid spans, viewport right edge, footer separation, and per-cell geometry. Theme tests pin the different grid treatments for Windows 98 and SOCOMA.

## Phase 2 — Library split and larger artwork cards

The Library is now rebalanced to follow the reference's wide cover-grid + readable detail-panel hierarchy while keeping Transwitch's existing 9-item catalogue window and action model:

- Modal: 1150×570 at (65,70), within the 1280×720 logical surface.
- Left list surface: 730×420 at (85,192).
- Three columns × three visible rows; cards are 230×132 with 10 px horizontal and 8 px vertical gaps (240/140 pitch), from (100,200). Last card ends at (810,612).
- Right detail surface: 375×438 at (825,180), with a full-width selected-game/Homebrew cover preview and wider text area.
- Primary Add and secondary Favorite/Edit/Rename/Cover targets are 44 px high and remain inside the detail surface. Their painting and hit-testing are driven by the same `LibraryDetailLayout` contract.
- Keyboard grid navigation and selection-to-catalogue-index mapping are unchanged. Touch uses `rowAt`, `columnAt`, and `card()` from the same layout contract as painting.
- The list panel ends at y=612; the existing count/status line stays beneath the cards. The header and toolbar action coordinates remain intact.

The wider detail pane is not allowed to change catalogue semantics: version, title ID, occupied size, play-stat availability, launch count, last played, NRO path/size, and widget type continue to display only their existing real values. `Unknown`, not loaded, unavailable, and zero remain distinct.
Selected Games and Homebrew use a large, full-cover preview rendered through the shared `TileRenderer`/artwork cache, with the title in the cover label strip. Widget entries keep their native system icon. The artwork preview is forced to Cover fit independently of workspace artwork preferences; this keeps the detail panel stable when the active desktop uses Contain or Stretch. Detail actions and their full 44 px hit regions remain inside the expanded panel.

Regression tests now pin all nine card bounds, row/column gaps, card hit coordinates, favourite targets, and all detail action hit targets. No filesystem/network work was added to the drawing path.

## Phase 3 — Home tile identity markers

The reference places type/favorite/focus state directly on the cover card. Transwitch now carries over the two useful identity markers without importing the reference's separate item model:

- Homebrew NRO tiles display a compact `HOMEBREW` badge in the top-left corner, using the active theme's card chrome.
- Installed games already present in the real Favorites store display a star marker in the top-right corner.
- When a system-applet game is marked as suspended/resumable, the favorite marker moves to the leading corner so it cannot collide with the existing `RESUME` badge.
- Badge positions live in `HomeTileBadgeLayout`, are relative to the clipped artwork viewport, are tested against the smallest 1×1 cell, and are display-only (no invisible touch hitboxes).
- The game favorite indicator reads the existing in-memory `favoriteTitleIds` snapshot via `isFavoriteTitleId`; the renderer does not perform file I/O or change the store.
- Windows 98 gets its classic active-card badge treatment; SOCOMA uses its existing glass card treatment. Both use the same semantic theme roles.

Regression coverage verifies badge containment, left/right spacing, the suspended leading-corner alternative, and small-viewport rejection. No catalogue or launch behavior changed.

## Phase 4 — Full-bleed fallback artwork shared by Home and Library

The latest SWIDESKNX reference update (93e5bfe3...) strengthens cover-first composition with full-bleed artwork and restrained LiveArea-style graphic treatment. Transwitch now applies that direction natively:

- Real downloaded/cached art remains the first choice and still goes through the existing IconCache + TileRenderer.
- When no real art is available, SOCOMA uses an accent-derived vertical gradient, four inset diagonal light ribbons and a larger title/NRO glyph. The ribbon geometry is calculated by HomeArtworkFallbackLayout; tiny viewports suppress decorative ribbons rather than letting them bleed into rounded corners.
- Windows 98 keeps its square, classic fallback fill and glyph placement; the fallback does not force SOCOMA glass styling onto the classic theme.
- TileRenderer::artworkGradient and artworkRibbon use geometry-based SDL draws. They save and restore renderer blend mode, allocate no per-tile textures, and remain on the renderer thread.
- Library artwork cards now call the same drawTileCover painter as Home, so real covers, fallback art, label scrim, type/favorite markers and rounded masks do not drift between the two screens. The selected detail preview uses the same path and fixed Cover fit.

Host tests cover fallback ribbon bounds, tiny viewports, gradient pixels, ribbon pixels, and SDL blend-state restoration. No filesystem/network/Horizon work was introduced into drawing.

## Phase 5 — Theme-owned widget metric surfaces and semantic status colors

The reference uses nested cover/surface hierarchy instead of placing all information directly on one flat dark card. Transwitch widgets now keep their existing six-size layout and typed data, but repeated metric cells use a dedicated theme role:

- Added ThemeChromeRole::WidgetMetricSurface.
- Windows 98 renders metric cells as white sunken wells with black/dark-gray text and its classic navy/white focus grammar.
- SOCOMA renders dark inset-glass metric cards; active/available states gain a restrained accent rail.
- Battery/storage/network/controller/system/Recent/Favorites/Quick Settings metric cells use the shared renderer helper and role instead of repeated fixed dark fills.
- Widget title, secondary labels, progress tracks, values, warning/success/error states and focus colors now come from the active theme's semantic tokens. Workspace accent remains available for widget icon/divider identity, and actual provider availability values remain unchanged.

Regression tests cover both ThemeModule style grammars, text contrast, and software-rendered pixels for the metric surface. Widget sizes, provider snapshots, stale/unavailable states, and input handlers are unchanged.

## Phase 6 — Settings, Quick Settings and Diagnostics theme pass

The main navigation and input contracts already existed in Transwitch, so this pass keeps their geometry and command paths but removes the remaining fixed text/status palette:

- Settings title, category heading, section status, item count, carousel focus and footer hints now use the active theme's text-primary, text-secondary and accent tokens. The existing four-category navigation and setting handlers are unchanged.
- Quick Settings header/status/help use semantic theme tokens. Existing row chrome, row focus, state values and brightness slider remain backed by the same live Quick Settings snapshot and real command handlers.
- Runtime Diagnostics uses the shared WidgetMetricSurface for its six information cards. Headings, secondary metrics, accent labels and success/warning/error states resolve through theme tokens; section headings and navigation actions are localized for RU/EN.
- Windows 98 therefore keeps black/dark text and classic sunken metric wells instead of white text on a dark hard-coded surface. SOCOMA keeps its inset-glass cells and restrained active accent. No new feature or capability is implied by these visual changes.

No settings persistence, workspace data, network state, Horizon calls, diagnostics sampling, input routing or surface-stack behavior was changed. The pass is presentation-only.

## Remaining screen migration

This is still not the complete frontend port. The remaining work is sequenced to avoid a broad rewrite of the 11k-line UI translation unit:

1. Finish Home composition: card title/metadata hierarchy, widget content at every supported size, empty desktop, focus/pressed/disabled states, wallpaper and dock balance.
2. Finish Library composition: cover grid, readable detail panel, clear selected/filtered states, and no placeholder copy when catalogue data is unavailable.
3. Finish Tools and Settings: clear information hierarchy, consistent iconography, semantic controls, and no duplicate navigation destinations.
4. Finish Quick Settings, diagnostics, pickers, and modal surfaces in both theme grammars.
5. Apply time-based motion only where it improves focus/context; honor reduced-motion and low-performance modes.
6. Capture and review the 1280×720 matrix: Windows 98/SOCOMA × Russian/English, plus focus, disabled, empty, long-title, widget-size, and modal states.
7. Verify controller/touch parity and build the standalone NRO/HOME targets. Physical Switch acceptance remains a separate requirement.

## Acceptance rule

A screen is not complete because it compiles or because a theme role exists. It is complete only when its visual states are reviewed at 1280×720, its real data and actions remain correct, its controller/touch paths are preserved, and both theme variants pass the applicable tests.
