# FUNCTION_SPEC — Фаза 0: Тема/палитра (графики + крутилки)

> Ведёт Architect. Спека на ОДНУ фазу. После утверждения правится только через `## Changelog`.

**Дата:** 2026-07-01
**Фаза:** 0 — миграция цветовых литералов на `Theme::*`
**Источники:** `BRIEF.md`, `PROJECT_PLAN.md` (pre-mortem Ф0), `GATE.md`, `Source/Theme.h`,
эталон `mockup_vision_wide.html`.

## Цель фазы
Убрать хардкод-литералы цвета из EG-графиков (`ADSR.h`) и векторных крутилок/кнопок/
переключателя (`FilterControls.h`), заменив на палитру `Theme::*` (уже подключена через
`Config.h`). Логику НЕ трогать — только `setColour`/градиенты/`fillAll`. Сохранить alpha.

## Решения фазы
- Палитра — `namespace Theme` (`Source/Theme.h`): `bg, panel, raised, line, track, text, dim,`
  `accent, cyan, blue, purple, pink, green, amber, on`.
- Alpha из литерала `0xAARRGGBB` переносится через `.withAlpha(AA/255)`.
- Фон канвы графика = `Theme::panel` (решение пользователя).
- Чистый чёрный `0xff000000` drop-shadow в `FilterControls.h` — ОСТАЁТСЯ литералом (тень, не палитра).

## Карта замен — `Source/ADSR.h` (добавить `#include "Theme.h"`)
| Было (литерал) | Стало |
|---|---|
| `0xff1a1a1a` (fillAll) | `Theme::panel` |
| `0x40808080`, `0x10000000` | `Theme::dim.withAlpha(0.25f)`, `Theme::line.withAlpha(0.06f)` |
| `0x70/0x90 ff8c00` (L=0) | `Theme::accent.withAlpha(0.44f/0.56f)` |
| `0x20/0x70/0xc0 ffcc44` (HT) | `Theme::amber.withAlpha(0.125f/0.44f/0.75f)` |
| `0x18/0x14 ffffff` (сетка) | `Theme::text.withAlpha(0.09f/0.08f)` |
| `0x60/0x50 ff8c00` (подписи) | `Theme::accent.withAlpha(0.38f/0.31f)` |
| `0xc0/0xe0 ff8c00` (кривая) | `Theme::accent.withAlpha(0.75f/0.88f)` |
| `0x20804000` (низ заливки) | `Theme::accent.darker(0.8f).withAlpha(0.125f)` |
| `0x90/0xb0 ffff44` (KeyOff) | `Theme::amber.withAlpha(0.56f/0.69f)` |
| `0x60ffffff`, `Colours::white`, `0xff222222` (шарик) | `Theme::text.withAlpha(0.38f)`, `Theme::text`, `Theme::bg` |
| `0x3500b8ff`, `0xa000b8ff` (loop) | `Theme::cyan.withAlpha(0.21f/0.63f)` |
| `Colours::darkorange`, `0x80ffffff` | `Theme::accent`, `Theme::text.withAlpha(0.5f)` |

## Карта замен — `Source/FilterControls.h` (добавить `#include "Theme.h"`)
| Было | Стало |
|---|---|
| `0xffFF8C00` (дуга/точка/glow/кнопка/сегмент) | `Theme::accent` |
| `0xffFF4400`, `0xffBF5500` (низ градиентов) | `Theme::accent.darker(0.4f)` |
| `0xffD07200`/`0xff8C4400` (кнопка вкл) | `Theme::accent.darker(0.2f)/(0.6f)` |
| `0xff0d0d0d`/`0xff141414`/`0xff1a1a1a` | `Theme::bg.darker(0.4f)` / `Theme::bg` / `Theme::panel` |
| `0xff383838` (тело крутилки) | `Theme::raised` |
| `0xff272727` (track) | `Theme::track` |
| `0xff3a3a3a/0xff484848/0xff353535` (ободки/дел.) | `Theme::line` (+`.brighter(0.2f)` для 484848) |
| `0xff2d2d2d/0xff252525` (hover/down кнопки) | `Theme::raised.brighter(0.1f)` / `Theme::raised` |
| `0xffffffff/0xff888888/0xff777777` (текст) | `Theme::text` / `Theme::dim` |
| `0xff000000` (drop-shadow) | **не трогать** (чёрная тень) |

## Edge cases (обязательны к покрытию)
- Alpha сохранён во всех translucent-заменах (сверить AA-байт → `withAlpha`).
- Ramp-режим и legacy-режим `ADSR.h::paint()` — оба перекрашены (дублирующиеся токены).
- Тернарник `const Colour base = isButtonDown ? … : … : …;` в `FilterControls.h` — ПОЛНЫЙ,
  три ветви (down/hover/base), не оборван (§9 CLAUDE.md).
- Заголовочный комментарий `FilterControls.h` не ссылается на старые литералы (обновить на Theme).

## Тест-кейсы / верификация
1. **Гейт-сборка**: MSBuild Release/x64 → «Ошибок: 0», exit 0 (см. `GATE.md`). [обязательно]
2. **grep-контроль**: в `ADSR.h`/`FilterControls.h` не осталось `Colour(0x……)`/`Colours::`
   кроме чёрной тени `0xff000000` и комментариев.
3. **Визуал**: запуск `Sysex77.exe`, графики Filter/Volume и крутилки соответствуют
   `mockup_vision_wide.html` (оранжевая кривая, cyan-петля, playhead-шарик).

## Критерий готовности (Definition of Done)
- [ ] Оба файла используют `Theme::*`, литералов цвета нет (кроме чёрной тени).
- [ ] `#include "Theme.h"` добавлен в оба файла.
- [ ] Гейт зелёный (сборка 0 ошибок).
- [ ] Reviewer сверил alpha и целостность тернарника, вердикт OK.
- [ ] Запуск без падения; вид = эталон.
- [ ] Коммит `feat(theme): палитра графиков и крутилок из Theme (Ф0)`.

## Гейт
MSBuild Release/x64 «Ошибок: 0», exit 0, `Sysex77.exe` закрыт. `GATE.md`.

## Запретные зоны фазы
Логика EG (`ADSR.h`: геометрия, калибровка, playhead), `MidiDemo.h`, любые не-цветовые правки.

## Files to touch
- `Source/ADSR.h`
- `Source/FilterControls.h`

## Changelog
- 2026-07-01 — создана (Architect).
- 2026-07-01 — уточнение (Reviewer MINOR): в «Карте замен» accent-элементы сведены к
  `→ Theme::accent`; runtime-`.withAlpha()` поверх непрозрачного accent (glow/halo:
  FilterControls.h ~118/151/163/252) — это ПРЕД-существовавшие альфы поверх основного цвета,
  а не alpha из AA-байта литерала. Перенос корректен; отдельными строками не расписаны намеренно.
- 2026-07-01 — выбран вариант B по тени: добавлен токен `Theme::shadow { 0xff000000 }`
  (`Theme.h`), `FilterControls.h:54` переведён на `Theme::shadow` — цветовых литералов в файле
  не осталось вовсе. Пересобрано в каноне Release/x64: Ошибок 0. (edge-case «drop-shadow —
  литерал» отменён этим решением.)
- 2026-07-01 — работа перенесена из polygon-копии в канон `C:\projects\sy_99\Sysex77-master`
  (решение открытого вопроса №1). Files to touch фактически: `Source/Theme.h`,
  `Source/ADSR.h`, `Source/FilterControls.h` (+ подключение `Config.h`).
