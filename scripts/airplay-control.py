#!/usr/bin/env python3
"""Start/stop the local UxPlay AirPlay receiver for Flex Launcher."""
import os
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

BASE = Path(os.environ.get("XDG_CACHE_HOME", Path.home() / ".cache")) / "flex-launcher"
PID_FILE = BASE / "airplay.pid"
LOG_FILE = BASE / "airplay.log"


def notify(message, error=False):
    if shutil.which("zenity"):
        subprocess.run(["zenity", "--" + ("error" if error else "info"),
                        "--title=Flex Launcher · AirPlay", "--width=420",
                        "--text=" + message], stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL, timeout=30, check=False)
    elif shutil.which("notify-send"):
        subprocess.run(["notify-send", "Flex Launcher · AirPlay", message],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                       timeout=5, check=False)


def owned_process():
    try:
        pid = int(PID_FILE.read_text(encoding="ascii").strip())
        raw = Path(f"/proc/{pid}/cmdline").read_bytes().replace(b"\0", b" ").decode("utf-8", "replace")
        if "uxplay" in raw and pid > 1:
            return pid
    except (OSError, ValueError):
        pass
    PID_FILE.unlink(missing_ok=True)
    return None


def start():
    existing = owned_process()
    if existing:
        notify("AirPlay уже включён. Выбери «Flex Launcher» в Повторе экрана на iPhone.")
        return 0
    binary = shutil.which("uxplay")
    if not binary:
        notify("UxPlay не установлен. Переустанови Flex Launcher с поддержкой AirPlay.", True)
        return 1
    if not os.environ.get("DISPLAY"):
        notify("Для полноэкранного AirPlay нужна активная графическая сессия X11.", True)
        return 1
    BASE.mkdir(parents=True, exist_ok=True)
    with LOG_FILE.open("ab") as log:
        process = subprocess.Popen(
            [binary, "-fs", "-scrsv", "1", "-n", "Flex Launcher AirPlay"],
            stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT,
            start_new_session=True, close_fds=True
        )
    PID_FILE.write_text(str(process.pid), encoding="ascii")
    os.chmod(PID_FILE, 0o600)
    time.sleep(0.35)
    if process.poll() is not None:
        PID_FILE.unlink(missing_ok=True)
        notify("UxPlay не запустился. Подробности: ~/.cache/flex-launcher/airplay.log", True)
        return 1
    notify("AirPlay включён. На iPhone открой Пункт управления → Повтор экрана → Flex Launcher.")
    return 0


def stop():
    pid = owned_process()
    if not pid:
        notify("AirPlay уже выключен.")
        return 0
    try:
        os.kill(pid, signal.SIGTERM)
        for _ in range(40):
            try:
                os.kill(pid, 0)
            except ProcessLookupError:
                break
            time.sleep(0.1)
        else:
            os.kill(pid, signal.SIGKILL)
    except ProcessLookupError:
        pass
    PID_FILE.unlink(missing_ok=True)
    notify("AirPlay выключен.")
    return 0


def main():
    command = sys.argv[1] if len(sys.argv) > 1 else "toggle"
    if command == "start":
        return start()
    if command == "stop":
        return stop()
    if command == "status":
        print("on" if owned_process() else "off")
        return 0
    if command == "toggle":
        return stop() if owned_process() else start()
    print("Usage: airplay-control.py [start|stop|status|toggle]", file=sys.stderr)
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
