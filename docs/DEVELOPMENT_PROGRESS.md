# Transwitch / DeskNX — журнал разработки и обязательный handoff

**Дата контрольного среза:** 2026-12-13  
**Репозиторий:** `moroskinbiba-crypto/Transwitch`  
**Канонический файл прогресса:** `docs/DEVELOPMENT_PROGRESS.md`  
**Назначение:** единая актуальная точка передачи работы между сессиями и AI-агентами. Здесь фиксируются реальные изменения, незаконченные задачи, риски, точные Git SHA, CI и следующий инженерный шаг.

> Этот документ — журнал и инструкция к продолжению, а не заявление о готовности проекта. Перед работой сверяй его с GitHub и исходниками. При расхождении источником истины является текущий код на точном HEAD, затем результаты CI на этом же HEAD; старые записи сохраняются только как история.

---

# 0. ОБЯЗАТЕЛЬНАЯ ИНСТРУКЦИЯ ДЛЯ КАЖДОГО СЛЕДУЮЩЕГО ОБНОВЛЕНИЯ

Эти правила обязательны для любого будущего агента, который изменяет Transwitch. Не пропускай их, даже если пользователь просит «просто продолжай».

## 0.1. Перед началом работы

1. Прочитай этот файл целиком, особенно разделы **«Текущий статус»**, **«Что не завершено»**, **«Ближайший план»** и последние записи журнала.
2. Получи из GitHub актуальное состояние PR #88, #89 и #90, а также относящихся к задаче PR #86:
   - состояние open/closed/merged и draft/ready;
   - head branch и точный HEAD SHA;
   - base branch и base SHA;
   - число изменённых файлов и последние commits.
3. Получи актуальный SHA ветки `main`. Не считай, что main остался на SHA из предыдущей сессии.
4. Получи Actions runs **по точному HEAD каждого интересующего PR**. Не переноси результат соседнего коммита, push-run или предыдущего HEAD на текущий commit.
5. Сверь изменения после последнего зафиксированного SHA: просмотри список commits и полный diff. Определи, какие пункты уже сделали другие агенты или разработчики. Не дублируй их.
6. Проверь актуальность этого файла и старых handoff-документов. Если старый документ содержит устаревшие SHA или статус — явно укажи, что он исторический, и направь читателя сюда.

## 0.2. Во время работы

1. Не меняй `main` напрямую. Работай в текущей соответствующей ветке PR либо создавай отдельную логичную follow-up ветку.
2. Сохраняй безопасный граф зависимостей PR. Не меняй base/head, не сливай draft PR и не закрывай их ради удобства без полного анализа графа.
3. Сначала исследуй затронутую реализацию и тесты. Затем выбери минимальное архитектурно правильное изменение; не делай массовый рефакторинг без необходимости.
4. Для каждой функциональной правки:
   - зафиксируй исходную проблему и ожидаемое поведение;
   - добавь или обнови regression tests;
   - проверь граничные случаи, отмену, ошибки, shutdown и обратную совместимость;
   - изучи итоговый diff, включая побочные изменения и ранние выходы;
   - проверь, что новые операции не попали в render loop.
5. Не подменяй реальное поведение спецификацией, тестовым mock или успешной компиляцией. Не добавляй фиктивные данные: Unknown не равно 0.
6. После коммитов получи новый HEAD и запусти/проверь CI на **этом** SHA. Отдельно указывай host tests, native NRO/HOME build, qlaunch/backend build и физический Switch test.
7. Не объявляй работу законченной, если тест ещё выполняется, не проверен, отменён или относится к другому SHA.

## 0.3. Перед завершением КАЖДОГО обновления

**Обязательно обнови этот файл до финального сообщения пользователю.** Нельзя завершить рабочую сессию, оставив в журнале старый статус.

1. Добавь новую запись в раздел **«История обновлений»** вверху списка. Старые записи не удаляй и не переписывай так, чтобы потерялась история.
2. В записи укажи:
   - дату;
   - PR / ветку;
   - исходный и новый HEAD SHA;
   - что именно сделано, по файлам и поведению;
   - какие тесты добавлены/запущены и их точный результат;
   - CI run IDs, статус и commit SHA, на котором они завершились;
   - что осталось частичным, не сделано или заблокировано;
   - риски/ограничения;
   - следующий конкретный инженерный шаг.
3. Обнови разделы **«Текущий статус»**, **«Что не завершено»** и **«Ближайший план»**, если фактическое состояние изменилось.
4. Если изменился граф PR, обнови его полностью: head/base/draft/status. Не оставляй старые SHA в разделе текущего статуса. Исторические SHA допустимы только внутри истории с датой.
5. Не записывай «успешно», если CI пока pending/in progress. Формулируй точно: «запущено», «выполняется», «успешно на SHA …», «failed на SHA …», «отменено».
6. Если физического Switch под рукой нет, явно оставь аппаратную проверку незавершённой. Не имитируй её эмулятором или CI.
7. Финальное сообщение пользователю должно совпадать с журналом. Если не успел — так и напиши, не скрывая незавершённые пункты.

## 0.4. Формат каждой новой записи журнала

Используй этот шаблон:

```markdown
### YYYY-MM-DD — краткое название этапа

- PR / branch:
- Previous HEAD:
- New HEAD:
- Изменено:
- Тесты:
- CI на exact HEAD:
- Завершено:
- Частично / не завершено:
- Риски / блокеры:
- Следующий шаг:
```

---

# 1. ТЕКУЩИЙ СТАТУС — ПРОВЕРЕНО 2026-12-14

## 1.1. Git topology

| PR | Назначение | Ветка / HEAD | Base | Состояние |
|---|---|---|---|---|
| #86 | Widget Wave A: Network Status и Controller Status | `implementation/widgets-wave-a-20261207` / `b02f7b8403adb26a08ad99d678ae9e9cec3bb620` | `stage11/widget-catalog-expansion-20261207` | open, draft; отдельная старая цепочка |
| #88 | Shared design system / SOCOMA glass materials | `design-system/glass-foundation-20261210` / `cec66ee62c71c5e8b92001c6c034f3cb7285a5ff` | `fix/launcher-typography-render-stability-20261209` | open, draft |
| #89 | Независимые theme modules Windows 98 / SOCOMA | `architecture/theme-modules-foundation-20261210` / `a759d4f322736a2e4058e10071b25489f45b7c67` | PR #88 branch | open, draft |
| #90 | Backend lifecycle hardening + SD scan cancellation | `runtime/backend-machine-idempotency-20261211` / `aea1e98bea8797e8961187107e72069ae0fd2d39` | PR #89 branch | open, draft |
| #93 | Global product / backend / UI-UX specification | `product/global-technical-spec-20261214` / `f525df92b59345c2f450c1171e49f188b1717047` (HEAD before this journal refresh) | PR #90 branch | open, draft; specification-only |

Цепочка интеграции основного направления: **PR #88 → PR #89 → PR #90 → PR #93**. PR #93 содержит целевое глобальное ТЗ и зависит от PR #90; это не реализация описанных функций. PR #86 существует в отдельной более ранней цепочке и должен быть отдельно reconciled; его нельзя считать уже перенесённым в #89/#90/#93.

На момент контрольного среза:
- PR #89: 34 changed files, 45 commits, open/draft.
- PR #90: 13 changed files, 48 commits, open/draft. По сравнению с code-bearing HEAD `1fa16df5...` functional source не менялся в последующих documentation-only commits. В PR оставлен один канонический журнал DEVELOPMENT_PROGRESS.md; отдельный дублирующий DEVELOPMENT_LOG.md удалён.
- `main` находился на `670876495a91cd62416fd0328a0b4c9568e60ac0`, commit message: `Remove misplaced clock calendar test from default branch`.
- PR #93 создан от точного HEAD PR #90 (`aea1e98...`) как документальный stacked PR. Изменения спецификации не удаляют Nextendo из исходников и не меняют runtime.
- `main` напрямую не изменялся.

Перед следующим коммитом обязательно перепроверь все эти сведения. Числа и SHA выше — контрольный снимок, а не вечные константы.

## 1.2. CI на точном HEAD PR #90

На точном PR #90 HEAD `aea1e98bea8797e8961187107e72069ae0fd2d39` (base PR #93) завершились успешно:

| Workflow | Run ID | Результат |
|---|---:|---|
| Build DeskNX (pull_request) | `49154704127` | **SUCCESS** |
| Build experimental DeskNX HOME backend (pull_request) | `49154704082` | **SUCCESS** |
| Build experimental DeskNX HOME backend (push) | `49154697889` | **SUCCESS** |

Это подтверждает CI только на exact HEAD `aea1e98...`; физический Switch acceptance не выполнялся. Более ранний functional checkpoint `1fa16df5...` и его detailed test results сохранены в истории ниже.

## 1.3. CI PR #89

На точном HEAD PR #89 `a759d4f322736a2e4058e10071b25489f45b7c67` ранее успешно завершились:
- Build DeskNX — run `48728294451`;
- Build experimental DeskNX HOME backend — run `48728294433`;
- Build Nextendo Online Overlay — run `48728294448`.

Эти результаты относятся к 2026-12-11 и к тому HEAD. При новых изменениях PR #89 запускай проверки заново.

## 1.4. CI новой спецификации PR #93

На exact PR #93 HEAD перед этим journal-only refresh `f525df92b59345c2f450c1171e49f188b1717047`:

| Workflow | Run ID | Результат |
|---|---:|---|
| Build experimental DeskNX HOME backend (pull_request) | `49167560030` | **IN PROGRESS** |
| Build experimental DeskNX HOME backend (push) | `49167554367` | **IN PROGRESS** |

Ранее runs на spec-only HEAD `6e3cdd0...` и следующий docs HEAD `28da3bf...` были superseded/cancelled при появлении более нового commit; это не доказывает провал тестов. Этот journal-only commit создаёт новый exact HEAD, его CI должен быть проверен отдельно. PR #93 остаётся draft; hardware validation отсутствует.

---

# 2. ПОСЛЕДНИЕ ПРАВКИ — ПОДРОБНО

Последняя существенная функциональная серия выполнена в PR #90. В неё входят backend lifecycle tests, generation-aware publication и новый слой cooperative cancellation для каталога.

## 2.1. BackendMachine: защита lifecycle transitions

Файлы:
- `projects/common/include/desknx/BackendMachine.hpp`
- `projects/common/source/BackendMachine.cpp`
- `tests/backend_machine_test.cpp`

Добавлено/усилено поведение:
- Повторные и запоздавшие `MenuClosed`, `AppExited`, `SleepFinished`, `BusyEnded` отклоняются и учитываются счётчиком dropped events.
- Quick-exit fallback применяется только если закрывался HOME menu в состоянии Starting; закрытие Homebrew applet не считается неудачным HOME slot.
- Повторные observation callbacks для HOME menu, hbloader и приложения не сбрасывают lifecycle deadlines.
- Повторный Busy start/end не создаёт второй Busy-интервал и не продлевает heartbeat deadline.
- Heartbeat timeout, пришедший во время Busy, не должен завершать живое меню.
- Launch/Return/Close команды принимаются только при видимом меню.
- Нулевой Title ID отклоняется.
- Homebrew path валидируется: `sdmc:/`, допустимая длина, нет embedded NUL, нет `..`, расширение `.nro` без зависимости от регистра.
- Новый валидный intent заменяет старый; Return/Close отменяют отложенный запуск.
- Явно выбранный пользователем Title/Homebrew launch сохраняется при естественном завершении предыдущей игры.
- HOME return, Power/Sleep, SD removal и watchdog recovery очищают ставшие недействительными отложенные intents.
- Homebrew path доступен action executor через `deferredHomebrewPath()` после создания `LaunchDeferredHb`; тест проверяет, что исполнитель может скопировать его после закрытия меню.

Тестами покрыты duplicate/out-of-order lifecycle events, Busy/watchdog, invalid NRO paths, conflicting intents, app exit, HOME, SD removal, power, deferred Homebrew payload и recovery.

**Граница:** это host-testable policy component. Он ещё не является единственным production state owner qlaunch/sysmodule.

## 2.2. SD generation leases для persistence

Файлы:
- `include/desknx/StorageControlPlane.hpp`
- `source/main.cpp`
- `tests/storage_control_plane_test.cpp`

Добавлены/подключены:
- `CommitBeginStatus::StaleGeneration`;
- `matchesGeneration(expected)`;
- `beginCommitForGeneration(now, expectedGeneration)`;
- захват mount generation при dispatch async save job;
- проверка generation перед commit/publish для launcher settings, workspace layout/active marker и auxiliary persistence jobs.

Storage monitor:
- две последовательные ошибки `statvfs` переводят активную SD в unavailable;
- generation меняется;
- будущие commits отвергаются;
- автоматический remount намеренно не включён, пока не все workers умеют cancellation/quiescence.

Это fail-closed защита от части stale writes, но не полноценная универсальная транзакционная изоляция всех файловых операций.

## 2.3. Каталог: generation-aware publication

Файл: `source/main.cpp`.

- Каждый catalogue scan запускается с `CatalogueScanRequest`, содержащим зафиксированное SD mount generation.
- Progress/final snapshots должны совпадать с актуальным generation.
- `publishCatalogue()` готовит потенциально большую копию vector до lock, затем выполняет generation check и snapshot swap под lock order `storageCommitMutex → catalogueMutex`.
- Не брать storage mutex, удерживая catalogue mutex.
- При недоступном synchronization mutex публикация fail-closed.
- Если scan устарел или отменён, предыдущий last-good catalogue остаётся на экране, scan переводится в stale/completed, Library не должна зависнуть навечно в scanning.
- В диагностике показывается stale snapshot indication и требуется rescan.

Это защищает публикацию UI snapshot, но не гарантирует, что каждая внутренняя операция чтения/записи каталога уже generation-aware.

## 2.4. Signed Nextendo cache publication

Файл: `source/main.cpp`.

- SD cache read проверяет generation до чтения, после чтения и после schema/signature validation.
- SD-backed cached catalogue публикуется под `storageCommitMutex → nextendoMutex`, то есть validation и publication не разделены check-then-publish race window.
- Cache write использует generation-aware atomic writer.
- Network-fetched signed catalogue остаётся допустимым network result; его отдельная запись в SD cache получает текущее generation.

Проверяй lock order при любой будущей правке Nextendo. Не вызывать generation check, захватывая storage mutex уже внутри nextendo mutex.

## 2.5. Новая cooperative cancellation для NRO/catalogue scan (изменения 2026-12-13)

Файлы:
- `include/desknx/NroScanner.hpp`
- `source/catalog.hpp`
- `source/catalog.cpp`
- `source/main.cpp`
- `tests/nro_scanner_test.cpp`

Добавлено:
1. В NRO scanner:
   - `CancelCallback` и `cancellationRequested(callback, context)`;
   - флаг `Report::cancelled`;
   - callback в `Collect()` и recursive `scanDirectory()`;
   - проверка до открытия каталога и затем с шагом `CancellationCheckStride = 64` обработанных entries;
   - при отмене `complete=false`, корректное закрытие открытого `DIR*` через существующий выход из цикла и рекурсивное распространение cancelled state.
2. В catalogue API:
   - `ScanResult::cancelled`;
   - `CancelCallback`;
   - callback/context параметры в `catalog::Scan()`;
   - единый cancelled result: `cancelled=true`, `complete=false`.
3. В incremental NRO inventory:
   - отмена проверяется на входе в recursive directory;
   - при проверке кэшированных поддиректорий и NRO files;
   - при обходе директорий каждые 64 entries;
   - cancelled flag распространяется на родительский scan.
4. В `catalog::Scan()`:
   - checkpoints после ряда cache reads и NS enumeration;
   - cancellation на recursive NRO traversal;
   - checkpoints перед длительными game/NRO metadata/artwork шагами и на циклах по NRO;
   - отменённый результат не должен маскироваться под полный список и не должен публиковаться как свежий каталог.
5. В `source/main.cpp`:
   - worker передаёт `catalogueScanCancelRequested`;
   - callback сравнивает captured generation scan с актуальным storage generation;
   - отменённый или stale result не публикуется;
   - last-good snapshot сохраняется, scan получает stale/completed статус.

Новые тесты:
- scanner test создаёт большой временный каталог;
- callback инициирует отмену на втором checkpoint;
- проверяется, что scanner сообщил `cancelled`, `complete=false`, остановился до обработки всех 256 файлов;
- проверяются существующие ограничения: глубина, 65 536 entries, 512/513 NRO cap, корректное поведение при отсутствующем root.

Последние commits cancellation slice:
- `2ba87eb1d046ae46354fa24f2dc070c6f0eeedb9` — bounded cancellation checkpoints in NRO scanner;
- `cd23297769d77414d975d7ba3d06f5ec4408e1c8` — cancellation result/callback in catalogue scan contract;
- `9bc1e78a63d0a7b696fe3b760cc9b250a1abad25` — tests for bounded recursive cancellation;
- `10b9a528d8dff3da4b080c5bb6f57f3ae31011d8` — cancellation checkpoints at traversal/metadata;
- `a3384e6319e3b2868b4ced67a9ec6e1ba8e43f1b` — catalogue worker cancelled when SD mount generation expires;
- `1fa16df5b6ab1e281fbabd1f1556bee1127fc0bf` — fixes cancellation branch conditions in metadata scan.

**Ограничение этой реализации:** cooperative cancellation работает на добавленных checkpoints, а не прерывает синхронный системный вызов посреди его выполнения. Некоторые bounded cache readers/metadata helpers всё ещё могут завершить текущую операцию до следующего checkpoint. Внутренние cache writes из `source/catalog.cpp` ещё требуют generation-aware commit/publish защиты на уровне самих writers. Не считать, что весь SD lifecycle уже закрыт.

---

# 3. ЧТО ЕЩЁ НЕ ЗАВЕРШЕНО

Здесь перечислено то, что нельзя выдавать за готовое. Статус обновляй по мере реальной реализации.

### Новое глобальное ТЗ

`docs/GLOBAL_PRODUCT_TECHNICAL_UI_UX_SPEC.md` создано в PR #93 как нормативная целевая спецификация. Документ описывает требуемые меню/подменю, input ownership, backend lifecycle, persistence, темы, отрицательные сценарии, тестовую стратегию и 20 целевых типов виджетов. Это **не подтверждение реализации**. Требования должны переноситься в код последовательными PR, с тестами и exact-head CI.

**Nextendo:** удаление подробно спроектировано, но исходники, legacy UI, overlay и build workflow пока не удалены. До завершения отдельной migration wave Nextendo нельзя считать удалённым.

## 3.1. SD worker lifecycle — частично

**Сделано:** async persistence generation checks, catalogue scan generation, cancellation callback для traversal/metadata, stale snapshot rejection.

**Не сделано полностью:**
- `source/catalog.cpp`: все SD cache read/write функции не имеют общей generation lease. Особенно проверить `WriteCache`, `WriteGameNameCache`, `WriteGameTimestampCache`, `WriteNroMetadataCache`, `WriteNroDirectoryStampCache`, game/NRO artwork writes и temp/backup rename paths.
- Некоторые проверки отмены стоят до/после операций, но сам writer не выполняет generation-aware commit под storage lock. Между callback и публикацией файла остаётся race window.
- Внутренние операции `ReadCache`, `ReadGameNameCache`, `ReadGameTimestampCache`, metadata/cache parse должны иметь понятные bounded read/cancel boundaries либо строгий лимит и итоговую generation validation.
- Не все Horizon NS calls могут отменяться мгновенно; нужно измерить worst-case latency и корректно дождаться завершения.
- Artwork/SteamGridDB cache worker: cancellation, stale completion, generation/revision ownership.
- Font asset/file loading and cache worker lifecycle.
- Widget provider snapshots: discard stale completion после удаления/переноса widget, смены workspace/config или смены SD.
- Independent network worker shutdown (без Nextendo) и all workers join ordering.
- Общий shutdown barrier: stop accepting work → cancel → bounded join/quiescence → destroy services/mutexes.
- SD remove/reinsert/remount: auto-remount не разрешать, пока все SD workers не могут безопасно закончить старую работу.

## 3.2. BackendMachine — host policy готовится, production migration не начата

Production qlaunch/sysmodule всё ещё имеет собственных владельцев:
- `g_BackendState` / `TransitionTo()`;
- `MenuLiveness` (heartbeat + Busy);
- `PendingOperationGate`;
- `PumpAppletMessages()`;
- `DrainMenuCommands()`;
- `HandleMenuClosed()`;
- Horizon applet holder, AM messages, ECS/hbloader, launch, sleep/wake side effects.

До production adapter модель должна научиться без потери данных описывать:
- AccountUid, launch flags и параметры Title launch;
- Homebrew argv и передачу payload;
- external AM launch requests и background launch за открытым меню;
- HomebrewStarting vs HomebrewRunning;
- stop/join holder result и ошибки;
- PendingOperationGate ownership/release/cancel;
- Sleep failure, reboot/shutdown vs sleep, richer wake recovery;
- реальные success/failure результаты действий Horizon.

**Запрещено:** подключать вторую независимо изменяемую state machine и второй watchdog рядом со старой. Сначала adapter contract и parity tests, затем одно контролируемое переключение canonical ownership.

## 3.3. Theme modules — foundation есть, миграция частичная

PR #88/#89 дают общий design system и два статических ThemeModule. Не сделано:
- извлечение всех screen-specific theme drawing branches из `source/main.cpp`;
- полный аудит hard-coded theme colors/strings/labels;
- исправление misleading hard-coded строки `SOCOMA / APPLICATION CONTROL` в Library header для Windows 98;
- screenshot baselines на 1280×720 для Windows 98 и SOCOMA, RU/EN, workspace, Library, Settings, Tools, modal/focus/disabled states;
- проверка всех touch/controller hitboxes после theme extraction;
- измерение performance/alpha/texture behavior на физическом Switch.

## 3.4. Виджеты — целевой каталог 20 типов, реализация частичная

Источники:
- `docs/GLOBAL_PRODUCT_TECHNICAL_UI_UX_SPEC.md` — главный целевой контракт на 20 типов после удаления Nextendo;
- `docs/WIDGETS_CATALOG_FULL_SPEC.md`, `docs/WIDGETS_IMPLEMENTATION_ROADMAP.md`, `docs/WIDGETS_PRODUCT_SPEC.md` — supporting/historical specs; исходные 21 тип включали Nextendo и больше не являются целевым product count;
- PR #86 (отдельная draft-цепочка, требует reconciliation).

20 типов после удаления Nextendo — это целевой каталог, а не 20 завершённых production-функций. Текущий код и сохранённые layouts пока могут содержать legacy Nextendo, который должен быть мигрирован безопасно.

PR #86 содержит Wave A slices Network Status (P0), Controller Status (P1), snapshot/freshness архитектуру и часть существующих corrections. Нужно отдельно перепроверить PR #86 и его base graph до переноса каких-либо изменений.

Оставшиеся задачи:
- Clock + Calendar: настоящий once-per-frame time snapshot. Сейчас render path использует локальное время и `strftime/localtime` в нескольких местах; `ClockSnapshot.hpp` содержит календарные метрики, но это ещё не полноценный общий frame snapshot. Тестировать timezone/DST/midnight/month/leap-year.
- Battery/System: typed availability, timestamps, wake/session loss, Atmosphère/SPL behavior.
- Storage: SD generation lifecycle, mount unavailable/recovery, timestamped freshness.
- Recent/Playtime: revisioned bounded data; queried-zero отделять от unknown/not queried.
- Favorites/Game Library: cache invalidation, deleted-title reconciliation, separation Games/Homebrew/Widgets.
- Nextendo: REMOVE. Удалить presence/compatibility/catalogue/widget/overlay/Client ID и build workflow. Legacy X/P type codes сохранить как tombstones, старые layout records мигрировать в Unsupported placeholder с сохранением геометрии и payload. Не заменять на другой online service.
- Network Status остаётся независимым локальным NIFM/SetSys provider; SteamGridDB остаётся отдельной artwork функцией.
- Quick Settings: command lifecycle Pending/Confirmed/Rejected/Timeout + read-back confirmation.
- Notes/Profile and P2/P3 widgets — только с реальным источником, разрешениями, ownership и persistence.
- Для каждого реализованного виджета обязательны все шесть размеров: 1×1, 2×1, 3×1, 2×2, 3×2, 2×3, все применимые loading/ready/empty/stale/partial/offline/unavailable/error states, RU/EN, handlers, persistence, refresh policy и tests.

## 3.5. Workspace / migration / release

- Проверить stable workspace IDs и migration active desktop, не полагаться только на vector indices/names.
- Сохранить backwards compatibility старых DESKNX layout/active markers.
- Backup/temp/rename/commit failure tests и corrupted primary/backup recovery.
- Package manifest/checksums/provenance и точные toolchain revisions.
- Physical Switch acceptance с логами и метриками.
- Никакой release-ready/stable маркировки до прохождения gates.

---

# 4. БЛИЖАЙШИЙ ПЛАН РАБОТ

Выполнять по порядку, устраняя текущие дефекты до следующего крупного этапа.

## P0-REMOVE. Удалить Nextendo без потери пользовательских данных

**Новый приоритетный этап по глобальному ТЗ. Выполнить до следующих виджетных расширений.**

1. Составить окончательный code/UI/build/docs inventory всех Nextendo-specific references.
2. Удалить Nextendo service clients, presence feed, signed compatibility catalogue, polling worker, caches, modal, widget rendering/chooser/config, header/Library/Diagnostics UI, Client ID setting и active feature claims.
3. Удалить `overlays/NextendoOnline/**`, overlay workflow, artifact and installer instructions после проверки third-party licence/provenance.
4. Проверить `projects/Nextendo/COPYING.HomeNX`: перенести/сохранить атрибуцию, если она относится к оставшемуся коду; не удалять её механически.
5. Ввести migration tombstones для старых widget type codes `X` и alias `P`. Не переиспользовать эти коды. При загрузке старых layout records сохранять исходный code, tile coordinates, size, config payload и workspace; показывать Unsupported/Retired widget с explicit Remove action.
6. Удалять только Nextendo Client ID setting после успешной migration; не логировать и не раскрывать значение.
7. Cache cleanup ограничить только однозначно owned Nextendo cache paths; не удалять общие cache/media directories и user files.
8. Оставить Network Status, SteamGridDB, общий telemetry, общие network utilities и не связанные с Nextendo overlays untouched.
9. Добавить tests старых X/P layouts, round-trip unknown codes, settings migration, safe cache cleanup, no active endpoints/strings/build target и regressions NetworkStatus/SteamGridDB.
10. Search repository case-insensitively; все remaining Nextendo mentions должны быть только migration tombstone, historical changelog, license/provenance или removal record.

**Критерий выхода:** нет активного Nextendo UI/runtime/network/build/artifact; legacy user layouts/settings читаются и сохраняются безопасно; ни один другой provider не потерял свои функции.

## P0-A. Завершить SD persistence generation safety

**Следующий конкретный инженерный этап.**

1. Инвентаризировать все cache read/write операции в `source/catalog.cpp`, включая cache files, temp files, backup files, artwork/icon writes и manifests.
2. Для каждого writer определить:
   - кто создаёт job;
   - где захватывается SD generation;
   - где выполняется temp write;
   - где происходит rename/replace;
   - где выполняется fsync/commit;
   - как проверяется generation перед publish;
   - что происходит при отмене и кто удаляет temp files.
3. Ввести единый generation-aware persistence adapter/callback для catalogue caches. Не плодить разные слегка несовместимые реализации.
4. Проверять expected generation атомарно с publish/commit под `storageCommitMutex`, а не только отдельным check до записи.
5. Если операция отменена:
   - не публиковать частичный manifest;
   - не заменять последнюю корректную копию;
   - удалить только принадлежащий текущей операции временный файл;
   - сохранить recoverable backup;
   - вернуть cancelled/stale outcome без ложного complete.
6. Добавить host tests с fake generation provider и injected failures: отмена до temp write, после temp write, перед rename, после replace, перед commit, generation change в процессе чтения.
7. Проверить, что progress callbacks и last-good snapshot остаются корректными.

**Критерий выхода:** ни один catalogue/cache writer не может успешно опубликовать данные устаревшего mount generation; тесты доказывают stale rejection на всех publish boundaries.

## P0-B. Завершить cancellation и shutdown остальных workers

1. Инвентаризировать threads/jobs: catalogue, storage stats, launcher settings, workspace save, auxiliary persistence, artwork/SteamGridDB, fonts, independent local network provider (без Nextendo), widget providers.
2. Для каждого описать owner, cancellation predicate, revision/generation, completion publication guard, timeout/retry, shutdown join.
3. Не добавлять бесконечные loops/callbacks. Cancellation bounded и проверяется с ограниченным шагом.
4. Для UI-bound result использовать revision tokens, чтобы старый результат не перезаписывал новый config/widget/workspace.
5. Ввести shutdown ordering, доказать отсутствие use-after-destroy mutex/service.
6. Не вводить auto-remount до полного worker inventory и quiescence.

**Критерий выхода:** каждый worker либо разделяет безопасную cancel/quiesce модель, либо документированно не касается SD и имеет другой lifecycle contract. Shutdown tests и Switch tests проходят.

## P0-C. Backend adapter contract и parity (без ранней миграции)

1. Перепроверить `docs/BACKEND_RUNTIME_EVENT_MAP.md` по реальным обработчикам в `projects/sSystem/source/main.cpp`.
2. Зафиксировать adapter contract: входные validated observations, все ActionKind и реальные success/failure results.
3. Расширить pure policy model недостающими данными — UID, launch flags, argv, external AM requests, holder lifecycle, operation gate, sleep recovery.
4. Добавить ordered sequence/parity tests и adversarial interleavings.
5. Только после parity проектировать единый canonical owner в qlaunch, с rollback strategy.
6. Не включать одновременно старый и новый watchdog/state owner.

**Критерий выхода:** документированное соответствие каждого production event и action + tests для всех side-effect boundaries; production build сохраняет прежнее поведение до переключения owner.

## P1-A. Довести Windows 98 / SOCOMA

1. Найти все оставшиеся theme branches, hard-coded strings/colors в `main.cpp`.
2. Перевести один экранный блок за раз на ThemeModule semantic roles.
3. Исправить misleading SOCOMA labels в общих экранах.
4. Снимать deterministic visual baselines: 1280×720, Windows98/SOCOMA, RU/EN, all major screens, modal/focus/disabled states, six widget sizes.
5. Проверять геометрию hitboxes и touch/controller parity независимо от темы.

**Критерий выхода:** общая логика и input owner сохранены; обе темы имеют отчётливо разные визуальные системы; визуальные fixtures и Switch performance проверки пройдены.

## P1-B. Widget Wave B

1. Сначала проверить актуальное состояние PR #86/#83/#85 и reconcile branch graph.
2. Clock + Calendar frame snapshot.
3. Battery/System typed snapshots and wake recovery.
4. Storage snapshot freshness + SD generation.
5. Recent/Playtime revisioned data.
6. Favorites/Game Library cache lifecycle.
7. Завершить удаление Nextendo, проверить legacy tombstones и отсутствие активных endpoint references.
8. Quick Settings command confirmation.
9. Затем Notes/Profile только после реальных data owner contracts.

**Критерий выхода на каждый виджет:** source + immutable snapshot + honest states + all six sizes + input actions + refresh/persistence policy + host tests + Switch verification.

## P2. Workspace, performance и release readiness

1. Stable workspace IDs and migration.
2. Atomic persistence and recovery tests.
3. Performance profile: frame time, texture budgets, storage worker spikes, font load, workspace switch.
4. Validate package checksums/build provenance.
5. Physical hardware matrix for supported firmware/toolchain.
6. Только после этого обсуждать готовность release candidate и порядок продвижения PR stack.

---

# 5. ОБЯЗАТЕЛЬНЫЕ ПРОЕКТНЫЕ ОГРАНИЧЕНИЯ

- Это native Nintendo Switch C++/SDL2 NRO/HOME applet, не React/WebKit.
- Logical display 1280×720, 16:9.
- Workspace 6×3, до 12 desktops; разрешённые tile sizes: 1×1, 2×1, 3×1, 2×2, 3×2, 2×3.
- Games, Homebrew NRO и Widgets — разные сущности; widgets не запускаются как игры.
- Только две темы: Windows 98 и SOCOMA; не смешивать дизайн-языки.
- RU/EN обязательно; проверять кириллицу и UTF-8 clipping.
- Никакого файлового/network/system I/O, statvfs, service polling или image decode в render loop.
- SDL texture creation/upload и font rasterization только на renderer thread.
- Не создавать параллельный graphics/window/input engine.
- Реальные handlers и real touch hitboxes; никаких фальшивых функций.
- Unknown не равен 0; пустое/недоступное/устаревшее/ошибка — разные состояния.
- Не включать Sleep/Friends/прочие capabilities, если они не поддержаны реальным runtime/auth path.
- Не менять persistent type codes/enum IDs несовместимым способом; неизвестные будущие данные сохранять.
- Не считать compile success равным hardware validation.
- Не менять `main` напрямую и не сливать stacked draft PR без проверки всего dependency graph.

---

# 6. ИСТОРИЯ ОБНОВЛЕНИЙ

Новые записи добавляй **в начало этого раздела**, сразу после заголовка. Старые записи не удаляй.

### 2026-12-14 — Глобальное продуктовое, backend и UI/UX-ТЗ

- PR / branch: PR #93, `product/global-technical-spec-20261214`, stacked on PR #90.
- Previous HEAD: `aea1e98bea8797e8961187107e72069ae0fd2d39` (exact base of PR #93).
- Specification commit: `6e3cdd0ae87649eba51ca9b0d07b4e7e2b1390ef`.
- Created `docs/GLOBAL_PRODUCT_TECHNICAL_UI_UX_SPEC.md` (~98.7 KB, Russian). It formalizes product boundaries, native architecture/layers/ownership, navigation and all major screens/menus/submenus, header, Tools, Library, Recent, Favorites, widget picker/editor, workspace/dock/edit flows, all Settings categories, Quick Settings, Power, Diagnostics, media/artwork/profile applets, command/event/backend lifecycle, SD generation/persistence, shutdown, themes, performance/security/accessibility, test strategy, negative behavior matrix and phased delivery roadmap.
- Widget target count reset to 20 after Nextendo removal. Each widget covers all six sizes (1×1, 2×1, 3×1, 2×2, 3×2, 2×3), data states, source, actions and forbidden behavior. Deferred widgets remain explicitly deferred until real provider/permissions exist.
- Added a dedicated Nextendo removal plan: service/feed/signed compatibility catalogue/widget/overlay/client ID/build workflow/UI/diagnostics/docs cleanup; preserve legacy X/P layout records as retired tombstones; migrate settings/cache conservatively; keep unrelated Network Status and SteamGridDB.
- Created draft PR #93 from the exact PR #90 head. No source/runtime code was changed; Nextendo has **not** yet been removed from the running code.
- CI на initial spec-only commit `6e3cdd0...` и промежуточном docs HEAD `28da3bf...` был superseded/cancelled при запуске более новых commits; не считать это ни success, ни functional failure. На HEAD перед этим journal refresh `f525df92...` runs `49167560030` и `49167554367` были in progress. Новый journal commit создаёт новый PR HEAD, для которого требуется fresh exact-head CI.
- Physical Switch validation: not performed.
- Not complete: PR #93 is draft; Nextendo removal wave, SD writer transactions, remaining worker cancellation/shutdown, production BackendMachine adapter, theme extraction, widgets and hardware acceptance remain implementation work.
- Next step: finish Nextendo migration as a dedicated P0 change with X/P tombstone and backward-compatibility tests; do not combine it with unrelated backend or visual refactors.

---

### 2026-12-13 — Сведение журнала к одному источнику истины

- PR / branch: PR #90, runtime/backend-machine-idempotency-20261211.
- HEAD перед этим обновлением: df8958e2626c8a02a419aacb2c73168a40f63a80; 48 commits, 13 changed files, open/draft.
- Выяснено, что в PR уже существует подробный docs/DEVELOPMENT_PROGRESS.md с обязательной инструкцией на каждое обновление, статусом, историей, списком незавершённых задач и дальнейшим планом. Именно он является каноническим журналом.
- Удалён созданный в параллельной работе дублирующий docs/DEVELOPMENT_LOG.md, чтобы не было двух расходящихся журналов.
- docs/AI_HANDOVER_2026-12-13.md и docs/AI_SESSION_HANDOFF_2026-12-13.md направляют следующий агент к DEVELOPMENT_PROGRESS.md; docs/RELEASE_CONSOLIDATION_PLAN.md также ссылается на него.
- Functional code HEAD остаётся 1fa16df5b6ab1e281fbabd1f1556bee1127fc0bf. На нём Build DeskNX 49097768278, experimental HOME backend PR 49097768280 и push 49097763845 прошли SUCCESS.
- На docs-only HEAD df8958e2... три exact-head workflow runs были in progress: 49154602559, 49154602615, 49154596640. Следующий journal commit создаёт новый HEAD; его CI требуется перепроверить.
- Functional source в этой операции не менялся. PR #90 остаётся OPEN/DRAFT, main напрямую не изменён.
- Не завершено: все открытые P0/P1 пункты в разделах 3–4 остаются без изменений; в особенности generation-safe cache writer transactions в source/catalog.cpp, shutdown/cancellation остальных workers, production BackendMachine adapter, theme extraction, widget completion и физическая Switch acceptance.
- Следующий инженерный шаг: P0-A — довести catalogue cache writers до generation-aware atomic commit/publish contract и добавить race/failure tests.

---
### 2026-12-13 — Канонический progress log и синхронизация handoff-документов

- PR / branch: PR #90, `runtime/backend-machine-idempotency-20261211`.
- Functional code HEAD: `1fa16df5b6ab1e281fbabd1f1556bee1127fc0bf`.
- HEAD перед этой записью: `49118c647e3c8e70f206b84dd57737b4313b7d34` (последующие изменения — документация).
- Создан `docs/DEVELOPMENT_PROGRESS.md` с подробным состоянием, историей, очередью работ и обязательным протоколом обновления при каждой следующей сессии.
- В `docs/AI_HANDOVER_2026-12-13.md` и `docs/AI_SESSION_HANDOFF_2026-12-13.md` добавлены ссылки на канонический журнал и предупреждение, что старые handoff snapshots могут содержать устаревшие SHA/status.
- На functional HEAD `1fa16df5...`: Build DeskNX `49097768278` SUCCESS; experimental HOME backend PR `49097768280` SUCCESS; push `49097763845` SUCCESS.
- Для docs-only HEAD `49118c64...` push run `49154345846` создан и находится в очереди; проверить новый exact-head CI после коммита этого журнала.
- Не сделано: полная generation-safe защита внутренних cache writers, lifecycle/shutdown всех storage consumers, production BackendMachine adapter, финальная theme migration, полный набор 21 widgets и physical Switch acceptance.
- Следующий инженерный шаг: P0-A — generation-aware atomic commit для внутренних catalogue cache writers в `source/catalog.cpp`.

---

### 2026-12-13 — Cooperative cancellation для NRO/catalogue scan

- PR / branch: PR #90, `runtime/backend-machine-idempotency-20261211`.
- Commits: `2ba87eb1...`, `cd232977...`, `9bc1e78a...`, `10b9a528...`, `a3384e63...`, `1fa16df5...`.
- Сделано: CancelCallback в NroScanner и catalog API; cancelled result; bounded checkpoints каждые 64 entries в recursive NRO walk и ряде metadata loops; callback отменяет scan при смене SD mount generation; worker не публикует cancelled/stale snapshot; last-good catalogue сохраняется; тест bounded cancellation.
- CI на exact final HEAD `1fa16df5...`: scanner host test, full host/backend tests, native NRO/HOME, libnx, Atmosphère и qlaunch backend — SUCCESS (run IDs в разделе 1.2).
- Не сделано: internal cache readers/writers в `catalog.cpp` ещё не используют единый generation-aware transaction; часть системных вызовов не прерывается посреди исполнения; другие workers не прошли lifecycle audit.
- Следующий шаг: P0-A — transaction-safe catalogue cache writes.

### 2026-12-11 — Generation-aware catalogue / Nextendo publication

- PR / branch: PR #90.
- Commits серии: `6c7ce50c...`, `60147fed...`, `96d53a13...`, `3126021d...`, `1c609b11...`, `b876a4bc...`, `8aa7068c...`.
- Сделано: catalogue generation check и swap защищены storage mutex; vector copy выполняется до critical section; fail-closed при недоступном mutex; фиксирован lock order `storageCommitMutex → catalogueMutex`; signed Nextendo cache publish защищён аналогично через `nextendoMutex`; atomic cache write использует generation callback.
- Не сделано: весь internal SD I/O каталога не стал атомарным по mount generation; другие read-side workers требуют guards; hardware verification отсутствует.
- Следующий шаг на тот момент: расширить generation safety внутрь долгого catalogue scan; реализовано отдельной cancellation серией 2026-12-13, но writer lifecycle всё ещё открыт.

### 2026-12-11 — BackendMachine lifecycle hardening и runtime event map

- PR / branch: PR #90.
- Сделано: idempotency guards для lifecycle events, Busy/watchdog safety, валидация Title/Homebrew requests, deferred intent cancellation/priority, сохранение Homebrew payload до action dispatch, множество host tests. Создан `docs/BACKEND_RUNTIME_EVENT_MAP.md`.
- Не сделано: BackendMachine не подключён как production state owner qlaunch. Существующий `g_BackendState`, `TransitionTo()`, `MenuLiveness` и `PendingOperationGate` остаются authoritative.
- Следующий шаг: adapter contract + ordered parity tests; не запускать второй owner/watchdog.

### 2026-12-11 — Theme / design system / Storage foundation

- PR #88/#89, stacked chain.
- Сделано в foundation: статические ThemeModule Windows98/SOCOMA, ThemeRegistry, semantic chrome roles, shared DesignSystem/VisualTokens/Typography tokens, часть экранов переведена на semantic roles; StorageControlPlane generation API и тесты; release consolidation plan.
- Не сделано: полный перенос screen-specific legacy theme drawing, visual baselines, все widget states/sizes, физический Switch.
- Следующий шаг: finish theme migration после P0 worker lifecycle.

---

# 7. ИСТОЧНИКИ ИСТИНЫ

- Этот файл — текущий progress log и обязательная инструкция следующему агенту.
- `docs/RELEASE_CONSOLIDATION_PLAN.md` — общий dependency/release roadmap.
- `docs/BACKEND_RUNTIME_EVENT_MAP.md` — production backend event ownership и безопасный migration sequence.
- `docs/THEME_MODULE_ARCHITECTURE.md` — ThemeModule contract.
- `docs/GLOBAL_PRODUCT_TECHNICAL_UI_UX_SPEC.md` — главный целевой product/backend/UI-UX контракт; после удаления Nextendo целевой каталог содержит 20 типов виджетов.
- `docs/WIDGETS_CATALOG_FULL_SPEC.md` — supporting/historical catalog; первоначальные 21 тип включали Nextendo и больше не являются целевым product count.
- `docs/WIDGETS_IMPLEMENTATION_ROADMAP.md` — реальные widget implementation waves и exit criteria.
- `docs/AI_HANDOVER_2026-12-13.md` и `docs/AI_SESSION_HANDOFF_2026-12-13.md` — исторические handoff snapshots. Сверяй их с этим файлом и актуальным GitHub; при расхождении они не authoritative.
- Код и тесты на текущем точном HEAD — окончательная истина по реализации.
- GitHub Actions на exact HEAD — окончательная истина по CI.
- Физический Nintendo Switch с записанными firmware/toolchain/logs — единственная истина по hardware acceptance.

**Главное правило:** после каждого изменения кода обнови этот файл. Следующий агент должен иметь возможность продолжить работу, не спрашивая пользователя, что было сделано, что осталось и какой конкретный шаг выполнять следующим.
