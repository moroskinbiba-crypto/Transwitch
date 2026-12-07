# Stage 10 — Async queue reliability

## Scope

This increment hardens the SteamGridDB worker's bounded job queue. It does not change persistence formats, artwork paths, network protocols, rendering, or launch behavior.

## Confirmed issue

The service queue is bounded to eight jobs, but cache-prune requests shared the same capacity and had no deduplication. Repeated maintenance requests could occupy every queued slot. In that state, a new interactive search, asset load, preview, or apply request was rejected even though queued maintenance could safely be deferred.

This was a queue-priority defect, not an unbounded-memory defect: the queue had a hard cap, but its admission policy did not distinguish user-visible work from background maintenance.

## Implemented

- Added an SDL-independent bounded queue admission policy.
- Coalesced queued maintenance requests so only the newest pending maintenance job is retained.
- When interactive work arrives at capacity, it may evict queued maintenance work to reclaim a slot.
- Interactive jobs never evict other interactive jobs.
- Maintenance work cannot displace interactive work.
- Added deterministic host tests for coalescing, eviction, saturation and zero-capacity behavior.
- Wired the regression test into both native DeskNX and experimental HOME CI workflows.

## Cache read/prune coordination

- Added a non-blocking shared artwork-read lease used by the icon decoder for the full SteamGridDB file read/decode window.
- Cache pruning uses a non-blocking exclusive lease for each title-directory removal. If an icon decode is active, deletion is deferred to a later maintenance pass rather than waiting on the decoder or deleting an open file.
- User-triggered artwork deletion also defers when a decoder owns the read lease; it does not block the render thread.
- Added regression coverage for prune and clear operations while a decoder read lease is held.
- Prevented new search/asset requests from superseding an active two-phase Apply operation between preview and full-resolution cache commits.
- The lease is deliberately not taken by the render thread. A cache miss while pruning is in progress falls back to existing artwork sources for that decode request.

## SD lifecycle boundary confirmed

- The shared storage control plane initializes its mounted state from the startup `statvfs("sdmc:/")` probe and uses mount generations for serialized persistence commits.
- Storage free-space telemetry independently polls `statvfs` every 10 seconds on a background worker, but it only updates the telemetry snapshot; it does not currently update the storage control plane or trigger remount/recovery.
- SteamGridDB cache reads/writes and other SD-backed workers are not yet uniformly gated by mount generation. A removed card can therefore cause individual file operations to fail while the UI still holds stale mounted-state assumptions.
- This PR does not add periodic remounting. Safe recovery requires a dedicated storage-monitor lifecycle and cancellation/epoch contract for every SD-backed worker, not merely reusing the telemetry poll.

## Remaining audit areas

- Continue mapping every worker's owner lifetime, cancellation, queue bounds and shutdown path.
- Review SD mount-generation checks around cache and persistence I/O.
- Review stale completion handling when requests are superseded or the application backgrounds.
- Measure queue wait, decode and shutdown latency on real hardware.
- Do not interpret host/CI success as Switch hardware acceptance.
