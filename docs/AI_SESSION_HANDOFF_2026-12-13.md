> **RETIREMENT NOTICE (2026-12-14):** All Nextendo/presence/catalogue statements in this 2026-12-13 handoff are historical. The integration was removed in follow-up PR #96; do not restore those tasks or dependencies. Use `docs/DEVELOPMENT_PROGRESS.md` and the current widget specs.

# Transwitch / DeskNX — нейросетевой handoff и план продолжения

> **АКТУАЛЬНОСТЬ:** для актуального состояния, последних изменений, точных HEAD/CI и обязательной инструкции обновления сначала читай `docs/DEVELOPMENT_PROGRESS.md`. Этот handoff сохранён как исторический снимок и может содержать устаревшие SHA и следующий шаг. При расхождении приоритет у `DEVELOPMENT_PROGRESS.md` и текущего GitHub.

> Назначение: этот файл предназначен для передачи работы следующему чату/AI-агенту. Сначала прочитай его целиком, затем сверь актуальное состояние GitHub и исходников. Считай этот документ checkpoint'ом, а не заменой проверки репозитория.
>
> Срез состояния: 2026-12-13. Последний проверенный кодовый HEAD ветки runtime: `8aa7068c5d64ee1086ea0f5dd8ffaa5c5a953150`. После него добавляется только этот handoff-документ; функциональный кодовый baseline не меняется.

---

## 0. Инструкция следующему агенту

Продолжай работу над существующим репозиторием `moroskinbiba-crypto/Transwitch`, а не создавай новый проект и не переписывай приложение с нуля.

Рабочая модель:

1. Перед любым изменением получи актуальные PR #89 и #90, их head/base SHA, статус и Actions именно для текущих HEAD. Не полагайся только на сохранённые в этом документе SHA: они могут устареть после следующей сессии.
2. Прочитай этот файл, `docs/RELEASE_CONSOLIDATION_PLAN.md` и `docs/BACKEND_RUNTIME_EVENT_MAP.md`. Затем изучи реальные затронутые исходники и тесты.
3. Продолжай по приоритетам из раздела 8. Сначала устраняй найденные дефекты текущего слоя, затем расширяй функциональность.
4. Не меняй `main` напрямую. Не сливай draft PR и не закрывай ветки ради упрощения графа. Сохраняй dependency-safe стек PR #89 → PR #90, пока не выполнены критерии приёмки.
5. Не делай механический массовый рефакторинг системного backend. Не включай `BackendMachine` как второго владельца состояния параллельно с существующим `g_BackendState`.
6. Нельзя объявлять этап завершённым только потому, что CI собрал NRO или qlaunch. Отдельно фиксируй host tests, native build, package artifact и реальный тест на Switch.
7. Изменения должны быть малыми, проверяемыми и с тестами. После каждого логического блока — review diff, проверка всех call sites, exact-head CI.
8. Не генерируй фиктивные данные/возможности. Unknown ≠ 0; unsupported/offline/stale/empty/error — разные состояния.
9. Не переноси filesystem, network, Horizon service calls, image decode или SDL texture work в render loop. SDL texture операции — только render thread.
10. Не спрашивай пользователя повторно о контексте, уже записанном здесь. Пользователь ожидает самостоятельного продолжения и краткого отчёта только после фактической работы.

Если обнаружен конфликт между этим документом и актуальным кодом/GitHub, приоритет у актуального кода и GitHub. Исправь этот документ отдельным commit, чтобы handoff снова соответствовал реальности.

---

## 1. Проект и неизменяемые архитектурные ограничения

- Продукт: нативный Nintendo Switch launcher DeskNX / Transwitch на C++ / SDL2 / libnx. Главный standalone artefact — NRO; отдельная экспериментальная HOME/qlaunch system backend сборка.
- Это НЕ веб-приложение. Не возвращать `app.htdocs/index.html`, React, WebKit или web offline/show путь.
- Один графический движок, один SDL renderer, один input ownership model. Не добавлять конкурирующие renderer/window/input frameworks.
- Логическое разрешение UI: 1280×720, 16:9.
- Workspace: сетка 6×3, до 12 рабочих столов, пустые ячейки допустимы.
- Валидные footprint плиток: 1×1, 2×1, 3×1, 2×2, 3×2, 2×3. 2×3 нельзя потерять при изменениях grid/editor.
- Games, Homebrew NRO и Widgets — разные сущности; Widget никогда не запускается через game/NRO launch path.
- Две дизайн-темы: Windows 98 и SOCOMA. Не смешивать их визуальные языки. Theme id/index совместимость: Windows 98 = 0, SOCOMA = 1. Accent — отдельная настройка.
- RU/EN обязательны. Проверять кириллицу, переносы, обрезку строк и фактические размеры шрифта.
- Theme module не владеет данными, навигацией, input/hit testing, сетями, storage или launch logic.
- Никаких filesystem/statvfs/network/NS/HID calls, парсинга больших файлов или image decoding внутри draw/render.
- Не показывать Sleep, Friends Online, OAuth-only или другие unsupported actions как реально работающие до наличия backend/API/permission.
- Не выдавать неизвестные значения за ноль, ложный статус или синтетическую telemetry.

---

## 2. GitHub topology и зафиксированное состояние

Репозиторий: `https://github.com/moroskinbiba-crypto/Transwitch`

### main

Последний проверенный SHA ветки `main`:

`670876495a91cd62416fd0328a0b4c9568e60ac0`

В этой сессии main не изменялся.

### PR #89 — Theme Modules Foundation

- PR: `https://github.com/moroskinbiba-crypto/Transwitch/pull/89`
- Head branch: `architecture/theme-modules-foundation-20261210`
- Последний проверенный head: `a759d4f322736a2e4058e10071b25489f45b7c67`
- Base: `design-system/glass-foundation-20261210`
- Состояние при проверке: OPEN, DRAFT.
- Назначение: отдельные static theme modules Windows 98 и SOCOMA, Registry, DesignSystem, ThemeVisualPolicy, typography и semantic chrome/component styling.
- Важно: это stacked integration branch, не main. Не сливать отдельно от его родительской цепочки.

### PR #90 — Backend lifecycle hardening

- PR: `https://github.com/moroskinbiba-crypto/Transwitch/pull/90`
- Head branch: `runtime/backend-machine-idempotency-20261211`
- Последний проверенный функциональный HEAD: `8aa7068c5d64ee1086ea0f5dd8ffaa5c5a953150`
- Base: `architecture/theme-modules-foundation-20261210` (ветка PR #89).
- Состояние при проверке: OPEN, DRAFT.
- PR #90 stacked поверх PR #89; не менять base на main и не merge отдельно.

На HEAD `8aa7068c5d64ee1086ea0f5dd8ffaa5c5a953150` все три relevant workflows завершились SUCCESS:

1. Build DeskNX, PR event: run `48730825715`.
2. Build experimental DeskNX HOME backend, PR event: run `48730825792`.
3. Build experimental DeskNX HOME backend, push event: run `48730818562`.

Подтверждённые шаги Build DeskNX включали host tests, standalone NRO build, HOME library applet build и загрузку build artifacts. HOME/qlaunch workflow успешно прошёл host/runtime policy tests, собрал compatible libnx, Atmosphère libstratosphere, NRO/library applet, target-aware hbloader и qlaunch backend, затем создал experimental system bundle.

Это доказывает CI build/test, но НЕ доказывает установку bundle и запуск на физическом Switch. HOME library applet artifact помечается workflow как not install-ready; экспериментальный qlaunch bundle не объявлять production-ready.

PR #90 изменяет 6 файлов:

- `projects/common/include/desknx/BackendMachine.hpp`
- `projects/common/source/BackendMachine.cpp`
- `tests/backend_machine_test.cpp`
- `source/main.cpp`
- `docs/BACKEND_RUNTIME_EVENT_MAP.md`
- `docs/RELEASE_CONSOLIDATION_PLAN.md`

PR #89 содержит theme/design system foundation, StorageControlPlane, CI/build provenance и consolidation docs. Полный список текущих файлов получать через GitHub PR API, не копировать старый список из памяти.

---

## 3. Что реализовано в PR #89 — тема и общий UI foundation

Основные файлы:

- `include/desknx/ThemeModule.hpp`
- `include/desknx/ThemeVisualPolicy.hpp`
- `include/desknx/DesignSystem.hpp`
- `include/desknx/TypographyTokens.hpp`
- `source/themes/Windows98/Windows98Theme.cpp`
- `source/themes/SOCOMA/SocomaTheme.cpp`
- `source/themes/ThemeRegistry.cpp`
- `source/UiComponents.hpp`
- `source/TileRenderer.hpp`

Реализовано:

- Статический ThemeModule contract и ThemeRegistry; dynamic loading не вводился.
- Windows 98 и SOCOMA поставляются как отдельные статически связанные модули.
- Legacy indices сохранены: Windows 98 0, SOCOMA 1; неизвестные индексы откатываются на Windows 98.
- Семантические component/chrome roles для header, workspace, dock, Library, Settings, Tools, modal/shared surfaces, tiles/widgets.
- Theme-owned цвета, glass/bevel policy, radii, focus/elevation, accent-line positioning.
- Typography roles и общий UI painter остаются общими; тема задаёт токены, но не вызывает SDL.
- Общие поверхности/кнопки/widgets/modals/side panels перенаправлены через UiComponents.
- Добавлены module contract и visual policy tests.
- Исправлялась область видимости dock bounds в accent-line pass; этот compile issue был устранён в ранней истории PR #89.

Что НЕ завершено:

- В `source/main.cpp` ещё остаётся legacy screen-specific theme drawing. Документация прямо отмечает постепенную миграцию экран за экраном.
- Нужен visual baseline для обеих тем: 1280×720, RU/EN, все основные screens, modals/focus, все 6 widget sizes.
- На текущем исходнике Library header содержит hard-coded строку `SOCOMA / APPLICATION CONTROL` внутри ветки, зависящей от `drawSurface`. Проверить её для Windows 98; нельзя показывать branding SOCOMA при выбранной Windows 98.
- Перепроверить theme behavior через реальный screenshot/render artifacts, а не только token tests.
- Не ломать общую геометрию, input mapping, hitboxes и workspace layout ради темизации.

---

## 4. Что реализовано в PR #90 — backend policy и lifecycle hardening

### 4.1 Host-testable BackendMachine

В `projects/common/source/BackendMachine.cpp` и header добавлена/укреплена чистая policy state machine. Она не вызывает libnx/Horizon и может тестироваться на host.

Зафиксированные улучшения:

- Повторные и out-of-order `MenuClosed`, `AppExited`, `SleepFinished`, `BusyEnded` отклоняются; счётчик dropped events увеличивается.
- Дублированные lifecycle observations (`NoteMenuLaunching`, `NoteHbLaunched`, `NoteHbRunning`, `NoteAppCreated`, `NoteAppForeground`, `NoteAppSuspended`) больше не должны сбрасывать таймеры/состояние повторным событием.
- `MenuClosed` вызывает quick-exit slot fallback только если закрывался `MenuState::Starting`, а не Homebrew applet.
- Поздний close notification не должен закрыть всё ещё живой menu holder (`input.menu_alive` guard).
- Повторный Busy start/end не продлевает heartbeat deadline некорректно; heartbeat timeout во время активного Busy игнорируется.
- LaunchTitle отвергает title id 0 и команды вне видимого меню.
- LaunchHomebrew валидирует путь: только `sdmc:/`, ограниченная длина, embedded NUL запрещён, `..` запрещён, расширение `.nro` case-insensitive; команда вне видимого меню отвергается.
- ReturnToGame / CloseApp допустимы только при видимом меню и существующем app.
- Более новая Return/Close/Title/Homebrew intent должна заменять устаревшую pending intent.
- AppExited не должен уничтожать явно поставленную из меню Title/Homebrew intent.
- Sleep request, SD removal и watchdog recovery очищают pending work, которое больше нельзя безопасно исполнить.
- SD removal отменяет отложенный Homebrew launch, сбрасывает путь/intent и выдаёт recovery actions.
- Deferred Homebrew path buffer инициализируется. Добавлен getter `deferredHomebrewPath()`, чтобы action executor мог получить полный path: в `Action::value` path не кодируется.

### 4.2 Tests

В `tests/backend_machine_test.cpp` добавлены regression cases для:

- duplicate/out-of-order lifecycle events;
- быстрый close vs Homebrew close;
- duplicate Busy start/end и deadline;
- нулевой Title ID;
- embedded NUL / traversal / wrong extension / valid NRO path;
- кратчайшего допустимого NRO path;
- конфликтующих Title/Homebrew/Return intents;
- SD removal до MenuClosed;
- stale close при живом holder;
- heartbeat timeout во время Busy;
- command вне visible menu;
- сохранения выбранного launch intent при AppExited;
- отмены intent при Power/SD removal/watchdog;
- сохранения Homebrew path до action dispatch.

Точные assertions всё равно нужно перечитать в текущем файле при следующем аудите. CI на snapshot выше прошёл.

### 4.3 Важное ограничение — production sysmodule НЕ переведён на BackendMachine

Это ключевой запрет на ошибочное продолжение:

- `projects/sSystem/source/main.cpp` всё ещё имеет `g_BackendState`, `TransitionTo()` и существующий production transition owner.
- `projects/sSystem/Makefile` не был изменён PR #90 для подключения `BackendMachine.cpp`.
- Нельзя просто заменить `TransitionTo()` на `Machine::OnEvent()`.
- Реальный production path владеет Horizon applet holder, AM messages, IPC validation, launch flags, AccountUid, Homebrew argv, PendingOperationGate, MenuLiveness, ECS/hbloader restore, qlaunch fallback и реальным sleep/wake recovery. Чистая policy machine пока не покрывает всю эту информацию и все side effects.

Для безопасного перехода создан `docs/BACKEND_RUNTIME_EVENT_MAP.md`. Он сопоставляет источники событий и текущие owners, показывает пробелы и задаёт поэтапную интеграцию Runtime A–D.

Нужно сначала расширить policy contract и сделать adapter/parity tests. Только после этого разрешено переносить canonical state ownership. Не допускать двух параллельно изменяемых state machines.

---

## 5. Что изменено в source/main.cpp в PR #90 — SD mount-generation safety

Это отдельный важный блок изменений поверх предыдущего Theme PR.

### 5.1 Generation-aware asynchronous persistence

Введён/подключён захват активного SD mount generation для async save jobs:

- launcher settings snapshots;
- workspace layout/active marker snapshots;
- auxiliary persistence jobs (favorites, history, notes, game-name overrides и artwork/cache saves).

Для async writes generation проверяется перед транзакцией и на commit/publish boundaries. Старый worker не должен публиковать свои данные в новой SD mount generation. Atomic write/backup paths сохраняются; при stale generation выполнение должно fail closed.

### 5.2 StorageControlPlane API

В `include/desknx/StorageControlPlane.hpp` добавлено:

- `CommitBeginStatus::StaleGeneration`;
- `matchesGeneration(expected)`;
- `beginCommitForGeneration(now, expectedGeneration)`.

В тесты `tests/storage_control_plane_test.cpp` добавлены assertions для старого generation lease до/после remount и для отсутствия commit-in-flight при stale отказе.

### 5.3 Каталог приложений

В `source/main.cpp`:

- `CatalogueScanRequest` несёт SD generation, захваченный под storage mutex.
- Progress/final catalogue snapshots принимаются только для правильной generation.
- Stale scan не перетирает last-good catalogue; выставляет stale/completed state, чтобы Library не оставалась бесконечно в scanning.
- Добавлен визуальный stale indication `LAST GOOD SNAPSHOT RETAINED - RESCAN REQUIRED`.
- `publishCatalogue()` проверяет generation и делает snapshot swap под lock order `storageCommitMutex → catalogueMutex`.
- Потенциально большой vector copy подготавливается до lock; в critical section используется swap.
- При отсутствии/ошибке mutex публикация fail closed.
- Необходимо сохранять единый lock order: если когда-либо потребуется оба mutex, storage сначала, catalogue потом. Не брать storage mutex, удерживая catalogue mutex.

### 5.4 Signed Nextendo cache

- Cache read проверяет generation перед чтением, после чтения и после signature/schema validation.
- SD-backed cached catalogue публикуется под `storageCommitMutex → nextendoMutex`, то есть generation validation и публикация не разделены race window.
- Cache write использует generation-aware atomic writer.
- При stale mount результат отбрасывается.

### 5.5 Storage monitor

Сохраняется fail-closed политика: две последовательные ошибки `statvfs` переводят активную SD в unavailable, увеличивают generation и останавливают новые commits. Автоматического remount пока нет, так как не все SD-backed workers умеют cancellation/quiescence. Это намеренно безопаснее, чем разрешать старым workers писать в новую карту.

---

## 6. Что НЕ завершено и нельзя выдавать за готовое

### Storage / SD lifecycle

Нынешний generation guard — частичная интеграция, не полная worker lifecycle система.

Требуют отдельного аудита/доработки:

- `source/catalog.cpp`: чтение/запись NRO metadata cache, directory stamp cache, game timestamp/name caches и catalogue cache. Generation guard в main worker пока гарантирует прежде всего правильность опубликованного UI snapshot; нужно отдельно исключить stale SD cache writes внутри `catalog::Scan()`.
- `NroScanner.hpp` / рекурсивный scan: добавить cooperative cancellation/epoch check, где это безопасно; не потерять лимиты глубины/директорий/entries и NRO metadata.
- Artwork / SteamGridDB cache fetch/prune/write.
- Font asset/file loading workers и кэширование.
- Widget provider workers, если они потребляют SD-backed data или могут публиковать результат после смены storage revision.
- Shutdown contract: stop accepting work → cancel → bounded join/quiescence → destroy mutexes/services. Нельзя уничтожать mutex, пока worker ещё может к нему обратиться.
- SD reinsertion/remount: не вводить автоматический remount до того, как все критичные workers имеют generation/cancel/shutdown guard.

### Theme

- Экранная миграция из `main.cpp` остаётся частичной.
- Нужен аудит hard-coded theme strings/colors/branches и визуальные regression fixtures.
- Проверить SOCOMA и Windows98 независимо, не сводить их к одной палитре с разными цветами.

### Widgets

Есть спецификация 21 типа в `docs/WIDGETS_CATALOG_FULL_SPEC.md` и roadmap `docs/WIDGETS_IMPLEMENTATION_ROADMAP.md`, но это НЕ означает, что все 21 widget реализованы.

10 существующих типов: Clock, Battery, System Monitor, Recent, Storage, Calendar, Nextendo, Favorites, Game Library, Quick Settings.

11 предлагаемых новых типов: Network Status, Controller Status, Playtime, Notes, Profile, Screenshot Gallery, Downloads & Transfers, Update Center, Friends, Music, System Alerts.

Wave A / PR #86 уже дал snapshot contract, базовые P0/P1 Network Status и Controller Status и ряд существующих cache/snapshot улучшений. Нужно перечитать актуальный PR/branch и не дублировать работу.

Оставшаяся работа по существующим widgets:
- Clock/Calendar: render path всё ещё многократно использует `std::time`/`std::localtime`/`strftime`; `ClockSnapshot.hpp` содержит CalendarMetrics, а не полноценный frame snapshot. Нужен безопасный once-per-frame time snapshot/provider с locale/timezone/DST boundary tests.
- Battery/System: проверить typed availability, timestamps, wake/session loss, Atmosphère/SPL behavior на устройстве.
- Recent/Playtime: revisioned bounded data, queried-zero vs unknown.
- Favorites/Game Library: cache invalidation и deleted-title reconciliation.
- Nextendo: unknown/expired/offline не превращать в 0; разделять общий online total и installed-title breakdown.
- Quick Settings: command lifecycle Pending/Confirmed/Rejected/Timeout и read-back confirmation.
- Для всех шести размеров сохранять содержательную иерархию: 1×1, 2×1, 3×1, 2×2, 3×2, 2×3; portrait 2×3 не должен быть растянутым 3×2.

P2/P3 widgets делать только при наличии реального источника/прав/безопасного data lifecycle. Friends требует OAuth consent/security; Music требует отдельного audio engine и suspend/focus policy.

### Runtime/backend

- Production qlaunch state owner ещё старый.
- Нужно довести event map, расширить model для AccountUid/launch flags/Homebrew argv/external AM requests/sleep recovery/holder stop result/operation gate.
- Нужны event mapping parity tests и Horizon hardware validation.
- Не объявлять `BackendMachine` production backend только по successful host tests или qlaunch compile.

### Workspace / release

- Проверить stable workspace IDs и migration; не опираться только на индексы/имена.
- Persistence migration должна быть versioned, idempotent, backup-preserving; тестировать crash/rename/commit failure.
- CI не заменяет тест на физическом Switch: SD remove/reinsert, Joy-Con attach/detach, suspend/wake, HOME, launch failures, network expiry, frame-time/memory.
- Не менять persistent codes/types/enums несовместимым способом; неизвестные будущие данные сохранять.

---

## 7. Что уже проверено CI

На exact PR #90 head `8aa7068c5d64ee1086ea0f5dd8ffaa5c5a953150`:

**Build DeskNX (run 48730825715): SUCCESS**
- host tests, включая theme module tests, UI/layout/touch, widget snapshots, six widget sizes, NRO scanner, StorageControlPlane, workspace transactions/recovery, BackendMachine and runtime policy tests;
- standalone NRO build;
- HOME library applet build;
- standalone package/artifact uploads.

**Build experimental DeskNX HOME backend, PR (run 48730825792): SUCCESS**
- BackendMachine tests;
- PendingOperationGate tests;
- application lifecycle and sleep/wake policy tests;
- unified workspace snapshot, storage mount generation and migration tests;
- compatible libnx master;
- Atmosphère libstratosphere;
- standalone NRO/library applet;
- target-aware hbloader;
- qlaunch backend;
- experimental system bundle upload.

**Build experimental DeskNX HOME backend, push (run 48730818562): SUCCESS** по той же ветке/HEAD.

Фактические логи/step names можно проверить в Actions по run ID. Не переносить этот success на последующие commits без нового exact-head check.

---

## 8. Приоритетный план продолжения

### P0 — подтвердить чистоту текущего checkpoint

1. Получить актуальный HEAD PR #90 и перепроверить CI. Если в ветку уже добавлен handoff-doc commit, учитывать, что он не менял functional source; всё равно проверить exact-head Actions.
2. Review полного diff PR #90, особенно `source/main.cpp`:
   - lock order и все early returns;
   - mutex failure paths;
   - all commit callbacks and storage generations;
   - all `publishCatalogue` / `publishNextendoCatalog` call sites;
   - no stale write after remount;
   - worker shutdown.
3. Сверить тесты с production behavior; дописать regression tests там, где поведение не покрыто.
4. Оставить PR #89/#90 draft, пока нет финального code review and hardware acceptance.

### P1 — закончить SD generation-safe lifecycle

1. Разобрать `source/catalog.cpp` все persistent cache operations и добавить cancellation/generation validation без потери atomic replace/backup behavior.
2. Добавить epoch-aware progress/checkpoints в долгий NRO scan; старый worker должен корректно завершаться, не публикуя и не сохраняя stale result.
3. Пройти artwork/SteamGridDB caches, fonts и widget providers. Для каждого worker определить owner, generation capture, cancel flag, publish guard, retry semantics, shutdown/join.
4. Добавить fake SD generation tests для read-in-progress, write-temp, rename/publish, commit and worker completion races.
5. Только после этого пересмотреть возможность coordinated remount; не включать авто-remount раньше времени.

### P2 — production backend integration plan → adapter → parity

1. Следовать `docs/BACKEND_RUNTIME_EVENT_MAP.md`.
2. Сначала заморозить adapter contract и описать все action results; никакой sysmodule side effect внутри pure policy model.
3. Расширить модель недостающими данными: AccountUid, flags, NRO argv, external launch request source, holder alive/stop failure, sleep recovery, PendingOperationGate.
4. Сделать ordered event parity tests для каждого production source и adversarial cases.
5. Link `BackendMachine.cpp` в qlaunch только когда adapter полноценно использует его и single canonical owner обеспечен.
6. Мигрировать production state ownership поэтапно с rollback/feature gate. Не держать `g_BackendState` и Machine independently mutable.
7. Только затем Switch hardware validation.

### P3 — Theme migration and visual QA

1. Составить список оставшихся theme-dependent branches/strings в `main.cpp`.
2. Перевести screen-specific drawing на semantic ThemeModule contract без изменения layout/hitboxes.
3. Исправить misleading hard-coded SOCOMA label в Library при Windows98.
4. Сделать golden image/visual fixtures для обеих тем, RU/EN, modal/focus, Library, Settings, Tools, Workspace, всех widget sizes.
5. Сравнить производительность: no extra SDL calls, allocations or texture creation spikes in render loop.

### P4 — Widgets Wave B

1. Начать с Clock + Calendar shared frame time snapshot и tests.
2. Затем Battery/System typed snapshots и wake recovery.
3. Затем Recent/Playtime, Favorites/GameLibrary, Nextendo и Quick Settings completion.
4. Только после этого P2/P3 widgets.
5. Каждый виджет завершён только при реальном data source, состояниях, шести размерах, input actions, persistence/refresh policy, host tests и hardware test.

### P5 — Release acceptance

- exact-head Actions green for all relevant workflows;
- native package manifests/checksums/provenance valid;
- artifacts inspected and install/readiness labels truthful;
- physical Switch matrix completed and logs attached;
- no data-loss/migration regressions;
- only then discuss promoting stacked PR chain toward main.

---

## 9. Команды/ориентиры для первого шага нового чата

В начале новой сессии:

1. Открой `https://github.com/moroskinbiba-crypto/Transwitch/pull/89` и `/pull/90`.
2. Проверь current head/base/status and current Actions by exact head.
3. Открой `docs/RELEASE_CONSOLIDATION_PLAN.md`, `docs/BACKEND_RUNTIME_EVENT_MAP.md`, `source/main.cpp`, `source/catalog.cpp`, `projects/common/source/BackendMachine.cpp` и соответствующие tests.
4. Не повторяй уже завершённые действия; особенно не переделывай static ThemeModule foundation и не создавай второй backend state owner.
5. Выбери первый конкретный P0/P1 defect, исправь в текущей stacked branch/отдельном логичном follow-up PR, добавь tests, проверь diff и CI.
6. После выполнения обнови этот handoff документ новыми commit SHA, CI run IDs, выполненными пунктами и остаточными рисками.

**Текущая рекомендация по следующему инженерному шагу:** продолжить P1 Storage lifecycle: аудит `source/catalog.cpp` и его SD cache read/write paths. Не начинать крупную production BackendMachine migration, пока SD worker safety и adapter contract не закрыты.

---

## 10. Источники истины

- `docs/RELEASE_CONSOLIDATION_PLAN.md` — общая интеграционная карта, фазы и release gates.
- `docs/BACKEND_RUNTIME_EVENT_MAP.md` — production qlaunch event ownership и безопасный backend migration plan.
- `docs/THEME_MODULE_ARCHITECTURE.md` — theme module contract и миграция.
- `docs/WIDGETS_CATALOG_FULL_SPEC.md` — 21 widget specification, состояния и размеры.
- `docs/WIDGETS_IMPLEMENTATION_ROADMAP.md` — implementation status and waves.
- `docs/STAGE3_STORAGE_WORKSPACE.md` и `docs/STAGE3B_STORAGE_CONTROL_MIGRATION.md` — storage/workspace persistence design.
- Текущий код и tests на exact branch HEAD — финальная истина при любом расхождении документации.

Не считай этот документ просьбой только составить новый план. Это прямое указание следующему агенту продолжать фактическую реализацию по указанным приоритетам.
