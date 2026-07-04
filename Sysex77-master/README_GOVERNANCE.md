# README_GOVERNANCE — управляемая копия Sysex77 (agent-system v4)

Эта папка — **управляемая копия** редактора Yamaha SY99 (Sysex77, C++/JUCE 8, VS2022,
header-only), заведённая под методологию **agent-system v4** (эталон `C:\projects\polygon`).
Задача — редизайн UI по `PLAN_redesign_migration.md` (фазы 0–7), строго через конвейер ролей,
с гейтом и артефактами, а не «сразу в код».

## Модель двух окон
- **Это окно (оркестратор/платформа)** — открывается на `C:\projects\polygon\Sysex77-master`.
  Здесь работают роли и гейт над кодом копии. `.claude/` даёт роли (agents×5) и хуки.
- **Окно редактора** — `C:\projects\sy_99\Sysex77-master` — прямая работа с оригиналом.
- Инвариант: **платформа не вредит проектам** — корневой `polygon\.claude` (Python-проект)
  не тронут; у копии свой `.claude` с C++-гейтом.

## Правила и конвейер
- Правила проекта — `CLAUDE.md` (§1 принципы, §4 конвейер, §5 гейт, §6 фазы, §7 риски, §8 DoD).
- Конвейер: **Scout** (BRIEF) → **Architect** (PROJECT_PLAN + pre-mortem + ADR + FUNCTION_SPEC,
  показать ДО кода) → **Coder** (правки строго по спеке, только Files to touch) →
  **Reviewer** (вердикт + свой прогон гейта). Цикл Coder↔Reviewer ≤3.
- Гейт — `GATE.md`: полный = MSBuild **Release/x64**, «Ошибок: 0», exit 0 (exe закрыт);
  быстрый = `.claude/gate_fast.cmd` (не блокирующий для header-only); железо — `hw_verify_checklist.md`.

## Артефакты
`BRIEF.md`, `PROJECT_PLAN.md`, `ADR-NNN-*.md`, `FUNCTION_SPEC[-N].md`, `CODE_MAP.md`,
`SESSION_LOG.md`, маркер `.claude/active_spec.txt`. Спека меняется только через свой `## Changelog`.

## Запуск
1. Активировать конфиг: переименовать `.claude/settings.json.txt` → `.claude/settings.json`
   (просмотрев права/хуки/`bypassPermissions`).
2. Открыть Claude Code в этой папке — роли и хуки вступят в силу.
3. git-чекпойнты/коммиты по фазам — вручную (git-команды даёт оркестратор).
