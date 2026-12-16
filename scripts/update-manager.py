#!/usr/bin/env python3
"""Check GitHub releases and install only packages matching the release SHA256SUMS."""
import fcntl
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
import urllib.error
import urllib.request
from pathlib import Path

REPOSITORY = "vitalick13/flex-launcher-tv"
API_URL = f"https://api.github.com/repos/{REPOSITORY}/releases?per_page=100"
VERSION_FILE = Path("/usr/share/flex-launcher/version.txt")
CACHE_DIR = Path(os.environ.get("XDG_CACHE_HOME", Path.home() / ".cache")) / "flex-launcher"
STATE_FILE = CACHE_DIR / "available-update.json"
MAX_PACKAGE_SIZE = 300 * 1024 * 1024


def current_version():
    try:
        return VERSION_FILE.read_text(encoding="ascii").strip()
    except OSError:
        return "0.0.0"


def version_tuple(value):
    match = re.search(r"(?:tv-)?v?(\d+)\.(\d+)\.(\d+)", value)
    return tuple(map(int, match.groups())) if match else None


def info(message, error=False):
    if shutil.which("zenity"):
        saved = []
        if shutil.which("xfconf-query"):
            panel_data = subprocess.run(["xfconf-query", "-c", "xfce4-panel", "-lv"],
                                        text=True, capture_output=True, check=False)
            for line in panel_data.stdout.splitlines():
                match = re.match(r"^(/panels/panel-\d+/autohide-behavior)\s+\(int\)\s*=\s*(\d+)", line)
                if match:
                    path, value = match.groups()
                    saved.append((path, value))
                    subprocess.run(["xfconf-query", "-c", "xfce4-panel", "-p", path, "-s", "2"],
                                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=False)
        try:
            subprocess.run(["zenity", "--" + ("error" if error else "info"),
                            "--title=Flex Launcher · Updates", "--width=480",
                            "--text=" + message], stdout=subprocess.DEVNULL,
                           stderr=subprocess.DEVNULL, timeout=60, check=False)
        finally:
            for path, value in saved:
                subprocess.run(["xfconf-query", "-c", "xfce4-panel", "-p", path, "-s", value],
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=False)
    else:
        print(message, file=sys.stderr if error else sys.stdout)


def request_json(url):
    request = urllib.request.Request(url, headers={
        "Accept": "application/vnd.github+json",
        "User-Agent": "Flex-Launcher-Updater",
        "X-GitHub-Api-Version": "2022-11-28",
    })
    with urllib.request.urlopen(request, timeout=20) as response:
        return json.load(response)


def latest_release():
    releases = request_json(API_URL)
    if not isinstance(releases, list):
        raise RuntimeError("GitHub вернул некорректный список релизов.")

    # This fork has an independent 3.x release channel. Never let a newer
    # published 2.x upstream-compatible tag hide a newer 3.x release.
    candidates = []
    for release in releases:
        if release.get("draft") or release.get("prerelease"):
            continue
        tag = str(release.get("tag_name", ""))
        match = re.fullmatch(r"tv-v(3)\\.(\\d+)\\.(\\d+)", tag)
        if not match:
            continue
        version = tuple(map(int, match.groups()))
        candidates.append((version, release))

    if not candidates:
        raise RuntimeError("Не найден опубликованный стабильный релиз Flex Launcher 3.x.")
    version, release = max(candidates, key=lambda item: item[0])
    tag = str(release["tag_name"])
    version_text = ".".join(map(str, version))
    package_name = f"flex-launcher_{version_text}_amd64.deb"
    assets = release.get("assets", [])
    package = next((item for item in assets if item.get("name") == package_name), None)
    checksums = next((item for item in assets if item.get("name") == "SHA256SUMS"), None)
    if not package or not checksums:
        raise RuntimeError(f"В релизе {tag} нет ожидаемого Debian-пакета или SHA256SUMS.")
    for asset in (package, checksums):
        url = str(asset.get("browser_download_url", ""))
        if not url.startswith(f"https://github.com/{REPOSITORY}/releases/download/{tag}/"):
            raise RuntimeError("Ссылка на файл релиза не прошла проверку.")
    return {
        "tag": tag, "version": version_text,
        "package_name": package_name,
        "package_url": package["browser_download_url"],
        "checksum_url": checksums["browser_download_url"],
        "package_size": int(package.get("size", 0)),
    }

def check():
    try:
        release = latest_release()
        installed = version_tuple(current_version())
        available = version_tuple(release["version"])
        if installed and available <= installed:
            STATE_FILE.unlink(missing_ok=True)
            info(f"Обновлений нет. Установлена актуальная версия {current_version()}.")
            return 0
        CACHE_DIR.mkdir(parents=True, exist_ok=True)
        STATE_FILE.write_text(json.dumps(release), encoding="utf-8")
        os.chmod(STATE_FILE, 0o600)
        info(f"Доступно обновление Flex Launcher {release['version']} "
             f"(сейчас {current_version()}).\n\nТеперь нажми «Download updates».")
        return 0
    except urllib.error.HTTPError as exc:
        if exc.code == 404:
            info("В репозитории пока нет опубликованного релиза Flex Launcher. "
                 "Обновления появятся после первой публикации версии.", True)
        else:
            info("Не удалось проверить обновления: " + str(exc), True)
        return 1
    except (OSError, ValueError, KeyError, urllib.error.URLError,
            json.JSONDecodeError, RuntimeError) as exc:
        info("Не удалось проверить обновления: " + str(exc), True)
        return 1


def download(url, destination, maximum):
    request = urllib.request.Request(url, headers={"User-Agent": "Flex-Launcher-Updater"})
    with urllib.request.urlopen(request, timeout=30) as response, destination.open("wb") as output:
        length = response.headers.get("Content-Length")
        if length and int(length) > maximum:
            raise RuntimeError("Файл превышает допустимый размер.")
        total = 0
        while True:
            chunk = response.read(1024 * 1024)
            if not chunk:
                break
            total += len(chunk)
            if total > maximum:
                raise RuntimeError("Файл превышает допустимый размер.")
            output.write(chunk)
    if destination.stat().st_size == 0:
        raise RuntimeError("Сервер вернул пустой файл.")


def install_and_restart(package_path):
    pkexec = shutil.which("pkexec")
    if not pkexec:
        raise RuntimeError("Не найден pkexec. Установи пакет pkexec и повтори попытку.")
    info("Пакет проверен. Сейчас появится системный запрос пароля для установки. "
         "После установки Flex Launcher перезапустится автоматически.")
    try:
        result = subprocess.run(
            [pkexec, "/usr/bin/apt-get", "install", "-y", str(package_path)],
            stdin=subprocess.DEVNULL,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            check=False,
            timeout=900,
            start_new_session=True,
            close_fds=True,
        )
    except subprocess.TimeoutExpired as exc:
        output = exc.stdout or ""
        if isinstance(output, bytes):
            output = output.decode("utf-8", errors="replace")
        detail = output[-1800:].strip()
        raise RuntimeError("Истекло время ожидания системной установки."
                           + ("\\n\\n" + detail if detail else "")) from exc
    if result.returncode != 0:
        detail = (result.stdout or "")[-1800:].strip()
        raise RuntimeError("Установка отменена или завершилась ошибкой."
                           " Текущая версия не была заменена."
                           + ("\\n\\n" + detail if detail else ""))
    pgrep = shutil.which("pgrep")
    pids = []
    if pgrep:
        found = subprocess.run([pgrep, "-x", "flex-launcher"],
                               stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                               text=True, check=False)
        pids = [int(value) for value in found.stdout.split() if value.isdigit()]
    for pid in pids:
        try:
            os.kill(pid, 15)
        except ProcessLookupError:
            pass
    deadline = time.monotonic() + 8
    while time.monotonic() < deadline:
        alive = []
        for pid in pids:
            try:
                os.kill(pid, 0)
                alive.append(pid)
            except ProcessLookupError:
                pass
        if not alive:
            break
        time.sleep(0.2)
    for pid in pids:
        try:
            os.kill(pid, 9)
        except ProcessLookupError:
            pass
    launcher = "/usr/share/flex-launcher/scripts/start-flex-launcher.sh"
    if not Path(launcher).is_file():
        raise RuntimeError("Пакет установлен, но не найден скрипт запуска. Запусти Flex Launcher вручную.")
    subprocess.Popen(["/bin/sh", launcher], stdin=subprocess.DEVNULL,
                     stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                     start_new_session=True, close_fds=True)


def install():
    try:
        if not STATE_FILE.is_file():
            info("Сначала нажми «Check updates», чтобы найти доступную версию.", True)
            return 1
        state = json.loads(STATE_FILE.read_text(encoding="utf-8"))
        latest = latest_release()
        if latest["tag"] != state.get("tag"):
            raise RuntimeError("Релиз изменился после проверки. Сначала нажми «Check updates».")
        if latest["package_name"] != state.get("package_name"):
            raise RuntimeError("Состав релиза изменился. Сначала нажми «Check updates».")
        size = latest["package_size"]
        if size <= 0 or size > MAX_PACKAGE_SIZE:
            raise RuntimeError("Недопустимый размер Debian-пакета.")
        with tempfile.TemporaryDirectory(prefix="flex-update-") as temp:
            root = Path(temp)
            deb = root / latest["package_name"]
            sums = root / "SHA256SUMS"
            download(latest["checksum_url"], sums, 1024 * 1024)
            download(latest["package_url"], deb, MAX_PACKAGE_SIZE)
            expected = None
            for line in sums.read_text(encoding="ascii").splitlines():
                match = re.fullmatch(r"([0-9a-fA-F]{64})\s+\*?(.+)", line.strip())
                if match and match.group(2).strip() == latest["package_name"]:
                    expected = match.group(1).lower()
                    break
            if not expected:
                raise RuntimeError("Для пакета нет SHA-256 в SHA256SUMS.")
            digest = hashlib.sha256(deb.read_bytes()).hexdigest()
            if digest != expected:
                raise RuntimeError("SHA-256 не совпадает. Установка отменена.")
            install_and_restart(deb)
        STATE_FILE.unlink(missing_ok=True)
        return 0
    except (OSError, ValueError, KeyError, urllib.error.URLError,
            urllib.error.HTTPError, json.JSONDecodeError, RuntimeError) as exc:
        info("Не удалось установить обновление: " + str(exc), True)
        return 1


def main():
    command = sys.argv[1] if len(sys.argv) > 1 else "check"
    if command == "check":
        return check()
    if command == "download":
        CACHE_DIR.mkdir(parents=True, exist_ok=True)
        lock_path = CACHE_DIR / "install.lock"
        with lock_path.open("w", encoding="ascii") as lock_file:
            try:
                fcntl.flock(lock_file.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
            except BlockingIOError:
                info("Обновление уже выполняется. Дождись его завершения.", True)
                return 1
            lock_file.write(str(os.getpid()))
            lock_file.flush()
            return install()
    print("Usage: update-manager.py [check|download]", file=sys.stderr)
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
