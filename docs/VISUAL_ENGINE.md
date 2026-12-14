# Transwitch Visual Engine 1.1 — shared design system

## Scope and non-goals

Visual Engine 1.1 is the native 2D rendering and component foundation for DeskNX / Transwitch, with a centralized theme/material and layout contract. It is built on the existing SDL2 renderer and does not introduce Unity, Godot, a browser runtime, WebKit, a second graphics context, or a second renderer.

This is a rendering foundation, not a replacement for the launcher application model. Input ownership, hit testing, workspace placement, application discovery, title launching, account selection, IPC, persistence and service polling remain in their existing subsystems. The engine receives bounds and visual state; it does not decide what a control does.

The engine remains shared by two independent visual systems: Windows 98 (which replaces 0.1) and SOCOMA. Theme policy selects the surface grammar; the renderer and interaction contracts stay common.

## Layered architecture

1. **SDL backend** — borrows the launcher's existing SDL_Renderer. The app still chooses accelerated + VSync first and SDL software rendering as a fallback.
2. **VisualEngine** — owns only small, ordinary SDL textures used for cached gradient ramps and a radial-alpha mask. It exposes renderer-neutral operations for fills, strokes, gradients, glows and soft shadows. No effect requires a render-target texture or framebuffer capture.
3. **Design system** — `include/desknx/DesignSystem.hpp` combines semantic color tokens, typography roles, logical layout metrics and the theme's material grammar. `Windows 98` and `SOCOMA` are resolved independently; theme changes never alter input ownership or saved workspace data.
4. **UI components** — `UiComponents` renders Glass, ElevatedGlass, Inset and Solid materials, widget shells, buttons, progress bars and dividers. Components consume bounds + tokens + explicit state and remain independent from input handling.
5. **Content renderers** — text, SVG glyphs, game artwork and widget-specific values continue to use their bounded caches. They are progressively routed through the shared component contract without moving I/O into the draw loop.

## Rendering contract

- All SDL renderer calls and SDL texture creation/destruction run on the UI/render thread.
- Worker threads may read files, perform network requests and decode CPU-side image data, but must not create or mutate renderer textures.
- Rounded fills use fixed-capacity geometry spans and one SDL_RenderFillRects batch.
- Gradients use two lazily-created 256-sample ramps (vertical and horizontal), reused until endpoint colors change.
- Focus glow uses one lazily-created 96×96 radial alpha mask, tinted at draw time.
- Elevated soft shadows use the cached three-layer rounded silhouette treatment. SOCOMA glass also uses a cached vertical highlight ramp, outer stroke and inner hairline; widget grids omit repeated multi-layer shadows to protect frame time.
- The current glass treatment is translucent tint compositing over the existing scene. It is not Gaussian backdrop blur. There is no per-frame framebuffer readback or per-panel texture creation. Cached backdrop capture/blur remains deferred until renderer capability and physical Switch cost are measured.
- Modal backdrops stay on the normal logical window target. Modal composition must not switch render targets or modify SDL viewport/scale. It saves and restores draw color, blend mode and clip state around the scrim.
- All visible modal surfaces draw back-to-front. Only the top input-owning surface receives controller/touch input; lower parent surfaces remain visible under nested windows.
- Every primitive validates dimensions and tracks failures. Failure in an optional visual effect must not prevent input, state updates, launching or persistence.

## Tokens

`include/desknx/VisualTokens.hpp` defines the semantic surface/text/status colors, radius and spacing scales, icon sizes, minimum touch target, focus ring width, glow opacity and glass highlight colors. `include/desknx/DesignSystem.hpp` resolves those colors into the SOCOMA or Windows 98 material and layout profile. Normalization clamps values and preserves monotonic scales. The first four token fields remain compatible with existing aggregate initializers. Tokens are SDL-independent; conversion happens only at the rendering boundary.

## UI component contract

- **Surface** — semantic material (`Glass`, `ElevatedGlass`, `Inset`, `Solid`), fill, real one-pixel stroke, optional inner hairline and elevation. The stroke must not tint the entire interior.
- **Widget surface** — shared surface plus a restrained accent rail and optional radial focus glow. Widget contents remain data-specific.
- **Button** — Glass, Rail, Minimal, Chip and Solid variants. Active, hover, focus, pressed and disabled are independent presentation states. The input/controller code owns all actions and hitboxes.
- **Progress bar** — bounded normalized progress, themed track/fill and rounded ends.
- **Divider** — one-pixel semantic separator.
- **Artwork tile** — shared desktop/library renderer for image destination, cover/contain/stretch fit, clip save/restore, cached rounded-corner mask, title scrim and badge shells. Tile model identity, text shaping, selection actions and input hitboxes remain in the launcher.
- **Modal surface / dialog surface** — common token-driven elevated containers for modal panels and confirmation dialogs.

## Performance and memory budgets

- Gradient cache: at most two small SDL textures, each 256×1 or 1×256.
- Glow cache: one 96×96 RGBA texture.
- No per-frame allocation in primitive rendering.
- No renderer-thread file reads, image decodes, network operations or font file parsing.
- Effects are opt-in at component call sites and must have a non-effect fallback.
- Track filledRectCalls, rounded batches, outlines, gradient draws/rebuilds, texture draws, radial glows, shadow layers and failures per frame.
- Frame-time and memory acceptance must be measured on physical Switch hardware before increasing shadow layers, icon cache limits, or introducing blur.

## Rollout and acceptance gates

### VE-1 — primitives and tokens

- [x] Shared semantic token contract and normalization.
- [x] Cached vertical and horizontal gradient primitives.
- [x] Cached radial glow mask.
- [x] Multi-layer soft shadow without render targets.
- [x] Unified surface/widget/button/progress/divider component API.
- [x] Central design-system profiles for SOCOMA glass and Windows 98 classic chrome.
- [x] Semantic typography scale for Display, Heading, Subheading, Body, Caption and Metadata.
- [x] Host tests for theme material separation and design-layout normalization.
- [x] Pure host tests for token normalization and button paint states.
- [x] Current-branch native standalone NRO build.
- [ ] Current-branch HOME applet build completion.
- [ ] Physical Switch visual and frame-time verification.

### VE-2 — content and layout migration

Status: in progress.

- [x] Add a dedicated TileRenderer component for artwork surfaces, elevation and title scrims.
- [x] Replace flat game-title strips with cached vertical alpha gradients.
- [x] Extract tile label sizing into SDL-independent measured layout rules and host tests.
- [x] Preserve the current cover/contain fit policy, rounded-corner mask, tile geometry and selection/input hitboxes.
- [x] Move image fit, clipping, rounded-corner masking and reusable badge shells behind TileRenderer.
- [x] Migrate library game/homebrew artwork cards to the same TileRenderer contract.
- [x] Add host coverage for cover/contain/stretch math and library-card title layout.
- [ ] Add rendered screenshot fixtures for all tile sizes in Windows 98 and SOCOMA.
- [ ] Verify cover crop, label contrast, focus and selection styles in both themes on console.

### VE-3 — windows and motion integration

- [x] Reuse shared modal/dialog surface shells across current windows.
- [x] Draw visible surfaces in registered z-order while keeping input on the top owner.
- [x] Keep modal scrim on the normal logical target and preserve renderer state without viewport/scale switching.
- [ ] Standardize transitions and reduced-motion behavior.
- [ ] Add automated open/close/reopen cycle tests where the state can be isolated from SDL.
- [ ] Verify full open/close/reopen loops and applet return on physical Switch.

### VE-4 — runtime validation

- [ ] Capture per-frame renderer metrics and texture counts on Switch.
- [ ] Measure 1×1, 2×1, 2×2, 3×2 and 2×3 tile/widget layouts.
- [ ] Test memory pressure, missing SD assets, software renderer fallback and sleep/resume.
- [ ] Only after these gates, consider additional theme concepts.

## Explicitly deferred

True Gaussian backdrop blur, shader effects, framebuffer capture, OpenGL ES/Vulkan migration, additional theme concepts, wholesale screen-by-screen redesign of Library/Settings and changes to application/backend behavior remain deferred. The new design system provides shared materials and tokens first; the remaining direct-drawn views must be migrated incrementally and validated with screenshots and real-console measurements.


## Current theme profiles — 2026-12-14

The earlier VE 1.1 palette examples are historical. The two static theme
modules were replaced with the Classic Workstation Windows 98 profile and the
Midnight Glass SOCOMA profile. Their exact appearance contract is documented
in `docs/VISUAL_REBUILD_2026-12-14.md`. The rendering architecture and
performance constraints in this document remain: one SDL renderer, all
renderer-owned textures on the render thread, no framebuffer readback, no
unbounded per-frame allocation and no second rendering engine.

VE content migration, four-way visual fixtures, full typography lifecycle and
physical Switch acceptance are still open. Theme profile code is not a
substitute for screen-level visual acceptance.
