#!/bin/sh
set -eu
SYSTEM_CONFIG="/usr/share/flex-launcher/config.ini"
USER_DIR="${XDG_CONFIG_HOME:-$HOME/.config}/flex-launcher"
USER_CONFIG="$USER_DIR/config.ini"
GENERIC_ICON="/usr/share/flex-launcher/assets/icons/website.svg"
mkdir -p "$USER_DIR"
[ -f "$USER_CONFIG" ] || cp "$SYSTEM_CONFIG" "$USER_CONFIG"

CHOICE="$(zenity --list --title="Add Website / App" --text="Choose what to add to the launcher" --column="Type" "Website" "Linux application (.desktop / AppImage)" --height=220 2>/dev/null)" || exit 0
case "$CHOICE" in
    "Linux application (.desktop / AppImage)") exec python3 /usr/share/flex-launcher/scripts/add-linux-app.py ;;
    "Website") ;;
    *) exit 0 ;;
esac
FORM="$(zenity --forms --title="Add Website" --text="Сайт появится на главном экране. Для популярных сервисов подберётся логотип." --add-entry="Название сайта" --add-entry="Адрес сайта" --separator="|" 2>/dev/null)" || exit 0
NAME=${FORM%%|*}
URL=${FORM#*|}
[ -n "$NAME" ] && [ -n "$URL" ] || exit 0
case "$URL" in
    https://*|http://*) ;;
    *) URL="https://$URL" ;;
esac
case "$URL" in
    https://*|http://*) ;;
    *) zenity --error --text="Укажи корректный адрес сайта." 2>/dev/null || true; exit 1 ;;
esac
case "$NAME$URL" in *';'*|*'|'*|*'['*|*']'*|*'"'*|*'\\'*|*'
'*|*"	"*) zenity --error --text="Убери кавычки, табуляцию, ; и скобки." 2>/dev/null || true; exit 1 ;; esac

python3 - "$USER_CONFIG" "$NAME" "$URL" "$USER_DIR" "$GENERIC_ICON" <<'PY'
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from urllib.parse import urlsplit
path, name, url, user_dir, generic_icon = sys.argv[1:]
name, url = name.strip(), url.strip()
parsed = urlsplit(url)
if parsed.scheme not in ("http", "https") or not parsed.hostname:
    raise SystemExit("Некорректный адрес сайта.")
# Resolve from the installed offline SVG pack; no CDN or network lookup.
resolver = "/usr/share/flex-launcher/scripts/website-icons.py"
result = subprocess.run(["python3", resolver, "resolve", url, name],
                        text=True, capture_output=True, check=False)
icon = result.stdout.strip() if result.returncode == 0 else generic_icon
if not icon or not os.path.isfile(icon):
    icon = generic_icon
# Respect Falkon when installed; never silently switch the user's browser.
if shutil.which("falkon"): command = f'falkon --fullscreen "{url}"'
elif shutil.which("chromium"): command = f'chromium --kiosk --app="{url}"'
elif shutil.which("chromium-browser"): command = f'chromium-browser --kiosk --app="{url}"'
else: command = f'xdg-open "{url}"'
with open(path,encoding="utf-8") as f: lines=f.readlines()
def bounds(section):
    start=next((i for i,l in enumerate(lines) if l.strip()==f"[{section}]"),None)
    if start is None:return None
    end=next((i for i in range(start+1,len(lines)) if re.match(r"^\s*\[",lines[i])),len(lines))
    return start,end
main=bounds("Main")
if main is None: raise SystemExit("Main menu section not found")
start,end=main
entry_re=re.compile(r"^\s*Entry(\d+)\s*=\s*([^;]*);([^;]*);(.*)$")
url_re=re.compile(r"https?://[^\s\"'<>]+",re.I)
def url_key(value):
    p=urlsplit(value.rstrip("),;"))
    return ((p.hostname or "").lower().removeprefix("www."),(p.path or "/").rstrip("/") or "/",p.query)
target=url_key(url)
kept=[]; system_tile=None; website_added=False
for line in lines[start+1:end]:
    m=entry_re.match(line)
    if not m: kept.append(line); continue
    ident,title,old_icon,cmd=m.groups()
    if re.search(r";\s*:submenu\s+System\s*$",line):
        if system_tile is None: system_tile=f"{title.strip()};{old_icon.strip()};{cmd.strip()}"
        continue
    if re.search(r":fork\s+/usr/share/flex-launcher/scripts/(?:add-website|manage-websites)\.sh",cmd): continue
    found=url_re.search(cmd)
    if found and url_key(found.group(0))==target:
        if not website_added:
            kept.append(f"{name};{icon};{command}"); website_added=True
        continue
    kept.append(f"{title.strip()};{old_icon.strip()};{cmd.strip()}")
if not website_added: kept.append(f"{name};{icon};{command}")
if system_tile is None: system_tile="System;/usr/share/flex-launcher/assets/icons/system.svg;:submenu System"
kept.append(system_tile)
lines[start+1:end]=[f"Entry{i}={v}\n" for i,v in enumerate(kept,1)]
directory=os.path.dirname(path)
fd,tmp=tempfile.mkstemp(prefix=".config.ini.",dir=directory,text=True)
try:
    with os.fdopen(fd,"w",encoding="utf-8") as f:
        f.writelines(lines); f.flush(); os.fsync(f.fileno())
    os.replace(tmp,path)
finally:
    if os.path.exists(tmp): os.unlink(tmp)
PY
zenity --info --title="Website added" --text="Сайт добавлен на главный экран. Повторное добавление того же адреса обновит карточку, а не создаст копию." 2>/dev/null || true
nohup sh -c 'sleep 1; pkill -x flex-launcher 2>/dev/null || true; exec /usr/share/flex-launcher/scripts/start-flex-launcher.sh' >/dev/null 2>&1 &
exit 0
