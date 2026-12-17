> **HISTORICAL SNAPSHOT (2026-11-15):** This changelog records past repository states. It is not the active development log. Nextendo/overlay entries describe a retired integration and must not be reimplemented. Current truth: `docs/DEVELOPMENT_PROGRESS.md`, `docs/RELEASE_CONSOLIDATION_PLAN.md`, and the active product/widget specs.

# DeskNX / Transwitch — журнал работ агента

> Это точка продолжения для следующих чатов. Перед новыми изменениями прочитать этот журнал и проверить актуальный main. Добавлять записи ниже, не перезаписывая историю. Успешная компиляция не является доказательством работы на физической консоли.

## Текущее состояние на 15 ноября 2026

- Репозиторий: moroskinbiba-crypto/Transwitch
- Ветка: main
- Базовый commit перед текущим циклом: 2eaff6522a339c21c27a54f20dfdbb3bfcddfc0b
- Три CI-сборки на базовом commit завершились успешно:
  - Build DeskNX: https://github.com/moroskinbiba-crypto/Transwitch/actions/runs/43740538559
  - Build Nintendo Switch NRO: https://github.com/moroskinbiba-crypto/Transwitch/actions/runs/43740538605
  - Build experimental DeskNX HOME backend: https://github.com/moroskinbiba-crypto/Transwitch/actions/runs/43740538717
- Экспериментальный артефакт: DeskNX-system-experimental, artifact ID 14173015202, размер 3,849,914 bytes. Это подтверждает сборку/упаковку, но не runtime-совместимость.
- Hardware-проверки в docs/COMPAT.md не отмечены как выполненные. Не использовать system HOME override как повседневную замену HOME до полного smoke-test и проверенной процедуры отката.

## Важные архитектурные выводы аудита

1. В репозитории есть несколько разных UI/build paths:
   - src/App.tsx + romfs/ — React/Web UI, упаковываемый через Vite.
   - src-switch/main.cpp + Makefile.switch — standalone NRO-хост для offline WebKit UI.
   - source/main.cpp — intended production native HOME UI: implements protocol IPC, heartbeat, input/touch, catalogue and launching; it must be compiled into system library applet.
   - projects/DeskNXMenu/source/main.cpp — simplified prototype UI entry point; release must exclude it while linking source/main.cpp.
   - src-switch/main.cpp — standalone web runtime host.
2. HOME applet must use source/main.cpp plus supporting source/*.cpp and projects/DeskNXMenu/source/*.cpp (excluding the prototype main.cpp). The Makefile VPATH order matters because both directories contain a main.cpp. Standalone WebKit shell and C++ HOME applet are different UI paths.
3. Production persistence реализован непосредственно в source/main.cpp:
   - layout: sdmc:/switch/DeskNX/layout.tsv + layout.tmp + layout.bak;
   - active desk: active-workspace.dat + .tmp + .bak;
   - appearance: settings.ini + .tmp + .bak;
   - launch history: recent.tsv + .tmp + .bak.
   - source/PersistenceStore.* — отдельный JSON-модуль с round-trip host test; production HOME UI source/main.cpp сейчас его не вызывает. projects/DeskNXMenu/source/LayoutStore.* относится к prototype entry point, который исключён из release.
4. System backend использует отдельные projects/sSystem lifecycle / ECS / hbloader компоненты. Нужна runtime-проверка запуска, возврата из игры/NRO, sleep/wake и recovery на железе.

## Ранее сделанные изменения (до текущего цикла)

- 7f09ac3840819970cbfda8e51f9f7a34c0d25870: очищены ошибочные JSON response-хвосты в 56 файлах; восстановлены workflow и scanner fixes.
- 66149fb9df6ed0798ebb087d3bc9392fc376c42a: свой JSON parser/serializer для persistence при -fno-exceptions, добавлен round-trip test.
- 81f0bee86960281fdbdc48e90aeea88d91cb3538: исправлен include path persistence test.
- 77887738d77041d7a5d51e5dbff16d139663ebe7: SteamGridDbCache избавлен от nlohmann JSON/exception dependency.
- 8393a200068ba438ef2846741bd134a86f91af69: исправлен duplicate main.cpp в HOME applet Makefile.
- 2eaff6522a339c21c27a54f20dfdbb3bfcddfc0b: выровнены input/focus API applet и debugPrintf.
- CI уже содержит host tests модели, IPC, backend state machine, installer rollback, workspace/grid interactions и persistence JSON round-trip.
- На последнем CI прошли standalone NRO, DeskNX menu applet, Atmosphère libstratosphere, hbloader, qlaunch backend и упаковка system bundle.

## Текущий цикл — 15 ноября 2026

### Подтверждённые проблемы до исправления

- .gitignore имел в конце сериализованный JSON-фрагмент {"content": ...}.
- В Git отслеживались Vite machine-cache файлы .vite/deps/_metadata.json и .vite/deps/package.json, а также устаревший локальный desknx-release.zip.
- HOME Makefile исключал полноценный source/main.cpp и выбирал упрощённый prototype projects/DeskNXMenu/source/main.cpp без backend IPC, heartbeat и рабочего touch handler.
- В проекте несколько persistence реализаций. Форматы и пути нельзя объединять без трассировки production call sites и миграционных тестов.

### Первый этап — repo hygiene и точность документации

В этом commit:
- очищен .gitignore;
- удалены отслеживаемые .vite cache и устаревший ZIP;
- добавлен scripts/check-repo-hygiene.sh;
- проверка hygiene включена в три Actions workflow;
- README и HOME integration docs исправлены: production source/main.cpp реально входит в HOME applet; prototype main исключён.
- добавлен этот журнал работ.

Проверки после commit вынесены в отдельную запись ниже.

### Следующие задачи (приоритет)

1. P0 — завершить проверку experimental HOME backend: ECS register/unregister, HOME lifecycle, повторный возврат из игры и sleep/wake.
2. P0 — добавить host tests для production parser/layout recovery/settings/history backup recovery и проверок fsdevCommitDevice fail points.
3. P1 — проверить installer/uninstaller при прерывании на каждом шаге, повторное выполнение и безопасное обновление без потери резервной копии.
4. P1 — профилировать catalogue/artwork pipeline по времени и памяти; проверить lazy decode и texture eviction под Switch memory budget.
5. P1 — аудит touchInput/keyInput: edge cases multi-touch, drag/drop, modal focus, controller/touch handoff, управление пустыми ячейками.
6. P2 — закрепить toolchain refs вместо плавающего devkitpro/devkita64:latest только после сравнения версий и совместимости.
7. Hardware smoke test: cold boot, HOME open, launch title, HOME from game, launch NRO, HOME from NRO, repeated loops, sleep/wake, recovery. Записать HOS/Atmosphère/libnx/build ID и результат.

## DeskNX UX, NACP titles and diagnostics — 18 November 2026

- Рабочая ветка: `fix/deskux-polish-russian`. Изменения выполняются отдельными коммитами; в `main` пока не вносились.
- Устранена причина ID-only названий на HOS 21+: HomeNX нормализует raw-DEFLATE NACP title block формата TitlesDataFormat=1 (32 language slots) перед вызовом libnx; Transwitch получил совместимый нормализатор и host test.
- NACP/NRO artwork cache теперь принимает JPEG и PNG. Добавлены агрегированные и покарточные диагностические события по успешности metadata/name/icon resolution.
- Поиск больше не делает синхронный BUSY IPC round-trip перед `swkbdShow`: heartbeat остаётся отдельным потоком. Добавлены измерения `swkbdCreate` и полного времени показа клавиатуры.
- Виджеты получили разные компоновки для 1×1, 2×1/3×1 и 2×2/3×2. Исправлен расчёт количества дней в месяце для календаря.
- Добавлены русский интерфейс (по умолчанию), сохранение языка и стиля значков, три встроенных векторных обработки системных значков (Classic, Tabler-inspired outline, Material-style filled).
- SD-пакет теперь загружает Noto Sans, Open Sans и Noto Sans Mono с лицензиями SIL OFL. Шрифты содержат кириллицу.
- Расширено логирование раскладки, активного рабочего стола, истории, состояния кэша и времени сканирования медиапроводника. Вызов системного Nintendo Album applet измеряется отдельно; сам applet остаётся внешним компонентом Horizon.
- Аппаратная Switch-проверка обязательна. CI/host tests не подтверждают runtime на консоли, время запуска системной галереи, качество шрифтов на экране или фактическое отображение иконок.

## Формат следующих записей

Для каждого завершённого этапа записывать дату, commit SHA, список файлов, причину, тесты/CI со ссылками, открытые риски и hardware checks (passed / not run). Предыдущие записи не удалять.


## Уточнение production HOME entry point — 15 ноября 2026

В ходе аудита фактического build path обнаружено, что предыдущая запись о том, что source/main.cpp является неиспользуемой legacy-реализацией, была неверной. Это полноценный system-applet UI: в нём реализованы MenuReady, heartbeat, backend IPC, запуск Title/NRO, события, сенсорное управление, рабочие столы, фон/шрифты/иконки и диагностика. Упрощённый projects/DeskNXMenu/source/main.cpp не содержит этих протокольных вызовов; его onTouchEvent — заглушка. Исправление Makefile должно выбирать production source/main.cpp и исключать prototype entry point. Добавлен guard script, который проверяет оба набора символов и порядок VPATH.


## Запись работ — 15 ноября 2026 (продолжение)

### Commit 57400126dd42e7201cf6bd5bfa1b4903177a8102 — repo hygiene

- Очищен .gitignore от сериализованного JSON-хвоста.
- Удалены tracked generated files: .vite/deps/_metadata.json, .vite/deps/package.json, desknx-release.zip.
- Добавлен scripts/check-repo-hygiene.mjs (затем заменён на bash-версию из-за отсутствия Node в devkitPro container).
- README и docs/HOME_INTEGRATION.md получили уточнение build paths.
- Workflow проверка была изначально ошибочной из-за отсутствия Node в контейнере; не считать этот commit прошедшим CI.

### Commit 35e3cc9af66b7157c87399dd8b7736cf96e3aae4 — временная проба persistence prototype

- Начата интеграция WorkspaceFileStore в projects/DeskNXMenu/source/main.cpp.
- После дальнейшего аудита выяснилось, что это prototype entry point, а не production HOME UI; он не содержит IPC/heartbeat/запуска приложений. Его изменения отменены следующим переключением build path. Не ориентироваться на этот commit как на актуальную реализацию.

### Commits 0024467ca3846bad7fd87cd681f5fc1cedd02642 и 228f4d67fee11866c6a26ff8e1b1d33d18d91bb5 — CI hygiene

- Проверка переведена с Node script на scripts/check-repo-hygiene.sh.
- git ls-files запускается с точечным -c safe.directory="$PWD" для чтения индекса Docker checkout; глобальная Git security policy не отключается.
- Проверка hygiene и guard production entry point выполняются до компиляции.
- Run 43746917772: Build DeskNX success; run 43746917774: standalone NRO success. Backend run был отменён новым commit.
- Причина первых CI failures: Node отсутствовал в контейнере; затем Git отказал из-за dubious ownership. Исправлено.

### Commit 2f9546499811b874c04c4690d287677c7b99443d — важное исправление HOME build path

- projects/DeskNXMenu/Makefile теперь задаёт SOURCES := ../../source ./source и помещает COMMON_CPPFILES (включая production source/main.cpp) перед menu modules.
- Prototype projects/DeskNXMenu/source/main.cpp исключён через filter-out main.cpp.
- Добавлен scripts/check-home-applet-entrypoint.sh; проверяется наличие system IPC/heartbeat/title/NRO launch/touch handling.
- README и docs/HOME_INTEGRATION.md исправлены.
- CI: [Build DeskNX run 43747357944](https://github.com/moroskinbiba-crypto/Transwitch/actions/runs/43747357944) — success; [NRO run 43747357968](https://github.com/moroskinbiba-crypto/Transwitch/actions/runs/43747357968) — success. Это подтверждает компиляцию выбранного build path; physical Switch не тестировался.
- Experimental backend run 43747358014 был на стадии Build Atmosphere libstratosphere и позже был superseded/cancelled.

### Commit 43a8a41c49399e3f82b41a7d02d67895973bf583 — durable SD commit

- source/main.cpp: добавлен commitSdCard() на основе fsdevCommitDevice("sdmc").
- Для settings, recent history, active-workspace marker и layout выполняется commit temp file до atomic rename и commit нового состояния после rename.
- Layout publish commit failure блокирует дальнейшую перезапись и сохраняет layout.bak как last-known-good copy.
- CI на этом commit: [Build DeskNX 43748271652](https://github.com/moroskinbiba-crypto/Transwitch/actions/runs/43748271652) и [NRO 43748271725](https://github.com/moroskinbiba-crypto/Transwitch/actions/runs/43748271725) — success; backend workflow отменён при появлении следующего commit.

### Commit 2896a1f4bf2f02e17d4dc0b7436a99860132e603 — recovery fallback

- loadLauncherSettings() пытается settings.ini и settings.bak.
- loadHistory() пытается recent.tsv и recent.bak; malformed/oversized files не загружаются в live state.
- loadActiveWorkspaceState() пытается active-workspace.dat и .bak, принимая только marker, проходящий parseActiveWorkspaceState against loaded workspaces.
- backupBrokenLayout() фиксирует rename испорченной раскладки через fsdevCommitDevice.
- В scripts/check-home-applet-entrypoint.sh добавлена статическая защита наличия durable SD commit и backup fallback.
- CI после этого commit: runs 43748420562 (NRO), 43748420602 (DeskNX), 43748420582 (experimental backend) — ожидают завершения на момент записи.
- Hardware проверки: NOT RUN; необходим Switch с настроенной Atmosphère и возможностью восстановить stock qlaunch.



## Диагностика раннего падения на реальной консоли — 15 ноября 2026

### Подготовлен commit с ранним журналированием (после hardware failure report)

Проблема: пользователь сообщил, что DeskNX закрывается на физической Switch, но
`switch/DeskNX` и диагностические файлы не создаются.

Аудит выявил пробелы:
- system backend создавал `daemon.log` только после инициализации всех сервисов;
- HOME UI создавал `diagnostics.log` только при успешном mount SD и не создавал файл
  непосредственно в `Diagnostics::Initialize`, а ждал первого последующего события;
- если процесс падал до этих точек, SD оставалась без диагностических следов.

В текущем изменении:
- переносится mount SD системного backend сразу после успешного `sm::Initialize` и
  `fsInitialize`, до остальных системных сервисов;
- каждый вызов `RecordInit` сразу пишет Result-код и критичность в `daemon.log`;
- ранние ошибки `sm`, `fs` и mount SD выводят короткий breadcrumb в kernel debug output,
  поскольку записать на SD до монтирования невозможно;
- `Diagnostics::Initialize` сразу создаёт `diagnostics.log` и marker
  `logger_ready`, чтобы подтвердить вход в main() и успешное монтирование SD;
- backend log flush перед закрытием файла.

CI и физическая проверка для этого изменения: NOT RUN на момент создания записи.
Остающийся риск: падение до выполнения системного init callback либо до монтирования SD
по-прежнему не может оставить файл на карте; тогда нужны Atmosphère crash report и код ошибки.


### Итог аудита и CI — commit 3fc11bf + 5e16a64

- Подтверждённый root cause: в `Makefile.switch` передавался `--romfsdir`, но не `--nacp`/`--icon`/`--romfs`. `elf2nro` в таком случае выполнял ранний выход и не писал ASET. Оба старых NRO (208896 bytes) не содержали ни NACP, ни RomFS.
- Исправление: `--nacp=$(OUTPUT).nacp` + `--romfsdir=$(TOPDIR)/romfs`; `build.yml` теперь перестраивает Vite UI и RomFS, как и отдельный NRO workflow.
- Добавлен `scripts/check-nro-assets.py`; оба workflows падают, если в NRO нет NRO0, ASET v0, непустого NACP или RomFS, либо секции выходят за границы файла.
- Реальный скачанный артефакт commit 5e16a64: NRO 2526432 bytes; ASET найден; NACP 16384 bytes; RomFS 2288808 bytes; end-offset RomFS точно совпадает с размером файла. В RomFS обнаруживается имя `index.html`.
- CI: [Build DeskNX 43754783292](https://github.com/moroskinbiba-crypto/Transwitch/actions/runs/43754783292) — success; [Build Nintendo Switch NRO 43754783303](https://github.com/moroskinbiba-crypto/Transwitch/actions/runs/43754783303) — success; script validation passed in both.
- Runtime NRO теперь пишет `diagnostics.log` из libnx `userAppInit`, а затем пишет каждый этап HID/applet mode/RomFS/webOfflineCreate/WebKit. Неверный bare `index.html` fallback удалён; конфиг WebCommonConfig обнуляется до заполнения; неиспользуемые PSM/PDMQRY init calls убраны.
- Изменения runtime/source и README/diagnostics docs находятся в commit `5e16a64ae21cfb4f8c984f364c0eb621d091314f`. В исходном commit `3fc11bfb054c9d64b7982b2c63dd5811dd2c8adf` закрыт основной packaging bug.
- Hardware test: NOT RUN после этих исправлений. Не утверждать, что запуск на Switch подтверждён, пока пользователь не проверит новый NRO.



## Полный аудит UI, каталога и производительности — 17 ноября 2026

### Каталог игр и обложки
- `source/catalog.cpp`: разделены проверки кеша названия и кеша изображения. Наличие корректного имени больше не пропускает чтение NACP, если обложка отсутствует или повреждена.
- Названия-заглушки вида Title ID / `Game <Title ID>` не считаются валидными метаданными и не закрепляются в постоянном кеше; при повторном сканировании выполняется повторная попытка получить название из NACP.
- JPEG-кеш проверяется до использования; повреждённый кеш удаляется и запрашивается заново. Сохранено ленивое декодирование и ограничение загрузки новых текстур на кадр.
- Существующий рендер обложек оставлен без переписывания: плитка заполняется изображением, подпись располагается поверх полупрозрачной плашки.

### Задержки и сохранение рабочих столов
- Переключение рабочего стола с геймпада, вкладки и селектора больше не вызывает синхронную запись сразу при каждом изменении фокуса: сохранение маркера откладывается на 550 мс после последнего переключения.
- Маркер рабочего стола публикуется атомарно и теперь требует один SD commit вместо двух. Предыдущий маркер сохраняется как резервная копия.
- Добавлен снимок последнего сохранённого маркера. Если layout и активный рабочий стол не изменились, повторная запись и commit пропускаются. Это также устраняет ненужные записи маркера при обычном сохранении плиток.
- При ошибке SD сохранение повторяется после паузы; полное сохранение раскладки перед запуском игры и при штатном завершении оставлено синхронным, чтобы не терять изменения.
- PDM playtime-запросы остаются вне навигационного кадра: запрос выполняется отдельным потоком после debounce выбора.

### Главное меню и инструменты
- В нативном HOME-интерфейсе верхняя панель приведена к четырём действиям: Gallery, Settings, Pads и Tools. Остальные действия вынесены в отдельную сетку Tools 3×2: App Library, Recent, Power, Edit Mode, Widgets и Rescan Library.
- Обновлены геометрия карточек, сенсорные hitbox и навигация с контроллера; для Tools добавлена отдельная пиктограмма.
- Убраны видимые заголовки DeskNX / Your Console / Your Space. Вместо брендинга в верхней части отображается текущий профиль. Системный виджет на рабочем столе теперь показывает версию прошивки, а не дублирует инструменты.
- Видимые подписи в React Diagnostics, настройках размещения и mock-каталоге приведены к Transwitch. Внутренние идентификаторы, имена директорий и формат старых конфигов не переименовывались ради совместимости.

### Профили и запуск игр
- Добавлен нативный список пользователей консоли с отображением nickname, выбранного профиля и переключением с тачскрина или контроллера.
- Для HOME applet используется `AccountServiceType_System`, для standalone-контекста — `AccountServiceType_Application`. Сервис и список пользователей инициализируются один раз, а после ошибки повторная попытка делается при открытии селектора, не каждый кадр.
- В системном режиме выбор отправляется через существующую IPC-команду `SelectUser`; UID становится текущим для последующих запусков.
- Перед запуском читается NACP `startup_user_account`: если приложение самостоятельно управляет выбором пользователя, передаётся `LaunchFlagNoPreuser`; в остальных случаях используется выбранный UID. Повторный выбор игрока перед каждым запуском не вызывается.

### Галерея обоев и оформление
- Нативный выбор фона теперь умеет переключаться между SD media library и Nintendo Album (`sdmc:/Nintendo/Album`). В корне медиатеки и альбома есть явный переключатель; X на контроллере и соответствующая сенсорная кнопка переключают источник.
- Разрешены только JPG/JPEG/PNG из двух указанных корней; пути с `..` и прочие каталоги не принимаются. Шрифты и пользовательские icon packs остаются в media library.
- В React customizer добавлен выбор локального изображения, проверка размера и типа, уменьшение до 1600×900, JPEG-сжатие и превью перед применением.
- В нативном интерфейсе расширена палитра до 12 акцентных цветов и добавлены темы Emerald, Rose и Arctic. В web-настройках доступны девять тем. Диапазон акцентов синхронизирован между моделью, сериализаторами и парсерами C++/TypeScript.
- В `tests/model_test.cpp` добавлена проверка сериализации/чтения верхней границы палитры (акцент и цвет плитки 11).

### Архитектурная граница
- Реальный каталог NS, запуск игр и выбор системного профиля находятся в нативном HOME library applet + system backend. Использована совместимая с текущим IPC/libnx реализация; HomeNX служил референсом поведения.
- Standalone NRO по-прежнему является офлайн WebKit-хостом React UI. В `src/services/switchHardwareService.ts` явно указано, что hardware bridge отсутствует и его вызовы используют mock fallback. Поэтому React-профили и браузерная галерея локальны и сами по себе не являются мостом к системным аккаунтам/NS. Для реального системного управления нужен HOME applet и совместимый system backend.
- Нативная галерея обоев поддерживает изображения, не видео. Nintendo Album должен быть доступен на SD-карте; наличие конкретной папки зависит от того, где консоль хранит Album.

### Повторная проверка
- CI на commit `4db11f84`: Build DeskNX и Build Nintendo Switch NRO — success; пройдены npm/Vite build, tile contract, host model/layout/catalog tests, IPC/protocol/state-machine tests, recovery tests, gesture tests, HomeNX workspace adapters, standalone NRO и HOME library applet build.
- CI на commit `ba671203`: Build DeskNX и Build Nintendo Switch NRO — success.
- CI на commit `51d29937`: Build DeskNX и Build Nintendo Switch NRO — success. Это включает однократный SD commit маркера рабочего стола.
- После дополнительного пропуска неизменившегося маркера и очистки видимых mock/UI-строк запущены новые сборки для актуального HEAD; их итог фиксируется отдельно после завершения workflow.
- Проверка на физической Nintendo Switch не выполнялась в рамках этого изменения. Успешная CI-компиляция не подтверждает runtime-поведение на конкретной прошивке/CFW.


## Диагностика вылета при запуске игры — 18 ноября 2026

### Что показали пользовательские логи
- Нативная SDL-сессия действительно доходит до \`launch.requested\` и \`standalone_ns_init rc=0\`; последняя запись перед завершением — \`game_request_begin\` для Title ID \`010015F005C8E000\`. В этом фрагменте нет \`game_request_end\`, поэтому он не доказывает, что приложение аварийно завершилось: запрос мог передать управление запускаемой игре. Для однозначного вывода нужен результат запуска/следующая запись после возврата.
- В этих же данных есть другой поток записей \`standalone\` с \`romfs_init\`, \`web_offline_create\`, \`web_show_begin/end\` и \`libnx_exit orderly_exit=1\`. Это отдельный WebKit-wrapper (\`src-switch/main.cpp\`), а не SDL launcher (\`source/main.cpp\`). Их нельзя считать одной последовательной сессией.
- Значения \`applet_type=0\` соответствуют \`AppletType_Application\`; libnx разрешает этому типу applet вызывать \`appletRequestLaunchApplication\`. Публичная функция принимает \`AppletStorage*\`, а не \`AccountUid*\`.

### Исправление
- В standalone-ветке \`source/main.cpp\` удалена ошибочная передача \`AccountUid*\` в \`appletRequestLaunchApplication\`. Вызов теперь соответствует libnx: \`appletRequestLaunchApplication(id, nullptr)\`.
- Standalone-ветка больше не закрывает NS-сессию через \`nsExit()\` после одной попытки запуска: эта сессия инициализируется при старте и используется каталогом. При ошибочном запросе каталог не должен оставаться с флагом «NS готов», но уже закрытым сервисом.
- Добавлены отдельные события \`applet_launch_request_begin/end\`, Title ID, applet type, код результата и явная политика пользователя \`system_preselected\`. Выбор UID доступен в интеграции HOME applet/backend; standalone использует предвыбранного системой пользователя.
- Добавлена цель \`make -C projects/DeskNXMenu standalone-check\`: CI дополнительно компилирует C++-источники без \`DESKNX_SYSTEM_APPLET\`, чтобы проверять ветку standalone, которая раньше не компилировалась стандартной сборкой HOME applet.

### Ограничения проверки
- Пользовательские логи относятся к запуску до фиксов debounce/сокращения SD commit и до текущего патча API; они фиксируют реальные задержки при множественных синхронных записях.
- Патч не может подтвердить запуск игры на реальном устройстве. До нового прогона на Switch нельзя считать проблему runtime закрытой. Если новый лог заканчивается на \`applet_launch_request_begin\`, запрос не вернулся; если есть \`applet_launch_request_end\`, код результата укажет, отклонила ли его система.
- Отдельная проверка standalone-ветки CI — это компиляция нативных источников, а не новый install-ready standalone NRO. Стандартный \`DeskNX.nro\` workflow по-прежнему собирает WebKit wrapper.


## Запись работ — 18 ноября 2026: перенос архитектуры HomeNX IconStreamer

Рабочая ветка: `port/homenx-async-icon-streamer`.
База: `16594497ca8586115898b5a274826798ddb1e81c` (main).
Референс HomeNX: `63205f0d2ad855822ed9f3c5c3201d4bd6245505` (master).

### Изменения

Файл: `source/IconCache.hpp`.

- Синхронные `stat()`, проверка заголовка, `IMG_Load()` и декодирование изображения удалены из пути `get()`, вызываемого отрисовкой.
- Добавлена одна фоновая SDL-служба с низким приоритетом для поиска файла, чтения, проверки размеров и декодирования.
- Результат передаётся в ограниченную очередь RGBA-изображений; создание SDL_Texture и освобождение GPU-ресурсов остаются в render thread.
- За один кадр загружается не более одной новой текстуры.
- Очередь запросов ограничена 48 элементами, очередь готовых изображений — двумя результатами; это ограничивает накопление CPU-side RGBA-буферов.
- GPU-кэш ограничен 64 текстурами и расчётным бюджетом 32 MiB, вытеснение выполняется по LRU.
- Смена icon pack увеличивает generation, сбрасывает старые очереди и не блокирует UI ожиданием декодера.
- Сохраняются проверки JPG/PNG, верхний лимит 1024×1024 и 2 MiB на сжатый файл; пользовательские файлы icon pack не удаляются при ошибке.
- При отсутствии или медленной загрузке изображения плитка сразу остаётся интерактивной и показывает прежний placeholder.

Архитектурный референс: HomeNX `projects/menu/src/launcher/IconStreamer.cpp` и `AppListLoader.cpp`. Реализация адаптирована под SDL2 и существующую модель текстур Transwitch; nxui/GPU-классы HomeNX напрямую не подключались.

### Проверки и ограничения

- Изменение внесено в отдельную ветку, main не изменён.
- Ожидается PR CI: host tests, standalone NRO compile, production HOME applet compile и native standalone compile-check.
- На момент записи cross-build и тесты на физической консоли ещё не подтверждены.
- Следующий обязательный тест на Switch: быстрый проход по 40–60 плиткам, повторная навигация, смена icon pack, холодный запуск без сети, длительная работа и возврат из игры.
- Бюджет 32 MiB — консервативный учёт размеров RGBA-текстур, а не точный замер выделений GPU-драйвера. Он требует измерения на железе.
- Очередь ограничивает накопленные результаты, но декодер всё ещё может временно выделять память SDL_image при обработке одного файла.


## Исправление CI — 18 ноября 2026: очистка устаревшего поля IconCache

- После перехода на асинхронную очередь путей поле `resolvedPaths_` больше не существует, но его очистка осталась в `shutdown()`.
- Cross-build HOME applet обнаружил это на этапе компиляции: `source/IconCache.hpp:120:9: error: 'resolvedPaths_' was not declared in this scope`.
- Удалён единственный устаревший вызов. Поведение очередей, worker thread и жизненного цикла текстур не менялось.
- До повторного успешного cross-build эту ветку нельзя считать собирающейся; запуск на Switch после этой правки ещё не подтверждён.


## Проверка пользовательских логов и CI — 18 ноября 2026

### Результат cross-build после фикса
- Коммит фикса: `5ac6eacaae678ca5b770c2f89064a369cef02088`; запись в changelog: `b303741d257d9ed8f62ce529f6acb453807c09eb`.
- PR workflow `Build DeskNX`, run `44252212096`: **success**. Успешно скомпилированы production HOME library applet и native standalone launch path; все host tests и упаковочные шаги прошли.
- Workflow `Build Nintendo Switch NRO`, run `44252212151`: **success**. Это отдельная сборка WebKit wrapper; её успех не проверяет нативный SDL IconCache.
- В первом прогоне HOME applet build падал на оставшемся `resolvedPaths_.clear()` в `IconCache::shutdown()`; ссылка удалена. Ошибка исправлена и повторная сборка прошла.
- Switch runtime и Atmosphère crash stability не подтверждены — cross-build не заменяет тест на реальной консоли.

### Разбор предоставленных логов
- `applet_type=0 is_applet=0` означает, что NRO запущен как Application, не в Album applet mode.
- `web_offline_create rc=0` и первый `web_show_end rc=0`, затем `libnx_exit orderly_exit=1` показывают успешное создание offline WebKit page и штатный возврат из `webConfigShow()` в этой сессии.
- Во второй и третьей сессиях лог заканчивается на `web_show_begin`; без `web_show_end` неизвестно, вернулся ли вызов. Сам по себе этот фрагмент не содержит Atmosphère fatal code/report и не доказывает аварийное завершение.
- Эти метки относятся к `src-switch/main.cpp` — standalone WebKit host. Они не относятся к `source/main.cpp`, SDL renderer или новому worker в `source/IconCache.hpp`.
- Чтобы подтвердить конкретный Atmosphère crash, нужен fatal report / код ошибки из экрана Atmosphère и совпадающие по времени `diagnostics.log*`. Не маркировать runtime-проблему закрытой по одному этому фрагменту.


## Исправление неверного standalone build target — 18 ноября 2026

### Что было неверно
- `make` собирал `src-switch/main.cpp`, который открывал HTML через `webOfflineCreate()` и `webConfigShow()`.
- Полноценный native SDL2 launcher уже находился в `source/main.cpp`, но в standalone target он не попадал. Он использовался HOME library applet и compile-only проверкой.
- Поэтому пользовательский журнал с `web_show_begin/end` был журналом WebKit wrapper, а не native launcher. Это расхождение возникло из-за неправильной точки входа сборки.

### Исправлено в native-only cutover
- Root `Makefile.switch` теперь компилирует production `source/*.cpp` и линкует SDL2, SDL2_image, SDL2_ttf, libcurl и libnx в самостоятельный `DeskNX.nro`.
- Удалён WebKit entry point `src-switch/main.cpp`, React/TypeScript UI, Vite/npm toolchain, JS lockfiles и сгенерированный HTML/JS/CSS RomFS.
- NRO больше не содержит website RomFS; проверка `scripts/check-nro-assets.py` подтверждает NACP и отклоняет RomFS/WebKit markers.
- `build.yml` и `build-nro.yml` больше не устанавливают Node-пакеты и не собирают web client. Главный CI теперь линкует actual native standalone NRO, а не только объектный compile check.
- HOME library applet и экспериментальный qlaunch backend оставлены как отдельный необязательный путь; самостоятельный NRO не запускает их и не нуждается в них.
- Сохранены Nextendo, каталог, PDM и асинхронный IconCache. Их worker threads работают внутри одного DeskNX процесса; это не внешние процессы.

### Проверка
- Ожидается новая CI сборка после этого cutover. Предыдущие green runs относились к WebKit standalone artifact плюс native HOME applet cross-build и не являются проверкой нового native NRO.
- До получения green CI и Switch hardware smoke test не распространять сборку как проверенную. На железе обязательны cold start, каталог, иконки, управление, запуск игры, возврат и лог Atmosphère при возможном сбое.

## Native NRO cutover — CI result, 18 November 2026

The native standalone build has now completed both CI workflows:
- Run 44256681598 — Build native Nintendo Switch NRO: success. make -j2 compiled and linked the SDL2/C++ launcher; NACP validation passed; RomFS and WebKit markers were absent; artifact DeskNX-native-nro uploaded (4,519,591 bytes).
- Run 44256681489 — Build DeskNX: success. All host tests passed; native NRO build passed; native HOME library applet build passed; SD-card package and applet artifact uploads passed.
- Available build artifacts from run 44256681489: DeskNX-native-nro, DeskNX-sdcard, DeskNX-menu-applet. The menu applet artifact is for the separate experimental HOME integration and is not the standalone install target.
- Corrected PR #40 title/body to describe both the native build cutover and HomeNX icon streaming.

### Current state and explicit limitations
- DeskNX.nro is now built from production source/*.cpp, not src-switch/main.cpp.
- The standalone build does not launch a browser/WebKit applet, website, local web server, qlaunch backend or another NRO. It is one native process; bounded SDL worker threads execute catalogue, icon decoding, Nextendo polling and on-demand play-stat work inside that process.
- The optional projects/sSystem qlaunch integration remains separate and experimental. It is neither linked into nor started by the standalone NRO.
- CI proves compilation, linking, static native-NRO checks and host tests. It does not prove that the latest NRO starts successfully on a physical Switch or that the previous Atmosphère crash is resolved. Required hardware checks: cold start, SDL renderer, game catalogue, icon decode, navigation, game launch/return and Atmosphère crash report inspection if it fails.

## Сведение PR и native-only merge — 18 ноября 2026

- PR #40 объединён в main (squash commit `32bc5ad848693bfbb4633e56dfe793c26db37641`).
- В main теперь самостоятельный DeskNX.nro на C++/SDL2 из `source/*.cpp`; WebKit wrapper, React/Vite UI и website RomFS удалены.
- CI runs `44257150856` (native NRO) и `44257150890` (полный build + host tests + HOME library applet) завершились успешно.
- README, FEATURES, DIAGNOSTICS, HOMENX_FRONTEND_PLAN и CLEANUP приведены к фактической native архитектуре.
- Закрыты устаревшие PR #5, #6, #7, #8, #10, #11, #34 и дублирующий native-cutover PR #38. У каждого оставлен комментарий с причиной. PR #40 — единственный интеграционный PR, теперь уже merged.
- Ветки закрытых PR не удалялись; полезные дополнительные изменения из #38 и NPDM audit #7 можно выборочно восстановить и отдельно проверить.
- Атмосферный/runtime crash на физической Switch не считается исправленным до аппаратного smoke test. CI подтверждает build/link/test, не выполнение на консоли.

## Исправления каталога, виджетов и сохранения UI — 18 ноября 2026

- Исправлена совместимость старого DESKNXCAT2 cache с актуальным набором из шести системных виджетов: при чтении кэша недостающие элементы Clock, Battery, System, Recent, Storage и Calendar восстанавливаются по типу, а не по общему числу строк.
- Установленные Title ID теперь публикуются в UI сразу после успешного ns_list/ns_views, до рекурсивного сканирования SD и чтения каждого NACP/иконки. Названия и обложки уточняются постепенно, пакетами по три игры.
- Добавлены контрольные события catalogue_seed и nro_scan_elapsed, чтобы отличать задержку SD-обхода от задержки получения NACP.
- Повторный поиск библиотеки больше не сбрасывает уже показанный каталог и не переинициализирует NS синхронно на UI-потоке. NS refresh и rescan выполняются в потоке каталога.
- Изменения рабочих столов и active-workspace marker теперь записываются через отдельный SDL worker; повторные правки объединяются в последний актуальный snapshot. Синхронный checked save сохранён перед запуском/завершением приложения.
- SD commits сериализованы отдельным mutex, а завершение фоновой записи отражается в диагностике async_save_finished.
- CI проверит native NRO и host tests. Физический тест на Switch всё ещё обязателен: особенно проверить старый catalogue cache, фильтр Widgets, появление 90 игр до завершения metadata scan, drag/resize/add/remove, переключение рабочих столов и перезапуск во время активного сохранения.


## Unified SVG recovery integration

Preserved the validated SVG IconRegistry/VectorIconCache, VisualEngine, UiComponents,
TileRenderer, SurfaceManager, SystemTelemetry, async FontRenderer and existing
workspace page/drag gesture path. Added semantic text roles and UTF-8 wrapping as
adapters over the existing renderer; TTF misses stay asynchronous and use whole-block
Cyrillic bitmap fallback until cached. Added shared footer/dock geometry so visible
buttons and tap targets match exactly. The broad hold-to-drag/page-swipe band and
five-tab paging behavior are retained. Host coverage is in visual_contracts_test.cpp.


## MotionController integration — SVG recovery branch

Added the Full / Reduced / Low Performance motion policy from the runtime-stability
line to the recovered SVG engine. The mode is persisted in DESKNXSET2 while legacy
`effects=` settings remain readable; the existing motion-effects toggle maps old
settings to Full or Reduced when no mode is present. Selection emphasis now animates
only on focus changes, and screen fades use mode-specific durations. The existing
UiMotion easing helpers remain in place.

SensorService and ModalStack were deliberately not copied: the recovered build already
has SystemTelemetry plus a separate off-render-thread SD statistics worker, and its
SurfaceManager/ModalLayer is the authoritative surface/compositor owner. Adding the
parallel services would duplicate PSM and modal ownership rather than improve them.


## Shared confirmation dialog geometry

The workspace-delete confirmation now reads its surface, button, footer and text
positions from one tested geometry contract. Rendering and touch hit-testing share
the same half-open rectangles, replacing duplicated numeric bounds without changing
the established visual appearance or controller-button behavior.


## Complete Repository Audit — 22 November 2026

- Audited baseline: `recovered/unified-best-20261122`, commit `888898f70aec3cd7973e35912bebb0fc3ae0494b`; `main` remains unchanged.
- Repository inventory: 72 branches, 58 pull requests (11 open), 233 files in the recovered tree, 46 host test files and four GitHub Actions workflows.
- The recovered baseline is 489 commits ahead of `main`, zero commits behind; the GitHub comparison reports 138 changed files, 18,208 additions and 2,251 deletions.
- Added `docs/REPOSITORY_AUDIT_2026-11-22.md` with production-path findings, branch/PR disposition, risk register, CI evidence and next-stage sequencing.
- Added `docs/UNIFIED_FEATURE_MATRIX.md` separating production features from partial integrations, helper/domain modules, unimplemented features and hardware-only acceptance gates.
- Confirmed: current catalogue contains completeness/truncation/manifest protections equivalent to or stronger than the four unique catalogue commits in `perf-stability-iteration`; do not replay that branch wholesale.
- Confirmed: PR #56 `SensorService` and `ModalStack` duplicate the broader current `SystemTelemetry`/SD stats worker and `SurfaceManager`; they are not to be copied as parallel owners. Motion policy and delete-confirmation geometry have been integrated selectively.
- Confirmed P0 gap: production persistence remains directly implemented in `source/main.cpp`; the standalone JSON `PersistenceStore` test does not exercise those live settings/layout/history transaction paths. The separate production-persistence test suite in `feat/theme-socoma` is not in this branch and must be adapted to the current formats/entry points, not copied blindly.
- Confirmed P1 gaps: duplicate workspace model/store ownership; artwork paths not yet coordinated by one manager; reusable window geometry/control contracts only partially migrated; `source/main.cpp` remains 9,199 lines; devkitPro container remains floating at `latest`.
- CI on this exact SHA: DeskNX run 45052223734, Native NRO 45052223784, Nextendo overlay 45052223827 and experimental HOME backend 45052223789 all succeeded. These are compile/host-test results, not physical Switch runtime validation.
- Hardware acceptance remains NOT RUN. Do not claim qlaunch replacement, suspend/resume or game launch/return are physically validated.

### Audit scope note

All branch names and PR metadata were inventoried. Feature-bearing divergent refs were compared by GitHub commit/file metadata and their distinctive source files were inspected. Historical branches whose code is an ancestor, superseded prototype or web-only implementation were classified accordingly. This is not a line-by-line review of every historical commit in every branch; any newly discovered distinct behavior should be added to the feature matrix before implementation.


## Stage 1A — Production Persistence Recovery Tests — 22 November 2026

- Production persistence changes were implemented on `recovered/unified-best-20261122`; `main` was not changed.
- Added `include/desknx/ProductionPersistence.hpp` for bounded reads, validated primary/backup fallback and atomic SD-write transactions with injectable commit and temporary-write callbacks.
- Refactored `SafeReplace.hpp` to inject stat/remove/rename operations for host testing while preserving the default production filesystem implementation.
- Wired live settings, launch history, layout and active-workspace marker paths in `source/main.cpp` to the tested transaction/parsing helpers. Existing settings formats `DESKNXSET1/2` and history format `DESKNXH1` are preserved.
- Added `tests/production_persistence_test.cpp` and its CI step. It covers valid/invalid primary+backup recovery, layout and active-marker validation, temp open/write failures, both SD commit boundaries, rename/publish failures, rollback failure, recovery from retained `.bak`, successful rotation and one-commit active marker writes.
- Fixed the stale active-marker backup case: once a full layout is durably committed, a failed marker write now invalidates both marker copies so an old `.bak` cannot override the active index stored in the authoritative layout.
- CI on code commit `6c55adb8ee1fc62d8161decfb1c597169fbb038e`: Build DeskNX run 45055914697, native NRO run 45055914638 and Nextendo Overlay run 45055914649 all succeeded. The experimental HOME backend run 45055914686 had passed host tests and libnx preparation; Atmosphère/libstratosphere compilation was still in progress when this changelog was updated.
- Physical Switch validation remains NOT RUN: simulate power loss/SD removal and verify suspend/resume, launch/return and marker/layout recovery on a test console.


## UX Stage 3 — Launcher Settings touch parity — 3 December 2026

- Added one shared `LauncherSettingsLayout` geometry contract for visible rows, row hit lookup, value-label bounds and previous/next controls.
- Added painted previous/next buttons for adjustable settings: theme, accent, icon style, SOCOMA surface opacity, selection style and motion mode. Theme-owned header/dock rows remain read-only; Windows 98 does not expose a surface-opacity carousel.
- Touch arrows use separate 44×44 hit targets and 36×36 visual controls. The targets are kept inside the existing 19-row list column and do not overlap one another or adjacent rows.
- Controller Left/Right and touch previous/next now call the same `adjustAppSettingsRow` path. Tapping the body of an adjustable row preserves the existing forward-cycle shortcut.
- Added host geometry tests and CI steps to both native DeskNX and experimental HOME backend workflows.
- This is an incremental settings interaction stage. The remaining dialogs, library filters, media picker, widget editor and context menus still need a full shared-geometry / input-parity audit.
- No changes were made to `main`; branch: `ux-stage-3-settings-touch-parity`, based on the Windows 98/SOCOMA visual branch.


## UX Stage 4 — Library and Widget Editor touch parity — 3 December 2026

- Added `LibraryToolbarLayout` as the single source of truth for seven toolbar controls. Painted controls are now 44 px high in both themes; the theme-specific Y coordinate is used by touch dispatch, removing the SOCOMA lower-edge dead zone and Windows 98 hard-coded hit mismatch.
- Added shared 3×3 library-card geometry used by card rendering and touch lookup. Favorite-star activation now uses a 44×44 target inside the artwork card.
- Added `WidgetEditorLayout` for row, close, +/- paint and hit bounds. Minus/plus controls retain their compact appearance but have separate 44×44 touch targets; row gaps no longer activate a row accidentally.
- Added geometry regression tests and registered them in the standalone and experimental HOME CI workflows.
- No changes to application launch, catalogue model, widget configuration format or controller bindings. Hardware touch validation is still required.
- Branch: `ux-stage-4-library-widget-touch-parity`, based on UX Stage 3 branch; no changes to `main`.


## UX Stage 5 — Tools and modal list parity — 3 December 2026

- Expanded Tools into a 4×2 grid of eight existing destinations, adding direct Favorites and Runtime Diagnostics access without inventing new backend features.
- Added shared `ToolsMenuLayout` and `ModalListLayout` contracts and host coverage for card positions, action mapping, row hitboxes, empty gaps, visible-index mapping and scrolling.
- Fixed the Favorites touch offset bug: taps after scrolling previously addressed the unscrolled list index. Recent now uses the same explicit viewport/offset model.
- Increased Recent and Favorites row targets from 39 px to 44 px. Both surfaces now share a nine-row viewport; touch swipe updates the same selected item as D-pad navigation.
- Made Favorites empty state reachable from Tools and added a clear Open Library action. Touch star removal commits on finger-up, so a swipe starting on the remove control does not trigger an unintended removal.
- Localized the updated Tools, Recent and Favorites text in Russian and English.
- No changes to launch semantics, installed content, history format, favorites persistence format, workspace model, system backend or render-loop I/O.
- Branch: `ux-stage-5-tools-modal-lists`, based on UX Stage 4. No changes to `main`. CI and physical Switch verification are pending.


## UX Stage 6 — Categorized Settings — 3 December 2026

- Replaced the flat 19-row Settings screen with Appearance, Workspaces, Library & Artwork and System categories while preserving every existing setting ID and action.
- Added a one-to-one category mapping contract and tests covering all 19 existing settings, the in-memory current-workspace personalization shortcut, category counts, tab and row hit regions, scrolling and carousel availability by theme.
- Added the active workspace name to the Workspaces category and a direct route to the current workspace's existing personalization screen, without removing Workspace Management. Back/Done returns to the same Settings category and selection.
- Added category switching with controller L/R, row navigation with D-pad, value changes with Left/Right, and the same row actions on touch.
- Added finger-owned Settings swipe scrolling and deferred row activation until finger-up to avoid launching pickers when a gesture begins as a scroll.
- Kept Settings as the parent behind Media Picker and Runtime Diagnostics; the existing Library and Workspace Management routes still replace it because their established paint ordering puts those surfaces beneath the Settings renderer.
- Added a separate Reset Appearance confirmation dialog with Cancel as safe initial focus and a clear statement of what is preserved.
- A custom font currently being loaded is not cleared mid-flight; the user gets an explicit status telling them to repeat the font reset after loading completes.
- No changes to settings serialization, theme count, workspace persistence, installed content, launch routing, IPC or system backend.
- Branch: `ux-stage-6-settings-categories`, based on UX Stage 5. No changes to `main`; CI and hardware validation pending.


## 2026-12-07 — UX Stage 7 workspace navigation
- Unified workspace menu action routing and painted/touch/controller geometry.
- Added an eight-row scrollable workspace picker with finger-owned tap/swipe behavior.
- Added directional workspace appearance controls and a scoped reset confirmation.
- Made workspace deletion default to Cancel and require explicit Delete focus.
- Added RU/EN copy and host tests for geometry and modal ownership.


## 2026-12-07 — UX Stage 8 modal pickers
- Standardized Media Picker, Nextendo and SteamGridDB rows and buttons around shared hit geometry.
- Added eight-row Media Picker/Nextendo viewports and six-row SteamGridDB asset viewport.
- Made Media Picker touch taps commit on release; added one-finger scroll ownership to all touched lists.
- Localized key picker and artwork UI strings in Russian and English.
- Added host geometry coverage and CI steps for the three modal surfaces.


## 2026-12-07 — Stage 9, increment 1: input ownership arbitration

- Audited production controller/touch routing around the Stage 8 modal surfaces.
- Fixed a confirmed SteamGridDB gap: an active picker finger now blocks controller dispatch.
- Added stale-capture cleanup when SteamGridDB is no longer the top input surface.
- Added SDL-independent input-ownership policy tests to native and experimental HOME CI.
- Kept the work isolated from `main`; no persistence or launch behavior changed.


## 2026-12-07 — Stage 9, increment 2: modal geometry and stale capture audit

- Extended stale touch-capture cleanup to Library gestures that lose top-surface ownership before finger-up.
- Added shared paint/touch contracts for Power Menu, Runtime Diagnostics, User Picker and Quick Settings.
- Brought previously undersized modal Back/Execute controls up to the 44 px minimum.
- Restricted Quick Settings brightness changes to an enlarged target around the actual slider instead of mapping the entire row to a brightness value.
- Added layout regression tests to both native and experimental HOME CI workflows.


## 2026-12-07 — Stage 9, increment 3: lifecycle-bound touch capture

- Extended stale-capture cleanup to Settings and every shared modal-list owner (Recent, Favorites, Workspace Picker, Media Picker and Nextendo).
- Capture cleanup now resolves the owning surface from the gesture mode and cancels the gesture when that exact surface is no longer topmost.
- Added a reusable SDL-independent stale-capture predicate and host tests.
- This prevents a lost pointer-release event or modal transition from permanently suppressing controller input.


## 2026-12-07 — Stage 9, increment 4: surface inventory safety

- Made the SurfaceManager's fixed-capacity array derive from the declared SurfaceId count.
- Added a Count sentinel and rejected sentinel/malformed IDs before they can enter the stack or take input ownership.
- Strengthened the stack test to guard the declared inventory and invalid IDs.
- Corrected the Power Menu geometry regression to test actual rectangle separation rather than only non-containment.


## 2026-12-07 — Stage 9, increment 5: focus/background lifecycle

- Added safe cleanup for pointer captures on SDL window focus loss and app background transitions.
- If a touch-driven tile drag was already applied in memory, its current valid location is saved instead of silently rolled back.
- Other gesture captures and double-tap candidates are cleared to prevent stale actions after resume.
- Reset held-stick repeat timing so resuming with a held direction cannot cause an immediate burst of navigation.


## 2026-12-07 — Stage 9, increment 6: parent/child navigation regression

- Expanded SurfaceManager tests for Settings → Media Picker, Settings → Diagnostics and Workspace Settings → Media Picker.
- Added an explicit desktop → SteamGridDB → desktop dismissal case.
- Wired the shared surface-stack test into the experimental HOME workflow as well as the existing native workflow.


## 2026-12-07 — Stage 9, increment 7: primary launcher hit-target unification

- Replaced legacy empty-desktop hit rectangles with shared geometry and removed an obsolete overlapping fallback that could respond outside the visible buttons.
- Centralized header tool, overflow and profile touch targets with the matching drawn bounds.
- Centralized Library selected-item Add/Favorite/Edit/Name/Cover targets and restricted actions to controls that are actually visible for the selected item/mode.
- Replaced raw dock-drag tab arithmetic with a theme-aware shared drag target.
- Added a host geometry regression suite to both native and experimental HOME CI workflows.


## 2026-12-07 — Stage 9, increment 8: compile regression correction

- The first CI compile exposed an incorrect enum qualifier in the new header hit-target policy.
- Corrected the Controller Support action to use the declared LauncherHeaderAction enum.
- Re-ran the VisualContracts geometry check through the updated CI revision.


## 2026-12-07 — Stage 9, increment 9: exclusive multi-touch arbitration

- Extended the central touch policy to validate every incoming finger event against all active captures.
- Included workspace tile drags and Library card gestures, which previously had no secondary-finger guard.
- Kept the independent list, Settings and SteamGridDB state machines, but removed their duplicated partial guards in favor of one event gate.
- Added tests for no capture, single capture, shared owner IDs and conflicting active captures.


## 2026-12-07 — Stage 9, increment 10: global pointer ownership

- Added one global finger owner for every UI tap, including immediate controls that do not create a screen-local gesture.
- Secondary fingers are ignored until the owning finger releases.
- Focus/background cleanup now releases the global pointer owner as well as local gesture state.
- Gesture-specific capture checks remain as a second line of defense for stateful gestures.


## 2026-12-07 — Stage 9, increment 11: restore dock render-count alias

- The native target build caught one remaining draw-loop reference to the shared workspace-tab count after removing the old duplicated toolbar constants.
- Kept the single source of truth in WorkspaceDockLayout and restored only the small local render-loop alias that consumes it.


## 2026-12-07 — Stage 9, increment 12: controller lock follows global pointer

- Included the global pointer owner in controller input arbitration.
- Prevented controller input from racing immediate one-tap actions that do not create a local surface gesture tracker.
- Added a dedicated host assertion for the global-pointer-only state.


## 2026-12-07 — Stage 9, increment 13: tested pointer-capture state machine

- Replaced the global active/id pair with an SDL-independent ExclusivePointerCapture state machine.
- Encoded claim, same-finger continuation, foreign-finger rejection, matching release and focus-loss cancellation in one reusable type.
- Added deterministic state-transition tests.


## 2026-12-07 — Stage 9, increment 14: synchronous applet interruption

- Reused the complete touch/controller reset path when the Switch software keyboard, Gallery applet or Controller Support applet returns.
- Avoided relying on SDL FOCUS_LOST delivery for synchronous libnx applet transitions.
- Ensured a held touch that opened an applet cannot retain a stale pointer owner or double-tap candidate after the applet closes.

## 2026-12-17 — Classic semantic chrome regression
- Fixed flat Windows 98 semantic surfaces (workspace title bars and library headers) so their module-provided role colors are painted instead of being replaced by the global silver panel token.
- Kept bevel rendering unchanged for controls and surfaces that explicitly request it; glass/SOCOMA rendering continues through the shared material path.
- Extended the SDL pixel regression to cover both the workspace title bar and library header.
- Reconciled the stale five-palette customization text on `main` with the current two-theme registry (Windows 98 and SOCOMA).

## 2026-12-17 — Home workspace titlebar theme integration
- Routed the Home workspace titlebar through the shared theme chrome painter instead of drawing a flat rectangle directly.
- SOCOMA now receives its declared inset glass material and corner treatment; Windows 98 keeps its opaque navy role fill through the classic semantic painter.
- Kept the existing 1280×720 bounds, title text position, focus model and input hit geometry unchanged.
- The standalone host/NRO workflows are the validation gate for this paint-only Home slice; physical Switch review remains required for visual acceptance.
