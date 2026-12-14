> **ARCHIVED (2026-12-14):** Nextendo popular-games overlay described in this stage was retired and removed from source, tests, and CI in PR #96. This document is kept only as historical design/implementation context; the feature is not part of DeskNX.

# UX Stage 8 — Media Picker, Nextendo and SteamGridDB

## Scope

Unifies the modal list geometry and touch behavior for the media browser,
Nextendo popular-games overlay, and SteamGridDB artwork picker. Existing
filesystem discovery, API requests, account scope, artwork caching, preview,
and apply behavior are retained.

## Media Picker

- Replaces the twelve 30 px rows with an eight-row viewport of 44 px hit
  targets and 48 px spacing; all discovered entries remain reachable through
  the existing index/offset model.
- Back and Album controls are now 44 px high.
- Touch selection is committed on finger-up. A vertical swipe changes the
  selected entry and scroll offset but does not open or apply it.
- SD directory scans remain attached to explicit open/back/album actions and
  are not run from the rendering path.

## Nextendo

- Popular game rows use an eight-row, 44 px viewport with a shared scroll
  offset for controller and touch.
- The close and Client ID controls are 44 px high.
- Touch has one active finger owner; swipes move selection, while a tap only
  selects a row and keeps existing controller confirmation semantics.

## SteamGridDB

- Match rows, artwork tabs, cached-type rows, asset rows, and footer controls
  share geometry between renderer and touch hit testing.
- Match and asset list row hit areas are at least 44 px high. The asset list
  uses six visible rows to fit the preview panel without overlap.
- A single finger owns each touch gesture; taps activate a row or button and
  swipes scroll without triggering a selection action.
- Primary interface copy is localized in Russian and English.
- Network requests, SD cache reads, and artwork application remain in
  existing explicit actions; no such work is added to rendering.

## Validation

A host test validates row counts, spacing, gap rejection, list offsets, and
minimum control hit sizes for all three modal surfaces. Physical Switch
verification remains separate from CI.
