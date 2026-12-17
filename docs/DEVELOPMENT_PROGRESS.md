# Transwitch / DeskNX — журнал разработки и обязательный handoff

**Дата контрольного среза:** 2026-12-17  
**Репозиторий:** `moroskinbiba-crypto/Transwitch`  
**Канонический файл прогресса:** `docs/DEVELOPMENT_PROGRESS.md`  
**Назначение:** единая актуальная точка передачи работы между сессиями и AI-агентами. Здесь фиксируются реальные изменения, незаконченные задачи, риски, точные Git SHA, CI и следующий инженерный шаг.

> Этот документ — журнал и инструкция к продолжению, а не заявление о готовности проекта. Перед работой сверяй его с GitHub и исходниками. При расхождении источником истины является текущий код на точном HEAD, затем результаты CI на этом же HEAD; старые записи сохраняются только как история.

---

# 0. ОБЯЗАТЕЛЬНАЯ ИНСТРУКЦИЯ ДЛЯ КАЖДОГО СЛЕДУЮЩЕГО ОБНОВЛЕНИЯ

Эти правила обязательны для любого будущего агента, который изменяет Transwitch. Не пропускай их, даже если пользователь просит «просто продолжай».

## 0.1. Перед началом работы

1. Прочитай этот файл целиком, особенно разделы **«Текущий статус»**, **«Что не завершено»**, **«Ближайший план»** и последние записи журнала.
2. Получи из GitHub актуальное состояние PR #88, #89, #90, #96, #97 и всех последующих follow-up PR, а также относящихся к задаче PR #86:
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

# 1. ТЕКУЩИЙ СТАТУС — ПЕРЕПРОВЕРЕНО 2026-12-17

## 1.0. Актуальный Git/CI snapshot

Состояние этого раздела актуально на 2026-12-17. Старые таблицы и SHA в подразделах 1.1–1.8 ниже сохранены как исторический snapshot на 2026-12-14; они не описывают текущий main.

| Объект | Проверенный статус |
|---|---|
| `main` | `588dff060dfc3c98751690c3a488adba4b086ddc` |
| PR #108 | merged 2026-12-17 07:06:56 UTC; merge commit `d72bbcf1e936b764618107332aebed5f4594996a` |
| PR #109 | merged 2026-12-17 07:13:48 UTC; current main HEAD `588dff060dfc3c98751690c3a488adba4b086ddc` |
| PR #110 | open, draft; `frontend/swidesknx-visual-port-20261217` → `main`; current docs HEAD `7683125ac6b75816e8337e03aa91499f4c6e4dfd`; latest functional source checkpoint `c42f539188612d8d53180d11c289260e8d7241a2` |

На exact main HEAD `588dff06...` завершились SUCCESS:
- Build DeskNX: run `49998817807` (#1655);
- Build native Nintendo Switch NRO: run `49998817847` (#841);
- Build experimental DeskNX HOME backend: run `49998817776` (#2528).

Последний functional source checkpoint PR #110: `c42f539188612d8d53180d11c289260e8d7241a2`; docs-only frontend guide follow-up: `7683125ac6b75816e8337e03aa91499f4c6e4dfd`.

На functional source SHA `c42f539...`:
- Build DeskNX PR `50115479365` — **SUCCESS**; push `50115461180` — **SUCCESS**.
- Native NRO PR `50115479290` — **SUCCESS**; push `50115460876` — **SUCCESS**.
- Experimental HOME PR `50115479289` and push `50115460918` — **CANCELLED**; newer updates superseded the system-backend runs. Cancellation is not a pass and no HOME acceptance is claimed.

During the widget theme pass, an intermediate code head `b2ec0eb7...` failed compilation because `widgetTokens` was referenced before its local declaration in the widget branch. The focus token is now acquired at the outer tile scope; the idle edge also falls back to the active theme's semantic edge token. These fixes are included in source checkpoint `c42f539...`, whose DeskNX and NRO runs above are green.

Current branch HEAD `7683125...` includes only the updated frontend-port guide after that source checkpoint. The documentation commit starts a fresh exact-head workflow set; check the current branch run list before further source changes or merging. Physical Switch acceptance is still open.

PR #108/#109 подтверждены GitHub как merged. В main ровно две зарегистрированные темы: Windows 98 (ID/index 0) и SOCOMA (ID/index 1). Пять идентификаторов ocean/aurora/graphite/nebula/ember не являются темами Transwitch и не должны возвращаться в ThemeRegistry.

## 1.1. Git topology (исторический snapshot 2026-12-14)

## 1.1. Git topology

| PR | Назначение | Ветка / HEAD | Base | Состояние |
|---|---|---|---|---|
| #86 | Widget Wave A: Network Status и Controller Status | `implementation/widgets-wave-a-20261207` / `b02f7b8403adb26a08ad99d678ae9e9cec3bb620` | `stage11/widget-catalog-expansion-20261207` | open, draft; root of stacked release chain |
| #88 | Shared design system / SOCOMA glass materials | `design-system/glass-foundation-20261210` / `cec66ee62c71c5e8b92001c6c034f3cb7285a5ff` | `fix/launcher-typography-render-stability-20261209` | open, draft |
| #89 | Независимые theme modules Windows 98 / SOCOMA | `architecture/theme-modules-foundation-20261210` / `a759d4f322736a2e4058e10071b25489f45b7c67` | PR #88 branch | open, draft |
| #90 | Backend lifecycle + generation-safe catalogue and SteamGridDB cache | `runtime/backend-machine-idempotency-20261211` / `0365f7a2baaaacb3130290192075e2f171cbc7f3` | PR #89 branch (`a759d4f322736a2e4058e10071b25489f45b7c67`) | open, draft |
| #96 | Полное удаление Nextendo, безопасная миграция старых X/P плиток и сверка widget/product docs | `remove/nextendo-retirement-20261214` / `52b0d264a49dd891d9760c01a7daca061ff531b1` | PR #90 branch (`0365f7a2baaaacb3130290192075e2f171cbc7f3`) | open, draft; exact-head backend CI SUCCESS |
| #97 | Lossless Horizon backend adapter data contract + host tests | `runtime/horizon-adapter-contract-20261214` / `6c3d59f48cb36a4eb0c326814b9e92f5c9d1c5ce` | PR #96 branch (`52b0d264a49dd891d9760c01a7daca061ff531b1`) | open, draft; exact-head backend CI SUCCESS |
| #98 | Cancellable custom-font loader with SD mount-generation checks | `runtime/font-worker-cancellation-20261214` / `50fd70cba32e6fa4b890c34744ea11339d0dc988` | PR #97 branch (`6c3d59f48cb36a4eb0c326814b9e92f5c9d1c5ce`) | open, draft; exact-head standalone and HOME builds FAILED on test/compiler errors; #100 fixes submitted |
| #100 | Fix exact-head widget config test and SDL atomic const errors | `fix/font-loader-target-build-20261214` / `686b40794273702d44f0836227ae45552f9a685d` | PR #98 branch (`50fd70cba32e6fa4b890c34744ea11339d0dc988`) | open, draft; exact-head checks tracked separately |
| #101 | Release plan and canonical specification reconciliation | `docs/release-state-reconciliation-20261214` / `16669140864ee10a6d063de90b1ed6d5d371e61f` | PR #100 branch | closed, superseded; stale ancestry omitted #100 follow-up fixes |
| #102 | Frontend overhaul first attempt | `frontend/overhaul-foundation-20261214` / `05fb4f439ad998c55eb938224be1254b4900540d` | PR #101 branch | closed, superseded after exact-head CI exposed stale inherited test fixture |
| #103 | Frontend Overhaul: font reliability and screen-by-screen visual redesign | `frontend/overhaul-20261214` / source `a942a274c15e30b3e1a46efea819f0a7fd75bfab`; theme module/test commits `8b7a6b1f`, `f595ab91`, `61c3834e`, `826d25ba`; audit docs `df96e0d7`, `b2b03c02` | `fix/font-loader-target-build-20261214` (PR #100 head) | open, draft; latest text-only follow-up awaits its own exact-head workflows

Основная корректная интеграционная цепочка: **PR #86 → PR #87 → PR #88 → PR #89 → PR #90 → PR #96 → PR #97 → PR #98 → PR #100 → PR #103**. PR #101/#102 были superseded после обнаружения diverged ancestry: PR #101 head не содержал два follow-up commits PR #100, хотя его base указывал на PR #100. PR #86 — корень этой stacked release chain, а PR #87–#100 наследуют его Network/Controller widget Wave A; отдельно cherry-pick/merge PR #86 не требуется. PR #96 удаляет Nextendo runtime и сохраняет старые X/P layout codes как inert Unsupported tiles.

PR #88, #89, #90, #96, #97, #98, #100 и #103 открыты и остаются Draft; PR #101/#102 закрыты как superseded. PR #96 exact HEAD `52b0d264a49dd891d9760c01a7daca061ff531b1` — backend CI run `49226388994` SUCCESS. PR #97 exact HEAD `6c3d59f48cb36a4eb0c326814b9e92f5c9d1c5ce` — PR run `49227318946` SUCCESS, включая target build. PR #98 exact HEAD `50fd70cba32e6fa4b890c34744ea11339d0dc988` — standalone run `49228783643` and HOME run `49228783435` FAILED: widget config test compilation errors and SDL atomic const-conversion errors. PR #100 fixes both; PR runs `49244452918` and `49244452954` are in progress. `main` remains `82474ab06b3ec2821a3ff96fa4a70ad7e49ce411` and was not modified.

Текущий `main`: `82474ab06b3ec2821a3ff96fa4a70ad7e49ce411`. Кодовые PR #96–#100 не влиты в main.

Не менять PR base и не сливать Draft PR ради упрощения графа. Перед следующей работой снова перепроверь все SHA и topology.

## 1.2. CI на точном HEAD PR #90

Точный кодовый HEAD PR #90: `0365f7a2baaaacb3130290192075e2f171cbc7f3`. Более ранний artifact checkpoint `01bb7fad...` и merge ref `b344540...` описаны ниже как историческая сборка, а не артефакт текущего release head.

| Workflow | Run ID | Результат |
|---|---:|---|
| Build DeskNX (pull_request) | 49217668888 | **SUCCESS** |
| Build experimental DeskNX HOME backend (pull_request) | 49217668913 | **SUCCESS** |

Это подтверждает CI только на exact HEAD PR #90. Физический Switch acceptance не выполнялся.

### Исторический artifact checkpoint standalone NRO (PR #90, старый SHA)

- SD package artifact ID 16702707279; SHA-256 `23ec706e48678e4d55521c26600b065b09e2e43108b47f4725fda3f2c6428003`.
- Standalone NRO archive artifact ID 16703031585; SHA-256 `03d734ce1e2097ddbca651cfb162ac2f1c260327629252eda04b5f30b646d1c1`.
- Внутренний `switch/DeskNX/DeskNX.nro`: SHA-256 `0e106ed1a2698574acc41d1be0f1333e899026c400b95f449e70825f86f242b6`.
- Это старый артефакт на PR #90 checkpoint, не сборка PR #96–#100 и не stable release. Перед пользовательской установкой нужен свежий пакет с актуального exact-head CI.

## 1.3. CI PR #96 — Nextendo retirement follow-up

PR #96 exact HEAD `52b0d264a49dd891d9760c01a7daca061ff531b1`; PR check run `49226388994` завершился **SUCCESS**, включая host tests, compatible libnx, Atmosphère libstratosphere, standalone NRO/library applet, hbloader, qlaunch backend, installer bundle и upload system bundle. Это CI, не hardware acceptance.

## 1.4. CI PR #97 — Horizon adapter contract

PR #97 exact HEAD `6c3d59f48cb36a4eb0c326814b9e92f5c9d1c5ce`, base PR #96 exact HEAD `52b0d264...`; PR run `49227318946` завершился **SUCCESS**, включая host tests и все target build steps. Контракт остаётся pure data-transfer layer: он не подключён к production qlaunch и не меняет владельца production state machine/watchdog.

## 1.5. CI PR #98 — Font worker cancellation

PR #98 exact HEAD `50fd70cba32e6fa4b890c34744ea11339d0dc988`, base PR #97 exact HEAD `6c3d59f...`.
- Runs `49228783643` (standalone) and `49228783435` (experimental HOME) both **FAILED**. Standalone failed at `Test widget configuration persistence and validation`: `legacy` was declared twice with different types and the tile-code assertion passed `widgets::Config` instead of `model::Tile`.
- Experimental HOME failed compiling `FontRenderer.hpp`: `fontLoadRequestIsCurrent(...) const` passed const SDL atomics to SDL 2.28 `SDL_AtomicGet`, which requires non-const pointers.
- PR #100 changes the test fixture name and removes the invalid const qualifier. Its exact-head PR runs `49244452918` and `49244452954` are in progress; wait for both before calling this fixed.
- Rerun attempt 2 of older run `49228226423` validates SHA `d3f8d987...`, not current SHA `50fd70c...`; do not treat it as current-head evidence.

## 1.6. CI PR #89
## 1.6. CI PR #89
## 1.6. CI PR #89

На точном HEAD PR #89 `a759d4f322736a2e4058e10071b25489f45b7c67` ранее завершились SUCCESS:
- Build DeskNX — run `48728294451`;
- Build experimental DeskNX HOME backend — run `48728294433`;
- Build Nextendo Online Overlay — run `48728294448`.

Это результаты от 2026-12-11 для того SHA. Ветка #89 в этой сессии не менялась; при её последующих изменениях нужны новые exact-head checks.

---

## 1.7. CI на Frontend Overhaul PR #103

На предыдущем exact HEAD `ab27fca0f3fdb170f0705c5ca17998a8d6a006aa` все шесть Actions runs завершились SUCCESS: PR runs `49296416936`, `49296416932`, `49296416712`; push runs `49296405558`, `49296405207`, `49296405254`. Это подтверждает host/DeskNX build, native NRO и experimental HOME backend на том SHA.

После этого выполнены source commit `9df545855b4c01e7301a97f1260c803b34d6eee7` и audit-doc commit `8e537cceab976efb4266cf4148da0a1b53fbba4f`. Результаты CI с `ab27fca` на эти commits не переносятся. Новый exact-head CI требуется проверить после journal update ниже; PR #103 остаётся open/Draft, base не менялся. Физический Switch test не выполнялся.

## 1.8. CI на Frontend Overhaul — exact-head checkpoint

For docs/source tip `149074e5c9b403bd84368f49c2c71e81eb3c5bd1` (functional source `a122612b8d1c5459a8d7e65f5bee420c74e388d0)), the following results were observed:
- Push native NRO `49302175186`: **SUCCESS**.
- PR native NRO `49302188829`: **SUCCESS**.
- Push DeskNX `49302175264`: host test stages, including independent theme module contracts, were SUCCESS; native standalone and HOME applet stages were still in progress at the last job snapshot.
- PR DeskNX `49302188836`: host test stages, including independent theme module contracts, were SUCCESS; native standalone and HOME applet stages were still in progress.
- Push experimental HOME `49302175304` and PR experimental HOME `49302188815`: host test suites, including theme module and visual policy tests, were SUCCESS; compatible libnx / target builds were still in progress.
- No failed steps were observed in the six runs at that snapshot.

The current source was then refined in `a942a274c15e30b3e1a46efea819f0a7fd75bfab` to abbreviate Russian actions in the narrow hint chips and avoid clipping; docs follow-up `b2b03c02fc4e7c3b34f5e4b0de0569fe2e6fff93` records it. On `b2b03c...`, Actions lookup had not yet returned current-tip runs. Therefore the above SUCCESS statuses validate the previous functional source, not the latest shortened-label change. PR #103 remains open/Draft and base unchanged. No physical Switch test performed.

# 2. ПОСЛЕДНИЕ ПРАВКИ — ПОДРОБНО

### 2026-12-14 — Home footer: label width and theme contrast polish

- PR / branch: PR #103 / `frontend/overhaul-20261214`, OPEN/DRAFT; base PR #100 unchanged.
- Previous functional source HEAD: `a122612b8d1c5459a8d7e65f5bee420c74e388d0`.
- New functional source HEAD: `a942a274c15e30b3e1a46efea819f0a7fd75bfab`.
- Changed: Russian action labels in 140/120 px hint chips are shortened (`ОТКР.`, `ДОБ.`, `ПРАВ.`, `ПОЗ.`, `ДВИГ.`, `БРОС.`, etc.) so Body typography remains within the existing text bounds. Remove action copy is shortened to `УДАЛИТЬ`; English copy retained. No geometry or action mapping changed.
- Audit: `docs/FRONTEND_SCREEN_AUDIT.md` source checkpoint is `adddc803915dc9463f26e9287c6400731759d58e`, commit `b2b03c02fc4e7c3b34f5e4b0de0569fe2e6fff93`.
- Tests: no new pure string-width test yet; the target's existing screenshot/rendered-frame path and physical 1280×720 capture remain required.
- Prior CI checkpoint on `149074e5...`: push + PR native NRO both SUCCESS; all host test stages in DeskNX/HOME suites including theme module contracts SUCCESS; standalone/HOME target builds were still in progress without failures. Latest source commit `a942a274...` has not yet been validated by its own Actions runs.
- Completed: footer actions have theme-aware contrast and safer compact Russian copy; controls stay within fixed touch bounds.
- Not done: actual screenshot clipping review, full Home workspace/dock redesign, font lifecycle failure matrix and physical Switch test.
- Next: query exact-head workflows on the latest source; then continue Home workspace tiles and dock as the next coherent visual slice.

### 2026-12-14 — Home footer: semantic warning color correction

- PR / branch: PR #103 / `frontend/overhaul-20261214`, OPEN/DRAFT; base PR #100 unchanged.
- Previous functional source HEAD: `4ca6201b29232b97a77c6f4810e6c4db4bf71777`.
- New functional source HEAD: `a122612b8d1c5459a8d7e65f5bee420c74e388d0`.
- Changed: `source/main.cpp` — resume-state hint now uses the active DesignSystem warning token. This avoids applying a dark Win98 warning color to SOCOMA's dark glass surface or a SOCOMA-specific light color to Win98. No geometry/input change.
- Audit: `docs/FRONTEND_SCREEN_AUDIT.md` checkpoint updated to main.cpp blob `757aa93bfe84483667067ccc9a4761d95fe62ce5`, commit `ca5a8c4978ba1af37a514cb80c388f3f66ea9527`.
- Tests: semantic warning token is already part of DesignSystem; no additional test added for this two-line mapping. Theme module contract assertions added in prior commit `826d25ba...`; target CI on current head must compile/run them.
- CI exact tip `ca5a8c...`: push native NRO run `49302084274` QUEUED at query time; no other current-tip runs were returned. No completion claimed.
- Completed: removed the remaining hard-coded warning foreground from the Home footer.
- Not done: visual contrast, clipping and layout baselines remain unverified; hardware Switch acceptance remains open.
- Next: query exact-head host/NRO/HOME CI, then continue Home workspace/dock visual migration.

### 2026-12-14 — Home footer: theme-owned chrome and contrast-safe typography

- PR / branch: PR #103 / `frontend/overhaul-20261214`, OPEN/DRAFT; base PR #100 unchanged.
- Previous functional source HEAD: `9df545855b4c01e7301a97f1260c803b34d6eee7`.
- Theme/API/test commits: `8b7a6b1fe160f59c29df1a3fe7d8d92f5d723f68` (new `WorkspaceFooter` role), `f595ab91ba60bce376869a814435afdce9480704` (Win98 chrome), `61c3834e9abf4a423cfd1788f7a5c9bce6e80ed7` (SOCOMA chrome), `826d25ba49d25e34d2057301ceda0683487295a2` (theme contract regression assertions).
- Functional source commits: `98096930cc119b189b598222d82aea90b2fe6c04` added theme-owned footer painter; `4ca6201b29232b97a77c6f4810e6c4db4bf71777` corrected text contrast to use active theme primary/secondary/accent tokens.
- Documentation: `df96e0d72caf07d3c28058045bf87498eb3bf7be` updated `docs/THEME_MODULE_ARCHITECTURE.md`; `03387376ef2c96370ef5e1453e4e5624ece92867` updated `docs/FRONTEND_SCREEN_AUDIT.md` and source blob checkpoint.
- Поведение: footer теперь theme-owned. Windows 98 использует raised opaque gray panel + dark typography; SOCOMA uses elevated tinted-glass panel + top accent line. Common screen uses theme primary/secondary/accent colors. Existing footer bounds, 44 px hitboxes, controller/touch routing stay untouched. Moving state label is now localized and semantic Caption.
- Tests: extended `tests/theme_modules_test.cpp` to assert distinct Win98/SOCOMA WorkspaceFooter material, fill, typography and accent-line contracts. New test not yet observed passing; CI exact-head pending. No new tests for purely text paint.
- CI exact head before journal commit `03387376...`: push DeskNX `49301798522` QUEUED; push NRO `49301798550` IN_PROGRESS; push HOME `49301798585` QUEUED; PR DeskNX `49301807404` QUEUED; PR NRO `49301807664` QUEUED; PR HOME `49301807391` QUEUED. No SUCCESS/FAILURE asserted for current code yet.
- Завершено: Home footer now uses real active theme module rather than shared dark legacy surface; footer text contrast is theme-aware; host contract regression test added.
- Частично / не завершено: surrounding Home screen still mixes legacy painting and hard-coded colors; no visual screenshots or physical Switch acceptance; font lifecycle failure matrix open.
- Risks / blockers: target build may find integration defects; actual contrast/vertical centering/long Russian labels need visual capture in both themes and bitmap fallback.
- Следующий шаг: inspect exact-head CI; fix any compile/test regressions; then migrate Home workspace/dock/tiles composition one bounded visual region at a time and attach baseline captures.

### 2026-12-14 — Home footer: контекстные подсказки и читаемые действия

- PR / branch: PR #103 / `frontend/overhaul-20261214`, OPEN/DRAFT; base PR #100 не менялся.
- Previous functional HEAD: `ab27fca0f3fdb170f0705c5ca17998a8d6a006aa`.
- New functional source HEAD: `9df545855b4c01e7301a97f1260c803b34d6eee7`; audit documentation follow-up: `8e537cceab976efb4266cf4148da0a1b53fbba4f`.
- Изменено: `source/main.cpp` — Home footer action hints для normal/resume/edit/drag режимов локализованы RU/EN; основные действия, изменение размера плитки, удаление и настройки виджета перешли на semantic Body text; подписи физических кнопок остались Caption badges. Геометрия взята из существующего `WorkspaceFooterLayout`, не менялась.
- Документация: `docs/FRONTEND_SCREEN_AUDIT.md` отражает новый source blob и фиксирует footer slice, его границы и оставшиеся критерии.
- Тесты: новые host tests не добавлялись — правка только screen copy/paint. Существующие geometry/hit-target contracts не изменялись; обязательны точные host/DeskNX/NRO/HOME CI runs на новом HEAD. Локальная target-компиляция отдельно не выполнялась.
- CI на предыдущем exact HEAD `ab27fca...`: все шесть runs SUCCESS (PR `49296416936`, `49296416932`, `49296416712`; push `49296405558`, `49296405207`, `49296405254`). Эти результаты не считаются доказательством для новых commits.
- Завершено: более читаемые и локализованные контекстные действия нижней панели Home без изменения input mapping.
- Частично / не завершено: нет 1280×720 captures, визуальной проверки длинных строк, полной передачи поверхностей footer через theme modules и физического Switch acceptance; это не весь Home redesign.
- Риски / блокеры: Body text должен быть визуально проверен в обеих темах на реальном шрифте и bitmap fallback; нет аппаратных данных о clipping.
- Следующий шаг: проверить exact-head CI нового tip, затем довести Home целиком — workspace/tiles/dock/footer как единую композицию — и снять Windows 98/SOCOMA × RU/EN baselines.

### 2026-12-14 — Frontend Overhaul: font reliability + читаемость экранов

- PR / branch: PR #103 / `frontend/overhaul-20261214`, Draft, base PR #100.
- Previous implementation HEAD: `f08f8b32f5b621394d1ed1eef5e6b7ed16e92adb`.
- Last implementation HEAD before this journal update: `78633d3196b8958aff1e1f1ff6165ab9d4315e6c`; audit documentation follow-up: `23a76d5bf5148a0ea147b919d31ee1950ef76c9f`.
- Изменено:
  - `include/desknx/FontGlyphPolicy.hpp`, `tests/font_glyph_policy_test.cpp`: добавлена проверка обязательных латинских и русских UI glyphs (включая Ё) и regression cases.
  - `source/FontRenderer.hpp`: новый custom font не заменяет активный шрифт, пока font face не открыт и не прошёл обязательный glyph probe. При отказе candidate закрывается, active last-known-good face остаётся на месте.
  - `source/main.cpp`: увеличена типографическая иерархия Home, Library, Tools, Settings и Quick Settings; локализованы empty/loading/error/help состояния, Library filter/sort и detail labels, workspace/dock labels, Recent/Favorites empty states и кнопки. Исправлен overlap header battery/network text bounds. Геометрия touch/controller targets не менялась.
  - `docs/FRONTEND_SCREEN_AUDIT.md`: зафиксированы сделанные slices и оставшиеся критерии visual acceptance.
- Тесты: host regression test для required font glyph probe добавлен в workflow; результат должен подтверждаться exact-head CI. Автономный запуск теста в контейнере не выполнялся.
- CI: exact implementation checkpoint `23a76d5bf5148a0ea147b919d31ee1950ef76c9f` — runs 49265092323 (native NRO), 49265092180 (DeskNX), 49265092204 (experimental HOME backend) были `in_progress` на момент записи. Более поздние journal-only commits требуют повторной сверки exact HEAD.
- Завершено: first UI typography slices и candidate font glyph validation / last-known-good promotion guard.
- Частично / не завершено: это не полный редизайн, не вся FontRenderer lifecycle, нет screenshot baselines и нет hardware acceptance на Switch.
- Риски / блокеры: PL/TTF initialization, renderer reset, SDL texture upload/raster failure injection, SD removal/reinsert and worker shutdown остаются отдельными проверками; font fallback не гарантирует идеальную bitmap rendering для всех символов.
- Следующий шаг: дождаться exact-head native + HOME + host CI, исправить выявленные build/test defects, продолжить экранный аудит и затем получить 1280×720 captures Windows 98/SOCOMA × RU/EN.

Последняя существенная функциональная серия до frontend этапа выполнена в PR #90. В неё входят backend lifecycle tests, generation-aware publication и новый слой cooperative cancellation для каталога.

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

## 2.4. Retired Nextendo cache — historical note only

Подпись каталога, presence feed, их SD-кэш и связанные mutex/polling paths были полностью удалены из активного продукта PR #96. Эти детали оставлены здесь только как история происхождения generation-safety изменений. Не восстанавливать Nextendo endpoint/cache/worker и не добавлять для них новые задачи. X/P persisted widget codes используются только как inert Unsupported migration placeholders.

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

## 2.6. Generation-safe catalogue cache writers и bounded cache-read cancellation — 2026-12-14

Файлы:
- `include/desknx/GenerationSafeReplace.hpp` (новый helper);
- `source/catalog.hpp`, `source/catalog.cpp`;
- `source/main.cpp`;
- `tests/generation_safe_replace_test.cpp` (новый host test);
- `.github/workflows/build.yml`, `.github/workflows/build-system-backend.yml`.

Реализовано:
1. В каталог добавлен один `CommitFileCallback` contract. Все cache publishers используют общий `CacheCommitContext` с mount generation и уникальным номером scan.
2. Temp paths теперь scan-specific и generation-specific: параллельные/устаревшие задачи не перезаписывают общий `.tmp`.
3. Все внутренние catalogue writers переведены на generation-aware publication:
   - catalogue snapshot;
   - game names и timestamps;
   - NRO metadata и directory stamps;
   - icons для Games и Homebrew.
4. Production callback в `source/main.cpp` удерживает `storageCommitMutex`, проверяет, что SD и ControlPlane доступны, затем вызывает `replaceFileForGeneration`. Helper атомарно начинает generation lease, использует существующий backup/rollback replacement и завершает lease. Старое поколение отвергается до rename; порядок lock остаётся `storageCommitMutex` → ControlPlane lease → SafeReplace. Отдельный прямой `replaceFilePreservingOnFailure` из `catalog.cpp` удалён.
5. Невалидные иконки больше не удаляются без generation guard при scan. Их можно заменить только через тот же guarded writer.
6. Catalogue logger больше не держит второй прямой SD file writer; он использует централизованный bounded diagnostics writer.
7. Cache readers `ReadCache`, `ReadGameNameCache`, `ReadGameTimestampCache`, `ReadNroMetadataCache`, `ReadNroDirectoryStampCache` получили bounded cancellation checkpoints с шагом 64 записи. Отмена покрывает и offline stale-cache fallback. Системный вызов, уже находящийся внутри ОС/libnx, всё ещё не прерывается посреди исполнения; результат отбрасывается на следующем checkpoint.

Host test `generation_safe_replace_test.cpp` проверяет:
- stale generation отвергается без rename;
- успешную замену и сохранение последней backup-копии;
- штатную очистку backup;
- восстановление старого файла после ошибки publish;
- сохранение backup при отказе rollback.

В обоих build workflows добавлен отдельный шаг для этого теста. На текущем exact HEAD bdf8a99... он уже SUCCESS в PR/push HOME backend workflows и в DeskNX PR workflow; общие build jobs ещё выполняются (см. раздел 1.2).

Ограничения, которые остаются:
- temp file сначала записывается worker'ом, а generation lease удерживается на финальном replace/publish; уникальный temp не может подменить основной cache, но write самого temp не выполняется под mount-transition lock. Это допустимо только при текущем fail-closed no-auto-remount контракте; при будущей реализации remount потребуется отдельный prepare/open ownership contract.
- `EnsureCacheDirectories()` выполняет идемпотентные `mkdir` без отдельного generation callback. Оно не заменяет файлы пользователя, но остаётся SD side effect и должно быть включено в последующий worker/mount lifecycle audit.
- SafeReplace сохраняет backup/rollback, но эта операция не добавляет отдельный `fsdevCommitDevice` durability barrier; не заявлять новую гарантию физической durability выше существовавшей.
- Bounded cancellation не обрывает системные вызовы посреди исполнения.
- Нет аппаратной проверки на физическом Switch.

---

## 2.7. Worker shutdown и безопасная очистка SteamGridDB preview — 2026-12-14

Файлы:
- source/main.cpp;
- source/IconCache.hpp;
- source/SteamGridDbService.hpp и source/SteamGridDbService.cpp;
- include/desknx/GenerationSafeReplace.hpp;
- tests/generation_safe_replace_test.cpp.

Исправлено:
1. Каталоговый worker получил отдельный catalogueStop. Shutdown ставит его до закрытия NS/account services; cancellation predicate проверяется на bounded checkpoints; прогресс/final snapshot больше не публикуются после начала shutdown. Worker join остаётся до catalog::ShutdownServices().
2. IconCache decoder стал read-only: ошибочный/повреждённый image больше не удаляется из файла непосредственно из reader/decode worker. Он возвращает failure/fallback; cache cleanup должен быть отдельной mutation operation.
3. steamGridDbDestroyPreview() больше не вызывает std::remove из UI/render/input path. Он захватывает SD mount generation и ставит preview cleanup job в SteamGridDB worker.
4. Финальное удаление preview-файла выполняется callback-ом через removeFileForGeneration под storageCommitMutex и ControlPlane generation lease. Удаление idempotent: уже отсутствующий файл считается успешной очисткой; stale generation не начинает delete.
5. SteamGridDB service сохраняет только generation-guarded preview cleanup jobs при shutdown и исполняет их после join worker-а. Удалён старый shutdown sweep, который без generation ownership обходил cache directory и удалял произвольные preview files.
6. В host test добавлены stale-generation delete rejection, successful/idempotent removal и injected remove failure/backoff.

Важная граница:
- Это исправляет lifecycle только для временных .preview-*.tmp файлов, которые принадлежат конкретному picker preview. Оно не делает всю SteamGridDB cache транзакционной.
- SteamGridDbCache всё ещё содержит прямые metadata/artwork temp writes + rename, clear/remove и prune/remove_all; network worker jobs пока не несут общий storage generation везде. Это следующий P0-B этап.
- Orphan preview/download temp files, оставшиеся после аварийного завершения/старых версий, намеренно не удаляются без отдельного generation-aware maintenance pass.
- Нет аппаратной проверки на физическом Switch.

## 2.8. Полная generation-bound SteamGridDB cache safety и первый test build — 2026-12-14

Файлы:
- source/SteamGridDbCache.hpp/.cpp;
- source/SteamGridDbService.hpp/.cpp;
- source/main.cpp;
- tests/steamgriddb_cache_test.cpp.

Реализовано:
1. Все persistent mutation/read операции SteamGridDB cache получают immutable CacheStorageContext с SD generation и callbacks владельца хранилища. Final create-directory/replace/remove/remove-tree/restore выполняется через callbacks, которые держат storageCommitMutex и ControlPlane generation lease. Неавторизованный или stale context отклоняется.
2. Metadata и artwork staging-файлы уникальны для операции; artwork commit удерживает backup до metadata commit и пытается восстановить предыдущую картинку при ошибке metadata. clearArtwork сначала публикует metadata без удаляемого artwork и только затем удаляет файл; при сбое остаётся безопасный orphan, а не метаданные на уже удалённый файл.
3. SteamGridDB network jobs связывают cancellation одновременно с UI revision и SD generation. Search, assets, preview, apply и prune несут storage context; временные preview/download файлы уникальны по Title ID, generation и revision.
4. Cache reads, mapping inspection и preview decode привязаны к generation. Cache accounting/prune ограничены по объёму обхода; partial/stale scan не запускает удаление. Prune сообщает deferred removals вместо молчаливого успеха.
5. Чтение/декодирование preview вынесено из render loop; UI получает surface snapshot, а SDL texture upload остаётся на renderer thread. Изменение selected artwork согласовано с decoder read lease.
6. UI actions activate cached artwork / restore system cover исполняются через worker jobs; callbacks проверяют допустимые пути строго внутри DeskNX cache root.

Проверки:
- Test generation-safe SD cache publication and rollback — SUCCESS;
- Test SteamGridDB title matching and cache behavior — SUCCESS;
- Test Media Picker and SteamGridDB modal geometry — SUCCESS;
- Build DeskNX, native standalone NRO и experimental HOME backend workflows — SUCCESS на HEAD 01bb7... / merge ref b344540....
- SD package SHA256 manifest: 30/30 файлов OK.

Ограничения:
- Temporary file data write выполняется worker-ом до final guarded publish; текущий fail-closed no-auto-remount policy обязателен. Это не даёт разрешения вводить automatic remount.
- SafeReplace не добавляет отдельный fsync/fsdevCommitDevice durability barrier.
- Физическая проверка на Nintendo Switch пока не выполнена.
- PR #90 остаётся OPEN/DRAFT; package — test build из stacked PR #88 → #89 → #90, а не опубликованный stable release.

# 3. ЧТО ЕЩЁ НЕ ЗАВЕРШЕНО

Здесь перечислено то, что нельзя выдавать за готовое. Статус обновляй по мере реальной реализации.

## 3.0. SWIDESKNX-inspired frontend port — начат, не завершён

- Draft PR #110: `frontend/swidesknx-visual-port-20261217`, base main `588dff06...`; current docs HEAD `7683125...`, latest functional source checkpoint `c42f539...`.
- Исследован SWIDESKNX snapshot `93e5bfe3...` (2026-12-17 full-bleed Vita artwork update). Он использует отдельный software Canvas/App слой; Transwitch остаётся на SDL2/Horizon и существующих native visual components. Переносится визуальная композиция, а не второй renderer/backend.
- Home: клетки 180×128, 6×3; `HomeWorkspaceGridLayout` владеет paint/touch/drag; grid не заходит на footer. SOCOMA получает full-bleed accent gradient + inset diagonal ribbons + крупный glyph для fallback artwork; Windows 98 сохраняет classic solid fallback. NRO и favorite маркеры theme-owned и не создают hitboxes.
- Library: окно 1150×570; 3×3 cards 230×132; правая detail panel 375×438 с крупной реальной обложкой для Game/Homebrew, widget system icon для виджета. Home и Library используют общий `drawTileCover` painter. Все action hit targets 44 px и находятся внутри panel.
- Widgets: добавлен `ThemeChromeRole::WidgetMetricSurface`. Windows 98 получает белые sunken wells; SOCOMA — inset glass metric cards с active accent rail. Батарея, storage, network, controller, system, Recent/Favorites и Quick Settings используют этот общий metric surface; текст/акцент/успех/предупреждение/ошибка/focus/progress-track читаются из активной темы semantic tokens. Размеры всех шести widget layouts, provider snapshots и input handlers не менялись.
- Regression coverage: `visual_geometry_test` (Home grid, badge and ribbon bounds), `tile_renderer_pixel_test` (gradient/ribbon pixels and blend-state restoration), `theme_modules_test` + `theme_surface_pixel_test` (обе theme grammars and widget metric pixels), `library_widget_touch_geometry_test`, `primary_hit_targets_test`.
- На functional SHA `c42f539...` DeskNX host/build and standalone NRO push+PR завершились SUCCESS; experimental HOME runs cancelled, не засчитываются. На последнем docs-only HEAD `7683125...` запускается новая точная CI-проверка.
- **Не готово:** полноэкранная screenshot matrix для Windows 98/SOCOMA × RU/EN; визуальный review на консоли; оставшиеся Home widget empty/stale/disabled/focus states; Tools/Settings/Quick Settings и diagnostics/modal states требуют последовательного visual review и, где нужно, доработки.
- Физический Switch acceptance, glyph/font flicker, frame pacing, memory/texture budgets, controller/touch feel пока не подтверждены.
- Точный экранный маршрут и ограничения описаны в `docs/SWIDESKNX_FRONTEND_PORT.md`.


## 3.1. SD worker lifecycle — частично; catalogue cache publication закрыт на текущем слое

**Сделано в PR #90:**
- async persistence generation checks и generation-aware publication catalogue/workspace/auxiliary snapshots;
- catalogue scan generation, bounded NRO traversal/cache-read cancellation и stale snapshot rejection;
- catalogue cache writers (catalogue, game names/timestamps, NRO metadata/directory manifests, Games/Homebrew icons) публикуются через один generation-aware replacement callback и unique generation+scan-sequence temp paths;
- generation lease охватывает final SafeReplace rename/backup/rollback под storageCommitMutex;
- catalogueStop cooperatively cancels scan при orderly shutdown до закрытия NS/account services; bounded worker joins остаются частью shutdown order;
- IconCache decoder больше не удаляет corrupt files из read/decode worker;
- SteamGridDB picker preview delete переведён с UI/render thread на worker queue и generation-guarded remove callback. Shutdown сохраняет и дренирует только эти owned cleanup jobs.

**Остаётся:**
- SteamGridDB primary cache mutation/read contract теперь generation-bound: metadata/artwork, mapping reads, cache inspection, activate/restore, clear и bounded prune используют storage context и owner callbacks. Остаточный риск: содержимое уникального temp-файла записывается worker-ом до guarded publish; требуется сохранить no-auto-remount policy до отдельного prepare/open contract;
- generation-aware prepare/open для catalogue и SteamGridDB temp files; mkdir/create directories проходят generation callback, но сами staging writes не удерживают mount mutex на всём протяжении;
- orphan preview/download temp files старых операций требуют отдельного bounded generation-aware maintenance pass; они не удаляются небезопасным sweep при shutdown;
- проверить stale completion и bounded cancellation в IconCache/WorkspaceBackgroundCache, font custom-load worker и widget providers; проверить shutdown join/quiescence и worst-case in-flight Horizon call latency;
- не все Horizon NS calls можно прервать мгновенно; проверять cancellation сразу после завершения таких calls;
- общий shutdown barrier: stop accepting work → cancel → bounded join/quiescence → destroy services/mutexes;
- SD remove/reinsert/remount: auto-remount не разрешать, пока каждый SD worker не имеет согласованного cancellation/quiesce contract.


## 3.2. BackendMachine — host policy есть; adapter contract начат, production migration не начата

Production qlaunch/sysmodule всё ещё имеет собственных владельцев:
- `g_BackendState` / `TransitionTo()`;
- `MenuLiveness` (heartbeat + Busy);
- `PendingOperationGate`;
- `PumpAppletMessages()`;
- `DrainMenuCommands()`;
- `HandleMenuClosed()`;
- Horizon applet holder, AM messages, ECS/hbloader, launch, sleep/wake side effects.

PR #97 добавил pure contract `projects/common/include/desknx/BackendAdapterContract.hpp` и host test `tests/backend_adapter_contract_test.cpp`. В contract сохраняются без потерь AccountUid low/high, title launch flags, request ID, origin (DeskNX command vs external AM), bounded Homebrew path + argv, Sleep/Reboot/Shutdown, holder-stop outcome и ActionExecutionResult с native result code. Host test подключён к experimental backend CI.

Это только data/policy boundary; contract ещё не подключён к production sysmodule. До полной миграции по-прежнему требуется:
- HomebrewStarting vs HomebrewRunning и полноценная передача payload в действующий executor;
- external AM request mapping и background launch arbitration на реальных событиях;
- PendingOperationGate ownership/release/cancel mapping и одноразовое завершение операции;
- holder stop/join outcome mapping в каждый side-effect path;
- Sleep failure, richer wake recovery и отдельные power result paths;
- ordered parity tests старой production логики против нового policy model на adversarial interleavings.

**Запрещено:** подключать вторую независимо изменяемую state machine и второй watchdog рядом со старой. PR #97 намеренно не линкует модель в qlaunch. Сначала complete adapter mapping + parity tests, затем одно контролируемое переключение canonical ownership.

## 3.3. Theme modules — foundation есть, миграция частичная

PR #88/#89 дают общий design system и два статических ThemeModule. Не сделано:
- извлечение всех screen-specific theme drawing branches из `source/main.cpp`;
- полный аудит hard-coded theme colors/strings/labels;
- исправление misleading hard-coded строки `SOCOMA / APPLICATION CONTROL` в Library header для Windows 98;
- screenshot baselines на 1280×720 для Windows 98 и SOCOMA, RU/EN, workspace, Library, Settings, Tools, modal/focus/disabled states;
- проверка всех touch/controller hitboxes после theme extraction;
- измерение performance/alpha/texture behavior на физическом Switch.

## 3.4. Виджеты — спецификация не равна реализации 21 типов

Источники:
- `docs/WIDGETS_CATALOG_FULL_SPEC.md`;
- `docs/WIDGETS_IMPLEMENTATION_ROADMAP.md`;
- `docs/WIDGETS_PRODUCT_SPEC.md`;
- PR #86 (корневой PR текущей stacked release chain; его изменения наследуются PR #87–#100).

Целевой каталог содержит 20 типов — 9 сохранённых базовых + 11 предлагаемых. Это спецификация и план, а не 20 завершённых production-функций. Nextendo удалён из runtime, а старые коды X/P оставлены только как миграционные tombstones в Unsupported tiles.

PR #86 содержит Wave A slices Network Status (P0), Controller Status (P1), snapshot/freshness архитектуру и часть существующих corrections. Он является прямым предком PR #87, далее PR #88–#100; эти изменения уже входят в текущую stacked release chain. Не переносить PR #86 повторно и не менять base refs.

Оставшиеся задачи:
- Clock + Calendar: настоящий once-per-frame time snapshot. Сейчас render path использует локальное время и `strftime/localtime` в нескольких местах; `ClockSnapshot.hpp` содержит календарные метрики, но это ещё не полноценный общий frame snapshot. Тестировать timezone/DST/midnight/month/leap-year.
- Battery/System: typed availability, timestamps, wake/session loss, Atmosphère/SPL behavior.
- Storage: SD generation lifecycle, mount unavailable/recovery, timestamped freshness.
- Recent/Playtime: revisioned bounded data; queried-zero отделять от unknown/not queried.
- Favorites/Game Library: cache invalidation, deleted-title reconciliation, separation Games/Homebrew/Widgets.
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

## P0-A. Довести и верифицировать generation-safe catalogue persistence

**Статус:** основной writer/publish слой реализован в PR #90; этап нельзя закрывать до завершения exact-head CI и оставшихся boundary checks.

1. Поддерживать один `CommitFileCallback` и `CacheCommitContext` для всех catalogue cache writers. Не добавлять отдельные ad-hoc rename helpers.
2. Сохранять уникальность временных путей по mount generation + scan sequence; не возвращаться к общим `.tmp`, разделяемым несколькими workers.
3. Для любой новой cache file операции фиксировать owner, expected generation, temporary path, backup path, cancellation path и failure recovery.
4. Проверять expected generation атомарно с SafeReplace/rollback под `storageCommitMutex`; порядок блокировок — `storageCommitMutex` → ControlPlane lease → file replacement. Не брать storage mutex внутри cache/catalogue/widget/provider mutex.
5. При stale/cancel/error:
   - не публиковать partial manifest;
   - не заменять last-good destination;
   - трогать только temp path, принадлежащий текущему scan;
   - сохранять backup, если replacement/rollback не завершился успешно;
   - оставлять stale/cancelled outcome отдельным от complete/empty.
6. Поддерживать bounded cancellation не только на NRO traversal, но и во всех bounded cache reader loops. Каждый новый parser должен иметь лимит размера, строк и cancellation checkpoints.
7. Уточнить границу durability: SafeReplace обеспечивает последовательность rename/backup/rollback, но не добавляет самостоятельный fsync/fsdevCommit barrier. Не заявлять stronger durability без отдельного дизайна и failure tests.
8. Дополнить host tests сценариями stale generation, successful publish, backup retention/cleanup, publish failure, rollback failure и recovery следующей транзакцией.
9. Отдельно решить generation-aware temp prepare/open и `EnsureCacheDirectories()`. Нынешняя схема безопасна только при текущем no-auto-remount contract; не вводить remount, пока это не закрыто либо не доказано безопасным.

**Критерий выхода:** exact-head host + native CI полностью зелёные; каждый catalogue cache destination публикуется только через generation-guarded callback; stale work не может затронуть last-good file. После этого P0-A переводится в maintenance, а основным этапом становится P0-B worker lifecycle/shutdown.

## P0-B. Завершить cancellation и shutdown остальных workers

**Уже закрытые узкие дефекты:**
- catalogue scan отменяется при orderly shutdown и joined до catalog::ShutdownServices();
- IconCache read/decode worker не делает unguarded delete повреждённых файлов;
- UI/render path только ставит transient SteamGridDB preview cleanup job; actual delete проходит через generation lease под storageCommitMutex;
- queued preview cleanup не теряется при service shutdown: service joins active worker, затем исполняет сохранённые cleanup callbacks.

**Дальнейшие задачи — по порядку:**

1. **SteamGridDB cache transaction boundary — основной интеграционный срез реализован в PR #90.**
   - Storage context с SD generation передаётся через search/assets/preview/apply/prune/cache inspection/mutation; network cancellation срабатывает на revision или generation mismatch.
   - Metadata/artwork publish, mapping, activate/restore, clear, prune и directory creation используют generation-owned callbacks; unique staging paths не разделяются между запросами.
   - Metadata/artwork update имеет rollback/backup semantics; clear публикует inactive metadata до удаления image; bounded accounting отказывается prune на partial/stale scan.
   - Host tests проверяют stale generation, replace/rollback, mapping JSON/read, pruning/defer, decoder leases и generation-bound cache reads. Основные SteamGridDB тесты зелёные на code HEAD 01bb7....
   - Осталось: bounded maintenance старых orphan temp files, prepare/open ownership для длительного staging write, fsync/fsdevCommit durability review; нельзя включать automatic remount.

2. **Font / icon / background asset workers.**
   - Font custom-load: 16 MiB bounded read/chunking есть, но нет cancellation token для SD generation/config revision; протащить revision + generation, discard stale completion и join до TTF/SDL teardown.
   - IconCache и WorkspaceBackgroundCache: сохранить read-only worker contract; не делать destructive cleanup в decoder; проверять stale request/result generation до texture publication, все texture uploads остаются на render thread.
   - Для одного in-flight IMG_Load/SDL decode отмена возможна только до/после вызова; bounded size limit и worker join обязательны.

3. **Widgets / telemetry.**
   - Каждый provider получает immutable input snapshot/revision и обязан discard result после изменения widget/workspace/config/catalogue/SD generation.
   - SystemTelemetry: join уже есть; измерить максимальную задержку активного Horizon call после stop request.

4. **Global shutdown barrier.**
   - Перекрыть admission новых jobs;
   - отменить network/SD workers;
   - сохранить обязательные persistence jobs либо явно отклонить их до destruction;
   - join всех threads;
   - после quiescence закрывать Horizon services, SDL resources, mutexes и SD device.
   - Добавить host policy tests где возможны; на Switch записать removal/sleep/exit order and timings.

5. Не вводить auto-remount до прохождения всех пунктов выше и отдельной hardware matrix.

**Критерий выхода:** каждый worker имеет owner, cancellation contract, generation/revision guard, completion discard, bounded shutdown/join и failure tests; никаких SD mutations из render/input path. Физические SD removal/reinsert, sleep/wake и normal-exit checks проходят на Switch.

## P0-C. Backend adapter contract и parity (без ранней миграции)

**Начато в PR #97:** создан host-testable data contract для AccountUid/flags/title origin, external AM requests, Homebrew path+argv, typed power action, holder-stop outcome и Horizon action result. Новый контракт остаётся pure data/policy code и пока не подключён к qlaunch.

1. Перепроверить `docs/BACKEND_RUNTIME_EVENT_MAP.md` по реальным обработчикам в `projects/sSystem/source/main.cpp`.
2. Дополнить contract для HomebrewStarting/HomebrewRunning, external AM observation ordering, holder join/close transaction, gate release result и sleep/wake recovery outcomes.
3. Добавить thin adapter, который транслирует только validated Horizon observations в одну policy instance, а действия выполняет через явный executor; libnx/Atmosphère calls остаются вне pure model.
4. Добавить ordered parity harness старой production логики и новой модели на одной последовательности событий; покрыть задержанные/дублированные события и failed side effects.
5. Проверить idempotent gate release: menu close, cancel, timeout, SD removal, sleep and stop failure; ни один сценарий не должен выполнить deferred intent дважды.
6. Только после parity проектировать единый canonical owner в qlaunch, с rollback/feature gate.
7. Не включать одновременно старый и новый watchdog/state owner.

**Критерий выхода:** документированное соответствие каждого production event и action + parity tests для всех side-effect boundaries; production build сохраняет прежнего владельца состояния до доказанного переключения.

## P0-D. Frontend Overhaul / font reliability

**Статус на 2026-12-17:** shared design-system and the two theme modules are in main through PR #108/#109. Draft PR #110 now carries native Home, Library, full-bleed fallback artwork and theme-owned widget metric styling. Exact functional source checkpoint `c42f539...` has DeskNX host/build and standalone NRO push+PR SUCCESS; experimental HOME runs were cancelled and require a fresh exact-head run. The latest docs-only head `7683125...` also requires exact-head checks. Screenshot and physical Switch acceptance remain open.

**Статус:** была начата в PR #103. Home footer now uses theme-owned shell and contrast tokens; compact RU action labels avoid obvious width overruns, pending visual proof.

1. Runtime package содержит полный `switch/DeskNX/media`, а не только DeskNX.nro; Google Fonts pinned to immutable revision; SFNT/cmap/Russian glyph validation запускается на packaging.
2. Glyph fallback проверяет UTF-8 codepoints перед растеризацией; missing / malformed / non-BMP glyphs переходят на deterministic bitmap fallback, misses memoized. Custom font candidate допускается только после Latin/RU probe including Ё; last-known-good face не заменяется до успешной проверки.
3. Первый UI pass затрагивает Home header/workspace/footer, Library, Tools, Settings, Quick Settings, empty desktop, Recent/Favorites. Footer now resolves `WorkspaceFooter` from ThemeModule: Windows 98 opaque raised gray; SOCOMA elevated glass with accent rail. Footer action labels RU/EN and use Body/Caption roles. Existing geometry/input mapping remains unchanged.
4. Full font lifecycle не закрыт: PL/TTF init failures, renderer/device reset, raster/texture upload errors, stale worker completion, SD generation invalidation, cancellation and bounded shutdown требуют failure-injection and platform tests.
5. Next Home pass should replace legacy screen composition incrementally: workspace backdrop/frame, tile focus and label treatment, dock/footer balance; do not rewrite all `drawScreen()` at once. Capture 1280×720 Windows 98/SOCOMA × RU/EN, long strings and focus/pressed/disabled/modal states.
6. No physical Switch acceptance: font appearance, clipping, texture/memory budget, frame pacing and controller/touch feel remain unverified.

**Критерий выхода:** exact-head host + standalone NRO + experimental HOME target CI зелёные; screenshot matrix приложена; geometry/input parity сохранена; реальный Switch подтверждает шрифты, clipping, frame pacing, memory и controller/touch feel.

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

### 2026-12-17 — Frontend port phases 4–5: cover fallback and theme-owned widget metrics

- **Branch / PR:** `frontend/swidesknx-visual-port-20261217`, PR #110 (open, Draft), base `main` `588dff060dfc3c98751690c3a488adba4b086ddc`.
- **Source checkpoint:** `c42f539188612d8d53180d11c289260e8d7241a2`. Updated screen-map guide: `7683125ac6b75816e8337e03aa91499f4c6e4dfd`.
- **Reference:** SWIDESKNX latest inspected commit `93e5bfe3c10b319f15a3a98b26610051010fbaa1`, adding full-bleed Vita artwork. The reference app has a separate software Canvas/App architecture and no root LICENSE file in the inspected snapshot; no SWIDESKNX code files are copied.
- **Fallback artwork:** `HomeArtworkFallbackLayout` supplies deterministic, rounded-corner-safe diagonal ribbon geometry. SOCOMA fallback cards use an accent-derived gradient, ribbons and a large title/NRO glyph; Windows 98 remains classic solid. `TileRenderer::artworkGradient` and `artworkRibbon` render with SDL geometry, preserve blend state and do not allocate new tile textures.
- **Shared artwork:** Library cards and selected detail use the same `drawTileCover` painter as Home; real cover cache remains first priority, fallback art, title scrim and badges are consistent. Widget detail remains native icon-based.
- **Widget visual system:** added `ThemeChromeRole::WidgetMetricSurface`. Windows 98 uses white sunken metric wells, SOCOMA uses inset-glass cells and active accent rails. Widget text, values, statuses, focus and progress track now use theme semantic tokens rather than one fixed light/dark palette. Six widget sizes, snapshots, availability states, data providers, input and persistence are unchanged.
- **Tests:** geometry, SDL software pixels, renderer blend-state restoration, two-theme metric-surface contrast/pixels, Library card/touch geometry and action hit-target tests were expanded.
- **Exact CI on source SHA `c42f539...`:** Build DeskNX push `50115461180` and PR `50115479365` — **SUCCESS**; standalone NRO push `50115460876` and PR `50115479290` — **SUCCESS**; experimental HOME push `50115460918` and PR `50115479289` — **CANCELLED**, not a pass.
- **Build correction:** intermediate SHA `b2ec0eb7...` failed compile because `widgetTokens` was referenced outside its local scope. The token source was moved to the outer tile scope and idle edges now fall back to the active theme's semantic edge token. These fixes are in `c42f539...`; DeskNX and NRO exact-head checks then passed.
- **Still open:** new exact-head CI after the documentation update, experimental HOME target confirmation, Home/Library screenshot matrix, remaining Settings/Tools/Quick Settings/diagnostics/modal states, and physical Nintendo Switch validation.
- **Next:** verify the new PR head, then continue screen-by-screen visual review of Home and Library before advancing Settings/Tools states. Keep PR #110 Draft until the complete 1280×720 two-theme RU/EN matrix and target builds are clean.

### 2026-12-17 — Frontend port phase 4: Library artwork preview and hit-target containment

- **Branch / PR:** `frontend/swidesknx-visual-port-20261217`, PR #110 (open, Draft), base main `588dff060dfc3c98751690c3a488adba4b086ddc`.
- **Implementation checkpoint:** `593a7f48d54cb0de8b3d6cb2ab13249dc1c22a00`; screen-map documentation updated in a subsequent commit.
- **Library detail surface:** expanded from 375×432 to 375×438 at (825,180). This fixes the 4 px overflow where the bottom 44 px action hit targets exceeded the former panel bottom.
- **Selected preview:** Games and Homebrew now show a larger full-cover artwork card in the right detail panel via the existing `TileRenderer` and artwork cache; title remains readable in the gradient label strip. The preview always uses Cover independently of active workspace artwork mode. Widget detail keeps its native system icon and text title.
- **Shared geometry/test:** `LibraryDetailLayout` now owns the panel and preview bounds; primary hit-target tests assert that preview, Add, Favorite, Edit, Rename and Cover targets are all inside the detail panel.
- **Compatibility:** no catalogue model, persistent format, launch or backend changes. The selected artwork lookup reuses the current IconCache/renderer path; no decoding or I/O was added to the drawing path.
- **Build note:** earlier exact-head NRO push run `50109453706` failed in `Build native SDL2 application` because `themeChrome()` was referenced before declaration in the new Home badge code. The calls were corrected to the already available `gUiComponents.chromeStyle()` API in commit `8bff2185deece97d6344a232d088aeb3b28770d3`. This is a fixed compile-order/API issue; the corrected head and this additional Library slice still require their own exact-head workflows.
- **Remaining:** exact-head host/DeskNX, NRO and HOME checks; visual screenshots of both themes and languages; Settings, Tools/Quick Settings, diagnostics, modals/pickers; Home widget availability/focus polish; physical Switch acceptance.
- **Next:** verify all three workflows on the final PR SHA, then capture/review the Home and Library 1280×720 theme/language matrix before further screen migration.

### 2026-12-17 — Frontend port phase 3: Home tile identity markers

- **Branch / PR:** `frontend/swidesknx-visual-port-20261217`, PR #110 (open, Draft), base `main` `588dff060dfc3c98751690c3a488adba4b086ddc`.
- **Source implementation checkpoint:** `ffdb2419615cf63f1b7ee72392efad5be98c9617`; `docs/SWIDESKNX_FRONTEND_PORT.md` subsequently records the current screen mapping.
- **Changed:** `include/desknx/VisualContracts.hpp` adds `HomeTileBadgeLayout`; `source/main.cpp` draws a theme-owned HOMEBREW badge on NRO tiles and a star on favorited installed games; `tests/visual_geometry_test.cpp` checks the smallest viewport, badge containment, badge separation and leading-corner fallback.
- **Behavior:** favorited installed games read the already loaded favorites vector; NRO is explicitly labeled; suspended HOME applet games put the star on the left so it never covers the existing RESUME badge. Markers are visual-only and are not hit targets.
- **Compatibility:** no new persistent data, no backend changes, no catalogue rescan, and no render-loop file/network/Horizon calls. Theme identities and tile IDs unchanged.
- **Checks:** new source/documentation tip requires a fresh exact-head set of DeskNX/host, standalone NRO, and experimental HOME workflows. Do not copy previous SHA results forward. Physical Switch acceptance remains open.
- **Next:** verify the new exact-head workflows, then continue Home widget focus/availability states while preserving each widget's typed availability and all six supported sizes.

### 2026-12-17 — Frontend port follow-up: Library detail geometry review

- **Branch / PR:** `frontend/swidesknx-visual-port-20261217`, PR #110 (open, Draft), base `main` at `588dff060dfc3c98751690c3a488adba4b086ddc`.
- **Implementation checkpoint before this journal update:** `f354320ce9270b09d94684fa604b3f3f1a8eaccf`.
- **Review corrections:** moved the selected-item Library preview up to leave a visible gap before its title; separated Favorite/Rename/Cover action hit targets so they cannot overlap; added explicit geometry assertions for those boundaries and for all three Library columns.
- **Home+Library code remains:** one Home layout contract; Library 230×132 cover cards, 730×420 list surface and 375×432 details pane. All geometry is reused by paint/touch. No duplicate data/model/renderer added.
- **Checks at the implementation checkpoint:** push runs `50025117935`, `50025117944`, `50025118021`; PR runs `50025120676`, `50025120728`, `50025120756`. At snapshot, all were in progress or queued. No success is claimed. This log write creates a new branch tip.
- **Remaining:** visual review via screenshots, Home widget states, Settings, Tools/Quick Settings, diagnostics, modal/picker polish, two-theme RU/EN screenshots, standalone NRO/HOME exact-head CI and physical Switch verification.
- **Next:** verify all three workflows on the post-journal PR head before further source changes; then establish a deterministic screenshot matrix and continue the Home/workspace visual hierarchy.


### 2026-12-17 — SWIDESKNX-inspired frontend port, phase 2: Library

- **Branch / PR:** `frontend/swidesknx-visual-port-20261217`, PR #110 (open, Draft), base `main`.
- **Functional code + port-spec checkpoint:** `f354320ce9270b09d94684fa604b3f3f1a8eaccf`. This progress-log update is a subsequent documentation commit; check the branch ref for the resulting exact tip before interpreting CI.
- **Home retained:** 180×128 cells, 6×3 from (65,134), shared `HomeWorkspaceGridLayout` drives paint/touch/drag, footer starts at y=548, grid ends at y=542.
- **Library:** modal `{65,70,1150,570}`; list surface `{85,192,730,420}`; 3×3 cards 230×132 at (100,200), 240/140 pitch; detail panel `{825,180,375,432}`. Primary Add and secondary Favorite/Edit/Rename/Cover targets are 44 px high and remain disjoint. Rendering and touch selection use the same `LibraryCardGridLayout` / `LibraryDetailLayout` values.
- **Files updated:** `include/desknx/VisualContracts.hpp`, `source/main.cpp`, `tests/library_widget_touch_geometry_test.cpp`, `tests/primary_hit_targets_test.cpp`, `docs/SWIDESKNX_FRONTEND_PORT.md`; earlier phase also changed theme/test files and introduced the Home geometry.
- **Compatibility:** no catalogue/model/navigation/launch/backend or persistent layout format change. No filesystem/network/Horizon work added to render traversal. Exactly two persisted themes remain; SOCOMA grid tint was reduced without changing Windows 98.
- **Checks:** exact checkpoint `f94a34c...` push runs `50024889560`, `50024889648`, `50024889728`; PR runs `50024900110`, `50024900067`, `50024900081`. At the check snapshot, two push runs were in progress and the others queued. No SUCCESS is claimed for this checkpoint. The final docs commit creates a new head and must be checked separately.
- **Remaining:** finish Home card/widget visuals and states, Library visual review and empty/error/selection states, Settings, Tools/Quick Settings, pickers/modals, motion, and the 1280×720 Windows 98/SOCOMA × RU/EN screenshot matrix. Physical Switch acceptance remains open.
- **Next engineering step:** verify all three exact-head workflows on the final PR SHA; then continue with the Home tile/widget composition and establish repeatable screenshot baselines before advancing additional screens.


### 2026-12-17 — SWIDESKNX-inspired native frontend port, phase 1

- **Branch / PR:** `frontend/swidesknx-visual-port-20261217`, PR #110 (open, Draft), base `main`.
- **Base main SHA:** `588dff060dfc3c98751690c3a488adba4b086ddc`. **PR head at journal update:** `f354320ce9270b09d94684fa604b3f3f1a8eaccf`.
- **Сверка main:** PR #108 merged at `d72bbcf1e936b764618107332aebed5f4594996a`; PR #109 merged at `588dff060dfc3c98751690c3a488adba4b086ddc`. Exact-main DeskNX/NRO/HOME runs `49998817807`, `49998817847`, `49998817776` are SUCCESS.
- **Files:** `include/desknx/VisualContracts.hpp` adds `HomeWorkspaceGridLayout`; `source/main.cpp` uses that single geometry for tile paint, grid layout, pointer selection and drag mapping; `source/themes/SOCOMA/SocomaTheme.cpp` reduces workspace grid line opacity; `tests/visual_geometry_test.cpp` and `tests/theme_modules_test.cpp` add regression assertions; `docs/SWIDESKNX_FRONTEND_PORT.md` records the clean native port strategy and full screen sequence.
- **Behavior:** home cells change from 154×112 to 180×128 at (65,134), with 6×3 layout, 14 px X / 12 px Y gaps, right edge 1215 and bottom edge 542. Footer begins at y=548; footer and dock geometry/actions are unchanged. Invalid span geometry returns an empty rect. No launch/backend/persistence/theme ID changes.
- **License/architecture:** the inspected SWIDESKNX snapshot has no root LICENSE file and uses a separate renderer/App architecture. This branch reimplements the visual direction using Transwitch's existing SDL2 components instead of copying its source or adding a second UI stack.
- **Tests:** geometry and theme regression tests are added and wired into existing Build DeskNX / HOME host-test steps. On this journal update, all 3 push and 3 pull_request workflows for PR head `e5f23de...` were in progress; no success is claimed yet. Exact-head runs: `50023919499`, `50023919721`, `50023919410`, `50024008015`, `50024007888`, `50024008387`.
- **Остаётся:** finish widget visual hierarchy/focus, Library, Settings, Tools/Quick Settings, all modal/picker states, RU/EN screenshots for both themes, and physical Switch verification. This PR remains Draft and must not be merged as a completed frontend port.
- **Следующий шаг:** review exact-head CI and runtime screenshots, then port the Library screen against its current catalogue snapshot, card-grid contracts and SteamGridDB cache without changing catalogue or launch semantics.


### 2026-12-14 — Home footer: контекстные подсказки и читаемые действия

- PR / branch: PR #103 / `frontend/overhaul-20261214`, open/draft; base PR #100 сохранён.
- Previous HEAD: `ab27fca0f3fdb170f0705c5ca17998a8d6a006aa`.
- New functional HEAD: `9df545855b4c01e7301a97f1260c803b34d6eee7`; audit docs follow-up: `8e537cceab976efb4266cf4148da0a1b53fbba4f`.
- Изменено: Home footer action hints в `source/main.cpp` — RU/EN для normal/resume/edit/drag; Body text для действий, Caption для физических key labels; size/remove/widget settings controls приведены к общей hierarchy. `WorkspaceFooterLayout` и все hitboxes/action mappings без изменений.
- Документы: `docs/FRONTEND_SCREEN_AUDIT.md` обновлён по новому main.cpp blob и описывает частичную готовность Home footer.
- Тесты: отдельные host tests не добавлялись для copy-only paint изменения; существующие visual geometry contracts не менялись. Exact-head host, standalone NRO и HOME CI обязательны.
- CI: на предыдущем exact HEAD `ab27fca...` все шесть PR/push workflows SUCCESS (PR: `49296416936`, `49296416932`, `49296416712`; push: `49296405558`, `49296405207`, `49296405254`). Новые commits должны проверяться заново.
- Завершено: footer hint text и controller key hierarchy улучшены, RU/EN поддержаны.
- Частично / не завершено: визуальные captures, clipping review, полноценная theme composition, font lifecycle failure matrix и физический Switch test.
- Риски / блокеры: визуальное соответствие 1280×720 и длинным RU labels пока не подтверждено на рендерере; сборка нового exact HEAD ожидается.
- Следующий шаг: exact-head CI → оставшиеся Home regions → визуальные baselines.



### 2026-12-14 — Frontend Overhaul, font fallback, package repair and stack repair

- PR / branch: PR #103, frontend/overhaul-20261214, based directly on PR #100 exact HEAD 686b40794273702d44f0836227ae45552f9a685d.
- PR #103 implementation checkpoint: 1cd2c42587f5be11a65ff83be442ac99e507f102 (adds native runtime media to artifacts, release tarball, and build-nro PR/push validation triggers).
- Stack defect discovered and corrected: PR #101 head was diverged from its declared PR #100 base and omitted the two corrective commits; PR #102 consequently compiled the stale widget_config_test fixture and failed at Test widget configuration persistence and validation (run 49249352112). All work was transferred to PR #103 based directly on #100; PR #101/#102 are closed as superseded.
- Source audit: drawScreen() still composes major screen families in one ~2,095-line function in source/main.cpp; a static scan found at least 129 literal scale-1 text calls. docs/FRONTEND_SCREEN_AUDIT.md maps Home, Library, Tools, Settings, Quick Settings, diagnostics, modal/picker and widget areas.
- Runtime font fix: FontGlyphPolicy checks per-string BMP glyph coverage with TTF_GlyphIsProvided; missing/malformed/non-BMP glyphs go to the Cyrillic bitmap fallback rather than .notdef; missing glyph keys are memoized. Added host regression test.
- Packaging root cause: DeskNX-native-nro previously contained only DeskNX.nro, while the auto-selected Noto Sans/Open Sans assets were shipped only in DeskNX-sdcard. Startup probes sdmc:/switch/DeskNX/media/fonts; copying only the NRO therefore forced Horizon/system and bitmap fallback. PR #103 now includes the full switch/DeskNX runtime media directory in native artifacts, creates DeskNX-native-runtime.tar.gz for tag releases, and updates README install guidance.
- Deterministic asset input: Google Fonts source pinned to immutable commit 7a92fad970e79826733300494456a860f010669a; package-time validator checks SFNT bounds and Russian alphabet + Ё/ё coverage.
- CI: exact implementation checkpoint a8ff7ee842141d80636d36a3138a24c4e0c14f64 completed Build DeskNX PR run 49250179643 SUCCESS (host tests, package validator, standalone NRO, HOME library applet). Experimental HOME backend PR run 49250179647 was still building Atmosphere libstratosphere at last poll. After runtime packaging changes, latest exact-head PR runs 49251189576 (Build DeskNX), 49251189800 (native NRO packaging) and 49251191748 (experimental HOME backend) are in progress. The previous checkpoint's host tests/package validator and native builds passed, but the latest package workflow must finish before calling the package fix validated.
- Завершено: first concrete font glyph fallback, deterministic font source, font asset validation, complete native runtime asset packaging, source map and stack ancestry repair.
- Частично / не завершено: full PL/TTF lifecycle audit, last-known-good promotion, renderer reset, raster/upload failure, SD removal/cancellation/shutdown; actual visual baselines; no major screen redesign delivered yet.
- Риски / блокеры: exact-head target build/package validation after packaging changes; real Switch hardware validation remains required. Bitmap fallback is a safety net, not a replacement for full-quality Noto Sans.
- Следующий шаг: finish exact-head CI; complete FontRenderer lifecycle audit; then deliver Home as the first complete screen slice in both themes and languages.


### 2026-12-14 — Lossless Horizon adapter contract (без раннего переключения qlaunch)

- PR / branch: PR #97, `runtime/horizon-adapter-contract-20261214`, OPEN/DRAFT; base PR #96.
- Previous HEAD: PR #96 `52b0d264a49dd891d9760c01a7daca061ff531b1`.
- New HEAD at this update: current PR #97 branch; verify exact SHA again before next update.
- Изменено: добавлен `projects/common/include/desknx/BackendAdapterContract.hpp`, `tests/backend_adapter_contract_test.cpp`; host test подключён в `.github/workflows/build-system-backend.yml`.
- Contract сохраняет title ID, AccountUid low/high, launch flags, request ID и origin (DeskNX vs external AM); background start разрешён только external AM; Homebrew request содержит bounded path + argv; Sleep/Reboot/Shutdown различаются; holder-stop result и action outcome/native result описаны явно.
- Тесты: локальная сборка `g++ -std=c++17 -Wall -Wextra -Werror` и запуск завершились `backend_adapter_contract_test: ok`. Это локальная host validation, не замена exact CI.
- CI exact HEAD (на момент записи): backend push `49226769373` IN_PROGRESS; backend PR `49226898341` IN_PROGRESS.
- Завершено: pure transfer contract, path/metadata validators, explicit result types и host test.
- Частично / не завершено: contract не подключён к `projects/sSystem`; отсутствуют полноценный event/action adapter, parity suite, operation gate mapping, HomebrewStarting/Running и sleep recovery mapping.
- Риски / блокеры: не вводить вторую state owner/watchdog. qlaunch остаётся experimental; hardware acceptance не выполнен.
- Следующий шаг: дождаться exact-head CI, затем расширить contract для holder/gate/sleep lifecycle и добавить ordered parity harness без изменения production owner.



### 2026-12-14 — Nextendo полностью выведен из DeskNX; follow-up PR #96

- PR / branch: PR #96, `remove/nextendo-retirement-20261214`, OPEN/DRAFT; base — PR #90 branch.
- Previous HEAD: `0365f7a2baaaacb3130290192075e2f171cbc7f3` (PR #90 exact HEAD).
- New HEAD after test correction: `6ce9c4b039cdc6bae4514609a2ba18fa167d2a20`.
- Изменено: удалены presence feed, signed game catalog, Nextendo widget/modal/settings/Client ID/diagnostics/player badges, overlay source/workflow/tests/license; libsodium-only dependency удалена из Makefiles и CI. Native UI и продуктовые документы очищены. `HOME_INTEGRATION.md` исправлен: NRO и HOME Applet используют native C++/SDL2, никакого WebKit/React standalone runtime нет.
- Data compatibility: persisted codes X/P теперь преобразуются в inert `Unsupported` tiles с сохранением unknown type code, title, payload и геометрии; добавлен parse/serialize round-trip test. X/P не переиспользуются.
- Widget catalog/docs: согласованы 20 целевых типов (9 базовых + 11 предлагаемых). Network Status описан только как локальный Horizon/SystemTelemetry status. Friends остаётся DEFERRED без провайдера/permission contract.
- Проверка исходников: дерево репозитория не содержит путей с Nextendo-именами; `source/main.cpp` очищен от всех runtime references; старые handoff/changelog snapshots могут содержать исторические упоминания и не являются active spec.
- Тесты: первый exact-head host run обнаружил ошибку в новых тестовых assertions — ожидались буквальные `\\t`, а serializer выдаёт таб-разделители. Исправлено в `6ce9c4b0...`. Повторный запуск exact-head CI pending/in progress на момент записи; результата успеха пока нет.
- CI exact HEAD: backend push run `49225742930` IN_PROGRESS; backend PR run `49225751233` PENDING; более ранний run `49225448591` FAILED на предыдущем SHA `e11e76d...`, не переносить его на исправленный HEAD.
- Завершено: код/файлы Nextendo удалены; build deps/CI targets удалены; X/P migration preservation test добавлен; активные product/widget docs переписаны.
- Частично / не завершено: exact-head CI; проверить остальные документные mentions и tests на X/P; аппаратный smoke test не выполнен. Production qlaunch state owner не переключался.
- Риски / блокеры: installer/qlaunch остаётся experimental; нельзя устанавливать system override на основной Switch до backend adapter/parity/recovery/hardware acceptance. No-auto-remount остаётся обязательным.
- Следующий шаг: дождаться exact-head CI результата, исправить оставшиеся failures, затем продолжить P0 worker lifecycle и BackendMachine adapter/parity, не создавая второго state/watchdog owner.

### 2026-12-14 — Первый пригодный standalone test build и SteamGridDB cache transaction

- PR / branch: PR #90, runtime/backend-machine-idempotency-20261211, OPEN/DRAFT; base PR #89.
- Previous documented code checkpoint: 33bfe61d4dca671e02863515d2755a508b91f403. New code HEAD: 01bb7fad0bcd4a83a96b7504bf14a41e4f12732e.
- Build merge commit: b34454061beafdf829b82ba2d9c6457bc9a96be3 (PR #89 base a759d4f... + PR #90 head 01bb7...).
- Изменено: SteamGridDbCache.hpp/.cpp, SteamGridDbService.hpp/.cpp, main.cpp, steamgriddb_cache_test.cpp; дополнена тестовая сборка и provenance.
- Реализовано: SD-generation capability/context для cache read/write/mutation jobs; revision+generation cancellation network; уникальные staging names; backup/rollback для art+metadata; metadata-first clear; generation-aware mapping/cache inspection/prune; bounded cache accounting и deferred cleanup; decoder lease и preview surface snapshot; защищённые callbacks для create-directory/replace/remove/remove-tree/restore.
- Тесты: generation-safe SD cache publication/rollback — SUCCESS; SteamGridDB title matching/cache behavior — SUCCESS; Media Picker/Nextendo/SteamGridDB modal geometry — SUCCESS; SD-package SHA256SUMS — 30/30 OK.
- CI exact code HEAD 01bb7...: Build DeskNX PR run 49177345747 SUCCESS; experimental HOME backend PR run 49177345757 SUCCESS; experimental HOME backend push run 49177341504 SUCCESS. Native standalone NRO, HOME applet compile, target-aware hbloader and qlaunch backend build завершились успешно.
- Артефакты: DeskNX-sdcard ID 16702707279, SHA256 23ec706e48678e4d55521c26600b065b09e2e43108b47f4725fda3f2c6428003; DeskNX-native-nro ID 16703031585, SHA256 03d734ce1e2097ddbca651cfb162ac2f1c260327629252eda04b5f30b646d1c1.
- Частично / не завершено: нет физической проверки на Nintendo Switch; staging file writes требуют отдельного prepare/open contract до будущего auto-remount; font/background/widget workers ещё не прошли полный lifecycle audit; stable release и qlaunch replacement не заявляются. Nextendo worker audit item был снят после удаления интеграции в PR #96.
- Риски / блокеры: PR остаётся draft; HOME/system bundle экспериментальный; no-auto-remount обязательно; SafeReplace не добавляет отдельный fsync/fsdevCommit barrier.
- Следующий шаг: пользовательский smoke-test standalone NRO на Switch; затем закрыть оставшиеся font/background/widget/Nextendo worker cancellation/shutdown gaps и пройти hardware acceptance matrix.

---

### 2026-12-14 — Worker shutdown и безопасная очистка SteamGridDB preview

- PR / branch: PR #90, runtime/backend-machine-idempotency-20261211, OPEN/DRAFT, base PR #89.
- Previous code HEAD: f84b8e278411db8aeced6f00ce987a7dcaed1930.
- New code HEAD: 33bfe61d4dca671e02863515d2755a508b91f403.
- Изменено: source/main.cpp, source/IconCache.hpp, source/SteamGridDbService.hpp/.cpp, include/desknx/GenerationSafeReplace.hpp, tests/generation_safe_replace_test.cpp.
- Исправлено: catalogue worker cancellation при orderly shutdown; decoder IconCache не удаляет файлы на ошибке чтения; SteamGridDB preview cleanup moved off render/input path; cleanup job carries expected SD generation, удаление защищено ControlPlane lease под storage lock; queued cleanup jobs сохраняются и исполняются после worker join, вместо небезопасного shutdown directory sweep.
- Regression tests: stale-generation remove rejected before filesystem mutation; successful removal; idempotent ENOENT; injected remove failure enters ControlPlane backoff. В обоих build workflows этот test уже подключён как host test step.
- CI exact code HEAD 33bfe61...: Build DeskNX PR 49171324715 завершился SUCCESS (host tests, NRO scanner, generation-safe replacement/removal test, standalone NRO, HOME library applet). HOME backend PR 49171324733 и push 49171319462 отменены последующими commits до libnx/qlaunch завершения. На промежуточном docs-only HEAD 546e576... scanner/cache tests были SUCCESS, но следующие native/backend этапы ещё не завершились. На docs-only HEAD 90c3bd57... exact-head runs 49171726430 / 49171726413 / 49171719646 были IN_PROGRESS во время container initialization; host/native steps ещё pending.
- Частично / не завершено: SteamGridDB persistent metadata/artwork cache mutations, clear/prune/remove_all и network jobs всё ещё требуют полной storage-generation transaction contract. Orphan temp files не удаляются без отдельного generation-aware maintenance pass. Font/WorkspaceBackground/IconCache/Widgets/Nextendo/Telemetry worker inventory ещё требует полного audit.
- Риски / блокеры: нет аппаратной проверки; no-auto-remount остаётся обязательным; SafeReplace/delete helpers не заявляют новый fsync durability barrier; производственная qlaunch state owner не менялась.
- Следующий шаг: P0-B1 — общий generation/revision/cancellation context для SteamGridDB jobs и транзакционные APIs для cache write/remove/prune, начиная с metadata/artwork writer и затем clear/prune.

---

### 2026-12-14 — Generation-safe catalogue cache publication и bounded cache-reader cancellation

- PR / branch: PR #90, `runtime/backend-machine-idempotency-20261211`; open/draft, base PR #89.
- Previous HEAD перед серией: `aea1e98bea8797e8961187107e72069ae0fd2d39`.
- New source HEAD на момент этой записи: `bdf8a99fd2c5ac9d05ed51211b3752942704b7cf`.
- Документационные follow-up commits в этой же ветке: `73cc3e2678d2fc6f11b129596cf9b760602e8230` (этот журнал) и `241ded4455f124c420cddb1d1561380e341edb6f` (release plan); текущий branch HEAD после них — `241ded4455f124c420cddb1d1561380e341edb6f`.
- Изменено: добавлен `include/desknx/GenerationSafeReplace.hpp`; обновлены `source/catalog.hpp`, `source/catalog.cpp`, `source/main.cpp`; добавлен `tests/generation_safe_replace_test.cpp`; в обоих native/backend workflows добавлен отдельный host-test step.
- Реализовано: все catalogue cache writers (catalogue, game names/timestamps, NRO metadata/directory manifests, icons) используют generation callback и scan-specific temp paths; final replace/backup/rollback выполняется при удерживаемом `storageCommitMutex` и проверке ControlPlane lease. Удалены unguarded corrupt-icon unlink paths. Catalogue logger переведён на central async diagnostics writer. Cache readers получили bounded cancellation с шагом 64 записи, включая offline stale-cache fallback.
- Тесты: `generation_safe_replace_test.cpp` проверяет stale rejection до rename, success/backup, backup cleanup, failed publish + rollback, rollback failure с recoverable backup. На exact HEAD `bdf8a99...` test шаг SUCCESS: Build DeskNX PR run `49170056871`; experimental HOME backend PR run `49170056994`; experimental HOME backend push run `49170050232`. NRO scanner test также SUCCESS в этих же трёх runs.
- CI на exact HEAD: все три workflows ещё выполнялись на момент записи. В Build DeskNX PR run `49170056871` не было failure; в HOME backend PR/push runs `49170056994` / `49170050232` host тесты и generation/cache test прошли; compatible libnx build ещё выполнялся. Не объявлять весь CI green до завершения каждого workflow.
- Исправления по дороге: исправлены SafeReplace header include, workflow include path и namespace в host test; после ошибок промежуточных SHA были запущены новые exact-head проверки. Промежуточные FAILED runs не относятся к текущему HEAD.
- Частично / не завершено: temp write и `EnsureCacheDirectories()` ещё не generation-locked; SafeReplace не добавляет fsync/fsdevCommit barrier; один текущий синхронный системный вызов нельзя прервать до следующего checkpoint. Не-аудированные SD workers и shutdown barrier остаются.
- Риски / блокеры: нет проверки на физическом Switch; no-auto-remount остаётся обязательным до закрытия worker lifecycle. Не менять production qlaunch canonical state owner в рамках этого этапа.
- Следующий шаг: P0-B — полный inventory cancellation/revision/shutdown всех SD/network/artwork/font/widget workers и проектирование stop-accepting → cancel → join/quiescence barrier. После возврата точных CI результатов обновить статус, затем продолжать P0-B.
 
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
- `docs/WIDGETS_CATALOG_FULL_SPEC.md` — согласованный целевой каталог 20 виджетов (9 базовых + 11 предлагаемых); Nextendo исключён.
- `docs/WIDGETS_IMPLEMENTATION_ROADMAP.md` — реальные widget implementation waves и exit criteria.
- `docs/AI_HANDOVER_2026-12-13.md` и `docs/AI_SESSION_HANDOFF_2026-12-13.md` — исторические handoff snapshots. Сверяй их с этим файлом и актуальным GitHub; при расхождении они не authoritative.
- Код и тесты на текущем точном HEAD — окончательная истина по реализации.
- GitHub Actions на exact HEAD — окончательная истина по CI.
- Физический Nintendo Switch с записанными firmware/toolchain/logs — единственная истина по hardware acceptance.

**Главное правило:** после каждого изменения кода обнови этот файл. Следующий агент должен иметь возможность продолжить работу, не спрашивая пользователя, что было сделано, что осталось и какой конкретный шаг выполнять следующим.


## 2026-12-14 — Visual rebuild V0: both theme profiles replaced

**Branch:** `frontend/visual-rebuild-reset-20261214`  
**Base:** `frontend/overhaul-20261214` (`198dd3fc36b3400510bdad7a8b3ae400163e26d5`)

- Replaced the Windows 98 theme profile with a new Classic Workstation system: teal canvas, opaque silver panels, consistent raised/sunken bevels, navy active/title surfaces and white inset list wells.
- Replaced SOCOMA with a new Midnight Glass profile: ink/blue graphite canvas, cool-tinted layered surfaces, restrained accent rules, clearer elevated/inset separation and optional focus glow.
- Kept the persisted theme IDs, keys and indices (Windows 98 = 0; SOCOMA = 1); existing user settings/layouts remain compatible.
- Reworked theme contract tests to assert the new visual invariants and verify that the two grammars remain independent.
- Added `docs/VISUAL_REBUILD_2026-12-14.md` with the screen-by-screen visual target, font/renderer lifecycle gates, delivery sequence and Definition of Done.
- Updated `docs/DESIGN_SYSTEM.md` to replace the previous palette/material specification.

**Not complete / not claimed:** this V0 replaces the two theme profiles and their reusable component contracts. It does not yet migrate every legacy painter in `source/main.cpp`, prove that every screen uses the new styles, close font flicker, validate renderer reset, provide the four-way screenshot matrix or pass physical Switch acceptance. Those are explicit next gates, not silently closed work.


## 2026-12-14 — Font/render-target recovery hardening (P0, verification open)

- Added a renderer-generation identity to font raster jobs and an explicit texture-cache invalidation entry point for SDL device reset. Validated font bytes and TTF faces are retained; renderer-owned text textures and queued jobs are invalidated.
- Added bounded, per-cache-key cooldown/terminal handling for TTF rasterization, SDL texture upload and SDL texture copy failures. Copy failures now remove the invalid cached texture instead of retaining it indefinitely.
- Added retry policy host tests to the build workflow and exposed retry/failure counters in Runtime Diagnostics.
- Added an SDL_RENDER_DEVICE_RESET recovery fan-out for VisualEngine, tile-mask, font, artwork, workspace-background, vector-icon and SteamGridDB preview textures. Rebuild and rebind occur before the next frame is drawn.
- Updated the old design-system unit test to assert the new SOCOMA geometry tokens (16/18/20/10 px).

**Still not claimed:** no proof of flicker-free behavior, no completed worker race/failure-injection matrix, no four-way screenshot acceptance and no physical Switch confirmation. The CI run must pass at the final branch head; runtime evidence is still required.

- Follow-up review made `FontRenderer::initialize()` idempotent for a live instance and allowed a later call to recover font-load mutex allocation. Fixed a literal-newline escape in the updated design-system test that CI exposed.

- Migrated header tool buttons, classic workspace titlebar metadata, dock tabs, and Library header/detail panels onto their dedicated theme chrome roles. Removed the Windows 98 workspace titlebar/metadata text collision without changing layout/hit-target geometry.

- Standardized the remaining Home shell surfaces (header band, brand/profile badges and dock) on the shared theme chrome painter; generic card fallback is retained only for renderer/component failure.

- Migrated Diagnostics actions, Media Picker controls/rows, Power Menu, User Picker, Quick Settings and reset confirmation onto semantic theme chrome. Quick Settings now uses proper idle/selected surface colors, inset brightness track and semantic success/warning colors; reset confirmation has a dedicated destructive action role.

- Migrated Recent/Favorites list rows, back/launch actions, favorite removal surfaces and Widget Editor rows/+/- controls onto theme chrome roles. This fixes low-contrast fixed-dark rows in Windows 98 without changing navigation geometry.

- Rebuilt SteamGridDB picker styling around LibraryHeader, LibraryToolbarChip, LibraryListSurface, LibraryDetailSurface, SettingsRow and ToolsMenuCard. Match rows, asset lists, offline cache states, preview panel and actions no longer depend on dark fixed fills that conflict with Windows 98.

- Migrated workspace picker header/rows/cancel and workspace deletion danger/cancel actions to theme chrome; Recent and Favorites received a shared LibraryHeader-style title band.

- Reworked custom-font I/O handoff to an explicit immutable worker-local snapshot (path/revision/SD generation/validator). The worker copies request identity once and no longer rereads the owner request fields during the file read; owner replacement and shutdown remain gated by thread join.

- Replaced remaining hard-coded Empty Desktop icon/add surfaces and Library add action with theme chrome. Migrated Workspace Options, Customize Desktop, and per-workspace appearance reset UI to LibraryHeader/SettingsRow/LibraryToolbarChip/SettingsBackButton/DialogDestructiveAction roles.
