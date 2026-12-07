# Полный каталог виджетов DeskNX

Версия 1.0. Нормативное дополнение к WIDGETS_PRODUCT_SPEC.md. Здесь фиксируются назначение, источники, поведение, действия и композиция каждого из шести размеров для всех существующих и предлагаемых типов.

## 0. Инвентаризация и обязательные ограничения

Текущая model::Kind / WidgetConfig содержит 10 существующих типов: Clock, Battery, System, Recent, Storage, Calendar, Nextendo, Favorites, GameLibrary, QuickSettings. Модель поддерживает размеры 1×1, 2×1, 3×1, 2×2, 3×2, 2×3.

Наличие enum/config не означает, что весь виджет реализован. В исходниках есть важные ограничения:
- WidgetFactory содержит mock Battery с фиксированными 75% и mock Recent Game. Это prototype; mock запрещено показывать в production.
- AtmosphereVersion decoder и Joy-Con coarse battery helper существуют; это не доказывает полноценный telemetry provider.
- Storage statvfs telemetry существует, но это не доказывает безопасный SD hotplug lifecycle всех workers.
- Nextendo presence feed существует; friends feed не подключён и требует OAuth scope friends.
- QuickSettingsState описывает музыку, яркость, BGM/SFX, airplane, Wi-Fi и power actions, но наличие state machine не доказывает наличие системного adapter для каждого control.
- Candidate хранит playtime/lastPlayed/launchCount; это не доказывает полноценную персистентную историю Recent.
- Calendar/Favorites/GameLibrary имеют model/config; production persistence, actions и все размеры требуют отдельной проверки.

Ни один draw/layout/focus/hit-test path не вызывает SD/NS/PSM/HID/network/filesystem/audio/system API. Каждый provider публикует immutable snapshot: value, availability, updatedAt, source, errorCode, revision. Для коллекций — items, totalCount, truncated, emptyIsValid. Для команд — commandId, pending, acknowledged, failureReason. Один provider обслуживает все экземпляры. Секреты не хранятся в tile data/config.

Общие состояния: COLD, LOADING, READY, REFRESHING, STALE, PARTIAL, EMPTY, OFFLINE, UNAVAILABLE, SETUP_REQUIRED, ERROR. Действия: IDLE, FOCUSED, PRESSED, PENDING, CONFIRMED, REJECTED, TIMEOUT, DISABLED. Desktop: NORMAL, EDIT_UNSELECTED, EDIT_SELECTED, DRAGGING, RESIZING, PLACEMENT_INVALID, CONFIGURING, REMOVING_CONFIRMATION. Неприменимые состояния не нужно искусственно реализовывать.

# ЧАСТЬ I. СУЩЕСТВУЮЩИЕ ВИДЖЕТЫ

## 1. Clock — часы

**Назначение:** точное локальное время; большие размеры раскрывают дату, день недели, timezone и ближайшие календарные дни.

**Источник/настройки:** системное время Horizon/POSIX. Формат 12/24h, секунды, digital/analog, формат даты, первый день недели. Дополнительная timezone только по выбору пользователя. После wake — немедленное обновление. Не заявлять NTP sync без реального источника.

**Размеры**
- **1×1:** только HH:MM по центру; секунды/дата скрыты.
- **2×1:** время слева; день недели и дата справа в две строки.
- **3×1:** время слева; полная дата в центре; timezone label справа, если доступен.
- **2×2:** крупное digital time или analog face сверху; день недели, дата, месяц/год снизу. Analog всегда сопровождается digital временем.
- **3×2:** крупное время занимает 2/3; справа вертикально день недели, дата, месяц/год, timezone.
- **2×3:** время сверху; крупная дата в центре; снизу компактная календарная полоска ближайших дней.

**Состояния:** COLD/LOADING — --:--, без долгого spinner; READY — время/дата из одного snapshot; REFRESHING — обновление без мерцания; STALE после wake — не показывать старое время как актуальное; PARTIAL — timezone неизвестен, скрыть только его; UNAVAILABLE/ERROR — --:-- и причина. EMPTY/OFFLINE/SETUP_REQUIRED неприменимы.

**Действия:** A — настройки формата/расширенные часы. Focus — рамка. Edit Mode блокирует настройки виджета.

**Приёмка:** полночь/месяц/год, 12/24h, русские дни/месяцы, wake, изменение системного времени, длинные timezone labels.

## 2. Battery — батарея

**Назначение:** состояние батареи консоли и подключённых контроллеров. Не battery health monitor.

**Источники:** консоль — PSM/Horizon power API; Joy-Con L/R — HID power info coarse 0..4. Не выдавать coarse level за точный процент. Console/L/R имеют независимые availability, charging, connected, timestamp. Не показывать cycles/health без официального источника.

**Размеры**
- **1×1:** процент консоли крупно + bar/дуга + charging glyph; Joy-Con скрыты.
- **2×1:** процент и bar консоли слева; справа «Заряжается / От батареи / Неизвестно».
- **3×1:** три блока Console, L, R; для Joy-Con coarse level, connection и charging, если доступны.
- **2×2:** Console сверху; две фиксированные колонки L/R снизу. Disconnected не схлопывает сетку.
- **3×2:** большая батарея консоли и источник питания слева; две карточки Joy-Con справа.
- **2×3:** вертикальные строки Console → L → R: status, level, charging, age.

**Состояния:** COLD/LOADING — skeleton отдельно по endpoint, никаких mock 75%; READY — реальные значения; REFRESHING — прежнее значение сохраняется; STALE — value + age, не равно disconnected; PARTIAL — PSM доступен, HID нет (или наоборот); UNAVAILABLE — причина отдельно для Console/L/R; ERROR — локальная ошибка endpoint + retry/backoff. EMPTY/OFFLINE/SETUP_REQUIRED неприменимы.

**Действия:** A — системный статус питания; Configure — состав контроллеров. Edit Mode блокирует управление.

**Приёмка:** docked/handheld, charging transitions, detach/reattach Joy-Con, Pro Controller, HID/PSM unavailable, coarse levels, wake.

## 3. System Monitor — системный монитор

**Назначение:** версии системы и достоверная телеметрия. Не обещать utilization/температуры без подтверждённого provider.

**Источники:** Atmosphère semver decoder, HOS version, температуры/частоты только из реально поддерживаемых API. Каждая метрика имеет отдельную availability и unit. История — bounded ring buffer.

**Размеры**
- **1×1:** Atmosphère version; HOS мелкой подписью. AMS unavailable — явно AMS N/A.
- **2×1:** AMS/HOS слева; SoC temperature справа. Если нет SoC — PCB с label.
- **3×1:** Versions / Temperature / CPU-GPU clocks.
- **2×2:** версии сверху; SoC, PCB, CPU, GPU в нижней сетке.
- **3×2:** header version + telemetry status; до четырёх metric cards; footer timestamp/stale. График только с валидной историей.
- **2×3:** вертикально AMS, HOS, SoC, PCB, CPU, GPU, battery с value/unit/source.

**Состояния:** COLD/LOADING skeleton; READY доступные метрики с units; REFRESHING сохраняет значения; STALE показывает age; PARTIAL изолирует недоступную метрику; UNAVAILABLE по конкретному provider; ERROR превращает last snapshot в stale. EMPTY/OFFLINE/SETUP_REQUIRED неприменимы.

**Действия:** A — Diagnostics; график pause/resume только при наличии sampling. Edit Mode блокирует actions.

**Приёмка:** разные HOS/AMS, датчик отсутствует, частоты unavailable, invalid values, wake, bounded history.

## 4. Recent — недавние запуски

**Назначение:** возврат к последним реально запущенным Game/Homebrew, не к недавно добавленным приложениям.

**Источники:** локальная атомарная launch history: stable ID/path, type, timestamp, launch result. PDM playtime не определяет порядок. Удалённая запись остаётся с unavailable marker.

**Размеры**
- **1×1:** последняя запись: artwork/icon + короткое имя; пусто — «Нет запусков».
- **2×1:** две карточки side-by-side, icon, title, Game/Homebrew badge.
- **3×1:** три cover/icon slots, title до двух строк, type badge.
- **2×2:** grid 2×2 до четырёх записей.
- **3×2:** grid 3×2 до шести; время только при достоверном timestamp.
- **2×3:** вертикальный список до шести: artwork, полное название, type, relative time.

**Состояния:** COLD/LOADING skeleton; READY — timestamp desc; REFRESHING — прежний список; STALE — каталог/artwork stale; PARTIAL — title отсутствует в каталоге, fallback + «Не найдено»; EMPTY — «История пока пуста» + Open Library; UNAVAILABLE — history store/provider отсутствует; ERROR — read error, не показывать Empty. OFFLINE/SETUP_REQUIRED неприменимы.

**Действия:** A запускает доступную запись; PENDING; CONFIRMED только после успешного запуска; REJECTED/TIMEOUT не закрывают desktop. Edit Mode блокирует запуск.

**Приёмка:** 0/1/100+ entries, duplicate timestamps, failed launch, удалённый NRO, переустановка, Homebrew filter, повреждённая history.

## 5. Storage — накопитель SD

**Назначение:** свободно/занято/объём и доступность SD; не запускать очистку автоматически.

**Источники:** statvfs worker snapshot: mount state, total/free/used, timestamp, error, mount generation. GB/GiB единообразно. Категории storage — только при корректном индексе. Полная hotplug safety требует lifecycle/epoch контракта всех SD workers.

**Размеры**
- **1×1:** свободное место крупно + usage bar; без total bar не рисовать.
- **2×1:** Free слева; Used/Total и bar справа; footer age.
- **3×1:** Free / Used / Total + широкая полоса с легендой.
- **2×2:** Free и % сверху; Used/Total и bar снизу.
- **3×2:** Free + большая bar слева; Used, Total, Used %, mount state справа; timestamp в footer.
- **2×3:** Free → Used → Total → percentage bar → SD status → updated time.

**Состояния:** COLD/LOADING — «Проверка SD», не 0 GB; READY — значения одного snapshot; REFRESHING — прошлые числа остаются; STALE — last success + age; PARTIAL — free есть, total нет; UNAVAILABLE — SD unmounted/inaccessible; ERROR — statvfs error, last snapshot stale, retry/backoff. EMPTY/OFFLINE/SETUP_REQUIRED неприменимы.

**Действия:** A — Storage Diagnostics; очистка cache только отдельным подтверждаемым экраном. Hidden workspace не инициирует poll.

**Приёмка:** near full, unknown total, unmount/remount/replacement, generation, worker shutdown, hardware hotplug.

## 6. Calendar — календарь и заметки

**Назначение:** дата, навигация по месяцу и заметка на конкретный день. Не обещать внешнюю синхронизацию или notifications без отдельной системы.

**Источники:** системная дата + локальный atomic notes store. Snapshot: year/month/day, locale, selected day, note preview/count, store status. Настройки: first weekday (Mon default), date format, note markers.

**Размеры**
- **1×1:** число дня крупно; месяц сверху, день недели снизу, marker заметки.
- **2×1:** число слева; день недели, месяц/год и marker справа.
- **3×1:** дата слева; preview сегодняшней заметки до двух строк справа; без заметки — Add.
- **2×2:** месячная сетка 7 колонок; сегодня выделен, заметки точками.
- **3×2:** месячная сетка слева; selected date, preview, Add/Edit справа.
- **2×3:** месяц/год и навигация; ближайшие 5–7 дней; preview выбранной даты снизу.

**Состояния:** COLD/LOADING — дата видна, skeleton только notes; READY — grid и выбранный день; REFRESHING — переход месяца без мерцания; STALE — только notes cache; PARTIAL — календарь работает, notes store unavailable; EMPTY — нет заметки на выбранную дату, локальный Add; UNAVAILABLE — storage недоступен, дата остаётся; ERROR — read/write error, draft сохраняется. OFFLINE/SETUP_REQUIRED неприменимы.

**Действия:** A открывает editor; Save PENDING, CONFIRMED после атомарной записи; REJECTED/TIMEOUT сохраняют draft. Edit Mode не меняет дату.

**Приёмка:** leap years, month/year rollover, русская локаль, длинная заметка, failed write, reopen, wake.

## 7. Nextendo — онлайн-активность

**Назначение:** aggregate online count и активные игры Nextendo. Friends — отдельный будущий тип.

**Источники:** NextendoPlayers presence feed; отдельные feed status, total online, per-title counts, updatedAt, compatibility metadata. Friends feed не подключён без OAuth friends scope. Polling coalesced/bounded/backoff, не при focus.

**Размеры**
- **1×1:** Total online крупно + status/age; без top game.
- **2×1:** Total online слева; Active games + лидирующая игра справа.
- **3×1:** Total online / Active games / Top game + count.
- **2×2:** Total + Active сверху; две самые активные игры снизу.
- **3×2:** header total/active/age; top 4–6 игр с artwork/title/count.
- **2×3:** Total/status; рейтинг до шести игр; Updated age + Retry.

**Состояния:** COLD/LOADING skeleton, не 0; READY — ноль только после успешного ответа; REFRESHING сохраняет данные; STALE cache + age; PARTIAL counts есть, metadata нет; EMPTY — успешный feed без игроков; OFFLINE banner + stale cache; UNAVAILABLE endpoint unsupported; SETUP_REQUIRED только при реальной конфигурации; ERROR parse/API error + stale cache.

**Действия:** A activity details; Refresh PENDING/CONFIRMED/TIMEOUT. Hidden workspace — slow cadence.

**Приёмка:** zero/empty/error, offline, timeout, malformed payload, duplicate IDs, unknown title, 30s minimum refresh, shutdown.

## 8. Favorites — избранное

**Назначение:** быстрый пользовательский доступ к закреплённым Game/Homebrew. Порядок задаёт пользователь.

**Источники:** persistent ordered store; stable ID — title ID для Game, canonical path/hash для NRO. Удалённые записи не удаляются молча.

**Размеры**
- **1×1:** первая игра, artwork + short title; пусто — звезда + Add.
- **2×1:** две карточки; один элемент остаётся в первом слоте, второй — CTA/placeholder.
- **3×1:** три cover cards с нижним gradient/title.
- **2×2:** grid 2×2; unavailable entry остаётся на месте.
- **3×2:** grid 3×2 до шести; header count.
- **2×3:** vertical list до шести: icon, title, type, unavailable badge.

**Состояния:** COLD/LOADING skeleton; READY пользовательский порядок; REFRESHING сохраняет список; STALE только для metadata/artwork; PARTIAL отсутствующие игры остаются с badge; EMPTY CTA Add; OFFLINE local list работает; UNAVAILABLE store unavailable/corrupt; ERROR read/write error + last snapshot stale. SETUP_REQUIRED неприменим.

**Действия:** A launch; reorder/remove только Manage; persistence PENDING/CONFIRMED/REJECTED. Edit Mode блокирует запуск.

**Приёмка:** 0/1/6/100 entries, duplicates, reorder, uninstall/reinstall, moved NRO, write fail, migration.

## 9. Game Library — сводка библиотеки

**Назначение:** counts Games/Homebrew, последние записи, переход в полный каталог. Не мини-копия Library UI.

**Источники:** NS installed catalogue и NRO scanner отдельно. DBI/system tools не должны попадать в Games. Version/size/player count только из реального API. Random launch выключен по умолчанию.

**Размеры**
- **1×1:** Games count; подпись Homebrew count или scan status.
- **2×1:** Games и Homebrew counters.
- **3×1:** Games / Homebrew / Recent title, только если запись реальна.
- **2×2:** counters сверху; два последних title с artwork/type снизу.
- **3×2:** header counters; 4–6 recent titles; footer scan status + Open Library.
- **2×3:** counters; vertical recent list; Open Library + filters.

**Состояния:** COLD/LOADING «Сканирование библиотеки» + last snapshot; READY counts одного snapshot; REFRESHING старые counts + scan indicator; STALE last success + age; PARTIAL NS или NRO unavailable; EMPTY оба источника успешно вернули ноль; OFFLINE неприменимо; UNAVAILABLE по provider; SETUP_REQUIRED только при реальной конфигурации; ERROR last snapshot stale, не нули.

**Действия:** A Open Library; launch только конкретной записи; Random — отдельная явно подтверждаемая команда. Фокус не запускает scan; Edit Mode блокирует app actions.

**Приёмка:** Games/Homebrew separation, system tools excluded, partial/truncated scan, zero results, uninstall, hidden workspace.

## 10. Quick Settings — быстрые настройки

**Назначение:** быстрый доступ к реально работающим настройкам DeskNX/Horizon. Наличие поля в QuickSettingsState не подтверждает системный adapter.

**Источники:** adapters read state → command → system acknowledgement → confirmed snapshot. Каждый control документирует supported/readable/writable. Power actions не смешивать с обычными toggles.

**Размеры**
- **1×1:** summary одной выбранной категории Wi-Fi/звук/яркость + glyph; A открывает панель, не выполняет скрытый toggle.
- **2×1:** Network и Sound с подтверждёнными значениями.
- **3×1:** Network / Sound / Brightness summary.
- **2×2:** Sound, Wi-Fi, Airplane, Brightness summary; unsupported slot объясняется.
- **3×2:** до шести cards Wi-Fi, Airplane, Brightness, BGM, SFX, Battery/Network; read-only отделён от writable.
- **2×3:** вертикально Network → Wi-Fi/Airplane → Brightness → BGM/SFX; Power actions отдельно и защищённо.

**Состояния:** COLD/LOADING — confirmed state неизвестен, controls disabled; READY — confirmed values; REFRESHING — old confirmed value; STALE — age + last confirmed; PARTIAL — каждый control независим; OFFLINE — internet unavailable не означает Wi-Fi disabled; UNAVAILABLE — конкретного adapter нет; SETUP_REQUIRED только если нужна реальная настройка; ERROR — вернуть confirmed value. EMPTY неприменим.

**Действия:** PENDING на конкретном control; CONFIRMED только после acknowledgement; REJECTED возвращает значение; TIMEOUT — «Состояние не подтверждено». Edit Mode блокирует управление.

**Приёмка:** API map каждого control, HOS support, timeout/reject, rapid input, airplane/Wi-Fi relation, brightness bounds, power confirmation, system applet return.

# ЧАСТЬ II. НОВЫЕ ВИДЖЕТЫ

Все новые типы — предложения. До добавления enum/tiles требуется provider/API audit. Не реализовывать на mock values.

## 11. Network Status — состояние сети (P0)

**Назначение:** раздельно показывать Wi-Fi link, интернет-доступ и доступность Nextendo endpoint. Wi-Fi не гарантирует интернет.

**Источники:** Horizon network API; async bounded reachability probe; Nextendo health из существующего provider snapshot, без дублирующего запроса. SSID скрыт по умолчанию; IP/MAC только в Diagnostics по запросу.

**Размеры**
- **1×1:** Wi-Fi icon + Подключено / Нет сети / Проверка.
- **2×1:** Wi-Fi link слева; Internet state справа.
- **3×1:** Wi-Fi / Internet / Nextendo endpoint.
- **2×2:** крупный Wi-Fi status + optional SSID сверху; Internet, gateway/DNS check, last check снизу.
- **3×2:** header link+internet; строки Wi-Fi, Internet, Nextendo; footer age + Retry.
- **2×3:** Connection, optional SSID, Internet, Nextendo, last check вертикально.

**Состояния:** COLD/LOADING «Проверка сети»; READY — link/internet/service независимы; REFRESHING сохраняет snapshot; STALE age каждого результата; PARTIAL Wi-Fi known, probe failed или endpoint not checked; OFFLINE — точная причина Wi-Fi disconnected/no internet; UNAVAILABLE network API; ERROR probe error distinct from offline. EMPTY/SETUP_REQUIRED неприменимы.

**Действия:** A Diagnostics; Retry PENDING; SSID visibility setting. Hidden workspace не инициирует probe.

**Приёмка:** airplane, Wi-Fi off, associated/no internet, captive portal, DNS failure, endpoint timeout, wake, privacy logs.

## 12. Controller Status — контроллеры (P1)

**Назначение:** подключённые контроллеры, тип, player slot и coarse battery. Использовать общий Battery provider, не дублировать HID polling.

**Источники:** HID/Npad state + reuse Battery snapshot; имена только если API сообщает.

**Размеры**
- **1×1:** число подключённых контроллеров + glyph primary device.
- **2×1:** primary controller + count остальных, type/connection.
- **3×1:** три controller chips; сверх лимита +N.
- **2×2:** до четырёх cards: type, player slot, coarse battery.
- **3×2:** до шести cards: type, order, connected, battery.
- **2×3:** vertical list до шести: icon, type/name, player slot, battery.

**Состояния:** COLD/LOADING «Поиск контроллеров»; READY connection snapshot; REFRESHING сохраняет список; STALE age, после wake state unknown до HID refresh; PARTIAL list есть, battery нет; EMPTY — no external controller, но handheld/integrated state трактуется корректно; UNAVAILABLE HID; ERROR poll failure, не 0 controllers. OFFLINE/SETUP_REQUIRED неприменимы.

**Действия:** A opens controller setup/system applet; не обещать remapping. Edit Mode блокирует действия.

**Приёмка:** handheld, docked, split Joy-Con, Pro Controller, detach/reconnect, HID unavailable, battery reuse, wake.

## 13. Playtime — игровая статистика (P1)

**Назначение:** playtime, launches, last played; различать официальную PDM статистику и локальную DeskNX launch history.

**Источники:** PDM для установленной игры, DeskNX history отдельно. Не суммировать потенциально дублирующиеся источники. Настройки: selected game, period, top played, include Homebrew (local only).

**Размеры**
- **1×1:** время выбранной игры + source label PDM/DeskNX.
- **2×1:** total playtime слева; last played справа.
- **3×1:** Playtime / Launches / Last played.
- **2×2:** artwork/title сверху; playtime, launches, last played снизу.
- **3×2:** selected game слева; три stats справа; mini history последних трёх sessions снизу.
- **2×3:** cover/title, total time, launch count, last played, source/precision, recent sessions вертикально.

**Состояния:** COLD/LOADING query pending + cache; READY data/source; REFRESHING preserve; STALE cache age; PARTIAL playtime есть, lastPlayed/launchCount нет; EMPTY no PDM record или no local history с указанием источника; UNAVAILABLE PDM unsupported; SETUP_REQUIRED нет выбранной игры; ERROR preserve stale. OFFLINE неприменимо.

**Действия:** A stats detail; выбор игры через Configure; не запускать query storm.

**Приёмка:** PDM unavailable, zero playtime, large hours, timezone, uninstalled title, Homebrew local-only, no double count, rate limit.

## 14. Notes — быстрые заметки (P1)

**Назначение:** общий список заметок без обязательной даты. Calendar остаётся календарём заметок по датам.

**Источники:** local atomic notes store, stable IDs, created/updated, bounded size; search index off render thread; cloud sync не входит в v1. Autosave debounce + saved indicator.

**Размеры**
- **1×1:** pinned/most recent preview до двух строк; пусто — New Note.
- **2×1:** одна note card: title, preview, modified date.
- **3×1:** две note previews, pinned first, title + excerpt.
- **2×2:** до трёх notes: title, excerpt, modified date.
- **3×2:** recent list слева; selected note preview + Open/Edit справа.
- **2×3:** vertical list до шести: title, excerpt, modified, pin marker.

**Состояния:** COLD/LOADING skeleton; READY list/preview; REFRESHING old list; STALE cache age/unsaved draft marker; PARTIAL list readable, search unavailable; EMPTY «Заметок пока нет» + Create; OFFLINE local notes work; UNAVAILABLE storage unavailable, draft remains in memory; ERROR read/write failure, draft не теряется. SETUP_REQUIRED неприменимо.

**Действия:** create/edit/pin/delete; delete confirmation; autosave PENDING/CONFIRMED. Edit Mode блокирует note actions.

**Приёмка:** interrupted atomic save, full SD, long Cyrillic, emoji, duplicate titles, index unavailable, draft recovery, Calendar migration.

## 15. Profile — активный пользователь (P1)

**Назначение:** показывать активный профиль и объяснять, какой профиль будет использован при запуске. Не раскрывать UID.

**Источники:** DeskNX selected profile + account service display name/avatar. Standalone NRO использует профиль Horizon; произвольный UID нельзя передать через public launch API. Experimental HOME может передавать выбранный профиль только совместимым играм. UI различает режимы.

**Размеры**
- **1×1:** avatar + short display name или Profile.
- **2×1:** avatar слева; display name + active badge справа.
- **3×1:** avatar/name слева; launch context справа.
- **2×2:** avatar, name, active status, mode-specific launch note.
- **3×2:** identity card слева; launch profile + compatibility caveat справа; Open User Picker footer.
- **2×3:** avatar, name, active state, launch mode, User Picker, compatibility note вертикально.

**Состояния:** COLD/LOADING neutral avatar; READY selected profile; REFRESHING old profile remains; STALE account snapshot age; PARTIAL profile selected, avatar/name unavailable; EMPTY только если API действительно no profile; OFFLINE local profile available; UNAVAILABLE account service; SETUP_REQUIRED select profile; ERROR lookup failure — не показывать чужую identity.

**Действия:** A User Picker; switch PENDING/CONFIRMED/REJECTED. Edit Mode блокирует switching.

**Приёмка:** standalone vs HOME, applet return, unavailable account service, missing avatar, Cyrillic name, StartupUserAccount=None, no UID in UI/log.

## 16. Screenshot Gallery — скриншоты (P2)

**Назначение:** последние screenshots и переход в Album. Не обещать видео thumbnails/MP4.

**Источники:** Album/Gallery metadata provider if supported; async bounded thumbnail decode; no SD I/O in draw.

**Размеры**
- **1×1:** latest screenshot thumbnail; если нет — Gallery glyph + No screenshots.
- **2×1:** latest image large + count.
- **3×1:** три latest thumbnails horizontally.
- **2×2:** grid до четырёх thumbnails.
- **3×2:** grid до шести; timestamp only if readable.
- **2×3:** vertical list до шести: thumbnail, date/time, source if available.

**Состояния:** COLD/LOADING thumbnail placeholders; READY latest images; REFRESHING old thumbnails; STALE cached thumbnail + age; PARTIAL metadata есть, decode failed — placeholder; EMPTY no screenshots + Open Album; UNAVAILABLE Album API; ERROR scan/decode error. OFFLINE/SETUP_REQUIRED неприменимы.

**Действия:** A opens selected image/Album; delete только в explicit details с confirmation. Edit Mode blocks launch.

**Приёмка:** Album applet return/focus restore, large gallery, corrupt image, unsupported format, missing SD, memory cap, no synchronous decode.

## 17. Downloads & Transfers — передачи файлов (P2)

**Назначение:** реальные DeskNX операции: downloads, artwork fetch, import/export/cache jobs. Не притворяться системным download manager.

**Источники:** central task registry: stable ID, type, progress bytes/total, phase, cancellable, startedAt, error. SteamGridDB jobs только через public task API.

**Размеры**
- **1×1:** active task count + phase; no tasks — No transfers.
- **2×1:** primary task name + progress; multiple — +N.
- **3×1:** task name / progress / phase; throughput только если измерен.
- **2×2:** top active task; до двух queued tasks.
- **3×2:** active task card + queue up to four, progress/bytes/phase and supported controls.
- **2×3:** vertical queue до шести; icon/name/progress/state; bottom selected-task actions.

**Состояния:** COLD/LOADING registry initializing; READY active/queued/completed; REFRESHING no flicker; STALE task state unknown, не подразумевать active; PARTIAL total unknown — indeterminate bar; EMPTY no tasks; OFFLINE remote task paused, local unaffected; UNAVAILABLE task registry absent; SETUP_REQUIRED source missing; ERROR failed task remains until dismissed.

**Действия:** Cancel/Pause/Retry per-task PENDING/ACK, только если supported. Edit Mode блокирует controls.

**Приёмка:** cancellation race, unknown total, completion while focused, network loss, shutdown, duplicate task, queue saturation. Только после central task API.

## 18. Update Center — обновления (P2)

**Назначение:** DeskNX release info и verified metadata. Не устанавливать firmware, NSP или системные обновления.

**Источники:** official release metadata, local version/build, signature/hash verifier. No silent install. HOS/Atmosphère compatibility informational.

**Размеры**
- **1×1:** current DeskNX version + badge только при verified update.
- **2×1:** installed version; Up to date / Update available / Check failed.
- **3×1:** installed / latest verified / checked age.
- **2×2:** release status + changelog preview до трёх строк.
- **3×2:** version comparison/channel; changelog; signature/hash footer.
- **2×3:** installed version, latest version, release notes, verified artifact, manual release action.

**Состояния:** COLD/LOADING checking metadata; READY verified comparison; REFRESHING retains old result; STALE metadata age; PARTIAL version есть, changelog нет; EMPTY неприменимо — Up to date есть READY; OFFLINE cached result stale, не утверждать Up to date; UNAVAILABLE endpoint unsupported; SETUP_REQUIRED channel missing; ERROR signature/hash failure, no install CTA.

**Действия:** Check, release notes, download only after confirmation; install outside widget.

**Приёмка:** invalid signature/hash, rollback, offline cache, prerelease, no release, HOS warning. No firmware operation.

## 19. Friends — друзья онлайн (P2, OAuth gate)

**Назначение:** friends online and game; отдельно от Nextendo total online.

**Источники:** Nextendo OAuth + explicit friends scope and consent. No friend data without opt-in. Token secure storage; never widget config/log. Privacy: hide names/show online only/revoke.

**Размеры**
- **1×1:** friends online count; without scope — lock + Connect.
- **2×1:** two online avatars/initials + total.
- **3×1:** three friend chips: avatar, short name, game badge.
- **2×2:** до четырёх online friends with name/game.
- **3×2:** до шести cards; last seen only if provider supplies it.
- **2×3:** vertical list до шести: avatar, full name, game, online status.

**Состояния:** COLD/LOADING skeleton; READY feed; REFRESHING preserve; STALE last status + age; PARTIAL name есть, game metadata нет; EMPTY successful no online friends; OFFLINE cache stale; UNAVAILABLE friends endpoint unsupported; SETUP_REQUIRED OAuth consent/scope missing; ERROR expired auth/revoked scope/API error, no infinite login.

**Действия:** explicit Connect/Authorize; revoke confirmation; no chat/invites unless API exists.

**Приёмка:** official API/scope audit, token threat model, consent/revoke, no token logs, empty/unavailable, expired token. Не начинать без официального endpoint.

## 20. Music — локальный аудиоплеер (P2)

**Назначение:** управлять локальным DeskNX player, если production audio engine существует. Не заявлять Spotify/streaming.

**Источники:** audio engine/playlist provider. QuickSettings MusicUiState не доказывает production player. Local metadata/artwork; transport commands с acknowledgement.

**Размеры**
- **1×1:** playback state + short track title; no track — No music.
- **2×1:** track/artist слева; Play/Pause + Prev/Next справа.
- **3×1:** cover, title/artist, transport; progress line.
- **2×2:** cover, title/artist, transport row, elapsed/duration.
- **3×2:** cover left; metadata center; controls/progress right; queue preview below.
- **2×3:** cover+metadata; progress; transport; repeat/shuffle; queue count.

**Состояния:** COLD/LOADING player initializing; READY playback+metadata; REFRESHING metadata loads, controls responsive; STALE metadata cached, playback unknown if engine lost; PARTIAL audio plays, metadata missing; EMPTY no playlist/current track; OFFLINE local files still play; UNAVAILABLE audio engine absent; SETUP_REQUIRED playlist/media folder missing; ERROR decoder/device failure, retain queue.

**Действия:** per-control PENDING/CONFIRMED/REJECTED/TIMEOUT; no optimistic false state. Edit Mode blocks controls.

**Приёмка:** audio lifecycle, wake, corrupt file, empty playlist, long Cyrillic metadata, rapid transport, volume bounds. Только после backend audit.

## 21. System Alerts — системные события (P3)

**Назначение:** события DeskNX: scan failure, SD unavailable, Nextendo offline, cache/task errors. Не подменять Horizon notification center.

**Источники:** unified event bus: severity, source, timestamp, dedupe key, expiry, action route. Bounded history, no secrets/paths. Event-driven.

**Размеры**
- **1×1:** unread/highest severity count + glyph; zero — Всё спокойно.
- **2×1:** highest severity summary + unread count.
- **3×1:** severity / short message / age.
- **2×2:** latest two alerts with icon/message/age.
- **3×2:** до четырёх alerts with severity/source/action.
- **2×3:** vertical list до шести events, severity/time/source.

**Состояния:** COLD/LOADING event bus initializing; READY current alerts; REFRESHING неприменимо; STALE historical age, old event не означает active condition; PARTIAL некоторые sources disabled; EMPTY no active/unread = healthy; OFFLINE Nextendo event, widget local; UNAVAILABLE event bus; SETUP_REQUIRED category selection; ERROR persistence failure, live event stays in memory.

**Действия:** mark read/open source; dismiss != resolve; clear all confirmation. Edit Mode blocks actions.

**Приёмка:** dedup, expiry, resolve/dismiss, no repeated alerts per poll, severity order, opt-out, storage full, reboot recovery.

# ЧАСТЬ III. ЕДИНЫЕ ТРЕБОВАНИЯ

## 22. Матрица применимости состояний

| Виджет | Empty | Offline | Partial | Setup required | Unavailable source |
|---|---|---|---|---|---|
| Clock | Нет | Нет | timezone | Нет | system clock |
| Battery | Нет | Нет | PSM/HID | Нет | power/HID |
| System | Нет | Нет | per metric | Нет | telemetry |
| Recent | Да | Нет | missing title | Нет | history store |
| Storage | Нет | Нет | free/total | Нет | SD/statvfs |
| Calendar | note only | Нет | notes store | Нет | notes storage |
| Nextendo | Да | Да | title metadata | возможно | endpoint |
| Favorites | Да | Нет | missing entries | Нет | favorites store |
| GameLibrary | Да | Нет | NS/NRO | возможно | catalogue |
| QuickSettings | Нет | internet only | per control | возможно | adapter |
| Network | Нет | Да | probe/endpoint | Нет | network API |
| Controller | Да | Нет | battery | Нет | HID |
| Playtime | Да | Нет | per metric | select game | PDM |
| Notes | Да | Нет | search/index | Нет | storage |
| Profile | no profile only | Нет | name/avatar | select profile | account API |
| Gallery | Да | Нет | thumbnail | Нет | Album API |
| Transfers | Да | task-specific | unknown progress | source config | task registry |
| Update Center | Up-to-date=READY | Да | changelog | channel | release endpoint |
| Friends | Да | Да | metadata | OAuth scope | friends API |
| Music | Да | source-specific | metadata | playlist | audio engine |
| Alerts | Да | Nextendo event | sources | categories | event bus |

## 23. Правила компоновки и интеракции
- 1×1: ровно один primary answer и максимум одна подпись.
- 2×1: primary + один secondary block.
- 3×1: максимум три читаемых блока.
- 2×2: primary + 2–3 secondary или grid до четырёх.
- 3×2: dashboard до шести элементов, без уменьшения текста ниже типографического минимума.
- 2×3: вертикальная детализация до шести строк, важное сверху.
- Если не помещается — сокращать число элементов/текст, а не font size.
- Focus не перекрывает primary value; error различается glyph+text/shape, не только цветом.
- SVG semantic icons; artwork имеет gradient/overlay под текстом.
- Не использовать дорогой backdrop blur/full-screen redraw.
- A/Touch — primary action; B — back/cancel; D-pad — пространственная навигация. L/R/ZL/ZR только при видимом hint и без конфликта с глобальными shortcuts.
- Edit Mode принадлежит workspace editor: mini-app actions disabled.
- Touch/controller ownership использует общую arbitration logic.

## 24. Config и совместимость
Текущий WidgetConfig W1 хранит style/refresh/flags/itemCount. Перед расширением:
1. Старые W1 строки продолжают читаться.
2. Ввести W2 или keyed versioned extension.
3. Bit flags имеют документированную enum map.
4. Provider/global settings отделены от per-instance view preferences.
5. Секреты не помещаются в tile.data.
6. Миграция W1→W2 идемпотентна и покрыта тестами.
7. Unknown widget type сохраняется через Unsupported/unknownTypeCode.

## 25. Visual fixtures и тесты
Для каждого shipped Widget × Size создать 6 fixtures. Для каждого применимого размера — READY, LOADING, STALE, PARTIAL, EMPTY, OFFLINE, UNAVAILABLE, SETUP_REQUIRED, ERROR, FOCUSED, EDIT_SELECTED, DRAGGING, RESIZING, PENDING, REJECTED, TIMEOUT. Универсальный placeholder не заменяет видоспецифичный state.

Проверить 0/1/9/99/100/999/9999, большие GB, unknown total, длинные русские title/names/months/notes, единицы, unknown sensor, duplicate IDs, missing metadata/artwork, timestamp 0/future/timezone, empty successful collection и truncated list.

Автотесты: state reducer, provider lifecycle/cancel, config migration, view model per size, geometry/hitbox, D-pad focus, touch/controller ownership, queue/backoff, render fixtures, architectural guard no IO in draw.

Аппаратно: handheld/docked, sleep/wake, Joy-Con detach/attach, Pro Controller, SD unmount/reinsert, network off/on, system applet return, long session, low memory. CI не является hardware pass.

## 26. План реализации
**Wave A — audit десяти существующих:** найти production render/provider/config/actions; статус implemented/partial/mock/unavailable/not tested; изолировать WidgetFactory mocks; проверить реальные шесть layouts.

**Wave B — общий snapshot/state renderer:** WidgetSnapshot/Availability, общие Status/Empty/Error/Retry components; миграция по одному типу, не big-bang; fixtures, русская локаль, обе темы.

**Wave C — новые P0/P1:** Network Status, Controller Status, Playtime, Notes, Profile.

**Wave D — P2/P3:** Screenshot Gallery, Update Center, Downloads & Transfers, Music, Friends (после OAuth review), System Alerts (после event bus).

**Release gate:** подтверждённые источники; ноль mock values в production; все шесть размеров и применимые состояния проверены; действия подтверждаются источником; draw без I/O; W1 migration; CI green; hardware tests отмечены PASS/FAIL/NOT TESTED.

## 27. Архитектурное решение
Сначала довести десять существующих типов до надёжного контракта. Затем добавить пять локально реализуемых/подтверждаемых типов первой волны. Friends, Music и Transfers зависят от API/подсистем, которые нельзя объявлять готовыми только на основании UI state/mock model. Не добавлять все новые типы одним большим релизом.
