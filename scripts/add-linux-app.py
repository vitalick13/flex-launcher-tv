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
    # User-installed applications take precedence over system-wide entries.
    Path.home() / ".local/share/applications",
    Path.home() / ".local/share/flatpak/exports/share/applications",
    Path("/var/lib/flatpak/exports/share/applications"),
    Path("/var/lib/snapd/desktop/applications"),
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
    icon_roots = [Path("/usr/share/icons"), Path.home() / ".local/share/icons"]
    for root in icon_roots:
        if not root.is_dir():
            continue
        for theme in root.iterdir():
            for size in ("scalable/apps", "256x256/apps", "128x128/apps",
                         "64x64/apps", "48x48/apps", "32x32/apps"):
                for suffix in (".svg", ".png", ".xpm"):
                    found = theme / size / (value + suffix)
                    if found.is_file():
                        return str(found)
    for base in (Path("/usr/share/pixmaps"), Path.home() / ".local/share/pixmaps"):
        for suffix in ("", ".svg", ".png", ".xpm"):
            found = base / (value + suffix)
            if found.is_file():
                return str(found)
    return "/usr/share/flex-launcher/assets/icons/settings.svg"


def discover_apps(directories=APP_DIRS):
    found = {}
    seen_files = set()
    for directory in directories:
        if not directory.is_dir():
            continue
        for path in sorted(directory.glob("*.desktop")):
            # The first matching desktop file shadows lower-priority copies,
            # even when it is Hidden or NoDisplay (XDG override semantics).
            if path.name in seen_files:
                continue
            seen_files.add(path.name)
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
    bounds = _bounds(lines, "Apps")
    if bounds is None:
        raise RuntimeError("В конфигурации не найден раздел [Apps].")
    start, end = bounds
    entries = []
    for line in lines[start + 1:end]:
        match = re.match(r"^\s*Entry\d+\s*=\s*(.*)$", line)
        if match:
            value = match.group(1).strip()
            if app["path"] in value or app["id"] in value:
                return False
            entries.append(value)
        elif line.strip():
            entries.append(line.rstrip())
    if has_bad_chars(app["name"] + app["icon"] + app["path"]):
        raise RuntimeError("Имя или путь приложения содержит неподдерживаемые символы.")
    command = app.get("command") or ("gio launch " + shlex.quote(app["path"]))
    if has_bad_chars(command):
        raise RuntimeError("Команда запуска содержит неподдерживаемые символы.")
    entries.append(f'{app["name"]};{app["icon"]};{command}')
    rebuilt = [f"Entry{number}={value}\n" for number, value in enumerate(entries, 1)]
    lines[start + 1:end] = rebuilt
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


def selected_app(path):
    """Build a launcher entry from a user-selected .desktop file or AppImage."""
    selected = Path(path).expanduser()
    if not selected.is_file():
        raise RuntimeError("Выбранный файл не существует или недоступен.")
    selected = selected.resolve()
    suffix = selected.suffix.lower()

    if suffix == ".desktop":
        parser = configparser.ConfigParser(interpolation=None, strict=False)
        parser.optionxform = str
        try:
            parser.read(selected, encoding="utf-8")
            entry = parser["Desktop Entry"]
        except (OSError, KeyError, configparser.Error) as exc:
            raise RuntimeError("Не удалось прочитать выбранный .desktop ярлык.") from exc
        if entry.get("Type", "Application") != "Application":
            raise RuntimeError("Выбранный .desktop файл не является приложением.")
        if entry.getboolean("Hidden", fallback=False):
            raise RuntimeError("Этот ярлык помечен как Hidden=true.")
        name = _desktop_name(entry) or selected.stem
        icon = _icon_value(entry.get("Icon", ""))
        command = "gio launch " + shlex.quote(str(selected))
        app_id = selected.stem
    elif suffix == ".appimage":
        if not os.access(selected, os.X_OK):
            raise RuntimeError("AppImage не имеет права на запуск. Сделай файл исполняемым в свойствах файла и выбери его снова.")
        name = selected.name[:-len(selected.suffix)] or "AppImage"
        icon = "/usr/share/flex-launcher/assets/icons/settings.svg"
        for candidate in (selected.with_suffix(".svg"), selected.with_suffix(".png"),
                          selected.with_suffix(".xpm")):
            if candidate.is_file():
                icon = str(candidate)
                break
        command = shlex.quote(str(selected))
        app_id = str(selected)
    else:
        raise RuntimeError("Выбери .desktop ярлык или файл .AppImage.")

    if has_bad_chars(name + icon + str(selected) + command):
        raise RuntimeError("Имя или путь содержит символы, которые нельзя записать в конфигурацию.")
    return {
        "id": app_id,
        "name": name,
        "icon": icon,
        "path": str(selected),
        "command": command,
    }


def _choose_file():
    """Open a GTK file chooser through Zenity."""
    command = [
        "zenity", "--file-selection",
        "--title=Добавить приложение в Flex Launcher",
        "--filename=" + str(Path.home()) + "/",
        "--file-filter=Ярлыки Linux (*.desktop) | *.desktop",
        "--file-filter=AppImage (*.AppImage) | *.AppImage *.appimage",
        "--file-filter=Все файлы | *",
        "--width=900",
    ]
    return subprocess.run(command, text=True, capture_output=True, check=False)


def _show_message(kind, message):
    subprocess.run(["zenity", kind, "--title=Add Linux app", f"--text={message}"], check=False)


def main():
    CONFIG.parent.mkdir(parents=True, exist_ok=True)
    if not CONFIG.exists():
        if not SYSTEM_CONFIG.is_file():
            raise RuntimeError("Не найден системный config.ini.")
        shutil.copy2(SYSTEM_CONFIG, CONFIG)

    result = _choose_file()
    if result.returncode != 0 or not result.stdout.strip():
        return 0

    app = selected_app(result.stdout.strip())
    if not add_entry(CONFIG, app):
        _show_message("--info", "Это приложение уже добавлено.")
        return 0

    _show_message("--info", f'{app["name"]} добавлено в каталог приложений.')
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
        _show_message("--error", str(exc))
        raise SystemExit(1)
