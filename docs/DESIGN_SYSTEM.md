# DeskNX / Transwitch — Design System

## Purpose

This document is the implementation contract for the launcher's visual language. The renderer remains the existing SDL2 renderer; this system does not change application discovery, launching, workspaces, persistence, controller ownership or touch dispatch.

Canvas: 1280 × 720 logical pixels. All values in this document are logical UI pixels unless noted.

## Theme boundary

Exactly two independent themes remain:

- **SOCOMA** is the modern translucent system. It uses layered glass-tinted surfaces, restrained highlights, subtle depth, a quiet technical header, readable type hierarchy and accent rails. The wallpaper remains visible through glass surfaces.
- **Windows 98** is a classic desktop system. It keeps the teal desktop, silver bevels, navy title bars, square window geometry and classic controls. It must not inherit SOCOMA gradients, translucency or rounded-card language.

Accent color is an independent semantic token. Switching the theme must not alter layout models, workspace order, artwork, widget configuration, touch targets or button mappings.

## Semantic tokens

`include/desknx/VisualTokens.hpp` is the renderer-independent color/size vocabulary. `include/desknx/DesignSystem.hpp` combines it with theme and layout policy.

Color roles: accent, focus, edge, surface, elevated surface, inset surface, divider, primary/secondary/tertiary text, success, warning, danger, shadow and modal scrim. Glass adds top-sheen start/end and inner-edge tokens.

Spacing follows a 4 px base scale. Components use semantic spacing/radius roles rather than inventing new values. The touch baseline remains 44 × 44 px; visual controls may be smaller only when their existing separate hit target satisfies that baseline.

SOCOMA surface radii: 14 px cards, 16 px panels, 18 px modals and 8 px buttons. Windows 98 uses 0 px modern radius; its classic bevel geometry owns its visual edges.

## Materials

The shared component contract exposes four materials:

- `Glass`: translucent surface tint, cached vertical sheen ramp, outer stroke and restrained inner hairline.
- `ElevatedGlass`: stronger tint and elevation for modal/dialog/side-panel shells.
- `Inset`: darker, denser recessed surface.
- `Solid`: opaque control or high-contrast action surface.

The current glass implementation is a composited translucent material. It reveals the existing wallpaper/scene and draws a cached highlight ramp; it is **not Gaussian backdrop blur**. No `SDL_RenderReadPixels` loop or per-frame texture allocation is permitted. Cached scene capture/blur is a separate future renderer capability and must pass physical Switch performance, memory and renderer-compatibility gates before activation.

Windows 98 disables all glass materials and remains on its classic panel path.

## Typography

All semantic text uses `TextRole` from `VisualContracts.hpp`:

| Role | Font size | Line height | Intended use |
|---|---:|---:|---|
| Display | 42 px | 52 px | Main screen / hero values |
| Heading | 34 px | 42 px | Window and section titles |
| Subheading | 26 px | 34 px | Card titles and section labels |
| Body | 18 px | 26 px | Descriptions and useful content |
| Caption | 10 px | 18 px | Supporting text and compact labels |
| Metadata | 10 px | 16 px | Timestamps, counts and quiet status |

The renderer maps semantic roles onto its bounded cached font sizes. English and Russian are both required; wrapping must remain UTF-8-safe. Dense data widgets may use compact numeric layouts, but must not silently shrink all body copy to metadata size.

## Shared components

`UiComponents` owns the appearance of surfaces, buttons, widget shells, dividers and progress tracks. It receives bounds/state and does not own interaction logic.

- `softCard` is the shared normal-surface entry point.
- `modalCard` and `sidePanelCard` use elevated materials.
- Widget shells use the same material contract with a slim vertical accent rail. Their dense grid deliberately avoids three-layer shadows; the selected widget may use the cached focus glow.
- Glass / Chip buttons use translucent fills. Solid and minimal variants retain their specific state behavior.
- Artwork tiles continue through `TileRenderer`; full-bleed game and Homebrew covers, title scrims, fit modes and rounded masks are not replaced with widget chrome.

## Layout and interaction

The design layout tokens describe page inset, header height, workspace top/height, card gap, panel padding, row height, control height and corner radii. Existing geometry contracts remain the authoritative source for touch hit-testing and controller focus. Rendering changes must not move or resize those rectangles unless a paired layout + input migration is explicitly tested.

Keep 6 × 3 workspace cells, all existing tile footprints, up to 12 desktops, empty slots, widget-specific data states and the existing Gallery / Settings / Pads / Tools navigation.

## State model

A control's appearance is derived from explicit active, focused, pressed, disabled and hovered states. Disabled controls cannot show active/focused emphasis. Focus remains visible with motion disabled; animations are optional and cannot be the only indication of selection.

## Known weak points and safeguards

1. **Backdrop clarity:** alpha glass over complex artwork can reduce legibility. Use stronger elevated tints for modals, restrained wallpaper detail behind text, and contrast checks in both languages.
2. **Performance:** multiple shadows and texture effects can increase frame cost. Reuse the two gradient ramps and radial mask, avoid tile-by-tile shadows, and measure on Switch.
3. **Renderer differences:** software and accelerated SDL backends can composite alpha differently. Keep solid fallbacks and test both renderer profiles.
4. **Typography reflow:** larger semantic text can overflow legacy fixed coordinates. Every changed role requires checks in RU/EN and in narrow panels; do not compensate by globally shrinking the font.
5. **Legacy drawing:** `main.cpp` still has hand-positioned SDL primitives. New and migrated chrome must use these components; remaining direct drawing is a migration backlog, not a second design system.
6. **Theme regression:** a shared component must not erase Windows 98 bevels. Theme-specific visual regression checks are mandatory.
7. **Hit-target drift:** visual bounds and interactive bounds are separate contracts. Never adjust touch dispatch based only on what looks better.

## Migration plan

1. Establish semantic colors, layout metrics, typography and theme material policy.
2. Route the launcher header, workspace shell, widgets, shared cards and modal surfaces through the component layer.
3. Migrate remaining direct-drawn Settings, Library, Tools, Quick Settings and detail subviews while preserving their existing input/layout contracts.
4. Add renderer screenshot fixtures for both themes, all widget footprints and RU/EN.
5. Measure frame time, texture count and memory on physical Switch. Only then evaluate cached backdrop blur.

## Acceptance gates

- Host tests cover theme separation, token normalization, typography, component states and geometry.
- CI builds both standalone NRO and HOME applet targets.
- No fake values, no I/O in render traversal, no renderer texture creation from workers.
- Windows 98 remains classically opaque; SOCOMA shows visible translucency and consistent material hierarchy.
- Every migrated view passes RU/EN, focus, disabled, modal layering, touch and controller review.
- Hardware acceptance is recorded separately; CI compilation is not treated as proof of visual quality or real-console performance.


## Independently compiled theme modules

Windows 98 and SOCOMA profiles are now provided by separate statically linked modules. See [THEME_MODULE_ARCHITECTURE.md](THEME_MODULE_ARCHITECTURE.md) for boundaries, migration stages and remaining legacy draw-call debt.

## Frontend completion status and acceptance (2026-12-14)

The presence of semantic tokens, `VisualEngine`, `DesignSystem`, `UiComponents` and static theme modules is a foundation, not a claim that every screen has been redesigned. Screen composition and legacy drawing still require a source-level inventory and staged migration. The initial source map is recorded in `docs/FRONTEND_SCREEN_AUDIT.md`; it shows that `drawScreen()` still composes the main screen families in one large `source/main.cpp` function. A screen is not complete until its actual render path uses the shared component contract and has a visual fixture.

### Required visual review set

- Home/workspace, Library, Tools, Settings, Quick Settings, diagnostics, pickers and modal families.
- 1280×720 logical output, Windows 98 + SOCOMA, Russian + English.
- Idle, focused, pressed, selected, disabled, pending and error states where applicable.
- Empty/loading/stale/unavailable/error data; missing/loading/loaded artwork.
- Short and long Latin/Cyrillic labels, mixed punctuation, numbers and supported symbols.
- Before/after image and geometry diff. A visual change must not silently change hitboxes; any geometry change requires controller/touch parity tests.

### Typography reliability gate

- Text measurement, wrapping and rasterization must use the same selected face and pixel size. UTF-8 truncation must never split a code point.
- The active face is not replaced until the candidate passes file validation, opens successfully and passes a representative RU/EN glyph probe. Raster jobs also check actual per-string glyph availability; missing glyphs are routed to the deterministic bitmap fallback and memoized to avoid repeated failed jobs.
- Keep the last known-good face active during loading and on candidate failure.
- Every required glyph has a deterministic fallback. The SD-card package validates SFNT table bounds and Russian alphabet coverage; its Google Fonts input is pinned to an immutable upstream commit. The native NRO artifact and tagged release package must carry the same runtime font directory at sdmc:/switch/DeskNX/media/fonts/. Missing Horizon shared font, missing custom font, missing glyph, invalid font, raster failure or texture-upload failure must not make unrelated UI labels disappear.
- Font read jobs are bounded, revision- and SD-generation-bound, cancellable and joined before owner destruction. No worker may create/destroy SDL renderer textures.
- Renderer replacement/reset invalidates texture caches without invalidating the underlying validated font bytes or leaving stale cache entries.
- Record active face/fallback reason and bounded counters in diagnostics; never log sensitive file contents or emit unbounded per-frame messages.

No P0 typography issue may be waived by a green compile. Hardware acceptance must explicitly cover Russian glyphs, font switching, SD removal during load, renderer recreation and low-memory/queue-pressure behavior.
