# DeskNX / Transwitch — глобальное техническое задание продукта, Backend и UI/UX

**Документ:** Global Product, Backend & UX/UI Master Specification  
**Версия:** 1.0  
**Дата:** 14 декабря 2026  
**Статус:** нормативное целевое ТЗ и план реализации; не является отчётом о готовности функций  
**Репозиторий:** moroskinbiba-crypto/Transwitch  
**Базовая ветка документа:** main, commit 670876495a91cd62416fd0328a0b4c9568e60ac0  
**Рабочая ветка:** docs/global-product-ux-backend-spec-20261214

---

## 0. Назначение, область действия и правила чтения

Этот документ — единый продуктовый и инженерный контракт DeskNX / Transwitch. Он задаёт не только внешний вид, но и архитектуру, поведение, владение состоянием, обработку ошибок, хранение пользовательских данных, системные ограничения Nintendo Switch, тестирование и критерии выпуска.

Документ предназначен для владельца продукта, технического директора, дизайн-директора, разработчиков C++/SDL2/libnx, QA и следующих AI-агентов. Он должен позволять продолжать работу без повторного выяснения продуктовых решений и без догадок о том, как должна вести себя конкретная кнопка, плитка, форма, виджет или фоновая задача.

### 0.1. Нормативные формулировки

- **MUST / ОБЯЗАТЕЛЬНО** — требование выпуска. Нарушение блокирует приёмку.
- **MUST NOT / ЗАПРЕЩЕНО** — поведение, которое нельзя добавлять.
- **SHOULD / СЛЕДУЕТ** — архитектурное или UX-решение по умолчанию. Отступление требует объяснения и теста.
- **MAY / ДОПУСТИМО** — необязательная возможность при наличии реального источника данных и безопасного жизненного цикла.
- **P0** — блокирующая безопасность, потеря данных, ложные действия или критическая нестабильность.
- **P1** — основная функциональность и согласованность UX.
- **P2** — расширение после стабилизации ядра.
- **P3** — функции, требующие отдельного исследования, API, разрешений или аппаратного подтверждения.

### 0.2. Главная продуктовая цель

DeskNX — быстрый, предсказуемый, визуально законченный нативный домашний экран и лаунчер для Nintendo Switch. Он должен обеспечивать:
1. быстрый доступ к играм, Homebrew NRO, рабочим столам и полезным локальным виджетам;
2. понятное управление Joy-Con / Pro Controller и сенсорным экраном;
3. надёжное восстановление после запуска игры, возврата в HOME, сна, ошибок сервисов и проблем SD-карты;
4. безопасное хранение раскладки и настроек без потери данных;
5. две самостоятельные дизайн-системы — Windows 98 и SOCOMA;
6. честное отображение реальных данных: неизвестное значение не выдаётся за ноль, сеть не выдаётся за присутствие игроков, недоступная функция не маскируется под работающую.

### 0.3. Область действия

В ТЗ входят:
- standalone DeskNX NRO;
- общий нативный SDL2 UI;
- экспериментальный HOME library applet / qlaunch backend как отдельный режим и отдельный release gate;
- каталог игр и Homebrew NRO;
- рабочие столы и плитки;
- виджеты;
- верхняя навигация, dock, Tools, Library, Settings, Pads, Gallery, Profile;
- все модальные окна, picker-экраны, контекстные меню и состояния ввода;
- storage, persistence, lifecycle backend, telemetry, network status, worker queues;
- миграция и удаление интеграции Nextendo;
- QA, производительность, совместимость и выпуск.

### 0.4. Что документ НЕ разрешает

Документ не разрешает:
- переписывать приложение с нуля;
- переводить его на WebKit, HTML, React или браузер;
- вводить второй renderer, вторую SDL window abstraction или параллельную input-систему;
- подключать альтернативный онлайн-сервис вместо Nextendo без отдельного согласованного проекта;
- считать все описанные виджеты уже реализованными;
- сливать stacked draft PR только потому, что новый документ готов;
- объявлять qlaunch replacement production-ready после одной успешной компиляции.

---

## 1. Неизменяемые ограничения и фактическая платформа

### 1.1. Технологическая основа

- Продукт — нативный C++ application для Nintendo Switch.
- UI — SDL2, текущий shared renderer и существующий UI/component layer.
- Системные операции — через libnx / Horizon и существующие адаптеры проекта.
- Standalone NRO и экспериментальный HOME/qlaunch runtime — разные режимы эксплуатации.
- Главный UI entry point остаётся нативным; новые экраны используют существующие application state, SurfaceManager, renderer и input ownership.
- Theme modules являются статическими C++ модулями. Динамическая загрузка тем не вводится.

### 1.2. Геометрия

- Логическое разрешение: **1280×720**, 16:9.
- Workspace: **6 столбцов × 3 строки**.
- Максимум: **12 рабочих столов**.
- Пустые ячейки допустимы и являются полноценным местом для размещения.
- Разрешённые размеры плиток, записываемые в layout:
  - 1×1;
  - 2×1;
  - 3×1;
  - 2×2;
  - 3×2;
  - 2×3.
- 2×3 — отдельный портретный формат. Его нельзя удалять, автоматически заменять на 3×2 или рендерить как горизонтальную карточку, обрезанную вертикальным контейнером.
- Геометрия, границы касаний и controller focus должны вычисляться общими layout-функциями; рисование и hit testing не должны иметь независимые наборы прямоугольников.

### 1.3. Семантическое разделение сущностей

В системе существуют три принципиально разные группы:

| Тип | Что это | Разрешённое действие |
|---|---|---|
| Game | Установленное приложение Horizon с валидным Title ID | Запуск через game launch adapter |
| Homebrew NRO | Файл .nro на SD с валидированным путём | Запуск через Homebrew loader / поддерживаемый standalone route |
| Widget | Локальный или platform-backed информационный компонент | Открыть собственный widget handler / editor |

Widget никогда не передаётся в game/NRO chain-load. Homebrew никогда не трактуется как установленная игра. Удаление плитки с рабочего стола не удаляет установленную игру или исходный NRO.

### 1.4. Темы

Поддерживаются только:
- **Windows 98** — классическая непрозрачная поверхность, чёткие границы, raised/sunken bevel, системные панели и компактные прямоугольные controls.
- **SOCOMA** — самостоятельная современная тёмная стеклянная система: полупрозрачные материалы, мягкая глубина, restrained glow, тонкие границы и акцентные линии.

Требования:
- Windows 98 = persisted theme index 0.
- SOCOMA = persisted theme index 1.
- Accent color — отдельная настройка, не третья тема.
- Нельзя смешивать Windows 98 bevel с SOCOMA glass в одном и том же компоненте, если это не явно описанный семантический элемент.
- Theme module управляет токенами и визуальной политикой, но не навигацией, input, launch, storage, network, данными, hit testing и SDL thread ownership.
- Неизвестный theme id безопасно разрешается в Windows 98 без повреждения настроек.

### 1.5. Локализация

- Русский и английский — обязательные языки первой линии.
- Все строки интерфейса проходят через localization layer.
- Не допускается хардкод английских подписей на экранах, где остальная часть интерфейса локализована.
- Нельзя обрезать UTF-8 по байтам. Использовать UTF-8-safe truncation/wrapping и проверять реальную ширину текста.
- Имена игр, NRO, пользовательские названия рабочих столов и заметки не переводятся автоматически.
- При смене языка текущий screen, выбранный элемент, scroll offset и введённый текст сохраняются.

### 1.6. Базовые правила честности интерфейса

- Unknown ≠ 0.
- Empty ≠ Unavailable.
- Offline ≠ Error.
- Stale ≠ Fresh.
- Unsupported ≠ Disabled-by-user.
- Pending ≠ Confirmed.
- Нажатие на кнопку не доказывает, что системная операция завершилась.
- Если сервис не подтвердил состояние, UI показывает Unknown / Checking / Unavailable, а не правдоподобное значение по умолчанию.
- Если действие не поддерживается текущим runtime, его нельзя отображать как активную кнопку.

---

## 2. Продуктовая архитектура

### 2.1. Целевое разделение слоёв

Сохраняется один нативный процесс и один UI pipeline. Логические границы должны быть следующими:

1. **Platform adapters**
   - libnx / Horizon;
   - NS installed-title catalogue;
   - AM application launch / applet lifecycle;
   - AccountUid/profile adapter;
   - HID / controller state;
   - PSM battery;
   - SPL / firmware metadata;
   - NIFM / SetSys network state;
   - PDM play statistics;
   - Album applet;
   - filesystem / SD mount / commits.

2. **Domain services**
   - AppCatalog;
   - LaunchService;
   - WorkspaceService;
   - PersistenceService;
   - HistoryService;
   - FavoritesService;
   - TelemetryService;
   - WidgetProviders;
   - ArtworkService;
   - DiagnosticsService.

3. **Application use cases**
   - OpenLibrary;
   - SearchCatalogue;
   - AddToWorkspace;
   - LaunchGame;
   - LaunchHomebrew;
   - ReturnToGame;
   - MoveTile;
   - ResizeTile;
   - AddWidget;
   - ConfigureWidget;
   - SaveWorkspace;
   - ChangeTheme;
   - OpenGallery;
   - OpenControllerSupport;
   - ExecutePowerAction.

4. **Presentation state**
   - immutable/copied view snapshots;
   - active surface and modal stack;
   - selected item, focus and scroll state;
   - pending command result;
   - widget render snapshots.

5. **UI components**
   - UiComponents;
   - TileRenderer;
   - VisualEngine;
   - ThemeRegistry / ThemeModule;
   - localization and typography;
   - layout and hit-target calculators.

6. **SDL renderer**
   - единственный SDL renderer;
   - все SDL draw/texture upload/font raster operations — на renderer thread;
   - получает готовые значения, текстуры и bounds.

### 2.2. Архитектурные запреты

Запрещено:
- вызывать filesystem, statvfs, NS, AM, HID, NIFM, PDM или network из draw-функций;
- читать или парсить большие файлы в render loop;
- декодировать PNG/JPEG/SVG в render loop;
- создавать SDL texture из worker thread;
- держать одновременно две независимые версии одного источника состояния;
- копировать и сортировать весь catalogue ради отрисовки одного виджета;
- передавать в renderer service handles, сырые указатели на mutable provider memory или callbacks;
- использовать бесконечные очереди и неограниченные коллекции;
- делать синхронное сохранение целой раскладки при каждом движении focus.

### 2.3. Snapshot contract

Каждый provider публикует завершённый value snapshot:
- Availability: Cold, Loading, Ready, Refreshing, Stale, Partial, Empty, Offline, Unavailable, SetupRequired, Error;
- Source и typed ErrorCode;
- monotonic updatedAtMs;
- revision;
- hasValue;
- bounded payload.

Правила:
- Валидная пустая коллекция имеет hasValue=true и Availability::Empty.
- Неуспешная первая загрузка не должна превращаться в пустую успешную коллекцию.
- Freshness вычисляется monotonic clock, не wall clock.
- Нулевой или будущий timestamp не считается свежим.
- Snapshot не содержит SDL texture, file handle, service handle, token, password или указатель в память provider.
- UI считывает согласованный snapshot, а не опрашивает источник в процессе рисования.

### 2.4. Команды и операции

Все действия, которые могут завершиться ошибкой, должны иметь lifecycle:
- Idle;
- Pending;
- Confirmed;
- Rejected;
- Timeout;
- Cancelled;
- Disabled.

Для destructive/system command обязательны:
- валидированный command payload;
- уникальный request id;
- bounded timeout;
- защита от дубля;
- отмена, если владелец операции исчез;
- подтверждение фактического результата через read-back или completion event;
- человекочитаемая причина отказа;
- безопасная повторная попытка.

Нельзя показывать зелёное состояние или success toast до подтверждения выполнения.

### 2.5. Worker lifecycle

Каждый worker/job обязан иметь:
- одного владельца;
- bounded queue;
- максимальный размер payload;
- coalescing key для повторяющихся refresh;
- monotonic timeout;
- cancellation predicate;
- generation/revision token;
- success/failure/cancelled result;
- publication guard;
- shutdown/join contract;
- диагностические метрики.

При удалении виджета, смене конфигурации, workspace или SD generation устаревший результат не должен применяться к новому объекту с тем же индексом. Используются stable id + revision, а не индекс в vector.

Порядок завершения приложения:
1. прекратить приём новых пользовательских jobs;
2. отключить периодическое планирование и новые сетевые запросы;
3. выставить cancellation flags;
4. дождаться bounded quiescence/join;
5. сохранить только безопасные завершённые snapshots;
6. закрыть platform sessions;
7. уничтожить mutex/queues;
8. закрыть renderer и SDL.

Запрещено уничтожать mutex, пока worker ещё может его использовать.

### 2.6. Storage lifecycle

SD — отдельный ресурс с mount generation.

Обязательные свойства:
- SD unavailable не маскируется пустым каталогом;
- stale generation не может сделать publish/commit;
- temp/backup/primary операции транзакционны;
- старый worker не пишет в новую SD generation;
- ошибка rename/commit не уничтожает последнюю валидную копию;
- резервная копия не удаляется до подтверждённого commit;
- automatic remount запрещён до доказанной quiescence всех SD workers;
- recoverable state и причина отказа видимы в Diagnostics.

---

## 3. Runtime modes и системный backend

### 3.1. Standalone NRO

Standalone NRO — основной и обязательный режим продукта.

Поведение:
- запускается из Homebrew Menu;
- создаёт собственное SDL окно и основной input/render loop;
- получает выбранный Horizon профиль из системного контекста;
- не заявляет возможность произвольно переключить AccountUid, если публичный standalone launch API этого не предоставляет;
- запускает установленную игру через поддерживаемый Horizon application launch API;
- запускает NRO только через валидированный Homebrew path;
- возвращается после закрытия приложения в согласованное состояние;
- продолжает работать при недоступности необязательных providers.

В standalone нельзя показывать активный profile selector, который обещает изменить пользователя игры. Вместо него показывается Current system profile / SYSTEM и пояснение, что профиль выбирается средствами Horizon.

### 3.2. Experimental HOME / qlaunch mode

HOME replacement — отдельный экспериментальный runtime, не обязательный для использования standalone NRO.

Дополнительные требования:
- AccountUid передаётся только при наличии реального account adapter;
- title launch flags и startup-user semantics сохраняются;
- игры с StartupUserAccount=None сохраняют собственный player-selection flow;
- HOME menu holder, hbloader, ECS, AM notifications, PendingOperationGate и qlaunch recovery остаются под единственным production owner;
- Sleep / Reboot / Shutdown разрешены только если реальный system backend способен обработать действие и восстановить состояние;
- установщик обязан иметь понятный rollback/recovery path;
- сборка qlaunch не означает готовность установщика или безопасное состояние консоли.

### 3.3. Backend state ownership

До migration parity production qlaunch backend сохраняет существующего owner состояния:
- g_BackendState / TransitionTo;
- MenuLiveness;
- PendingOperationGate;
- PumpAppletMessages;
- DrainMenuCommands;
- HandleMenuClosed;
- Horizon applet holder and AM lifecycle.

BackendMachine разрешается использовать как production owner только после:
1. адаптера, переводящего проверенные Horizon events в domain events;
2. эквивалентного представления UID, launch flags, Homebrew argv и external AM launch requests;
3. явного результата stop/join holder;
4. согласования PendingOperationGate;
5. эквивалентного sleep/wake recovery;
6. parity tests по упорядоченным и adversarial event sequences;
7. единственного canonical state owner;
8. rollback gate и аппаратного подтверждения.

Запрещено включать BackendMachine рядом со старым state owner и разрешать обеим машинам менять состояние или запускать собственные watchdog. Это создаёт двойные launches, false restart и race между close/return/sleep.

### 3.4. Launch / resume lifecycle

Для запуска игры:
1. убедиться, что выбранная сущность — Game;
2. проверить Title ID;
3. проверить текущий applet/runtime state;
4. получить валидные launch params;
5. зарезервировать PendingOperationGate;
6. сохранить выбранный intent;
7. корректно остановить HOME applet и дождаться holder termination;
8. выполнить launch;
9. при отказе вернуть focus и показать точную причину;
10. освободить gate ровно один раз.

Для Homebrew:
1. убедиться, что сущность — NRO;
2. path строго начинается с sdmc:/;
3. ограничить длину;
4. reject embedded NUL, traversal components, недопустимое расширение;
5. проверить наличие файла на этапе подготовки, не в render loop;
6. передать payload/argv без потери;
7. корректно обработать hbloader start, NRO handoff и NRO exit;
8. при SD removal отменить pending launch и восстановить безопасный HOME route.

Resume — отдельная команда от Launch. Если игра suspended, A/Resume не должен вызывать новую установку/запуск того же приложения. При failed resume UI возвращается к безопасному состоянию и не теряет workspace selection.

### 3.5. HOME / Applet event rules

Обязательные события:
- MenuReady;
- Heartbeat;
- BusyStarted / BusyEnded;
- MenuClosed;
- AppCreated / AppForeground / AppSuspended / AppExited;
- HomeShort;
- PowerRequested / SleepFinished;
- SdRemoved;
- MenuReadyTimeout;
- HeartbeatTimeout;
- external application launch;
- holder stop success/failure.

Каждое событие должно быть:
- idempotent where applicable;
- validated;
- counted/logged on unexpected order;
- protected against duplicate dispatch;
- tested with late and out-of-order delivery.

Нельзя трактовать Hb applet close как failed HOME slot. Нельзя запускать второй HOME, пока первый holder ещё жив. Нельзя удалять выбранный launch intent при естественном выходе предыдущей игры, если intent был явно выбран пользователем и ещё валиден.

---

## 4. Полное удаление Nextendo

### 4.1. Продуктовое решение

Интеграция Nextendo удаляется из DeskNX полностью. В дальнейшем Transwitch не зависит от Nextendo API, учётной записи, signed catalogue, presence feed, online game count или совместимости версий, полученной от Nextendo.

Это решение пользователя и архитектурное требование проекта. Оно не означает, что мы самостоятельно подтверждаем юридическую причину или текущее состояние всех серверов.

Публичные данные на 14 декабря 2026 противоречивы: доступная главная страница Nextendo ещё показывает online status и публикации ноября; сообществах опубликованы сообщения от 12 декабря о закрытии серверов и удалении публичной GitHub-организации. Поэтому публичная доступность страницы не используется как основание сохранять зависимость. В рамках этого ТЗ интеграция удаляется независимо от того, отвечает ли часть публичной инфраструктуры.

Ссылки для контекста:
- https://nextendo.network/
- https://github.com/zortos293/Lichii/issues/3349
- https://www.reddit.com/r/SwitchPirates/comments/1yjec8r/nextendo_network_got_taken_down_after_mario_kart/

### 4.2. Что подлежит удалению

Инвентаризировать и удалить из Transwitch:
- Nextendo presence feed и polling worker;
- NextendoPlayers / PresenceFeed;
- Nextendo signed GameCatalog / compatibility catalogue;
- все сетевые endpoints, response parsers, signatures, refresh scheduling и retry logic, используемые только этой интеграцией;
- Nextendo Client ID, endpoint, settings keys и editor screens;
- Nextendo header badge / online count;
- Nextendo Tools/modal surface;
- Nextendo widget renderer/provider/editor settings;
- Nextendo per-game players count;
- Nextendo compatibility/version verdicts в Library details;
- Nextendo cache files, temp files, backup files и manifests;
- Nextendo-only tests, fixtures и mocked API infrastructure;
- Nextendo-only CI workflow, build artifact и release packaging step;
- Nextendo-specific text, icons, docs, screenshots, translations and README claims;
- Nextendo-only package dependencies, если после inventory они нигде больше не используются.

Удаление не должно затрагивать:
- локальный Network Status (NIFM / SetSys);
- SteamGridDB, если его независимый artwork workflow остаётся нужен и безопасен;
- generic HTTP/TLS helpers, используемые другими реально включёнными функциями;
- controller, battery, system telemetry, local library, NACP, PDM;
- независимые overlay/RoomCircuit репозитории и пользовательские проекты, не входящие в Transwitch. Любое удаление за границами этого репозитория требует отдельного задания.

### 4.3. Что должно заменить Nextendo

**Ничего, что имитирует онлайн-платформу.**

Network Status — локальный виджет подключения консоли. Он показывает только то, что подтверждает локальный системный API: радио, Wi-Fi connection, известный интерфейс, локальный IP (если разрешено настройкой), состояние получения сети и ошибку/недоступность сервиса.

Network Status не показывает:
- игроков онлайн;
- игровые комнаты;
- присутствие друзей;
- совместимость game versions;
- серверный рейтинг;
- matchmaking;
- cloud saves;
- «online» статус игры только потому, что Switch подключён к Wi-Fi.

Новый сторонний online provider не добавляется автоматически. Для такого будущего проекта потребуются отдельные источники, правовая/лицензионная оценка, security review, consent, API contract, эксплуатационный владелец и отдельное решение пользователя.

### 4.4. Миграция старых layouts и данных

Исторические persisted type codes:
- X — Nextendo;
- P — legacy alias Nextendo.

Эти коды не переиспользуются под Network Status или другой виджет.

Правило миграции:
1. обнаружить X/P в старом layout;
2. не запускать старый provider и не загружать cache;
3. преобразовать плитку в Unsupported / Retired integration placeholder, сохранив workspace, x/y, w/h, tile order и прочие независимые настройки;
4. вывести локализованное сообщение «Этот виджет удалён» / «This widget was removed»;
5. предложить явное действие Remove widget;
6. не удалять плитку автоматически при первом старте;
7. после явного удаления записать новый layout атомарно;
8. миграция идемпотентна, повторный запуск не создаёт дубликаты;
9. старые settings keys больше не читаются как активные настройки;
10. после backup/recovery окна Nextendo cache очищается безопасной отдельной операцией.

Необходимо сохранять X/P как tombstoned historical identifiers в migration tests. Запрещено повторно присваивать эти коды новой функции.

### 4.5. Проверки полного удаления

- static search по source/include/projects/docs/assets/workflows;
- нет активных Nextendo symbols, worker launch, endpoint strings, client ID settings и scheduled requests;
- нет Nextendo badge, modal, widget picker row и compatibility detail;
- на чистой установке нет Nextendo cache/credential creation;
- старый layout с X и P мигрируется и открывается;
- пользовательские layouts не теряют позиции других плиток;
- Network Status работает при полном отсутствии Nextendo кода;
- сборка не подтягивает Nextendo-only dependencies и overlay artifacts;
- документация не обещает Nextendo функции;
- migration и cleanup проходят на валидной и повреждённой SD backup fixture.

---

## 5. Информационная архитектура и карта экранов

### 5.1. Главное окно

Главное окно состоит из четырёх зон:
1. Header / верхняя системная панель.
2. Workspace canvas 6×3.
3. Dock / переключатель рабочих столов.
4. Contextual status / overlays.

Смысловые зоны не должны перемещаться между темами. Темы меняют материалы и форму, а не информационную архитектуру.

### 5.2. Header: постоянная навигация

В header остаются четыре области:

| Элемент | Назначение | Поведение |
|---|---|---|
| Gallery | Открыть системный Album applet | Вызывает штатный Album API; после возврата восстанавливает DeskNX focus |
| Settings | Открыть Launcher Settings | Сразу показывает последнюю категорию или первую категорию при первом запуске |
| Pads | Открыть Controller Support applet | Вызывает штатный controller support applet |
| Overflow (...) / Tools | Быстрый доступ к инструментам | Открывает Tools grid; также доступно по L3 |

Дополнительные элементы:
- Brand mark DeskNX — только бренд/возврат на Home, не скрытая команда.
- Profile area — текущий системный пользователь.
- Clock — локальное время устройства.
- Battery — реальное состояние консоли.
- Generic network status glyph допустим только при валидном локальном snapshot.

**Profile behavior:**
- Standalone: SYSTEM / current Horizon profile, без обещания переключить пользователя.
- HOME mode: Change action показывается только при наличии AccountUid API и подтверждённого выбора пользователя. Выбор сохраняется и передаётся только играм, для которых это предусмотрено NACP/runtime.
- Если профиль неизвестен, отображать Unknown / System selected, не подставлять имя из кэша другого пользователя.

**Nextendo indicator удаляется.** Свободное место можно оставить под локальный network icon или перераспределить в пользу clock/battery/profile. Нельзя показывать online count.

### 5.3. Tools — восемь направлений

Tools открывается overflow-кнопкой или L3. Сетка 4×2, восемь карточек:

| Карточка | Подэкран | Основное действие |
|---|---|---|
| Library | App Library | Найти, отфильтровать, изучить и добавить приложение |
| Recent | Recent launches | Посмотреть и повторно открыть последние приложения |
| Power | Power menu | Выполнить доступное системное действие после подтверждения |
| Arrange Mode | Workspace edit | Переместить, изменить размер, настроить или убрать плитки |
| Add Widgets | Widget catalogue | Выбрать и разместить виджет |
| Quick Settings | Quick Settings overlay | Изменить подтверждаемые системные настройки |
| Favorites | Favorites list | Быстро открыть сохранённые игры / разрешённые пользовательские элементы |
| Runtime Diagnostics | Diagnostics | Посмотреть состояние runtime, workers, storage и renderer |

Правила:
- Gallery, Settings и Pads не дублируются в Tools.
- Все восемь карточек имеют отдельный focus target и одинаковое поведение A/touch.
- Сетка доступна по D-pad и touch; focus идёт слева направо, затем следующая строка.
- B закрывает Tools, возвращая focus к overflow/L3 anchor.
- Выбор карточки закрывает Tools и открывает её root surface.
- Повторное нажатие L3 при открытом Tools закрывает overlay.
- Нельзя запускать действие по самому факту перемещения focus.

### 5.4. Workspace canvas

На каждом desktop отображаются:
- имя рабочего стола;
- сетка 6×3;
- плитки приложений и widgets;
- свободные ячейки;
- optional desktop background;
- нижний dock.

Пустой desktop показывает:
- Add Apps;
- Create Another Desktop;
- короткое объяснение, что сюда можно добавить Games, Homebrew и Widgets.

Пустая ячейка не является ошибкой и не должна автоматически заполняться ярлыками.

### 5.5. Dock

Dock содержит:
- видимые desktop tabs;
- active tab;
- pager/scroll для набора из более чем видимых вкладок;
- Add workspace;
- workspace picker;
- edit-mode affordance;
- contextual workspace menu.

Поведение:
- один tap на tab переключает workspace;
- повторный tap по активной tab может вызвать Rename, если double-tap gesture подтверждён в UX тесте;
- drag tab меняет порядок desktop только в Edit Mode;
- Add workspace создаёт новый desktop до лимита 12;
- при достижении 12 Add отключается с объяснением, а не исчезает без обратной связи;
- переключение workspace сохраняет текущий selected tile identity, если он ещё существует в целевом desktop; иначе focus переходит в безопасную первую доступную ячейку;
- активный workspace сохраняется отдельным sidecar/marker через existing persistence path.

### 5.6. Workspace menu / подменю desktop

Пункты:
1. Rename desktop.
2. Customize desktop.
3. Add apps.
4. Add widgets.
5. Arrange mode.
6. Move desktop left/right.
7. Duplicate desktop — только если будет отдельная проверенная операция с новым stable ID.
8. Delete desktop — только если существует хотя бы ещё один desktop.

Customize desktop:
- Background image;
- Background fit: Cover / Contain / Stretch;
- Artwork fit: Cover / Contain / Stretch;
- Label/title overlay opacity;
- Desktop accent;
- Optional per-desktop widget appearance, если конкретное поле реализовано.

Delete desktop:
- confirmation dialog с именем desktop;
- объяснение, что удаляется только workspace layout, не игры/NRO/files;
- при наличии единственного desktop действие Disabled;
- при удалении active desktop переключить на соседний валидный desktop и атомарно сохранить layout + marker.

---

## 6. Подробное ТЗ по каждому экрану и подменю

### 6.1. Gallery

Назначение — системный просмотр фото/видео через штатный Album applet.

Поток:
1. пользователь активирует Gallery;
2. DeskNX снимает временные touch captures и прекращает считать текущий touch gesture активным;
3. вызывает platform Album API;
4. после возврата восстанавливает renderer/input state и текущий workspace;
5. если вызов завершился ошибкой — сообщает Gallery unavailable и остаётся в DeskNX.

Запрещено:
- вручную обходить приватные album storage paths;
- делать собственный скрытый Album clone;
- считать, что Gallery доступна в каждом runtime;
- оставлять stale touch capture после возврата applet.

### 6.2. Pads / Controller Support

Назначение — вызвать штатный системный экран поддержки/подключения контроллеров.

Поведение:
- штатный system applet — единственный владелец pairing flow;
- DeskNX не показывает fake pairing list;
- после возврата обновить HID snapshot;
- корректно обработать отказ или неподдерживаемый runtime;
- focus возвращается в тот же экран.

Запрещено:
- рисовать «подключено» на основании предыдущего снимка без freshness;
- самостоятельно менять Bluetooth pairing state через несуществующий adapter;
- блокировать UI до завершения системного applet.

### 6.3. Profile selector / user profile

В HOME mode при наличии реального AccountUid:
- открыть список только реально доступных пользователей;
- показывать Mii/avatar и display name, если API их предоставляет;
- отмечать active profile;
- выбор подтверждается A;
- B отменяет;
- profile switch не выполняет launch автоматически;
- выбранный UID применяется к следующему совместимому title launch.

В standalone:
- показывает только системный профиль;
- не имеет действия Change;
- объясняет, что выбор задаётся в Horizon.

Нельзя показывать OAuth login, Nextendo account, fake avatar или profile из неактуального cache.

### 6.4. Library — App Library

#### Общая композиция

- Основная зона: artwork-first grid 3×3.
- Справа: detail panel выбранного элемента.
- Верх: header + toolbar.
- Поддерживаемые сущности: Game, Homebrew NRO, Widget.
- Список строится по immutable catalogue snapshot.
- Обложка/иконка подгружается асинхронно; карточки не должны ждать decode.

#### Фильтры

- All;
- Games;
- Homebrew;
- Widgets.

Фильтр Widgets показывает доступные widget definitions, а не установленные игры. Для widget доступны Configure/Add, но никогда Launch Game.

#### Сортировка

- Name;
- Recently launched;
- Size.

Unknown size уходит в конец сортировки и не приравнивается к нулю. Недоступные recent/play stats не превращаются в дату 1970 или 0 launches.

#### Toolbar / controller contract

- Y — Search.
- X — Cycle Sort.
- L/R — Previous/Next Filter.
- Minus — Clear Search.
- R3 — Rescan catalogue.
- A — Add to workspace / open selected detail action.
- B — Back.
- ZL — Favorite / unfavorite для supported favorite types.
- ZR — Artwork action только в Edit Mode и только для Game/NRO.
- Touch toolbar использует те же hit rectangles, что и drawing.

Если конкретный shortcut занят top modal, он относится только к этому modal. Нет одновременного выполнения Library shortcut и underlying workspace action.

#### Карточка

Game:
- обложка или NACP icon;
- локальный title / user override;
- kind badge;
- installed marker;
- установленная версия из NACP;
- optional local favorite marker;
- focus ring, не заливка всей карточки.

Homebrew:
- пользовательский icon или NRO icon;
- filename/display title;
- Homebrew badge;
- no installed game version;
- valid NRO path identity.

Widget:
- vector/icon thumbnail;
- widget name, category, short description;
- текущий поддерживаемый provider state;
- Add/Configure action.

#### Detail panel: Game

Поля:
- title;
- Title ID;
- installed DisplayVersion;
- installed size, если NS occupied-size API подтвердил значение;
- install/catalogue availability;
- playtime / launch count / last played, если PDM result реально queried;
- favorite state;
- artwork source.

Nextendo compatibility, Nextendo online players, remote game compatibility verdict и signed Nextendo version policy удаляются.

#### Detail panel: Homebrew

Поля:
- display name;
- полный path (переносимый и безопасно обрезанный);
- file size;
- mtime;
- icon source;
- validation state;
- launch availability.

Homebrew actions:
- Launch;
- Add to workspace;
- Rename display name;
- Change artwork;
- Favorite, только если тип включён в Favorites provider;
- Remove from workspace.

Не показывать Game Title ID / installed version для NRO.

#### Detail panel: Widget

Поля:
- widget name;
- provider/source;
- data availability;
- default size;
- supported sizes;
- configuration summary.

Действия:
- Add to workspace;
- Configure existing instance;
- Preview all six sizes.

Нельзя вызывать game launch route.

#### Search

- поиск по title, user override, filename/path, Title ID;
- query нормализуется безопасно, без filesystem/network call;
- clear action сбрасывает query и view revision;
- пустой результат показывает filter-aware message и Clear filters;
- поиск не меняет persistent source data.

#### Rescan

- R3/toolbar запускает bounded background scan;
- отображает Scanning / Stale / Failed;
- last-good catalogue остаётся доступным при временной ошибке;
- duplicate scan coalesces;
- rescan не запускается из каждого render frame;
- при SD change старый scan отменяется и не публикуется.

#### Действия

- Add to workspace — атомарное размещение следующей свободной позиции.
- Favorite — сохраняет stable item identity.
- Rename — записывает local override, не меняет исходный NACP.
- Change artwork — открывает picker только для Game/NRO.
- Remove from workspace — убирает только ярлык с текущего workspace.
- Uninstall — отсутствует в интерфейсе, пока отдельный безопасный uninstall API/требование не утверждены.

### 6.5. Recent

Показывает фактическую launch history:
- item type Game/NRO;
- display title;
- last launch time;
- launch count;
- playtime если доступно;
- icon/artwork.

Пустое состояние:
- «Пока ничего не запускалось»;
- CTA Open Library.

Действия:
- A — launch selected item;
- Y — open selected detail (если поддерживается);
- X — filter Games/Homebrew;
- Minus — Clear history только после подтверждения;
- B — Back.

История не включает widget activations как game launches. Повторный launch не создаёт duplicate entry в одном и том же event sequence.

### 6.6. Favorites

Показывает только записи, сохранённые Favorites provider. Type support должен быть однозначным; первоначальная compatibility contract — installed Games, Homebrew favorites добавляются после тестов persistence/launch.

Поведение:
- list uses stable item IDs;
- 9 rows/page в текущем modal contract;
- up/down меняет selection;
- A запускает выбранный launchable item;
- Minus удаляет из Favorites, не удаляя приложение и не меняя layout;
- Back возвращает в Tools;
- empty state предлагает Library.

Не показывать выдуманный count, если каталог ещё не готов. Удаление из favorites требует немедленного обновления revision/cache и корректной инвалидации всех виджетов.

### 6.7. Power

Power menu содержит только действия, реально доступные в текущем runtime:
- Sleep;
- Reboot;
- Shutdown.

Каждый action:
1. проверяет runtime capability;
2. показывает confirmation для destructive action;
3. закрывает или приостанавливает launcher согласно backend contract;
4. посылает одну команду;
5. показывает Pending, пока действие не подтверждено;
6. при отказе возвращает пользователя в безопасное состояние.

Standalone:
- Sleep не отображать, если standalone NRO не поддерживает корректный sleep/wake flow;
- Reboot/Shutdown отображать только при наличии реального supported adapter;
- неподдерживаемые команды не показывать активными.

HOME mode:
- power kind и sleep должны различаться;
- Reboot/Shutdown нельзя трактовать как SleepFinished;
- отказ команды должен восстанавливать рабочее состояние;
- wake recovery зависит от фактического applet holder и app state.

Нельзя использовать пустые stub handlers, fake disabled buttons без причины или отправлять power command повторно при удержании кнопки.

### 6.8. Arrange / Edit Mode

Входит через Tools → Arrange Mode, dock edit control или workspace context menu.

В Edit Mode:
- focus ring выделяет плитку;
- видны move/resize affordances;
- drag не запускает плитку;
- A открывает action/context menu;
- B завершает режим или отменяет незавершённое drag;
- изменение сохраняется через coalesced scheduler;
- unsaved operation имеет видимый dirty/pending state, если это занимает заметное время.

Контекст плитки:
1. Move;
2. Resize;
3. Configure — только Widget;
4. Change artwork — только Game/NRO;
5. Favorite;
6. Rename;
7. Move to workspace;
8. Remove from workspace.

Move:
- удержание/drag начинает перемещение;
- ghost preview показывает допустимую позицию;
- при конфликте показывается ближайшее свободное место согласно единой placement policy либо операция отклоняется;
- операция не должна оставлять overlap;
- если места нет, прежняя позиция сохраняется.

Resize:
- только шесть разрешённых размеров;
- preview показывает реальное занятие ячеек;
- при collision допускается поиск следующего свободного origin в row-major order с одним циклическим проходом, если это установлено общим workspace policy;
- если места нет, размер и координаты остаются без изменений;
- 2×3 тестируется отдельно.

Remove:
- удаляется только workspace tile;
- системное приложение, NRO file, widget data source и пользовательские медиа не удаляются;
- для удаления widget config prompt объясняет, сохраняется ли пользовательский контент (например, Notes) в локальном store.

### 6.9. Add Widgets — Widget Catalogue

- В Tools отдельная карточка Add Widgets.
- Каталог группируется по Local/System/Workspace/Advanced, но неподдерживаемые функции не помещаются в активный production list.
- Каждая карточка содержит имя, короткую функцию, источник данных, availability, preview.
- При выборе widget открывается size picker с шестью размерами и preview.
- Default size выбирается по widget-specific hierarchy; пользователь может изменить.
- Add ищет свободную позицию на выбранном workspace.
- Если места нет: предложить выбрать другой workspace, включить Arrange Mode или Cancel.
- Автоматически перемещать существующие плитки без подтверждения запрещено.
- В каталог не включать Nextendo и старый Nextendo widget type.
- Widget появляется только после успешного создания config + tile identity.

### 6.10. Widget Editor

Для конкретного экземпляра:
- Size;
- Style;
- Data options;
- Refresh rate;
- Item count;
- Finish/Done.

Правила:
- строки показывают только настройки, которые имеют смысл для данного вида виджета;
- value controls имеют bounds и не допускают overflow/NaN/invalid enum;
- изменение style не изменяет source data;
- refresh rate constrained provider policy;
- item count capped provider max;
- resize использует тот же collision-aware placement transaction;
- изменения сохраняются автоматически, но UI показывает Saved / Saving / Save failed;
- B закрывает editor после завершения или отката активной незавершённой операции;
- на каждом шаге focus остаётся на стабильной row identity, а не на случайном индексе.

### 6.11. Quick Settings

Quick Settings — overlay с быстрым доступом к настройкам консоли, для которых есть реальный adapter.

Кандидатные строки:
- brightness;
- Wi-Fi;
- airplane mode;
- BGM volume;
- SFX volume;
- battery/system status;
- optional music transport только при реальном AudioEngine.

Для каждой строки:
- текущее значение из snapshot;
- отдельный availability;
- command pending state;
- подтверждение read-back;
- отказ/timeout message;
- bounded retry.

Wi-Fi/airplane:
- запрещено показывать результат toggle до подтверждения системного состояния;
- NIFM failure — Unknown/Unavailable, не Offline по умолчанию;
- airplane mode и Wi-Fi state не должны противоречить друг другу без диагностики.

Sliders:
- clamp и validate finite numbers;
- touch drag и controller left/right используют один value range;
- изменение не создаёт сотни platform writes: coalesce/commit cadence;
- после release выполняется read-back.

Music transport:
- скрыто, пока нет настоящего audio engine и лицензированного источника;
- disabled text не должен обещать работающий Spotify/streaming.

Power actions в Quick Settings — только shortcut к Power menu, если это не приводит к двум разным владельцам команды.

### 6.12. Runtime Diagnostics

Read-only экран для:
- DeskNX version/build ID/commit;
- runtime mode: Standalone / HOME experimental;
- HOS / Atmosphere версия, если подтверждена API;
- renderer type, logical resolution, vsync;
- frame time average / p95 / max;
- texture/font cache size and budgets;
- SD mounted/unavailable + mount generation;
- catalogue last scan status/counts/truncated/stale;
- worker queue lengths / in-flight jobs / cancel count;
- system service availability;
- last error codes by subsystem.

Действия:
- refresh snapshot;
- copy/export logs, если файл доступен и операция поддерживается;
- открыть диагностику конкретной subsystem;
- Back.

Запрещено:
- выводить OAuth tokens, API keys, passwords, user private data;
- выполнять filesystem scan в render thread;
- давать незащищённые destructive controls внутри diagnostics;
- объявлять «OK», если provider не ответил.

### 6.13. Settings — четыре категории

Settings открывается отдельной верхней кнопкой. Это не Tools destination.

Общая навигация:
- L/R — переключение категории;
- Up/Down — строка;
- Left/Right — изменение доступного значения;
- A — открыть picker/action;
- B — назад/закрыть;
- touch category tabs — открыть категорию;
- свайп по списку не должен активировать строку; action фиксируется на корректном release/tap.

#### A. Appearance

Подменю:
1. Theme — Windows 98 / SOCOMA.
2. Accent Color — Auto / palette entry.
3. Wallpaper — выбрать изображение из разрешённой media directory.
4. Background Fit — Cover / Contain / Stretch.
5. Icon Style — vector icon set.
6. Icon Pack — выбрать pack.
7. Font — bundled/system/custom.
8. Motion Effects — on/off.
9. Selection Style — outline / accent rail / pulse / corner brackets (только реальные реализованные варианты).
10. Surface Opacity — только если тема и surface provider поддерживают это значение.
11. Reset Appearance — отдельное подтверждение.

Reset Appearance:
- отмена — первоначально выбранная кнопка;
- восстановление только appearance settings;
- layout, workspace names, games, history, favorites, notes и пользовательские файлы не затрагиваются;
- результат сохраняется атомарно.

#### B. Workspaces

Подменю:
1. Workspace list / management.
2. Active workspace name.
3. Add workspace.
4. Rename / delete workspace.
5. Per-workspace background.
6. Background fit.
7. Artwork fit.
8. Title overlay opacity.
9. Workspace accent.
10. Arrange Mode shortcut.
11. Add Widget shortcut.

Workspace-specific settings должны открываться с выбранным workspace id и возвращать пользователя в ту же category/row после закрытия.

#### C. Library & Artwork

Подменю:
1. Default filter.
2. Default sort.
3. Artwork fit.
4. Title overlay.
5. Icon pack management.
6. Custom artwork folder.
7. Optional SteamGridDB key/provider.
8. Rescan catalogue.
9. Clear artwork cache.

Artwork operations:
- SteamGridDB остаётся отдельной интеграцией, не связанной с Nextendo;
- key хранится в local settings и не логируется;
- network fetch только в background worker;
- offline mode использует local cache;
- cache clear показывает, что удалится, и сохраняет пользовательские source images;
- rescan не выполняется synchronously из Settings draw.

#### D. System

Подменю:
1. Language — Русский / English.
2. Controller / input options.
3. Profile information (selector только в HOME mode при наличии API).
4. System capabilities.
5. Storage status.
6. Runtime Diagnostics shortcut.
7. Reset Appearance shortcut.
8. About / version / licenses.

Не добавлять сюда фальшивые OAuth, online account, Friends login или unsupported Sleep switch.

### 6.14. File Picker / Artwork Picker

Общее поведение:
- ограниченный root directory;
- path traversal запрещён;
- file type allowlist;
- file size и dimensions validated до decode;
- directories и files визуально различимы;
- B возвращает к предыдущему экрану;
- A выбирает;
- долгий decode в worker, texture upload на renderer thread;
- при cancel ничего не меняется;
- при decode error старая artwork остаётся.

Artwork picker:
- local artwork first;
- user-defined image next;
- optional SteamGridDB result last;
- выбранная картинка сохраняется как user preference;
- failure не удаляет предыдущую artwork.

### 6.15. Confirmation Dialog

Для каждой destructive operation:
- ясный title;
- точное описание объекта/действия;
- последствия;
- Cancel / Confirm;
- focus по умолчанию на Cancel;
- B = Cancel;
- A = Confirm только если действие доступно;
- второй submit не выполняет повторную операцию;
- закрытие диалога восстанавливает предыдущий focus owner.

---

## 7. Controller / touch / focus behavior

### 7.1. Global input ownership

- SurfaceManager определяет верхнюю активную input-owning surface.
- Только top owning surface принимает controller/touch actions.
- Родительские поверхности могут быть видимы под child modal, но не получают input.
- Нельзя пропускать A/B/D-pad в нижний экран через активный modal.
- Opening/closing system applet cancels in-progress touch capture.
- Потеря focus должна безопасно сбрасывать drag/press state.

### 7.2. Основные кнопки

| Input | Default meaning | Context behavior |
|---|---|---|
| A | Confirm / activate current item | Launch only for Game/NRO; widget gets widget handler |
| B | Back / Cancel / Close top surface | Не закрывает всю иерархию сразу |
| D-pad | Move focus | Uses visible layout reading order |
| Left stick | Analog focus/navigation | Dead zone and repeat are bounded |
| X | Context / secondary action | Library sort, tile context or screen-specific action |
| Y | Primary add/search action | Library search, Add Apps, widget action by screen |
| L / R | Previous/next workspace or category | Library filters when Library owns input |
| ZL | Favorite toggle where supported | In Library only if the item is favorite-capable |
| ZR | Artwork action in Library Edit Mode | Hidden outside supported context |
| Minus | Clear Library query / open Power according to current root context | Never triggers both |
| L3 | Open/close Tools | Disabled while a child surface owns input unless explicitly routed |
| R3 | Rescan Library | Only when Library is top surface; no accidental system action |
| Plus | Contextual system action only if explicitly mapped | No unlabelled behavior |

Каждый экран показывает актуальные button hints. Нельзя показывать shortcut, который на этом экране не работает.

### 7.3. Touch

- Минимальный touch target: 44×44 logical px, если это не нарушает экранную геометрию; hit target может быть больше painted control.
- Tap и swipe различаются по movement threshold.
- Scroll gesture начинается над списком, но не активирует ряд.
- Действия внутри row, например remove favorite, commit на finger-up, только если gesture не стал scroll.
- Double tap time window должен быть единым и протестированным. Double tap не должен случайно запускать два экземпляра.
- Drag starts only after threshold. Before threshold, gesture remains tap candidate.
- Во время drag показывается destination preview; отмена возвращает original tile.
- Touch coordinates, scaled to 1280×720, должны совпадать с общими hit rectangles.
- Запрещены кликабельные подписи без реальной hit area и невидимые активные области.

### 7.4. Focus visuals

- Focus должен быть видим и отличим от selected, pressed и disabled.
- Для widgets focus — ring/outline/accent treatment, не заливка всей поверхности.
- Для game tiles selection сохраняет artwork readability.
- Focus не меняет layout geometry.
- Motion effects подчиняются глобальной настройке; при выключении остаётся static focus border.
- Нельзя полагаться только на цвет: добавить border/shape/position indicator.

---

## 8. Workspace, tile и placement contract

### 8.1. Tile identity

Каждый tile имеет stable identity, независимую от позиции в vector:
- stable tile id;
- semantic kind;
- source identity (Title ID, validated NRO path hash, widget instance id);
- geometry;
- local appearance config;
- widget config revision при необходимости.

Stable workspace IDs обязательны в перспективе. Индекс desktop сохраняется как display order, не как единственный persistent identity.

### 8.2. Placement

- Все размеры только из списка §1.2.
- Координаты не выходят за grid.
- Overlap запрещён.
- Move/resize — атомарная транзакция.
- При неудаче прежние geometry и data сохраняются.
- При collision политика одна для D-pad, touch и provider API.
- Если используется first-free fallback, он выполняется по row-major order, один wrap; не перемещает соседние tile.
- Если свободного места нет, операция отклоняется и объясняет причину.
- Workspace switching не запускает app и не меняет tile configuration.

### 8.3. Tile presentation

Game / NRO:
- cover/icon занимает максимально возможную область;
- title scrim повышает контраст снизу;
- title в 1–2 строки в зависимости от bounds;
- kind marker не перекрывает focus;
- full image fit берётся из workspace/artwork setting;
- title truncation UTF-8 safe.

Widget:
- собственный surface contract;
- data hierarchy адаптирована к footprint;
- status is visible but secondary;
- action affordance читается, если widget clickable;
- focus outline отделён от fill.

### 8.4. Contextual actions и различия типов

Game:
- Launch / Resume;
- Add/Remove Favorite;
- Move;
- Resize;
- Rename display alias;
- Artwork;
- Remove from workspace.

Homebrew:
- Launch;
- Favorite (если включено);
- Move;
- Resize;
- Rename display name;
- Artwork;
- Remove from workspace.

Widget:
- Open widget;
- Configure;
- Move;
- Resize;
- Remove instance.

Запрещено:
- Game uninstall через обычный Remove;
- удаление NRO file через Remove from workspace;
- запуск Widget как NRO;
- game-only metadata на NRO;
- title id для widget;
- перенос user data вместе с перемещением tile без явного domain action.

---

## 9. Design system и визуальные правила

### 9.1. Windows 98

- серые панели и системная палитра;
- raised/sunken bevel с реальным визуальным смыслом;
- квадратные/минимально скруглённые controls;
- высокий контраст;
- заголовки окон и классические action buttons;
- focus outline должен быть заметным, но не разрушать ретро-геометрию.

Не делать:
- стеклянный SOCOMA overlay;
- чрезмерные blur/shadow;
- крупные радиусы карточек;
- смешение neon accent и bevel.

### 9.2. SOCOMA

- dark cool canvas;
- translucent/tinted panels;
- thin edge and restrained elevation;
- accent lines for hierarchy;
- moderate radii;
- low-noise glow only for focus/active state;
- consistent spacing and semantic typography.

Не делать:
- Windows 98 bevel;
- белые opaque panels без причины;
- тяжёлый многослойный shadow на каждой плитке;
- blur/backdrop capture каждый frame;
- кислотное свечение, мешающее тексту.

### 9.3. Shared system

Обе темы используют одну layout/input model и общие UI components:
- Surface;
- Button;
- Tile;
- WidgetSurface;
- Modal;
- SidePanel;
- Progress;
- Divider;
- Badge;
- FocusRing.

Theme callbacks возвращают immutable tokens/flags. UI components рисуют на renderer thread. Theme code не выполняет SDL calls.

### 9.4. Motion

- короткие time-based transitions;
- focus motion не должен зависеть от количества render frames;
- выключение Motion Effects оставляет мгновенный/static state;
- нет бесконечных пульсаций, если setting выключен;
- transition interruption безопасен: новый target заменяет старый без зависшего промежуточного состояния.

---

## 10. Единый контракт виджетов

### 10.1. Список после удаления Nextendo

В целевом списке — **20 типов**, не 21:
1. Clock;
2. Battery;
3. System Monitor;
4. Recent;
5. Storage;
6. Calendar;
7. Favorites;
8. Game Library;
9. Quick Settings;
10. Network Status;
11. Controller Status;
12. Playtime;
13. Notes;
14. Profile;
15. Screenshot Gallery;
16. Downloads & Transfers;
17. Update Center;
18. Friends (gated, не включать в production chooser до реального provider);
19. Music (gated, не включать до реального AudioEngine);
20. System Alerts.

Nextendo удаляется и не считается активным виджетом. Friends не является его переименованной копией.

### 10.2. Шесть размеров

| Размер | Layout class | Смысл |
|---|---|---|
| 1×1 | Compact | Одна ключевая метрика или одно действие |
| 2×1 | Banner | Основная метрика + один supporting fact |
| 3×1 | Wide banner | Основная метрика + до двух secondary facts / короткий горизонтальный список |
| 2×2 | Standard | Сбалансированный обзор до четырёх data zones |
| 3×2 | Dashboard | Богатый горизонтальный обзор до шести зон |
| 2×3 | Portrait | Вертикальная иерархия; не растянутый 3×2 |

### 10.3. Общие визуальные состояния

Каждый widget использует применимые состояния:
- Cold;
- Loading;
- Ready;
- Refreshing;
- Stale;
- Partial;
- Empty;
- Offline;
- Unavailable;
- SetupRequired;
- Error.

Action states:
- Idle;
- Pending;
- Confirmed;
- Rejected;
- Timeout;
- Disabled.

State mapping:
- Loading — skeleton/neutral loader, не plausible placeholder number.
- Ready — свежие реальные данные.
- Refreshing — stale/last-good data сохраняется с малым progress/refresh marker.
- Stale — значение остаётся, но явно помечено и его возраст не скрывается.
- Partial — показываются только подтверждённые поля, missing поля — Unknown.
- Empty — валидно пустая коллекция и полезный CTA.
- Offline — provider подтверждает offline состояние.
- Unavailable — API/service не поддерживается или недоступен.
- SetupRequired — необходимая настройка/разрешение отсутствует.
- Error — ошибка с retry, где retry безопасен.

### 10.4. Общие правила rendering

- 1×1 не является сжатой копией 3×2.
- Текст и индикаторы помещаются в measured bounds.
- В 2×3 данные идут сверху вниз и не становятся мельче ради количества.
- Widget draw читает snapshot один раз на frame / frame group.
- Не выполняет I/O, service call, decode, sort всего каталога, sync refresh или allocation больших collection.
- Widget interaction не передаётся game launch.
- Focus не заливает фон виджета.
- Персональные/сетевые данные не показываются без consent и источника.
- В RU/EN проверяются длинные подписи и truncated states.

### 10.5. Refresh и item count

- Configured refresh rate ограничен provider min/max.
- Повторные запросы coalesce.
- Widget deletion/config change меняет revision и отменяет stale completion.
- Provider retry использует bounded backoff.
- Item count ограничен provider max.
- Если cache unavailable, widget показывает state; не запускает свой отдельный scanner/service.

---

## 11. Полная спецификация каждого виджета по шести размерам

### 11.1. Clock — часы

**Источник:** системное local time snapshot.  
**Действие:** tap открывает clock/calendar detail only if a real action is implemented; otherwise widget is informational.  
**Настройки:** 12/24 hour, show seconds, show date, style.  
**Refresh:** once-per-frame time value; expensive locale/timezone conversion не повторять в нескольких branches.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | HH:MM; optional tiny AM/PM только при 12-hour mode |
| 2×1 | HH:MM + текущая дата |
| 3×1 | HH:MM + weekday + date |
| 2×2 | крупное время, дата, weekday и короткая timezone label только если реально известна |
| 3×2 | часы, полная дата, weekday; optional analog variant, если его frame cost измерен |
| 2×3 | вертикальный clock face или крупное время сверху, дата/weekday ниже; без растягивания горизонтальной композиции |

**Ошибки и ограничения:** при invalid local time показывать --:--; нельзя выводить дату 1970, делать предположение UTC вместо local timezone или вызывать localtime/strftime многократно в каждой tile без frame snapshot.

### 11.2. Battery — Switch и controllers

**Источник:** PSM battery + существующий HID controller poller.  
**Действия:** tap открывает Pads/System detail; не меняет заряд/charging.  
**Настройки:** показывать console/controllers, compact vs detailed.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | Switch battery: подтверждённое значение или Unknown; charging glyph при подтверждении |
| 2×1 | Switch battery + charging/AC state |
| 3×1 | Switch battery + число подключённых контроллеров + краткий controller status |
| 2×2 | Switch battery и до двух главных controller slots с native charge step |
| 3×2 | console + до шести controller slots; style, side/pair and charging |
| 2×3 | вертикально: console сверху, controller list ниже, явная подпись Unknown для неподдерживаемых battery |

**Правила:** HID 0–4 level не выдавать за точный процент с десятичной точностью. Wired/retro styles без battery API не показывают 0%. Service failure инвалидирует старое value как fresh, но может оставить stale с возрастом.

### 11.3. System Monitor

**Источник:** HOS version, Atmosphère/SPL, SystemTelemetry и только реально доступные metrics.  
**Настройки:** metric selection / compact summary.  
**Действия:** tap открывает Diagnostics.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | одна выбранная главная metric: HOS version, temperature или clock — только если доступна |
| 2×1 | HOS + Atmosphère version; Unknown если SPL config unavailable |
| 3×1 | CPU/GPU frequency or temperature metrics, до трёх подтверждённых полей |
| 2×2 | системная версия + два telemetry cells + provider freshness |
| 3×2 | компактный dashboard до шести метрик |
| 2×3 | вертикальные группы Version / Temperature / Clocks / Availability |

**Запрещено:** читать SPL/Horizon services из draw, показывать fake default clock/temperature, скрывать service loss после wake.

### 11.4. Recent

**Источник:** bounded local LaunchHistory.  
**Действие:** tap по row запускает конкретный Game/NRO через соответствующий adapter.  
**Настройки:** item count, filter Games/Homebrew, sort.  
**Общий max:** provider-defined, render max 6 entries.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | последний реально запущенный item: icon + короткое имя |
| 2×1 | последний item + время/дата последнего запуска |
| 3×1 | последние 2–3 items компактными карточками |
| 2×2 | до четырёх recent entries |
| 3×2 | до шести entries с title и kind |
| 2×3 | вертикальный список до пяти последних запусков |

**Empty:** “No recent launches” + Open Library.  
**Failure:** corrupted history не превращать в success-empty, если primary/backup ещё восстанавливаемы.  
**Запрещено:** считать widget tap game launch, если touch попал по scroll area; не записывать запуск до фактического старта app.

### 11.5. Storage

**Источник:** background storage stats worker + SD mount generation.  
**Действия:** tap открывает Diagnostics/Storage detail.  
**Refresh:** bounded cadence; no statvfs in widget draw.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | доступное свободное место SD |
| 2×1 | free / total |
| 3×1 | free, used, total + progress bar |
| 2×2 | usage bar + free/used + mount status |
| 3×2 | полный capacity dashboard + updated age + optional local library counts only when their snapshots are valid |
| 2×3 | вертикальная capacity bar, free/used/total, SD mounted/unavailable, updated age |

**Rules:** overflow-safe arithmetic. Если SD absent, не показывать 0 GB. На generation change data becomes stale/unavailable. No auto-remount before all SD workers quiesce.

### 11.6. Calendar

**Источник:** system local time + local CalendarNotes store.  
**Действия:** tap current day opens day note editor; tap date in month view opens that date.  
**Настройки:** first weekday, compact/month/agenda style, show note marker.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | current day number + short month |
| 2×1 | current date + weekday |
| 3×1 | current date + weekday + today's note snippet or “Add note” |
| 2×2 | mini month overview with today highlighted |
| 3×2 | full month grid and note markers; selected day detail |
| 2×3 | portrait agenda: today, next days with notes, scrollable vertical events |

**Rules:** timezone/DST handled through once-per-frame local-time snapshot. Leap-year/month-boundary tests required. Invalid note records remain recoverable. Empty note is valid Empty, not Error.

### 11.7. Favorites

**Источник:** local FavoritesStore + catalogue revision.  
**Действие:** launch selected item; remove favorite through contextual control.  
**Настройки:** item count, sort, supported entity kinds.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | favorite count or one selected/featured favorite; must not invent an item when empty |
| 2×1 | first favorite + title |
| 3×1 | up to three favorite items |
| 2×2 | four favorite cards |
| 3×2 | up to six cards |
| 2×3 | vertical favorite list up to five items |

**Empty:** CTA “Open Library and mark favorites”.  
**Rules:** deleted/uninstalled title is reconciled, but stored favorite record is not silently discarded without policy. NRO favorite path identity is validated. No Nextendo data.

### 11.8. Game Library

**Источник:** installed NS catalogue; optional NRO count from separate scan; Favorites/History revisions for optional secondary data.  
**Действия:** open Library; launch selected game only if widget action explicitly selects a game row.  
**Настройки:** filter Games/Homebrew, sort Recent/Alphabetical, item count.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | confirmed installed game count; Unknown while scan incomplete |
| 2×1 | count + most recently launched game |
| 3×1 | three recent/alphabetical game cards |
| 2×2 | four compact game cards |
| 3×2 | up to six game cards |
| 2×3 | portrait list of five games with icon/title |

**Rules:** Games and NRO counts remain separate. Widgets never rescan. Count unavailable while catalogue is incomplete must not display as zero. User filter and sort persist in widget config.

### 11.9. Quick Settings

**Источник:** existing Quick Settings state/command adapters.  
**Действия:** toggles/sliders with Pending → read-back Confirmed/Rejected.  
**Настройки:** chosen controls and order.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | one user-selected safe quick action (for example brightness or Wi-Fi state) |
| 2×1 | two compact controls or one slider + current value |
| 3×1 | up to three controls with readable labels |
| 2×2 | four controls in a 2×2 compact grid |
| 3×2 | up to six controls, clear pending state per control |
| 2×3 | vertical controls list; slider retains touch drag/commit |

**Rules:** no optimistic success. Wi-Fi/airplane state requires platform read-back. Music controls appear only with a real AudioEngine; otherwise omitted. Unsupported power action not displayed. No synthetic default values masquerading as confirmed state.

### 11.10. Network Status

**Priority:** P0.  
**Источник:** local NIFM/SetSys snapshot only.  
**Действие:** tap opens System/Network diagnostics; no remote game service.  
**Настройки:** show/hide SSID and local IP, refresh interval.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | connected / disconnected / checking / unknown |
| 2×1 | connection state + connection type |
| 3×1 | state + SSID or interface name if permission/API provides it + freshness |
| 2×2 | state, radio, interface, local IP when available |
| 3×2 | network dashboard: radio, connected state, type, IP, lease/freshness, system API state |
| 2×3 | vertical diagnostic sequence: radio → connection → IP → provider availability → last update |

**Rules:** NIFM failure is Unknown/Unavailable, not automatically Offline. Wi-Fi radio-off is distinct from connected-no-internet. Internet reachability is only shown if a separate authorized connectivity probe is implemented. No player counts, friends, matchmaking or game compatibility.

### 11.11. Controller Status

**Priority:** P1.  
**Источник:** existing HID polling owner.  
**Действие:** tap opens Pads/system controller support.  
**Настройки:** slot visibility and compact/detail mode.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | connected controller count or handheld state |
| 2×1 | count + primary controller style |
| 3×1 | up to three player slots, concise style icons |
| 2×2 | four controller/player slots |
| 3×2 | up to six slots plus handheld context |
| 2×3 | vertical player slot list, up to five, with style and native battery state |

**Rules:** player-zero handheld context is distinct from connected controller slots. Pair/left/right/Pro/retro types use real HID mapping. Battery is shown only when supported. Do not equate “controller slot exists” with “battery 100%”.

### 11.12. Playtime

**Priority:** P1.  
**Источник:** PDM play statistics and local history cache.  
**Действие:** tap opens selected game detail / Library.  
**Настройки:** selected game / top played, period, item count.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | selected game's total playtime, or “Not queried” |
| 2×1 | playtime + last played |
| 3×1 | selected game + total + launch count |
| 2×2 | top three most-played games |
| 3×2 | top six games with time and title |
| 2×3 | portrait list of up to five games ordered by playtime |

**Rules:** queried zero and unavailable are different. PDM queries are on-demand/background, not per-frame. Never invent last-played date.

### 11.13. Notes

**Priority:** P1.  
**Источник:** local NotesStore, atomic persistence.  
**Действия:** open/create/edit/delete note; note editor validates UTF-8 and size.  
**Настройки:** latest / pinned / workspace-scoped view, item count.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | notes count or one pinned-note marker |
| 2×1 | latest note title + one-line preview |
| 3×1 | latest note with two-line preview |
| 2×2 | up to three notes with dates |
| 3×2 | up to five note cards |
| 2×3 | vertical notes list, scrollable, up to five records |

**Rules:** note IDs are stable; text size/count capped; write atomic with backup. Empty collection is valid Empty. Deleting a note requires confirmation. Calendar day notes and free Notes are separate data domains with explicit linking, not duplicated files.

### 11.14. Profile

**Priority:** P1, runtime-gated.  
**Источник:** platform AccountUid/profile adapter.  
**Действия:** tap opens Profile detail; selector only in HOME mode when supported.  
**Настройки:** show avatar/name, privacy mode.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | current profile icon/initials and short name |
| 2×1 | avatar + current Horizon user |
| 3×1 | name + profile source/mode |
| 2×2 | avatar + display name + user slot information if real |
| 3×2 | profile card with platform-provided fields only |
| 2×3 | portrait profile card with avatar/name and safe local details |

**Rules:** standalone profile is informative only; no fake change affordance. No account scraping, Nextendo identity, OAuth, email, password or fabricated Mii.

### 11.15. Screenshot Gallery

**Priority:** P2.  
**Источник:** Album applet / authorized album API.  
**Действие:** opens system Gallery applet.  
**Настройки:** recent count, thumbnail density.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | last screenshot thumbnail or empty album glyph |
| 2×1 | latest image + capture date if available |
| 3×1 | up to three recent thumbnails |
| 2×2 | four-thumbnail grid |
| 3×2 | six-thumbnail grid |
| 2×3 | portrait recent gallery, four items and “Open Gallery” action |

**Rules:** do not recursively scan protected album storage. Thumbnail decoding async and bounded. Unsupported Album API = Unavailable, not empty.

### 11.16. Downloads & Transfers

**Priority:** P2, only when DeskNX owns a real task registry.  
**Источник:** bounded task registry for actual DeskNX-owned transfers.  
**Действия:** view task, cancel/retry when supported.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | active task count or “No transfers” |
| 2×1 | highest-priority transfer + progress/indeterminate state |
| 3×1 | up to two active tasks |
| 2×2 | three task cards |
| 3×2 | up to six tasks or active + completed summary |
| 2×3 | vertical queue with progress and outcome |

**Rules:** no fabricated download list. Unknown total = indeterminate progress. Cancel/retry confirms actual result. No task manager is not the same as zero downloads.

### 11.17. Update Center

**Priority:** P2.  
**Источник:** verified release metadata for DeskNX itself. Game update status is not inferred from third-party service.  
**Действия:** show release details; launch update flow only after signed metadata, rollback and user consent exist.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | DeskNX update available / up to date / Unknown |
| 2×1 | installed version + latest verified release |
| 3×1 | version + release channel + status |
| 2×2 | release summary + size + signature status |
| 3×2 | update details, changelog preview, install readiness |
| 2×3 | vertical release details and explicit action state |

**Rules:** no automatic update of game titles, no silent overwrite, no unsigned binary execution. If release metadata cannot be verified, action remains disabled.

### 11.18. Friends

**Priority:** P2 / GATED; не включать в production chooser по умолчанию.  
**Источник:** только легитимный, явно выбранный пользователем provider с documented API, consent, secure credentials and revocation path.  
**Действие:** profile/friends actions только после отдельного approved provider integration.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | friend count only after authenticated provider confirms it |
| 2×1 | one friend status + total count |
| 3×1 | up to three friends |
| 2×2 | four friend cards |
| 3×2 | six friend cards |
| 2×3 | vertical friend list |

**Rules:** no Nextendo OAuth or API. No reverse-engineering network protocol as a replacement. No friends provider means SetupRequired/Unavailable and widget remains hidden from production picker. No scraping account data.

### 11.19. Music

**Priority:** P2 / GATED.  
**Источник:** dedicated local audio engine only after its lifetime, focus policy, codec/licence and suspend/resume have been approved.  
**Действие:** play/pause/next/previous only if engine actually owns playback.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | playback state + play/pause |
| 2×1 | track title + play/pause |
| 3×1 | title + artist + transport |
| 2×2 | album art + title + progress |
| 3×2 | player + current queue preview |
| 2×3 | portrait player + up to five queue items |

**Rules:** no Spotify, streaming or cloud playback promise without source and licence. No hidden always-on audio thread. Suspend/game launch/audio focus policy required before enabling.

### 11.20. System Alerts

**Priority:** P3.  
**Источник:** internal event bus and typed provider faults.  
**Действия:** open subsystem detail, acknowledge, dismiss non-critical alert.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | highest severity alert or unread count |
| 2×1 | latest alert title + severity |
| 3×1 | latest alert + short detail |
| 2×2 | up to three alerts |
| 3×2 | up to six alerts |
| 2×3 | vertical alert timeline |

**Rules:** deduplicate by stable event key, cap collection, expire non-critical alerts, retain critical faults until resolved/acknowledged. Alert storm cannot grow memory. Dismissal does not silence safety-critical storage/launch fault.

### 11.21. Deprecated Nextendo widget (not a product widget)

Nextendo is intentionally not part of the twenty active widget definitions above. Legacy X/P tiles are handled only by migration §4.4. No renderer, provider, editor, polling, settings or picker item remains in the target release.

---

## 12. Persistence, schema and migration

### 12.1. Data domains

Разделять:
- launcher settings;
- workspace layouts;
- stable workspace identities;
- active workspace marker;
- widget instance configs;
- launch history;
- favorites;
- Calendar day notes;
- free Notes;
- game display-name overrides;
- artwork references and cache manifests;
- diagnostics logs;
- app/build provenance.

Domain files имеют отдельные schemas, owners, limits and validators.

### 12.2. Atomic write contract

Для каждого persistent domain:
1. serialize to bounded snapshot;
2. validate;
3. capture SD generation;
4. write temp file;
5. flush/close;
6. check generation;
7. atomic replace preserving backup;
8. commit SD with expected generation;
9. update in-memory revision only after confirmed publish;
10. preserve previous valid file on failure.

Временные файлы очищаются только владельцем операции. Нельзя удалять backup до успешного commit. Migration idempotent and rollback-safe.

### 12.3. Schema evolution

- persisted enum/type codes не меняются местами;
- новый type code только append;
- unknown future data сохраняется;
- current version не переписывает future schema;
- migration имеет input/output version, dry-run, validation and backup;
- invalid primary не уничтожает working backup;
- миграция не удаляет user data ради упрощения нового UI.

### 12.4. Workspace IDs

Перейти от solely index/name identity к stable workspace ID:
- ID создаётся один раз;
- tab order может меняться без смены ID;
- active marker указывает ID, not array index;
- migrations preserve old layouts;
- deletion requires reassigning active marker in same transaction;
- widget instances attach to workspace ID and stable tile ID.

### 12.5. User-facing save feedback

Для критичных операций:
- Saving;
- Saved;
- Save delayed;
- Save failed — retry / keep in memory;
- SD unavailable — last-good layout remains;
- Recovery from backup — visible diagnostic/status.

Не показывать «Saved» сразу после scheduling async job.

---

## 13. Network, security and privacy

### 13.1. Network boundary

Разрешённые текущие network consumers должны иметь:
- documented endpoint / host ownership;
- timeout;
- TLS validation;
- retry/backoff;
- cancellation;
- credential handling;
- privacy statement;
- cache TTL;
- stale state;
- user opt-in where appropriate.

Nextendo удаляется полностью. Generic Network Status — только локальный platform snapshot.

### 13.2. Secrets

- credentials не хранятся в logs, screenshots, diagnostics export;
- API key не показывается целиком;
- settings export исключает secret fields;
- OAuth tokens не попадают в snapshots/renderer;
- test fixtures используют dummy values;
- revoke/clear path очищает secret storage.

### 13.3. Path and file safety

- whitelist roots;
- reject traversal;
- bounded path/filename;
- file extension allowlist;
- symlink policy documented;
- max compressed bytes and dimensions;
- decode errors never delete source;
- user files are not removed during cache cleanup.

### 13.4. Privacy by default

- local-only widgets default;
- profile details минимальны;
- SSID/IP can be hidden;
- no account scraping;
- no game data upload without consent;
- logs contain technical identifiers only where necessary.

---

## 14. Performance and resource budgets

### 14.1. Render loop

- никаких filesystem/network/platform I/O;
- no unbounded vector copies/sorts;
- no parsing;
- no image decoding;
- no font file open;
- no blocking worker wait;
- no mutex held around slow operation;
- no per-frame texture creation bursts.

### 14.2. Frame and latency goals

Целевые ориентиры (должны измеряться на реальном Switch):
- steady interaction target: 60 FPS where renderer/display permits;
- p95 frame time target: <= 20 ms;
- visible navigation response target: <= 100 ms;
- no blocking screen transition due to catalogue scan;
- first desktop frame must not wait for optional providers;
- texture upload and font raster budget remains bounded per frame;
- memory/texture cache must plateau under workspace switching and repeated Library open/close.

Эти значения — цели приёмки, не утверждение о текущих измерениях. Если hardware/renderer mode не может их обеспечить, замер, bottleneck и обоснованный budget фиксируются в report.

### 14.3. Resource limits

- all queues finite;
- cache byte/count limits;
- image max dimensions;
- string max lengths;
- max items per widget;
- max scan depth/entry count;
- worker count fixed or bounded;
- SDL textures created on renderer thread;
- every job can be observed and joined.

### 14.4. Performance anti-patterns

Запрещено:
- делать statvfs при каждом draw;
- строить полный game list в каждом widget render;
- декодировать cover при каждом focus move;
- пересоздавать font texture на каждом frame;
- блокировать input на network timeout;
- делать synchronous full-layout write после каждого cursor movement;
- раздувать LRU cache без byte cap;
- держать большое количество скрытых texture copies после закрытия modal.

---

## 15. QA strategy and acceptance matrix

### 15.1. Unit / host tests

Нужны tests для:
- type separation Game/NRO/Widget;
- all six widget sizes;
- all widget states and hasValue semantics;
- freshness/TTL/monotonic underflow;
- empty vs unavailable vs error;
- stable IDs / workspace operations;
- overlap / move / resize / 2×3;
- migration of layouts and X/P tombstone;
- launch validation;
- duplicate/late lifecycle events;
- action idempotency;
- power state transitions;
- SD generation race;
- cancellation and shutdown;
- atomic replace and backup recovery;
- Settings category layout and touch geometry;
- localization length/UTF-8;
- ThemeModule contract;
- no unsupported handler / wrong type dispatch.

### 15.2. Integration tests

- NRO build;
- HOME applet build;
- qlaunch backend build only in experimental workflow;
- libnx and Atmosphère pins;
- package provenance/checksums;
- all workflow checks on exact HEAD;
- build artifacts inspect/install-readiness label;
- no Nextendo-only dependency/workflow.

### 15.3. Visual regression

Для каждой темы:
- 1280×720;
- RU and EN;
- Home with empty/full workspace;
- all six tile sizes;
- Library filters and detail panel;
- Tools grid;
- Settings each category;
- Widget picker/editor;
- Recent/Favorites;
- modal stack depth 1/2;
- focus/pressed/disabled/loading/stale/error;
- long Cyrillic titles and narrow text;
- small and large artwork.

Проверки:
- no clipped controls;
- no hidden action hint;
- focus visible;
- no hitbox drift;
- no text overflow;
- no modal click-through;
- no theme language mixing.

### 15.4. Physical Switch acceptance

Обязательные сценарии:
1. cold boot standalone with SD present;
2. launch from empty Homebrew Menu context;
3. launch installed game and return;
4. launch NRO and return;
5. HOME while game suspended;
6. app exit while menu alive;
7. failed title launch;
8. invalid/missing NRO;
9. SD removal during catalogue scan;
10. SD removal during save;
11. SD removal during artwork request;
12. suspend/resume with battery/HID/NIFM services;
13. Joy-Con detach/reconnect;
14. Pro/retro/wired controller styles;
15. Wi-Fi disabled / connected / DHCP pending / NIFM unavailable;
16. Gallery applet success/failure;
17. controller support applet success/failure;
18. all widget sizes in RU/EN;
19. switch desktops quickly while artwork/font workers are active;
20. close application while jobs remain queued;
21. repeated open/close Library and Settings;
22. qlaunch recovery only in approved experimental acceptance environment.

Record:
- firmware;
- Atmosphère and libnx revisions;
- package manifest;
- SD format and free capacity;
- diagnostics logs;
- crash reports where relevant;
- frame time and memory measurements;
- actual action result and recovery outcome.

CI success does not replace this matrix.

---

## 16. Rollout plan and dependency order

### Phase 0 — Baseline and specification freeze (P0)

1. Read current DEVELOPMENT_PROGRESS, release consolidation, runtime event map and UI/theme/widget docs.
2. Reconcile PR topology and current main SHA.
3. Mark this document as target contract; implementation status remains tracked separately.
4. Inventory all current menu IDs, settings IDs, modal surfaces, widget types, background workers and persistent files.
5. Add traceability IDs to implementation issues/PRs.

**Exit:** no unclear owner for any live menu action, service, worker or persisted domain.

### Phase 1 — Nextendo decommission (P0)

1. Add migration tests for X/P.
2. Disable Nextendo polling immediately in implementation branch.
3. Remove UI badge, modal, widget registration, game compatibility and online player UI.
4. Remove client settings and network endpoints.
5. Remove catalog/cache/service modules and tests only after dependency audit.
6. Remove Nextendo-only CI/workflow/artifact.
7. Migrate old layouts without tile loss.
8. Update README, Features, widget catalog, customization, localization and package manifest.
9. Prove no active Nextendo calls/symbols remain except migration marker/docs.

**Exit:** clean build has no Nextendo runtime dependency; old layout works; Network Status is local-only.

### Phase 2 — Storage and worker lifecycle (P0)

1. Complete generation-aware internal cache read/write in source/catalog.cpp.
2. Add cancellation/generation checkpoints for artwork/SteamGridDB and font asset workers.
3. Add widget revision-based stale publication rejection.
4. Document every worker shutdown order.
5. Add failure injection for temp write, replace, commit and worker shutdown.
6. Keep auto-remount disabled until quiescence proven.

**Exit:** no stale worker can publish to new mount generation; SD removal cannot corrupt latest valid user data.

### Phase 3 — Runtime/backend contract (P0/P1)

1. Expand event/action contracts.
2. Resolve launch metadata, Homebrew argv, external AM requests, holder lifecycle, operation gate and sleep results.
3. Build adapter and parity test suite.
4. Verify single state owner.
5. Only then perform production qlaunch integration behind rollback feature gate.
6. Test standalone separately; no HOME-only behavior leaks into standalone.

**Exit:** action/result parity for every production Horizon event; no double watchdog; qlaunch hardware acceptance passes.

### Phase 4 — Finish core UX and ThemeModule migration (P1)

1. Implement menu IA exactly as §5–6.
2. Unify screen/layout and hit targets.
3. Remove misleading hardcoded theme labels/colors.
4. Move remaining screen-specific theme drawing to ThemeModule semantics.
5. Capture visual fixtures Windows 98/SOCOMA RU/EN.
6. Test controller/touch parity.

**Exit:** no orphan handler or dead hitbox; two visually distinct themes; no input/layout regression.

### Phase 5 — Core widget completion (P1)

Order:
1. Clock + Calendar shared frame time.
2. Battery + System typed snapshots and wake recovery.
3. Storage mount generation/freshness.
4. Recent + Playtime.
5. Favorites + Game Library revision/cache invalidation.
6. Quick Settings command confirmation.
7. Network Status and Controller Status hardware parity.
8. Notes and Profile.

Every widget needs source, immutable snapshot, all six sizes, applicable states, actions, config, migration, refresh policy, tests and hardware report.

**Exit:** every production widget is meaningful at all six sizes; no fake provider data.

### Phase 6 — P2/P3 provider-gated widgets

1. Screenshot Gallery through Album applet.
2. Downloads & Transfers only with real task registry.
3. Update Center only for verified DeskNX release metadata.
4. Friends only with a legitimate consent-based provider and security/legal review.
5. Music only with a dedicated audio engine and tested suspend/focus lifecycle.
6. System Alerts after event bus ownership and dedupe/retention policy.

**Exit:** feature providers fail closed, have privacy/security review, bounded resources and physical acceptance.

### Phase 7 — Release candidate

- all relevant PR dependencies reviewed and reconciled;
- clean exact-head CI;
- native package manifest/provenance;
- no unresolved P0/P1;
- migration tested with old/current/corrupt/future fixtures;
- physical Switch matrix complete;
- artifacts labelled accurately;
- rollback available;
- release notes reflect actual capabilities, not roadmap items.

---

## 17. Definition of Done

A menu/screen is complete only when:
- every visible control has one real handler;
- disabled states explain why;
- input owners and focus transitions are tested;
- touch and controller use the same action/layout contract;
- loading/empty/stale/error states are defined;
- RU/EN and long strings pass;
- theme rendering is correct in both themes;
- no render loop I/O is introduced;
- no stale worker can update closed/replaced UI;
- no regression in existing persisted data.

A widget is complete only when:
- provider and owner exist;
- data source is real;
- snapshot state and freshness work;
- all six sizes have individual content contracts;
- all applicable states are rendered;
- actions return truthful command states;
- settings persist;
- item count and queues are bounded;
- host tests and hardware tests pass.

A backend phase is complete only when:
- state ownership is singular;
- all transitions are explicit;
- failure/cancellation/timeout paths are tested;
- no pending operation leaks;
- lock order is reviewed;
- workers can quiesce before service/mutex teardown;
- exact build/toolchain tests pass;
- physical console behavior is recorded.

A release is complete only when all gates are green and no P0/P1 requirement is waived silently.

---

## 18. Global list of forbidden behaviors

Ниже — негативный контракт. Это не рекомендации; такие дефекты должны блокироваться code review и tests.

### Navigation / UI
- Нельзя показывать активную кнопку без handler.
- Нельзя выполнять action только при изменении focus.
- Нельзя пропускать input под modal.
- Нельзя закрывать все nested modals одним B, если текущая surface не владеет этим действием.
- Нельзя оставлять focus на удалённом tile или закрытом element.
- Нельзя разносить draw bounds и hit bounds.
- Нельзя менять hitboxes только из-за смены темы.
- Нельзя показывать Gallery/Settings/Pads одновременно в Tools.
- Нельзя скрывать важные действия без доступного keyboard/controller пути.

### Workspace / tiles
- Нельзя допускать overlap, off-grid tiles или неподдерживаемый size.
- Нельзя терять 2×3.
- Нельзя удалять установленную игру при Remove from workspace.
- Нельзя запускать widget через game/NRO launcher.
- Нельзя менять source data при перемещении/resize.
- Нельзя silently relocate tile, если это меняет ожидаемую компоновку без визуального preview.
- Нельзя автоматически заполнять пустые клетки.

### Widgets
- Нельзя выдумывать батарею, online count, playtime, profile, download progress или storage usage.
- Нельзя показывать stale data как fresh.
- Нельзя считать valid empty ошибкой.
- Нельзя считать API failure подтверждённым offline.
- Нельзя показывать точный процент там, где API даёт coarse level.
- Нельзя показывать Friends/Music/Update actions до реального provider/permission.
- Нельзя делать 2×3 stretched horizontal dashboard.
- Нельзя запускать synchronous refresh из draw.
- Нельзя создавать отдельный poller для данных, которые уже имеет shared telemetry owner.

### Backend / storage
- Нельзя иметь двух canonical state owners.
- Нельзя выполнять два одинаковых launch command по одному input.
- Нельзя принимать late MenuClosed, если holder ещё alive.
- Нельзя освобождать PendingOperationGate дважды.
- Нельзя commit old generation в новой SD mount.
- Нельзя удалять backup при незавершённом publish.
- Нельзя auto-remount при живых старых workers.
- Нельзя уничтожать mutex/service раньше worker join.
- Нельзя считать qlaunch compile доказательством install safety.

### Theme / rendering
- Нельзя смешивать Windows 98 и SOCOMA.
- Нельзя использовать скрытый hardcoded theme identity branch вместо semantic token там, где есть ThemeModule contract.
- Нельзя выполнять SDL calls из ThemeModule.
- Нельзя создавать текстуры в фоновых потоках.
- Нельзя добавлять per-frame blur/readback.
- Нельзя давать focus только изменением цвета.

### Nextendo / network
- Нельзя оставлять скрытый Nextendo poller после удаления UI.
- Нельзя сохранять Nextendo API key/endpoint и неиспользуемые cache.
- Нельзя переиспользовать X/P type codes.
- Нельзя заменять Nextendo игроки онлайн на догадочный Network Status.
- Нельзя запускать новую онлайн-платформу или форк без отдельного решения пользователя.

### Release / process
- Нельзя считать draft PR merged.
- Нельзя менять main напрямую.
- Нельзя переносить CI success с другого SHA.
- Нельзя считать CI заменой физического Switch.
- Нельзя объявлять будущую roadmap item существующей функцией.
- Нельзя переписывать progress history так, чтобы потерялись прежние статусы/commit references.

---

## 19. Traceability / приоритетная матрица

| ID | Область | Требование | Приоритет | Основной тест / критерий |
|---|---|---|---|---|
| SYS-001 | Platform | Native C++/SDL2, one renderer/input owner | P0 | Build + architecture audit |
| SYS-002 | Runtime | Standalone and HOME behavior separated | P0 | mode-specific launch tests |
| NAV-001 | Navigation | Header Gallery/Settings/Pads + Tools overflow | P1 | controller/touch map tests |
| NAV-002 | Tools | Eight destinations, no duplicate top-level items | P1 | Tools focus and hitbox tests |
| WS-001 | Workspace | 6×3, max 12, stable IDs | P0 | migration/grid tests |
| WS-002 | Placement | Six sizes incl. 2×3, atomic collision policy | P0 | placement property tests |
| LIB-001 | Library | Games/NRO/Widgets separate | P0 | type dispatch tests |
| LIB-002 | Library | Filters, sort, search, detail, no Nextendo metadata | P1 | catalogue UI tests |
| SET-001 | Settings | Four categories, real handlers | P1 | settings parity tests |
| THE-001 | Theme | Windows 98 and SOCOMA are separate modules | P1 | golden image + module tests |
| WGT-001 | Widgets | 20 active/gated types after Nextendo retirement | P0 | picker and schema tests |
| WGT-002 | Widgets | All six sizes per enabled widget | P1 | visual fixtures per size |
| WGT-003 | Widgets | Typed state/freshness/action contract | P0 | snapshot tests |
| NET-001 | Network | Local Network Status only, no Nextendo | P0 | static audit + NIFM tests |
| NX-REMOVE-001 | Decommission | Remove Nextendo source/UI/settings/workers/cache/CI | P0 | grep + migration + clean build |
| NX-REMOVE-002 | Migration | X/P becomes tombstoned Unsupported tile | P0 | old layout fixtures |
| BE-001 | Backend | One canonical lifecycle state owner | P0 | parity tests |
| BE-002 | Backend | Idempotent launch/close/sleep operations | P0 | event sequence tests |
| ST-001 | Storage | Generation-safe async read/write/publish | P0 | race/failure injection |
| ST-002 | Storage | Atomic backup/recovery migration | P0 | crash/recovery tests |
| PERF-001 | Render | No I/O/decode/service calls in draw | P0 | static audit/profiling |
| PERF-002 | Resources | Bounded queues/caches/workers | P1 | load stress |
| SEC-001 | Privacy | no secrets in logs/snapshots/diagnostics | P0 | secret scan and tests |
| QA-001 | Visual | RU/EN, both themes, all core screens | P1 | screenshot fixtures |
| QA-002 | Hardware | SD/HOME/game/HID/network/sleep test matrix | P0 | signed hardware report |

---

## 20. Unresolved decisions and default ruling

Пока отдельное решение не принято, применять следующие defaults:

1. **Онлайн-игровая платформа:** не добавлять. Nextendo удаляется; Network Status локальный.
2. **Friends:** скрыто в production picker до consent-based provider и security/legal review.
3. **Music:** скрыто до настоящего AudioEngine, source/licence и suspend/focus contract.
4. **Automatic SD remount:** выключено до полной worker quiescence.
5. **Profile switching:** только HOME mode с реальным AccountUid API; standalone — informational.
6. **Sleep:** не показывать в standalone, если поддержка не доказана.
7. **Game update installation:** отсутствует; Update Center может показывать только проверенные DeskNX release metadata, но не обновлять games.
8. **Video wallpaper:** не показывать до decoder/licence/performance decision.
9. **Theme count:** только Windows 98 и SOCOMA.
10. **Widget count:** 20 active/gated definitions after decommission; gated definitions are not automatically shipping capabilities.
11. **Stable workspace IDs:** обязательны до крупной migration/release; не ограничиваться vector indices.
12. **Experimental HOME integration:** продолжает существовать как отдельный experimental target; standalone NRO остаётся независимым основным режимом.

---

## 21. Требование к ведению этого ТЗ

Любое отклонение от документа сопровождается:
- причиной;
- affected requirement IDs;
- affected code paths;
- migration impact;
- test evidence;
- hardware impact;
- rollback path;
- обновлением этого файла в том же логическом PR.

Документ меняется через reviewable branch/PR, а не напрямую в main. Функции, которые описаны в этом ТЗ, остаются **Planned** до появления кода, тестов, CI и фактической runtime validation. Нельзя менять статус Planned → Implemented только потому, что дизайн-макет или заглушка уже нарисованы.

**Главный принцип:** интерфейс сообщает правду о состоянии системы, backend гарантирует однократное и безопасное выполнение действий, а пользовательские данные переживают ошибку, перезапуск, смену SD generation и обновление приложения.
