# DeskNX / Transwitch — AI handover

> **Важно: актуальный журнал и обязательный протокол обновлений находятся в [DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md).** Сначала читай его. Этот файл — подробный handoff-снимок на 2026-12-13, а SHA, список файлов и CI внутри него могут устареть. Приоритет у DEVELOPMENT_LOG.md и актуального GitHub exact-head состояния.

> **АКТУАЛЬНОСТЬ:** для актуального состояния, последних изменений, точных HEAD/CI и обязательной инструкции обновления сначала читай `docs/DEVELOPMENT_PROGRESS.md`. Этот handoff сохранён как исторический снимок и может содержать устаревшие SHA и следующий шаг. При расхождении приоритет у `DEVELOPMENT_PROGRESS.md` и текущего GitHub.

**Снимок состояния:** 2026-12-13  
**Репозиторий:** https://github.com/moroskinbiba-crypto/Transwitch  
**Назначение файла:** передача контекста следующему ИИ-агенту/следующему чату. Считать этот файл рабочим журналом состояния, а не утверждением о готовности проекта.

> Сначала прочитай этот файл целиком. Затем перепроверь GitHub: номера PR, HEAD SHA и CI могли измениться после даты снимка. Не проси пользователя повторить уже записанные требования. Продолжай работу самостоятельно, небольшими проверяемыми этапами. Не объявляй функцию готовой только потому, что проект компилируется.

---

## 1. Текущая Git-картина — проверено 2026-12-13

### Основная архитектурная ветка тем и storage

- **PR #89:** [Introduce independent Windows 98 and SOCOMA theme modules](https://github.com/moroskinbiba-crypto/Transwitch/pull/89)
- Ветка PR: `architecture/theme-modules-foundation-20261210`
- HEAD PR #89: `a759d4f322736a2e4058e10071b25489f45b7c67`
- Base PR #89: `design-system/glass-foundation-20261210`
- Состояние: **open, draft**; 34 изменённых файла; 45 коммитов.
- На точном HEAD `a759d4f3...` были успешны CI: Build DeskNX, Build experimental DeskNX HOME backend и Build Nextendo Online Overlay.

### Runtime/backend follow-up, построенный поверх PR #89

- **PR #90:** [Harden DeskNX backend lifecycle event handling](https://github.com/moroskinbiba-crypto/Transwitch/pull/90)
- Ветка PR: `runtime/backend-machine-idempotency-20261211`
- HEAD PR #90: `8aa7068c5d64ee1086ea0f5dd8ffaa5c5a953150`
- Base PR #90: `architecture/theme-modules-foundation-20261210` (ветка PR #89).
- Состояние: **open, draft**; 6 изменённых файлов; 31 коммит.
- PR #90 зависит от PR #89. Это stacked PR: сначала нужно разобраться с базовой веткой и порядком интеграции, а не сливать #90 непосредственно в `main`.

### Важные ограничения Git

1. Оба PR открыты как draft и не слиты в `main`. Не закрывать, не сливать и не менять base/head без необходимости и проверки всего графа веток.
2. Не переносить изменения напрямую в `main`.
3. Перед любым новым коммитом повторно получить актуальный HEAD ветки. Не использовать сохранённые SHA как будто они обязательно остаются последними.
4. PR #86 (виджеты) — отдельная старая ветка/цепочка PR, не считать её уже интегрированной в #89/#90. Её статус и граф зависимостей нужно проверять отдельно.
5. Ветка PR #90 уже включает базу PR #89. Не дублировать повторно те же изменения из PR #89 в #90.

---

## 2. Что реализовано в PR #89 (базовый слой)

### 2.1. Независимые темы

Добавлены статические модули тем:

- `include/desknx/ThemeModule.hpp`
- `include/desknx/ThemeVisualPolicy.hpp`
- `source/themes/ThemeRegistry.cpp`
- `source/themes/Windows98/Windows98Theme.cpp`
- `source/themes/SOCOMA/SocomaTheme.cpp`

Поддерживаются ровно две темы: `Windows98` и `SOCOMA`. Реестр даёт стабильные ThemeId, разрешает тему по legacy index и безопасно возвращает Windows 98 при неизвестном индексе. Темы возвращают DesignSystem, ThemeVisualPolicy, component style, color treatment, правила bevel и semantic chrome styles.

**Windows 98:** классические серые поверхности, raised/sunken bevel, квадратные углы, классическая панель/док.  
**SOCOMA:** тёмные glass surfaces, отдельные радиусы, более мягкие края, accent line/glow и elevation.

Общие экраны, состояние, layout, навигация, focus, touch/controller routing, данные виджетов и SDL renderer остаются в общем frontend core. В модулях темы нет SDL-вызовов и системного I/O.

Semantic theme roles уже применяются к общим компонентам и ряду экранов: header, workspace chrome, dock, Library, Settings, Tools, tile/widget shells, кнопки, launcher backdrop, typography tokens. Общий painter находится в `UiComponents`.

### 2.2. Storage control plane и generation leases

В `include/desknx/StorageControlPlane.hpp` добавлены/проверены:

- отслеживание mount generation;
- `matchesGeneration(expected)`;
- `beginCommitForGeneration(now, expected)`;
- статус `StaleGeneration`, который отвергает commit старого mount epoch.

В `source/main.cpp` commit path может принять ожидаемое поколение SD. При несовпадении generation commit отвергается. Фоновая persistence-работа settings/workspace/auxiliary файлов получает generation на этапе постановки job и проверяется на этапах записи/commit/publish.

Storage monitor уже содержит fail-closed логику: две последовательные ошибки `statvfs` переводят активную SD в unavailable, меняют generation и прекращают последующие commits. **Автоматического remount пока нет намеренно:** не все фоновые читатели и кэши поддерживают полную отмену/завершение по generation.

### 2.3. Документация и тесты PR #89

Добавлены/изменены документы:

- `docs/THEME_MODULE_ARCHITECTURE.md`
- `docs/DESIGN_SYSTEM.md`
- `docs/RELEASE_CONSOLIDATION_PLAN.md`
- `docs/STAGE1B_BUILD_PROVENANCE.md`
- `docs/STAGE3_STORAGE_WORKSPACE.md`

Добавлены/обновлены host tests theme modules, visual policy, design tokens, tile rendering и storage control plane. Ветку #89 считать архитектурным foundation, но не завершённой миграцией всего старого draw-кода.

---

## 3. Что реализовано в PR #90

PR #90 меняет шесть файлов:

1. `docs/BACKEND_RUNTIME_EVENT_MAP.md`
2. `docs/RELEASE_CONSOLIDATION_PLAN.md`
3. `projects/common/include/desknx/BackendMachine.hpp`
4. `projects/common/source/BackendMachine.cpp`
5. `source/main.cpp`
6. `tests/backend_machine_test.cpp`

### 3.1. BackendMachine — защита от повторных и запоздавших событий

Host-testable state machine укреплена следующими правилами:

- Повторные/неуместные `MenuClosed`, `AppExited`, `SleepFinished`, `BusyEnded` отклоняются и учитываются в dropped-event counter.
- Быстрый fallback на следующий HOME slot применяется только если закрывался `MenuState::Starting`, не для закрытия Homebrew applet.
- Повторный запуск menu/HB/app observation не перезапускает lifecycle timers.
- `BusyStarted`/Busy start не запускает повторный Busy-интервал; повторный Busy end не продлевает heartbeat deadline.
- Heartbeat timeout, пришедший во время Busy, не должен завершать живое меню.
- Команды запуска/закрытия/возврата принимаются только при видимом меню.
- Нулевой title ID отвергается.
- Homebrew path проверяется: должен быть `sdmc:/...`, без embedded NUL, без `..`, с расширением `.nro` (регистр не важен), с допустимой длиной.
- Новый принятый intent заменяет старый; Return/Close отменяют отложенный launch.
- Естественный выход предыдущей игры не удаляет явно выбранный в меню Title/Homebrew launch.
- HOME return, Power/Sleep, SD removal и watchdog recovery очищают ставшие недействительными отложенные intent.
- При SD removal очищается Homebrew intent и создаются действия остановки/восстановления меню согласно модели.
- После генерации `LaunchDeferredHb` путь Homebrew доступен исполнителю через `deferredHomebrewPath()`; тест проверяет, что путь сохраняется для копирования исполнителем после `MenuClosed`.

В `tests/backend_machine_test.cpp` добавлены сценарии для повторных lifecycle-событий, некорректных путей, конфликтующих intent, app-exit, HOME, SD removal, power, watchdog, Busy и deferred Homebrew payload.

### 3.2. Generation-safe публикация каталога и Nextendo cache в `source/main.cpp`

Каталог:

- Каждый catalogue scan получает снимок SD mount generation.
- Progress/final catalogue snapshot не должен публиковаться для уже устаревшего поколения.
- `publishCatalogue()` теперь делает потенциально большую копию vector до взятия mutex, затем под mount lock проверяет generation и делает быстрый `swap` под catalogue mutex.
- Порядок блокировок зафиксирован в комментариях: `storageCommitMutex -> catalogueMutex`. Не добавлять обратный порядок.
- Если catalogue mutex недоступен, публикация завершается fail-closed.
- Устаревший scan сохраняет последний валидный catalogue, выставляет stale/complete, чтобы Library не оставалась навсегда в состоянии scanning; состояние stale показывается в диагностике.

Nextendo signed cache:

- Cache read проверяет generation на границах чтения/валидации.
- Cached catalogue публикуется через generation-aware publisher под mount-transition lock, чтобы избежать окна между финальной проверкой и публикацией.
- Cache write использует generation-aware atomic persistence writer.
- Публикация network-fetched signed catalogue остаётся допустимой как сетевой результат; его SD cache write отдельно получает актуальное поколение.

### 3.3. Runtime event map

В `docs/BACKEND_RUNTIME_EVENT_MAP.md` описаны реальные владельцы production qlaunch/sysmodule событий:

- MenuReady / Heartbeat / Busy;
- LaunchTitle / LaunchHomebrew / ReturnToGame / CloseApp / PowerAction;
- HOME;
- Sleep / Wake;
- SD removal;
- MenuClosed / AppExited;
- watchdog timeouts;
- PendingOperationGate и holder teardown.

Документ содержит таблицу production event → существующий обработчик → возможное отображение в BackendMachine → side-effect boundary, затем список contract gaps и безопасный план интеграции Runtime A–D.

---

## 4. Что подтверждено CI

Последняя проверенная CI-картина на точном HEAD PR #90 `8aa7068c...`:

### PR #90

- **Build DeskNX**, run `48730825715`: success.
  - host backend state-machine tests: success;
  - pending runtime operation gate: success;
  - application lifecycle completion policy: success;
  - sleep/wake recovery policy: success;
  - native standalone NRO: success;
  - HOME library applet build: success;
  - standalone package/provenance upload steps: success.
- **Build experimental DeskNX HOME backend**, PR run `48730825792`: success.
  - host backend state-machine / pending operation / lifecycle / sleep-wake tests: success;
  - compatible libnx build: success;
  - Atmosphère libstratosphere build: success;
  - native NRO/library applet build: success;
  - target-aware hbloader build: success;
  - qlaunch backend build: success.
- Experimental backend push run `48730818562`: success.

### PR #89

На точном HEAD `a759d4f3...` были success:
- Build DeskNX;
- Build experimental DeskNX HOME backend;
- Build Nextendo Online Overlay.

**Ограничение:** эти результаты относятся к коммитам от 2026-12-11. Перед продолжением повторно проверь текущие head SHA и CI. CI не является проверкой физической Nintendo Switch.

---

## 5. Что НЕ сделано — не заявлять как готовое

### 5.1. BackendMachine ещё не стал production backend

Это главный архитектурный предел PR #90.

Production sysmodule по-прежнему управляется кодом в `projects/sSystem/source/main.cpp`:

- `g_BackendState` / `TransitionTo()`;
- `MenuLiveness` (heartbeat + Busy watchdog);
- `PendingOperationGate`;
- `PumpAppletMessages()`;
- `DrainMenuCommands()`;
- `HandleMenuClosed()`;
- holder/app lifecycle и Horizon/libnx side effects.

`BackendMachine.cpp` пока является host-testable policy component. Он **не подключён как единственный production state owner** в sysmodule. `projects/sSystem/Makefile` требует отдельной проверки/изменения для линковки common implementation; нельзя механически вызвать `Machine::OnEvent()` рядом с `g_BackendState` и получить две независимые state machine.

До production adapter/migration нужно сохранить то, что текущий pure model ещё не полностью описывает:

- AccountUid, launch flags и все параметры запуска Title;
- Homebrew argv и точную передачу NRO payload;
- external AM launch requests и background launch за открытым меню;
- разницу между HomebrewStarting и HomebrewRunning;
- результаты stop/join applet holder и ошибки teardown;
- приоритеты PendingOperationGate и ровно один release/cancel;
- Sleep request failure, reboot/shutdown vs sleep, richer wake recovery;
- реальный результат Horizon actions, а не только enum ActionKind.

Сначала — полный adapter contract + parity tests, затем однократное переключение canonical ownership. Не включать две watchdog/state owners одновременно.

### 5.2. SD lifecycle ещё не закрыт полностью

Generation guard в PR #89/#90 — частичная защита, не универсальная отмена I/O:

- `catalogue::Scan()` и вложенные функции в `source/catalog.cpp` всё ещё выполняют SD I/O: NRO directory walk, metadata/cache manifests и file writes. Старая операция может продолжить filesystem работу после смены mount generation, хотя финальная UI publication будет отвергнута.
- В `include/desknx/NroScanner.hpp` recursive directory walk пока не имеет cancellation/generation callback.
- Artwork / SteamGridDB, fonts и другие read-side workers требуют отдельного аудита stale completion, cancellation и shutdown.
- Widget providers должны не публиковать результат старого SD/catalogue/config revision после обновления или удаления widget.
- Требуется проверить shutdown/join всех worker до уничтожения mutex/services.
- Между отдельными generation checks и filesystem операции остаются окна; не считать это равнозначным полной транзакционной изоляции на физически извлекаемой SD.

**Не включать auto-remount**, пока каждый SD worker не имеет согласованного cancellation/quiesce contract.

### 5.3. Темы не прошли финальную визуальную приёмку

ThemeModule и semantic chrome foundation есть, но:

- legacy screen-specific draw logic в `source/main.cpp` ещё нужно последовательно извлекать из core в семантические роли модулей;
- нужны screenshot baselines 1280×720 для обеих тем, RU/EN, экранов, модалок, focus states и всех размеров widgets;
- проверить, что Windows 98 и SOCOMA визуально остаются разными темами, а не только палитрами одного layout;
- проверить доступность всех theme settings, touch geometry и controller navigation;
- проверить текст/локализацию и отсутствие SOCOMA-only строк в неподходящих контекстах.

### 5.4. Система виджетов не состоит из 21 готового виджета

Документы:

- `docs/WIDGETS_CATALOG_FULL_SPEC.md` — 21 тип;
- `docs/WIDGETS_IMPLEMENTATION_ROADMAP.md` — delivery contract/waves;
- `docs/WIDGETS_PRODUCT_SPEC.md` — продуктовая спецификация и матрицы.

21 тип = 10 существующих + 11 предложенных. Это **каталог/spec, не статус реализации**. PR #86 (отдельная draft-ветка) добавляет production slices Network Status (P0) и Controller Status (P1), snapshot/freshness архитектуру и часть существующих widget corrections. Даже 10 прежних виджетов не все завершены по всем шести размерам и всем состояниям.

В спецификации размеров: `1×1`, `2×1`, `3×1`, `2×2`, `3×2`, `2×3`. Каждый виджет должен честно различать Loading/Ready/Empty/Stale/Partial/Offline/Unavailable/SetupRequired/Error, где состояния применимы. Не выдавать Unknown за ноль, не использовать fake telemetry и не запускать widget через game/NRO path.

### 5.5. Уже обнаруженный конкретный widget gap

В текущем `source/main.cpp` Clock/Calendar draw paths всё ещё вызывают `std::time`, `std::localtime`, `std::strftime` во время отрисовки. `ClockSnapshot.hpp` содержит календарные pure metrics/tests, но не заменяет полноценный once-per-frame time snapshot. Следующая реализация Wave B должна вынести преобразование времени в bounded frame snapshot, сохранив системную локальную timezone и корректную смену даты/DST. Не выполнять системную работу или лишние преобразования в tile render loop.

---

## 6. Следующий план работ — приоритеты

Работать по порядку. Перед каждым этапом проверить текущее состояние кода, не полагаться только на этот handover.

### P0 — стабилизировать уже изменённые ветки

1. Перепроверить текущие HEAD PR #89/#90, base refs и exact CI. Проверить, не появились ли новые commits или конфликты.
2. Просмотреть diff PR #90 целиком на unintended behavior, в частности BackendMachine deferred-intent semantics, mutex lock order и catalogue/Nextendo publication.
3. Сохранить draft/stacked порядок; ничего не вливать в main.

### P0 — закончить SD worker lifecycle

1. Ввести явный scan context (generation + cancellation predicate) в `catalog::Scan()`, каталогные callbacks и recursive NRO scanner.
2. Проверять отмену по ходу directory traversal, NS metadata extraction и cache manifest rebuild; прерывать работу на смене generation.
3. Перед записью NRO metadata / directory stamp / game timestamp / catalogue caches применять безопасную persistence-стратегию с generation-aware commit. Не сохранять частичный manifest как валидный.
4. Для catalogue worker на отмене сохранять последний good snapshot, выставлять stale/complete и позволять повторный rescan.
5. Отдельно аудитировать SteamGridDB/artwork worker, fonts, Nextendo/network worker и widget providers. Нужны bounded cancellation, revision/generation check и discard stale completions.
6. После полного inventory добавить shutdown barrier: stop accepting work → cancel → join → destroy services/mutexes. Только после этого обсуждать remount.

### P0/P1 — backend event adapter, без преждевременной замены production owner

1. Сверить `BACKEND_RUNTIME_EVENT_MAP.md` с каждым реальным обработчиком `projects/sSystem/source/main.cpp`.
2. Закрыть contract gaps (launch metadata, hb argv, external AM requests, sleep failure/recovery, holder stop result, operation gate).
3. Создать sysmodule adapter: platform calls остаются в sysmodule; pure policy model не получает libnx handles, pointers или side effects.
4. Добавить parity tests для каждого event sequence и adversarial interleavings.
5. Переключать state ownership только после equivalence tests; один watchdog owner, одна canonical state machine. Затем build qlaunch и тесты на физической Switch.

### P1 — завершить тему-модули

1. Провести поиск всех theme-specific branches/legacy tokens в `source/main.cpp`.
2. Перевести оставшиеся screen surfaces и компоненты на semantic roles без изменения geometry/hitboxes.
3. Сделать screenshot fixtures для Windows 98/SOCOMA, RU/EN, 1280×720, focus/modal/widgets.
4. Исправить любые отличия, которые нарушают два отдельных дизайн-языка.

### P1 — виджеты Wave B/C

1. Сначала audit текущего PR #86 и графа PR #83/#85/#86; не делать слепой merge.
2. Затем завершать existing widgets: Clock/Calendar snapshots, Battery/System typed snapshots, Storage lifecycle, Recent/Playtime source, Favorites/Game Library revisioned snapshots, Nextendo expiry and Quick Settings command confirmation.
3. Затем P1 Notes/Profile/Playtime по реальным источникам.
4. P2/P3 (Screenshots, Update Center, Transfers, Friends OAuth, Music, System Alerts) только после privacy/resource/ownership contract.
5. Каждый виджет считать готовым лишь после data source + bounded snapshot + состояния + 6 размеров + inputs + persistence + tests + hardware check.

### P2 — workspace persistence / release readiness

- Стабильные workspace IDs и migration active selection без зависимости только от vector index/name.
- Старые DESKNX layout/marker форматы, backup/recovery, corruption tests.
- Hardware acceptance: SD removal/reinsert, sleep/wake, controller detach/reconnect, network loss, theme screenshots, all widget sizes, RU/EN, performance and worker shutdown.
- Build/package provenance/checksums и release checklist.

---

## 7. Постоянные правила проекта — не нарушать

### Платформа и графика

- Это **native Nintendo Switch C++/SDL2 NRO/HOME applet**, не React/WebKit/web launcher.
- Логическая поверхность: 1280×720, 16:9.
- Workspace: 6×3 grid, до 12 desktops, допустимы пустые cells.
- Tile footprints: 1×1, 2×1, 3×1, 2×2, 3×2, 2×3.
- Games, Homebrew NRO и Widgets — разные сущности. Widget никогда не проходит game/NRO launch path.
- Не создавать параллельный graphics/window/input engine.
- Никакого файлового/network/system I/O, statvfs, service polling или image decode в render loop.
- SDL texture creation/upload и font rasterization — только renderer thread, в пределах существующих бюджетов.
- Не добавлять fake values. `Unknown` не равен `0`; недоступное/неизвестное/устаревшее/пустое — разные состояния.
- Не показывать Sleep, Friends Online и другие действия/данные, если фактический runtime/auth capability отсутствует.

### Дизайн и взаимодействие

- Две отдельные темы: Windows 98 и SOCOMA; не смешивать визуальные языки.
- RU/EN обязательны; проверять кириллицу, перенос и обрезку UTF-8.
- Реальные handlers и реальные touch hitboxes. Не рисовать фальшивые элементы управления.
- Focus outline отделён от surface fill; фокус не должен заливать весь widget.
- Не менять размеры/позиции/hit targets при извлечении theme style без явной причины и регрессионных тестов.

### Рабочий процесс

- Сначала изучить существующий код и тесты; затем планировать маленькие зависимости; затем менять.
- Учитывать backwards compatibility persisted data; неизвестные поля/kinds нельзя молча удалять.
- Не выполнять массовые refactor/merge без проверки последствий.
- После изменения запустить релевантные host tests, native CI и проверить exact commit SHA.
- Отдельно обозначать: CI success, emulator/device testing, physical Switch testing. Не смешивать эти статусы.
- Не сообщать пользователю о внутренних целях и длинном плане без просьбы; основной результат — работа и конкретный статус.

---

## 8. Первое действие следующего чата

1. Открыть этот файл из ветки `runtime/backend-machine-idempotency-20261211`.
2. Проверить актуальные PR #89 и #90, их head/base, список последних commits и CI runs.
3. Сверить фактический код с разделами 3 и 5; если код изменился — обновить понимание и этот handover.
4. Начать с P0 SD worker cancellation в `source/catalog.cpp` + `include/desknx/NroScanner.hpp`, предварительно изучив тесты `tests/nro_scanner_test.cpp` и cache persistence functions. Это следующий конкретный engineering task; не начинать массовый theme refactor параллельно.
5. Не считать production BackendMachine integration завершённой; PR #90 пока только готовит policy component и описывает безопасный путь.

**Главное:** продолжать развитие Transwitch как надёжного нативного launcher для Switch. Не подменять реальные функции спецификациями, не путать подготовленный архитектурный слой с полной интеграцией и не жертвовать сохранностью данных/стабильностью ради быстрого merge.
