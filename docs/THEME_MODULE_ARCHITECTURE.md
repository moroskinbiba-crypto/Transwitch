# Frontend theme modules

DeskNX uses one frontend core with separately maintained visual themes. Screens,
widget data, navigation, focus, touch targets, controller routing and SDL resource
ownership remain in the core. A theme supplies palette, surface materials, radii,
bevel/elevation, focus glow and accent-rail rules through a semantic component API.

## Module layout

- `include/desknx/ThemeModule.hpp`: stable theme ids, component roles and registry.
- `source/themes/Windows98`: Windows 98 palette and raised/sunken bevel policy.
- `source/themes/SOCOMA`: SOCOMA glass palette, elevation and component styling.
- `source/themes/ThemeRegistry.cpp`: static lookup and legacy indices (Windows 98 = 0,
  SOCOMA = 1).
- `UiComponents`: shared SDL painter that resolves semantic component roles.

Both modules are statically linked into the NRO. No dynamic loader, filesystem theme
discovery, runtime plugin ABI or SDL calls inside theme definitions are introduced.

## Migration plan

1. Extract theme identities, design tokens and component policies into static
   modules; establish the registry and test the contracts.
2. Route all shared components through semantic roles, then move remaining
   screen-specific Windows 98 and SOCOMA drawing branches out of `main.cpp`.
3. Add per-theme typography roles and asset manifests without changing data
   ownership or doing texture work outside the render thread.
4. Add visual baselines at 1280x720 for both themes, RU/EN, every main screen,
   modal/focus state and all six widget sizes.
5. Validate frame pacing, memory, alpha behavior, touch and controller parity on
   physical Switch hardware.

## Constraints and known debt

The current migration intentionally preserves some legacy drawing code in
`source/main.cpp`; it will be removed screen by screen after common component
replacement is verified. Theme modules never own storage, networking, app launch,
input, hit testing, screen navigation or widget data. No framebuffer readbacks or
per-frame blur are permitted. Unknown theme ids/indices safely fall back to
Windows 98. Physical hardware validation remains required.


## Shared component integration

Common cards, modal surfaces, side panels, buttons and workspace-widget shells
now use `UiComponents` for both themes. Windows 98 no longer bypasses the common
painter for these components: its module supplies classic raised/sunken bevel
styles, while SOCOMA supplies glass/elevation and accent-rail rules. Geometry,
input ownership and screen composition remain shared.

 
## Theme-owned color treatment

Surface fill and edge tinting are semantic color treatments supplied by each
static theme module. The shared UI resolves those treatments through the active
module rather than branching on theme identity in screen code. Windows 98 keeps
the provided colors unchanged; SOCOMA applies its restrained cool tint while
preserving alpha. Data colors, status meaning and accent selection remain owned
by the shared UI and are not rewritten by a theme.

 
## Theme-owned shape classification

The Windows 98 dark-surface heuristic is now a pure theme-module decision. It
receives only a color and logical dimensions; the shared UiComponents painter
still owns all SDL work. The bevel painter uses batched edge rectangles, keeping
the old low-call-count rendering path. SOCOMA never classifies a rounded surface
as a Windows-style beveled panel. No hit target or layout geometry is changed.

 
## Theme-owned launcher chrome

Header band, workspace frame/titlebar, workspace grid accents, selected empty
cells, dock surface/backdrop and workspace tabs now resolve through semantic
chrome roles. The theme returns immutable visual tokens and flags only; the
screen still composes the same regions and the existing shared layout remains
the source of all hit targets. This makes theme-specific chrome changes local
to the corresponding module instead of spreading color and shape branches
through the screen renderer.

 
Header tool buttons, the compact brand badge and the profile surface also use
theme-owned chrome roles. Theme callbacks now carry colors, shape and accent
placement for these shells while preserving the same shared header geometry,
labels, icon identities, and input mappings.

 
## Theme-owned semantic typography

`TextRole` and the baseline scale now live in a dependency-light typography
contract shared by the UI and static theme modules. Each theme supplies its own
role resolver, currently matching the established metrics so this architectural
move does not silently resize existing screens. Screen text helpers query the
active theme; the font renderer, raster cache, UTF-8 wrapping and per-frame
texture budgets remain shared and unchanged.

 
## Theme-owned tile and widget presentation

Tile geometry remains in the workspace model and TileRenderer, but radius,
classic frame/focus behavior and the widget base surface now come from the
active theme contracts. The theme can change image-tile framing and widget
surface treatment without changing tile sizing, placement, hit testing, cover
fit or icon-cache behavior.

 
## Theme-owned Library surfaces

The Library's outer modal surface, branded header, toolbar chips, application
list well and detail side panel now receive their material, edge, radius and
text/accent colors from the active theme. The existing toolbar layout remains
the single source for chip hit rectangles; the status baseline is derived from
that layout rather than a theme-specific magic Y coordinate. Library data,
filters, sorting, card positions and input routing are unchanged.

 
## Theme-owned shared button edge and launcher backdrop

The SOCOMA idle button edge is now a component token, applied by the shared
button painter. Screen wrappers no longer inject a theme-specific border color
or radius. The launcher backdrop's solid-versus-gradient choice is also a
semantic theme role; the actual background palette and gradient renderer remain
shared, and no screen-level theme identity branch is needed for that decision.

 
## Theme-owned canvas palette

Canvas, gradient endpoints, primary/secondary text, accent and semantic status
colors now come from the module's DesignSystem. The shared palette adapter only
maps those tokens into legacy renderer variables; it no longer branches on
glassChrome or resets the selected theme. A transparent accent request means
"use this theme's default"; explicit user accents are passed through unchanged.
Canvas tokens were appended to ThemeTokens to preserve the existing four-field
aggregate compatibility contract.

 
## Theme-owned Settings presentation

Settings category cards, selected/unselected rows and the back control now use
dedicated semantic chrome roles. The same shared chromeSurface primitive
paints their material or classic bevel, while text/icon/accent tokens are
resolved from the active module. Destructive status color comes from the
theme's semantic danger token. Category ordering, RU/EN copy, row geometry,
carousel hit targets and all settings behavior remain unchanged.

 
## Theme-owned Tools menu

Tools menu cards, icon badges and the back control now resolve through the
same semantic chrome contract. Windows 98 receives opaque raised/sunken gray
surfaces and classic selection, while SOCOMA retains the dark glass card system.
The tool registry, labels, card dimensions, touch hitboxes and action handlers
remain in the shared application layer.


## Theme capability consumption

The active renderer now consumes the resolved design-system capabilities for
classic chrome and translucent surfaces. Settings no longer re-resolves a
legacy theme index to decide whether opacity controls are supported. This keeps
persisted indices and compatibility adapters at the registry boundary while
screen behavior reads the already-selected theme contract. Both the value
display and both settings input paths use the same capability, avoiding
keyboard/controller divergence.


## Shared accent-line painter

Theme accent rails are now painted by one `UiComponents` primitive. Theme modules own
line inset, thickness and a typed placement (top, bottom, outside-bottom or
explicit logical offset); screen code only supplies the existing visual bounds. This
removes repeated SDL drawing logic from `main.cpp` while preserving header,
workspace and dock hit geometry. The renderer remains allocation-free for these
rules and keeps all SDL calls on the render thread.

## Theme-owned Home footer

The workspace Home footer now resolves through the `WorkspaceFooter` chrome role instead of painting the same dark legacy card in both themes. Windows 98 supplies an opaque raised gray panel with black/gray text; SOCOMA supplies an elevated tinted-glass panel with a top accent rail. The shared screen keeps the existing footer bounds and touch/action rectangles, and uses the role's primary, secondary and accent text tokens for contrast. The module still returns immutable style data only; all SDL drawing remains inside `UiComponents` on the render thread.

## Frontend overhaul status — 2026-12-14

The theme modules and shared semantic component API are present, including theme-owned launcher chrome, Library/Settings/Tools surfaces and semantic typography. This is not equivalent to a finished frontend: the migration notes still identify legacy drawing in `source/main.cpp`, and the existence of a callback/role does not prove that every visible instance is routed through it.

The next migration must be driven by a screen inventory, not by adding more abstract roles. PR #102 begins the typography hardening path with a per-string glyph-coverage guard and a deterministic bitmap fallback for missing glyphs; full font lifecycle and hardware validation remain open. For every visible region record: source painter, shared component used, active theme callback, text role/font fallback, layout contract, focus owner, controller action, touch hitbox and screenshot fixture. Mark incomplete regions explicitly. Migrate one full screen at a time and preserve the common interaction/data path.

Acceptance is a four-way visual matrix (Windows 98/SOCOMA × RU/EN) at 1280×720, with representative focus/pressed/disabled states and modal overlays. Attach before/after fixtures and confirm hitbox parity. Windows 98 remains opaque, square and beveled; SOCOMA remains translucent, cool-tinted and softly elevated. Do not add a third theme or mix the grammars.


## Visual rebuild V0 — replacement profiles (2026-12-14)

The contents of `source/themes/Windows98/Windows98Theme.cpp` and
`source/themes/SOCOMA/SocomaTheme.cpp` have been replaced with new
Classic Workstation and Midnight Glass profiles. Their persisted identities,
static linking and appearance-only ownership rules are unchanged. The
normative palette/material/screen specification is
`docs/VISUAL_REBUILD_2026-12-14.md`.

This is a profile replacement, not proof that all screen blocks consume the
theme callbacks. Follow the source-to-component audit and visual acceptance
gates; do not mark the frontend complete based on module presence or CI alone.
