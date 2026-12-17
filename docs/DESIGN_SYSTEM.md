# DeskNX / Transwitch — Design System

**Visual rebuild:** 14 December 2026  
**Baseline:** 1280 × 720 logical pixels  
**Themes:** exactly two — Windows 98 and SOCOMA

## Purpose

This is the visual contract for the native C++/SDL2 launcher. The theme modules provide appearance; the shared frontend owns geometry, content, focus, navigation, input and data. The implementation uses the existing SDL_Renderer, VisualEngine, UiComponents and TileRenderer. It does not introduce a browser runtime, another renderer, a shader engine or a dynamic theme loader.

The complete rebuild plan, palette direction, screen map and acceptance sequence live in `VISUAL_REBUILD_2026-12-14.md`.

## Independent visual systems

### Windows 98 — Classic Workstation

- Teal desktop canvas.
- Opaque silver panels and square controls.
- Raised/sunken bevels with consistent light/dark edges.
- Navy title bars and selection surfaces.
- White inset list surfaces and silver elevated detail.
- Classic taskbar/dock treatment.
- No glass materials, soft-card shadows, glow or modern round-card visual language.

### SOCOMA — Midnight Glass

- Near-black ink canvas and subdued blue graphite gradient.
- Layered cool-tinted surfaces with readable high-contrast typography.
- Measured radii: 16 px cards, 18 px panels, 20 px modals and 10 px controls.
- Glass for shell/elevation, inset material for dense content.
- Fine accent rules for selected/active regions; focus glow is restrained and optional.
- No Windows bevels, silver shell or retro title bars.

These systems share content semantics and layout only. They are not palette variants of each other.

## Compatibility

Persisted theme identities remain unchanged: Windows 98 is index 0 / `windows98`; SOCOMA is index 1 / `socoma`. Unknown legacy indices resolve to Windows 98. Changing the appearance profile must not reset workspace order, tile placement, artwork, wallpaper, widgets, layout or user preferences.

## Semantic tokens

`include/desknx/VisualTokens.hpp` remains the renderer-independent color/size vocabulary. Both themes specify:

- canvas and gradient endpoints;
- surface, elevated surface and inset surface;
- primary, secondary and tertiary text;
- accent, focus, edge and divider;
- success, warning and danger;
- scrim and shadow;
- corner-radius and spacing scales;
- icon sizes, focus-ring width and minimum touch target.

Spacing follows a 4 px base scale. Interactive controls preserve the 44 px minimum touch target where layout allows. Accent remains a user setting independent of theme identity.

## Typography

All visible text uses semantic roles:

| Role | Size | Line height | Intended use |
|---|---:|---:|---|
| Display | 42 px | 52 px | Main/hero value |
| Heading | 34 px | 42 px | Screen and window title |
| Subheading | 26 px | 34 px | Section/card title |
| Body | 18 px | 26 px | Useful content, values and action labels |
| Caption | 10 px | 18 px | Compact helper or physical button label |
| Metadata | 10 px | 16 px | Quiet time/count/status |

The small tiers are not the default for useful content. Each changed text role needs RU/EN width, wrapping and clipping review. Measurement and rasterization must use the same face and pixel size, and UTF-8 ellipsis must not split codepoints.

## Materials and shared components

The shared painter owns all SDL operations.

- **Windows 98:** all theme surfaces resolve to opaque Solid materials and classic bevels.
- **SOCOMA:** Glass and ElevatedGlass use tinted alpha surfaces and a cached highlight ramp; Inset is denser and less reflective.
- **Artwork tiles:** remain full-bleed through TileRenderer; theme changes frame/focus only and never replace the cover with a widget shell.
- **Widgets:** use their own data-specific information layout; the theme supplies only the shell, accent rail and focus treatment.
- **Modals / side panels:** use the elevated theme material and preserve z-order/input ownership.
- **Buttons / chips / rows:** resolve Idle, Focused, Pressed, Selected, Disabled, Pending, Confirmed and Error separately.

SOCOMA glass is a lightweight composited material, not Gaussian backdrop blur. No framebuffer readback, per-frame texture allocation or render-target dependency is permitted.

## Layout and interaction

The 6 × 3 workspace, up to 12 desktops and tile footprints 1×1, 2×1, 3×1, 2×2, 3×2 and 2×3 are unchanged. Existing layout contracts remain the authoritative source for controller focus and touch hit-testing. A paint-only theme change must not move any hitbox.

The theme modules return immutable style data. They do not read files, create textures, call Horizon APIs, own focus, route actions or mutate application state.

## Font/renderer lifecycle

A fallback is a safety net, not the definition of a stable font pipeline. Keep the last-known-good face until a validated replacement is ready; bind worker results to immutable request revision and SD generation; handle missing glyphs deterministically; memoize terminal failures; and bound retries.

Font rasterization and texture upload happen on the renderer thread. Renderer reset invalidates renderer-owned textures, not validated font bytes. Every texture owner must be notified/recreated on the render thread. Workers must be cancelled and joined before TTF/SDL teardown.

The open P0 lifecycle and test gates are recorded in `VISUAL_REBUILD_2026-12-14.md`; no flicker-free claim is made until the full matrix passes.

## Visual acceptance matrix

Each major screen requires:
- 1280×720 captures for Windows 98 RU/EN and SOCOMA RU/EN;
- idle, focused, pressed, selected, disabled, pending, confirmed and error states where applicable;
- empty/loading/stale/unavailable states;
- long Cyrillic/Latin labels and missing/loading/loaded artwork;
- modal open/close and focus restoration;
- six widget footprints;
- before/after image and geometry diff;
- controller/touch parity;
- exact-head host and native target CI;
- separate physical Switch assessment for clipping, font appearance, memory and frame pacing.

The audit in `FRONTEND_SCREEN_AUDIT.md` is a source map, not proof that the screens visually pass.


Semantic dialog actions use theme chrome roles. Destructive actions use the danger token and preserve readable selected/unselected states in both themes; application code must not infer the foreground from a fixed global white/black constant.
