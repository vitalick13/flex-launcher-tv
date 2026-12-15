#!/usr/bin/env python3
"""Small X11 running-app switcher for Flex TV."""
from __future__ import annotations
import shutil
import subprocess
import sys

def run(args):
    try:
        return subprocess.run(args, text=True, capture_output=True, timeout=8, check=False)
    except (OSError, subprocess.TimeoutExpired) as exc:
        print(str(exc), file=sys.stderr)
        return None

def main():
    if not shutil.which("wmctrl"):
        print("Не найдена утилита wmctrl. Установи её штатным менеджером пакетов Debian.", file=sys.stderr)
        return 1
    if not shutil.which("zenity"):
        print("Для списка окон требуется zenity.", file=sys.stderr)
        return 1
    result = run(["wmctrl", "-l"])
    if result is None or result.returncode != 0:
        print("Не удалось получить список окон.", file=sys.stderr)
        return 1
    windows = []
    for line in result.stdout.splitlines():
        parts = line.split(None, 3)
        if len(parts) != 4 or parts[3] == "Flex Launcher":
            continue
        windows.append((parts[3], parts[0]))
    if not windows:
        subprocess.run(["zenity", "--info", "--title=Recent Apps", "--text=Нет открытых окон."], check=False)
        return 0
    args = ["zenity", "--list", "--title=Recent Apps", "--width=760", "--height=520",
            "--column=Window", "--column=ID", "--hide-column=2", "--print-column=2"]
    for title, window_id in windows:
        args.extend([title, window_id])
    selected = run(args)
    if selected is None or selected.returncode != 0 or not selected.stdout.strip():
        return 0
    window_id = selected.stdout.strip()
    action = run(["zenity", "--list", "--title=Window action", "--column=Action",
                  "Switch to window", "Close window", "Cancel"])
    if action is None or action.returncode != 0:
        return 0
    choice = action.stdout.strip()
    if choice == "Switch to window":
        run(["wmctrl", "-ia", window_id])
    elif choice == "Close window":
        confirm = run(["zenity", "--question", "--title=Close window",
                       "--text=Закрыть выбранное окно?"])
        if confirm is not None and confirm.returncode == 0:
            run(["wmctrl", "-ic", window_id])
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
