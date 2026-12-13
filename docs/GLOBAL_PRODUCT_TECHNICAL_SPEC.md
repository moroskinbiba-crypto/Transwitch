# Transwitch / DeskNX — глобальное техническое задание и план развития

**Тип документа:** Product Requirements Document + Software Architecture Specification + UI/UX Functional Specification  
**Редакция:** 1.0  
**Дата аудита:** 14 декабря 2026 года  
**Целевая платформа:** Nintendo Switch, native C++ / SDL2 / libnx  
**Статус:** нормативный план развития; не является заявлением, что все описанные функции уже реализованы  
**Базовая ветка для аудита:** `main`, снимок `670876495a91cd62416fd0328a0b4c9568e60ac0`  
**Главный принцип:** сначала безопасность состояния, данных и системного жизненного цикла; затем функциональность; затем визуальная полировка.

---

# 0. Назначение, область действия и правила прочтения

Этот документ — единый источник требований для дальнейшей разработки Transwitch / DeskNX. Он объединяет обязанности технического директора, системного архитектора, продуктового дизайнера и дизайн-директора: определяет продуктовую модель, архитектуру backend, интерфейс, навигацию, состояния, поведение каждого элемента, полную спецификацию виджетов, миграции, тесты, ограничения и критерии выпуска.

Документ заменяет разрозненные и противоречивые описания UX, тем, виджетов и этапов развития. При конфликте старой заметки с этим ТЗ применяется более новое требование, но изменение существующих пользовательских данных должно проходить отдельную миграцию.

## 0.1. Термины

- **Standalone NRO** — DeskNX, запущенный как обычное homebrew-приложение. Он использует возможности, доступные обычному NRO, и не притворяется системной оболочкой.
- **HOME Applet** — экспериментальный native applet, предназначенный для работы в HOME-контексте.
- **System Backend** — отдельный системный процесс/модуль, если конкретная сборка HOME требует системных операций, недоступных UI-процессу.
- **Workspace / рабочий стол** — независимая сетка 6×3 с набором плиток и собственным оформлением.
- **Tile / плитка** — элемент рабочего стола одного из строго разделённых типов: Game, Homebrew или Widget.
- **Provider** — владелец источника данных (HID, PSM, NS, PDM, NIFM, SD и т. п.).
- **Snapshot** — неизменяемая копия данных с состоянием доступности, временем обновления и ревизией.
- **Surface** — модальное окно/панель, которая может владеть вводом и фокусом.
- **Unknown** — значение неизвестно или не подтверждено. Оно никогда не эквивалентно нулю, false или «всё в порядке».
- **Retired feature** — удалённая функция, чьи старые конфигурации ещё могут встретиться в файлах пользователя.

## 0.2. Нормативные слова

- **MUST / ОБЯЗАНО** — обязательное требование для приёмки.
- **MUST NOT / ЗАПРЕЩЕНО** — поведение, которое считается дефектом.
- **SHOULD / СЛЕДУЕТ** — требование, от которого допустимо отступить только с документированной причиной.
- **MAY / МОЖЕТ** — опциональное поведение.

## 0.3. Границы текущего аудита

В production `main` подтверждены native SDL2/C++ интерфейс, standalone NRO, отдельная экспериментальная HOME-интеграция, 6×3 workspace, до 12 рабочих столов, Library, Settings, Gallery, Pads, виджеты, локальная персистентность, artwork и Nextendo-зависимые функции. В текущем `main` ещё присутствуют Nextendo-код, type code `X` / legacy `P`, Nextendo-настройка и тема с историческим индексом `v0.1`. Поэтому удаление Nextendo и переход `v0.1 → Windows 98` — это реальные миграционные задачи, а не утверждение об уже завершённом состоянии.

Сборка NRO, host-тесты и компиляция HOME backend не доказывают работу системного процесса на физической Switch. Тесты Horizon lifecycle, запуска игр, сна/пробуждения и SD hot-removal требуют отдельной аппаратной приёмки.

---

# 1. Продуктовое видение

Transwitch — нативная, быстрая, контроллеро-ориентированная оболочка для Nintendo Switch с рабочими столами, библиотекой установленных игр и homebrew, системными панелями и контекстными виджетами.

Продукт должен ощущаться как цельная система, а не как набор несвязанных экранов. Любое действие должно иметь видимый результат, предсказуемый путь отмены и корректное поведение при отказе платформенной службы.

## 1.1. Продуктовые цели

1. Быстрый доступ к играм, NRO и системной информации.
2. Персонализируемые рабочие столы без потери данных при сбоях.
3. Одинаково понятное управление контроллером и касанием.
4. Честная визуализация системных данных: никаких фиктивных процентов, счётчиков, состояний или прогресса.
5. Разделение Standalone и HOME возможностей на уровне capability-модели.
6. Низкое влияние на приостановленную игру и системные ресурсы.
7. Полная русская и английская локализация, включая динамические сообщения и ошибки.
8. Две самостоятельные дизайн-системы: Windows 98 и SOCOMA.
9. Предсказуемая работа без сети и при недоступности необязательных сервисов.
10. Возможность развивать backend без повторного переписывания UI и наоборот.

## 1.2. Не цели

Transwitch не должен становиться:
- веб-оболочкой на React/WebKit;
- заменой системных API собственными фальшивыми реализациями;
- универсальным эмулятором Nintendo HOME внутри обычного NRO;
- онлайн-сервисом друзей, матчмейкинга или игровой совместимости;
- установщиком/обновлятором игр без отдельного проверенного и разрешённого системного механизма;
- проигрывателем видео/музыки до проектирования аудио/видео жизненного цикла;
- движком тем, который выполняет произвольный код или I/O во время рендера.

## 1.3. Главные инварианты продукта

- Игра, NRO и виджет — три разные сущности с отдельными обработчиками.
- Виджет никогда не проходит через функцию запуска игры/NRO.
- История запуска не является доказательством текущего состояния foreground/suspended.
- Неизвестные данные не превращаются в ноль.
- Невозможное для текущего режима действие не показывается как рабочее.
- Ввод имеет ровно одного владельца на каждом шаге.
- Все длительные операции выполняются вне render loop.
- Пользовательские файлы не удаляются ради упрощения миграции.
- Переключение темы не меняет геометрию, hitbox, навигацию или назначение клавиш.
- Необязательный provider может отказать, не ломая загрузку оболочки.

---

# 2. Продуктовая архитектура и режимы исполнения

## 2.1. Слои

Целевая архитектура состоит из следующих слоёв:

1. **Platform Adapters**
   - `StandalonePlatform`
   - `HomeAppletPlatform`
   - `SystemBackendClient`
   - адаптеры libnx/Horizon для HID, PSM, NS, PDM, NIFM, SPL, Album, системного профиля и power actions.
2. **System / Domain Services**
   - App Lifecycle
   - Launch Orchestrator
   - Catalogue
   - Storage Control Plane
   - Persistence
   - Artwork
   - Controller / Input
   - Widget Providers
   - Diagnostics
3. **Application Layer**
   - Workspace Manager
   - Library Controller
   - Settings Controller
   - Modal / Surface Coordinator
   - Widget Runtime
   - Command Router
4. **Presentation Layer**
   - Shell / Header / Dock
   - Workspace Renderer
   - Library / Settings / Tools screens
   - Widget renderers
   - Shared UI Components
5. **Theme Modules**
   - Windows 98
   - SOCOMA
6. **Infrastructure**
   - bounded job queues
   - immutable snapshots
   - atomic persistence
   - caches
   - telemetry and diagnostics

Модули не должны циклически зависеть друг от друга. Экран не вызывает libnx напрямую, а provider не вызывает SDL.

## 2.2. Разделение режимов

### Standalone NRO

- Использует профиль, уже выбранный Horizon.
- Не обещает сменить AccountUid, если публичный API текущего режима этого не позволяет.
- Не показывает неработающие системные команды.
- Не показывает Sleep/Restart/Shutdown, если этот режим не имеет безопасного обработчика.
- Запуск игры выполняется через поддерживаемый Standalone launch path.
- HOME-специфичные функции недоступны; UI показывает краткое пояснение, а не имитацию работы.

### HOME Applet + System Backend

- Может предоставлять выбранный AccountUid только после подтверждения реального источника.
- Запуск приложения, возврат к suspended title, закрытие процесса и sleep/wake проходят через подтверждённый системный backend.
- Backend возвращает результат команды: accepted, completed, rejected, timeout или failed.
- UI не считает команду выполненной только потому, что пользователь нажал кнопку.
- Для игр с `StartupUserAccount=None` сохраняется штатный пользовательский выбор внутри игры.

### Capability Model

При старте UI получает snapshot возможностей:

- `canSelectProfile`
- `canLaunchTitle`
- `canLaunchHomebrew`
- `canReturnToSuspendedTitle`
- `canSleep`
- `canReboot`
- `canShutdown`
- `canOpenAlbum`
- `canOpenControllerApplet`
- `canReadControllerState`
- `canReadBattery`
- `canReadSystemTelemetry`
- `canReadNetworkState`
- `canReadPlayStats`
- `canWriteSd`
- `canOpenSystemKeyboard)

Каждая capability имеет состояние `Supported`, `Unsupported`, `Unavailable`, `Error` и источник подтверждения.

**Запрещено:** выводить возможность из названия режима, жёстко прошитого bool без проверки или наличия кнопки в UI. Если capability неизвестна, интерфейс действует как при недоступности.

## 2.3. Источник истины

- Состояние запущенного/приостановленного приложения — только системный backend.
- История последних запусков — только история, не lifecycle.
- Список установленных игр — NS/catalogue provider.
- Список homebrew — NRO scanner.
- Профиль — Horizon user service / явный HOME selection.
- Battery — PSM/HID.
- Network — NIFM и только те проверки доступности, которые действительно выполняются.
- Storage — storage worker + Storage Control Plane.
- Playtime — PDM/NS при подтверждённом результате; launch history отдельно.
- UI focus/surface ownership — SurfaceManager.
- Persistent state — соответствующий versioned store.

---

# 3. Backend: обязательные контракты

## 3.1. UI Thread Contract

Главный render/input thread:
- обрабатывает события SDL/HID;
- выбирает верхнюю surface и владельца фокуса;
- читает уже опубликованные snapshots;
- рассчитывает layout и рисует;
- отправляет bounded commands в очереди;
- получает готовые immutable results.

Главный поток MUST NOT:
- открывать/читать/писать файлы;
- обходить каталоги;
- выполнять `stat`, `statvfs`, сетевые запросы, NS/PDM/HID/PSM/SPL вызовы;
- декодировать изображения, SVG или шрифты;
- ждать завершения worker;
- держать mutex во время рисования или ожидания;
- создавать неограниченные временные коллекции на каждом кадре;
- выполнять синхронные операции, способные задержать кадр на сотни миллисекунд.

SDL texture creation/upload и font texture updates выполняются только на renderer thread и дозируются бюджетом кадра.

## 3.2. Snapshot Contract

Каждый provider публикует value-only snapshot:

- `availability`: Cold, Loading, Ready, Refreshing, Stale, Partial, Empty, Offline, Unavailable, SetupRequired, Error;
- `source`;
- `errorCode`;
- `updatedAtMonotonicMs`;
- `revision`;
- `hasValue`;
- bounded payload.

Правила:
- `Ready` без значения недопустим.
- `Empty` — валидный пустой результат, а не ошибка.
- `Unknown` не преобразуется в 0.
- `Stale` может показывать старое значение только с явной отметкой и возрастом.
- Нулевой timestamp, timestamp из будущего и переполнение при вычислении возраста считаются недостоверными.
- Snapshot должен быть согласованным целиком, не набором отдельных полей из разных временных срезов.
- Более старая revision не может перезаписать более новую.
- Snapshot не хранит service handles, credentials, pointers на внутреннюю память provider, SDL objects или callbacks.

## 3.3. Command Contract

Все операции с побочным эффектом имеют:
- уникальный command ID;
- тип команды;
- аргументы с проверкой диапазонов;
- source / initiating surface;
- время постановки;
- timeout;
- cancel token;
- результат.

Состояния: Idle → Pending → Confirmed / Rejected / Timeout / Disabled. Для операций с промежуточными шагами допускаются Accepted, Running, Cancelling.

Повторное нажатие по уже выполняющейся команде:
- coalesce, если команда идемпотентна;
- заблокировать повтор, если повтор опасен;
- показать текущий статус;
- не создавать параллельную копию операции.

## 3.4. Bounded workers and queues

Каждая очередь имеет:
- фиксированный максимум элементов;
- приоритеты;
- дедупликацию по ключу;
- отмену;
- backoff;
- shutdown contract;
- метрики queue depth / rejected / duration.

Нельзя бесконечно накапливать запросы от частых кадров или удерживать неограниченное количество jobs.

## 3.5. Locking rules

Глобальный порядок для кода, которому действительно нужны несколько блокировок:

1. Storage mount / commit mutex.
2. Domain snapshot mutex (catalogue, Nextendo replacement no longer exists, telemetry, etc.).
3. Local cache mutex.

Нельзя захватывать mutex более высокого уровня, удерживая mutex нижнего уровня. Блокировки не удерживаются через filesystem/network calls. В критической секции — только проверка epoch и короткая публикация/обмен snapshot. Потенциально большая копия vector строится до lock, под lock выполняется swap.

Все lock acquisition failures обрабатываются fail-closed. Нельзя продолжить запись/публикацию, будто синхронизация состоялась.

## 3.6. SD mount generation

Любой worker, читающий/пишущий SD:
- захватывает mount generation при dispatch;
- проверяет generation до начала I/O;
- проверяет её на commit/publish boundary;
- не публикует результат старого поколения в новое;
- корректно завершает worker при SD removal.

Storage Control Plane:
- serializes commits;
- tracks mounted/unavailable/backoff;
- увеличивает generation при фактической смене состояния;
- не делает автоматический remount, пока весь набор workers не поддерживает безопасное quiesce;
- после двух независимых неудачных statvfs probes может перевести SD в unavailable, но не подменяет этим проверку реального монтирования.

Результаты старого worker после SD removal — stale и discard. Они не могут перезаписать новый snapshot или новый файл.

## 3.7. Persistence

Для каждого persistent domain описать:
- schema version;
- source file;
- backup file;
- maximum bytes / records;
- validation;
- unknown fields policy;
- transaction protocol;
- recovery order;
- migration history.

Общие правила:
1. serialize immutable snapshot;
2. validate;
3. write temp;
4. flush/close;
5. commit temp;
6. atomically replace while preserving backup;
7. commit publish;
8. update in-memory persisted revision.

Ошибка на любом шаге не приводит к потере последней валидной копии. Нельзя удалять backup до успешной публикации и подтверждённого commit.

## 3.8. Startup и shutdown

Startup:
1. initialize platform capability probe;
2. initialize diagnostics and bounded queues;
3. initialize mutexes / atomics;
4. initialize persistent stores in dependency order;
5. load last-known-good local snapshots;
6. start workers;
7. publish Loading/Ready states;
8. render first usable frame без ожидания полного catalogue scan.

Shutdown:
1. stop accepting new commands;
2. set stop/cancel flags;
3. let in-flight bounded operations observe cancellation;
4. persist only dirty and valid state;
5. join workers;
6. close platform services;
7. destroy mutexes/caches/textures in owner thread;
8. close SDL/platform runtime.

**Запрещено:** уничтожать mutex/service/SDL renderer, пока worker ещё может к нему обратиться.

## 3.9. App lifecycle и HOME backend

Backend должен иметь одну каноническую state machine. Запрещены два независимо мутируемых источника истины.

Обязательные состояния приложения:
- Unknown
- None
- Starting
- Foreground
- Suspended
- Resuming
- Terminating
- Failed

Обязательные состояния HOME:
- Closed
- Starting
- Visible
- Busy
- Closing
- Recovering
- Unavailable

Обязательные события:
- MenuReady
- Heartbeat
- BusyStarted / BusyEnded
- LaunchTitle
- LaunchHomebrew
- ReturnToGame
- CloseApp
- HomeShort
- SleepRequested / SleepStarted / SleepFinished
- SdRemoved
- MenuClosed
- AppExited
- ReadyTimeout
- HeartbeatTimeout
- ExternalLaunchRequested
- BackendUnavailable

Событие считается принятым только после проверки sequence/version/source and state preconditions. Повторные и запоздавшие события idempotent: они не запускают второй раз приложение, не переустанавливают таймер и не сбрасывают очередь.

### Обязательная семантика запуска

- Title ID валидируется до постановки в очередь.
- Homebrew path валидируется: SD path, NRO extension, отсутствие NUL/traversal, bounded length, file existence на стадии adapter.
- Homebrew argv и launch metadata нельзя потерять при переходе от UI к backend.
- Deferred launch принадлежит конкретной операции/ревизии меню.
- Новый Return/Close/Power command отменяет старую deferred launch, если по контракту он имеет более высокий приоритет.
- Удаление SD отменяет Homebrew request.
- AppExited не эквивалентен MenuClosed.
- MenuClosed не считается подтверждённым, пока системный holder действительно завершён и безопасно остановлен.
- Failed stop не должен запускать новое приложение параллельно старому holder.

### Sleep / Wake

- Sleep — не обычная кнопка закрытия.
- Перед sleep снимается snapshot текущего app/menu/liveness.
- При отказе sleep backend восстанавливает прежнее состояние и сообщает ошибку.
- Wake проверяет, жив ли прежний holder, существует ли suspended title и требуется ли recovery.
- Нельзя запускать второй HOME поверх ещё живого HOME.
- Нельзя определять suspended title из recent history.
- Во время Resuming повторные resume commands дедуплицируются.

---

# 4. UI Shell и основная навигация

## 4.1. Постоянная структура

Экран 1280×720, логическая система координат 16:9.

Структура:
1. Header / верхняя панель.
2. Workspace / основная сетка.
3. Dock / переключатель рабочих столов.
4. Contextual action bar / легенда контроллера.
5. Modal Surface Layer / стек поверхностей.

Порядок слоёв от заднего к переднему:
- wallpaper/backdrop;
- workspace;
- dock;
- header;
- transient toast/status;
- modal backdrop;
- active modal;
- confirmation/keyboard/critical dialog.

Модальные поверхности имеют явный z-order. Input owner всегда верхняя активная surface, если она захватывает ввод.

## 4.2. Header

### Gallery

Назначение: открыть системный Album applet.

Состояния:
- Enabled — platform подтвердил возможность.
- Opening — команда выполняется.
- Unavailable — режим не поддерживает открытие.
- Error — platform вернул код ошибки.

Поведение:
- A/tap открывает Album через platform adapter.
- Возврат из Album восстанавливает workspace, focus и scroll.
- При открытом Album фоновые refresh не должны блокировать возвращение.
- Не сканировать закрытые/приватные внутренние пути альбома вместо системного API.

Запрещено: показывать фальшивую Gallery с нулевым числом скриншотов, если Album provider недоступен.

### Settings

Открывает экран Settings. Не помещается внутрь Tools. Возврат B возвращает в прежнее состояние рабочего стола и прежний focus.

### Pads

Открывает поддерживаемый системный Controller/Pads applet. Не является произвольной страницей настройки контроллеров. Если platform applet недоступен, показывается объяснение и действие Retry/Back. Данные подключённых контроллеров для виджета Controller Status поступают отдельно из HID provider.

### Tools / overflow

Компактная кнопка справа от Pads. Может открываться нажатием L3 или касанием. Показывает карточное меню утилит. Gallery, Settings и Pads в этом меню запрещены, потому что это постоянные header actions.

### Profile area

- В HOME mode — выбор профиля только при наличии реального списка пользователей и capability `canSelectProfile`.
- В Standalone NRO — отображается активный профиль Horizon как read-only, если его имя реально доступно; selector не показывается.
- Если профиль не определён — нейтральное `PROFILE UNKNOWN`, не фиктивный аватар и не имя.
- Переключение профиля требует подтверждения, если затрагивает очередь запуска.

### Clock / Battery

- Используют frame snapshot.
- Показывают текущие локальные время и подтверждённый battery status.
- Не перекрывают header actions.
- При недоступности данных — `--` / `UNKNOWN`, с tooltip/detail по A.
- Нельзя выводить battery из last-known percentage без stale indication.

### Удалённый элемент Nextendo Presence

Место, ранее зарезервированное для Nextendo presence, освобождается. Оно не заменяется зелёной точкой «онлайн». Допустимое новое содержание — только реально полезный local status (например, сеть), но оно не должно создавать впечатление онлайн-активности игроков.

## 4.3. Tools menu

Сетка карточек:

1. **Library** — полный каталог.
2. **Recent** — список недавно запущенных.
3. **Favorites** — избранные игры/NRO.
4. **Power** — действия питания, ограниченные capability.
5. **Arrange / Edit** — управление плитками и рабочими столами.
6. **Add Widgets** — каталог виджетов.
7. **Quick Settings** — быстрые системные переключатели.
8. **Runtime Diagnostics** — состояние процессов, очередей, памяти, SD и backend.

Каждая карточка имеет:
- semantic icon;
- название RU/EN;
- одну строку объяснения;
- focus state;
- disabled reason;
- единый hitbox, совпадающий с видимой карточкой.

Клик по disabled card не вызывает скрытый handler. При долгом нажатии/кнопке Help можно показать причину недоступности.

## 4.4. Workspace

- 6 колонок × 3 строки.
- До 12 рабочих столов.
- Пустые ячейки остаются видимыми/доступными для добавления.
- Разрешённые размеры: 1×1, 2×1, 3×1, 2×2, 3×2, 2×3.
- Никаких 3×3 или произвольных размеров.
- Геометрия tile model — единственный источник координат; renderer не определяет размещение самостоятельно.

### Отображение Game / Homebrew

- Full-bleed cover/icon.
- Title overlay в нижней части.
- 10 px target corner radius, если тема не требует собственного визуального treatment, но не меняет artwork crop.
- Cover / Contain / Stretch выбирается per workspace или per tile policy, без потери исходного файла.
- Overlay opacity регулируется, но текст должен оставаться читаемым.
- Installed status, suspended status и избранное — отдельные semantic badges, не только цветные точки.

### Отображение Widget

- Не использовать как launchable application tile.
- Focus ring не должен заливать весь виджет сплошным цветом.
- Контент строится под реальный footprint.
- Виджет может иметь отдельную кнопку действия; клик по телу открывает widget-specific detail/configuration, но не title launcher.

## 4.5. Dock

- Показывает доступные рабочие столы и текущий.
- Каждая вкладка имеет стабильную идентичность, не только имя/index.
- Переключение не создаёт дубликатов запросов и не меняет данные предыдущего рабочего стола.
- При 12 рабочих столах применяется ограниченная видимая область и scroll/shift, текущий workspace всегда видим.
- Не допускается визуальная потеря вкладки из-за длинного имени.
- Активный tab имеет четкий контрастный treatment, но focus не подменяет active state.

## 4.6. Toast / status bar

- Краткие подтверждения: сохранено, добавлено, перемещено, сканирование началось.
- Ошибка должна содержать действие или понятную причину.
- Длительные задачи показывают прогресс только при реальном измеримом прогрессе.
- Уведомления не накладываются друг на друга бесконтрольно; одинаковые объединяются.
- Ошибка не исчезает раньше, чем пользователь успел прочитать её.
- Нельзя показывать «Успешно», если backend вернул только Accepted/Pending.

---

# 5. Controller / Touch input — единая спецификация

## 5.1. Базовые команды

| Ввод | Глобальное назначение | Ограничения |
|---|---|---|
| D-pad / Left Stick | Перемещение focus | Не меняет значение, если активный элемент не карусель/slider |
| A | Activate / confirm | Один commit на один press edge |
| B | Back / cancel текущего уровня | Не отменяет уже подтверждённую системную операцию |
| X | Context action / secondary action по экрану | Значение всегда подписано в action legend |
| Y | Primary shortcut: Search в Library, Add в Workspace | Не должен выполнять обе функции одновременно |
| L / R | Переключение workspace или filter page в зависимости от screen | Экран явно показывает назначение |
| ZL / ZR | Contextual favorite / artwork / secondary action | Только если функция поддерживается в текущем режиме |
| Minus | Power menu | Не открывает другой modal поверх уже активного critical dialog |
| Plus | Screen-specific secondary panel/help, если назначено | Не дублирует Minus |
| L3 | Tools menu | Если активна drag gesture, сначала завершается/отменяется gesture |
| R3 | Library rescan | Один job на каталог; повтор coalesce |
| Touch | Аналог действия соответствующего hitbox | Тот же handler и та же валидация, что у controller |

Клавиши могут иметь другой смысл на вложенном экране, но контекст должен быть явно указан внизу экрана и локализован. Одновременное назначение одной клавиши разным независимым командам в одном состоянии запрещено.

## 5.2. Navigation contract

- Focus traversal детерминирован.
- При открытии surface focus переходит в неё.
- При закрытии surface восстанавливается focus предыдущего владельца, если элемент ещё существует.
- Если элемент удалён, focus переходит к ближайшему допустимому соседу.
- Нельзя оставлять focus на невидимом/удалённом элементе.
- Repeat rate ограничен; удержание A не повторяет опасную операцию.
- Touch pointer position не создаёт одновременно controller event.
- Ввод блокируется во время критического transition только на время конкретного состояния, а не на неопределённое ожидание.

## 5.3. Touch targets

- Минимальный размер интерактивной области — 44 logical px, где позволяет геометрия.
- Тонкая декоративная линия не является самостоятельной кнопкой.
- Hitbox не может выходить за визуальные границы элемента без намеренного и протестированного исключения.
- Плотные ряды Settings должны иметь разделённые hit targets.
- Подтверждение удаления/сброса требует отдельного hitbox и явного текста.

---

# 6. Library — полная функциональная спецификация

## 6.1. Структура

Library — artwork-first browser, базовая сетка 3×3 с detail panel.

Верхняя часть:
- заголовок APP LIBRARY;
- строка поиска;
- filter tabs: All / Games / Homebrew / Widgets;
- sort control;
- rescan/status;
- Edit Mode switch.

Список:
- Games;
- Homebrew;
- Widgets — только в Widget Picker либо после явного выбора фильтра Widgets.

По умолчанию обычная Library открывается с Games. Специальный Add Widgets picker открывается с Widgets.

## 6.2. Фильтры

- All — игры + homebrew, виджеты не должны смешиваться с приложениями; по умолчанию можно скрывать Widgets из All.
- Games — только установленные title IDs.
- Homebrew — только валидные NRO.
- Widgets — только системные виджетные типы, не launch targets.

Фильтр не меняет тип исходной сущности. При смене фильтра сохраняется поисковая строка, если пользователь явно не очистил её.

## 6.3. Сортировка

- Name — locale-aware title sort.
- Recent — по last launch; ещё не запускавшиеся идут после известных.
- Size — по реальному занятому размеру; Unknown не трактуется как 0 и не попадает в верх/низ списка по фиктивному значению.
- Порядок стабильный при одинаковых ключах.
- Пересортировка не должна сбрасывать выделенный элемент, если он ещё присутствует.

## 6.4. Поиск

- Y открывает Search.
- Ввод через системную клавиатуру.
- Поиск по title и допустимым метаданным, не по случайному бинарному содержимому.
- Minus очищает фильтр.
- Пустой результат показывает `NO MATCHING APPS`, текущий фильтр и действие Clear/Back.
- Поиск не запускает rescan автоматически.

## 6.5. Карточка Library

Отображает:
- artwork/icon;
- название;
- тип: Game / Homebrew;
- installed/version badge, только если источник вернул значение;
- favorite state;
- lifecycle state (только backend подтвердил).

Запрещено:
- показывать Nextendo online count;
- показывать Nextendo compatibility/version verdict;
- выдавать неизвестную версию за актуальную;
- выводить 0 MB при неизвестном occupied size.

## 6.6. Detail panel

### Game

- Название (NACP + persistent display override).
- Title ID.
- Installed DisplayVersion.
- Occupied size — только подтверждённый NS result.
- Last played / playtime / launch count — каждый с собственным availability state.
- Update status — только если NS действительно вернул соответствующий metadata flag; не является удалённой/онлайн-версией.
- Current lifecycle state — если HOME backend подтверждает.
- Actions: Launch/Resume, Add to Workspace, Favorite, Rename, Choose Icon/Cover, Remove from Workspace (контекстный).

### Homebrew

- Display name.
- Full path.
- File size / modified time, если stat успешно.
- Validation state.
- Actions: Launch, Add to Workspace, Favorite, Rename display only, Remove from Workspace.
- Если SD отсутствует — Launch disabled, остальные безопасные действия могут быть доступны.

### Widget

- Name + purpose.
- Source/provider availability.
- Supported sizes.
- Preview of current snapshot/state.
- Actions: Add to Workspace, Configure, Remove.
- Никакого Launch.

## 6.7. Edit Mode

Edit Mode включает:
- Rename;
- custom icon / cover selection;
- artwork source picker;
- tile operations, если открыта workspace edit context;
- ZL/ZR shortcuts, которые явно показаны.

В обычном режиме эти команды не выводятся. Отмена artwork selection не заменяет прежнюю картинку. Ошибка новой картинки не стирает старую.

## 6.8. Library keys

- Y — Search.
- X — Sort.
- L/R — Filter.
- Minus — Clear search.
- R3 — Rescan.
- ZL — Favorite / Remove favorite.
- ZR — Artwork action в Edit Mode.
- A — Open detail / выбранное действие.
- B — Back.

Rescan:
- не блокирует первый экран;
- один active scan на каталог;
- обновляет progress snapshot;
- сохраняет last-good snapshot при ошибке;
- показывает partial/truncated отдельно от complete;
- stale worker не публикует snapshot после смены SD generation.

---

# 7. Workspace Editor и контекстные действия

## 7.1. Открытие

Открытие из Tools → Arrange/Edit либо контекстного действия плитки. При открытии:
- текущий workspace остаётся видимым;
- появляется понятный режимный индикатор;
- действия и легенда кнопок меняются;
- input owner остаётся workspace editor.

## 7.2. Действия над плиткой

- Move — перемещение по grid.
- Resize — только 6 допустимых размеров.
- Move to Workspace — перенос с проверкой свободного места.
- Favorite — только Game/Homebrew.
- Configure — только Widget.
- Rename — только разрешённые пользовательские имена.
- Artwork — только Game/Homebrew.
- Remove — удаление плитки из workspace, не удаление установленной игры/NRO с SD.

Удаление tile не удаляет title или NRO с устройства.

## 7.3. Move

- Курсор preview показывает реальную будущую геометрию.
- Валидная позиция визуально отличается от blocked.
- A commit только если `placeable` вернул true.
- B отменяет перемещение и восстанавливает исходное положение.
- Если target занят, tile не телепортируется в произвольную позицию.
- Cross-workspace move сохраняет тип, конфигурацию и stable ID.

## 7.4. Resize

- Размеры: 1×1, 2×1, 3×1, 2×2, 3×2, 2×3.
- Preview показывает footprint.
- Если новая геометрия не помещается — commit недоступен.
- При отказе предыдущий размер сохраняется.
- Запрещено автоматически обрезать плитку или скрывать соседнюю.

## 7.5. Workspace management

- Create: максимум 12, имя по умолчанию уникально.
- Rename: trim, UTF-8 validation, не пустое, уникальное в пределах нормализованного сравнения.
- Delete: минимум один workspace должен остаться; удаление подтверждается.
- Reorder: если функция добавлена, stable ID сохраняется, позиции persist атомарно.
- Select: смена активного workspace сохраняется отдельно от layout snapshot.
- Если текущий workspace dirty, сохранение ставится в очередь; переключение не теряет его изменения.

## 7.6. Empty workspace

Показывает:
- EMPTY DESKTOP;
- краткое описание;
- ADD APPS;
- ADD WIDGETS;
- CREATE ANOTHER DESKTOP, если лимит не достигнут.

Не показывать случайные рекомендованные игры или фиктивные данные.

---

# 8. Settings — полная информационная архитектура

Settings имеет четыре категории. Это не длинный плоский список. Слева/сверху — категории, справа — элементы выбранной категории; на маленькой области допустим последовательный экран.

## 8.1. Appearance / Внешний вид

### Theme
- Windows 98
- SOCOMA

Переключение немедленное, но сохраняется транзакционно. Если сохранение не удалось, тема остаётся активной в памяти до выхода/перезапуска, UI показывает `NOT SAVED`, не сообщает об успешной записи.

### Accent
- Default theme accent;
- цветовая палитра;
- отдельный accent не должен переписывать semantic success/warning/danger цвета.

### Wallpaper
- выбрать из локальной Media Library;
- удалить выбор → вернуть theme default;
- preview до commit;
- invalid image/unsupported extension → сохранить старую wallpaper.

### Workspace background
- per-desktop override;
- Fit: Cover / Contain / Stretch;
- fallback на global wallpaper, если override missing.

### Font
- встроенный default;
- пользовательский TTF/OTF/TTC после проверки;
- load async;
- активный шрифт заменяется только после успешного открытия тестового размера;
- при ошибке остаётся предыдущий шрифт.

### Icon Pack / Icon Style
- manifest-совместимые icon packs;
- SVG/PNG/JPG с ограничениями;
- vector/system icon fallback;
- смена не ломает существующие cached texture handles.

### Header style
- Glass bar;
- Tactical rail;
- Minimal floating.

### Dock style
- Glass dock;
- Segmented rail;
- Floating dock.

### Surface opacity
- 25%, 44%, 63%, 82%, 100%;
- не применяется к критичным текстовым контрастам/сигналам ошибок так, чтобы потерять смысл.

### Selection style
- Outline;
- Accent rail;
- Pulse;
- Corner brackets.

### Motion Effects
- Off по умолчанию;
- короткие time-based transitions;
- отключение полностью убирает анимационную нагрузку, но не focus feedback.

### Tile artwork
- Cover / Contain / Stretch;
- title overlay opacity;
- artwork mode не переписывает source assets.

## 8.2. Workspace / Рабочие столы

- Manage workspaces — create, rename, delete, select.
- Default workspace — только валидный stable ID.
- Grid — 6×3, фиксированная геометрия.
- Edit Mode shortcut — настройка только при наличии однозначного input mapping.
- Empty cell action — Add app / Add widget.
- Per-workspace background / fit / accent.
- Workspace save status.
- Reset current workspace layout — с preview и подтверждением, не затрагивая другие рабочие столы.

## 8.3. Library & Artwork / Библиотека и оформление

- Rescan installed titles.
- Rescan Homebrew NROs.
- Artwork source priority.
- Custom icon/cover priority.
- SteamGridDB API key — отдельная опциональная настройка artwork only, не Nextendo, не game presence.
- Clear artwork cache — только подтверждённые owned-cache files.
- Cache budget/status.
- Catalogue freshness/last scan.
- Rename override management.
- Не показывать онлайн-совместимость игры.

Artwork API не блокирует библиотеку. При отсутствии ключа локальные и встроенные иконки продолжают работать.

## 8.4. System / Система

- Language: Русский / English.
- Diagnostics opt-in details.
- Build/version/toolchain provenance.
- Storage health.
- Reset settings:
  - reset Appearance;
  - reset current workspace appearance;
  - reset all settings;
  - factory reset — отдельный destructive flow.
- About / Credits / License.

Reset не удаляет library catalogue, пользовательские artwork, history или notes, если явно не выбран отдельный пункт удаления.

## 8.5. Settings controls

- Карусели меняются Left/Right без выхода из Settings.
- Toggle показывает ON/OFF и actual applied state.
- Slider имеет число и bounded range.
- Picker показывает preview и выбранный файл.
- Back возвращает в предыдущий экран, не коммитит невалидное значение.
- Apply/Save различаются по действию: preview state может быть временным.
- При SD unavailable local-only настройка может быть применена в памяти, но показывает, что не сохранена.

## 8.6. Недопустимое поведение Settings

- 19+ несгруппированных строк без иерархии.
- Необратимый reset одним нажатием.
- Выбор темы, сбрасывающий wallpaper, accent или workspace.
- Сохранение API key в логах.
- Автоматический выбор несуществующего пользовательского файла.
- Показ toggle ON, когда backend не подтвердил ON.
- Настройка, которая видна, но не имеет handler.

---

# 9. Power, Runtime Diagnostics, Gallery и Pads

## 9.1. Power menu

Показывает только действия, для которых текущий Platform Adapter предоставил capability и handler:

- Return to Game — если действительно существует suspended foreground title.
- Sleep — только при `canSleep`.
- Restart / Power off — только если соответствующий системный backend поддерживает их и это безопасно.
- Close DeskNX / Exit — если режим предоставляет поддерживаемый exit flow.

Для каждого destructive action:
- чёткое название;
- краткое следствие;
- Confirm / Cancel;
- Pending / Success / Failed state.

Standalone не показывает недоступные system actions. Не должно быть кнопки Sleep, которая просто рисует toast.

## 9.2. Runtime Diagnostics

Разделы:
1. Platform: Standalone/HOME, firmware, Atmosphère/libnx build identifiers, capability set.
2. Backend lifecycle: HOME state, app state, last event, last transition result.
3. Workers: имя, state, queue depth, last success, last error, cancel state.
4. Storage: mount state, generation, commit in-flight, retry/backoff, last statvfs timestamp.
5. Renderer: frame time, P95/P99, texture queue budget, texture cache, fallback counters.
6. Catalogue: last complete scan, games, NROs, truncation/error.
7. Widgets: provider availability/revision/freshness.
8. Persistence: dirty revision, last commit, backup/recovery state.

Diagnostics:
- read-only по умолчанию;
- sensitive IDs/tokens не выводятся;
- export sanitizes secrets;
- Restart worker доступен только безопасным способом и не уничтожает зависимость.
- Нельзя иметь действие «Fix all» без понятного плана изменений.

## 9.3. Gallery

Album applet остаётся владельцем доступа к скриншотам. Widget Screenshot Gallery не имеет права читать приватную структуру Album напрямую без официального поддерживаемого API.

## 9.4. Pads

Открывает системный controller/pad applet. Отображение состояния подключённых контроллеров в DeskNX — отдельный HID snapshot, а не управление системным applet вручную.

---

# 10. Design System и визуальные правила

## 10.1. Две независимые темы

### Windows 98

Цель: узнаваемая классическая desktop shell:
- серые панели;
- raised / sunken bevel;
- квадратные углы;
- синие title bars;
- системные кнопки, чёткие границы;
- высокая плотность интерфейса без декоративного стекла.

Не превращать тему в набор случайных ретро-иконок. Геометрия и bevel должны быть последовательными.

### SOCOMA

Цель: оригинальная тёмная glass / technical система:
- тёмные поверхности;
- мягкая прозрачность;
- глубина через elevation;
- акцентные линии и rails;
- умеренный glow;
- сегментированный dock;
- более свободные отступы.

Не превращать SOCOMA в Windows 98 с другой палитрой и не превращать её в чрезмерно светящийся HUD.

## 10.2. Theme Module Contract

Theme Module выдаёт immutable tokens:
- palette;
- semantic colors;
- component material;
- radii;
- bevel/elevation;
- focus behavior;
- accent rails;
- typography styles;
- chrome styles.

Theme module не владеет:
- input;
- hit testing;
- screen navigation;
- data provider;
- storage/network;
- SDL resource lifetime;
- widget calculations;
- layout geometry.

Все SDL операции остаются в shared renderer/painter.

## 10.3. Typography

- RU и EN — одинаково полноценные режимы.
- Встроенный шрифт обязан поддерживать кириллицу.
- Длинный текст обрезается по grapheme/UTF-8-safe boundary.
- Числа и единицы измерения не разрываются произвольно.
- Font load асинхронный; texture creation по frame budget.
- Нет infinite retry при ошибке шрифта.

## 10.4. Иерархия визуальных состояний

Не смешивать:
- selected;
- focused;
- pressed;
- active;
- disabled;
- pending;
- stale;
- error.

Один элемент может быть active и focused одновременно; это разные визуальные признаки. Disabled не может выглядеть как обычная активная кнопка. Pending не может выглядеть как завершённое действие.

## 10.5. Visual QA

Для каждого экрана и темы делать baseline:
- 1280×720;
- RU и EN;
- controller focus;
- touch hover/pressed;
- disabled;
- modal stack;
- long labels;
- error/empty/loading;
- всех шести widget sizes.

Рендер fixture проверяется pixel/geometry tests. Сравнение не должно автоматически обновлять эталон при каждом изменении без review.

---

# 11. Widget Runtime — общий контракт

## 11.1. Реестр типов после удаления Nextendo

Целевой каталог — 19 видов:

### Сохранённые существующие (9)
1. Clock
2. Battery
3. System Monitor
4. Recent
5. Storage
6. Calendar
7. Favorites
8. Game Library
9. Quick Settings

### Новые (10)
10. Network Status
11. Controller Status
12. Playtime
13. Notes
14. Profile
15. Screenshot Gallery
16. Downloads & Transfers
17. Update Center
18. Music
19. System Alerts

Nextendo widget удаляется полностью. Friends widget не входит в целевой каталог: стабильного согласованного источника друзей/identity для продукта нет, а прежняя Nextendo-зависимость прекращена. Не создавать «Friends» карточку с пустым/фейковым содержимым.

## 11.2. Универсальные размеры

| Код | Размер | Контентный контракт |
|---|---|---|
| S | 1×1 | один главный datum или одно полезное действие |
| H2 | 2×1 | главный datum + один важный secondary datum |
| H3 | 3×1 | главный datum + максимум два supporting facts |
| M2 | 2×2 | сбалансированный обзор из 2–4 фактов |
| W3 | 3×2 | полноценная компактная панель до 6 фактов |
| P2 | 2×3 | вертикальная detail hierarchy, не растянутая горизонтальная карточка |

Размер — контракт содержания, а не просто прямоугольник под crop. Если информации мало, оставляется пустое пространство с правильной иерархией, а не дополняется декоративным мусором.

## 11.3. Общие состояния

Каждый widget renderer обязан уметь обрабатывать применимые состояния:
- Loading;
- Ready;
- Refreshing;
- Stale;
- Partial;
- Empty;
- Offline;
- Unavailable;
- SetupRequired;
- Error;
- Disabled action;
- Command Pending / Confirmed / Rejected / Timeout.

Состояние должно быть заметно в любом размере. В 1×1 это может быть icon + короткая подпись, в крупных вариантах — причина, timestamp и recovery action.

## 11.4. Общие правила rendering

- Сначала главный datum, затем supporting facts, затем timestamp/status.
- Не более 3 визуальных уровней типографики в S/H2.
- У всех progress bars есть точный источник и bounded denominator.
- Не показывать progress, если процент не вычислим.
- Текст truncation всегда безопасен для RU/EN UTF-8.
- Focus ring снаружи контента; он не перекрашивает сам widget fill.
- Tap по widget body открывает detail, если у типа есть detail screen.
- Интерактивные sub-controls имеют независимые hitboxes и доступный controller focus.
- Render path читает один snapshot, не обращается к provider.
- Удаление widget отменяет его workspace-specific pending command; shared provider может продолжать работу для других consumers.

## 11.5. Конфигурация

Существующий формат W1 должен оставаться читаемым. Новые поля добавляются через versioned W2, unknown fields должны сохраняться при load/save. Настройки виджета:
- style;
- refresh policy;
- display flags;
- item count;
- selected target/filter, если нужен;
- locale/display option.

Значения refresh выбираются из 5/15/30/60/180 секунд как UI preference, но provider применяет доменные minimum/maximum limits. Например, удалённый или дорогой provider не должен обращаться к сети каждые 5 секунд из-за UI preference.

---

# 12. Спецификация каждого виджета: источник, логика, действия и шесть размеров

## 12.1. Clock — часы

**Источник:** один frame-level local time snapshot; platform time.  
**Назначение:** время и дата, без вторичных сервисов.  
**Конфигурация:** 24h / 12h; seconds on/off; date on/off; optional analog style.  
**Refresh:** локальная отрисовка раз в секунду, не provider polling.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | крупное HH:MM; секунды не включать по умолчанию; маленький индикатор дня/ночи не обязателен |
| 2×1 | HH:MM + дата или день недели |
| 3×1 | время + день недели + дата |
| 2×2 | цифровые часы, дата, день недели; analog допустим как style |
| 3×2 | крупное время, полная дата, день недели, опционально seconds |
| 2×3 | вертикальные часы; большой time, день/месяц/год, день недели |

**Действия:** A/tap открывает календарь/часы detail либо переключает style, если это явно указано в legend.  
**Состояния:** Loading при отсутствии первого time sample; Error при невозможности получить локальное время.  
**Не должно:** вызывать `localtime` много раз для разных частей одного кадра, показывать фиктивное timezone, прыгать layout при переходе минуты, использовать wall-clock для TTL/cache expiry.

## 12.2. Battery — консоль и контроллеры

**Источник:** PSM для консоли; HID power info для Joy-Con/совместимых контроллеров. Battery scale контроллера может быть coarse 0–4; показывать ступени/диапазон, а не притворяться точным процентом.  
**Конфигурация:** показывать console / left / right / charging / handheld info.  
**Refresh:** существующий SystemTelemetry worker.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | Switch battery %, либо UNKNOWN; charging icon только при подтверждённом состоянии |
| 2×1 | Switch battery + charging; вторичная подпись Docked/Handheld при подтверждении |
| 3×1 | Switch + L Joy-Con + R Joy-Con в одной горизонтальной строке |
| 2×2 | крупная батарея Switch, две строки Joy-Con, отдельные charging/connected states |
| 3×2 | overview консоли и всех найденных player slots; отсутствующие контроллеры не создаются фиктивно |
| 2×3 | вертикальный stack: console → left → right → other confirmed controllers |

**Действия:** открыть Controller Status / системную диагностику. Никакого переключения Bluetooth напрямую отсюда.  
**Состояния:** Unavailable при недоступности PSM/HID; Stale с возрастом; Partial, если есть console battery, но нет части контроллеров.  
**Не должно:** выводить 0% при неизвестном уровне; показывать точные 37% для грубой шкалы 0–4; считать отсутствие контроллера батареей 0%; подменять отсутствие данных последним старым значением без Stale.

## 12.3. System Monitor — система

**Источник:** SystemTelemetry + Horizon firmware + SPL/Exosphere для Atmosphère, если поддерживается.  
**Конфигурация:** temperature/clock/memory/system versions по фактически доступным метрикам.  
**Refresh:** provider policy, не renderer.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | одна главная метрика: температура или память — выбор предпочтения; если нет данных, HOS version |
| 2×1 | HOS version + Atmosphère version либо одна метрика + состояние источника |
| 3×1 | HOS, Atmosphère, RAM/temperature summary |
| 2×2 | четыре компактных поля: firmware, Atmosphère, temperature, memory — каждое независимо available/unknown |
| 3×2 | обзор CPU/GPU clocks/temps, memory, HOS и Atmosphère только из реальных providers |
| 2×3 | вертикальная системная карта; версии наверху, runtime metrics ниже, timestamp внизу |

**Действия:** A открывает Diagnostics.  
**Не должно:** выводить неподдерживаемые SPL значения как 0, объявлять Atmosphère version из HOS version, использовать синтетическую нагрузку или подменять отсутствующие датчики средними значениями.

## 12.4. Recent — недавние запуски

**Источник:** persistent launch history + confirmed launch events.  
**Конфигурация:** количество 2/3/4/6; show icon/title/time; Games/Homebrew filter.  
**Refresh:** по history revision, не по таймеру каждую секунду.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | последний запущенный элемент и время/дата; Empty state с Add/Open Library |
| 2×1 | последний элемент + предыдущий компактный |
| 3×1 | последние 3 элемента в строку/горизонтальный row |
| 2×2 | до 4 последних элемента в compact list/grid |
| 3×2 | до 6 элементов с icon, title и relative time |
| 2×3 | вертикальный список до 6 элементов; больше места под названия |

**Действия:** A по выбранной записи открывает detail; Launch — отдельная подтверждённая команда.  
**Не должно:** считать попытку запуска успешным запуском; показывать удалённый title как установленный; открывать виджет через game launch handler; сбрасывать history при rescan.

## 12.5. Storage — SD и память процесса

**Источник:** storage stats worker (`statvfs`) и только реальные доступные runtime memory metrics; catalogue counts по catalogue revision.  
**Конфигурация:** free/used; installed game/NRO counts; process memory if supported.  
**Refresh:** storage worker cadence; generation-aware.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | свободное место SD в GB или SD unavailable |
| 2×1 | free / total + небольшой capacity bar |
| 3×1 | free, used, total с progress bar |
| 2×2 | free/used/total + installed games + NRO count |
| 3×2 | SD capacity, installed game count, NRO count, process memory/limit если доступны |
| 2×3 | вертикальный storage detail: free/used/total, bar, game/NRO counts, process memory state |

**Действия:** A открывает Storage Diagnostics; destructive clear cache — только через отдельное подтверждение в Settings.  
**Не должно:** вызывать statvfs в render loop; показывать старое значение как live; переводить unavailable в 0 GB; использовать total bytes с overflow; публиковать результат старого SD generation.

## 12.6. Calendar — календарь и дневные заметки

**Источник:** local time snapshot + Calendar Notes store.  
**Конфигурация:** Today / Agenda / Month; date/time visibility; week starts Monday.  
**Refresh:** frame snapshot для локальной даты; заметки по store revision.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | число месяца + короткое имя месяца |
| 2×1 | сегодня: число, месяц, день недели |
| 3×1 | дата + день недели + текущее время |
| 2×2 | Today card: дата, weekday, note indicator / короткая заметка |
| 3×2 | компактный месяц с weekday headings, выделением текущего дня и отметками заметок |
| 2×3 | вертикальный month/agenda view, последние/ближайшие заметки и переход к Today |

**Действия:** A/tap на сегодняшней дате открывает note editor; B отменяет редактирование; save проходит через atomic save job.  
**Не должно:** сохранять непроверенный UTF-8; терять старую заметку при сбое; менять дату из-за неверного timezone assumption; выполнять mktime/file IO многократно внутри рендера.

## 12.7. Favorites — избранное

**Источник:** favorites store + catalogue snapshot.  
**Конфигурация:** Games/Homebrew/All; limit 2/3/4/6; sort.  
**Refresh:** favorites/catalogue revisions.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | один главный favorite с иконкой/названием; Empty state — Add favorite |
| 2×1 | два favorite |
| 3×1 | три компактные карточки |
| 2×2 | до четырёх плиток |
| 3×2 | до шести карточек |
| 2×3 | вертикальный список до шести с достаточно длинным названием |

**Действия:** A открывает выбранный элемент; launch подтверждается Launch Orchestrator; отдельная кнопка убирает из избранного.  
**Не должно:** смешивать Game/NRO launch logic; терять favorite при rename; показывать удалённый title как установленный без пометки; копировать весь каталог каждый кадр.

## 12.8. Game Library — сводка библиотеки

**Источник:** installed catalogue snapshot.  
**Конфигурация:** recent/alphabetical, games only, item count.  
**Refresh:** catalogue revision.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | количество установленных игр либо статус каталога |
| 2×1 | количество игр + последняя добавленная/запущенная запись, если достоверно |
| 3×1 | total games + последние две позиции |
| 2×2 | recent 4 либо category overview |
| 3×2 | до 6 последних/алфавитных игр |
| 2×3 | вертикальный recent list с version badge по доступности |

**Действия:** A открывает Library с filter Games.  
**Не должно:** сканировать SD из виджета; включать NRO в installed game count; показывать online compatibility; показывать 0 games, пока каталог Loading.

## 12.9. Quick Settings — быстрые переключатели

**Источник:** подтверждённый system snapshot и bounded action queue.  
**Конфигурация:** показываемые supported controls, порядок, compact layout.  
**Refresh:** event/worker updates, не прямой service refresh из draw.

Предлагаемые контролы — только если конкретная платформа предоставляет API:
- Wi-Fi / radio state;
- Bluetooth state;
- brightness;
- volume;
- airplane/radio mode, если есть безопасный API;
- другие реально доступные системные команды.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | один выбранный быстрый toggle |
| 2×1 | два наиболее используемых toggles |
| 3×1 | до трёх действий с явным ON/OFF/Unavailable |
| 2×2 | сетка 2×2, до четырёх controls |
| 3×2 | до шести controls с action result state |
| 2×3 | вертикальный список до шести, удобный для touch |

**Действия:** tap/A отправляет command ID; элемент показывает Pending; после read-back получает Confirmed/Rejected.  
**Не должно:** менять UI label на ON до read-back; отправлять повторные команды каждую frame; показывать slider, если API не поддерживает запись; вызывать power action из скрытого hitbox.

## 12.10. Network Status — состояние локальной сети

**Источник:** NIFM/SetSys snapshot и явно отдельный bounded reachability probe, если он реализован.  
**Назначение:** локальное подключение и доступность сети, НЕ игровое presence и НЕ онлайн-игроки.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | Wi-Fi/radio state: Connected / Disconnected / Unknown |
| 2×1 | connected state + SSID, если доступен |
| 3×1 | SSID + signal/link + internet reachability, если реально проверялась |
| 2×2 | Wi-Fi state, SSID, IP, gateway/reachability по возможностям |
| 3×2 | local network overview, IP, DNS, signal, last check, error |
| 2×3 | вертикальная диагностика: radio → connection → IP → internet probe → timestamp |

**Действия:** A открывает Network Diagnostics. Refresh — coalesced.  
**Не должно:** показывать online players, matchmaking, friends, совместимость игры; утверждать, что интернет работает, только потому что Wi-Fi connected; показывать internet failure как ошибку Wi-Fi, если радио подключено.

## 12.11. Controller Status — подключённые контроллеры

**Источник:** существующий HID poller.  
**Конфигурация:** player slots; compact/details; battery-capable only.  
**Refresh:** HID cadence; session invalidation после sleep/wake.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | краткий connected count или Handheld mode |
| 2×1 | player 1 style + handheld/docked context |
| 3×1 | до трёх connected controller summaries |
| 2×2 | player slots 1–4, style icon, battery state если поддерживается |
| 3×2 | до девяти bounded controller/player entries и handheld context |
| 2×3 | вертикальный список connected devices, battery/charging capabilities |

**Действия:** A открывает Pads applet либо Controller Diagnostics; не запускать системный pairing, если API не поддерживает.  
**Не должно:** приписывать батарею wired controller; считать неактивный player slot подключённым; показывать фальшивый battery percentage.

## 12.12. Playtime — игровая статистика

**Источник:** PDM/NS play statistics + launch history; разные источники отображаются отдельно.  
**Конфигурация:** Last played / Most played / Selected title; item count.  
**Refresh:** on-demand для выбранной игры, bounded background query.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | время игры последнего подтверждённого title либо NOT QUERIED |
| 2×1 | последний title + total playtime |
| 3×1 | last title, playtime, last played date |
| 2×2 | top/recent 4 titles с достоверной статистикой |
| 3×2 | до 6 titles, playtime и last played |
| 2×3 | вертикальный рейтинг до 6 игр |

**Действия:** A открывает Playtime detail; refresh stats ставит отдельный query command.  
**Не должно:** считать Unknown равным 0 часов; строить «за день» из несуществующей статистики; приравнивать длительность launcher session к игровой статистике, если системный источник недоступен.

## 12.13. Notes — быстрые заметки

**Источник:** отдельный local Notes store со stable IDs; Calendar Notes остаётся отдельной сущностью.  
**Конфигурация:** pinned/recent, сортировка, item count.  
**Persistence:** атомарная запись, backup, UTF-8 validation, limits.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | одна pinned/recent заметка или Add note |
| 2×1 | заголовок + preview одной заметки |
| 3×1 | две заметки в компактном horizontal layout |
| 2×2 | до четырёх заметок / notes overview |
| 3×2 | до шести кратких заметок с датой изменения |
| 2×3 | вертикальный список, title + preview |

**Действия:** A открывает note; Add/Edit вызывает системную клавиатуру; Save подтверждается после commit.  
**Не должно:** терять заметку при отмене клавиатуры; перезаписывать две заметки по одному index; показывать «Saved» до commit.

## 12.14. Profile — активный пользователь

**Источник:** real Horizon account/user provider; HOME selection если доступна.  
**Конфигурация:** active profile; show nickname/avatar/playtime summary.  
**Ограничения:** Standalone read-only. HOME selector только по capability.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | avatar/icon + short nickname либо PROFILE UNKNOWN |
| 2×1 | nickname + active status |
| 3×1 | avatar, nickname, user capability/read-only state |
| 2×2 | profile details, active user, selected state |
| 3×2 | расширенная карточка профиля с достоверными локальными summary |
| 2×3 | вертикальная profile card, avatar, nickname, user ID only if policy permits |

**Действия:** A открывает profile selector только в HOME mode с capability; Standalone открывает read-only info.  
**Не должно:** создавать выдуманный profile; читать приватные данные без нужды; показывать selector в Standalone; выводить полные sensitive identifiers.

## 12.15. Screenshot Gallery — скриншоты

**Источник:** официальный Album applet/API, если разрешён конкретным runtime.  
**Конфигурация:** recent / albums / selected category, если данные реально доступны.  
**Важно:** не обходить закрытые внутренние каталоги Nintendo Album.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | последнее превью либо Open Album |
| 2×1 | последняя миниатюра + дата |
| 3×1 | до трёх последних preview, если API выдаёт их |
| 2×2 | до четырёх thumbnail |
| 3×2 | до шести thumbnail с датой |
| 2×3 | вертикальная подборка последних снимков |

**Действия:** A открывает Album; select thumbnail открывает системный viewer только при поддержке.  
**Не должно:** сканировать приватный album storage; декодировать большие изображения в render loop; рисовать «0 screenshots», если API отсутствует.

## 12.16. Downloads & Transfers — операции, принадлежащие DeskNX

**Источник:** внутренний Task Registry: artwork download, package download, file transfer, если такая функция будет реализована.  
**Важно:** показывать только задачи, которые DeskNX действительно контролирует или может запросить.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | число активных задач или No active tasks |
| 2×1 | текущая задача + Pending/Running |
| 3×1 | текущая задача + реальный progress / indeterminate |
| 2×2 | до четырёх задач, state и progress |
| 3×2 | до шести задач с size/time estimate только если вычислим |
| 2×3 | вертикальный task list с Cancel/Retry |

**Действия:** Cancel / Retry через task ID и подтверждённый result.  
**Не должно:** показывать фальшивый процент; изображать системную загрузку, которую DeskNX не видит; бесконечно увеличивать ETA.

## 12.17. Update Center — обновления Transwitch

**Источник:** подписанный release manifest/официальный release metadata, если принято отдельное решение о включении.  
**Первый этап:** только информация об обновлении самого DeskNX. Не обновляет игры или firmware автоматически.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | установленная версия / Update available |
| 2×1 | installed vs latest version + status |
| 3×1 | version + channel + release date |
| 2×2 | release summary + verified package status |
| 3×2 | change summary, version, checksum verification, package size |
| 2×3 | вертикальные release details, download/apply state если поддерживается |

**Действия:** Check update; Download; Verify; Install/Restart — только если поддерживается официальным атомарным updater.  
**Не должно:** устанавливать невалидный пакет; делать silent update; путать firmware update и DeskNX update; выдавать не подписанный manifest за доверенный.

## 12.18. Music — локальное аудио

**Источник:** отдельный audio engine с документированным audio focus, поддерживаемыми форматами и ownership. Реализация только после отдельного технического этапа.  
**Конфигурация:** local library, playback mode, volume only if supported.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | play/pause + title |
| 2×1 | track + play state |
| 3×1 | track + artist + controls |
| 2×2 | album artwork + track + controls |
| 3×2 | compact player + queue summary |
| 2×3 | vertical player, artwork, track, controls, queue |

**Действия:** Play/Pause/Next/Previous, queue actions.  
**Не должно:** заявлять воспроизведение без decoder/audio session; конфликтовать с игрой; терять audio focus при suspend/resume; декодировать audio на UI thread. До подтверждения audio engine виджет не отображается в production catalog.

## 12.19. System Alerts — системные события

**Источник:** внутренний event bus + telemetry/storage/backend.  
**Конфигурация:** severity filter, dismiss policy, count limit.

| Размер | Обязательное содержимое |
|---|---|
| 1×1 | count of active alerts или highest severity |
| 2×1 | последняя важная alert + severity |
| 3×1 | до двух alerts, короткие строки |
| 2×2 | до четырёх alert summaries |
| 3×2 | до шести alerts с timestamp |
| 2×3 | вертикальный list с severity, time и action |

**Действия:** Open related diagnostics; Dismiss; Retry only when alert exposes a safe retry.  
**Не должно:** генерировать дубликаты каждый кадр; скрывать critical fault массовым dismiss; бесконечно хранить неограниченные alerts; показывать уведомление как успешное исправление.

---

# 13. Полное удаление Nextendo

## 13.1. Решение

Nextendo удаляется из Transwitch как внешняя зависимость и как продуктовая функция. Никакие новые функции не должны зависеть от Nextendo API, серверов, аккаунтов или форматов ответов.

Внешнее подтверждение закрытия: issue Lichii #3349, открытый 10 декабря 2026 года, прямо описывает объявленное закрытие Nextendo servers и отказ maintainers брать замену в этот проект:  
https://github.com/zortos293/Lichii/issues/3349

Сообщения сообщества от 12 декабря 2026 также сообщали об остановке серверов и удалении исходной GitHub organization, но эти сообщения не являются официальным status API. Поэтому продуктовая политика простая: не проверять доступность Nextendo и не сохранять его как fallback.

## 13.2. Удаляемые функции

- Nextendo widget.
- Nextendo presence feed.
- Per-title online player count.
- Popular games ranking.
- Nextendo signed game compatibility catalog.
- Accepted/recommended online version status.
- Nextendo client ID setting.
- Header online indicator.
- Library detail online count/compatibility.
- Nextendo refresh controls, error messages and status strings.
- Nextendo-specific retry/backoff UI.
- Friends/OAuth integration proposal, пока независимый легальный и технически поддерживаемый provider не определён.
- Nextendo-specific logs and diagnostics.
- Related network worker and caches.

## 13.3. Исходный код и зависимости — inventory before deletion

Провести поиск по всему repository, generated source, scripts, tests, Makefiles и docs по:
- `nextendo`
- `Nextendo`
- `nextendoClientId`
- `nextendoThread`
- `PresenceFeed`
- `GameCatalog`
- `nextendo-game-catalog`
- `nextendo_catalog`
- `nextendo_players`
- related endpoint strings / public keys / refresh settings / diagnostics.

Ожидаемые зоны проверки:
- `source/main.cpp`;
- `include/desknx/NextendoPlayers.hpp`;
- `include/desknx/NextendoGameCatalog.hpp`;
- `source/NextendoPlayers.cpp`;
- `source/NextendoGameCatalog.cpp`;
- any other provider/client files discovered by search;
- `include/desknx/Model.hpp`;
- `include/desknx/WidgetConfig.hpp`;
- widget renderers / catalogue registry;
- CI build files and Makefiles;
- tests;
- docs and feature inventory;
- runtime diagnostics and package manifests.

Не удалять файл только по имени: сначала проверить, не содержит ли он независимую общую функциональность.

## 13.4. Model and persisted layout migration

В текущем layout type code `X` и legacy `P` означают Nextendo. При удалении:
- `X` и `P` перестают создавать активный Nextendo widget;
- старый layout parser не должен падать;
- не менять numeric values других persistent enum values молча;
- неизвестный/retired code сохраняется как raw type code;
- migrated tile получает нейтральное состояние `REMOVED COMPONENT`, а не пустую карточку с фальшивым Network Status;
- пользователь может явно Remove tile или Replace with Network Status;
- geometry/workspace order других плиток сохраняются;
- миграция идемпотентна.

**Запрещено:** автоматически заменять Nextendo на Network Status без согласия, потому что это другие данные и другая функция.

## 13.5. Settings/data cleanup

- Убрать `nextendo_client_id` load/save/UI.
- Убрать Nextendo-specific refresh interval.
- Удалить только конкретные owned cache files: `nextendo-game-catalog.json`, temp, backup и связанные строго идентифицированные Nextendo artifacts.
- Не удалять весь cache directory.
- Перед удалением owned cache сделать migration backup или обеспечить явный one-time cleanup log, если данные действительно disposable.
- Не записывать API identifiers/tokens в logs.
- Очистка выполняется один раз, с migration marker и проверкой exact path prefix.

## 13.6. Backend cleanup

- удалить Nextendo thread/feed/client;
- убрать network polling и periodic refresh;
- убрать Nextendo network status atomics;
- убрать Nextendo locks, если после удаления они не нужны другим доменам;
- убрать signed catalog parser/keys только если они исключительно Nextendo-specific;
- проверить, что системный Network Status widget остаётся на NIFM provider и не использует удалённые классы;
- проверить, что SteamGridDB artwork service остаётся независимым.

## 13.7. UI cleanup

- убрать Nextendo badge из header;
- убрать online counts из Library detail;
- убрать compatibility badges / online ranking screen;
- убрать настройки и тексты;
- убрать empty Nextendo card из widget picker;
- убрать onboarding hint / errors / retries;
- высвободившееся место header перераспределить в пользу clock/profile/status, не создавать декоративную пустоту.

## 13.8. Удаление документации и тестов

- Обновить FEATURES, UX guidelines, widget catalog, implementation roadmap, settings documentation, diagnostics docs.
- Удалить tests, проверяющие live Nextendo behavior, после удаления production feature.
- Оставить migration tests для legacy X/P layout records.
- Не удалять исторические audit records, необходимые для объяснения старых файлов, но пометить как historical/retired.
- Release notes должны прямо сообщить об удалении Nextendo.

## 13.9. Exit criteria

- `rg -i nextendo` не находит production references, кроме migration compatibility, historical docs и explicit retirement test.
- Нет Nextendo thread, API request, secret/config field или network polling.
- Old layout with X/P loads without crash and without creating active widget.
- No Nextendo data in new settings serialization.
- Standalone NRO and HOME build pass.
- Widget catalog contains no Nextendo / Friends placeholder.
- Network Status works independently from external game services.

---

# 14. Persistence and schema migration

## 14.1. Persistent domains

Обязательно инвентаризировать и версионировать:
- app settings;
- layout/workspaces;
- active workspace marker;
- launch history;
- favorites;
- calendar notes;
- new Notes;
- game name overrides;
- artwork metadata/cache;
- icon cache manifests;
- widget configs;
- app update metadata;
- diagnostics settings.

## 14.2. Stable workspace identity

Индекс рабочего стола не является долгосрочной identity. Ввести stable workspace ID. Migration сохраняет:
- старый порядок;
- старые имена;
- background path/fit;
- tile positions/sizes;
- widget configs;
- favorites;
- active workspace mapping.

## 14.3. Unknown future data

Неизвестный widget type или optional field:
- сохраняется;
- не исполняется;
- отображается безопасным fallback;
- не превращается в другой тип;
- не удаляется при следующем save.

## 14.4. Corruption / recovery

Проверить:
- primary valid / backup valid;
- primary truncated / backup valid;
- primary invalid / backup invalid;
- temp exists after crash;
- rename fail;
- flush fail;
- SD removal before write / during write / before publish;
- new version reading future schema;
- repeated migration.

Recovery не должен бесконечно повторять один и тот же плохой файл и не должен автоматически заменять его пустым.

---

# 15. Artwork, font, assets and media

## 15.1. Artwork precedence

Предлагаемый приоритет:
1. per-title user override;
2. selected icon/cover pack override;
3. validated cached artwork;
4. NACP icon for Game;
5. file-derived icon/title for Homebrew;
6. built-in generic icon.

Artwork sources are independent from game online presence. No Nextendo data.

## 15.2. Artwork pipeline

- bounded file size and image dimensions;
- validate extension and actual decoded format;
- decode in background worker;
- texture upload in renderer thread;
- no unbounded image cache;
- no repeated decode on every frame;
- stale SD generation result discarded;
- previous artwork retained until new asset is fully validated.

## 15.3. Font pipeline

- SFNT/TTC validation;
- file size cap;
- async load;
- open trial font before activating;
- progressive size prewarm;
- max textures per frame;
- Cyrillic fixtures;
- retain old font on failure.

## 15.4. Media picker

Поддерживает Wallpaper, Font, Icon Pack, Workspace Background, Game Icon. В каждый момент picker знает target. B отменяет, A подтверждает. Invalid file disabled with reason. Directory navigation cannot escape allowed root. No symlink/path traversal.

---

# 16. Performance, memory and reliability budgets

## 16.1. Frame pacing

Целевой логический кадр — 16.67 ms при 60 Hz. Acceptance targets:
- P95 frame time ≤ 16.67 ms в штатной навигации;
- P99 frame time не должен демонстрировать повторяемых секундных зависаний;
- долгие операции не выполняются в render loop;
- spikes от texture/font upload дозируются;
- диагностические замеры включают P50/P95/P99 и slow-frame reason.

Это целевые критерии измерения, а не обещание, что текущий build уже им соответствует.

## 16.2. Memory

- bounded caches;
- eviction policy;
- maximum queue size;
- maximum image dimensions/bytes;
- maximum note count/bytes;
- no unbounded history list;
- memory pressure leads to graceful thumbnail/cache eviction, not crash.

## 16.3. Failure containment

Необязательный provider fail → его widget unavailable/error.  
Artwork service fail → built-in icon.  
SD unavailable → read-only cached UI, save pending/error.  
Network down → Network Status Offline, остальное приложение работает.  
HID unavailable → controller widget Unavailable, navigation still has fallback where possible.  
HOME backend unavailable → standalone/home UI does not pretend system applet replacement is active.

---

# 17. Security and safety

- Validate all file paths from layout, NRO metadata and UI input.
- Reject traversal, embedded NUL, malformed UTF-8 where string is persisted, excessive lengths and oversized payloads.
- Validate title IDs before constructing path or launch request.
- Separate command validation in UI and authoritative validation in backend.
- Do not persist passwords or OAuth tokens in settings/logs.
- SteamGridDB key is optional, scoped only to artwork integration, never included in diagnostic export.
- Signed update manifests require signature verification and anti-downgrade policy.
- Never download/execute arbitrary NRO from a widget action.
- Do not change qlaunch override without recoverable install/uninstall and rollback path.
- System backend must fail closed on invalid IPC version, malformed payload or stale command ID.

---

# 18. Testing and professional delivery methods

## 18.1. Requirements traceability

Каждое требование получает ID (например, UI-LIB-014, BE-STOR-008, WID-BAT-1X1). Для него указываются:
- code owner/module;
- test;
- status;
- evidence;
- target PR/release.

Не считать требование выполненным только потому, что существует похожая функция.

## 18.2. Test pyramid

### Unit / pure host tests
- state machine;
- IPC parser;
- capability mapping;
- snapshot freshness;
- UTF-8 / localization;
- widget config/schema;
- all size bounds;
- grid placement;
- stable IDs;
- persistence transaction;
- migration fixtures;
- path validation;
- queue bounds / cancellation;
- command dedupe;
- lock-order and epoch policy.

### Integration tests
- provider → snapshot → widget render model;
- UI command → backend → result;
- Library scan → catalogue publish;
- SD generation change while scan/write;
- app exit while menu alive;
- menu close after deferred launch;
- sleep/wake with surviving/dead holder;
- startup/shutdown with workers;
- old layout to new schema.

### Visual tests
- all menu screens;
- Windows 98 and SOCOMA;
- RU/EN;
- six widget sizes each;
- focus/pressed/disabled/pending/stale/error;
- long names;
- modal stack/backdrop;
- empty and maximum workspace;
- screenshot comparison at 1280×720.

### Hardware tests on Switch
- cold boot;
- SD absent / removal / reinsert;
- Wi-Fi off / connected / no internet;
- battery and Joy-Con changes;
- controller disconnect/reconnect;
- app launch and failed launch;
- HOME open/close;
- NRO launch and exit;
- sleep refusal / successful sleep / wake;
- game resume;
- memory pressure;
- maximum widget/workspace usage;
- shutdown worker joins.

## 18.3. Regression gates

PR cannot be marked ready unless:
- strict host tests pass;
- native standalone NRO builds;
- relevant HOME backend build passes, where changed;
- packaging/provenance checks pass;
- diff reviewed for thread ownership and UI input ownership;
- docs and migration updated;
- no new compiler warning hidden by weakened flags;
- manual hardware limitations are explicitly recorded.

## 18.4. Test coverage for every UI control

For each interactive element test:
- A/touch activation;
- B cancellation;
- focus traversal;
- disabled state;
- pending state;
- failure result;
- repeated activation;
- stale surface;
- missing capability;
- RU/EN label bounds.

---

# 19. Phased global roadmap

Phases can overlap only when their dependencies are explicit. Do not start a later phase by ignoring unresolved correctness work.

## Phase 0 — Baseline and traceability

- Freeze baseline commit and native target matrix.
- Inventory every screen, modal, menu, control, shortcut and provider.
- Map every UI action to one handler and one capability.
- Build requirement → code → test traceability matrix.
- Identify dead/prototype code without deleting it blindly.
- Create visual baselines for both target themes.

**Exit:** no unowned screen/control; known discrepancies are tickets.

## Phase 1 — Correctness and stability

- Fix input ownership and surface stack.
- Fix modal focus restore, stale handlers and touch parity.
- Verify 2×3 widget footprint and all six legal sizes.
- Validate catalogue scanner bounds, truncation and last-good retention.
- Validate asynchronous save coalescing and shutdown.
- Complete Storage Control Plane generation semantics.
- Add worker cancellation and lifecycle contracts.
- Fix lock order and publication race.

**Exit:** host tests and native build green; no known data loss path.

## Phase 2 — Nextendo retirement

- Inventory all references.
- Implement legacy X/P migration.
- Remove runtime client/feed/catalog/network/UI/settings.
- Remove online presence and compatibility from header/Library/widgets.
- Remove Nextendo tests except migration fixtures.
- Update docs and feature claims.
- Verify Network Status is NIFM-only.
- Perform repository-wide residual search.

**Exit:** no active Nextendo code path, no new dependency, old layouts safe.

## Phase 3 — Backend domain separation

- Extract catalogue service and worker ownership.
- Extract Launch Orchestrator and lifecycle events.
- Separate standalone/home adapters.
- Establish one backend state owner.
- Complete command contract, operation gate and failure semantics.
- Integrate host-tested BackendMachine only after production event parity.
- Do not wholesale replace existing system transitions without event mapping.
- Preserve applet holder, account UID, launch flags, argv, sleep and SD removal details.

**Exit:** every lifecycle event has mapping tests; no duplicate watchdog owner.

## Phase 4 — Persistence and SD lifecycle

- Complete generation-aware read/write for all SD workers.
- Add stable workspace IDs.
- Add versioned migration for settings/layout/widgets.
- Add deterministic recovery and backup cleanup.
- Test each transaction failure boundary.
- Add bounded cache eviction and repair.
- Implement safe removal/reinsert recovery only after every worker can quiesce.

**Exit:** old worker cannot publish into new SD generation; no valid user data lost under injected failures.

## Phase 5 — Shell, Settings and Library UX

- Header / Tools / Dock consistency.
- Library filters/search/sort/rescan/details.
- Workspace manager and edit mode.
- Settings categories and controls.
- Runtime Diagnostics read-only view.
- Full controller/touch parity.
- Capability-aware Power actions.

**Exit:** every visible action has tested handler and visible result.

## Phase 6 — Theme modules

- Migrate historical v0.1 to Windows 98.
- Separate Windows98 and SOCOMA modules.
- Move screen-specific style decisions to semantic theme tokens.
- Remove duplicated color/shape branches from main screen renderer.
- Preserve geometry and input.
- Complete RU/EN typography and visual fixtures.

**Exit:** all main screens pass both themes without navigation/hitbox regressions.

## Phase 7 — Widget runtime and existing widgets

- Finalize snapshot registry.
- Remove Nextendo widget.
- Complete Clock, Battery, System, Recent, Storage, Calendar, Favorites, Game Library, Quick Settings.
- Every widget uses copied snapshot.
- Every size has a renderer contract.
- Empty/Unknown/Stale/Error states covered.
- Persist config through versioned schema.

**Exit:** 9 retained widgets all pass six-size and state matrix.

## Phase 8 — New P0/P1 widgets

- Network Status.
- Controller Status.
- Playtime.
- Notes.
- Profile.

Provider ownership must reuse existing system services. No parallel pollers.

**Exit:** no fake data, complete tests, native build and device validation.

## Phase 9 — New P2/P3 widgets

- Screenshot Gallery through official Album route.
- Downloads & Transfers via owned Task Registry.
- Update Center for DeskNX only.
- Music after audio architecture review.
- System Alerts through event bus.

Friends stays out of scope until separate provider and legal/security review.

**Exit:** each enabled widget has all required sizes, states, commands and bounded resources.

## Phase 10 — HOME backend and system reliability

- Validate toolchain pinning.
- Validate qlaunch lifecycle on target HOS/Atmosphère.
- Test install/uninstall rollback.
- Test applet holder ownership.
- Test launch/resume/sleep/wake/SD removal.
- Test recovery chord and emergency restoration.
- Package with manifest, checksums and provenance.

**Exit:** physical Switch acceptance matrix complete, recovery demonstrated.

## Phase 11 — Release hardening

- Freeze feature set.
- Run full CI matrix and hardware matrix.
- Verify package paths/permissions/assets.
- Check settings/layout migration from older builds.
- Verify no Nextendo remnants in active code.
- Update changelog and support docs.
- Publish build with provenance and rollback instructions.

**Exit:** release candidate is reproducible and recoverable.

---

# 20. Negative requirements — как система НЕ должна себя вести

## 20.1. Backend

- Не выполнять I/O, network, statvfs, platform service calls или decoder работу в render loop.
- Не иметь двух state machines, независимо меняющих состояние HOME.
- Не трактовать AppExited как MenuClosed.
- Не считать launch request выполненным до системного подтверждения.
- Не запускать вторую игру/апплет при незавершённом первом.
- Не принимать старую command response после нового command ID.
- Не позволять stale worker менять новый snapshot.
- Не выполнять auto-remount до поддержки safe cancellation всех workers.
- Не держать mutex во время долгого I/O.
- Не игнорировать lock failure.
- Не уничтожать services/renderer, пока worker жив.

## 20.2. Persistence

- Не записывать пустую конфигурацию поверх повреждённой автоматически.
- Не удалять backup до подтверждённого commit.
- Не мигрировать неизвестный type code в произвольный новый widget.
- Не менять индекс/ID существующей сущности без migration.
- Не удалять user assets вместе с временным cache.
- Не считать отсутствие SD успешным сохранением.
- Не показывать Saved до успешного commit.

## 20.3. UI / UX

- Не показывать disabled action как активную.
- Не менять смысл кнопки без изменения action legend.
- Не дублировать hitbox одного элемента на два разных handler.
- Не оставлять focus на закрытой surface.
- Не закрывать modal непреднамеренным повторным press.
- Не позволять модальному backdrop пропускать ввод на нижний экран.
- Не перекрывать текст и status artwork.
- Не смешивать Windows 98 и SOCOMA визуальные правила.
- Не использовать анимацию вместо понятного feedback.
- Не отображать декоративные placeholders как будто это данные.
- Не добавлять ещё одну параллельную навигацию в Tools для Gallery/Settings/Pads.

## 20.4. Library / Launch

- Не отправлять виджет в title launcher.
- Не смешивать Homebrew и installed games в одной launch ветке.
- Не считать удалённую игру установленной.
- Не показывать Unknown version как latest.
- Не отображать occupied size = 0, если источник неизвестен.
- Не менять title ID при rename.
- Не терять старую cover/icon при ошибке новой.

## 20.5. Widgets

- Не показывать 0, если источник не ответил.
- Не показывать онлайн-игроков или friends.
- Не показывать Nextendo compatibility.
- Не рисовать одинаковую stretched layout для всех размеров.
- Не скрывать Stale/Error state в маленьком размере.
- Не показывать фальшивый progress.
- Не использовать один глобальный boolean для разнородных provider states.
- Не выполнять refresh из draw.
- Не создавать отдельный poller ради одного widget.
- Не сохранять config неизвестного типа как другой тип.

## 20.6. Network / Privacy

- Не считать Wi-Fi connected признаком интернет-доступности.
- Не отправлять сетевой запрос без явной причины и timeout.
- Не сохранять credentials в plaintext/logs.
- Не включать Friends/Presence без поддерживаемого, consent-based provider.
- Не использовать Nextendo как fallback или зависимость.
- Не передавать приватные данные в diagnostics export.

## 20.7. Power / HOME

- Не показывать Sleep в Standalone, если нет реального безопасного handler.
- Не считать wake всегда успешным.
- Не закрывать живой menu holder без подтверждённого stop path.
- Не определять suspended title из recent history.
- Не запускать новую оболочку поверх уже живой оболочки.
- Не оставлять систему без recovery/rollback после qlaunch install failure.

---

# 21. Риски и обязательные контрмеры

| Риск | Последствие | Контрмера | Gate |
|---|---|---|---|
| Nextendo fragments remain | runtime thread/config dead code; stale UI | full repo search + explicit retirement migration | Phase 2 |
| SD generation race | old data/file overwrites new card state | lock-held check + publish, worker token, cancellation | Phase 4 |
| Dual backend state owner | duplicated launch/close/sleep | adapter parity then one canonical state | Phase 3 |
| HOME holder still alive | two shells / process conflict | holder acknowledgement + join/stop result | Phase 10 |
| Widget fake values | misleading system state | snapshot contract + hasValue + source metadata | Phase 7/8 |
| enum/type renumbering | broken old layouts | explicit type codes + migration fixtures | Phase 2/7 |
| Theme migration | visual regressions | token contract + screenshot baselines | Phase 6 |
| Large assets / font | frame stalls / memory spike | bounded worker + renderer upload budget | Phase 5/6 |
| Controller/touch drift | inconsistent UI operation | shared command router and hitbox tests | Phase 5 |
| Release incompatibility | boot or qlaunch failure | pinned toolchain + physical recovery matrix | Phase 10/11 |

---

# 22. Acceptance criteria / Definition of Done

A feature is complete only when ALL applicable criteria pass:

1. Product requirement and behavior are documented.
2. Correct architectural owner exists.
3. Capability gating is correct.
4. UI state and error state are designed.
5. Controller and touch input share one handler.
6. RU/EN labels fit.
7. All supported sizes and states are implemented.
8. Backend is bounded, cancelable and observable.
9. Persistence is versioned and recoverable.
10. Tests cover success, failure, duplicate request and stale result.
11. Standalone and HOME behavior are clearly separated.
12. Native builds pass with strict warnings.
13. Visual fixtures pass.
14. No regression in 6×3 layout, empty cells, 12 desktops or 2×3 widget size.
15. Physical Switch acceptance is recorded for platform-dependent behavior.
16. Documentation and release notes are updated.

A PR may be merged into a development branch before physical validation only if it is explicitly marked as not release-ready and does not change qlaunch/system-critical ownership.

---

# 23. Development governance

## 23.1. PR size and scope

- One PR should solve one coherent domain.
- Large migrations are divided into preparatory contract, implementation, migration and removal.
- No direct commits to release/main without review.
- Do not stack unrelated experimental branches.
- PR description includes scope, risks, changed owners, schema impact, test evidence, rollback.

## 23.2. Required review checklist

- [ ] No filesystem/network/Horizon calls in render path.
- [ ] No worker-side SDL calls.
- [ ] No stale publication race.
- [ ] Locks acquired in documented order.
- [ ] Queue bounded and cancellable.
- [ ] Shutdown joins workers before destroying dependencies.
- [ ] All commands have IDs and result states.
- [ ] Game/NRO/Widget paths remain separate.
- [ ] Capability gate matches actual runtime.
- [ ] No fake values.
- [ ] Data migration is idempotent and recoverable.
- [ ] Controller and touch parity covered.
- [ ] RU/EN tested.
- [ ] Six widget sizes tested.
- [ ] Nextendo retirement rules respected.
- [ ] Docs and feature claims match the code.

## 23.3. Engineering status labels

- **Specified** — requirement documented.
- **Implemented** — code exists.
- **Host-tested** — unit/integration host test passes.
- **CI-built** — target workflow succeeds.
- **Hardware-verified** — tested on physical Switch with recorded environment.
- **Release-ready** — all acceptance gates pass.

Never use one status as a substitute for another.

---

# 24. Reference material and external constraints

- Current repository feature inventory: `docs/FEATURES.md`.
- Current UX implementation notes: `docs/UX_UI_GUIDELINES.md`.
- HOME replacement roadmap: `docs/HOME_REPLACEMENT_ROADMAP.md`.
- Widget configuration baseline: `include/desknx/WidgetConfig.hpp`.
- Workspace and tile model: `include/desknx/Model.hpp`.
- Theme/design implementation: `source/UiComponents.hpp`, theme modules and design-system contracts.
- Nextendo retirement context: https://github.com/zortos293/Lichii/issues/3349 (opened 10 Dec 2026; records that Nextendo announced the shutdown of its servers).

External project status pages can be stale or cached. Transwitch must not use a homepage response or an old README as proof that an external service is operational.

---

# 25. First execution backlog — priority order

1. **P0 — Create a verified baseline matrix:** main branch, standalone NRO, HOME applet, system backend, host tests, toolchain refs.
2. **P0 — Nextendo retirement:** inventory → migration tests → runtime removal → UI/settings cleanup → docs/tests cleanup.
3. **P0 — SD/storage lifecycle:** close remaining read-worker generation gaps, cancellation and lock/publication tests.
4. **P0 — Backend lifecycle:** finish event parity and prove single state owner before production state migration.
5. **P0 — Input/surface correctness:** modal owner, focus restoration, touch/controller parity.
6. **P1 — Library/workspace:** stable identity, migration, all editing operations, 2×3 regression.
7. **P1 — Settings/theme:** move v0.1 to Windows 98, preserve SOCOMA; unify settings categories and semantic components.
8. **P1 — Widget snapshot runtime:** implement all nine retained widgets as production snapshot consumers.
9. **P1 — New widgets:** Network, Controller, Playtime, Notes, Profile.
10. **P2 — Screenshot Gallery, Transfers, Update Center, Music, System Alerts.**
11. **P0 release gate — HOME hardware validation and recovery/rollback.**

Порядок приоритетов отражает зависимости, а не календарные сроки. Более поздняя функция не должна обходить незакрытый P0 ради демонстрационного результата.

---

**Итоговое правило:** Transwitch считается зрелым не тогда, когда на экране много функций, а когда каждый видимый элемент имеет реальный источник данных, однозначного владельца состояния, корректный путь успеха и отказа, безопасную персистентность, проверенный ввод, bounded execution и подтверждённую работу на целевой платформе.
