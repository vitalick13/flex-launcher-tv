#!/usr/bin/env python3
"""Material-friendly, duplicate-safe website card manager for Flex Launcher."""
import os
import re
import subprocess
import sys
import tempfile

CONFIG = os.path.join(os.environ.get("XDG_CONFIG_HOME", os.path.expanduser("~/.config")),
                      "flex-launcher", "config.ini")
ICON = "/usr/share/flex-launcher/assets/icons/website.svg"
BUILTIN_NAMES = {"youtube", "kinopoisk", "spotify", "chatgpt", "telegram", "system"}
URL_RE = re.compile(r"https?://[^\s\"'<>]+", re.I)


def dialog(args, input_text=None):
    try:
        result = subprocess.run(["zenity", *args], input=input_text, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
    except FileNotFoundError:
        return None
    if result.returncode != 0:
        return None
    return result.stdout.rstrip("\r\n")


def section_bounds(lines, name):
    start = next((i for i, line in enumerate(lines) if line.strip() == f"[{name}]"), None)
    if start is None:
        return None
    end = next((i for i in range(start + 1, len(lines))
                if re.match(r"^\s*\[", lines[i])), len(lines))
    return start, end


def read_entries():
    with open(CONFIG, encoding="utf-8") as f:
        lines = f.readlines()
    bounds = section_bounds(lines, "Main")
    if bounds is None:
        raise RuntimeError("В конфигурации не найден раздел [Main].")
    start, end = bounds
    entries = []
    for index in range(start + 1, end):
        match = re.match(r"^\s*Entry(\d+)\s*=\s*(.*)$", lines[index])
        if not match:
            continue
        parts = match.group(2).split(";", 2)
        if len(parts) != 3:
            continue
        ident, title, icon, command = match.group(1), parts[0].strip(), parts[1].strip(), parts[2].strip()
        url_match = URL_RE.search(command)
        if not url_match or title.casefold() in BUILTIN_NAMES:
            continue
        url = url_match.group(0).rstrip("),;")
        entries.append({"id": ident, "title": title, "url": url, "command": command, "line": index})
    return lines, (start, end), entries


def atomic_write(lines):
    directory = os.path.dirname(CONFIG)
    fd, temp_path = tempfile.mkstemp(prefix=".config.ini.", dir=directory, text=True)
    try:
        with os.fdopen(fd, "w", encoding="utf-8") as f:
            f.writelines(lines)
            f.flush()
            os.fsync(f.fileno())
        os.replace(temp_path, CONFIG)
    finally:
        if os.path.exists(temp_path):
            os.unlink(temp_path)


def restart_launcher():
    subprocess.Popen(
        ["sh", "-c", "sleep 1; pkill -x flex-launcher 2>/dev/null || true; "
                     "exec /usr/share/flex-launcher/scripts/start-flex-launcher.sh"],
        stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
        start_new_session=True
    )


def main():
    os.makedirs(os.path.dirname(CONFIG), mode=0o700, exist_ok=True)
    if not os.path.exists(CONFIG):
        system_config = "/usr/share/flex-launcher/config.ini"
        if not os.path.exists(system_config):
            raise RuntimeError("Не найден системный config.ini.")
        with open(system_config, encoding="utf-8") as src, open(CONFIG, "w", encoding="utf-8") as dst:
            dst.write(src.read())

    action = dialog(["--list", "--title=Manage websites",
                     "--text=Выбери действие для карточки сайта",
                     "--column=Действие", "Редактировать", "Удалить",
                     "--width=520", "--height=260"])
    if action not in ("Редактировать", "Удалить"):
        return

    lines, (start, end), entries = read_entries()
    if not entries:
        dialog(["--info", "--title=Manage websites",
                "--text=Пользовательские сайты не найдены в главном меню."])
        return

    rows = "".join(f'{item["id"]}\t{item["title"]}\t{item["url"]}\n' for item in entries)
    selected = dialog(["--list", "--title=Выбрать сайт",
                       "--text=Каждая карточка имеет собственный ID — дубликаты не мешают удалению.",
                       "--column=ID", "--column=Название", "--column=Адрес",
                       "--hide-column=1", "--print-column=1", "--separator=\t",
                       "--width=1000", "--height=560"], rows)
    if not selected:
        return
    item = next((x for x in entries if x["id"] == selected), None)
    if item is None:
        dialog(["--error", "--text=Не удалось определить выбранную карточку."])
        return

    if action == "Редактировать":
        name = dialog(["--entry", "--title=Изменить сайт",
                       "--text=Название карточки", f'--entry-text={item["title"]}'])
        if name is None or not name.strip():
            return
        url = dialog(["--entry", "--title=Изменить сайт",
                      "--text=Полный адрес сайта (http:// или https://)",
                      f'--entry-text={item["url"]}'])
        if url is None:
            return
        url = url.strip()
        if not re.match(r"^https?://[^\s\"'<>]+$", url, re.I):
            dialog(["--error", "--text=Адрес должен начинаться с http:// или https://"])
            return
        if any(ch in name + url for ch in ";|[]\"\\\r\n\t"):
            dialog(["--error", "--text=Убери из названия и адреса ; | [ ] кавычки и переносы строк."])
            return
        updated_command = URL_RE.sub(url, item["command"], count=1)
        lines[item["line"]] = (
            f'Entry{item["id"]}={name.strip()};{ICON};{updated_command}\n'
        )
    else:
        result = subprocess.run(
            ["zenity", "--question", "--title=Удалить сайт",
             f'--text=Удалить только эту карточку?\\n\\n{item["title"]}\\n{item["url"]}'],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL
        )
        if result.returncode != 0:
            return
        # Remove the selected Entry ID only inside [Main]; other menus
        # also have Entry1, Entry2, etc. and must remain untouched.
        main_start, main_end = section_bounds(lines, "Main")
        lines = (lines[:main_start + 1] +
                 [line for line in lines[main_start + 1:main_end]
                  if not re.match(rf"^\s*Entry{re.escape(selected)}\s*=", line)] +
                 lines[main_end:])
        bounds = section_bounds(lines, "Main")
        if bounds is None:
            raise RuntimeError("Раздел [Main] исчез из конфигурации.")
        start, end = bounds
        rebuilt = []
        number = 1
        for line in lines[start + 1:end]:
            match = re.match(r"^\s*Entry\d+\s*=\s*(.*)$", line)
            if match:
                rebuilt.append(f"Entry{number}={match.group(1).rstrip()}\n")
                number += 1
            else:
                rebuilt.append(line)
        lines[start + 1:end] = rebuilt

    atomic_write(lines)
    restart_launcher()


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        dialog(["--error", "--title=Manage websites", f"--text={exc}"])
        sys.exit(1)
