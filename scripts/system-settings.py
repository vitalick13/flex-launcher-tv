#!/usr/bin/env python3
"""Lightweight Zenity-based system settings for Flex TV on Debian/X11.

Uses existing system services only. No daemon, no config secrets, and no
automatic package/service installation. Missing tools are reported in-dialog.
"""
from __future__ import annotations
import json
import os
import re
import select
import signal
import shutil
import subprocess
import struct
import sys
import time

TITLE = "Flex TV Settings"
ENV = dict(os.environ, LC_ALL="C")

def _set_panels_hidden(hidden):
    if not has("xfconf-query"):
        return []
    query = subprocess.run(["xfconf-query", "-c", "xfce4-panel", "-lv"],
                           text=True, capture_output=True, env=ENV, check=False)
    saved = []
    for line in query.stdout.splitlines():
        match = re.match(r"^(/panels/panel-\\d+/autohide-behavior)\\s+\\(int\\)\\s*=\\s*(\\d+)", line)
        if match:
            path, value = match.groups()
            saved.append((path, value))
            if hidden:
                subprocess.run(["xfconf-query", "-c", "xfce4-panel", "-p", path, "-s", "2"],
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=ENV, check=False)
    return saved

def _restore_panels(saved):
    for path, value in saved:
        subprocess.run(["xfconf-query", "-c", "xfce4-panel", "-p", path, "-s", value],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, env=ENV, check=False)

def run(args, timeout=15, input_text=None):
    saved = _set_panels_hidden(True) if args and os.path.basename(args[0]) == "zenity" else []
    try:
        p = subprocess.run(args, text=True, input=input_text, capture_output=True,
                           timeout=timeout, env=ENV, check=False)
        return p.returncode, p.stdout.strip(), p.stderr.strip()
    except (OSError, subprocess.TimeoutExpired) as e:
        return 127, "", str(e)
    finally:
        _restore_panels(saved)

def has(name):
    return shutil.which(name) is not None

def info(message, error=False):
    if has("zenity"):
        run(["zenity", "--error" if error else "--info", "--title", TITLE,
             "--width=520", "--text", message], timeout=60)
    else:
        print(message, file=sys.stderr if error else sys.stdout)

def choose(title, rows):
    """rows: iterable (display, value); returns value or None."""
    if not has("zenity"):
        info("Для графических системных настроек требуется zenity.", True)
        return None
    if not rows:
        info("Подходящие устройства или варианты не найдены.")
        return None
    args = ["zenity", "--list", "--title", title, "--width=760", "--height=520",
            "--column=Option", "--column=Value", "--hide-column=2", "--print-column=2"]
    for display, value in rows:
        args += [display, value]
    rc, out, _ = run(args, timeout=120)
    return out if rc == 0 and out else None

def confirm(message):
    if not has("zenity"):
        return False
    rc, _, _ = run(["zenity", "--question", "--title", TITLE, "--width=480",
                    "--text", message], timeout=60)
    return rc == 0

def entry(title, prompt, hidden=False):
    if not has("zenity"):
        return None
    args = ["zenity", "--entry", "--title", title, "--width=520", "--text", prompt]
    if hidden:
        args.append("--hide-text")
    rc, out, _ = run(args, timeout=120)
    return out if rc == 0 else None

def require(*tools):
    missing = [x for x in tools if not has(x)]
    if missing:
        info("Не найдены системные утилиты: " + ", ".join(missing) +
             "\nУстанови их штатным менеджером пакетов Debian, затем повтори.", True)
        return False
    return True

def split_nmcli_line(line):
    """Split nmcli terse output while preserving escaped colons and backslashes."""
    fields = []
    current = []
    escaped = False
    for char in line:
        if escaped:
            current.append(char)
            escaped = False
        elif char == "\\":
            escaped = True
        elif char == ":":
            fields.append("".join(current))
            current = []
        else:
            current.append(char)
    if escaped:
        current.append("\\")
    fields.append("".join(current))
    return fields

def network_page():
    if not require("nmcli"):
        return
    while True:
        rc, state, _ = run(["nmcli", "-t", "-f", "WIFI", "radio"])
        rc2, ip, _ = run(["nmcli", "-g", "IP4.ADDRESS", "device", "show"])
        rc3, con, _ = run(["nmcli", "-t", "-f", "NAME,TYPE,DEVICE", "connection", "show", "--active"])
        rows = [("Wi-Fi: " + (state or "unknown"), "toggle"),
                ("Scan and connect to Wi-Fi", "scan"),
                ("Active connections: " + (con.replace("\n", " | ") or "none"), "active"),
                ("IP addresses: " + (ip.replace("\n", ", ") or "none"), "ip"),
                ("Back", "back")]
        action = choose("Network", rows)
        if action in (None, "back"):
            return
        if action == "toggle":
            run(["nmcli", "radio", "wifi", "off" if state == "enabled" else "on"])
        elif action == "scan":
            run(["nmcli", "device", "wifi", "rescan"], timeout=25)
            _, listing, _ = run(["nmcli", "-t", "--escape", "yes", "-f",
                                 "IN-USE,SSID,SIGNAL,SECURITY", "device", "wifi", "list"], timeout=25)
            opts = []
            for line in listing.splitlines():
                parts = split_nmcli_line(line)
                if len(parts) < 4:
                    continue
                active, ssid, signal, security = parts[:4]
                if not ssid:
                    continue
                opts.append((f"{'* ' if active == '*' else ''}{ssid} · {signal}% · {security}", ssid))
            ssid = choose("Choose Wi-Fi network", opts)
            if ssid:
                password = entry("Wi-Fi password", "Password for " + ssid, True)
                if password is not None:
                    # Password is passed directly to nmcli, never logged or persisted by this helper.
                    run(["nmcli", "--wait", "25", "device", "wifi", "connect", ssid,
                         "password", password], timeout=35)
                    password = ""
        elif action == "active":
            info(con or "No active connection.")
        elif action == "ip":
            info(ip or "No IPv4 address.")

def bluetooth_page():
    if not require("bluetoothctl"):
        return
    while True:
        _, power, _ = run(["bluetoothctl", "show"])
        powered = bool(re.search(r"Powered:\s*yes", power, re.I))
        _, devices, _ = run(["bluetoothctl", "devices"])
        rows = [("Bluetooth: " + ("On" if powered else "Off"), "toggle"),
                ("Scan for devices (10 seconds)", "scan")]
        for line in devices.splitlines():
            m = re.match(r"Device\s+([0-9A-F:]+)\s+(.+)", line)
            if m:
                _, details, _ = run(["bluetoothctl", "info", m.group(1)])
                paired = bool(re.search(r"Paired:\s*yes", details, re.I))
                connected = bool(re.search(r"Connected:\s*yes", details, re.I))
                prefix = "Connected" if connected else ("Paired" if paired else "New")
                rows.append((f"{prefix} · {m.group(2)} · {m.group(1)}", m.group(1)))
        rows.append(("Back", "back"))
        action = choose("Bluetooth", rows)
        if action in (None, "back"):
            return
        if action == "toggle":
            run(["bluetoothctl", "power", "off" if powered else "on"])
        elif action == "scan":
            run(["bluetoothctl", "--timeout", "10", "scan", "on"], timeout=15)
        else:
            _, details, _ = run(["bluetoothctl", "info", action])
            paired = bool(re.search(r"Paired:\s*yes", details, re.I))
            connected = bool(re.search(r"Connected:\s*yes", details, re.I))
            if paired:
                opts = [("Disconnect" if connected else "Connect", "disconnect" if connected else "connect"),
                        ("Forget device", "remove"), ("Back", "back")]
            else:
                opts = [("Pair device", "pair"), ("Back", "back")]
            op = choose("Bluetooth device", opts)
            if op == "pair" and confirm("Pair this Bluetooth device?"):
                run(["bluetoothctl", "pair", action], timeout=35)
            elif op in ("connect", "disconnect") and confirm("Apply Bluetooth device change?"):
                run(["bluetoothctl", op, action], timeout=25)
            elif op == "remove" and confirm("Forget this paired device?"):
                run(["bluetoothctl", "remove", action])

def audio_devices(kind):
    # PipeWire's wpctl status is the primary backend. pactl is a fallback.
    if has("wpctl"):
        _, output, _ = run(["wpctl", "status", "-n"])
        section = "Sinks" if kind == "output" else "Sources"
        in_section = False
        found = []
        for line in output.splitlines():
            if re.search(r"\b" + section + r":", line):
                in_section = True
                continue
            if in_section and re.search(r"\b(Sinks|Sources|Filters|Streams):", line):
                break
            if in_section:
                m = re.search(r"(\d+)\.\s+(.+?)(?:\s+\[.*)?$", line.strip())
                if m and not m.group(2).startswith("──"):
                    found.append((m.group(2).strip(), m.group(1)))
        if found:
            return found, "wpctl"
    if has("pactl"):
        field = "sinks" if kind == "output" else "sources"
        rc, out, _ = run(["pactl", "-f", "json", "list", field])
        if rc == 0:
            try:
                data = json.loads(out)
                return [(d.get("description", d.get("name", "Audio device")), d["name"])
                        for d in data if d.get("name") and
                        not d["name"].endswith(".monitor")], "pactl"
            except (ValueError, KeyError, TypeError):
                pass
    return [], None

def microphone_level_test():
    """Read a short sample from the default source and discard it immediately."""
    if not has("parec"):
        info("Утилита parec не найдена; тест уровня входа недоступен.", True)
        return
    process = None
    chunks = []
    try:
        process = subprocess.Popen(
            ["parec", "--device=@DEFAULT_SOURCE@", "--raw", "--format=s16le",
             "--rate=8000", "--channels=1"],
            stdout=subprocess.PIPE, stderr=subprocess.DEVNULL
        )
        if process.stdout is None:
            raise OSError("No audio stream")
        fd = process.stdout.fileno()
        os.set_blocking(fd, False)
        deadline = time.monotonic() + 1.0
        while time.monotonic() < deadline:
            ready, _, _ = select.select([fd], [], [], max(0.0, deadline - time.monotonic()))
            if not ready:
                break
            try:
                chunk = os.read(fd, 4096)
            except BlockingIOError:
                continue
            if not chunk:
                break
            chunks.append(chunk)
    except OSError as exc:
        info("Не удалось прочитать микрофон: " + str(exc), True)
        return
    finally:
        if process is not None:
            if process.poll() is None:
                process.terminate()
            try:
                process.wait(timeout=2)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait(timeout=2)
    data = b"".join(chunks)
    samples = struct.unpack("<" + "h" * (len(data) // 2), data[:len(data) // 2 * 2]) if len(data) >= 2 else ()
    if not samples:
        info("Нет данных с выбранного микрофона. Проверь устройство ввода и разрешения.")
        return
    rms = (sum(sample * sample for sample in samples) / len(samples)) ** 0.5
    level = min(100, int(rms * 100 / 32767))
    info(f"Уровень микрофона за 1 секунду: примерно {level}%\nЗапись не сохраняется.")

def audio_page():
    while True:
        rows = [("Select audio output", "output"), ("Select microphone input", "input")]
        if has("parec"):
            rows.append(("Test microphone level (1 second)", "level"))
        if has("wpctl"):
            _, vol, _ = run(["wpctl", "get-volume", "@DEFAULT_AUDIO_SINK@"])
            rows.append(("Output volume: " + (vol or "unknown"), "volume"))
            rows.append(("Toggle output mute", "mute"))
        elif has("pactl"):
            _, vol, _ = run(["pactl", "get-sink-volume", "@DEFAULT_SINK@"])
            rows.append(("Output volume: " + (vol or "unknown"), "volume"))
            rows.append(("Toggle output mute", "mute"))
        rows.append(("Back", "back"))
        action = choose("Audio", rows)
        if action in (None, "back"):
            return
        if action == "level":
            microphone_level_test()
            continue
        elif action in ("output", "input"):
            devices, backend = audio_devices(action)
            if not devices:
                info("Аудиоустройства не обнаружены. Проверь PipeWire/WirePlumber или PulseAudio.")
                continue
            selected = choose("Audio " + action, devices)
            if selected and confirm("Сделать выбранное устройство системным " +
                                    ("выходом?" if action == "output" else "входом?")):
                if backend == "wpctl":
                    run(["wpctl", "set-default", selected])
                else:
                    run(["pactl", "set-default-" + ("sink" if action == "output" else "source"), selected])
        elif action == "volume":
            value = entry("Output volume", "Enter volume from 0 to 100:")
            if value and value.isdigit() and int(value) <= 100:
                if has("wpctl"):
                    run(["wpctl", "set-volume", "@DEFAULT_AUDIO_SINK@", value + "%"])
                else:
                    run(["pactl", "set-sink-volume", "@DEFAULT_SINK@", value + "%"])
        elif action == "mute":
            if has("wpctl"):
                run(["wpctl", "set-mute", "@DEFAULT_AUDIO_SINK@", "toggle"])
            else:
                run(["pactl", "set-sink-mute", "@DEFAULT_SINK@", "toggle"])

def xfce_resolution_property(output):
    if not has("xfconf-query"):
        return None
    _, listing, _ = run(["xfconf-query", "-c", "displays", "-lv"])
    match = re.search(r"^(.*/" + re.escape(output) + r"/Resolution)\\s+\\(string\\)", listing, re.M)
    return match.group(1) if match else None

def set_persisted_resolution(prop, mode):
    if not prop or not has("xfconf-query"):
        return False
    rc, _, _ = run(["xfconf-query", "-c", "displays", "-p", prop, "-s", mode])
    return rc == 0

def restore_display_mode(output, mode, prop):
    if prop:
        set_persisted_resolution(prop, mode)
    run(["xrandr", "--output", output, "--mode", mode], timeout=20)

def display_rollback_worker(output, mode, prop):
    time.sleep(15)
    restore_display_mode(output, mode, prop)

def display_page():
    if not require("xrandr"):
        return
    while True:
        _, out, _ = run(["xrandr", "--query"])
        rows = []
        current = None
        current_modes = {}
        for line in out.splitlines():
            m = re.match(r"^(\\S+)\\s+connected(?:\\s+primary)?(?:\\s+(\\d+x\\d+\\+\\d+\\+\\d+))?", line)
            if m:
                current = m.group(1)
                current_modes[current] = (m.group(2) or "").split("+", 1)[0]
                rows.append((f"{current} · current {current_modes[current] or 'connected'}", "output:" + current))
            elif current and line.startswith("   "):
                mode = re.match(r"\\s+(\\d+x\\d+)\\s+(.+)", line)
                if mode:
                    rows.append((f"{current} · {mode.group(1)}", "mode:" + current + ":" + mode.group(1)))
        rows.append(("Back", "back"))
        action = choose("Display", rows)
        if action in (None, "back"):
            return
        if action.startswith("mode:"):
            _, output, mode = action.split(":", 2)
            previous = current_modes.get(output)
            if not previous:
                info("Не удалось определить текущий режим. Изменение отменено ради безопасности.", True)
                continue
            prop = xfce_resolution_property(output)
            if not confirm(f"Switch {output} to {mode}? The previous mode will be restored automatically in 15 seconds unless you confirm the new image."):
                continue
            # Keep XFCE's saved display profile in sync with RandR, otherwise
            # xfsettingsd may immediately re-apply the previous resolution.
            if prop:
                set_persisted_resolution(prop, mode)
            rollback = subprocess.Popen(
                [sys.executable, __file__, "_restore-display", output, previous, prop or ""],
                stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL, start_new_session=True
            )
            rc, _, err = run(["xrandr", "--output", output, "--mode", mode], timeout=20)
            if rc != 0:
                try:
                    os.killpg(rollback.pid, signal.SIGTERM)
                except ProcessLookupError:
                    pass
                if prop:
                    set_persisted_resolution(prop, previous)
                info("Не удалось сменить режим: " + (err or "xrandr error"), True)
                continue
            time.sleep(1.0)
            keep = confirm("Оставить новое разрешение? Если нажать «Нет» или ничего не делать, прежний режим восстановится автоматически.")
            if keep:
                try:
                    os.killpg(rollback.pid, signal.SIGTERM)
                except ProcessLookupError:
                    pass
                if prop:
                    set_persisted_resolution(prop, mode)
            else:
                rollback.wait(timeout=18)

def brightness_page():
    """Software gamma dimming; never presented as hardware backlight control."""
    if not require("xrandr"):
        return
    _, output, _ = run(["xrandr", "--query"])
    outputs = re.findall(r"^(\S+) connected", output, re.M)
    if not outputs:
        info("Подключённые дисплеи не найдены.", True)
        return
    selected = choose("Software dimming · choose display",
                      [(name, name) for name in outputs])
    if not selected:
        return
    if not has("zenity"):
        info("Для настройки яркости требуется zenity.", True)
        return
    rc, value, _ = run(["zenity", "--scale", "--title=Software dimming",
                        "--width=520", "--text=Gamma dimming (not hardware backlight)",
                        "--min-value=35", "--max-value=100", "--value=85",
                        "--step=5"], timeout=120)
    if rc == 0 and value.isdigit():
        level = max(35, min(100, int(value)))
        run(["xrandr", "--output", selected, "--brightness", f"{level / 100:.2f}"])

def quick_settings_page():
    """Compact quick controls; only exposes controls backed by detected tools."""
    while True:
        rows = []
        if has("nmcli"):
            _, wifi, _ = run(["nmcli", "-t", "-f", "WIFI", "radio"])
            rows.append(("Wi-Fi · " + (wifi or "unknown"), "wifi"))
        if has("bluetoothctl"):
            _, bt, _ = run(["bluetoothctl", "show"])
            powered = bool(re.search(r"Powered:\s*yes", bt, re.I))
            rows.append(("Bluetooth · " + ("On" if powered else "Off"), "bluetooth"))
        if has("wpctl"):
            _, vol, _ = run(["wpctl", "get-volume", "@DEFAULT_AUDIO_SINK@"])
            rows.append(("Output · " + (vol or "unavailable"), "audio"))
            rows.append(("Toggle mute", "mute"))
        elif has("pactl"):
            _, vol, _ = run(["pactl", "get-sink-volume", "@DEFAULT_SINK@"])
            rows.append(("Output · " + (vol or "unavailable"), "audio"))
            rows.append(("Toggle mute", "mute"))
        rows += [("Network settings…", "network"),
                 ("Audio settings…", "audio_page"),
                 ("Display settings…", "display"),
                 ("Software dimming (gamma)…", "brightness"),
                 ("Close", "back")]
        action = choose("Quick Settings", rows)
        if action in (None, "back"):
            return
        if action == "wifi":
            _, state, _ = run(["nmcli", "-t", "-f", "WIFI", "radio"])
            run(["nmcli", "radio", "wifi", "off" if state == "enabled" else "on"])
        elif action == "bluetooth":
            _, state, _ = run(["bluetoothctl", "show"])
            powered = bool(re.search(r"Powered:\s*yes", state, re.I))
            run(["bluetoothctl", "power", "off" if powered else "on"])
        elif action == "mute":
            if has("wpctl"):
                run(["wpctl", "set-mute", "@DEFAULT_AUDIO_SINK@", "toggle"])
            else:
                run(["pactl", "set-sink-mute", "@DEFAULT_SINK@", "toggle"])
        elif action == "network":
            network_page()
        elif action == "audio_page":
            audio_page()
        elif action == "display":
            display_page()
        elif action == "brightness":
            brightness_page()
        elif action == "audio":
            audio_page()

def main():
    if len(sys.argv) == 5 and sys.argv[1] == "_restore-display":
        display_rollback_worker(sys.argv[2], sys.argv[3], sys.argv[4] or None)
        return
    if len(sys.argv) > 1:
        pages = {"network": network_page, "bluetooth": bluetooth_page,
                 "audio": audio_page, "display": display_page, "quick": quick_settings_page}
        page = pages.get(sys.argv[1])
        if page:
            page()
            return
    while True:
        action = choose(TITLE, [("Wi-Fi & Network", "network"),
                                ("Bluetooth", "bluetooth"),
                                ("Audio · Input & Output", "audio"),
                                ("Display", "display"),
                                ("Close", "back")])
        if action in (None, "back"):
            return
        {"network": network_page, "bluetooth": bluetooth_page,
         "audio": audio_page, "display": display_page}[action]()

if __name__ == "__main__":
    main()
