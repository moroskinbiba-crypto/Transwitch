# TRANSWITCH / DESKNX
# Глобальное продуктовое, техническое и UI/UX-ТЗ

**Версия:** 1.0  
**Дата:** 14 декабря 2026 года  
**Статус:** нормативная целевая спецификация и план реализации  
**Область:** native Nintendo Switch launcher, backend, system integration, UI/UX, widgets, persistence, release engineering  
**Базовая архитектура:** C++ / SDL2 / libnx; standalone NRO и отдельный экспериментальный HOME/qlaunch-контур  
**Основной репозиторий:** `moroskinbiba-crypto/Transwitch`

> Это целевое ТЗ, а не утверждение, что все описанные функции уже реализованы. В документе различаются существующая реализация, частичная интеграция, планируемая функция и обязательное удаление. Любая реализация должна подтверждаться кодом, тестами и проверкой на точном Git SHA. Успешная компиляция не означает, что функция работает на Nintendo Switch.

---

# 0. Назначение, область действия и правила документа

## Implementation checkpoint — 2026-12-14

- `main` HEAD is `82474ab06b3ec2821a3ff96fa4a70ad7e49ce411`; it has not received PR #96–#100 code.
- The Nextendo retirement is implemented on the stacked release-candidate line in PR #96, not yet in `main`.
- PR #97 provides a pure Horizon adapter contract; production qlaunch still owns its existing state machine.
- PR #98's current head `50fd70cba32e6fa4b890c34744ea11339d0dc988` has two exact-head build failures; PR #100 contains corrective changes and is awaiting exact-head CI.
- A green build is not physical Switch acceptance. Standalone and experimental HOME require separate hardware test gates.


## 0.1. Цель

Сформировать единый источник требований для дальнейшего развития Transwitch / DeskNX. Документ должен задавать не только внешний вид, но и полную модель поведения:

- что пользователь видит на каждом экране;
- куда ведёт каждый пункт меню;
- кто владеет фокусом и вводом;
- что делает каждая кнопка, строка, карточка, переключатель и контекстное действие;
- какие данные получает каждый виджет;
- как виджет меняет композицию при каждом из шести размеров;
- как UI выглядит при загрузке, ошибке, потере сервиса, пустых данных и устаревшем snapshot;
- как backend принимает события, валидирует команды, выполняет операции и восстанавливается после отказа;
- какие данные хранятся, как мигрируются и как восстанавливаются;
- как тестируется правильное и неправильное поведение;
- как подтверждается удаление Nextendo и безопасная миграция старых X/P плиток без потери данных пользователя.

Это ТЗ одновременно задаёт продуктовую модель (Product Requirements), архитектурный контракт (Architecture Decision / System Design), интерфейсные контракты (Interaction & Visual Design) и план поставки (Delivery Roadmap).

## 0.2. Нормативность и порядок разрешения противоречий

После технического review этот документ становится главным целевым ТЗ для новых изменений. Исторические документы не удалять: при расхождении они помечаются как исторические или уточняющие.

Порядок источников истины для фактического состояния:

1. код на актуальном точном HEAD;
2. тесты и CI, выполненные именно на этом HEAD;
3. актуальный `docs/DEVELOPMENT_PROGRESS.md`;
4. эта спецификация — целевое поведение;
5. старые handoff, roadmap и audit-документы — история или дополнительный контекст.

Если код пока расходится с ТЗ, это не повод считать код правильным. Разрыв регистрируется как работа. Если в ТЗ обнаружено противоречие с ограничением Horizon/libnx или с реальным API, сначала создаётся ADR с альтернативами, рисками и выбранным решением, после чего обновляется ТЗ.

## 0.3. Обозначения статуса

| Метка | Значение |
|---|---|
| **BASELINE** | Поведение обнаружено в текущей реализации. Это не автоматически означает hardware acceptance. |
| **PARTIAL** | Часть логики/экранов/тестов существует, но end-to-end контракт не завершён. |
| **TARGET** | Нормативное требуемое поведение. Может требовать реализации. |
| **REMOVE** | Функция/интеграция подлежит удалению. Не оставлять скрытые рабочие ветки и мёртвые UI entry points. |
| **HARDWARE GATE** | Требует проверки на физическом Switch и целевой комбинации firmware / Atmosphère / libnx. |
| **DEFERRED** | Не включать в релиз до появления реального provider/API, владельца данных и тестов. |

## 0.4. Обязательные определения

- **Game** — установленное приложение Nintendo, найденное через поддерживаемые NS/libnx API.
- **Homebrew** — NRO, найденный сканером на SD. Это не Game и не Widget.
- **Widget** — UI-компонент с собственным типом данных, snapshot, состояниями и действиями. Виджет никогда не является целью запуска Game/NRO.
- **Workspace / Desktop** — отдельный сохраняемый экран 6×3.
- **Tile** — размещённая на workspace сущность: Game, Homebrew или Widget.
- **Provider** — единственный владелец получения данных конкретной области.
- **Snapshot** — ограниченная копируемая структура данных с timestamp, revision, availability и error.
- **Command** — запрос изменить состояние. Нажатие кнопки не означает успешного выполнения.
- **Surface** — визуальный/интерактивный слой, зарегистрированный в едином SurfaceManager.
- **Owner** — единственный компонент, имеющий право менять конкретное состояние или выполнять конкретный тип I/O.

## 0.5. Правила внесения изменений

Любая новая функция оформляется в следующем порядке:

1. Определить сценарии использования, источник данных и владельца состояния.
2. Зафиксировать положительные сценарии, ошибки, отмену, повторный запуск и shutdown.
3. Определить layout/hitboxes/focus/keyboard/gamepad/touch до реализации.
4. Определить persist schema и миграцию до изменения формата.
5. Добавить unit/contract tests на чистую логику.
6. Добавить integration tests на adapter и transaction boundaries.
7. Добавить visual fixtures на обоих темах и двух языках.
8. Проверить обе темы, шесть размеров виджетов и все способы ввода, где это применимо.
9. Проверить exact-head CI.
10. Выполнить физический Switch acceptance для Horizon-зависимого поведения.

Нельзя заменять отсутствующую реализацию макетом, фиктивным числом, заглушкой, тестовым mock в production-пути или скрытой кнопкой без обработчика.

---

# 1. Продуктовая концепция и границы

## 1.1. Назначение продукта

DeskNX — нативный launcher и персонализируемое рабочее пространство Nintendo Switch. Он объединяет библиотеку игр и Homebrew, несколько рабочих столов, локальные виджеты, быстрые системные действия и настройки оформления.

Главный экран — не список приложений и не копия HOME Menu. Это постоянно доступное рабочее пространство с визуальными плитками, карточками виджетов и навигацией между desktop-профилями.

## 1.2. Основные пользовательские сценарии

1. Пользователь открывает DeskNX и сразу получает рабочий стол, не ожидая сканирования SD или сетевых запросов.
2. Пользователь выбирает установленную игру или Homebrew и запускает именно выбранную сущность.
3. Пользователь добавляет игру, Homebrew или виджет из соответствующего picker.
4. Пользователь переключает до 12 рабочих столов, не теряя их независимую раскладку.
5. Пользователь перемещает/изменяет размер плитки, не создавая пересечений и не теряя другие плитки.
6. Пользователь просматривает Library, ищет приложение, фильтрует и сортирует результаты.
7. Пользователь управляет внешним видом: одной из двух независимых тем, обоями, шрифтами, значками и отдельным accent color.
8. Пользователь открывает системные Gallery / Controller Support applets и быстрые настройки.
9. Пользователь видит честное состояние сервисов и виджетов: неизвестно, отключено, недоступно, устарело и ошибка не маскируются под ноль.
10. При ошибке SD, NS, HID, PSM, сети, файла или worker пользователь получает ограниченное и понятное поведение, а приложение не зависает и не повреждает сохранённые данные.

## 1.3. Неизменяемые границы продукта

- Это **native C++ / SDL2 NRO**, а не React, WebKit или web shell.
- Логическое разрешение интерфейса — **1280×720, 16:9**.
- Workspace — **6 столбцов × 3 строки**, максимум **12 независимых рабочих столов**.
- Законные размеры tile: **1×1, 2×1, 3×1, 2×2, 3×2, 2×3**.
- Game, Homebrew и Widget — разные типы с отдельными handlers.
- Ровно две темы: **Windows 98** и **SOCOMA**. Они не должны превращаться в вариации одной темы или смешивать визуальные языки.
- RU/EN обязательны для всех видимых надписей, подсказок, ошибок, пустых состояний и accessibility labels.
- SDL texture creation/upload и все SDL renderer operations выполняются только на renderer thread.
- Render loop не выполняет файловое, сетевое, системное, NS/PSM/HID, statvfs, image decode или блокирующее ожидание.
- Никаких параллельных графических, оконных, renderer или input engines.
- Реальные handlers и реальные touch hitboxes обязательны. Декоративная кнопка не должна выглядеть интерактивной.
- Unknown ≠ 0. Unsupported ≠ Empty. Offline ≠ Error. Stale ≠ Ready.
- Standalone NRO и HOME/qlaunch backend — отдельные runtime targets с разными возможностями.
- Компиляция HOME backend не означает, что qlaunch безопасно установлен или протестирован на Switch.

---

# 2. Системная архитектура — целевое устройство

## 2.1. Runtime targets

| Target | Назначение | Ограничения |
|---|---|---|
| Standalone `DeskNX.nro` | Основной режим: запуск из Homebrew Menu | Использует системно выбранного пользователя; не обещать возможность смены AccountUid через UI, если API её не предоставляет. |
| HOME library applet | Отдельный UI target для HOME integration | Сам по себе не является доказательством безопасного HOME replacement. |
| `projects/sSystem` qlaunch backend | Экспериментальный system-side lifecycle и app launch adapter | Изолирован от standalone release; требует точной toolchain/HOS/Atmosphère проверки, recovery path и hardware gate. |
| `projects/hbloader` / launch helpers | Поддерживаемая передача Homebrew NRO | Не путать launch NRO с launch installed title. |
| UI / domain common code | Чистые модели, валидаторы, layout и policy | Не должен вызывать libnx/SDL/FS/network напрямую, если функция предназначена для host testing. |

## 2.2. Слои

Целевая схема:

1. **Presentation** — SDL draw, focus, touch targets, screen composition, semantic components.
2. **Application / Use Cases** — команды пользователя: launch title, add tile, change workspace, save note, refresh provider.
3. **Domain** — workspace model, tile rules, lifecycle state machines, widget state contracts, validation.
4. **Ports** — интерфейсы платформенных сервисов, storage, network и launch operations.
5. **Adapters** — libnx/Horizon services, SD/fsdev, NS/AM/PSM/HID/NIFM/SPL/PDM, IPC, SteamGridDB client.
6. **Infrastructure** — bounded job queues, atomic file transactions, cache, manifest, build provenance, diagnostics.

Направление зависимостей: Presentation → Application → Domain. Adapters реализуют порты. Domain не импортирует SDL, libnx, HTTP client, файловый backend или системные handle types.

## 2.3. Владение состоянием

| Область | Единственный владелец |
|---|---|
| Активный workspace и tile placement | WorkspaceStore / WorkspaceController |
| Каталог Game/Homebrew | AppCatalogManager / catalogue service |
| Launch history | LaunchHistoryStore |
| Favorites | FavoritesStore |
| Notes | CalendarNotesStore / NotesStore |
| User selection | Account/Profile adapter; только при реальной поддержке |
| Battery/System/Controller telemetry | Один SystemTelemetry owner |
| Network connectivity | Один NetworkStatus provider |
| SD capacity / mount generation | StorageControlPlane + storage worker |
| Artwork lookup/cache | Artwork / SteamGridDB service |
| Widget data | Provider-specific owner, публикующий WidgetSnapshot |
| Focus/input owner | SurfaceManager + один input dispatcher |
| Theme identity/tokens | ThemeRegistry + активный ThemeModule |
| Renderer resources | VisualEngine / IconCache / FontRenderer на renderer thread |
| qlaunch production state | До отдельного доказанного переключения — существующий sysmodule owner |

Запрещено вводить второй owner с частично дублирующим состоянием. Например, нельзя одновременно оставить два heartbeat watchdog или два независимых network poller для одного и того же data source.

## 2.4. Диаграмма потоков данных

```mermaid
flowchart TD
    A[Horizon / libnx APIs] --> B[Platform adapters]
    C[SD / filesystem] --> D[Persistence adapters]
    E[External artwork API] --> F[Artwork service]
    B --> G[Domain providers]
    D --> G
    F --> G
    G --> H[Immutable snapshots]
    H --> I[Application state / frame snapshot]
    I --> J[Presentation / ThemeModule]
    J --> K[SDL renderer thread]
    L[Controller / Touch] --> M[Input dispatcher]
    M --> N[SurfaceManager / Focus owner]
    N --> O[Use cases]
    O --> B
    O --> D
    O --> F
```

## 2.5. Worker / renderer boundary

Worker может выполнять только свою ограниченную работу и публиковать value result. Worker не может:

- вызывать SDL draw или менять render target;
- создавать SDL_Texture / TTF texture;
- рисовать экран или менять UI focus;
- хранить указатель на Tile/Workspace, который UI может удалить;
- напрямую менять глобальные UI переменные;
- публиковать старый результат поверх нового;
- запускать бесконечный retry loop без backoff/отмены;
- владеть уничтоженным service/mutex handle.

Каждый job содержит: `jobId`, owner/revision, optional workspace/widget identity, optional SD generation, cancellation predicate, deadline/timeout policy и bounded result. Публикация результата проверяет все применимые revision/generation до обновления UI read-model.

## 2.6. Bounded execution

Для каждой очереди обязаны быть заданы:

- конечная максимальная длина;
- политика coalesce для одинаковых запросов;
- приоритеты (visible/focused > near-visible > background);
- ограничение времени на итерацию;
- timeout;
- retry/backoff;
- отмена;
- stale-result rejection;
- счётчики очереди, отказов и задержек;
- shutdown join / quiescence.

Очередь не может бесконечно накапливать запросы от частых touch/controller events или от нескольких экземпляров одного виджета.

---

# 3. Навигационная модель и управление

## 3.1. Постоянная шапка

Шапка присутствует на главном desktop и содержит строго следующие интерактивные пункты:

| Элемент | Действие | Требование |
|---|---|---|
| Gallery | Открыть системный Album applet через поддерживаемый API | При ошибке показать Gallery unavailable; не имитировать локальную галерею. |
| Settings | Открыть настройки DeskNX | Фокус попадает на текущую категорию/последний выбранный пункт. |
| Pads / Controller Support | Открыть системный Controller Support applet | Ошибка applet не должна менять workspace или терять focus state. |
| Tools overflow | Открыть Tools | Controller: L3; Touch: кнопка overflow рядом с Pads. |
| Profile | Только там, где реальный AccountUid/user selection доступен | В standalone показывать read-only системный профиль или не показывать selector. |
| Clock | Информационный локальный time snapshot | Не запускает сетевую синхронизацию. |
| Battery | Информация из telemetry snapshot | Не показывать правдоподобный default, если PSM недоступен. |

**REMOVE:** любые Nextendo online/presence pills, total online counter, популярные игры и переходы на Nextendo overlay удалить. Вместо них не ставить другую удалённую онлайн-службу автоматически.

### Шапка — состояния

- Default: нейтральные кнопки, актуальный time/profile/battery snapshot.
- Focused: отдельный outline/indicator; размер и hitbox не меняются.
- Pressed: краткая визуальная обратная связь; команда выполняется один раз.
- Disabled: понятная причина, без ложного клика.
- Loading external applet: блокировать повторный запуск, показывать progress/status.
- External applet returned: восстановить фокус на исходном header control.
- External applet failed: оставить DeskNX рабочим и показать конкретный error state.

**Не должно происходить:** шапка не должна содержать скрытых hitboxes, кнопок только для мыши или Nextendo статуса; открытие Gallery не должно одновременно запускать Tools/Settings; focus не должен оставаться на закрытом applet.

## 3.2. Глобальная карта контроллера

Все mappings контекстны, но не должны конфликтовать внутри одного активного Surface.

| Input | Основное назначение | Контекстные ограничения |
|---|---|---|
| D-Pad | Перемещение focus/selection | Не меняет данные само по себе. |
| A | Confirm / open / execute selected primary action | Для Game/NRO запускает только выбранную сущность; для Widget вызывает widget handler. |
| B | Back / close current child surface | Не закрывает приложение и не теряет unsaved data молча. |
| X | Вторичное действие экрана, например sort в Library | Надпись в UI должна соответствовать реальному действию. |
| Y | Search в Library или Add/Widget action в соответствующем контексте | Контекстный label всегда показывается рядом с footer/help. |
| L / R | Переключение Library filters или workspace page, где это задано | Не должно менять одновременно два слоя. |
| L3 | Tools | Не конфликтует с удержанием стика для перемещения selection. |
| Minus | Power menu | При открытом text input работает как input clear/back только если явно указано в экранном help. |
| R3 | Rescan Library | Запрос coalesce; не запускать параллельный scan. |
| ZL | Favorite для обычного Library detail; rename shortcut в Edit Mode, если предусмотрено текущим screen contract | Значение явно показывать в footer. |
| ZR | Artwork picker для выбранной Game в Edit Mode/detail | Не открывать для Widget/Homebrew без соответствующего provider. |
| Plus | Не назначать глобальное действие без отдельного UX review | Не должен быть случайным дублем A. |

**Нормативное правило:** в каждом модальном экране help footer является источником истины для контекстных shortcuts. Одна кнопка не может выполнять две destructive команды одновременно.

## 3.3. Touch

- Single tap по плитке: выделить.
- Double tap по Game/NRO: запустить после явного second-tap интервала; один tap не должен случайно запускать игру.
- Single tap по пустой клетке: открыть Library/Add flow.
- В Edit Mode press-and-hold: начать drag; pointer capture привязан к активному Surface.
- Swipe в списке: прокрутка списка, а не выбор/запуск.
- Swipe на dock: прокрутка страниц workspace, если доступно больше вкладок, чем отображается.
- Touch на кнопке Tools overflow: открыть Tools.
- Touch на widget: вызывает widget primary action, но никогда Game/NRO launch.
- Touch capture отменяется при потере top-surface ownership, переходе в applet, закрытии modal или смене workspace, если gesture больше невалиден.

**Не должно происходить:** короткий tap не должен превращаться в drag; drag не должен запускать игру; отпускание пальца за пределами элемента не подтверждает destructive action; исчезнувший modal не может продолжать владеть pointer capture.

## 3.4. Клавиатура и fallback

Если физическая клавиатура или внешний input source подключён, он использует ту же action map. Не создавать отдельную навигационную модель, расходящуюся с controller/touch. При потере input focus очистить repeat/held-button state; зажатая до потери фокуса кнопка не должна повторно срабатывать после возврата.

## 3.5. Focus и surface ownership

- Единственный owner — SurfaceManager.
- Поверхности регистрируются back-to-front в порядке отрисовки.
- Последняя видимая input-owning surface получает keyboard/controller/touch focus.
- Child modal всегда выше parent modal.
- Закрытие child возвращает focus на parent, сохраняя его selected item.
- Закрытие всех modal возвращает focus на ранее выбранную плитку/workspace.
- Любой modal имеет явный back/close route.
- Modal с unsaved editor state сначала показывает Save / Discard / Cancel.

---

# 4. Информационная архитектура и все экраны

## 4.1. Главное меню — Workspace Home

### Композиция

- Верхняя шапка — навигация и компактная системная информация.
- Центральная область — 6×3 workspace grid.
- Нижний dock — вкладки рабочих столов, add, picker и edit actions.
- Нижняя contextual bar — состояние выбранного элемента и контекстные подсказки.
- Modal scrim — единый ModalLayer; blur не обязателен и не должен требовать framebuffer readback.

### Плитки Game / Homebrew

Game:
- использует NACP/кэшированную обложку/выбранный пользовательский artwork;
- отображает название через читаемый градиент/overlay;
- имеет distinct installed version/update status, если источник доступен;
- A запускает только выбранную Game;
- details показывает Title ID, installed version, occupied size, playtime/last launch, availability.

Homebrew:
- использует NRO icon/metadata cache или честный fallback;
- показывает, что это Homebrew/NRO, не маскирует его под Game;
- A запускает через поддерживаемую цепочку NRO;
- перед запуском повторно валидируется путь и существование файла;
- при отсутствующей SD не пытается использовать старый путь.

Для обоих:
- artwork fit Cover/Contain/Stretch по настройкам workspace;
- видимая title overlay не должна закрывать важные части обложки;
- фокус — отдельная рамка/rail, не заливка всей плитки;
- названия обрезаются по UTF-8 code point, не разрезая байтовую последовательность.

### Пустая клетка

- Отображает понятное действие «Добавить».
- A / touch открывает Library с контекстом добавления.
- Если текущая клетка не может вместить выбранный объект, UI предлагает допустимые позиции/размеры.
- Пустая клетка не является фиктивной плиткой и не сохраняется как приложение.

### Не должно происходить

- пустые клетки не заполняются автоматически случайными приложениями;
- разные workspace не делят один изменяемый layout buffer;
- tile не может выходить за grid bounds;
- две плитки не могут пересекаться;
- удалённый или скрытый Homebrew не должен оставаться launchable из stale cache без проверки;
- widget не должен попадать в Game/NRO launch path.

## 4.2. Workspace dock

Dock содержит вкладки доступных рабочих столов, Add Workspace, Workspace Picker, Workspace Menu и Edit Mode. Точные hitboxes берутся из WorkspaceDockLayout, а не копируются в нескольких handlers.

Поведение:

- Выбор tab переключает workspace; layout и active selection предыдущего рабочего стола сохраняются.
- Повторный double-tap активной вкладки открывает Rename.
- Add создаёт новый workspace до лимита 12.
- Достижение лимита блокирует Add с понятным сообщением.
- Workspace Picker показывает все desktop и позволяет перейти к любому.
- Workspace Menu открывает actions.
- Edit Mode включает move/resize/remove.
- При переключении workspace drag transaction завершается только по явной поддерживаемой операции; иначе отменяется и исходное положение сохраняется.

Не должно происходить: tab не должен менять workspace до подтверждения drag; Add не должен создавать 13-й desktop; dock action не должен одновременно обрабатывать tap по плитке.

## 4.3. Tools — overflow menu

Открывается L3 или touch overflow. Экран Tools — сетка карточек; каждая карточка имеет icon badge, title, subtitle, focus/disabled state и один handler.

| Карточка | Открывает | Действие |
|---|---|---|
| Library | Library surface | Игры, Homebrew и доступные системные виджеты |
| Recent | Recent surface | Последние реальные запуски |
| Power | Power surface | Только поддерживаемые power actions |
| Arrange Mode | Включает Edit Mode | Перемещение, resize и удаление плиток |
| Widgets | Widget picker | Добавление виджетов, затем конфигурация |
| Quick Settings | Quick Settings surface | Локальные системные переключатели |
| Favorites | Favorites surface | Сохранённые приложения |
| Diagnostics | Runtime Diagnostics | Состояние системы/worker/cache без секретов |

**REMOVE:** Nextendo нельзя оставлять отдельной карточкой, подменю, status counter или overlay entry. Список карточек не должен содержать disabled-пустышек.

Навигация:
- Up/Down/Left/Right — focus.
- A/touch — открыть.
- B — закрыть и вернуть focus.
- Закрытие child возвращает focus к той же карточке Tools.

Не должно происходить: карточка не должна только визуально открываться; неиспользуемое пространство не должно захватывать клики; инструмент не должен открываться дважды при одном input event.

## 4.4. Library — библиотека приложений

### Структура

- Artwork-first grid 3×3 карточек.
- Правая или адаптивная detail panel выбранной записи.
- Toolbar с search, filters, sort и rescan.
- Индикатор состояния каталога: Loading / Partial / Complete / Stale / Error.
- Pagination/scroll с фиксированным selected item.

### Фильтры

- All
- Games
- Homebrew
- Widgets — только в специализированном widget picker; обычное добавление Game/Homebrew по умолчанию не должно смешивать эти типы.

При смене фильтра:
- selected item сбрасывается на первый доступный элемент, если прежний отсутствует;
- scroll offset пересчитывается;
- query остаётся активным, если это ожидаемое поведение и ясно показано;
- результаты и счётчик обновляются на одном snapshot revision.

### Сортировка

- Name
- Recent
- Size — только когда размер известен; неизвестные значения располагаются в отдельной стабильной группе, не трактуются как 0.

### Поиск

- Y открывает Search input.
- Minus очищает query, не запускает rescan.
- Search работает по title, локальному custom name и разрешённым metadata fields.
- Search не делает файловый обход или сетевой запрос на каждый символ.
- Escape/B отменяет редактирование; A подтверждает query.
- Пустой результат отличается от ещё не загруженного результата.

### Карточка

Game: cover/icon, title, installed version и подтверждённый update state.  
Homebrew: icon, title, NRO label.  
Unsupported legacy widget: предупреждающий placeholder без запуска.

### Detail panel Game

Поля:
- Title;
- Title ID;
- installed DisplayVersion;
- installed occupied size;
- update status только если API явно вернул его;
- playtime, launch count, last played — при доступности PDM/history;
- artwork source;
- favorite state.

Actions:
- Launch;
- Add to workspace / Add another copy — с проверкой допустимой позиции;
- Favorite / Remove favorite;
- Rename;
- Choose artwork / reset artwork;
- Open detail / metadata view.

ZL: Favorite (обычный detail context).  
ZR: Choose artwork (если выбран Game и artwork provider доступен).  
В Edit Mode shortcuts могут переназначаться на Rename/Artwork только при явном footer hint.

### Detail panel Homebrew

Поля:
- NRO path (с ограничением длины);
- file size/mtime, если доступны;
- cached metadata title;
- icon availability;
- scan freshness.

Actions:
- Launch NRO;
- Add to workspace;
- Rename display name;
- Remove from workspace (не удаляет файл);
- Rescan file/refresh metadata.

Не должно происходить:
- удаление NRO-файла через action «Remove from desktop»;
- выдача installed version/Title ID для NRO без реального источника;
- представление failed NS query как «игра отсутствует»;
- представление unknown size как 0 bytes;
- блокировка Library на время scan;
- потеря предыдущего last-good catalogue при неполном scan.

## 4.5. Recent

Recent показывает только реально зафиксированные запуски, с типом Game/Homebrew, названием и временем. История имеет ограничение размера и персистентную запись.

- A запускает выбранную сущность после повторной валидации.
- X открывает контекстные действия.
- Clear History требует confirmation.
- Удалённая/недоступная игра не удаляет запись молча; отображается Not installed/Unavailable.
- Время форматируется локально и безопасно, без повторного вызова localtime из каждого tile draw.

Не должно происходить: пустая история не содержит mock «Recent Game»; повторный launch не создаёт дубли из одного события; неудачный launch не считается успешным запуском.

## 4.6. Favorites

Favorites показывает явно добавленные пользователем Game/Homebrew entries. Порядок стабильный и сохраняется.

- A запускает выбранную запись.
- X открывает действия.
- Remove favorite удаляет только связь избранного, не приложение и не плитку рабочего стола.
- Missing title остаётся как unavailable entry с явным действием Remove.
- В widget Favorites используется тот же FavoritesStore, а не отдельный список.

Не должно происходить: «пусто» не означает «сервис недоступен»; перезапись favorites не должна терять unknown future records.

## 4.7. Widget Picker / Add Widgets

### Экран

- Каталог доступных типов виджетов, сгруппированный по System / Workspace / Library / Personal / Optional.
- Карточка показывает icon, название, краткое назначение, минимальный рекомендуемый размер, готовность provider и ограничения.
- Unsupported или DEFERRED типы не показываются как доступные production widgets.
- Тип, который требует setup, отображается как Setup Required только если сценарий setup действительно существует.

### Добавление

1. Выбрать тип.
2. Выбрать допустимый размер.
3. Получить список свободных позиций либо preview.
4. Подтвердить размещение.
5. Создать новый widget instance с уникальной стабильной identity/config.
6. Сохранить layout transaction.
7. Запустить provider demand только после commit и только если ему нужен источник.

При невозможности размещения:
- не удалять старые плитки автоматически;
- предложить другой размер или открыть Edit Mode;
- показать «нет места» и сохранить picker state.

## 4.8. Widget Editor

Editor разделяет:
- Configure;
- Resize;
- Move;
- Remove;
- Reset widget settings.

Настройки содержат только применимые конкретному типу controls: style, refresh interval, flags, item count, display mode и optional selection. Нельзя показывать настройки, которые не имеют реального handler.

- Resize использует только шесть допустимых размеров.
- Конфигурация валидируется/нормализуется перед сохранением.
- Сохранение атомарное.
- Отмена возвращает исходную конфигурацию.
- Remove требует подтверждения, если пользователь может потерять заметку/локальное содержимое, принадлежащее именно экземпляру виджета.
- Provider shared между несколькими widgets; удаление одного tile не останавливает shared provider, если он ещё нужен другому потребителю.

## 4.9. Arrange / Edit Mode

В Edit Mode пользователь может:
- выбрать Game/Homebrew/Widget tile;
- переместить tile внутри workspace;
- переместить tile на другой workspace через picker/dock gesture;
- изменить размер;
- удалить tile из workspace;
- открыть настройки widget;
- вызвать Rename/Artwork для допустимого типа.

Алгоритм move/resize:
1. Зафиксировать immutable исходную позицию.
2. Рассчитать proposed footprint.
3. Проверить границы 6×3, размер и пересечения.
4. Показать valid/invalid preview.
5. Commit только после успешной проверки.
6. При отмене восстановить original snapshot.
7. Сохранить новую раскладку транзакционно.

Невалидная позиция визуально очевидна; A не может подтвердить её. На максимальном количестве плиток новый элемент не вытесняет старый.

Не должно происходить: tile не прыгает в произвольное место без preview; изменение размера не меняет тип; Widget нельзя превратить в Game; cross-workspace move не создаёт дубликат при сетевом/файловом сбое.

## 4.10. Workspace Menu

Текущая базовая структура меню содержит:

1. Open Workspace;
2. Move Tile to Another Workspace;
3. Customize Workspace;
4. Rename Workspace;
5. Delete Workspace;
6. Cancel.

Правила:
- Move Tile недоступен, если Edit Mode не включён или tile не выбран.
- Rename вызывает bounded text input, валидирует длину/UTF-8 и запрещённые разделители.
- Delete требует confirmation с названием workspace и количеством плиток.
- Если выбран последний workspace, Delete недоступен.
- При удалении workspace с tile пользователь должен выбрать Move tiles to another workspace / Remove tiles from workspace / Cancel; файл Game/NRO и данные Widget не удаляются молча.
- Open Workspace возвращает focus на прежнюю selected position, если она валидна.

## 4.11. Workspace Appearance

Пункты:
1. Desktop Background — открыть Media Picker.
2. Background Fit — Cover / Contain / Stretch.
3. Game Artwork Fit — Cover / Contain / Stretch.
4. Title Overlay Opacity — bounded range 0..255.
5. Workspace Accent Color — Auto / palette.
6. Reset Desktop Style — отдельное подтверждение.
7. Done.

Изменения preview не должны повреждать сохранённое значение. В случае отмены настройки откатываются. Reset влияет только на локальный workspace appearance, не меняет global wallpaper/theme/font/layout.

## 4.12. Settings — глобальные настройки

Четыре категории:

### A. Appearance

| Setting | Назначение / поведение |
|---|---|
| Global Wallpaper | Выбрать поддерживаемое локальное изображение или System Default. |
| Custom Font | Выбрать валидированный файл шрифта, fallback на встроенный шрифт. |
| Icon Pack | Built-in или валидированный пользовательский pack. |
| Theme | Только Windows 98 или SOCOMA. Темы не должны смешивать токены и не должны менять layout/input semantics. |
| Accent Colour | Auto (default theme accent) или отдельный цвет палитры. Accent не равен theme. |
| Header Style | Значение разрешается активной темой; в Windows 98 — classic chrome, в SOCOMA — технический rail. |
| Dock Style | Classic taskbar / segmented dock из theme contract. |
| Surface Opacity | Только если поддерживает активная тема. В Windows 98 неприменимое значение должно быть Disabled/Fixed, а не скрытое фиктивное значение. |
| Selection Effect | Outline/rail/ring/corners согласно доступным renderer capabilities. |
| Motion Mode | Full / Reduced / Low Power; отключение motion не отключает focus state. |

SteamGridDB API Key в нынешнем коде — отдельная строка Library & Artwork; ключ локальный и не должен попадать в logs, screenshots/diagnostics или exports.

### B. Workspaces

| Setting | Назначение / поведение |
|---|---|
| Current Workspace | Информативная строка с именем активного desktop и переходом в его меню. |
| Add Widget | Открывает Widget Picker. |
| Workspace Management | Открывает Workspace Menu / Picker. |
| Arrange Mode | Toggle Edit Mode. |

### C. Library & Artwork

| Setting | Назначение / поведение |
|---|---|
| SteamGridDB API Key | Настройка ключа для отдельного artwork provider. Никогда не использовать для presence/game online. |
| Rescan Library | Запрос фонового scan; показывает состояние и позволяет повторить после завершения. |

### D. System

| Setting | Назначение / поведение |
|---|---|
| Language | RU / EN; применяется ко всем строкам после атомарного обновления setting. |
| Runtime Diagnostics | Открыть diagnostics surface. |
| Reset Appearance | Сбросить wallpaper/font/icon pack/theme/accent/visual effects после подтверждения. Не удалять layout, games, history, favorites и user files. |

### Общие правила Settings

- Четыре category tabs — отдельные focus targets.
- L/R переключают категории; Up/Down — пункты; Left/Right меняют carousel value, если он применим; A открывает picker/action; B закрывает Settings.
- Touch стрелки и строка должны иметь одинаковый result с controller.
- После изменения сохранять значение через async persistence. Если write не удался, показать сохранённое фактическое состояние и причину.
- Несохранённое значение не выдаётся как durable.
- Reset Appearance — destructive action, требует отдельного диалога с перечислением того, что будет и что не будет изменено.

Не должно происходить: смена темы не меняет язык или accent неожиданно; Reset Appearance не удаляет user data; unavailable font не оставляет пустой экран; невидимая настройка не меняет внутреннее состояние.

## 4.13. Quick Settings

Строки:
1. Sound Output;
2. Airplane Mode;
3. Wi-Fi;
4. Bluetooth;
5. Screen Brightness.

Поведение:
- При открытии запросить один provider snapshot, не читать сервис в draw.
- A по строке отправляет команду.
- Строка переходит в Pending; UI блокирует повторные несовместимые команды до результата.
- Provider подтверждает результат read-back; только после этого состояние становится Confirmed.
- Rejected/Timeout возвращает реальное прежнее значение и показывает error.
- Если API недоступен, строка Disabled с причиной.
- Brightness: Left/Right изменяют bounded значение; slider обновляется вместе с confirmed state.
- В docked mode Bluetooth может быть системно удержан включённым для controller continuity; пользователь видит Disabled/Managed by system, а не ложное состояние выключения.
- Если Wi-Fi включён, это не доказывает наличие Internet. Network Status widget различает radio/link/internet reachability.
- Sound output не должен изображать playback engine, которого нет.

Не должно происходить: UI не показывает toggle как успешно переключённый до подтверждения; повторный A не создаёт очередь из десятков запросов; отключённая системная служба не возвращает mock defaults.

## 4.14. Power Menu

Actions:
- Sleep;
- Reboot;
- Shutdown.

Каждый action имеет availability на текущем runtime. Standalone NRO не должен показывать Sleep, если реальная поддержка отсутствует. Reboot/Shutdown доступны только если текущий runtime имеет проверенный adapter.

Перед исполнением:
- Confirm dialog с конкретным action;
- Cancel по B;
- Execute по A;
- блокировка повторной команды;
- логирование только status/error code, без секретных данных.

Не должно происходить: unsupported action не показывается активным; Sleep не подменяется Reboot; ошибка запроса не закрывает launcher и не показывает «выполнено».

## 4.15. Runtime Diagnostics

Диагностика — read-only экран, кроме явного Refresh.

Разделы:
1. Runtime/build: app version, firmware, Atmosphère/libnx build identity, target.
2. Storage: SD mounted/unavailable, generation, capacity freshness, failures, last operation, cache size.
3. Catalogue: games/homebrew counts, complete/truncated/stale, last scan result, NS availability/error code.
4. Renderer: renderer profile, frame time, texture counts/bytes, upload budget, renderer-state recoveries.
5. Fonts/Artwork: cache usage, queue length, stale jobs, failures, pending decode/upload counters.
6. SystemTelemetry: battery/system/controller/network provider availability, timestamps, retry state.
7. Widget providers: type, availability, revision, update age, error count.
8. Workers/Queues: queued, in-flight, cancelled, failed, slowest duration.
9. Backend (HOME build only): state transitions, menu liveness, pending operation, last IPC/error. В standalone показать Not available, не выдумывать backend state.

**REMOVE:** любые диагностические поля Nextendo — network session status, online total, nextendo failures, nextendo refresh timestamp. Их заменяют только общие локальные network provider metrics там, где они реально существуют.

Diagnostics не показывает OAuth tokens, API keys, AccountUid в открытом виде, пароли, private payloads или персональные данные.

## 4.16. Media Picker / Artwork Picker

Media Picker:
- только валидированные image types, currently JPEG/PNG;
- bounded file list and preview;
- image decode выполняется вне render loop;
- renderer thread получает готовый decoded result и создаёт texture в пределах upload budget;
- выбор сохраняет только разрешённый path внутри DeskNX media root;
- invalid/oversized/corrupt image показывает error и сохраняет старый фон.

SteamGridDB picker — отдельный artwork flow:
- Select Game;
- Search matches;
- Choose artwork type/cover;
- Preview;
- Apply;
- Reset to local icon.
- API key хранится в локальном settings layer и не логируется.
- Network failure не удаляет локальное artwork.
- Это независимый provider; его нельзя смешивать с Nextendo.

## 4.17. Profile Picker

Только если HOME/account adapter реально поддерживает AccountUid:

- перечислить доступные console users;
- показывать nickname/avatar, active/selected marker;
- A selects user;
- B cancels;
- selection сохраняется с валидным UID;
- при отсутствии user показать понятный empty state и предложить создать профиль в системных настройках.

В standalone:
- read-only Horizon-selected profile или отсутствие selector;
- никакого фиктивного выбора локального пользователя, который launcher не может передать API.

## 4.18. External applets

Gallery и Controller Support — системные applets, а не внутренние копии. Запуск выполняется через проверенный libnx path, с busy lock и сохранением focus state. При возврате:
- проверить код результата;
- восстановить renderer baseline;
- инвалидировать stale input captures;
- перепроверить worker/service sessions;
- восстановить focus;
- не считать приложение зависшим только потому, что внешний applet был открыт.

## 4.19. Empty / Error / Recovery surfaces

Обязательные экраны/состояния:
- Empty workspace;
- Empty Library;
- No search results;
- No Favorites;
- No Recent launches;
- No widgets configured;
- SD unavailable;
- Library partial/stale;
- Service unavailable;
- Font fallback;
- Artwork unavailable;
- Unsupported legacy widget;
- Failed launch;
- Failed save with recovery path;
- Power action unavailable;
- Profile unavailable;
- Worker shutdown/recovery.

Каждый экран должен иметь одну primary recovery action и одну safe cancel/back action. Не показывать бесконечный spinner без timeout и объяснения.

---

# 5. Widget System — общий контракт

## 5.1. Цель

Каждый виджет обязан выдавать максимум полезной информации для текущего footprint и не показывать данные, которых provider не подтвердил. Размер — это отдельный composition contract, а не растянутая копия 1×1.

Поддерживаемые footprint:
- 1×1;
- 2×1;
- 3×1;
- 2×2;
- 3×2;
- 2×3.

## 5.2. Общий snapshot

Каждый provider публикует:
- `Availability`;
- `Source`;
- `ErrorCode`;
- `updatedAtMs` monotonic;
- `revision`;
- `hasValue`;
- typed value;
- для коллекций: `totalCount`, `truncated`, `emptyIsValid`.

Состояния:
- COLD;
- LOADING;
- READY;
- REFRESHING;
- STALE;
- PARTIAL;
- EMPTY;
- OFFLINE;
- UNAVAILABLE;
- SETUP_REQUIRED;
- ERROR.

Команды:
- IDLE;
- PENDING;
- CONFIRMED;
- REJECTED;
- TIMEOUT;
- DISABLED.

Условия freshness:
- нулевой timestamp не является fresh;
- future timestamp не является fresh;
- monotonic time используется для age/TTL;
- значение Ready без hasValue не отображается;
- valid empty — это Empty, не Error;
- zero value допустим только если provider подтвердил, что это реальное значение.

## 5.3. Общая визуальная иерархия

1. Primary metric / primary item.
2. Context (label, unit, source or state).
3. Secondary metrics.
4. Timestamp/age/stale marker, если важен.
5. Primary action hint, только если action реально существует.

Правила:
- 1×1 показывает одну главную ценность, без мини-дашборда.
- 2×1 — главный факт + один вторичный.
- 3×1 — один главный факт и до двух деталей.
- 2×2 — сбалансированная сводка до 4 ячеек.
- 3×2 — полноценный dashboard максимум с 6 группами.
- 2×3 — отдельная вертикальная иерархия, а не обрезанная 3×2.
- Loading сохраняет геометрию будущего content.
- Stale не маскируется цветом Ready.
- Disabled/Unavailable не рисуют активный контрол.
- Фокус — рамка/rail/glow, отдельно от fill.
- RU/EN текст обрезается по UTF-8 границам и измеренной ширине.

## 5.4. Общее поведение и ограничения

- Один provider обслуживает все tiles одного domain.
- Один refresh не создаёт отдельный запрос на каждый tile instance.
- Виджет, удалённый во время worker request, не получает stale result.
- Widget identity не может быть повторно использована так, чтобы старый job обновил новый экземпляр.
- Переключение workspace не инициирует массовую синхронную загрузку.
- Render path читает готовый snapshot и не создаёт provider request.
- SDL texture creation только на renderer thread.
- Config имеет versioned schema и bounded fields.
- Unknown fields/types сохраняются при load/save.
- Widget action возвращает CommandSnapshot; нет «успешного клика» без подтверждения.

## 5.5. Каталог целевых виджетов — 20 типов

Nextendo исключён и удаляется отдельным планом в разделе 9. Существующие типы и планируемые типы не должны называться реализованными одинаково.

| № | Тип | Статус-ориентир | Source |
|---:|---|---|---|
| 1 | Clock | BASELINE / Wave B | System clock snapshot |
| 2 | Battery | PARTIAL / Wave B | PSM + HID telemetry |
| 3 | System Monitor | PARTIAL / Wave B | HOS + SPL/Exosphere + поддерживаемая telemetry |
| 4 | Recent | PARTIAL / Wave B | LaunchHistoryStore |
| 5 | Storage | PARTIAL / Wave B | StorageStats worker + mount generation |
| 6 | Calendar | PARTIAL / Wave B | Local date + NotesStore |
| 7 | Favorites | PARTIAL / Wave B | FavoritesStore + catalogue |
| 8 | Game Library | PARTIAL / Wave B | Catalogue projection |
| 9 | Quick Settings | PARTIAL / Wave B | System command/read-back provider |
| 10 | Network Status | PARTIAL / Wave A | Local NIFM/SetSys snapshot |
| 11 | Controller Status | PARTIAL / Wave A | Existing HID/SystemTelemetry |
| 12 | Playtime | TARGET P1 | PDM + LaunchHistory |
| 13 | Notes | TARGET P1 | Local NotesStore |
| 14 | Profile | TARGET P1 | Account/Profile adapter |
| 15 | Screenshot Gallery | DEFERRED P2 | Album applet / approved metadata |
| 16 | Downloads & Transfers | DEFERRED P2 | Internal TaskRegistry only |
| 17 | Update Center | DEFERRED P2 | Verified local NS metadata / supported update API |
| 18 | Friends | DEFERRED P2 | Only consented, real provider with secure auth |
| 19 | Music | DEFERRED P2 | Only after a real audio engine and focus policy |
| 20 | System Alerts | TARGET P3 | Internal EventBus |

---

# 6. Полная спецификация каждого виджета и всех размеров

## 6.1. Clock — часы

**Назначение:** точное локальное время и дата из одного frame snapshot.  
**Source:** Horizon/POSIX local time. Никакого заявления о NTP sync без отдельного реального провайдера.  
**Config:** 12/24 hour, digital/analog, seconds on/off, date format, first day of week. Timezone label только если timezone реально определён.

| Размер | Композиция |
|---|---|
| 1×1 | Только HH:MM крупно по центру; никаких мелких дат/секунд. |
| 2×1 | HH:MM слева; день недели и дата справа в две короткие строки. |
| 3×1 | Время слева; полная дата по центру; timezone label справа, если он известен. |
| 2×2 | Analog face или крупное digital time сверху; day/date/month/year ниже. Analog обязательно сопровождается digital временем. |
| 3×2 | Большое время занимает две трети; справа weekday, date, month/year и timezone. |
| 2×3 | Время сверху; крупная дата в центре; снизу короткая полоса дней/дат ближайшей недели. |

Состояния:
- COLD/LOADING: `--:--`, не использовать длительный spinner.
- READY: данные одного snapshot.
- REFRESHING: плавное обновление без скачков.
- STALE after wake: старое время не выдавать как текущее; быстро запросить новый snapshot.
- PARTIAL: скрыть только отсутствующий timezone/date field.
- UNAVAILABLE/ERROR: `--:--` + bounded причина.
- EMPTY/OFFLINE/SETUP_REQUIRED неприменимы.

Действия: A — Clock settings; при touch — открыть configuration. Не запускать отдельный сетевой запрос.

Не должно происходить: отдельный `localtime/strftime` на каждый widget draw; разные части времени с разных timestamp; сломанная дата при midnight/DST; выдуманная timezone.

## 6.2. Battery — батарея

**Назначение:** реальное состояние Switch battery и совместимых контроллеров. Это не battery health/cycle monitor.  
**Source:** PSM для консоли; HID для Joy-Con/controller. Joy-Con coarse level 0..4 показывать как 0/1/2/3/4 bars или явно «уровень 3 из 4», а не точный процент.

| Размер | Композиция |
|---|---|
| 1×1 | Только Switch battery value + bar/charging glyph. Joy-Con скрыты. |
| 2×1 | Switch percentage/bar слева; справа charging / battery mode / unknown. |
| 3×1 | Три блока: Console, Left controller, Right controller; для контроллеров — connected, coarse charge, charging. |
| 2×2 | Console сверху; две фиксированные нижние колонки L/R. Disconnected не схлопывает layout. |
| 3×2 | Большая console battery и источник питания слева; две controller cards справа. |
| 2×3 | Вертикальные строки Console → L → R: state, level, charging, freshness/age. |

Состояния: per endpoint независимая availability. COLD/LOADING — skeleton; READY — confirmed reading; REFRESHING — retain last good; STALE — value + age; PARTIAL — PSM доступен, HID нет или наоборот; UNAVAILABLE — конкретная причина; ERROR — endpoint error/retry. Empty/offline/SetupRequired неприменимы.

Действия: A открывает read-only power detail / configuration состава отображаемых контроллеров, если он реально реализован.

Не должно происходить: фиксированные 75%; Joy-Con coarse 0..4 нельзя выдавать за precise 0..100%; disconnected не равен нулевой батарее; отсутствие PSM не равно 0%.

## 6.3. System Monitor — системный монитор

**Назначение:** подтверждённые версии HOS/Atmosphère и доступная телеметрия. Каждая метрика имеет собственный source, unit и availability.

| Размер | Композиция |
|---|---|
| 1×1 | Atmosphère version; HOS мелкой подписью. При недоступном AMS — явное AMS N/A. |
| 2×1 | AMS/HOS слева; SoC temperature справа. Если SoC недоступен — не подставлять другую метрику под тем же названием. |
| 3×1 | Три блока: Versions, Temperature, CPU/GPU clocks (только если API доступен). |
| 2×2 | Versions header; ниже SoC/PCB/CPU/GPU с units и отдельной availability. |
| 3×2 | Version/status header; до четырёх metric cards; timestamp/stale footer; график только при наличии валидной history. |
| 2×3 | Вертикальный список AMS, HOS, SoC, PCB, CPU, GPU и battery с value/unit/source. Недоступные строки остаются с N/A label. |

Состояния: PARTIAL — любая недоступная метрика локальна; ERROR одного provider не скрывает остальные; STALE показывает возраст. Не рисовать график без sample history.

Действия: A — подробности System Monitor; Refresh вызывает provider command, не прямой SPL call из renderer.

Не должно происходить: придуманный CPU usage/temperature; версия Atmosphère из config decoder без проверки доступности; stale value без timestamp.

## 6.4. Recent — последние запуски

**Назначение:** последние подтверждённые старты Game/Homebrew.  
**Source:** LaunchHistoryStore, верификация type/path/title при открытии.

| Размер | Композиция |
|---|---|
| 1×1 | Последнее приложение: icon + короткое имя; при пустой истории — Add/Launch something. |
| 2×1 | Последний Game слева, тип и время последнего запуска справа. |
| 3×1 | До трёх последних записей в одну строку с короткими title labels. |
| 2×2 | Две последние записи с icon/title/type/time. |
| 3×2 | До шести последних записей в сетке 3×2, только если достаточно места для текста. |
| 2×3 | Вертикальный список до пяти последних записей с timestamp и Game/Homebrew badge. |

Состояния: COLD/LOADING — placeholder; EMPTY — явный пустой action; READY — actual list; STALE — history read age; PARTIAL — malformed/removed entries отмечаются отдельно; ERROR — history file read error, сохранить last-good snapshot.

Действия: A launch selected; X открыть full Recent list; контекстное меню может убрать запись из history без удаления Game/NRO. Launch failure не становится новым успешным history row.

## 6.5. Storage — SD storage

**Назначение:** понятное состояние SD card и свободного места.  
**Source:** storage stats worker/statvfs snapshot, отдельные catalogue counts.  
**Показатели:** available/total bytes, filesystem mounted state, freshness, installed Game count, NRO count. Процессная память только при реальном API и отдельной подписи.

| Размер | Композиция |
|---|---|
| 1×1 | Свободное место (GB) крупно + progress bar. При недоступной SD — SD unavailable. |
| 2×1 | Free/Total + Used %; не путать percentage remaining и used. |
| 3×1 | Free, Total, Usage % в трёх группах. |
| 2×2 | Большая usage ring/bar + free/total; ниже Game/NRO counts если catalogue готов. |
| 3×2 | Capacity dashboard + mounted/freshness; Game/NRO counts; по желанию process memory с отдельной availability. |
| 2×3 | Вертикально: SD state, free/total, used %, Game count, NRO count, timestamp/age. |

Состояния: LOADING; READY; STALE; UNAVAILABLE/SD removed; ERROR/statvfs failure; PARTIAL — capacity есть, catalogue count неизвестен. Empty/offline неприменимы.

Действия: A открывает Storage/Diagnostics detail; R3 rescan принадлежит Library, не Storage. Widget не инициирует full catalogue scan сам.

Не должно происходить: 0 GB при statvfs error; SD removed и zero space не смешиваются; render path не вызывает statvfs; stale cache не выдаётся как fresh.

## 6.6. Calendar — календарь и дневные заметки

**Назначение:** локальная дата, календарная сетка и краткая заметка на текущий день.  
**Source:** один system time snapshot + CalendarNotesStore. Timezone/DST политика определяется POSIX/Horizon local time; calendar geometry вычисляется чистой функцией.

| Размер | Композиция |
|---|---|
| 1×1 | День месяца крупно + сокращённый месяц; дата берётся из snapshot. |
| 2×1 | Day/date слева; короткий note indicator справа. |
| 3×1 | Сегодняшняя дата, weekday и короткая заметка/первый фрагмент. |
| 2×2 | Календарная мини-сетка текущего месяца; сегодня выделено; note badge на текущей дате. |
| 3×2 | Календарь с weekday header; справа/снизу заметка выбранного/текущего дня. |
| 2×3 | Вертикальная карточка Today, month/year, weekday, note content и Edit action. |

Состояния: COLD/LOADING для notes отдельно от date; READY; EMPTY note; STALE notes; PARTIAL date available but notes read failure; ERROR storage failure; UNAVAILABLE if local store unavailable. Offline неприменимо.

Действия: A открыть day details/edit note; Save — atomic store; Cancel — откатить draft; удаление заметки требует подтверждения, если есть риск потери.

Не должно происходить: DST меняет дату на неверный день; пустая заметка приравнивается к read error; редактирование блокирует весь UI.

## 6.7. Favorites — избранное

**Назначение:** быстрый доступ к пользователем отмеченным Game/Homebrew.  
**Source:** FavoritesStore + catalogue projection.

| Размер | Композиция |
|---|---|
| 1×1 | Первый favorite: artwork/icon + короткое название; no favorites — Add favorite hint. |
| 2×1 | Один favorite крупно + следующий/счётчик справа. |
| 3×1 | До трёх favorites горизонтально. |
| 2×2 | До четырёх favorites в сетке 2×2. |
| 3×2 | До шести favorites в сетке 3×2. |
| 2×3 | Вертикальный список до пяти favorites с type badge. |

Состояния: EMPTY — valid empty; READY; STALE — последний успешно загруженный snapshot; PARTIAL — недоступные title entries помечены; ERROR — Store read/write issue.

Действия: A launch selected; Configure — item count/order; X — Favorites list; remove favorite не удаляет tile или файл.

Не должно происходить: favorites не подменяются Recent; deleted item не исчезает молча; один Game не создаётся многократно из одного ID.

## 6.8. Game Library — сводка библиотеки

**Назначение:** сводный read-only вид библиотеки.  
**Source:** текущий CatalogueSnapshot, Favorites/Recent revisions.

| Размер | Композиция |
|---|---|
| 1×1 | Total installed Game count только когда complete catalogue подтверждён; иначе loading/unknown. |
| 2×1 | Games + Homebrew counts с отдельными labels. |
| 3×1 | Games, Homebrew, Favorites counts. |
| 2×2 | Overview count + two recent/favorite entries. |
| 3×2 | Counts сверху, ниже до четырёх последних/избранных элементов по config. |
| 2×3 | Вертикальный overview и short recent list. |

Состояния: LOADING/SEEDING; READY/COMPLETE; PARTIAL/TRUNCATED; STALE last-good retained; EMPTY valid; UNAVAILABLE NS; ERROR cache/catalogue failure.

Действия: A открыть Library; X переключить Recent/Alphabetical mode (если это конфиг); не выполнять scan в draw.

Не должно происходить: Homebrew включается в Games count; Widgets включаются в Games/NRO count; incomplete scan выдаётся как полная библиотека.

## 6.9. Quick Settings Widget

**Назначение:** короткая панель реальных системных переключателей.  
**Source:** тот же QuickSettings provider, что у Quick Settings screen; никакого второго system poller.

| Размер | Композиция |
|---|---|
| 1×1 | Один главный актуальный state (например, Wi-Fi), дополненный небольшим icon/status; действие не выполняется автоматически. |
| 2×1 | Два наиболее используемых controls из config, например Airplane + Wi-Fi. |
| 3×1 | Три controls в ряд с доступностью и state. |
| 2×2 | Четыре компактных toggle cards, каждая с независимым Pending/Disabled. |
| 3×2 | До пяти строк/карточек: sound, airplane, Wi-Fi, Bluetooth, brightness. |
| 2×3 | Вертикальный список до пяти controls с read-back status и brightness. |

Состояния: COLD/LOADING; READY; REFRESHING; PARTIAL; UNAVAILABLE per control; ERROR; command PENDING/CONFIRMED/REJECTED/TIMEOUT/DISABLED.

Действия: A toggles selected eligible control; Left/Right brightness; open full Quick Settings. Команда всегда подтверждается read-back.

Не должно происходить: один UI toggle не должен сразу менять local bool без подтверждения; widget не должен обходить service policy; unsupported Bluetooth toggle не изображается активным.

## 6.10. Network Status

**Назначение:** локальный сетевой статус Switch, без online player counts и без Nextendo.  
**Source:** NIFM/SetSys provider. Separate radio, connection, IP availability and internet reachability. Internet reachability не считается известной без реальной проверки.

| Размер | Композиция |
|---|---|
| 1×1 | Connected / Disconnected / Unknown крупно + Wi-Fi glyph. |
| 2×1 | Connection state + SSID только если API разрешает и user consent/visibility policy допускает. |
| 3×1 | Radio, Link, Internet reachability — три отдельных статуса. |
| 2×2 | Большой connection state, signal if available, SSID, last updated. |
| 3×2 | Network dashboard: radio/link/internet, signal, IP summary (если безопасно), stale/age. |
| 2×3 | Вертикальная диагностика: Wi-Fi radio, connection, Internet, signal, IP availability, timestamp. |

Состояния: LOADING/CHECKING; READY; OFFLINE; PARTIAL; STALE; UNAVAILABLE; ERROR. SetupRequired неприменим.

Действия: A открыть Quick Settings; refresh trigger provider with coalesce. Widget не открывает браузер и не тестирует интернет без явного action.

Не должно происходить: Wi-Fi enabled = Internet online; неизвестное соединение = 0 players; сеть не должна быть связана с удалённым сервисом.

## 6.11. Controller Status

**Назначение:** реальные подключённые controller/player slots и handheld context.  
**Source:** общий HID telemetry provider.

| Размер | Композиция |
|---|---|
| 1×1 | Handheld / Controllers connected primary state. |
| 2×1 | Handheld/docked state + количество player slots. |
| 3×1 | До трёх controller/player groups с style и connected. |
| 2×2 | Handheld header + четыре slot summaries. |
| 3×2 | Полная controller dashboard: до 4–9 bounded slot records, style, connected, battery only when supported. |
| 2×3 | Вертикальный player-slot list с style, connection, battery/charging availability. |

Состояния: LOADING; READY; EMPTY — валидно, если нет внешнего controller; PARTIAL — часть styles/battery unavailable; STALE; UNAVAILABLE HID; ERROR.

Действия: A открывает системный Controller Support applet. Других fake pairing controls нет.

Не должно происходить: wired/retro controller получает фиктивную батарею; handheld не объявляется player-zero Bluetooth controller; battery coarse level не переводится в необоснованную precision.

## 6.12. Playtime

**Назначение:** подтверждённая статистика использования Game.  
**Source:** NS/PDM query + LaunchHistory. Нельзя предполагать, что все title IDs или playtime достоверно доступны.

| Размер | Композиция |
|---|---|
| 1×1 | Последняя подтверждённая playtime value для выбранной/последней игры; Unknown при отсутствии query. |
| 2×1 | Game title + total playtime (если provider поддерживает именно этот формат). |
| 3×1 | Last played, total playtime, launch count — каждый с availability. |
| 2×2 | Selected/most played Game + playtime + last played. |
| 3×2 | До трёх Game summaries с подтверждённой статистикой. |
| 2×3 | Вертикальный play history: title, duration, last played, launches. |

Состояния: LOADING/querying; READY; EMPTY no history; PARTIAL; STALE; UNAVAILABLE PDM; ERROR; queried zero отдельно от not queried.

Действия: A открыть Game detail/history; refresh выполняет bounded PDM requests, не весь список синхронно.

Не должно происходить: неизвестное playtime отображается как 0h; статистика NRO выдумана из NS; повторное открытие не создаёт дубли.

## 6.13. Notes

**Назначение:** быстрые локальные заметки.  
**Source:** NotesStore с atomic write, backup, stable IDs, UTF-8 validation и size caps.

| Размер | Композиция |
|---|---|
| 1×1 | Последняя заметка/первая строка или «Add note». |
| 2×1 | Заголовок + короткий фрагмент последней заметки. |
| 3×1 | Две-три короткие заметки в горизонтальных фрагментах. |
| 2×2 | До четырёх note previews, каждая с датой/edited marker. |
| 3×2 | До шести note cards с коротким текстом и date. |
| 2×3 | Вертикальный список до пяти записей с readable multi-line snippet. |

Состояния: LOADING; EMPTY; READY; STALE; PARTIAL/truncated; UNAVAILABLE SD/store; ERROR save/read; command PENDING/CONFIRMED/REJECTED.

Действия: A open selected note; X add; context menu edit/delete; Save подтверждается transaction result.

Не должно происходить: заметка не обрезается в persistent storage без предупреждения; старый save job не перезаписывает новый; удаление не выполняется от простого focus.

## 6.14. Profile

**Назначение:** текущий консольный профиль/пользователь с честными runtime capabilities.  
**Source:** Account/Profile adapter. Standalone режим ограничен Horizon-selected profile.

| Размер | Композиция |
|---|---|
| 1×1 | Avatar/placeholder + nickname. |
| 2×1 | Nickname + active/selected state. |
| 3×1 | Avatar, nickname, runtime mode (Selected by Horizon / HOME selected user). |
| 2×2 | Profile card с nickname и безопасными локальными атрибутами. |
| 3×2 | Profile overview + текущий runtime capability status; никаких непроверенных online fields. |
| 2×3 | Vertical profile card, avatar, nickname, active source, selection capability. |

Состояния: LOADING; READY; PARTIAL missing avatar/name; UNAVAILABLE account API; ERROR. Empty — no account profiles.

Действия: A open User Picker только если HOME/account adapter supports change. В standalone A показывает read-only profile details.

Не должно происходить: нельзя отображать фальшивый selector; нельзя показывать e-mail, token, online presence или чужие персональные данные.

## 6.15. Screenshot Gallery

**Назначение:** быстрый переход к screenshots/album, без собственного недокументированного обхода private album storage.  
**Source:** Album applet/поддержанный metadata provider.

| Размер | Композиция |
|---|---|
| 1×1 | Последний screenshot thumbnail, только если approved provider передал его. Иначе Album icon + Open. |
| 2×1 | Последний screenshot + date/title, если доступны. |
| 3×1 | До трёх recent thumbnails из разрешённого snapshot. |
| 2×2 | Grid 2×2 thumbnails. |
| 3×2 | Grid 3×2 thumbnails. |
| 2×3 | Вертикальная preview strip и action Open Album. |

Состояния: LOADING; EMPTY; READY; PARTIAL metadata-only; UNAVAILABLE Album applet; ERROR decode/provider.

Действия: A открыть Album applet. Не обещать delete/copy/export, пока такие platform actions не подтверждены.

Не должно происходить: скан private Album directories; worker не создаёт SDL texture; thumbnail без source metadata не считается valid.

## 6.16. Downloads & Transfers

**Назначение:** показывать только задачи, которые DeskNX действительно выполняет или может достоверно запросить.  
**Source:** bounded TaskRegistry. Пока registry не существует, widget остаётся DEFERRED и не показывается в production chooser.

| Размер | Композиция |
|---|---|
| 1×1 | Количество активных задач или Empty/Unavailable; никаких придуманных transfers. |
| 2×1 | Одна активная задача: status + progress/indeterminate. |
| 3×1 | До трёх активных tasks с short labels. |
| 2×2 | До четырёх task cards с state/progress. |
| 3×2 | Dashboard active/completed/failed tasks и очередь. |
| 2×3 | Вертикальная очередь задач с progress, speed/ETA только при реальных inputs. |

Состояния: EMPTY; READY; PARTIAL; OFFLINE/UNAVAILABLE; ERROR. Commands: Pause/Resume/Cancel только если owner поддерживает.

Действия: A open task details; Cancel требует confirmation; retry coalesce.

Не должно происходить: не показывать OS downloads, которые DeskNX не видит; не вычислять ETA по одному sample; не выполнять transfer в фоне без пользователя.

## 6.17. Update Center

**Назначение:** показать только подтверждённый local/system update state. Не заменять отсутствующий источник удалённым game compatibility service.  
**Source:** NS metadata или официально поддерживаемая Horizon API с явным статусом.

| Размер | Композиция |
|---|---|
| 1×1 | Count подтверждённых update candidates или Unknown/Unavailable. |
| 2×1 | System update state + count title updates, только если оба доступны. |
| 3×1 | HOS / selected title / count группами. |
| 2×2 | Summary + до трёх entries с confirmed status. |
| 3×2 | Update dashboard с type, version and verified source. |
| 2×3 | Vertical list of available/current/unknown items. |

Состояния: LOADING; READY; EMPTY (проверено, что обновлений нет); PARTIAL; STALE; UNAVAILABLE; ERROR.

Действия: A открывает только официальный supported system route или detail. Install/download disabled, пока нет отдельного безопасного, авторизованного и протестированного use case.

Не должно происходить: missing metadata не считается up-to-date; установленная версия не заменяется онлайн-guess; silent install/downgrade не разрешены.

## 6.18. Friends

**Статус:** DEFERRED. Не включать в chooser и не показывать fake friends list до появления provider, consent, auth lifecycle, revocation и privacy review.

**Source:** только реальный user-consented service adapter. Без OAuth/provider — виджет отсутствует из production каталога.

| Размер | Целевая композиция при появлении provider |
|---|---|
| 1×1 | Friend count/online count только из confirmed snapshot. |
| 2×1 | До двух online friends с status. |
| 3×1 | До трёх friend rows. |
| 2×2 | До четырёх avatar/name rows. |
| 3×2 | До шести rows с freshness. |
| 2×3 | Вертикальный friend list с status and last updated. |

Состояния: SETUP_REQUIRED, OFFLINE, READY, STALE, UNAVAILABLE, ERROR. До реального auth flow — type не показывать.

Действия: A opens explicit sign-in/consent setup. Revoke removes tokens and clears protected snapshots.

Не должно происходить: credentials в widget data/config/logs; friends scraped from local profile; данные остаются видимыми после revocation.

## 6.19. Music

**Статус:** DEFERRED до проектирования отдельного audio engine и проверки coexistence с game audio. Наличие menu buttons не означает playback feature.

| Размер | Целевая композиция при наличии engine |
|---|---|
| 1×1 | Play/Pause + current track title. |
| 2×1 | Track + artist + Play/Pause. |
| 3×1 | Track, artist, source, seek/progress only if duration known. |
| 2×2 | Cover, track, artist, playback controls. |
| 3×2 | Player dashboard with queue excerpt and volume/source. |
| 2×3 | Vertical player: cover, metadata, transport controls, queue. |

Состояния: EMPTY queue, READY playing/paused, LOADING, UNAVAILABLE audio session, ERROR decoder/route. 

Действия: Play/Pause/Next/Previous only if engine supports; suspend/resume and foreground ownership must be specified.

Не должно происходить: fake playback status; no Spotify/streaming branding; no audio takeover from game without explicit supported policy.

## 6.20. System Alerts

**Назначение:** краткие actionable события от внутренних providers/workers.  
**Source:** EventBus с severity, dedupe key, createdAt, expiresAt, acknowledgement state.

| Размер | Композиция |
|---|---|
| 1×1 | Самая важная непрочитанная alert: severity icon + short title. |
| 2×1 | Primary alert title + summary. |
| 3×1 | До трёх concise alerts. |
| 2×2 | До четырёх alert cards with severity. |
| 3×2 | Event dashboard grouped by severity/source. |
| 2×3 | Vertical alert feed with timestamp, source, action. |

Состояния: EMPTY; READY; STALE only if historical alerts remain; PARTIAL when truncated; ERROR internal event store unavailable.

Действия: A open details; dismiss acknowledgement; action button только для конкретного supported recovery action. Critical alerts не удаляются без явного acknowledge.

Не должно происходить: повторное сообщение каждую секунду; alert storm unbounded; dismiss не скрывает повторно critical SD/backend fault без причины; уведомление не выдаётся как уже исправленная проблема.

---

# 7. Backend — команды, события, lifecycle и восстановление

## 7.1. Разделение Event и Command

- Event — факт, уже произошедший во внешней системе.
- Command — просьба пользователя/другого слоя выполнить действие.
- Action Result — фактический success/failure outcome внешней операции.

Не моделировать команду как свершившийся факт. Например, PowerRequested не равен SleepSucceeded; LaunchRequested не равен AppStarted.

## 7.2. Game launch lifecycle

Целевой поток:

1. UI выбирает Game и отправляет LaunchGame(titleId, userSelectionPolicy, flags).
2. Application layer валидирует title ID, source и launch policy.
3. Если HOME backend задействован — PendingOperationGate захватывает операцию.
4. Platform adapter получает подтверждённый title metadata/account requirement.
5. Adapter выполняет поддерживаемый AM launch operation.
6. Backend получает результат: accepted / rejected / timeout / launch failed.
7. App lifecycle observer фиксирует фактический старт и возврат.
8. LaunchHistory обновляется только по реально определённому событию успешного запуска.
9. При возврате UI восстанавливает правильный workspace/focus.

Обязательные кейсы:
- title запускается с пользовательским UID;
- title не требует startup user account;
- selected user unavailable;
- launch failure до старта;
- app exits immediately;
- HOME during launch;
- menu closes while app remains foreground;
- duplicate AM notifications;
- sleep/wake during app;
- pending launch cancelled.

**Не должно происходить:** zero Title ID; stale deferred intent; потеря launch flags; двойной запуск от одной команды; release gate не освобождается при отказе.

## 7.3. Homebrew launch lifecycle

1. UI выбирает NRO.
2. Application layer валидирует NRO identity/path и file record.
3. На момент операции повторно проверяется SD generation и доступность файла.
4. Platform adapter строит bounded argv/payload.
5. HOME applet закрывается по подтверждённой lifecycle procedure.
6. hbloader/launch adapter выполняет NRO transfer.
7. Backend ждёт фактический result/exit event.
8. При SD removal, path change, malformed argv или holder failure операция отменяется и восстанавливается safe state.

Валидация:
- только разрешённый SD root;
- нет embedded NUL;
- нет path traversal;
- путь bounded;
- ожидаемый NRO extension;
- file type/size checked;
- argv bounded по числу и длине.

Не должно происходить: Homebrew запускается как Game; NRO идёт через title ID route; старый path после SD swap; fail silently; потеря holder ownership.

## 7.4. qlaunch backend — migration contract

Текущий production sysmodule и host-testable policy model имеют разные ownership/side-effect responsibilities. До переключения canonical state:
- adapter contract фиксирует все реальные источники событий;
- все action results имеют success/failure result;
- uid/flags/argv/external AM requests/holder lifecycle/PendingOperationGate/sleep recovery представлены в модели;
- тесты parity покрывают все ordered event sequences;
- watchdog owner остаётся один;
- production adapter не выполняет Horizon side effects внутри pure state model;
- feature gate и rollback path сохраняются до hardware acceptance.

**Запрещено:** подключать вторую state machine как параллельного owner; запускать два heartbeat watchdog; mechanical replace TransitionTo() без parity; считать host tests доказательством qlaunch безопасности.

## 7.5. Sleep / Reboot / Shutdown

Power commands различаются по kind. Sleep:
- начать переход в Sleeping только после принятого запроса;
- при fail/refusal вернуть прежний state и показать ошибку;
- wake event принимается только если действительно был sleep transition;
- определить состояние holder/app после wake и восстановить соответствующий owner.

Reboot/Shutdown:
- отдельные explicit adapter actions;
- не отображать как Sleep;
- не запускать из standalone, если API/permissions отсутствуют.

## 7.6. System service lifecycle

Для NS, PSM, HID, SPL, NIFM, PDM и остальных сервисов:
- один service session owner;
- initialize/reinitialize/close с проверкой результата;
- sleep/wake invalidation;
- bounded retries/backoff;
- не вызывать service API в draw/input hot path;
- error code сохраняется в snapshot/diagnostics;
- частичная недоступность одного provider не рушит остальные.

## 7.7. SD lifecycle и mount generation

Каждая SD read/write job имеет captured mount generation. Устаревший job не может:
- публиковать catalogue;
- заменять primary cache;
- удалять backup;
- менять workspace marker;
- записывать данные в новую карту после reinsert;
- обновлять виджет новым, но устаревшим snapshot.

Atomic storage transaction:
1. Validate payload and bounded size.
2. Capture expected generation.
3. Create unique temp file owned by the job.
4. Write/flush/close and check result.
5. Verify expected generation before publish.
6. Atomic replace preserving previous backup.
7. Verify generation at transaction boundary.
8. Commit filesystem state if supported.
9. Remove only temp files owned by current job.
10. Publish completion result with job ID/revision.

При ошибке не удалять valid backup. Auto-remount не разрешать, пока все SD readers/writers/workers не имеют cancel/quiescence contract.

## 7.8. Shutdown sequence

Нормативный порядок:
1. stop accepting new requests;
2. invalidate UI and external command dispatch;
3. set cancellation flags;
4. cancel queued not-yet-started jobs;
5. wait boundedly for in-flight operations;
6. join worker threads;
7. publish/record final statuses;
8. close Horizon/system sessions;
9. destroy queues, mutexes and caches;
10. destroy renderer resources on renderer thread;
11. exit application.

Не должно происходить: mutex/service destroyed before worker join; thread writes to freed object; background texture upload; infinite join without diagnostics; silent loss of dirty persistent state.

---

# 8. Persistence, schemas and migration

## 8.1. Persistent domains

| Domain | Required behavior |
|---|---|
| Global settings | Versioned fields, validated values, atomic save, backup |
| Workspace layouts | Workspace identity, named tiles, types, position/size/config, unknown type preservation |
| Active workspace marker | Separate atomic marker; not the only copy of workspace identity |
| Favorites | Stable Game/NRO identities and revision |
| Recent history | Bounded list, launch source/status and timestamps |
| Calendar/Notes | Stable IDs, UTF-8 validation, caps, atomic file store |
| Game name overrides | Separate from NACP and cache; reapply after rescan |
| Artwork overrides | Per-title local files, source and fit; no overwrite of user files without consent |
| Catalogue cache | Manifest/version/completeness checks and safe fallback |
| Widget config | Versioned W schema; append-only stable type identity |

## 8.2. Migration principles

- All migrations are idempotent.
- Validate before destructive operation.
- Keep primary and backup until new version is proven valid.
- Write temp → flush/close → atomic replace → commit.
- Unknown fields and future type codes survive round-trip.
- Invalid config does not destroy last-good file.
- Never silently delete user artwork, wallpaper, notes or workspace data.
- Any migration failure returns an actionable status and retains recoverable copy.

## 8.3. Stable workspace identity

Do not rely only on vector index or workspace display name. Introduce stable ID, preserve old DESKNX layouts/active markers and map legacy records deterministically. Migration must distinguish:
- duplicate names;
- missing workspace ID;
- stale active marker;
- invalid tile footprint;
- unknown tile type;
- duplicate tile identity;
- corrupt primary with valid backup.

## 8.4. Widget schema compatibility

New type codes are append-only and never reuse retired codes. Existing type identities are not renumbered because another feature is removed. W1 remains readable; new config fields require explicit versioning when default interpretation is unsafe.

For retired Nextendo tile codes, see section 9. The legacy codes are tombstoned, not repurposed.

---

# 9. REMOVAL RECORD — Nextendo retired

**Статус на 2026-12-14:** Nextendo удалён из release-candidate code line в PR #96 (`52b0d264a49dd891d9760c01a7daca061ff531b1`), включая runtime feed/catalogue, widget/UI/settings, overlay source, workflow, tests и libsodium-only dependency. PR #96 exact-head backend CI run `49226388994` завершился SUCCESS. Изменения ещё не находятся в `main`; до интеграции PR #96 main сохраняет старую реализацию. Это завершённое удаление в release candidate, а не основание объявлять main уже очищенным.

Это удаление относится к Nextendo-specific integration. Оно **не означает**, что нужно удалять независимые функции Network Status, local network settings, SteamGridDB, обычные system widgets, HID/NS data или общие HTTP/worker utilities, если они используются другими реальными функциями.

## 9.1. Удалённые функции активного продукта

1. Nextendo online total/player count.
2. Popular games ranking и per-title online count.
3. Nextendo signed game version/compatibility catalogue.
4. Nextendo Client ID setting и его persistence field.
5. Nextendo cache/read/write/expiry logic.
6. Nextendo feed polling, worker, retry counters и status.
7. Nextendo widget и widget settings.
8. Nextendo modal/surface, detail panel, touch mode и shortcut.
9. Header online status/presence badge.
10. Nextendo-related Tools/Diagnostics rows or labels.
11. Standalone Nextendo Tesla/Ultrahand overlay package.
12. Overlay build workflow/artifact/README/install instructions.
13. Tests that only validate Nextendo endpoints/feeds/catalogue.
14. Release packaging references and feature claims.
15. Nextendo-only dependency fetch/clone and build prerequisites.

## 9.2. Code inventory — результат удаления и оставшиеся проверки

В PR #96 удалены активные runtime/build пути и файлы, используемые только Nextendo. Исторические handoff/changelog упоминания остаются только как помеченные snapshots. Сохранённый `projects/Nextendo/COPYING.HomeNX` требует отдельной проверки provenance; не удалять attribution механически. Перед release повторить repository-wide search на активных code/build/docs paths:

- `include/desknx/NextendoGameCatalog.hpp`
- `source/NextendoGameCatalog.cpp`
- `include/desknx/NextendoPlayers.hpp`
- `source/NextendoPlayers.cpp`
- `tests/nextendo_game_catalog_test.cpp`
- `tests/nextendo_players_test.cpp`
- `overlays/NextendoOnline/**`
- `.github/workflows/build-nextendo-overlay.yml`
- `SurfaceId::Nextendo`
- `ModalListTouchMode::Nextendo`
- `Kind::Nextendo` production implementation and widget drawing
- Nextendo API client/feed/client ID/cache constants in `source/main.cpp`
- Nextendo include/link/config/build references in `Makefile*`, workflows and release scripts.

**License/provenance guard:** `projects/Nextendo/COPYING.HomeNX` and any third-party notice must first be verified against remaining HomeNX-derived code. Do not delete a license/attribution file just because its directory name contains Nextendo. If still required, move it to the correct third-party license inventory and preserve attribution. Otherwise remove only after legal/provenance review.

## 9.3. UI removal — результат

PR #96 removes the active UI entry points:
- online badge from header;
- Nextendo widget from Widget Picker and workspace editor;
- Nextendo detail/list surface;
- Nextendo menu entry;
- Nextendo labels in Library detail;
- Nextendo status fields in Runtime Diagnostics;
- Nextendo online count from Game detail;
- Nextendo setup/Client ID row;
- Nextendo help text and docs claims;
- Nextendo overlay references in Tools/help/release notes.

Do not replace any of those with guessed online data. Local Network Status remains a separate provider and reports only actual local connection facts.

## 9.4. Persisted-data migration — PR #96 contract

Legacy widget codes:
- `X` — retired Nextendo code;
- `P` — historical alias that currently resolves to Nextendo.

Rules:
1. Reserve/tombstone both codes permanently. Never reuse them for Network Status or any other widget.
2. New code maps old `X`/`P` tile records to `Unsupported/RetiredWidget`, preserving original type code, tile coordinates, dimensions, config payload and workspace identity.
3. Render a concise `Widget unavailable — integration removed` placeholder with one explicit Remove tile action. Do not show online=0 or fake data.
4. User may remove the obsolete tile. Removing the tile must not delete workspace, Game, Homebrew, favorites, notes or artwork.
5. Unknown code must survive load/save until user removes it; a save of another setting cannot silently erase unsupported tiles.
6. Add fixtures for old layouts with X/P, malformed records and future unknown type codes.
7. Verify all remaining widget enum/type codes stay stable. Do not renumber serialized data while deleting the implementation.

Settings migration:
- Parse old Nextendo Client ID field.
- Exclude it from new settings serialization.
- Drop it only after successful migration and only from this application-owned settings field.
- Never log or expose the value.
- Other user settings must remain unchanged.

Cache cleanup:
- Inventory only Nextendo-owned cache filenames and overlay cache directory.
- Delete only cache files whose ownership is unambiguous and only after the new version has safely committed its settings/layout migration.
- Never recursively delete a generic cache/media directory.
- If external overlay files exist on SD, do not silently remove arbitrary user-installed files. Provide explicit uninstall instructions or a consented, path-validated cleanup action for the known Nextendo package only.
- Preserve all files belonging to SteamGridDB, artwork, fonts, wallpaper, other overlays and user data.

## 9.5. Build and documentation cleanup

- Remove overlay-specific CI and artifact publishing.
- Remove Nextendo external repository clone/dependency patch step from CI.
- Remove Nextendo-specific package output and install folder instructions.
- Update README, FEATURES, UX, DIAGNOSTICS, release docs, feature matrix, widget spec and handover docs.
- Search case-insensitively for `Nextendo`, `nextendo`, `online-counts`, `game-stats`, Client ID, Nextendo overlay artifact names and old endpoint URLs.
- Remaining mentions must be migration tombstones, historic changelog entries or this removal record — not active feature claims or runtime code.

## 9.6. Removal test gates

1. Repository-wide code search finds no active Nextendo client/feed/UI/build target.
2. Old X/P layouts load without crash and retain original tile geometry.
3. Unknown X/P tile is never routed into Game/NRO launch code.
4. Removing obsolete widget removes only tile record.
5. Settings migration preserves every non-Nextendo setting.
6. Cache cleanup does not delete generic cache or user artwork.
7. No Network Status regression.
8. No SteamGridDB regression.
9. No broken overlay-independent build scripts.
10. Full native/host CI passes on exact removal commit.
11. Diagnostics contain no Nextendo labels/counters.
12. New release package contains no Nextendo overlay artifact.
13. RU/EN placeholder and removal flow tested.

**Не должно происходить:** автоматическая замена Nextendo на Network Status; новый network service вместо закрытого Nextendo без отдельного решения; потеря layout/user data; удаление всего `cache/` или `media/`; оставшийся рабочий Nextendo endpoint под скрытой кнопкой.

---

# 10. UI Design System — Windows 98 и SOCOMA

## 10.1. Две независимые темы

### Windows 98

- classic desktop metaphor;
- серые поверхности;
- raised/sunken bevel;
- квадратные углы или минимальный радиус;
- строгие рамки и чёткая иерархия;
- selection — classic highlight/outline;
- dock/taskbar как часть темы;
- без SOCOMA glass/glow.

### SOCOMA

- тёмный стеклянный интерфейс;
- layered surfaces/elevation;
- мягкие, но измеримые радиусы;
- сдержанный cool tint;
- отдельные accent rails/lines;
- мягкий focus glow;
- современная композиция с большим пространством;
- без Windows 98 bevel/grey shell.

Одинаковые screen geometry, functions и data semantics сохраняются. Меняется только visual contract.

## 10.2. Семантические tokens

Тема должна задавать:
- canvas/background;
- surface/surface elevated/inset;
- text primary/secondary/tertiary;
- accent/focus;
- edge/divider;
- success/warning/danger;
- scrim/shadow;
- radius scale;
- spacing scale;
- minimum touch target;
- icon scale;
- focus ring width;
- motion policy;
- component material.

Компоненты получают semantic roles: HeaderBand, HeaderTool, WorkspaceFrame, WorkspaceGrid, Tile, WidgetSurface, LibrarySurface, SettingsRow, ToolsMenuCard, DockSurface, Dialog, Button, Chip, FocusRing.

Не использовать theme index checks в screen logic вместо ThemeModule capability. Theme module возвращает tokens/flags; shared UiComponents выполняет SDL painting.

## 10.3. Компонентные состояния

Для Button, Row, Card, Tab, Toggle, Slider, Dialog, Tile и Widget:
- Idle;
- Focused;
- Pressed;
- Selected;
- Disabled;
- Pending;
- Confirmed;
- Error;
- Dragging (только tile/edit context).

Фокус всегда виден; Disabled отличается и текстом, и видом. Pressed отличается от Selected. Pending не выглядит как Confirmed.

## 10.4. Геометрия и typography

- 1280×720 — единственный логический baseline.
- Layout хранится в geometry contracts, а не дублируется magic coordinates в draw и input.
- Все touch hitboxes минимум 44 logical px, где это возможно без потери композиции.
- Текст измеряется тем же font/style, которым рисуется.
- RU/EN visual fixtures обязательны.
- Ellipsis UTF-8 safe.
- Focus indicator не перекрывает текст и не меняет click target.
- Scrollable content имеет понятный scrollbar/position feedback.
- Dialog не выходит за safe logical bounds.

## 10.5. Motion

- Full / Reduced / Low Power.
- Все transition durations bounded и time-based.
- Motion не влияет на hitboxes и command timing.
- Reduced отключает декоративные transitions, сохраняя focus/pressed feedback.
- Low Power минимизирует expensive alpha/layer effects.
- Нет per-frame allocations ради анимации.
- Нет framebuffer blur/readback как обязательного эффекта.

## 10.6. Visual regression matrix

Каждый major screen проверить:
- Windows 98 RU;
- Windows 98 EN;
- SOCOMA RU;
- SOCOMA EN;
- idle/focused/pressed/disabled;
- empty/loading/error/stale;
- modal nesting;
- six widget sizes;
- 1x and logical safe bounds;
- long Cyrillic/Latin labels;
- artwork missing/loading/loaded.

---

# 11. Нефункциональные требования и quality attributes

## 11.1. Performance

- First workspace frame не зависит от завершения catalogue scan.
- Никаких sync filesystem/network/system calls в draw loop.
- Frame-time, texture upload, font raster and worker duration измеряются.
- Artwork/font queues bounded.
- Visible/focused content имеет приоритет.
- Catalogue scan cancellation bounded checkpoints.
- Render path не выполняет крупные vector copies и sorting.
- Snapshot copy ограничен размером и частотой.
- Никаких unbounded history/list/widget collections.

## 11.2. Reliability

- Last-good snapshot сохраняется при transient failure.
- Ошибка одного provider не ломает весь UI.
- Duplicate event/request idempotent.
- Async stale result discarded by revision/generation.
- Save failure не теряет старые данные.
- Worker shutdown deterministic.
- Recoverable failure показывает понятную команду восстановления.

## 11.3. Security / privacy

- Не логировать secrets/API keys/tokens/UID.
- Любой remote provider должен иметь consent, timeout, rate limit, revocation, secure token lifecycle.
- Пока таких механизмов нет, optional remote widgets не включаются.
- File path validation для NRO/media/settings.
- Imported images bounded by file size/dimensions/decode memory.
- Никакого shell execution из пользовательских strings.
- Uninstall cleanup ограничен собственными файлами приложения.

## 11.4. Accessibility / usability

- Focus visible on every interactive control.
- No color-only status encoding: icon/label/state text.
- Consistent A/B/Left/Right behavior.
- Touch/controller parity.
- Long text truncates predictably; critical status not clipped.
- Error copy states what failed and available recovery.
- Confirmations explicitly name object/action.
- No accidental destructive action on double tap/long press.

---

# 12. Тестовая стратегия и критерии приёмки

## 12.1. Test pyramid

1. **Unit:** validators, reducers, state machines, calendar/layout maths, serialization.
2. **Contract:** providers, snapshot freshness, command state, adapter semantics.
3. **Integration:** persistence transaction, queue cancel, storage generation, launch adapters.
4. **UI/Component:** focus, touch geometry, keyboard/controller routing, all state variants.
5. **Visual regression:** 1280×720, both themes, RU/EN, six widget sizes.
6. **Native CI:** standalone NRO, HOME applet, qlaunch backend on exact pinned toolchain.
7. **Hardware acceptance:** actual Switch, actual HOS/Atmosphère, real SD/service lifecycle.

## 12.2. Negative test matrix — что нельзя допускать

| Scenario | Запрещённое поведение | Требуемый результат |
|---|---|---|
| SD removed during scan | Пустая библиотека заменяет last-good | Stale/cancelled, старый snapshot сохранён |
| SD reinserted | Старый worker пишет в новую карту | Old generation rejected |
| Cache write fails | Backup удалён или частичный primary опубликован | Rollback/backup preserved |
| Unknown widget code | Crash or reinterpret as Game | Unsupported placeholder, round-trip preservation |
| Old Nextendo X/P tile | Автоматическое превращение в другой widget | Tombstone + explicit remove |
| Provider returns zero timestamp | Value rendered fresh | Stale/unknown |
| PSM service failure | Battery=0% | Unavailable/error |
| No controller attached | Fake battery | Empty/Disconnected |
| Network radio enabled, no internet | Internet Online | Internet Unknown/No route as provider confirms |
| PDM query not run | Playtime 0 | Not queried/Unknown |
| Catalogue truncated | Complete state | Partial/truncated marker |
| Applet open fails | UI leaves dead modal/focus | Error, focus restored |
| Duplicate MenuClosed | Double launch | Idempotent rejection |
| Duplicate BusyEnded | Heartbeat deadline extended | Ignored/dropped event |
| Launch command invalid | Path/Title ID launched | Fail closed |
| Widget click | Game/NRO launch path | Widget handler only |
| Resize collision | Existing tile removed/overlapped | Invalid preview + cancel |
| Unsupported Sleep | UI says success | Action absent or Disabled |
| Save not confirmed | UI claims saved | Pending or failure state |
| Async result after widget removal | Old tile gets result | Result discarded by identity/revision |
| Worker shutdown | Use-after-free / deadlock | Bounded cancellation and join |

## 12.3. Host tests

Обязательные группы:
- Model/Tile placement and six sizes;
- workspace switch/rename/delete/move;
- Settings category routing, carousel boundaries, reset scope;
- SurfaceManager top input owner and modal stack capacity;
- Widget config parsing/migration/unknown field preservation;
- Snapshot availability/freshness/underflow/future timestamp;
- every widget state/value contract;
- every widget size geometry;
- controller and touch equivalence;
- launch validation and backend policy sequences;
- SD generation race/cancel;
- atomic persistence failure injection;
- NRO scanner cancellation and limits;
- theme tokens and shared component rules;
- UTF-8 RU/EN wrapping;
- Nextendo X/P tombstone migration and absence of live handlers.

## 12.4. Hardware matrix

На физическом Switch:
- cold boot standalone;
- cold boot HOME target in isolated test setup;
- open/close Gallery and Controller Support applets;
- controller attach/detach/reconnect;
- docked/handheld;
- sleep refusal/success/wake;
- launch titles including startup user account and None modes;
- Homebrew launch, exit, HOME interruption;
- SD remove/reinsert in idle and in-flight work;
- full/large SD catalogue scan;
- NS/PSM/HID/SPL/NIFM/PDM unavailable/recovery;
- all six widget sizes;
- both themes and both languages;
- maximum workspace/tile occupancy;
- worker shutdown;
- performance, memory and texture/cache growth.

## 12.5. Definition of Done

Функция считается завершённой, только когда:
- behavior contract written and accepted;
- positive and negative scenarios implemented;
- actual handler connected;
- touch/controller/keyboard parity;
- no fake data;
- provider/persistence lifecycle safe;
- migration/backward compatibility tested;
- host tests pass;
- exact-head native CI passes;
- visual fixtures pass;
- hardware validation passes where Horizon-dependent;
- progress log updated with exact SHA and run IDs.

---

# 13. План реализации — последовательность работ

Работать поэтапно. Не переходить к следующему крупному слою, если текущий P0 содержит известные дефекты.

## Phase 0 — Baseline and dependency map (P0)

1. Freeze exact PR/main topology; review PR #86/#88/#89/#90 dependencies.
2. Generate current screen/menu inventory and source-to-spec traceability.
3. Identify existing handlers and missing routes.
4. Mark every feature BASELINE/PARTIAL/TARGET/REMOVE.
5. Add issue list by severity and owning module.
6. No code refactor before dependency graph and tests are understood.

Exit: one source-of-truth inventory; no duplicate implementation plan.

## Phase 1 — Nextendo removal (P0, isolated)

1. Inventory all code/UI/config/cache/build/docs/overlay references.
2. Add tombstone migration for X/P widgets and Client ID settings.
3. Remove active client/feed/catalogue and overlay targets.
4. Remove Nextendo status from header/Library/Diagnostics/widget picker.
5. Preserve unrelated Network Status and SteamGridDB.
6. Remove Nextendo-specific code/tests/workflow/docs claims.
7. Add migration and no-reference checks.
8. Rebuild all targets and verify release package contents.

Exit: no active Nextendo code, UI, network endpoint, worker, setting, test target or artifact; legacy layouts remain safe and recoverable.

## Phase 2 — P0 backend/storage correctness

1. Finish generation-aware persistence for all catalogue/cache writers.
2. Finish generation/cancellation for artwork/SteamGridDB/font/widget providers.
3. Complete global worker inventory and deterministic shutdown barrier.
4. Add failure injection at temp write/replace/commit/publish.
5. Add lock-order audit and bounded critical sections.
6. Confirm no I/O in render loop.

Exit: no stale generation can publish; shutdown tests pass; last-good data preserved.

## Phase 3 — Runtime/backend contract (P0)

1. Reconcile BackendMachine model with actual sysmodule owner.
2. Extend contract for UID/flags/argv/external AM/holder/pending operation/sleep recovery.
3. Write ordered event parity tests.
4. Keep current production owner until one migration switch is safe.
5. Add rollback/feature gate.
6. Hardware-test launch/return/sleep/wake/failure cases.

Exit: one canonical state owner and one watchdog; no parallel transitions.

## Phase 4 — Theme and shared UI foundation (P1)

1. Finish migration of screen-specific theme drawing from main.cpp.
2. Remove hardcoded theme identity/color branches.
3. Fix all hardcoded SOCOMA-only labels in shared screens.
4. Ensure Windows98 classic chrome and SOCOMA glass remain distinct.
5. Add golden screenshot fixtures and geometry parity tests.
6. Validate touch/controller hitboxes remain unchanged.

Exit: both themes complete, independently styled and visually reviewed at 1280×720.

## Phase 5 — Complete existing widgets (P1)

Deliver one provider at a time:
1. Clock frame snapshot.
2. Calendar frame date + notes.
3. Battery/System typed snapshots and wake lifecycle.
4. Storage mount generation/freshness.
5. Recent/Playtime cache revision.
6. Favorites/Game Library cache lifecycle.
7. Quick Settings command confirmation.
8. Network and Controller snapshot parity.
9. All six sizes, all applicable states, RU/EN fixtures.

Exit: every BASELINE widget has source, snapshot, state model, command contract, all sizes and tests.

## Phase 6 — New P1 widgets (P1)

1. Notes store/editor lifecycle.
2. Profile adapter + standalone/HOME capability separation.
3. Playtime full history only if PDM/API permits.
4. Widget picker/editor polish and migration.

Exit: no widget depends on another widget being installed; unsupported provider remains hidden.

## Phase 7 — P2/P3 widgets (DEFERRED until real provider)

1. Screenshot Gallery after approved Album metadata path.
2. Downloads & Transfers only after TaskRegistry exists.
3. Update Center only after verified update source.
4. Friends only after consent/auth/revocation/privacy review.
5. Music only after audio engine/focus/suspend policy.
6. System Alerts after event bus/severity/dedupe/retention.

Exit: optional feature fails closed and cannot compromise launcher startup.

## Phase 8 — Product-wide UI/UX and release readiness

1. Full menu-flow audit.
2. Every button and touch target mapped to handler.
3. No dead or duplicate entries.
4. RU/EN copy review and font fallback.
5. Visual fixtures both themes.
6. Performance profiles.
7. SD/persistence recovery acceptance.
8. Reproducible build provenance, checksums and manifest.
9. Exact PR stack review and release package validation.
10. Physical Switch acceptance matrix.

Exit: no known P0/P1 defects, all gates green, documented release rollback.

---

# 14. Traceability — требование к каждому будущему PR

Каждый PR обязан ссылаться на этот документ и указывать:

| Field | Required information |
|---|---|
| Requirement IDs | Например UI-LIB-04, BE-SD-08, WGT-BAT-06 |
| Current problem | Reproducible current behavior |
| Target behavior | Exact requirement paragraph |
| Negative behavior | What must never happen |
| Owner/module | One responsible owner |
| Schema impact | None / migration / new format |
| Thread impact | Render / worker / platform service |
| Tests | Unit / contract / integration / visual / hardware |
| CI | Workflow + exact HEAD SHA |
| Rollback | How to revert without data loss |
| Hardware gate | Required / not applicable, with reason |

PR cannot be marked complete if a requirement lacks negative tests for destructive/racy/failure-prone cases.

---

# 15. Non-goals и запрещённые short-cuts

Пока нет отдельного approved ADR, не реализовывать и не включать в release claims:
- video wallpaper or decoder pipeline;
- animated covers;
- online presence/players from a replacement to Nextendo;
- automatic cloud sync;
- Friends scraping or non-consented social data;
- Spotify/streaming integration;
- achievements API;
- MTP server;
- theme shop;
- donor-title Homebrew Application Mode;
- silent game installation/update/downgrade;
- second renderer/input/window engine;
- per-widget polling threads;
- synchronous service/filesystem calls in draw;
- fake weather/temperature/online/playtime/battery data;
- automatic deletion of user-owned files during migration.

Не считать:
- UI mock = implementation;
- enum/config = working widget;
- host test = Horizon API success;
- native build = hardware success;
- unknown = zero;
- service enabled = service connected;
- Wi-Fi connected = Internet reachable;
- command sent = command confirmed;
- save queued = save committed;
- scan started = scan complete;
- worker cancelled = worker joined;
- PR open/draft = code integrated to main.

---

# 16. Нормативная сводка

Целевой DeskNX должен быть:

- launcher-first, desktop/workspace-first;
- deterministic и responsive;
- native и resource-bounded;
- одинаково управляемым с controller и touch;
- визуально цельным в Windows 98 и SOCOMA;
- строгим к data ownership и state freshness;
- безопасным при SD removal, service loss и worker cancellation;
- честным к unsupported features;
- полностью RU/EN;
- без Nextendo integration и без замены её фальшивой online-функцией;
- проверенным тестами, exact-head CI и физическим Switch acceptance.

**Главное правило:** интерфейс никогда не обещает того, чего backend не подтвердил; backend никогда не выполняет то, что пользователь не запросил и что не прошло validation; ошибка никогда не должна превращаться в тихую потерю данных или в правдоподобное, но выдуманное состояние.


# 17. Frontend Overhaul — обязательный продуктовый этап

## 17.1. Проблема и статус

Архитектурное наличие `VisualEngine`, `VisualTokens`, `DesignSystem`, `UiComponents`, `ThemeRegistry` и двух theme modules не означает, что пользовательский интерфейс визуально завершён. Часть screen-specific drawing остаётся в `source/main.cpp`; текущая визуальная композиция и стабильность шрифтов не принимаются без проверки реального рендер-пути и снимков экрана. Этот этап обязателен, а не косметическая опция.

## 17.2. Приоритеты

**P0 — Typography reliability:** воспроизвести сбои; проверить PL shared-font acquisition, SDL_ttf initialization, custom-font validation, glyph coverage, fallback, UTF-8 wrapping, font-size warmup, cache generations, texture upload, renderer reset, SD generation, cancellation and shutdown. Сохранять last-known-good font до полной проверки нового. Любая ошибка должна давать видимый RU/EN fallback, а не исчезающий текст. Все worker results revision/generation-bound; SDL texture operations только на render thread.

**P0 — Visual source audit:** для каждого экрана и видимой компоненты зафиксировать actual painter, theme role, typography path, layout contract, focus owner, controller handler и touch hitbox. Архитектурные классы без использования экраном не считаются выполнением.

**P0 — Shared component migration:** единые компоненты Surface/Card/Button/Chip/Tab/Toggle/Slider/ListRow/Badge/HelpFooter/Dialog/Empty/Loading/Error/Focus. Состояния визуально различимы; disabled не имитирует действие; focus всегда заметен.

**P0/P1 — Screen slices:** Home → Library → Tools → Settings → Quick Settings/Diagnostics → modal/picker → widgets. Каждый slice должен быть полностью готов в обеих темах и RU/EN, с controller/touch parity и визуальными fixtures.

**P1 — Motion/performance:** только после принятия статической композиции; time-based, bounded, reduced-motion aware; без per-frame allocation, framebuffer readback или обязательного blur.

## 17.3. Визуальный контракт

- Baseline 1280×720; сравнивать before/after и фиксировать screenshot fixtures.
- Matrix: Windows 98 RU/EN и SOCOMA RU/EN.
- Проверять idle/focused/pressed/selected/disabled/pending/error, nested modals, empty/loading/stale/unavailable, long Cyrillic/Latin labels and missing artwork.
- Theme owns appearance only; layout, data, focus, navigation, commands and input remain in shared core.
- Любая геометрическая правка сопровождается controller + touch hitbox parity tests.
- SOCOMA: современное стекло, глубина, restrained gradients, spacious hierarchy. Windows 98: классические opaque panels, square geometry, raised/sunken bevels. Визуальные языки не смешивать.
- Каждая законченная screen slice PR содержит actual before/after screenshots; CI build success alone is not visual acceptance.

## 17.4. Definition of done

Нет известного P0 font defect; все нужные RU/EN glyphs видимы через primary или deterministic fallback; custom-font switching и failure/cancellation/shutdown проверены; все priority screens используют shared semantic components; visual fixtures проходят в четырёх комбинациях темы/языка; real input handlers и hitboxes сохранены; exact-head CI green; аппаратные claims отложены до реального Switch test.


---

# 18. Visual rebuild addendum — 2026-12-14 (supersedes prior theme appearance detail)

The implementation-level visual direction is now defined by `docs/VISUAL_REBUILD_2026-12-14.md`. This addendum is normative over earlier palette/material detail in this document and in historical theme notes.

- Windows 98 is rebuilt as **Classic Workstation**: teal canvas, opaque silver shell, square raised/sunken bevels, navy active/title bars and white inset list surfaces.
- SOCOMA is rebuilt as **Midnight Glass**: near-black ink canvas, cool blue graphite surfaces, controlled translucency, inset content wells, fine accent rails and restrained focus glow.
- Persisted IDs and indices are unchanged: Windows 98 = 0 / `windows98`; SOCOMA = 1 / `socoma`.
- Theme modules remain appearance-only. The shared core retains the 1280×720 layout, workspace geometry, application/widget semantics, focus, touch/controller routing, SDL texture ownership, persistence and data state.
- The previous palette implementations are replaced; the current branch does not delete or rename user-facing theme identities.
- Presence of the new module profiles is not full frontend completion. Legacy drawing in `source/main.cpp`, full font/renderer lifecycle, screenshot fixtures and physical Switch validation remain open.

For the exact screen hierarchy, component states, P0 font gates, delivery phases and Definition of Done, use `docs/VISUAL_REBUILD_2026-12-14.md`.
