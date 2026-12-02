# Stage 5A — SOCOMA as an independent visual system

## Intent

SOCOMA is a standalone flat modular visual system, not a recolour of Windows 98. Windows 98 replaces the former 0.1 Frosted Glass theme and uses a separate classic desktop visual grammar.

## SOCOMA visual rules

- **Flat geometry:** cards, workspace panels and modal surfaces use rectangular fills and thin borders instead of translucent rounded-glass surfaces.
- **Action grid:** all buttons use a consistent compact corner radius (maximum 4 px), solid surface variant and explicit accent border for active/focused state. Inactive actions remain visible as grid cells rather than disappearing.
- **Technical top rail:** the header has a dark full-width band, accent rule and a compact Transwitch mark. Existing tool positions, input mappings and touch targets are retained.
- **Workspace frame:** the desktop uses a flat framed surface, a named workspace header and a persistent 6×3 cell grid. Empty cells remain visible without entering edit mode.
- **Tile language:** widget tiles use flat surfaces, thin outlines and a vertical accent rail. Game and homebrew tiles keep their full-cover artwork and existing title overlay; they do not inherit widget styling.
- **Command footer and dock:** the existing footer actions, workspace tabs, add/menu/edit controls use the same square button policy, giving the navigation a segmented grid appearance.
- **System overlays:** SOCOMA modal and side-panel surfaces use the same flat treatment. Windows 98 uses its own silver bevelled surfaces and classic buttons across the launcher chrome.
- **SVG assets:** existing semantic IconIds, SVG sources, cache and fallback rendering remain unchanged.

## Compatibility and non-goals

- `themeIndex=0` selects Windows 98: teal desktop, silver bevelled chrome, navy title bars, square artwork frames and classic taskbar.
- `themeIndex=1` selects SOCOMA: flat dark panels, compact square controls, accent rails and segmented workspace navigation.
- The accent colour remains independently configurable.
- The patch does not move interaction targets or change controller/touch action routing.
- Existing saved workspace positions, artwork, widget configuration and desktop order are not migrated or reset.
- This is a visual-system implementation increment, not a claim that every settings subpage has been independently art-directed. Dialogs and system panels inherit their selected theme's surface/button rules; detailed per-screen composition can continue in later increments.

## Validation

CI must compile the standalone NRO and HOME applet and run the repository host tests. Physical Switch review is still required for visual balance, font metrics, focus visibility and touch target ergonomics. No hardware validation is claimed by the code change alone.
