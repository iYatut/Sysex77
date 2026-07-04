#!/usr/bin/env python3
"""
PostToolUse-hook: быстрый гейт после каждой правки кода.

Механизм:
- Быстрая гейт-команда лежит в .claude/gate_fast.cmd (одна строка).
  Примеры: Django -> "python -m py_compile {file}" или "ruff check {file}";
  Ableton -> "python -m py_compile {file}".
  {file} подставляется автоматически; команда без {file} запускается как есть.
- Полный гейт (тесты) живёт в GATE.md и прогоняется Coder-ом и Reviewer-ом
  в конце фазы - здесь только дешёвая мгновенная проверка, чтобы ловить
  поломку сразу, а не в конце.
- Нет файла gate_fast.cmd -> hook молчит.

Выход: 0 = всё хорошо, 2 = гейт красный (stderr уходит агенту, правка
считается незавершённой - агент обязан починить).
"""
import json
import os
import subprocess
import sys

TIMEOUT = 90
CODE_EXT = {".py", ".js", ".ts", ".jsx", ".tsx", ".cpp", ".h", ".hpp", ".c",
            ".java", ".rb", ".go", ".rs", ".php", ".html", ".css", ".sql"}


def main() -> int:
    try:
        payload = json.load(sys.stdin)
    except Exception:
        return 0

    if payload.get("tool_name") not in ("Edit", "Write", "MultiEdit"):
        return 0

    file_path = (payload.get("tool_input") or {}).get("file_path", "")
    if not file_path or os.path.splitext(file_path)[1].lower() not in CODE_EXT:
        return 0

    project_dir = payload.get("cwd") or os.getcwd()
    cmd_file = os.path.join(project_dir, ".claude", "gate_fast.cmd")
    if not os.path.isfile(cmd_file):
        return 0
    cmd = open(cmd_file, encoding="utf-8").read().strip()
    if not cmd:
        return 0
    cmd = cmd.replace("{file}", f'"{file_path}"')

    try:
        result = subprocess.run(
            cmd, shell=True, cwd=project_dir, capture_output=True,
            text=True, timeout=TIMEOUT,
        )
    except subprocess.TimeoutExpired:
        print(f"GATE TIMEOUT ({TIMEOUT}s): {cmd}", file=sys.stderr)
        return 2

    if result.returncode != 0:
        tail = ((result.stderr or "") + "\n" + (result.stdout or "")).strip()[-1500:]
        print(
            f"GATE RED после правки {os.path.basename(file_path)}.\n"
            f"Команда: {cmd}\n{tail}\n"
            "Правка не завершена - почини до зелёного гейта.",
            file=sys.stderr,
        )
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
