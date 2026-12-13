# Transwitch / DeskNX — журнал разработки и план продолжения

**Назначение:** единственный актуализируемый журнал работ, handoff между сессиями и инструкция следующему ИИ-агенту.  
**Последняя сверка GitHub:** 2026-12-13.  
**Репозиторий:** https://github.com/moroskinbiba-crypto/Transwitch

> **Правило:** перед началом следующей сессии прочитай этот файл целиком, затем перепроверь GitHub и актуальные исходники. После каждого логического блока изменений обязательно дополняй этот журнал. Этот файл — рабочий журнал, а не доказательство готовности функций.

---

# Часть I. Обязательная инструкция следующему агенту

## 1. Что делать при каждом обновлении проекта

Эта процедура обязательна после каждого набора изменений, а не только в конце большой задачи.

### Перед работой

1. Прочитай этот файл полностью. Дополнительно сверь RELEASE_CONSOLIDATION_PLAN.md, BACKEND_RUNTIME_EVENT_MAP.md и относящиеся к текущей задаче документы.
2. Получи актуальные PR #89 и #90: state, draft, head SHA, base branch, список изменённых файлов и последний commit. Не используй SHA из старой сессии без проверки.
3. Проверь GitHub Actions именно для текущего HEAD каждого затронутого PR. Сверяй head_sha каждого workflow run с точным HEAD ветки. Статус соседнего или предыдущего коммита не считается проверкой текущего.
4. Проверь состояние main и dependency graph веток. Не делай предположений, что stacked PR уже влит или что их base не менялся.
5. Прочитай исходники и тесты, которые действительно затрагиваются. Документ не заменяет проверку кода. При расхождении источником истины является актуальный код вместе с GitHub.
6. Выбери один конкретный следующий дефект или законченный инженерный блок. Сначала исправляй уже найденную проблему, затем двигайся по приоритетному плану.

### Во время работы

1. Не меняй main напрямую. Не сливай PR #89/#90 и не меняй их base/head без отдельного анализа всей цепочки зависимостей.
2. Делай небольшие логические изменения с тестами. Не смешивай несвязанные архитектурные задачи в одном изменении.
3. До коммита проверь call sites, обработку ошибок, ранние выходы, потоки/мьютексы, отмену задач, сохранение пользовательских данных и обратную совместимость.
4. Не создавай второй renderer, graphics engine, input owner или независимого владельца состояния backend.
5. Не добавляй фиктивные данные и не приравнивай unknown к нулю. Unsupported, unavailable, offline, empty, stale, partial и error должны оставаться разными состояниями.
6. Не переноси filesystem, statvfs, network, Horizon service calls, парсинг крупных файлов или image decoding в render loop. SDL texture creation/upload и font rasterization выполняются только на render thread.
7. Если CI падает, зафиксируй причину, исправь её и повтори проверку на новом HEAD. Не скрывай ошибку формулировкой «почти готово».
8. Не объявляй production backend готовым после host tests или компиляции qlaunch. Не объявляй виджет готовым после появления карточки или подписи.

### После каждого логического блока и в конце сессии

1. Проверь итоговый diff и повторно прочитай изменённые участки исходников.
2. Получи новый HEAD SHA и проверь, что commit попал именно в ожидаемую ветку.
3. Запусти/проверь CI на точном HEAD. В журнал внеси run ID, event (push или pull_request), имя workflow и итог. Pending и cancelled не записывай как success.
4. Обнови раздел «Текущий статус» в начале этого файла: дата, PR, ветки, HEAD SHA, CI и фактический статус.
5. Добавь новую запись в «Историю обновлений» — не стирай предыдущие записи. Для каждой записи укажи:
   - что изменено и зачем;
   - точные файлы и commit SHA;
   - какие тесты и проверки прошли;
   - что осталось незавершённым;
   - выявленные риски и конкретный следующий шаг.
6. Если задача не завершена, явно запиши остаток и причину. Не маскируй невыполненное как «в процессе» без конкретного состояния.
7. Сверь, не устарели ли AI_HANDOVER_2026-12-13.md и AI_SESSION_HANDOFF_2026-12-13.md. Они являются историческими handoff-снимками; этот журнал — основной актуальный источник.
8. Сохрани журнал отдельным commit в той же рабочей stacked branch, если это не нарушает текущую структуру PR. Не отправляй запись только в чат — она должна быть в репозитории.
9. После записи заново прочитай актуальный файл и удостоверься, что ссылки, SHA, даты и статусы правильные.
10. В отчёте пользователю коротко раздели: сделано, проверено, не завершено, следующий шаг. Не обещай будущую фоновую работу.

## 2. Неизменяемые требования проекта

- Приложение нативное: Nintendo Switch, C++, SDL2, libnx; standalone NRO и отдельный экспериментальный HOME/qlaunch backend. Не переводить проект в web/React/WebKit.
- Один общий renderer и один input ownership model. Theme modules возвращают визуальные токены/правила, но не владеют данными, навигацией, хитбоксами, вводом, storage или launch logic.
- Логическое разрешение 1280×720, 16:9.
- Workspace: 6×3, до 12 desktops, допустимы пустые ячейки. Размеры плиток: 1×1, 2×1, 3×1, 2×2, 3×2, 2×3. Никогда не терять 2×3.
- Games, Homebrew NRO и Widgets — разные сущности. Widget нельзя запускать через game/NRO path.
- Две независимые темы: Windows 98 (legacy index 0) и SOCOMA (legacy index 1). Accent — отдельная настройка. Не смешивать их визуальные языки.
- RU/EN обязательны; проверять кириллицу, переносы, обрезку строк и реальные размеры шрифта.
- Не использовать фиктивные значения: Unknown ≠ 0. Не показывать Sleep, Friends Online, OAuth-only или другие функции до появления реального поддерживаемого backend/API.
- Не добавлять I/O, network, NS/HID service calls, image decode или SDL texture work в render loop.

---

# Часть II. Текущий статус репозитория

## 3. Git-картина на 2026-12-13

### main

- Последний проверенный HEAD main: 670876495a91cd62416fd0328a0b4c9568e60ac0.
- В рамках этой работы main напрямую не изменялся.
- Не переносить изменения из stacked PR в main вручную.

### PR #89 — Theme Modules Foundation

- Название: Introduce independent Windows 98 and SOCOMA theme modules.
- Ветка: architecture/theme-modules-foundation-20261210.
- HEAD: a759d4f322736a2e4058e10071b25489f45b7c67.
- Base: design-system/glass-foundation-20261210.
- Состояние: OPEN, DRAFT.
- Последний подтверждённый exact-HEAD CI от 2026-12-11:
  - Build DeskNX — SUCCESS;
  - Build experimental DeskNX HOME backend — SUCCESS;
  - Build Nextendo Online Overlay — SUCCESS.
- Это foundation-слой тем и storage-control plane, а не финальная визуальная приёмка и не завершённый релиз.

### PR #90 — Backend lifecycle hardening и SD scan cancellation

- Название: Harden DeskNX backend lifecycle event handling.
- Ветка: runtime/backend-machine-idempotency-20261211.
- HEAD: 1fa16df5b6ab1e281fbabd1f1556bee1127fc0bf.
- Base: architecture/theme-modules-foundation-20261210 (ветка PR #89).
- Состояние: OPEN, DRAFT.
- Ветка опережает base на 39 коммитов; текущий PR diff затрагивает 12 файлов.
- PR #90 stacked поверх PR #89. Сначала нужно решить интеграцию родительской цепочки, а не сливать #90 отдельно в main.

Изменённые файлы PR #90 на текущем HEAD:

1. docs/AI_HANDOVER_2026-12-13.md
2. docs/AI_SESSION_HANDOFF_2026-12-13.md
3. docs/BACKEND_RUNTIME_EVENT_MAP.md
4. docs/RELEASE_CONSOLIDATION_PLAN.md
5. include/desknx/NroScanner.hpp
6. projects/common/include/desknx/BackendMachine.hpp
7. projects/common/source/BackendMachine.cpp
8. source/catalog.cpp
9. source/catalog.hpp
10. source/main.cpp
11. tests/backend_machine_test.cpp
12. tests/nro_scanner_test.cpp

### Отдельная цепочка виджетов

- PR #86 — Widget implementation — Wave A + Network and Controller Status: OPEN, DRAFT; ветка implementation/widgets-wave-a-20261207; HEAD b02f7b8403adb26a08ad99d678ae9e9cec3bb620; base stage11/widget-catalog-expansion-20261207.
- PR #83 и #85 — отдельные draft PR со спецификацией и каталогом виджетов.
- Эти PR не являются частью PR #89/#90. Перед интеграцией нужно заново проверить их graph и актуальность. Не считать, что виджеты из PR #86 уже находятся в main или в PR #90.

## 4. CI на точном HEAD PR #90

На HEAD 1fa16df5b6ab1e281fbabd1f1556bee1127fc0bf подтверждены три успешных запуска:

| Workflow | Event | Run ID | Результат |
|---|---|---:|---|
| Build DeskNX | pull_request | 49097768278 | SUCCESS |
| Build experimental DeskNX HOME backend | pull_request | 49097768280 | SUCCESS |
| Build experimental DeskNX HOME backend | push | 49097763845 | SUCCESS |

В Build DeskNX успешно прошли, среди прочего:
- host model/layout/catalog-view tests;
- bounded recursive NRO scanner test;
- signed Nextendo catalogue verification test;
- BackendMachine tests;
- PendingOperationGate tests;
- application lifecycle completion policy;
- sleep/wake recovery policy;
- unified workspace snapshot transaction/recovery tests;
- native standalone NRO build;
- HOME library applet build.

В experimental HOME backend workflow успешно прошли:
- те же основные host policy и NRO scanner tests;
- compatible libnx master;
- Atmosphère libstratosphere;
- standalone NRO/library applet build;
- qlaunch backend build.

**Что это доказывает:** host tests и указанные CI builds успешны на этом exact HEAD.  
**Чего это не доказывает:** установку/запуск на физическом Switch, корректность всех действий Horizon runtime, SD remove/reinsert, Joy-Con reconnect, реальные frame-time/memory характеристики. Физическая аппаратная приёмка не подтверждена.

Предыдущие failed/cancelled runs на промежуточных SHA не являются итоговым статусом текущего HEAD. При следующем изменении этот раздел нужно перепроверить.

---

# Часть III. Что реализовано

## 5. PR #89 — независимые Theme Modules и общий UI foundation

Добавлены/сформированы:
- ThemeModule contract, ThemeRegistry и стабильные theme IDs;
- отдельные статические модули Windows98 и SOCOMA;
- DesignSystem, ThemeVisualPolicy, typography tokens;
- semantic chrome/component roles;
- общий UiComponents painter.

Тема отдаёт палитру, материалы поверхностей, bevel/elevation, радиусы, акцентные линии и typography policy. Общий frontend core остаётся владельцем геометрии, layout, данных, navigation, focus, touch/controller routing и SDL operations. Dynamic loading и второй renderer не вводились.

К semantic roles уже подключены общие поверхности и основные области интерфейса: header, workspace chrome, dock, Library, Settings, Tools, tiles/widgets, launcher backdrop, typography и shared buttons. В PR #89 CI на его точном HEAD прошёл.

Остаётся:
- screen-specific legacy drawing в source/main.cpp ещё мигрирован не полностью;
- нет полной визуальной матрицы screenshot baselines 1280×720 для обеих тем, RU/EN, экранов, модалок, focus states и всех размеров виджетов;
- нужно отдельно проверить Windows 98 и SOCOMA на реальном рендере;
- в Library renderer замечена строка SOCOMA / APPLICATION CONTROL. Проверить и убрать неверный SOCOMA branding при Windows 98;
- проверить, что тематизация не меняет layout/hitboxes/controller navigation и не добавляет SDL allocations/calls в render path.

## 6. PR #89/#90 — SD mount-generation и безопасная публикация

### StorageControlPlane и async persistence

В storage control plane используются mount generation и generation-aware commit:
- matchesGeneration(expected);
- beginCommitForGeneration(now, expected);
- StaleGeneration как отдельный отказ старого lease.

Generation передаётся в асинхронные save jobs для launcher settings, workspace snapshot/active marker и auxiliary persistence domains. В этой группе — favorites, launch history, notes, game-name overrides и artwork/cache save jobs. Старый worker должен быть остановлен на transaction/commit/publish boundary, если поколение SD изменилось.

Storage monitor применяет fail-closed логику: две последовательные ошибки statvfs переводят текущую SD в unavailable, увеличивают generation и останавливают новые commits. Автоматический remount намеренно не включён, пока каждый читатель/писатель не получит безопасный cancel/quiesce contract.

### Catalogue snapshot publication в source/main.cpp

- Каждая catalogue scan request несёт захваченный SD generation.
- Progress и final snapshot не принимаются от старого поколения.
- Потенциально большую копию vector подготавливают до lock.
- Проверка поколения и публикация snapshot защищены одним критическим участком.
- Порядок блокировок: storageCommitMutex → catalogueMutex. Обратный порядок запрещён.
- Внутри короткого критического участка используется swap, а не копирование всей коллекции.
- При отказе нужного mutex публикация завершается fail-closed.
- При stale scan сохраняется последний известный валидный catalogue; UI получает stale/complete состояние, чтобы Library не оставалась навсегда в scanning.

### Signed Nextendo cache

- При cache read generation проверяется перед чтением, после чтения и после schema/signature validation.
- SD-backed cached catalogue публикуется под storageCommitMutex → nextendoMutex, чтобы не было окна между финальной проверкой и публикацией.
- Cache write использует generation-aware atomic writer.
- Network-fetched signed catalogue остаётся отдельным сетевым результатом; его последующая запись в SD cache получает собственный текущий generation lease.

## 7. PR #90 — BackendMachine lifecycle hardening

BackendMachine остаётся host-testable policy component без libnx/Horizon calls. В нём укреплены следующие правила:

- duplicate/out-of-order MenuClosed, AppExited, SleepFinished и BusyEnded отклоняются и учитываются в dropped-event counter;
- повторные lifecycle observations не должны заново запускать lifecycle timers;
- quick-exit slot fallback выполняется только для меню, закрывшегося в MenuState::Starting, но не для hbloader applet;
- late MenuClosed отвергается, если menu holder ещё жив;
- Busy start/end повторно не стартуют и не продлевают heartbeat deadline;
- heartbeat timeout во время Busy игнорируется;
- launch/return/close commands принимаются только в видимом меню;
- title ID 0 отвергается;
- Homebrew path проверяется: sdmc:/ prefix, допустимая длина, нет embedded NUL, нет '..', расширение .nro без учёта регистра;
- новый принятый intent заменяет старый, а Return/Close отменяют отложенный launch;
- естественный AppExited не уничтожает явно выбранный в меню Title/Homebrew intent;
- HOME return, power/sleep, SD removal и watchdog recovery очищают ставшие недействительными pending intents;
- полный deferred Homebrew path доступен через deferredHomebrewPath(), потому что Action::value не хранит строковый путь.

В tests/backend_machine_test.cpp добавлены adversarial случаи для повторов/порядка событий, invalid path, conflicting intents, app exit, HOME, SD removal, sleep/power, watchdog, Busy и сохранения Homebrew path до execution.

**Ограничение:** production qlaunch sysmodule ещё не использует BackendMachine как единственного state owner. В projects/sSystem/source/main.cpp сохраняется существующий production owner (g_BackendState / TransitionTo, MenuLiveness, PendingOperationGate и Horizon-side effects). Нельзя параллельно запустить вторую изменяемую state machine.

## 8. PR #90 — bounded cancellation для SD catalogue scan

Это последний существенный функциональный блок, добавленный 2026-12-13. Коммиты блока:

- 2ba87eb1d046ae46354fa24f2dc070c6f0eeedb9 — Add bounded cancellation checkpoints to NRO directory scanner.
- cd23297769d77414d975d7ba3d06f5ec4408e1c8 — Add cancellation result and callback to catalogue scan contract.
- 9bc1e78a63d0a7b696fe3b760cc9b250a1abad25 — Test bounded cancellation during recursive NRO scanning.
- 10b9a528d8dff3da4b080c5bb6f57f3ae31011d8 — Cancel catalogue scans at SD traversal and metadata checkpoints.
- a3384e6319e3b2868b4ced67a9ec6e1ba8e43f1b — Cancel catalogue worker when its SD mount generation expires.
- 1fa16df5b6ab1e281fbabd1f1556bee1127fc0bf — Fix cancellation branch conditions in catalogue metadata scan.

### NroScanner

В include/desknx/NroScanner.hpp:
- добавлен CancelCallback и Report.cancelled;
- cancellation проверяется до входа в обход и затем с шагом CancellationCheckStride = 64 entries;
- отмена распространяется по рекурсивным каталогам;
- при отмене обход прекращается, DIR handle закрывается, complete=false;
- прежние лимиты сохранены: MaxDepth=12, MaxFiles=512, MaxEntries=65536, MaxDirectories=4096.

### catalogue::Scan

В source/catalog.hpp / source/catalog.cpp:
- ScanResult получил cancelled;
- Scan принимает CancelCallback + context;
- cancellation checkpoints добавлены между service/cache phases, при обходе директорий, проверке метаданных, обработке game/NRO records и перед несколькими cache writes;
- CollectNrosIncremental умеет прерывать работу при изменении SD generation;
- отменённый результат не должен публиковаться как полноценный новый catalogue;
- проверки добавлены и в startup synchronous fallback, если создать scan thread не удалось.

### Интеграция в main.cpp

CatalogueScanRequest несёт storage generation. catalogueScanCancelRequested проверяет его через storageGenerationMatches(). После изменения generation scan получает отмену. В конце result.cancelled запрещает normal snapshot publication; last-good catalogue остаётся на экране и отмечается stale.

### Тесты NRO scanner

В tests/nro_scanner_test.cpp добавлены:
- тест cancel callback на ограниченном checkpoint;
- проверка Report.cancelled=true и complete=false;
- проверка, что обход прекращается до полного прохода большой директории;
- уже существующие сценарии вложенных каталогов, скрытых/внутренних папок, глубины, лимита 8192+ entries, 512/513 NRO, missing root и классификации d_type сохранены.

**Граница этой реализации:** это bounded cancellation каталожного scan, а не законченная транзакционная изоляция всех SD cache operations. Отмена проверяется между фазами и перед некоторыми writes, но отдельные cache writer функции в source/catalog.cpp всё ещё используют свои temp/replace пути и не получают generation-aware commit callback внутри самой операции записи/rename. Если SD generation изменится уже после последней проверки и во время такого writer, остаётся race window. Это один из ближайших P1 пунктов.

---

# Часть IV. Что не завершено

## 9. Storage / SD lifecycle — главный следующий приоритет

Сейчас есть generation-aware persistence path в main, stale catalogue publication guard, Nextendo signed-cache guard и cancellation checkpoints в catalogue scan. Но ещё не доказана полная безопасность всех SD readers/writers.

Остаток:

1. В source/catalog.cpp cache writers для NRO metadata, directory stamps, game timestamps, game names и catalogue cache нужно привести к общему generation-aware atomic writer/commit boundary. Одного cancellation check непосредственно перед вызовом недостаточно.
2. Read-side cache parsing должен быть ограничен по объёму/длине строк (частично уже есть), проверять cancel после чтения и не публиковать частично прочитанные данные.
3. NroScanner cancellation stride 64 bounded по числу entries, но отдельные filesystem calls могут задерживаться; это не абсолютный wall-clock timeout.
4. catalogueScanCancelRequested сейчас отменяет scan при stale SD generation. Отдельный lifecycle cancellation token для штатного shutdown/остановки worker ещё нужно спроектировать и проверить.
5. Нужно доказать порядок shutdown: stop accepting work → signal cancel → bounded join/quiescence → destroy mutex/services. Нельзя уничтожать mutex, пока worker может к нему обратиться.
6. Artwork/SteamGridDB cache fetch/prune/write и related image workers требуют epoch/cancellation audit.
7. Font asset/file loading workers и кэши требуют аналогичной проверки.
8. Widget providers должны отвергать результаты старого SD/catalogue/config revision и не обновлять уже переиспользованную плитку.
9. Не включать auto-remount до покрытия всех критических worker owners generation/cancel/shutdown guard.

Нужно добавить тесты на:
- generation changes во время directory scan;
- generation changes после чтения файла и до publish;
- generation changes во время temp write;
- rename/replace/commit failure;
- worker completion после cancel;
- shutdown с активной задачей;
- несколько одновременных запросов на одну cache key;
- сохранение последней валидной cache/backup при каждой ошибке.

## 10. Production backend ещё не мигрирован

docs/BACKEND_RUNTIME_EVENT_MAP.md описывает реальные production owners и event mapping.

В projects/sSystem/source/main.cpp по-прежнему существуют:
- g_BackendState и TransitionTo();
- MenuLiveness;
- PendingOperationGate;
- PumpAppletMessages();
- DrainMenuCommands();
- HandleMenuClosed();
- applet-holder, AM, ECS/hbloader и Horizon side effects.

BackendMachine не содержит полного production adapter contract. До интеграции требуется сохранить:
- AccountUid, launch flags и параметры Title launch;
- Homebrew argv и передачу payload;
- external AM launch requests и background launch за открытым menu;
- HomebrewStarting vs HomebrewRunning semantics;
- stop/join holder result и fail/recovery paths;
- ровно один release/cancel для PendingOperationGate;
- sleep failure, reboot/shutdown vs sleep, richer wake recovery;
- result выполнения Horizon action, а не только enum ActionKind.

Порядок: расширить pure model → добавить sysmodule adapter → parity tests → доказать единый canonical state owner → только потом переключить production ownership. Не включать два watchdog/state owners одновременно.

## 11. Theme migration не завершена

- В main.cpp ещё остаются legacy screen-specific theme decisions/drawing.
- Library header содержит SOCOMA-oriented hard-coded line; проверить её при Windows 98.
- Нужны screenshot baselines 1280×720 для двух тем, RU/EN, Workspace, Library, Settings, Tools, modal/focus и всех шести widget sizes.
- Проверить visual identity каждой темы, hitboxes и touch/controller parity.
- Проверить draw call count, allocations и font/texture budgets.

## 12. Не все 21 виджет реализованы

21 тип — это каталог/specification, а не число готовых виджетов.

10 существующих:
Clock, Battery, System Monitor, Recent, Storage, Calendar, Nextendo, Favorites, Game Library, Quick Settings.

11 предлагаемых:
Network Status, Controller Status, Playtime, Notes, Profile, Screenshot Gallery, Downloads & Transfers, Update Center, Friends, Music, System Alerts.

PR #86 — отдельная draft-ветка, включающая snapshot foundation, Network Status и Controller Status и отдельные исправления старых widgets. Нужно сверить её текущий dependency graph перед дальнейшей интеграцией.

Подтверждённый пробел по текущему исходнику:
- Clock/Calendar drawing code ещё использует std::time / std::localtime / strftime непосредственно в renderer path; ClockSnapshot.hpp пока содержит CalendarMetrics, а не полноценный immutable frame-time snapshot.
- Battery/System требуют проверки availability/timestamps, wake/session loss и реального SPL behavior.
- Recent/Playtime должны отличать queried-zero от unknown и иметь revisioned bounded data.
- Favorites/Game Library требуют проверки cache invalidation и deleted-title reconciliation.
- Nextendo должен разделять общий online total и installed-title breakdown; expired/unknown не должны выглядеть как 0.
- Quick Settings нуждается в Pending/Confirmed/Rejected/Timeout и read-back confirmation.
- Каждый тип должен иметь содержательную иерархию во всех размерах: 1×1, 2×1, 3×1, 2×2, 3×2 и 2×3; 2×3 — отдельная portrait-компоновка.

P2/P3 widgets делать только при наличии реального источника и безопасного lifecycle. Friends требует OAuth consent/security; Music — отдельный audio engine, focus и suspend/resume policy.

## 13. Workspace, persistence migration и release acceptance

- Требуется проверить stable workspace IDs и migration, не опираясь только на индексы/имена.
- Проверить старые DESKNX layout/active markers, versioned/idempotent migration, backups и rollback.
- Пройти все cache/settings/history/favorites/notes/name override/workspace save paths на crash/rename/commit failure.
- Не удалять старые данные при неизвестной схеме; unknown future codes/fields должны сохраняться.
- Не считать HOME library applet artifact install-ready без явного подтверждения workflow/manifest.
- Физическая Switch acceptance не выполнена/не зафиксирована. Нужны реальные device logs для HOME, title/NRO launch, SD removal/reinsert, sleep/wake, Busy/heartbeat, Joy-Con reconnect, network expiry, long-session frame pacing, memory и shutdown worker joins.

---

# Часть V. План следующей работы

## 14. Приоритет P0 — подтвердить чистоту текущей ветки

1. Получить актуальный HEAD PR #90 и current PR #89 base/head.
2. Повторно проверить exact-head Actions.
3. Проверить полный diff PR #90, прежде всего source/catalog.cpp, NroScanner.hpp и source/main.cpp.
4. Проверить каждый cancellation checkpoint и каждый cache writer; убедиться, что cancelled scan не пишет partial inventory и не публикует stale snapshot.
5. Проверить lock order storageCommitMutex → catalogueMutex / nextendoMutex, ранние выходы и mutex-failure handling.
6. Добавить тест на generation race вокруг cache publication. После изменений повторить все current CI workflows.

Exit criteria: нет скрытых stale publish/cache write paths в текущем catalogue flow; все ветки отмены завершаются предсказуемо; exact-head CI green.

## 15. Приоритет P1 — закончить SD worker lifecycle

### P1.1 Cache transactions

- Ввести единый context/contract для cache I/O с captured generation.
- Для каждого cache read проверить generation после bounded read/parse и перед выдачей результата.
- Для каждого cache write использовать atomic temp/replace/backup writer с generation-aware commit callbacks до temp commit и до publish commit.
- Не держать storage mutex во время длительного filesystem I/O. Generation проверять через безопасные transaction boundaries.
- Сохранить backups и старую корректную версию файла при stale/cancel/error.
- Покрыть NRO metadata, directory stamps, game timestamps, game names и catalogue cache.

### P1.2 Worker cancellation and shutdown

- Разделить причины отмены: storage generation changed, user/feature cancel, application shutdown.
- У каждого worker должны быть owner, request revision, cancel token/callback, bounded checkpoints, completion state и join policy.
- Проверить, что worker не использует mutex/service после shutdown.
- Не вводить auto-remount, пока все SD workers не могут quiesce и старые задачи не отбрасывают результат.

### P1.3 Other SD-backed workers

После catalogue:
- artwork and SteamGridDB cache;
- image decode/request queues;
- fonts;
- workspace/settings/favorites/history/notes jobs;
- widget providers, использующие SD/catalogue/config revisions.

Для каждого зафиксировать data source, owner, generation capture, cancellation, stale completion handling, retry/backoff, shutdown and tests.

## 16. Приоритет P2 — production backend adapter и parity

1. Следовать BACKEND_RUNTIME_EVENT_MAP.md.
2. Заморозить adapter contract и список реальных production inputs/actions.
3. Дополнить model недостающими Title metadata, AccountUid/flags, NRO argv, external launch request source, holder stop result, operation-gate lifecycle и sleep recovery context.
4. Сделать ordered parity tests между production event adapter и host model, включая adversarial sequences.
5. Только при parity подключать BackendMachine.cpp в qlaunch build.
6. Перевести state ownership за один контролируемый этап с rollback/feature gate. Удалить независимую мутабельность g_BackendState только когда все действия/ошибки перенесены.
7. Затем проверить физический Switch.

## 17. Приоритет P3 — завершить ThemeModule migration

1. Инвентаризировать оставшиеся screen-specific branch/string/color решения в main.cpp.
2. Перевести их на semantic ThemeModule roles без изменения geometry/hitboxes.
3. Исправить misleading SOCOMA Library branding для Windows 98.
4. Подготовить visual regression fixtures: 1280×720, Windows98/SOCOMA, RU/EN, Workspace/Library/Settings/Tools, modals/focus, all widget sizes.
5. Сравнить draw calls, allocations, font textures и frame timing до/после.

## 18. Приоритет P4 — Widgets Wave B

1. Начать с shared once-per-frame Clock + Calendar snapshot и tests на timezone/DST/midnight/month/year/leap-year boundaries.
2. Затем typed Battery/System snapshots и service recovery.
3. Затем Recent/Playtime, Favorites/GameLibrary, Nextendo freshness/installed breakdown и Quick Settings command confirmation.
4. После этого P2/P3 widgets.
5. Для каждого виджета обязательны реальные data source, failure/empty/stale states, шесть размеров, input actions, persistence/refresh contract, host tests и hardware validation.

## 19. Приоритет P5 — workspace и релиз

- stable workspace IDs and migration;
- crash-safe versioned persistent domains;
- exact-head CI green;
- package provenance/checksums/manifests;
- review standalone artifacts and truthful installability labels;
- physical Switch acceptance matrix with logs;
- только после этого обсуждать продвижение stacked PR chain к main.

---

# Часть VI. История обновлений

## 2026-12-13 — bounded cancellation для SD catalogue scan и актуальный handoff

### Что добавлено

- NroScanner получил CancelCallback, Report.cancelled и bounded checkpoints каждые 64 entries. Рекурсивный обход прекращается корректно и закрывает DIR handle.
- catalogue::Scan получил CancelCallback и явный cancelled result. Проверки добавлены в ключевые scan phases, NRO traversal, metadata loops и перед рядом cache write operations.
- main.cpp передаёт callback, проверяющий captured SD mount generation; устаревший catalogue scan отменяется и не публикует partial snapshot.
- Сохранены NRO traversal caps и существующая диагностика.
- Добавлены тесты cancellation и сохранены проверки вложенных каталогов, скрытых папок, глубины, entries cap и 512/513 NRO.
- В предыдущем цикле PR #90 также закреплены backend lifecycle idempotency, Homebrew payload preservation, atomic catalogue/Nextendo snapshot publication и fail-closed mutex handling.

### Коммиты функционального блока

- 2ba87eb1d046ae46354fa24f2dc070c6f0eeedb9 — scanner cancellation;
- cd23297769d77414d975d7ba3d06f5ec4408e1c8 — catalogue cancellation contract;
- 9bc1e78a63d0a7b696fe3b760cc9b250a1abad25 — scanner cancellation test;
- 10b9a528d8dff3da4b080c5bb6f57f3ae31011d8 — scan checkpoints;
- a3384e6319e3b2868b4ced67a9ec6e1ba8e43f1b — generation mismatch cancellation;
- 1fa16df5b6ab1e281fbabd1f1556bee1127fc0bf — cancellation branch-condition fix.

### Проверки

- Build DeskNX, run 49097768278 — SUCCESS на exact HEAD 1fa16df5...
- Experimental HOME backend, pull_request run 49097768280 — SUCCESS на exact HEAD 1fa16df5...
- Experimental HOME backend, push run 49097763845 — SUCCESS на exact HEAD 1fa16df5...
- Host NRO scanner test прошёл, включая bounded cancellation.
- BackendMachine, operation gate, lifecycle, sleep/wake и workspace transaction tests прошли.
- Native standalone NRO и HOME library applet build прошли.
- Compatible libnx, Atmosphère libstratosphere и qlaunch backend build прошли.

### Что осталось

- Cache writes внутри source/catalog.cpp ещё не имеют generation-aware commit callback внутри каждой temp/replace транзакции.
- Нет доказанной полной cancel/quiescence/shutdown модели для всех workers.
- Artwork/SteamGridDB/fonts/widgets ещё требуют отдельной generation safety.
- Production qlaunch state owner не заменён на BackendMachine.
- Screen-level theme migration не закончена.
- Все 21 widgets не реализованы.
- Физический Switch test не выполнен/не подтверждён.
- PR #89 и #90 остаются OPEN, DRAFT; main не изменялся.

### Следующий шаг

Продолжить P1.1: инвентаризировать и перевести cache read/write функции source/catalog.cpp на generation-aware atomic persistence contract. Добавить тесты смены SD generation во время temp write и перед publish/rename. Не включать auto-remount.

---

## Шаблон следующей записи

Скопируй этот шаблон в конец раздела «История обновлений» после следующего логического блока:

### YYYY-MM-DD — краткое название этапа

**PR / branch / HEAD:**  
**Commits:**  

**Сделано**
- ...

**Проверки**
- Workflow + run ID + exact HEAD + result.
- Host/device tests отдельно.

**Не завершено**
- ...

**Риски**
- ...

**Следующий шаг**
- ...

Не удаляй старые записи. Если HEAD или CI изменились, обнови также текущий статус в Части II и не оставляй старые данные в качестве актуальных.
