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

## Remaining audit areas

- Continue mapping every worker's owner lifetime, cancellation, queue bounds and shutdown path.
- Review SD mount-generation checks around cache and persistence I/O.
- Review stale completion handling when requests are superseded or the application backgrounds.
- Measure queue wait, decode and shutdown latency on real hardware.
- Do not interpret host/CI success as Switch hardware acceptance.
