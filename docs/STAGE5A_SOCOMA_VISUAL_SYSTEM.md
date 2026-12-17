# Stage 5B — SOCOMA glass design system

## Intent

SOCOMA is the modern translucent design system. It remains separate from Windows 98, which replaces the old 0.1 theme and retains its opaque silver bevelled desktop chrome. This stage establishes one semantic source for materials, colors, spacing, radii, typography and reusable component behavior.

## SOCOMA visual rules

- **Layered glass:** translucent dark-blue surfaces reveal the existing wallpaper/scene. Cards use a subtle top sheen, a thin cool border and restrained depth; modals and side panels use a stronger elevated material.
- **Consistent geometry:** 14 px card radius, 16 px panel radius, 18 px modal radius and 8 px modern button radius. These are tokens, not independent per-screen guesses.
- **Readable hierarchy:** Display 42 px, Heading 34 px, Subheading 26 px, Body 18 px, Caption and Metadata 10 px, with role-specific line heights and UTF-8 wrapping.
- **Technical header:** the technical top rail is translucent rather than an opaque band. Its accent rule, profile, indicators and tool buttons remain within the existing header layout.
- **Workspace frame:** the named workspace and persistent 6×3 grid sit on a shared glass panel. Existing empty cells remain visible; no grid or tile positions are changed by the visual system.
- **Widget language:** widget shells use the shared glass surface and a slim vertical accent rail. Focus glow is restrained and cached; dense tile grids avoid repeated multi-layer shadows.
- **Artwork:** game and Homebrew tiles continue using TileRenderer, full artwork, title scrim, badges, fit modes and their existing selection behavior. Glass UI chrome does not cover the artwork with a generic color tile.
- **Controls:** Glass and Chip buttons receive translucent material treatment. Solid and minimal actions keep their specific visual semantics. Active, focused, pressed and disabled states remain separate.
- **Overlays:** modal and side-panel shells use the elevated glass material. Their existing z-order and top-surface input ownership remain unchanged.
- **Vector icons:** the existing IconIds, SVG sources, cache and fallback rendering remain unchanged.

## Material boundary

The current SOCOMA effect is translucent tinted compositing plus a cached highlight ramp and a subtle inner stroke. It reveals the background but does not blur it. True Gaussian backdrop blur is deliberately deferred until cached scene capture can be implemented without per-frame readbacks and verified on the actual Switch renderer.

Windows 98 disables all glass materials. Its classic panels, bevels, square artwork frames, navy title bars and taskbar remain a separate paint path.

## Compatibility

- `themeIndex=0`: Windows 98 — teal background, silver bevelled chrome and classic controls.
- `themeIndex=1`: SOCOMA — dark translucent glass, modern rounded geometry and an accent-led technical rail.
- Accent color remains independently configurable.
- Existing saved workspace positions, artwork, widget configuration, desktop order, controller mappings and touch targets are preserved.
- The six supported tile footprints, 6×3 workspace and up to 12 desktops are not changed.

## Validation

Host tests cover theme separation, normalized design tokens, geometry limits and semantic typography. CI must compile both the standalone NRO and HOME applet. Physical Switch review remains required for visual balance, wallpaper contrast, RU/EN text wrapping, focus visibility, transparency settings and frame-time/memory cost. A successful build alone is not a hardware visual acceptance.
> **Historical / superseded (2026-12-14):** this document records an earlier visual-system iteration. It is not the active palette or styling specification. The replacement design is defined in [`VISUAL_REBUILD_2026-12-14.md`](VISUAL_REBUILD_2026-12-14.md). Persisted theme key `socoma` and theme index 1 are retained; only the visual implementation was replaced.

# Stage 5B — SOCOMA glass design system

## Intent

SOCOMA is the modern translucent design system. It remains separate from Windows 98, which replaces the old 0.1 theme and retains its opaque silver bevelled desktop chrome. This stage establishes one semantic source for materials, colors, spacing, radii, typography and reusable component behavior.

## SOCOMA visual rules

- **Layered glass:** translucent dark-blue surfaces reveal the existing wallpaper/scene. Cards use a subtle top sheen, a thin cool border and restrained depth; modals and side panels use a stronger elevated material.
- **Consistent geometry:** 14 px card radius, 16 px panel radius, 18 px modal radius and 8 px modern button radius. These are tokens, not independent per-screen guesses.
- **Readable hierarchy:** Display 42 px, Heading 34 px, Subheading 26 px, Body 18 px, Caption and Metadata 10 px, with role-specific line heights and UTF-8 wrapping.
- **Technical header:** the technical top rail is translucent rather than an opaque band. Its accent rule, profile, indicators and tool buttons remain within the existing header layout.
- **Workspace frame:** the named workspace and persistent 6×3 grid sit on a shared glass panel. Existing empty cells remain visible; no grid or tile positions are changed by the visual system.
- **Widget language:** widget shells use the shared glass surface and a slim vertical accent rail. Focus glow is restrained and cached; dense tile grids avoid repeated multi-layer shadows.
- **Artwork:** game and Homebrew tiles continue using TileRenderer, full artwork, title scrim, badges, fit modes and their existing selection behavior. Glass UI chrome does not cover the artwork with a generic color tile.
- **Controls:** Glass and Chip buttons receive translucent material treatment. Solid and minimal actions keep their specific visual semantics. Active, focused, pressed and disabled states remain separate.
- **Overlays:** modal and side-panel shells use the elevated glass material. Their existing z-order and top-surface input ownership remain unchanged.
- **Vector icons:** the existing IconIds, SVG sources, cache and fallback rendering remain unchanged.

## Material boundary

The current SOCOMA effect is translucent tinted compositing plus a cached highlight ramp and a subtle inner stroke. It reveals the background but does not blur it. True Gaussian backdrop blur is deliberately deferred until cached scene capture can be implemented without per-frame readbacks and verified on the actual Switch renderer.

Windows 98 disables all glass materials. Its classic panels, bevels, square artwork frames, navy title bars and taskbar remain a separate paint path.

## Compatibility

- `themeIndex=0`: Windows 98 — teal background, silver bevelled chrome and classic controls.
- `themeIndex=1`: SOCOMA — dark translucent glass, modern rounded geometry and an accent-led technical rail.
- Accent color remains independently configurable.
- Existing saved workspace positions, artwork, widget configuration, desktop order, controller mappings and touch targets are preserved.
- The six supported tile footprints, 6×3 workspace and up to 12 desktops are not changed.

## Validation

Host tests cover theme separation, normalized design tokens, geometry limits and semantic typography. CI must compile both the standalone NRO and HOME applet. Physical Switch review remains required for visual balance, wallpaper contrast, RU/EN text wrapping, focus visibility, transparency settings and frame-time/memory cost. A successful build alone is not a hardware visual acceptance.
