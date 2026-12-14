# DeskNX / Transwitch — visual rebuild

**Checkpoint:** 14 December 2026  
**Implementation branch:** `frontend/visual-rebuild-reset-20261214`  
**Base:** `frontend/overhaul-20261214` at `198dd3fc36b3400510bdad7a8b3ae400163e26d5`  
**Status:** replacement of the two theme profiles and their component contracts is implemented in this branch; full screen migration, screenshot acceptance, font lifecycle verification and physical Switch review remain open.

## 1. Decision: replace the old visual systems, not the application

The two existing theme implementations are replaced with new visual profiles. Their persisted identities remain stable:

| Saved index | Stable key | New role |
|---:|---|---|
| 0 | `windows98` | Windows 98 — Classic Workstation |
| 1 | `socoma` | SOCOMA — Midnight Glass |

This is a visual replacement, not a rewrite of the application model. Keep the existing SDL2 renderer, VisualEngine, shared UI painter, TileRenderer, SurfaceManager, controller/touch routing, layout contracts, catalogue, widget snapshots, application launch and persistence. No third theme, browser, second renderer, shader engine or dynamic theme loader is introduced.

Persisted indices and keys are intentionally not renamed. Existing user workspaces, wallpaper selection, tile placement, artwork and settings must survive the theme change.

## 2. New visual direction

### 2.1 Windows 98 — Classic Workstation

The new Windows 98 profile is a deliberate classic desktop rather than a generic grey recolour:

- Teal desktop canvas with a controlled teal-to-deep-blue background transition.
- Opaque silver window and panel surfaces; square geometry throughout.
- Clear raised/sunken bevel grammar: raised for containers and idle actions, sunken for active/selected controls.
- Deep navy title bars and selection states with white text.
- White recessed list wells, silver detail panels and compact classic dock/taskbar.
- Status colors retain their semantic meaning and are not recoloured by the theme.
- No glass, translucent shell, glow, soft shadow stack or modern rounded-card treatment.
- User accent remains independent and is applied only where the shared semantic contract calls for an accent.

This keeps the familiar Windows desktop identity, but gives the content and navigation stronger separation and a consistent set of controls.

### 2.2 SOCOMA — Midnight Glass

SOCOMA is rebuilt as a restrained modern console workspace:

- Near-black ink canvas with a subtle blue graphite gradient.
- Layered midnight surfaces with cool blue-grey edges and light, readable text.
- Translucency is used for shell, dock and elevation; content-heavy list wells use an inset material for legibility.
- Cards use a measured 16 px radius, panels 18 px, modals 20 px and controls 10 px.
- Accent lines are thin and localized to the selected/active region; no permanent neon outlines around everything.
- Focus glow is optional and limited to focused widgets/tiles; focus remains visible as a static outline with motion/glow disabled.
- Game artwork remains dominant and full-bleed; widget shells remain information-first.
- No Windows bevels, grey desktop controls or square retro title bars.

SOCOMA should feel like a polished, dark, responsive console interface—not a collection of unrelated glass cards.

## 3. Shared system and immutable boundaries

Both themes consume the same semantic roles, typography scale, screen geometry and state contract. A theme changes appearance only. It must not change:

- the 1280×720 logical coordinate system;
- the 6×3 workspace, its empty cells, 12-desktop limit or tile footprints;
- title/NRO/widget identity and launch routing;
- focus owner, controller command, touch hitbox or keyboard ownership;
- catalogue/widget data, loading cadence or persistence;
- artwork fit/crop, selection action or application state.

Theme code returns plain style data only. It must not include SDL headers, create textures, read files, call Horizon APIs, own focus or dispatch actions. Shared UiComponents remains the only painter for reusable surfaces and controls.

## 4. Typography contract

Typography is a first-class layout system, not a global font-size increase:

| Role | Baseline size | Purpose |
|---|---:|---|
| Display | 42 px | hero numbers and primary dashboard value |
| Heading | 34 px | screen/window title |
| Subheading | 26 px | section and card heading |
| Body | 18 px | useful content, action labels and values |
| Caption | 10 px | short controller key labels and compact helper text |
| Metadata | 10 px | quiet timestamps and secondary status |

Every screen needs a predictable hierarchy. Important values, titles and recovery actions must not be demoted to Caption/Metadata to fit legacy coordinates. Text measurement, wrapping and rasterization must use the same face and pixel size; ellipsis and line-breaking must stay UTF-8-safe. The current font pipeline mitigation is not accepted as a completed fix until all lifecycle gates in section 7 pass.

## 5. Component state grammar

Every interactive shared component must make these states distinguishable without relying on motion or color alone:

- Idle
- Focused
- Pressed
- Selected
- Disabled
- Pending
- Confirmed
- Error
- Dragging (only where the interaction supports it)

Focus must remain visible with reduced motion. Disabled controls cannot look actionable. Pressed is not the same as selected. Pending is not confirmed. Status needs text/icon as well as color.

## 6. Screen-by-screen composition target

The screen content and action model are retained, but all screens must be migrated to semantic theme components rather than accumulating new drawing branches in `main.cpp`.

| Screen | Visual target |
|---|---|
| Home header | Compact brand, clearly separated Gallery / Settings / Pads navigation, profile and system status. Status columns must never overlap. |
| Workspace | Wallpaper remains visible; frame/title and desktop identity are distinct; grid is quiet and legible, not a dominant cage. |
| Game/Homebrew tile | Cover-first image, consistent crop, restrained bottom title scrim, badges, precise focus ring. No opaque widget fill over artwork. |
| Widget tile | Purpose-built information hierarchy per footprint; one primary datum at 1×1, progressively richer rows at larger sizes; honest loading/stale/error/unavailable states. |
| Dock/footer | One clear active desktop, real action hints and concise labels; no duplicate or contradictory key hints. |
| Empty desktop | One concise explanation and one prominent add/create action; secondary path remains visibly secondary. |
| Library | Artwork-first 3×3 browser; readable search/filter/sort bar; selected details panel with honest metadata; Games/Homebrew/Widgets stay separate. |
| Tools | Consistent action-card grid; only real tools and real handlers; compact metadata never competes with the card title. |
| Settings | Appearance / Workspace / Library & Artwork / System groups; category navigation distinct from setting rows; values and carousel state are obvious. |
| Quick Settings | Clear status, controls and Pending/Confirmed/Rejected feedback; unsupported values remain unavailable, not fabricated. |
| Diagnostics | Information hierarchy for health, workers, cache, renderer and resource counters; warnings include recovery guidance. |
| Pickers | Clear title, breadcrumb/context, selected row, preview/detail and footer action map. |
| Dialogs | One elevated modal surface, explicit primary/destructive action, deterministic focus restoration and no hidden parent input. |
| Recent/Favorites | List identity and useful empty states; no fake history or guessed metadata. |

The initial screen-source inventory is in `docs/FRONTEND_SCREEN_AUDIT.md`. It remains an implementation map, not a visual acceptance report. In particular, `drawScreen()` and `drawTile()` still contain legacy composition and must be decomposed by complete screen slices.

## 7. Font and renderer lifecycle — P0 acceptance gate

The current fallback and candidate validation are useful safeguards, but do not prove stable typography. Required work and evidence:

1. Make font load requests immutable snapshots: path, request revision, SD mount generation and cancellation state travel together. The worker must not read mutable request fields that can be changed by a later request.
2. Keep the last-known-good face while loading a replacement. A failed replacement must never clear the current face.
3. Treat each font-size open, raster operation and texture upload as a typed outcome. Failed operations need bounded retry/backoff or a terminal memoized failure for the current renderer/font generation; they must not retry every frame.
4. Distinguish font-data generation from renderer generation. Renderer recreation invalidates SDL textures, not validated font bytes or the active face.
5. On renderer reset, rebuild VisualEngine, tile masks, icon/background caches and font texture cache on the render thread before resuming textured UI.
6. All SDL texture create/destroy/upload and TTF face open/close operations remain on their documented owner thread. Worker file reads return bytes only.
7. Shutdown order is deterministic: stop admission, cancel, join workers, then release TTF/PL/SDL resources and mutexes.
8. Add failure-injection tests for PL init unavailable, TTF init failure, invalid font, missing RU/Ё glyph, font-size open failure, raster failure, upload failure, SD-generation change, request supersession, renderer replacement/reset, queue pressure and shutdown while loading.
9. Add diagnostics that identify active face, fallback reason, request/renderer generation, raster/upload failure counts and pending work without per-frame log spam.
10. Package verification must confirm the complete `media` runtime tree is present in both standalone and HOME-target artifacts as applicable.

No font flicker issue is considered resolved by the presence of a fallback alone. Required proof is: no blank text, no one-label-at-a-time face pop-in, no stale result promotion, no renderer-owned texture use after reset, and no unbounded retry loop.

## 8. Delivery sequence

### V0 — Theme profile replacement (this branch)
- Replace both theme module implementations while preserving IDs and settings compatibility.
- Rewrite theme contract tests around visual invariants rather than hard-coding the old palette.
- Publish the new visual system and screen composition specification.
- Check exact-head compilation and theme tests before integrating.

### V1 — Renderer/font lifecycle reliability (P0)
- Audit every renderer reset/destroy/create path.
- Add renderer epoch/recovery fan-out to all texture owners.
- Make font loading/cancellation and renderer-generation behavior explicit and testable.
- Add failure-injection coverage and prove bounded retry/shutdown.

### V2 — Home screen composition
- Extract header, workspace chrome, empty state, tiles, widget shells, dock and footer into screen/presenter slices.
- Migrate actual paint paths to the new theme component contract.
- Preserve geometry and verify controller/touch parity.

### V3 — Library, Tools and Settings
- Complete the artwork-first Library and detail layout.
- Complete Tools, categorized Settings, Quick Settings and diagnostics.
- Remove hard-coded colors, copy, and theme-specific rendering branches from those screen blocks.

### V4 — Dialogs, pickers and widgets
- Consolidate modal/picker visual grammar and focus restoration.
- Complete all supported widget footprints and states; no widget may launch through the game/NRO path.
- Keep provider/data states honest and separate from presentation.

### V5 — Visual and hardware acceptance
- Capture 1280×720 screenshots for Windows 98/SOCOMA × RU/EN.
- Include Home, Library, Tools, Settings, Quick Settings, diagnostics, modal/picker and six widget sizes.
- Compare focus/pressed/disabled/pending/error states, long RU/EN strings, missing artwork and reduced motion.
- Verify hitbox diffs and controller/touch parity.
- Run exact-head host/NRO/HOME CI and a physical Switch matrix for fonts, clipping, frame pacing, memory, theme switching and return/relaunch.

## 9. Definition of done

This workstream is not complete until:
- both theme profiles are independently styled and every visible screen uses the theme contract;
- no legacy screen composition path overrides the new theme with stray hard-coded styles;
- RU/EN visual fixtures pass for both themes;
- all interactive states and modal nesting are visually distinct;
- font data, TTF faces and renderer textures have independent, tested lifecycles;
- all worker cancellation and shutdown tests pass;
- controller and touch behavior is unchanged or explicitly parity-tested;
- exact-head CI is green;
- physical hardware results are separately recorded.

A green build is a build result, not visual acceptance or proof that font flicker is fixed.


## 10. P0 implementation checkpoint — renderer/font recovery

The implementation branch now adds bounded retry state for failed glyph rasterization, SDL texture upload and texture copy. Raster jobs carry a renderer generation; a failed texture is removed from the cache rather than retried every frame. A third consecutive failure is held terminal for that key until the renderer generation changes. The failure/cooldown policy has a host unit test in CI.

The native update loop also handles `SDL_RENDER_DEVICE_RESET` at the event boundary. It invalidates the artwork/background/font/tile/vector-icon/preview texture owners, rebuilds the shared VisualEngine resources, rebinds the shared painters and restores logical-size/blend state before the next frame. The font texture invalidation deliberately preserves validated font bytes and TTF faces; those are not renderer-owned.

This is a lifecycle hardening step, **not evidence that the font flicker is resolved**. The remaining proof is an exact-head green host/NRO/HOME CI run, forced failure/device-reset coverage (including repeated and failed uploads), RU/EN visual fixtures and physical Switch testing through font selection, warmup, theme switch, sleep/wake, renderer reset, SD unmount/remount and shutdown while a font request is in flight.


The P0 code review also found that `FontRenderer::initialize()` could call `TTF_Init()` repeatedly if re-entered while the same instance was already initialized. Initialization now checks ownership flags before acquiring TTF / Horizon shared-font services again, and it can recover a previously failed SDL mutex allocation without disabling the system/bitmap text fallback. Repeated initialization is therefore idempotent for a live instance; full repeated shutdown→initialize runtime coverage remains part of hardware/lifecycle verification.


## Screen-pass checkpoint — header, workspace chrome and Library

A first live-painter review found and fixed four integration gaps that token-only tests could not catch:

- Windows 98's newly enabled workspace titlebar occupied the same top row as the legacy workspace eyebrow/name labels. Classic mode now renders the desktop name/count in the titlebar, while SOCOMA retains the separate metadata row.
- Header navigation and dock tabs now use their dedicated `ThemeChromeRole` surface styles, ensuring active Windows 98 controls get the navy face that matches their white icon/text colors.
- Library header and detail surfaces now render through their dedicated role contracts, so Windows 98 keeps its navy header/light-silver detail treatment and SOCOMA keeps its elevated glass treatment.
- Geometry, hit-targets, grid placement, data, and controller/touch routing are unchanged.

This is a targeted screen slice, not yet acceptance of all screens.


The header band, brand badge, profile panel and dock surface now also use their exact role-provided `ThemeChromeStyle` through the shared chrome painter. The old generic-panel shortcuts are retained only as a failure fallback; they no longer define the normal path for these theme-owned surfaces.


The shared chrome role set now includes a semantic destructive dialog action. Windows 98 renders a classic raised/sunken red action surface; SOCOMA uses a restrained danger-tinted elevated surface. Dialog code must not hard-code white-on-dark text onto generic silver buttons.


## Screen-pass checkpoint — Diagnostics, pickers, Power, Quick Settings and reset dialog

- Replaced fixed dark Diagnostics back/refresh controls with theme chrome actions.
- Migrated Media Picker album/back/selection rows and User Picker back/rows to semantic role styles.
- Migrated Power menu rows/back/execute action to the same component/state grammar.
- Rebuilt Quick Settings rows from the SettingsRow theme role. Idle/selected text now comes from the active theme; the brightness track uses inset/accent tokens and Windows 98 gets square geometry.
- Added a dedicated DialogDestructiveAction role and migrated the appearance-reset confirmation to theme-owned danger/secondary actions and semantic text colors. This avoids white-on-silver or grey-on-dark contrast failures.
- Existing dialog geometry, focus index, command behavior, and controller/touch routing are unchanged.


## Screen-pass checkpoint — Recent, Favorites and Widget Editor

The recent/favorites browser and widget editor now use shared SettingsRow, SettingsBackButton, ToolsMenuCard and DialogDestructiveAction chrome. This removes fixed dark rows with theme-dependent text that became unreadable in Windows 98, while preserving the original row geometry, focus index, action mapping and artwork previews.


## Screen-pass checkpoint — SteamGridDB artwork picker

The SteamGridDB picker now uses the same theme chrome as Library: a dedicated header band, themed close action, role-driven search/empty states, match rows and scores, artwork-type tabs, cached-artwork rows, asset rows, preview/detail panels and restore/search/apply actions. The artwork preview remains full image content and is not tinted by the theme. Search/cache status values keep semantic success colors; only their containers and hierarchy are themed.


## Screen-pass checkpoint — Workspace picker, delete confirmation, Recent and Favorites headers

Workspace selection now uses role-driven header, selected/current rows and cancel action. Workspace deletion uses the semantic danger/cancel chrome and theme text tokens. Recent and Favorites lists gained a consistent themed title band. Data, action semantics, list navigation and geometry remain unchanged.


## P0 font worker snapshot — explicit immutable request

The custom-font worker now copies the complete request identity once at startup: path, revision, SD mount generation and validator. All reads and cancellation checks after that point use the local snapshot plus the cancellation/revision atomics. The owner does not mutate request identity while a worker is alive, refuses a second request until join, revalidates the captured snapshot on completion, and joins before shutdown cleanup.


## Screen-pass checkpoint — Empty desktop, workspace actions and per-desktop appearance

The empty-desktop icon/add action and Library detail add action now use the same semantic theme surfaces as the rest of the launcher. Workspace Options rows, disabled Move Tile state, Customize Desktop header, appearance rows, +/- controls, helper text and per-desktop reset confirmation now follow the theme state contract. The layout and all input rectangles remain unchanged.
