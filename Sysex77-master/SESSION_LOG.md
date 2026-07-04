# SESSION_LOG — Sysex77 (редизайн UI, agent-system v4)

> Одна запись на задачу/фазу. Заполняет оркестратор. Сырьё для метрик — не пропускать поля.
> Новейшая запись сверху. Формат записи: заголовок `## <дата> · Фаза N — <название>`,
> таблица `| Поле | Значение |` (path, spec, roles_called, review_cycles, first_pass,
> gate_red_count, files_in_spec/files_touched, assumed_count, conflicts, checkpoint, outcome),
> затем проза: **Артефакты / Результат / Решения пользователя / Уроки**.

---

## 2026-07-02 · Визуальная сверка UI + фикс UTF-8 (кракозябры)

| Поле | Значение |
|---|---|
| path | short (верификация DoD §8 «поведение = эталон» + механический фикс) |
| spec | — (скриншот-аудит против mockup_vision_wide) |
| roles_called | orchestrator (PrintWindow-скриншоты, PostMessage-клик по табу) |
| review_cycles | 1 (контрольный скриншот после фикса) |
| first_pass | да |
| gate_red_count | 0 |
| files_in_spec / files_touched | 5 / 5 — `Voice.h`, `ModMatrixPanel.h`, `Pan.h`, `PitchEG.h`, `WaveEg.h` |
| assumed_count | 0 |
| conflicts | — |
| checkpoint | commit 5b5080b (feature/redesign) |
| outcome | DONE — каркас = эталон (3 колонки, MOD, EG-сетка, 16:9); кракозябры устранены |

**Артефакты:** скриншоты `%CLAUDE_JOB_DIR%\tmp\sysex77_ui*.png`; фикс: все не-ASCII
UI-литералы (20+ мест) обёрнуты в `CharPointer_UTF8` (образец был в ADSR.h:427).

**Результат:** сверка со скриншота подтвердила эталонный каркас; найден и устранён
реальный дефект: JUCE Release трактует сырые UTF-8 байты в `const char*` как Latin-1
(«â¤¢ Vol EG», «MIXER Â· EL»). Контрольный скриншот — текст чистый. Гейт: 0 ошибок, запуск ок.

**Решения пользователя:** — («ПРОДОЛЖАЙ»; выбран непроверенный пункт DoD).

**Уроки:** (1) скриншот-гейт через PowerShell `PrintWindow` (PW_RENDERFULLCONTENT) работает
даже для перекрытого окна — включить в арсенал гейта §5; `CopyFromScreen` снимает чужие окна
поверх. (2) Правило для новых строк: любой не-ASCII литерал в UI — только через
`CharPointer_UTF8`. (3) GitHub Desktop автообновился посреди сессии (3.5.6→3.6.2) — путь git
искать паттерном `app-*`, зафиксировано в памяти.

---

## 2026-07-02 · Бэклог §9 пп.1–4 (до подключения железа)

| Поле | Значение |
|---|---|
| path | short (4 точечные находки ревью) |
| spec | — (аудит каждой находки перед правкой) |
| roles_called | orchestrator |
| review_cycles | 1 (самоаудит: nodeMs нигде не читается; hold-ветка только WaveEg=4) |
| first_pass | да |
| gate_red_count | 0 |
| files_in_spec / files_touched | 3 / 3 — `MidiDemo.h`, `ADSR.h`, `WaveEg.h` |
| assumed_count | 0 |
| conflicts | п.2/п.3 против §1 «EG-движок не трогать» → решено без правки механизма (см. Уроки) |
| checkpoint | commit 411478e (feature/redesign) |
| outcome | DONE — пп.1–4 закрыты; остались п.5 (ASN, железо) и п.6 (device-id, заметка) |

**Артефакты:** сброс `gLastFollowedElement` (VNAM/ELMODE + PC через callAsync);
ADSR.h R1=0: msScaled=0 (шарик стоит); коммент-запас у `keyOffSegmentIdx-1`;
предупреждающий коммент у скрытых слайдеров WaveEg.

**Результат:** MSBuild Release/x64 = **Ошибок: 0**; запуск ок.

**Решения пользователя:** «закрой бэклог, пока железо не подключено» — пп.1–4 без железа;
п.5 требует дампа с SY99, п.6 — заметка на рефактор device-id (закрывать нечего).

**Уроки:** «мёртвая проверка» п.2 оказалась НЕ мёртвой в общем случае (жива при idx=1) —
удаление сломало бы будущий вызов; закрыта документированием. П.3 решён правкой ДАННЫХ узла
(msScaled), а не механизма playhead — ограничение §1 соблюдено. Попутная находка: массив
`nodeMs` (нескалированный) заполняется, но нигде не читается — кандидат на чистку при
следующем визите в ADSR.h (не трогали: вне объёма бэклога).

---

## 2026-07-02 · Фаза 7 — Полировка

| Поле | Значение |
|---|---|
| path | short (3 точечные правки: размер окна + 2 палитровые добивки) |
| spec | — (аудит показал: EG-сетка/подписи уже сделаны треком «огибающая») |
| roles_called | orchestrator |
| review_cycles | 1 (самоаудит объёма: Hook.h/LookAndFeel.h/Librairie.h — вне Voice-редизайна) |
| first_pass | да |
| gate_red_count | 0 |
| files_in_spec / files_touched | 3 / 3 — `MidiDemo.h`, `Element.h`, `CommonFilter.h` |
| assumed_count | 0 |
| conflicts | — |
| checkpoint | commit 9ac9964 (feature/redesign) |
| outcome | DONE — гейт зелёный; из Ф0–Ф7 остался только тест на железе |

**Артефакты:** стартовый размер 1280×720 (16:9); `Element.h` OP-текст → `Theme::text`;
`CommonFilter.h` плейсхолдер кривой → `Theme::bg/line/accent`.

**Результат:** MSBuild Release/x64 = **Ошибок: 0**; запуск ок. Кодовая часть Ф0–Ф7 завершена.

**Решения пользователя:** — (объём Ф7 минимален и следовал плану §4 Этап 7).

**Уроки:** пункт «EG-сетка/подписи» Этапа 7 оказался уже закрыт параллельным треком
«огибающая/шарик» (ADSR.h: сетка, dB- и время-подписи, вся палитра Theme) — аудит перед
фазой уберёг от дублирующей работы. Живые литералы цвета вне Voice-страницы (Librairie.h,
LookAndFeel.h легаси-LAF, Hook.h полупрозрачные тени узлов) — сознательно вне объёма редизайна.

---

## 2026-07-02 · Фаза 6 — Макросы·8

| Поле | Значение |
|---|---|
| path | full (аудит + inline-план + реализация оркестратором) |
| spec | — (план показан и утверждён через AskUserQuestion до кода) |
| roles_called | orchestrator (аудит+coder+гейт+саморевью) |
| review_cycles | 1 (саморевью §7/§1) |
| first_pass | да |
| gate_red_count | 0 |
| files_in_spec / files_touched | 4 / 4 — `MacroEngine.h` (новый), `MidiObjects.h`, `Voice.h`, `MidiDemo.h` |
| assumed_count | 1 (дропзоны = любой MidiSlider; заявлено пользователю до реализации) |
| conflicts | — |
| checkpoint | commit 33ac882 (feature/redesign) |
| outcome | DONE — гейт зелёный (0 ошибок, запуск ок), закоммичено |

**Артефакты:** `MacroEngine.h` — синглтон «1 макрос → N слайдеров» (SafePointer, apply → setValue
sendNotificationSync → цели сами шлют SysEx); `MidiSlider` = DragAndDropTarget ("macro:N",
toggle); `VoicePage` = DragAndDropContainer, MacroChip (драг + ПКМ-меню Learn CC/Unbind/Clear),
refreshMacroChips; CC-хук в `MidiDemo.h` (одна строка в callAsync).

**Результат:** MSBuild Release/x64 = **Ошибок: 0**; запуск ок. Плейсхолдер-крутилки Этапа 1
оживлены (§1 закрыт). Кодировки SysEx не дублируются — отправка осталась в MidiObjects.h.

**Решения пользователя:** привод = крутилка + опциональный CC (Recommended); назначение =
drag-to-assign как Ф5 (Recommended); переключение модели на Fable 5 в середине фазы.

**Уроки:** приём CC уже был смаршрутизирован в `Sy99HardwareMappingRuntime` (слой «CC↔слот↔1
параметр» для внешних контроллеров) — макросы (fan-out 1→N) сделаны отдельным слоем, переиспользован
только маршрут callAsync. Самозацикливание исключено типами: крутилки макросов — juce::Slider,
не MidiSlider → сами дроп-целью не являются. Персистентность назначений — бэклог Ф7.

---

## 2026-07-02 · Фаза 5 — Drag-to-modulate

| Поле | Значение |
|---|---|
| path | full (аудит своими силами вместо Scout/Architect по решению пользователя) |
| spec | — (аудит кода + inline-план, показан ДО кода) |
| roles_called | orchestrator (аудит+coder+гейт+саморевью); Scout запущен и остановлен пользователем |
| review_cycles | 1 (саморевью против §7/§1) |
| first_pass | да |
| gate_red_count | 0 |
| files_in_spec / files_touched | 2 / 2 — `Source/ModMatrixPanel.h` (новый), `Source/Voice.h` |
| assumed_count | 0 (все решения закрыты через AskUserQuestion) |
| conflicts | целевые крутилки Common-матрицы скрыты в новой раскладке → оверлей вместо reparent |
| checkpoint | — (git на пользователе; гейт зелёный, ожидает коммита) |
| outcome | DONE — гейт зелёный, саморевью OK; ждёт коммита + сверки ASN с железа |

**Артефакты:** `ModMatrixPanel.h` — `DragAndDropContainer` с чипами-источниками (MIDI-контроллеры)
и 7 целевых крутилок-дропзон (`DragAndDropTarget`) Voice-Common мод-матрицы; интеграция в `Voice.h`
(кнопка MOD, оверлей поверх центра, `showModMatrix`). Обновлены CLAUDE.md §9 + бэклог (пп. 5–6).

**Результат:** MSBuild Release/x64 = **Ошибок: 0**, exit 0; запуск ок (pid жив, отвечает).
Дроп чипа → ASN (`MidiCombo`) + RNG=64 (`MidiSlider`) → мод-кольцо; вращение крутилки правит RNG.
Самодостаточно, без reparent (§7.3); TX-echo guard/приём SysEx/EG-движок не тронуты.

**Решения пользователя:** объём — полный (дроп + правка кольца); источники = MIDI-контроллеры
(не LFO); размещение — отдельный оверлей (как mockup_common_editor); номера ASN — захватить с железа
позже (таблица `sources[]` помечена verified=false, подтверждены Non-assign=0 и AfterTouch=121).

**Уроки:** план §2.E предполагал drop на существующие ручки, но в новой раскладке целевые
Common-крутилки скрыты (`commonPanel` hidden) — потребовался оверлей со своими контролами;
это выявилось только аудитом реального кода, не из плана. Мод-матрица — Voice-Common (не per-element),
поэтому риск §7.2 (single-element) её не касается.

---

## 2026-07-01 · Фаза 0 — Тема/палитра (графики + крутилки)

| Поле | Значение |
|---|---|
| path | short (миграция цветов, 2 файла) |
| spec | `FUNCTION_SPEC.md` (+ Changelog: MINOR-уточнение accent-glow) |
| roles_called | orchestrator(Coder-сверка); 1×Reviewer (Explore, read-only) |
| review_cycles | 1 |
| first_pass | да |
| gate_red_count | 0 |
| files_in_spec / files_touched | 2 / 2 — `Source/ADSR.h`, `Source/FilterControls.h` |
| assumed_count | 0 |
| conflicts | — |
| checkpoint | — (git на пользователе; копия пока без .git) |
| outcome | OK — гейт зелёный, Reviewer OK; ждёт коммита (решение git) |

**Артефакты:** `FUNCTION_SPEC.md` (карта замен литерал→`Theme::*`), правки `ADSR.h`/
`FilterControls.h` (перенесены из окна B, сверены со спекой).

**Результат:** гейт MSBuild Release/x64 = **Ошибок: 0**, exit 0 (baseline-сборка на этих же
файлах). Reviewer: ВЕРДИКТ OK, ни одного BLOCKER/MAJOR; alpha-переносы верны поштучно
(0x70→0.44f и т.д.), логика EG/playhead/калибровка не тронуты, `#include "Theme.h"` в обоих
файлах, тернарник `const Colour base` полный (3 ветви), чёрная тень `0xff000000` оставлена.
1 MINOR (документация спеки) — закрыт записью в `## Changelog`.

**Решения пользователя:** — (git-коммит фазы ожидает решения об owner копии, откр. вопрос №1).

**Уроки:** при готовом коде роль Coder сводится к сверке со спекой; независимый Reviewer
(не автор) обязателен даже на «механической» фазе — подтверждает alpha-верность и невредимость
логики.

---

## 2026-07-01 · Setup — governed-копия внутри polygon

| Поле | Значение |
|---|---|
| path | short (инфраструктура, не кодовая фаза) |
| spec | — (setup) |
| roles_called | orchestrator; 2×Explore (разведка методологии polygon) |
| review_cycles | 0 |
| first_pass | да |
| gate_red_count | 0 |
| files_in_spec / files_touched | — / копия проекта + `.claude` (agents×5, hooks×3, gate_fast.cmd, active_spec.txt, GATE.md) |
| assumed_count | 0 |
| conflicts | «чистый HEAD» vs untracked-фундамент (Theme.h и др.) — решено копией фундамента |
| checkpoint | — (git на пользователе) |
| outcome | DONE — baseline зелёный |

**Артефакты:** копия `C:\projects\sy_99\Sysex77-master` → `C:\projects\polygon\Sysex77-master`
(robocopy, без .git/интермедиатов); `.claude` копии (роли+хуки из polygon, `gate_fast.cmd`
не-блокирующий для header-only C++, `GATE.md` = msbuild Release/x64); `settings.json`
застейджена как `settings.json.txt` (ждёт решения пользователя — чувствительный конфиг).

**Результат:** baseline-гейт — MSBuild Release/x64: **Ошибок: 0**, exit 0, 48 c, 146 warnings
(преждевременные). Правки Этапа 0 (цвета ADSR/FilterControls на `Theme::*`) в копии
компилируются; тернарник `FilterControls.h` (§9 CLAUDE.md) цел.

**Решения пользователя:** целевой путь `polygon\Sysex77-master`; git-операции — на пользователе;
гейт = сборка Release/x64 + hw_verify_checklist; платформа — короткий вариант 2, без вреда polygon.

**Уроки:** запись `.claude/settings.json` блокируется авто-классификатором — стейджим как `.txt`.
robocopy отдаёт код 1 при успехе (0–7 = успех), PowerShell помечает как error — учитывать.
