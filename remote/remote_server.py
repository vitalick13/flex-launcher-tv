#!/usr/bin/env python3
"""Low-resource LAN touchpad and quick-settings server for Flex Launcher."""
import argparse
import hmac
import ipaddress
import json
import os
import re
import secrets
import subprocess
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

KEYS = {
    "escape": "Escape", "enter": "Return", "tab": "Tab", "backspace": "BackSpace",
    "space": "space", "left": "Left", "right": "Right", "up": "Up", "down": "Down",
    "home": "Home", "end": "End", "ctrl+a": "ctrl+a", "ctrl+l": "ctrl+l",
    "ctrl+w": "ctrl+w", "ctrl+t": "ctrl+t", "alt+left": "alt+Left",
    "alt+right": "alt+Right",
}
MEDIA_KEYS = {"play": "XF86AudioPlay", "next": "XF86AudioNext",
              "previous": "XF86AudioPrev", "stop": "XF86AudioStop"}


def run(args, **kwargs):
    return subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                          timeout=2, check=False, **kwargs)


def get_pin(path):
    path = Path(path)
    path.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    if path.exists():
        pin = path.read_text(encoding="utf-8").strip()
        if re.fullmatch(r"\d{6}", pin):
            os.chmod(path, 0o600)
            return pin
    pin = f"{secrets.randbelow(1000000):06d}"
    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
    with os.fdopen(fd, "w", encoding="utf-8") as f:
        f.write(pin + "\n")
    return pin


def is_lan(address):
    try:
        ip = ipaddress.ip_address(address.split("%", 1)[0])
        return ip.is_private or ip.is_loopback
    except ValueError:
        return False


def screen_state():
    width, height = 1920, 1080
    try:
        result = run(["xrandr", "--current"])
        match = re.search(rb"current\s+(\d+)\s+x\s+(\d+)", result.stdout)
        if match:
            width, height = int(match.group(1)), int(match.group(2))
    except (FileNotFoundError, subprocess.TimeoutExpired):
        pass
    volume = None
    try:
        result = run(["pactl", "get-sink-volume", "@DEFAULT_SINK@"])
        match = re.search(rb"(\d+)%", result.stdout)
        if match:
            volume = int(match.group(1))
    except (FileNotFoundError, subprocess.TimeoutExpired):
        pass
    return {"width": width, "height": height, "volume": volume}


def action(payload):
    name = payload.get("action")
    if name == "move":
        dx = max(-500, min(500, int(payload.get("dx", 0))))
        dy = max(-500, min(500, int(payload.get("dy", 0))))
        run(["xdotool", "mousemove_relative", "--sync", "--", str(dx), str(dy)])
    elif name == "click":
        button = "3" if payload.get("button") == "right" else "1"
        run(["xdotool", "click", "--clearmodifiers", button])
    elif name == "mousedown":
        run(["xdotool", "mousedown", "1"])
    elif name == "mouseup":
        run(["xdotool", "mouseup", "1"])
    elif name == "scroll":
        direction = "4" if payload.get("direction") == "up" else "5"
        count = max(1, min(8, int(payload.get("count", 1))))
        run(["xdotool", "click", "--repeat", str(count), "--delay", "0", direction])
    elif name == "key":
        key = str(payload.get("key", "")).lower()
        if key not in KEYS:
            raise ValueError("Unsupported key")
        run(["xdotool", "key", "--clearmodifiers", KEYS[key]])
    elif name == "text":
        value = str(payload.get("text", ""))
        if len(value) > 4000:
            raise ValueError("Text is too long")
        try:
            subprocess.run(["xclip", "-selection", "clipboard"], input=value.encode("utf-8"),
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                           timeout=2, check=False)
            run(["xdotool", "key", "--clearmodifiers", "ctrl+v"])
        except FileNotFoundError:
            run(["xdotool", "type", "--clearmodifiers", "--delay", "1", "--", value])
    elif name == "volume":
        command = payload.get("value")
        args = {"up": ["+5%"], "down": ["-5%"], "mute": ["toggle"]}.get(command)
        if args is None:
            raise ValueError("Unsupported volume action")
        run(["pactl", "set-sink-volume" if command != "mute" else "set-sink-mute",
             "@DEFAULT_SINK@", *args])
    elif name == "brightness":
        value = max(0.35, min(1.0, float(payload.get("value", 0.8))))
        result = run(["xrandr", "--query"])
        outputs = re.findall(rb"^([A-Za-z0-9_.-]+) connected", result.stdout, re.M)
        if not outputs:
            raise RuntimeError("No connected XRandR display")
        run(["xrandr", "--output", outputs[0].decode("ascii"),
             "--brightness", f"{value:.2f}"])
    elif name == "media":
        key = MEDIA_KEYS.get(str(payload.get("value", "")))
        if key is None:
            raise ValueError("Unsupported media action")
        run(["xdotool", "key", key])
    elif name == "back":
        active = run(["xprop", "-root", "_NET_ACTIVE_WINDOW"]).stdout.decode("utf-8", "replace")
        match = re.search(r"0x([0-9a-fA-F]+)", active)
        active_id = ("0x" + match.group(1).lower()) if match and match.group(1) != "0" else ""
        windows = run(["wmctrl", "-l"]).stdout.decode("utf-8", "replace").splitlines()
        active_title = next((line.split(None, 3)[3] for line in windows
                             if active_id and line.split(None, 3)[0].lower() == active_id), "")
        if active_title == "Flex Launcher" or "App Switcher" in active_title:
            run(["xdotool", "key", "Escape"])
        else:
            run(["wmctrl", "-c", ":ACTIVE:"])
    elif name == "home":
        windows = run(["wmctrl", "-l"]).stdout.decode("utf-8", "replace").splitlines()
        launcher_id = next((line.split(None, 3)[0] for line in windows
                            if len(line.split(None, 3)) == 4 and
                            line.split(None, 3)[3] == "Flex Launcher"), None)
        if launcher_id:
            run(["wmctrl", "-ia", launcher_id])
    elif name == "navigate":
        direction = str(payload.get("value", "")).lower()
        if direction not in ("left", "right", "up", "down"):
            raise ValueError("Navigation must be left, right, up or down")
        windows = run(["wmctrl", "-l"]).stdout.decode("utf-8", "replace").splitlines()
        launcher_id = next((line.split(None, 3)[0] for line in windows
                            if len(line.split(None, 3)) == 4 and
                            line.split(None, 3)[3] == "Flex Launcher"), None)
        if launcher_id:
            run(["wmctrl", "-ia", launcher_id])
        run(["xdotool", "key", "--clearmodifiers", direction.capitalize()])
    elif name == "close":
        run(["wmctrl", "-c", ":ACTIVE:"])
    elif name == "state":
        return screen_state()
    else:
        raise ValueError("Unknown action")
    return {"ok": True}


class ReusableThreadingHTTPServer(ThreadingHTTPServer):
    allow_reuse_address = True
    daemon_threads = True


class Handler(BaseHTTPRequestHandler):
    server_version = "FlexRemote/1.0"

    def log_message(self, fmt, *args):
        print("%s - %s" % (self.address_string(), fmt % args), flush=True)

    def send_json(self, status, value):
        body = json.dumps(value, ensure_ascii=False).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        if not is_lan(self.client_address[0]):
            self.send_error(403)
            return
        request_path = self.path.split("?", 1)[0]
        if request_path in ("/", "/index.html"):
            file_path = Path(self.server.web_root) / "index.html"
            content_type = "text/html; charset=utf-8"
        elif re.fullmatch(r"/icons/[a-z0-9-]+\.svg", request_path):
            file_path = Path(self.server.icon_root) / request_path.rsplit("/", 1)[1]
            content_type = "image/svg+xml"
        else:
            self.send_error(404)
            return
        try:
            body = file_path.read_bytes()
        except OSError:
            self.send_error(404)
            return
        self.send_response(200)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def do_POST(self):
        if not is_lan(self.client_address[0]):
            self.send_error(403)
            return
        if self.path != "/api":
            self.send_error(404)
            return
        try:
            length = int(self.headers.get("Content-Length", "0"))
            if length < 2 or length > 8192:
                self.send_json(413, {"error": "Invalid request size"})
                return
            payload = json.loads(self.rfile.read(length))
            supplied = str(payload.pop("pin", ""))
            if not hmac.compare_digest(supplied, self.server.pin):
                self.send_json(401, {"error": "Неверный PIN"})
                return
            result = action(payload)
            self.send_json(200, result or {"ok": True})
        except (ValueError, TypeError, json.JSONDecodeError) as exc:
            self.send_json(400, {"error": str(exc)})
        except FileNotFoundError as exc:
            self.send_json(503, {"error": f"Не найдена системная команда: {exc.filename}"})
        except Exception as exc:
            self.send_json(500, {"error": str(exc)})


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--pin-file", required=True)
    parser.add_argument("--web-root", required=True)
    args = parser.parse_args()
    pin = get_pin(args.pin_file)
    server = ReusableThreadingHTTPServer(("0.0.0.0", args.port), Handler)
    server.daemon_threads = True
    server.pin = pin
    server.web_root = args.web_root
    server.icon_root = "/usr/share/flex-launcher/assets/icons"
    print(f"Flex Remote listening on 0.0.0.0:{args.port}", flush=True)
    print(f"Pairing PIN: {pin}", flush=True)
    try:
        server.serve_forever(poll_interval=0.25)
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()


if __name__ == "__main__":
    main()
