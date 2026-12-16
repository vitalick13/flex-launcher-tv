#!/usr/bin/env python3
"""Add an installed Linux desktop application to the Flex Launcher dashboard."""
import configparser
import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

CONFIG = Path(os.environ.get("XDG_CONFIG_HOME", Path.home() / ".config")) / "flex-launcher/config.ini"
SYSTEM_CONFIG = Path("/usr/share/flex-launcher/config.ini")
APP_DIRS = (
    Path.home() / ".local/share/applications",
    Path("/usr/local/share/applications"),
    Path("/usr/share/applications"),
)
ICON_DIRS = (Path("/usr/share/icons/hicolor"), Path("/usr/share/pixmaps"))
def has_bad_chars(value):
    return any(ord(ch) < 32 or ch in ';|[]' + chr(34) + chr(92) for ch in value)


def _desktop_name(entry):
    for key in ("Name", "Name[en_US]", "Name[en_GB]"):
        value = entry.get(key, "").strip()
        if value:
            return value
    return ""


def _icon_value(value):
    value = value.strip()
    if not value:
        return "/usr/share/flex-launcher/assets/icons/settings.svg"
    candidate = Path(value)
    if candidate.is_absolute() and candidate.is_file():
        return str(candidate)
    for root in ICON_DIRS:
        for suffix in (".svg", ".png", ".xpm"):
            found = root / "scalable/apps" / (value + suffix)
            if found.is_file():
                return str(found)
            found = root / "48x48/apps" / (value + suffix)
            if found.is_file():
                return str(found)
    pixmap = Path("/usr/share/pixmaps") / value
    if pixmap.is_file():
        return str(pixmap)
    return value


def discover_apps(directories=APP_DIRS):
    found = {}
    for directory in directories:
        if not directory.is_dir():
            continue
        for path in sorted(directory.glob("*.desktop")):
            if path.name in found:
                continue
            parser = configparser.ConfigParser(interpolation=None, strict=False)
            parser.optionxform = str
            try:
                parser.read(path, encoding="utf-8")
                entry = parser["Desktop Entry"]
            except (OSError, KeyError, configparser.Error):
                continue
            if entry.get("Type", "Application") != "Application":
                continue
            if entry.getboolean("Hidden", fallback=False) or entry.getboolean("NoDisplay", fallback=False):
                continue
            if entry.get("Terminal", "false").lower() == "true":
                continue
            name = _desktop_name(entry)
            if not name or has_bad_chars(name):
                continue
            try_exec = entry.get("TryExec", "").strip()
            if try_exec and not (Path(try_exec).exists() or shutil.which(try_exec)):
                continue
            found[path.name] = {
                "id": path.stem,
                "name": name,
                "icon": _icon_value(entry.get("Icon", "")),
                "path": str(path),
            }
    return sorted(found.values(), key=lambda item: item["name"].casefold())


def _bounds(lines, section):
    start = next((i for i, line in enumerate(lines) if line.strip() == f"[{section}]"), None)
    if start is None:
        return None
    end = next((i for i in range(start + 1, len(lines)) if re.match(r"^\s*\[", lines[i])), len(lines))
    return start, end


def add_entry(config_path, app):
    lines = config_path.read_text(encoding="utf-8").splitlines(keepends=True)
    bounds = _bounds(lines, "Main")
    if bounds is None:
        raise RuntimeError("В конфигурации не найден раздел [Main].")
    start, end = bounds
    existing = []
    system_tile = None
    for line in lines[start + 1:end]:
        match = re.match(r"^\s*Entry(\d+)\s*=\s*(.*)$", line)
        if not match:
            existing.append(line)
            continue
        value = match.group(2).strip()
        parts = value.split(";", 2)
        if len(parts) != 3:
            existing.append(line)
            continue
        title, icon, command = (part.strip() for part in parts)
        if command == ":submenu System":
            system_tile = value
            continue
        if app["path"] in command or (command.startswith("gio launch ") and app["id"] in command):
            return False
        existing.append(line)
    if has_bad_chars(app["name"] + app["icon"] + app["path"]):
        raise RuntimeError("Имя или путь приложения содержит неподдерживаемые символы.")
    command = "gio launch " + shlex.quote(app["path"])
    existing.append(f'Entry999={app["name"]};{app["icon"]};{command}\n')
    if system_tile:
        existing.append("Entry998=" + system_tile + "\n")
    else:
        existing.append("Entry998=System;/usr/share/flex-launcher/assets/icons/system.svg;:submenu System\n")
    rebuilt = []
    number = 1
    for line in existing:
        match = re.match(r"^\s*Entry\d+\s*=\s*(.*)$", line)
        if match:
            rebuilt.append(f"Entry{number}={match.group(1).strip()}\n")
            number += 1
        else:
            rebuilt.append(line)
    lines[start + 1:end] = rebuilt
    config_path.parent.mkdir(parents=True, exist_ok=True)
    fd, temp = tempfile.mkstemp(prefix=".config.ini.", dir=config_path.parent, text=True)
    try:
        with os.fdopen(fd, "w", encoding="utf-8") as output:
            output.writelines(lines)
            output.flush()
            os.fsync(output.fileno())
        os.replace(temp, config_path)
    finally:
        if os.path.exists(temp):
            os.unlink(temp)
    return True


def main():
    CONFIG.parent.mkdir(parents=True, exist_ok=True)
    if not CONFIG.exists():
        if not SYSTEM_CONFIG.is_file():
            raise RuntimeError("Не найден системный config.ini.")
        shutil.copy2(SYSTEM_CONFIG, CONFIG)
    apps = discover_apps()
    if not apps:
        subprocess.run(["zenity", "--info", "--title=Add Linux app",
                        "--text=Не найдено установленных графических приложений."], check=False)
        return 0
    rows = "".join(f'{item["id"]}\t{item["name"]}\n' for item in apps)
    result = subprocess.run(
        ["zenity", "--list", "--title=Add Linux app",
         "--text=Выбери установленное приложение для главного экрана",
         "--column=ID", "--column=Приложение", "--hide-column=1",
         "--print-column=1", "--separator=|", "--width=720", "--height=560"],
        input=rows, text=True, capture_output=True, check=False
    )
    if result.returncode != 0 or not result.stdout.strip():
        return 0
    selected = result.stdout.strip().splitlines()[0].split("|", 1)[0].strip()
    app = next((item for item in apps if item["id"] == selected), None)
    if app is None:
        raise RuntimeError("Не удалось определить выбранное приложение.")
    if not add_entry(CONFIG, app):
        subprocess.run(["zenity", "--info", "--title=Add Linux app",
                        "--text=Это приложение уже добавлено."], check=False)
        return 0
    subprocess.run(["zenity", "--info", "--title=Add Linux app",
                    f'--text={app["name"]} добавлено на главный экран.'], check=False)
    subprocess.Popen(
        ["sh", "-c", "sleep 1; pkill -x flex-launcher 2>/dev/null || true; "
                     "exec /usr/share/flex-launcher/scripts/start-flex-launcher.sh"],
        stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
        start_new_session=True,
    )
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        subprocess.run(["zenity", "--error", "--title=Add Linux app", f"--text={exc}"], check=False)
        raise SystemExit(1)
