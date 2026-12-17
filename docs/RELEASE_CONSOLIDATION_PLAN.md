# Transwitch release consolidation plan

**Operational journal and mandatory agent update protocol:** [docs/DEVELOPMENT_PROGRESS.md](DEVELOPMENT_PROGRESS.md)  
**Working integration line:** `main → UX Stages 1–8 → Stages 9–11 → widget Wave A → font stability → design system → theme modules`  
**Current code integration head:** PR #100. Frontend Overhaul PR #103 is stacked directly on #100 so it inherits the exact-head compiler/test corrections; #101/#102 were superseded after a stale branch ancestry was detected. Keep #86 → #87 → #88 → #89 → #90 → #96 → #97 → #98 → #100 → #103 intact.  
**Documentation reconciliation:** PR #103 carries the reconciled release plan, development journal, canonical product specification, frontend screen audit and initial typography hardening in one branch based on PR #100.  
**Safety rule:** keep `main` unchanged until the stacked release candidate passes exact-head CI, code review and the hardware acceptance gates below. Never merge historical stage branches merely because their names look sequential.

## 1. Repository topology and integration policy

- PRs #72–81 form the UX/interaction stack. PR #82 adds async queue reliability; #83/#85 provide the widget audit/specification; #86 implements the first widget wave; #87 hardens typography; #88 establishes shared design materials; #89 extracts independent static theme modules.
- PR #84 is a parallel widget audit branch, not a parent of the release stack. Reconcile its unique findings with #83/#85; do not merge both specifications blindly.
- Stages 4A–4C and 5A were assembled into unified preview PR #69 and merged into `main`. Do not re-merge the old #63–68 branches. Preserve the current production baseline and address only gaps demonstrated by the current audit.
- Stage 2A and Stage 3A/3B helpers are present in the unified baseline and their host tests run in the current CI. Their roadmap is still open: production backend state ownership, runtime SD lifecycle, complete data-domain migrations and hardware validation are not proven by those helper tests.
- All changes must be additive, migration-safe and bounded. Persisted enum/type IDs and existing file formats must remain compatible. Any migration must validate into a separate buffer, retain the original, and publish atomically.

## 1.1. Canonical product specification

`docs/GLOBAL_PRODUCT_TECHNICAL_UI_UX_SPEC.md` is the single normative product/backend/UI-UX target document carried by PR #103. It consolidates the strongest requirements from the overlapping draft specifications #91, #92 and #93 and explicitly distinguishes the release-candidate state from `main`. PRs #91 and #92 are superseded; PR #93's specification is incorporated here. Do not merge the three competing drafts independently or maintain parallel widget counts. Historical audits and widget catalogues remain supporting material only when they do not conflict with the canonical specification.

## 2. Phase A — restore a green, reproducible candidate

1. Verify exact PR #100 HEAD `686b40794273702d44f0836227ae45552f9a685d` and its target build; verify PR #97 exact HEAD `6c3d59f48cb36a4eb0c326814b9e92f5c9d1c5ce` and PR #96 exact HEAD `52b0d264a49dd891d9760c01a7daca061ff531b1` remain unchanged.
2. Fix compilation/test failures before adding feature work. Do not hide warnings by broad compiler-flag changes.
3. Review module registration, static link order, HOME applet entrypoint order and both native build targets.
4. Keep each follow-up scoped and tested; retain a clean base/head chain and avoid force-pushing over unseen work.
5. Keep PRs in Draft until their own acceptance criteria are met.

**Current finding (checked 2026-12-14):** PR #96 exact HEAD `52b0d264a49dd891d9760c01a7daca061ff531b1` passed backend CI run `49226388994`, including native standalone NRO, HOME applet, hbloader, qlaunch backend and installer bundle. PR #97 exact HEAD `6c3d59f48cb36a4eb0c326814b9e92f5c9d1c5ce` passed its target build in run `49227318946`; it remains a data contract only and is not wired into production qlaunch. PR #98 subsequently advanced to exact HEAD `50fd70cba32e6fa4b890c34744ea11339d0dc988` with a workflow-trigger update. Exact-head runs `49228783643` (standalone) and `49228783435` (experimental HOME) both failed: `tests/widget_config_test.cpp` has a conflicting `legacy` declaration/type mismatch, and target compilation reports const-conversion errors in `FontRenderer.hpp` at `SDL_AtomicGet`. PR #100 fixes both issues; its exact-head PR runs `49244452918` and `49244452954` are the required validation gates. The rerun of the older d3f8 SHA is not validation of 50fd or #100. None of these CI results is hardware acceptance.

## 3. Phase B — finish UX and interaction integration

Review the complete #72–81 stack as one product flow, not as isolated geometry patches.

- Re-check controller dispatch and pointer ownership against the top `SurfaceManager` surface.
- Verify every visible button has a real action handler or is explicitly disabled with a reason; geometry-only tests are not proof of action behavior.
- Add/retain lifecycle cleanup for pointer captures, cancellation, modal close, focus/background and applet sleep/wake.
- Test modal parent/child restoration, focus restoration and state rollback after cancel/failure.
- Exercise Library → Favorites → Workspace, Settings → Media Picker → Settings, Workspace Picker → Workspace, SteamGridDB preview → apply/restore/cancel, and Tools → Diagnostics/Power/Arrange.
- Preserve the 44 px target contract, keyboard/controller parity, RU/EN copy and the 1280×720 logical layout.

## 4. Phase C — complete Stage 2 runtime stability

**Current blocking state:** PR #96 removes Nextendo; PR #97 begins the pure adapter contract but does not integrate `BackendMachine` into production qlaunch. The existing sysmodule state owner remains authoritative. The next gate is a complete adapter/action mapping and old-vs-new event parity suite.

The existing operation gate, lifecycle policies and sleep/wake tests are foundations. They do not make the host-testable `BackendMachine` the production transition owner.

1. Map all production AM/applet/PM/ECS events and their current state mutations.
2. Define a single explicit transition model and invariants; use a thin Horizon adapter for service calls.
3. Route production transitions through that model incrementally. Do not replace the sysmodule loop in one large rewrite.
4. Make launch, return-to-game, close, Homebrew, sleep, wake, HOME dismissal and watchdog teardown idempotent under duplicate/out-of-order notifications.
5. Keep the pending-operation gate and holder close barrier as the only owner of deferred close operations.
6. Extend fault-injection tests for service unavailable, failed start/stop, stale holder, duplicate notification, timeout, SD removal and shutdown.
7. Keep qlaunch/ECS replacement experimental; do not claim production HOME replacement readiness from compilation alone.

## 5. Phase D — complete Stage 3 storage and migration safety

Current shared workspace transactions, SD commit arbitration and schema migration are useful foundations. The remaining work is cross-domain lifecycle safety.

1. The first fail-closed monitor increment is in place: two consecutive `statvfs` failures latch the active SD unavailable, advance its generation and stop future commits; it does not auto-remount.
2. A first generation-aware write guard is now wired into the asynchronous settings, workspace snapshot/active-marker and auxiliary persistence paths (favorites, history, notes, game-name overrides and artwork/cache saves). Each worker captures the active SD mount generation at dispatch; stale work is rejected at transaction entry and commit/publish boundaries. This is a partial integration, not full worker-lifecycle completion.
3. The catalogue worker captures SD generation for each scan. Progress/final snapshots and catalogue cache writers are generation-guarded; cache readers have bounded cancellation checkpoints. Catalogue writers use unique generation+scan-sequence staging paths and SafeReplace backup/rollback under the ControlPlane lease while storageCommitMutex is held. Orderly shutdown cancels and joins the catalogue worker before NS/account teardown; IconCache decoder is read-only and no longer removes failed image files from its read path.

4. SteamGridDB cache safety was expanded in PR #90. Cache reads and mutations take a generation-scoped storage context; search/assets/preview/apply/prune jobs bind UI revision and SD generation. Final create-directory/replace/remove/remove-tree/restore operations are guarded by callbacks using storageCommitMutex + ControlPlane lease. Artwork and metadata writes use operation-specific staging files and retain rollback backups until metadata commit; clear marks the artwork inactive before deleting it. Cache accounting/prune is bounded and refuses to delete from partial/stale scans; deferrals are explicit. Preview decoding uses a worker-owned surface snapshot while texture upload remains on the render thread. Host tests for generation-safe publication/rollback and SteamGridDB cache behavior pass on PR #90 code HEAD 01bb7fad0bcd4a83a96b7504bf14a41e4f12732e.

5. Remaining storage risks: staging file contents are still written before final guarded publication, so no automatic remount may be introduced until an explicit prepare/open ownership contract and quiescence barrier exist. SafeReplace does not provide a new fsync/fsdevCommitDevice durability barrier. Old orphan preview/download temp files need a bounded generation-aware maintenance pass. Font, background/icon, widget-provider and telemetry workers still require a full stale-completion/cancellation/shutdown audit. Never perform filesystem/statvfs/network work on the render thread.
1. Add stable workspace IDs and migrate active selection without relying only on vector indices/names. Preserve old DESKNX layouts and active markers; use validated, atomic migration with backups.
2. Inventory and version each persistent domain before changing it: settings, history, favorites, calendar notes, game-name overrides, artwork/cache manifests and catalogue snapshots. Do not bulk-migrate unknown data.
3. Define backup/temp retention and crash-recovery rules; test every publish/rename/commit failure and corrupted primary/backup combination.
4. Keep migration audit output and never silently delete or overwrite recoverable user data.

## 6. Phase E — close Stage 4 workspace gaps

The unified preview already includes collision-aware move/resize, all six tile footprints and bounded artwork/text caches. Do not reimplement those algorithms.

- Preserve one placement policy for D-pad, touch and provider operations.
- Preserve atomic failure when no valid cell exists and never persist overlapping geometry.
- Verify all six tile footprints, desktop switching, reorder/rename, remove/restore, full-grid behavior and restart persistence.
- Rebuild artwork prefetch only on catalogue/layout/workspace context changes, not focus movement.
- Add stable workspace IDs through the Stage 3 migration before adding cross-workspace references.
- Profile queue latency, texture memory, frame time and workspace-switch latency on hardware.

## 7. Phase F — finish the 20-widget roadmap

The reconciled catalogue defines nine retained baseline widget types and eleven proposed types. Network Status and Controller Status are local/system-backed capabilities; the retired Nextendo integration is not a widget, provider or release dependency. This does not mean all 20 target widgets are implemented.

- Keep data providers separate from drawing. One provider serves all widget instances and publishes immutable snapshots with availability, source, timestamp, revision and error metadata.
- Persist type codes append-only; do not reuse legacy IDs or alias values.
- No fake values, guessed percentages, inferred offline states, or fabricated playtime/counts. Unknown, empty, stale, unavailable and error are distinct.
- Each implemented widget must define compact 1×1 value, all other five footprints, RU/EN overflow, loading/refreshing/stale/partial/empty/offline/unavailable/setup/error states where applicable, and action lifecycle.
- Implement proposed widgets only after their source and permission contract is confirmed. Friends remains DEFERRED until a separately approved provider, consent, permissions and privacy contract exist; do not retain or recreate a Nextendo dependency. Power/system actions require supported Horizon adapters; unsupported metrics remain unavailable.
- Add provider snapshot, persistence, lifecycle, renderer-layout and command-result tests. Test all six sizes with real and unavailable snapshots.
- Keep provider polling bounded, coalesced, generation-aware and independent of render/focus frequency. Network Status uses local Horizon/SystemTelemetry snapshots only.

## 8. Phase G — finish theme-module migration

PR #88/#89 establish the shared design system and static Windows 98/SOCOMA modules. The migration is not complete while legacy screen-specific theme drawing remains in `main.cpp`.

1. Migrate one screen family at a time: Settings, Library/detail views, Tools, Quick Settings, diagnostics/power, pickers and remaining modal content.
2. Put appearance in semantic theme roles; keep navigation, hit testing, data, input and SDL resource ownership in the shared core.
3. Keep the registry stable (Windows 98 = 0, SOCOMA = 1); unknown persisted values fail safely to Windows 98.
4. Keep Windows 98 opaque/beveled and SOCOMA translucent/glass. Do not blend their design languages.
5. Add deterministic visual baselines at 1280×720 for both themes, RU/EN, focus/pressed/disabled states, modal nesting and all six widget sizes.
6. Keep blur deferred until a cached render-target implementation is profiled on real Switch hardware. No per-frame framebuffer readback or texture allocation.

## 8.1. Phase G2 — Frontend Overhaul: visible product quality (P0/P1)

**Why this is a separate phase:** the shared renderer, semantic tokens and static theme modules are architectural foundations, not proof that the screens are visually finished. The user-facing result is currently below target; the font path is still reported unstable. Do not mark the frontend complete because VisualEngine/DesignSystem/ThemeRegistry compile or because a theme callback exists.


**Initial implementation checkpoint (PR #103):** per-string glyph availability is now checked before SDL_ttf rasterization; missing glyphs are routed to the bitmap fallback and memoized. The SD-card font package now pins the Google Fonts source commit and validates SFNT bounds plus Russian alphabet coverage. `docs/FRONTEND_SCREEN_AUDIT.md` maps the current monolithic screen painter and identifies the first Home slice. These changes are under exact-head CI and do not close the wider font lifecycle audit.

### G2.0 — establish a truthful visual baseline (P0)
1. Capture the current implementation inventory from `source/main.cpp`, `UiComponents`, `TileRenderer`, `FontRenderer`, theme modules and layout/input contracts. Initial source map: `docs/FRONTEND_SCREEN_AUDIT.md`.
2. Trace each visible screen and component to its actual painter, theme role, text path, focus state and hitbox owner. Mark SHARED / THEME-OWNED / LEGACY-BRANCH / MISSING; do not infer completion from docs.
3. Build a deterministic 1280×720 visual fixture set for Windows 98 + SOCOMA and RU + EN, starting with Home, Library, Settings, Tools, Quick Settings and modal stack. Use stable fixture data only in tests; never expose mock data in production.
4. Record current screenshots/known defects before changing appearance. Preserve input rectangles unless paired layout + controller + touch tests are updated.

### G2.1 — font reliability before visual polish (P0)
1. Reproduce the reported font failures on the exact candidate and identify whether the failure is load, fallback, glyph coverage, UTF-8 shaping/wrapping, cache invalidation, texture upload, renderer reset or worker lifecycle.
2. Audit `FontRenderer::initialize/shutdown`, shared Horizon font acquisition, `SDL_ttf` init, mutex/thread creation, cancellation/revision/SD generation, custom font promotion, lazy size warmup, cache generation and renderer replacement.
3. Guarantee a visible fallback for every supported language even if `plInitialize`, shared font retrieval, custom font validation, `TTF_OpenFontRW`, rasterization or texture upload fails. If the platform bitmap font cannot cover Cyrillic, ship/use a validated bundled fallback rather than silently dropping glyphs.
4. Verify required glyph coverage (RU/EN, punctuation, arrows, symbols used by controls) before activating a custom face; preserve the last known-good font until the replacement passes validation and a representative glyph probe.
5. Keep all SDL texture operations on the render thread; keep file reads off it. Bound queue length, work/frame and texture creation; reject stale revision/generation results; join workers deterministically.
6. Add regression tests for failure injection, missing shared font, missing Cyrillic glyphs, invalid/truncated font, repeated font switching, SD removal, renderer reset, cancellation during read, queue saturation and shutdown.
7. Add diagnostics that identify active face/fallback reason and counters without logging private paths or unbounded per-frame spam.
8. Ship the same runtime font assets with the native NRO artifact and tagged release archive; startup probes sdmc:/switch/DeskNX/media/fonts, so a bare NRO must not be presented as a complete font-capable installation.

### G2.2 — shared design system as the only component painter (P0)
1. Inventory all direct SDL drawing and theme-index branches in screen code.
2. Move remaining screen-specific appearance into semantic theme roles and shared components; keep navigation, hit-testing, commands and data ownership outside themes.
3. Define and use consistent component primitives for surface, card, button, chip, tab, toggle, slider, list row, badge, tooltip/help footer, dialog, empty/loading/error state and focus indicator.
4. Ensure each component has explicit idle/focused/pressed/selected/disabled/pending/error states; no fake affordances or invisible interactive regions.
5. Keep SOCOMA glass and Windows 98 classic bevel grammars separate. Do not make Windows 98 a recolored SOCOMA or SOCOMA a rounded Windows shell.

### G2.3 — screen redesign and migration (P0/P1)
Deliver each screen as a complete, reviewable slice, not a collection of tokens:
1. Home/workspace: hierarchy, header, desktop canvas, cover tiles, widgets, dock, empty cells and edit affordances.
2. Library: cover-led browsing, clear filters/sort/search, useful detail panel, empty/loading/error states.
3. Tools: purposeful action cards and consistent navigation.
4. Settings: category navigation and clear controls; no undifferentiated long settings list.
5. Quick Settings and diagnostics: compact status/action hierarchy and honest unsupported/error states.
6. Modal/picker families: consistent shell, focus restoration, safe bounds and action footer.
7. Widgets: useful information density across all six footprints, consistent shells and every data state.

For each slice: implement both themes; RU/EN; controller and touch; all relevant focus/pressed/disabled states; long text and missing artwork; exact 1280×720 geometry; visual fixture; tests; exact-head CI.

### G2.4 — motion, performance and polish (P1)
1. Add restrained time-based transitions only after static hierarchy is accepted.
2. Support reduced-motion/low-power behavior; animation never owns input timing.
3. Profile render calls, font opens/rasterization, texture upload/destruction, frame time and memory on Switch.
4. Avoid per-frame allocations, backdrop readback/blur and per-tile expensive shadows. Keep a solid fallback for every optional effect.

### Definition of done
- The six priority screens have reviewed before/after visual fixtures in both themes and both languages.
- No known P0 font failure; all required RU/EN glyphs render or use a visible deterministic fallback.
- No stale font job can replace a newer selection; worker cancellation and shutdown are tested.
- All migrated screens use shared semantic components; legacy drawing branches are inventoried and either removed or explicitly justified.
- Visual changes preserve real input geometry and controller/touch parity.
- Exact-head host + standalone + HOME CI is green where applicable; Switch performance and font behavior remain explicitly hardware-gated until tested.
- A screenshot/visual diff is attached to each screen slice PR. Build success alone is not visual acceptance.

## 9. Phase H — release and hardware acceptance

A green host suite or successful NRO build is not hardware acceptance.

**Available standalone test candidate (not a stable release):** PR #90 code HEAD `01bb7fad0bcd4a83a96b7504bf14a41e4f12732e`, PR merge commit `b34454061beafdf829b82ba2d9c6457bc9a96be3`. Build DeskNX PR run `49177345747` completed SUCCESS. The SD-card package artifact `DeskNX-sdcard` (ID `16702707279`) includes `switch/DeskNX/DeskNX.nro`, fonts, icons, README, provenance and SHA256SUMS; all 30 manifest entries were verified. The NRO-only artifact is `DeskNX-native-nro` (ID `16703031585`). This is a standalone Homebrew NRO test build and can be launched through Homebrew Menu; it does not replace qlaunch. Do not install the `DeskNX-system-experimental` artifact or enable a HOME override on a primary console. The HOME/qlaunch branch has passed CI compilation only and still needs a recoverable test-console acceptance pass.

- Publish a release candidate only from a named, immutable commit with build provenance and exact toolchain references.
- Run the standalone NRO path first. Test boot/restart, title launch/failure/return, Homebrew launch/exit, controller/touch, all dialogs, SD remove/reinsert, corrupt-save recovery, theme switching and widget providers.
- Test sleep/wake while idle, in a game, during Homebrew and during modal/async work.
- Exercise both themes, Russian/English, all widget sizes, font switching, local network states, SteamGridDB online/offline and low-memory/low-storage paths.
- Record firmware, Atmosphère, libnx, artifact SHA, logs, screenshots, frame-time and memory metrics. Keep qlaunch/ECS tests on a recoverable test setup with a full SD backup and known stock recovery path.
- Do not label the release stable or install-ready until all blocking cases pass or are explicitly documented as unsupported.

## 10. Definition of done

The consolidation is complete only when:
- the stacked UX/widget/theme branches are reconciled without duplicate or abandoned implementations;
- exact-head host, standalone NRO and HOME/backend CI are green;
- all persistent formats have compatibility tests and safe migration/recovery rules;
- production runtime transitions have one tested owner;
- all 20 target widget entries are either implemented to their contracts or explicitly removed from the supported roadmap with a documented reason;
- both themes pass deterministic visual review and retain input geometry;
- physical Switch acceptance has evidence for the supported firmware/toolchain matrix;
- a versioned release candidate and recovery instructions are published.

No hardware verification, OAuth permission, unsupported Horizon capability or successful CI result may be inferred when it has not been observed.
