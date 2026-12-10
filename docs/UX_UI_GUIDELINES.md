# DeskNX — UI/UX implementation notes

## Navigation
The persistent header contains Gallery, Settings and Pads only. Quick tools remain accessible through L3/controller navigation and a compact touch overflow button beside Pads; Minus retains the power menu. Remaining header space is reserved for console profile, Nextendo presence, clock and battery.

## Home workspace
The 6 × 3 workspace, up to 12 independent desktops, empty cells and current drag/resize mechanics are preserved. Game/NRO tiles retain full-bleed artwork, title overlay, 10 px corners and per-desktop Cover/Contain/Stretch modes. Widgets retain information-first layouts.


## Reusable component layer

Use `include/desknx/DesignSystem.hpp` and `source/UiComponents.hpp` as the single source for semantic materials, colors, radii, spacing, text roles and repeated controls. Shared surfaces use Glass, ElevatedGlass, Inset or Solid materials; buttons use Glass, Rail, Minimal, Chip and Solid variants. Active, focused, pressed and disabled states are resolved independently from input routing.

SOCOMA uses 14 px card, 16 px panel, 18 px modal and 8 px button radii, translucent tint surfaces, a cached sheen ramp, an inner hairline and restrained elevation. Windows 98 keeps opaque classic panels and bevel controls. The 44 px minimum touch target remains separate from the visible control bounds. Header, workspace shell, widget shells and shared modal surfaces now use the design-system contract; remaining direct-drawn Settings, Library and Tools subviews are an explicit migration backlog.

Component adoption must not change layout bounds, touch hit regions, controller mappings, keyboard ownership or game/homebrew launch routing. Keep icon textures and artwork on their existing caches; UI components must not perform file I/O or create textures from worker threads.
The selection-style setting must be honored by selected game/NRO tiles (outline, accent rail, pulse ring or corner brackets). Motion effects use short, time-based eased transitions and remain optional; the disabled state uses static focus treatment.

See `docs/DESIGN_SYSTEM.md` for the material, typography, spacing, weak-point and validation contract.

## Widgets

Widgets are UI components, never title-launch targets. A tile click is routed to a dedicated widget handler; it must not reach the game/NRO chain-load path. Keep widget actions safe when a feed or system statistic is unavailable.

Rendering must adapt to the actual tile footprint instead of drawing one fixed layout and clipping it. Supported footprints are 1×1, 2×1, 3×1, 2×2, 3×2 and 2×3. Compact tiles show a single useful datum/row, banners show a short summary, and larger/portrait tiles expose additional rows or detail. Keep text and progress bars inside the measured content bounds.

The Nextendo widget is a separate live-ranking component. It shows popular games sorted by the latest per-title player counts, merges regional variants into one game row, and opens a larger ranked list on activation. Do not invent player counts, label unknown title IDs with guessed game names, or keep expired online data visible. Ranking is prepared when a network snapshot arrives and the renderer reads a small fixed-size cache.


### System and storage data

The storage widget keeps SD free/total space and, at larger sizes, adds the number of installed titles, discovered Homebrew NROs and current-process memory usage/limit. These are local measurements; counts are refreshed with the catalogue/storage cadence.

The battery widget shows the Switch battery separately from the left and right Joy-Con. Joy-Con charge is read through libnx HID power information, whose battery level is a coarse 0–4 step value; show the step count and charging state rather than presenting it as a precise percentage.

The system widget shows both Horizon OS firmware and the running Atmosphère version. Query the latter through SPL/Exosphere config item 65000; show an unavailable state when the service/config cannot be read.

### Installed application versions

Show the installed control.nacp DisplayVersion in the library card and detail panel. Do not replace it with an online version guess. Use the Nintendo NS application-view NeedsUpdate flag only as update-status metadata: green means NS returned a view with no update hint, yellow means NS marks an update available, and muted means the update status is unknown. Never treat missing NS data as proof that an application is up to date.

## Application library
The library is an artwork-first 3 × 3 browser. Each card shows cover/icon, title and installed-version/update badge. The selected game's detail panel shows installed size from NS occupied-size metadata, the installed NACP DisplayVersion, fresh Nextendo per-title online players (or UNKNOWN when the title is not in the fresh feed), and PDM play/launch history. The installed version string is local; the NS flag only indicates update availability and is not a remote version comparison.

Game detail actions support persistent Rename and Choose icon. Rename is stored separately from NACP and reapplied after catalogue refresh. A one-off icon is stored under media/game-icons/<TITLEID>.<ext> and takes precedence over the selected icon pack. ZL/ZR are the controller shortcuts. The normal add-to-workspace library opens with Games selected; the dedicated widget picker retains its Widgets filter.

Search, filter, sort and rescan actions remain available. Scanning stays asynchronous and does not delay the first desktop frame. Game occupied-size data is collected in the background and stored in the catalogue cache; live player counts use the existing Nextendo feed and show UNKNOWN rather than inventing zero when the feed is stale or the title is not listed.

## Settings

Launcher Settings is divided into four categories: Appearance, Workspaces, Library & Artwork, and System. The setting IDs and their existing actions are retained; only their navigation and presentation are grouped.

- Appearance: global wallpaper, custom font, icon pack, theme, accent colour, icon style, theme-owned header/dock styles, surface opacity, selection effect and motion mode.
- Workspaces: add widget, workspace management, Arrange Mode and the active workspace name with a direct route to its personal settings. Returning from that screen restores the category and selected row.
- Library & Artwork: SteamGridDB API key and library rescan.
- System: language, runtime diagnostics and Reset Appearance.

Controller L/R switches category; Up/Down moves within the selected category; Left/Right changes an adjustable value; A opens the selected action; B closes Settings. Touch category tabs switch groups. The settings list supports finger-owned vertical swipe selection; row taps activate on finger-up so beginning a scroll over an action does not open it accidentally.

The shared `SettingsCategoryLayout` contract defines tab, row, carousel and scroll geometry for both rendering and touch handling. Normal touch targets are 44×44 px; row gaps reject taps. Fixed-by-theme controls are displayed as read-only values. Reset Appearance opens a separate confirmation with Cancel as initial controller focus and explicitly states that desktop layout, installed games, launch history, favorites and user files remain untouched.

Settings remains behind Media Picker and Runtime Diagnostics when those child screens are opened from a setting. Library and Workspace Menu replace it because those surfaces are painted earlier in the current screen composition. The API key remains local in settings.ini; it is not exposed or transmitted by this settings screen.

## Constraints
The catalogue cache schema is now DESKNXCAT5 to store per-game occupied size. Custom game display names are stored separately in cache/game-overrides.tsv and individual game art in media/game-icons/. The existing asynchronous artwork cache and image-fit pipeline are reused. MP4/video wallpaper, animated covers, weather and temperature widgets remain unexposed until a decoder/platform API/network design is validated.


## Library and widget-editor touch geometry

The Library toolbar uses seven shared button bounds for both paint and touch dispatch. Toolbar chips are full-height 44 px controls in both Windows 98 and SOCOMA; the theme-specific toolbar Y offset is part of the shared geometry contract. The 3×3 artwork card positions and the 44×44 favorite-star hit area are also defined once and reused by drawing and touch handling.

The Widget Editor keeps its compact painted increment/decrement controls, but both receive separate 44×44 touch targets contained within the row. Row lookup excludes the 8 px gaps between rows. The close button also has a 44 px-high touch target. Controller behavior remains unchanged.


## Tools and modal collections — UX Stage 5

Tools is an eight-destination 4×2 grid: Library, Recent, Power, Arrange Mode, Widgets, Quick Settings, Favorites and Runtime Diagnostics. Its card hit regions are the same rectangles used for painting; directional focus follows the visible grid. Favorites and Diagnostics are direct Tools destinations.

Recent and Favorites use the shared `ModalListLayout`: nine 44 px rows per page, one shared selected index/scroll offset model, explicit Back and primary actions, and touch swipe scrolling. Favorites removal has a separate 44×44 target nested within the row; touch removal is committed on finger-up only when the gesture was not a scroll. An empty Favorites screen offers an explicit route to Library.

This closes the earlier first-page-only Favorites touch-index defect and the missing Recent list offset. The next UX increments still need to cover Settings categories and the other modal/picker surfaces; do not treat these two list surfaces as proof of full controller/touch parity across the application.
