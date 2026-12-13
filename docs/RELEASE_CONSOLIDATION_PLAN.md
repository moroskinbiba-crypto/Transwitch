# Transwitch release consolidation plan

**Operational journal and mandatory agent update protocol:** [docs/DEVELOPMENT_PROGRESS.md](DEVELOPMENT_PROGRESS.md)  
**Working integration line:** `main → UX Stages 1–8 → Stages 9–11 → widget Wave A → font stability → design system → theme modules`  
**Current integration PR:** #89  
**Safety rule:** keep `main` unchanged until the stacked release candidate passes exact-head CI, code review and the hardware acceptance gates below. Never merge historical stage branches merely because their names look sequential.

## 1. Repository topology and integration policy

- PRs #72–81 form the UX/interaction stack. PR #82 adds async queue reliability; #83/#85 provide the widget audit/specification; #86 implements the first widget wave; #87 hardens typography; #88 establishes shared design materials; #89 extracts independent static theme modules.
- PR #84 is a parallel widget audit branch, not a parent of the release stack. Reconcile its unique findings with #83/#85; do not merge both specifications blindly.
- Stages 4A–4C and 5A were assembled into unified preview PR #69 and merged into `main`. Do not re-merge the old #63–68 branches. Preserve the current production baseline and address only gaps demonstrated by the current audit.
- Stage 2A and Stage 3A/3B helpers are present in the unified baseline and their host tests run in the current CI. Their roadmap is still open: production backend state ownership, runtime SD lifecycle, complete data-domain migrations and hardware validation are not proven by those helper tests.
- All changes must be additive, migration-safe and bounded. Persisted enum/type IDs and existing file formats must remain compatible. Any migration must validate into a separate buffer, retain the original, and publish atomically.

## 2. Phase A — restore a green, reproducible candidate

1. Verify the exact PR #89 head and both workflows, not a sibling commit.
2. Fix compilation/test failures before adding feature work. Do not hide warnings by broad compiler-flag changes.
3. Review module registration, static link order, HOME applet entrypoint order and both native build targets.
4. Keep each follow-up scoped and tested; retain a clean base/head chain and avoid force-pushing over unseen work.
5. Keep PRs in Draft until their own acceptance criteria are met.

**Current finding (checked 2026-12-14):** the earlier `dockBounds` scope failure was corrected before the current PR #89 head. On exact PR #89 HEAD `a759d4f322736a2e4058e10071b25489f45b7c67`, Build DeskNX run `48728294451`, experimental HOME backend run `48728294433` and Nextendo overlay run `48728294448` completed successfully. This confirms that specific build checkpoint only; it does not replace current PR #90 exact-head CI or hardware review.

## 3. Phase B — finish UX and interaction integration

Review the complete #72–81 stack as one product flow, not as isolated geometry patches.

- Re-check controller dispatch and pointer ownership against the top `SurfaceManager` surface.
- Verify every visible button has a real action handler or is explicitly disabled with a reason; geometry-only tests are not proof of action behavior.
- Add/retain lifecycle cleanup for pointer captures, cancellation, modal close, focus/background and applet sleep/wake.
- Test modal parent/child restoration, focus restoration and state rollback after cancel/failure.
- Exercise Library → Favorites → Workspace, Settings → Media Picker → Settings, Workspace Picker → Workspace, SteamGridDB preview → apply/restore/cancel, and Tools → Diagnostics/Power/Arrange.
- Preserve the 44 px target contract, keyboard/controller parity, RU/EN copy and the 1280×720 logical layout.

## 4. Phase C — complete Stage 2 runtime stability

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
3. The catalogue worker captures the SD generation for each scan. Progress and final snapshots are published only while that generation still matches; validation and catalogue snapshot swap are protected by the same mount-transition lock, while large vector copies are prepared before taking locks. Stale scans retain the last-good catalogue and finish in an explicit stale state. The signed Nextendo cache checks generation during read/validation and publishes under the same mount-transition lock. In PR #90, internal catalogue cache writers were also moved behind one generation-aware callback and a single replacement contract: each scan gets unique temp names containing mount generation + scan sequence; the final SafeReplace backup/rename/rollback sequence obtains a ControlPlane lease while `storageCommitMutex` is held. This covers catalogue snapshots, game-name/timestamp caches, NRO metadata/directory manifests and Game/Homebrew icons. Bounded cancellation checkpoints were added to these cache readers (64 records per checkpoint), including the offline stale-cache fallback. A host test injects stale generations and rename/rollback failures. Additional worker hardening in PR #90: catalogue scan now has a shutdown stop flag and is joined before NS/account teardown; IconCache decoder no longer deletes corrupt files from its read worker; transient SteamGridDB preview deletion is queued off the render/input path and finalized through a generation lease under `storageCommitMutex`. Shutdown drains only owned preview cleanup callbacks after the service worker joins and no longer sweeps arbitrary preview files. These are narrow fixes, not complete SteamGridDB storage safety. Remaining: generation-aware prepare/open for catalogue temp files and idempotent `EnsureCacheDirectories()` mkdir; SafeReplace does not add a new fsync/`fsdevCommitDevice` durability barrier; SteamGridDbCache still has direct metadata/artwork temp writes + rename, clear/remove and prune/remove_all; network jobs need SD generation in addition to revision cancellation; font, background/icon, widget-provider and Nextendo workers still need a full cancellation/stale-completion/shutdown audit. Orphan preview/download temp files need a generation-aware maintenance pass. Only after every worker can quiesce safely may a coordinated remount state be introduced. Never perform filesystem/statvfs/network work on the render thread.
4. Add stable workspace IDs and migrate active selection without relying only on vector indices/names. Preserve old DESKNX layouts and active markers; use validated, atomic migration with backups.
5. Inventory and version each persistent domain before changing it: settings, history, favorites, calendar notes, game-name overrides, artwork/cache manifests and catalogue snapshots. Do not bulk-migrate unknown data.
6. Define backup/temp retention and crash-recovery rules; test every publish/rename/commit failure and corrupted primary/backup combination.
7. Keep migration audit output and never silently delete or overwrite recoverable user data.

## 6. Phase E — close Stage 4 workspace gaps

The unified preview already includes collision-aware move/resize, all six tile footprints and bounded artwork/text caches. Do not reimplement those algorithms.

- Preserve one placement policy for D-pad, touch and provider operations.
- Preserve atomic failure when no valid cell exists and never persist overlapping geometry.
- Verify all six tile footprints, desktop switching, reorder/rename, remove/restore, full-grid behavior and restart persistence.
- Rebuild artwork prefetch only on catalogue/layout/workspace context changes, not focus movement.
- Add stable workspace IDs through the Stage 3 migration before adding cross-workspace references.
- Profile queue latency, texture memory, frame time and workspace-switch latency on hardware.

## 7. Phase F — finish the 21-widget roadmap

The catalogue defines ten existing widget types and eleven proposed types. The first implementation wave adds Network Status and Controller Status; it does not complete all 21.

- Keep data providers separate from drawing. One provider serves all widget instances and publishes immutable snapshots with availability, source, timestamp, revision and error metadata.
- Persist type codes append-only; do not reuse legacy IDs or alias values.
- No fake values, guessed percentages, inferred offline states, or fabricated playtime/counts. Unknown, empty, stale, unavailable and error are distinct.
- Each implemented widget must define compact 1×1 value, all other five footprints, RU/EN overflow, loading/refreshing/stale/partial/empty/offline/unavailable/setup/error states where applicable, and action lifecycle.
- Implement proposed widgets only after their source and permission contract is confirmed. Friends presence requires real OAuth scope; power/system actions require supported Horizon adapters; unsupported metrics remain unavailable.
- Add provider snapshot, persistence, lifecycle, renderer-layout and command-result tests. Test all six sizes with real and unavailable snapshots.
- Keep provider polling bounded, coalesced, generation-aware and independent of render/focus frequency.

## 8. Phase G — finish theme-module migration

PR #88/#89 establish the shared design system and static Windows 98/SOCOMA modules. The migration is not complete while legacy screen-specific theme drawing remains in `main.cpp`.

1. Migrate one screen family at a time: Settings, Library/detail views, Tools, Quick Settings, diagnostics/power, pickers and remaining modal content.
2. Put appearance in semantic theme roles; keep navigation, hit testing, data, input and SDL resource ownership in the shared core.
3. Keep the registry stable (Windows 98 = 0, SOCOMA = 1); unknown persisted values fail safely to Windows 98.
4. Keep Windows 98 opaque/beveled and SOCOMA translucent/glass. Do not blend their design languages.
5. Add deterministic visual baselines at 1280×720 for both themes, RU/EN, focus/pressed/disabled states, modal nesting and all six widget sizes.
6. Keep blur deferred until a cached render-target implementation is profiled on real Switch hardware. No per-frame framebuffer readback or texture allocation.

## 9. Phase H — release and hardware acceptance

A green host suite or successful NRO build is not hardware acceptance.

- Publish a release candidate only from a named, immutable commit with build provenance and exact toolchain references.
- Run the standalone NRO path first. Test boot/restart, title launch/failure/return, Homebrew launch/exit, controller/touch, all dialogs, SD remove/reinsert, corrupt-save recovery, theme switching and widget providers.
- Test sleep/wake while idle, in a game, during Homebrew and during modal/async work.
- Exercise both themes, Russian/English, all widget sizes, font switching, SteamGridDB online/offline and low-memory/low-storage paths.
- Record firmware, Atmosphère, libnx, artifact SHA, logs, screenshots, frame-time and memory metrics. Keep qlaunch/ECS tests on a recoverable test setup with a full SD backup and known stock recovery path.
- Do not label the release stable or install-ready until all blocking cases pass or are explicitly documented as unsupported.

## 10. Definition of done

The consolidation is complete only when:
- the stacked UX/widget/theme branches are reconciled without duplicate or abandoned implementations;
- exact-head host, standalone NRO and HOME/backend CI are green;
- all persistent formats have compatibility tests and safe migration/recovery rules;
- production runtime transitions have one tested owner;
- all 21 widget entries are either implemented to their contracts or explicitly removed from the supported roadmap with a documented reason;
- both themes pass deterministic visual review and retain input geometry;
- physical Switch acceptance has evidence for the supported firmware/toolchain matrix;
- a versioned release candidate and recovery instructions are published.

No hardware verification, OAuth permission, unsupported Horizon capability or successful CI result may be inferred when it has not been observed.
