#!/usr/bin/env python3
"""
PreToolUse-hook: страховка на Bash-команды.
Deny-правила в settings.json закрывают Edit/Write, но опасное действие можно
сделать и через shell (sed, echo >, rm, git push --force). Этот hook ловит
такие обходы.

Базовые запреты ниже + проектные шаблоны в .claude/forbidden_bash.txt
(по одному regex на строку, # - комментарий).

Выход: 0 = разрешить, 2 = заблокировать.
"""
import json
import os
import re
import sys

BASE_PATTERNS = [
    r"rm\s+(-\w*\s+)*-\w*r\w*f|rm\s+-rf",          # rm -rf и вариации
    r"git\s+push\s+.*(--force|-f)\b",                # force push
    r"git\s+reset\s+--hard\s+origin",                # затирание локальной работы
    r">\s*\.env\b|>>\s*\.env\b",                     # запись в .env через shell
    r"\b(DROP\s+(TABLE|DATABASE)|TRUNCATE\s+TABLE)\b",  # разрушение БД
    r"(curl|wget)[^|]*\|\s*(ba)?sh",                 # pipe-to-shell
    r"chmod\s+777",
]


def main() -> int:
    try:
        payload = json.load(sys.stdin)
    except Exception:
        return 0

    if payload.get("tool_name") != "Bash":
        return 0
    cmd = (payload.get("tool_input") or {}).get("command", "")
    if not cmd:
        return 0

    patterns = list(BASE_PATTERNS)
    project_dir = payload.get("cwd") or os.getcwd()
    extra = os.path.join(project_dir, ".claude", "forbidden_bash.txt")
    if os.path.isfile(extra):
        for line in open(extra, encoding="utf-8"):
            line = line.strip()
            if line and not line.startswith("#"):
                patterns.append(line)

    for pat in patterns:
        try:
            if re.search(pat, cmd, re.I):
                print(
                    f"BLOCKED: команда подпадает под запретный шаблон: {pat}\n"
                    "Если действие действительно необходимо - подними вопрос "
                    "оркестратору/пользователю, не обходи запрет.",
                    file=sys.stderr,
                )
                return 2
        except re.error:
            continue
    return 0


if __name__ == "__main__":
    sys.exit(main())
