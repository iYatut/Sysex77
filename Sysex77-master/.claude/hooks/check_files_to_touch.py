#!/usr/bin/env python3
"""
PreToolUse-hook: контроль "Files to touch".
Блокирует Edit/Write вне списка файлов активной спеки.

Механизм:
- Оркестратор перед запуском Coder записывает путь к активной спеке
  в .claude/active_spec.txt. После завершения фазы - очищает файл.
- Если active_spec.txt нет или пуст - ограничение не действует (короткий
  путь без спеки невозможен: оркестратор всегда пишет мини-спеку).
- Разрешены всегда: CODE_MAP.md, SESSION_LOG.md, файлы внутри .claude/.

Выход: 0 = разрешить, 2 = заблокировать (stderr уходит агенту).
"""
import json
import os
import re
import sys

ALWAYS_ALLOWED = {"code_map.md", "session_log.md"}


def norm(p: str) -> str:
    return os.path.normcase(os.path.normpath(os.path.abspath(p)))


def main() -> int:
    try:
        payload = json.load(sys.stdin)
    except Exception:
        return 0  # не ломаем работу при сбое парсинга

    tool = payload.get("tool_name", "")
    if tool not in ("Edit", "Write", "MultiEdit"):
        return 0

    file_path = (payload.get("tool_input") or {}).get("file_path", "")
    if not file_path:
        return 0

    project_dir = payload.get("cwd") or os.getcwd()
    active_spec_marker = os.path.join(project_dir, ".claude", "active_spec.txt")
    if not os.path.isfile(active_spec_marker):
        return 0
    spec_path = open(active_spec_marker, encoding="utf-8").read().strip()
    if not spec_path:
        return 0
    if not os.path.isabs(spec_path):
        spec_path = os.path.join(project_dir, spec_path)
    if not os.path.isfile(spec_path):
        return 0

    target = norm(file_path)
    base = os.path.basename(target).lower()

    # всегда разрешённые
    if base in ALWAYS_ALLOWED:
        return 0
    if norm(os.path.join(project_dir, ".claude")) in target:
        return 0

    # разбор секции "Files to touch" в спеке
    spec_text = open(spec_path, encoding="utf-8").read()
    m = re.search(
        r"#+\s*Files to touch[^\n]*\n(.*?)(?=\n#+\s|\Z)", spec_text, re.S | re.I
    )
    if not m:
        print(
            "BLOCKED: в активной спеке нет секции 'Files to touch'. "
            "Architect должен её добавить.",
            file=sys.stderr,
        )
        return 2

    allowed = []
    for line in m.group(1).splitlines():
        line = line.strip().lstrip("-*").strip()
        # markdown-формат: `path/to/file.py` (комментарий) — берём первый токен, чистим бэктики/кавычки
        line = line.split()[0].strip("`\"'") if line.split() else ""
        if line and not line.startswith("#") and not line.startswith("("):
            allowed.append(norm(os.path.join(project_dir, line)))

    if target in allowed:
        return 0

    rel = os.path.relpath(target, project_dir)
    print(
        f"BLOCKED: файл '{rel}' не входит в 'Files to touch' активной спеки "
        f"({os.path.basename(spec_path)}). Если файл действительно нужен - "
        "верни оркестратору запрос на расширение спеки. Сам файл не трогай.",
        file=sys.stderr,
    )
    return 2


if __name__ == "__main__":
    sys.exit(main())
