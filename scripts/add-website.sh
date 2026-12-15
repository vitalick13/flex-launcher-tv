#!/bin/sh
set -eu
SYSTEM_CONFIG="/usr/share/flex-launcher/config.ini"
USER_DIR="${XDG_CONFIG_HOME:-$HOME/.config}/flex-launcher"
USER_CONFIG="$USER_DIR/config.ini"
GENERIC_ICON="/usr/share/flex-launcher/assets/icons/website.svg"
mkdir -p "$USER_DIR"
[ -f "$USER_CONFIG" ] || cp "$SYSTEM_CONFIG" "$USER_CONFIG"
FORM="$(zenity --forms --title="Add website" --text="Сайт появится на главном экране. Для популярных сервисов подберётся логотип." --add-entry="Название сайта" --add-entry="Адрес сайта" --separator="|" 2>/dev/null)" || exit 0
NAME=${FORM%%|*}
URL=${FORM#*|}
[ -n "$NAME" ] && [ -n "$URL" ] || exit 0
case "$URL" in https://*|http://*) ;; *) zenity --error --text="Адрес должен начинаться с http:// или https://" 2>/dev/null || true; exit 1 ;; esac
case "$NAME$URL" in *';'*|*'|'*|*'['*|*']'*|*'"'*|*'\\'*|*'
'*|*"	"*) zenity --error --text="Убери кавычки, табуляцию, ; и скобки." 2>/dev/null || true; exit 1 ;; esac

python3 - "$USER_CONFIG" "$NAME" "$URL" "$USER_DIR" "$GENERIC_ICON" <<'PY'
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from urllib.parse import urlsplit
path, name, url, user_dir, generic_icon = sys.argv[1:]
name, url = name.strip(), url.strip()
host = (urlsplit(url).hostname or "").lower().removeprefix("www.")
# Domain -> Simple Icons slug catalogue; unknown sites use website.svg.
domain_to_slug = {
"youtube.com":"youtube","youtu.be":"youtube","music.youtube.com":"youtubemusic",
"pinterest.com":"pinterest","reddit.com":"reddit","instagram.com":"instagram",
"facebook.com":"facebook","threads.net":"threads","x.com":"x","twitter.com":"x",
"tiktok.com":"tiktok","snapchat.com":"snapchat","telegram.org":"telegram","t.me":"telegram",
"whatsapp.com":"whatsapp","discord.com":"discord","discord.gg":"discord","twitch.tv":"twitch",
"vk.com":"vk","ok.ru":"ok","linkedin.com":"linkedin","mastodon.social":"mastodon",
"bsky.app":"bluesky","tumblr.com":"tumblr","gmail.com":"gmail","mail.google.com":"gmail",
"outlook.com":"microsoftoutlook","outlook.live.com":"microsoftoutlook","proton.me":"protonmail",
"protonmail.com":"protonmail","mail.ru":"maildotru","yandex.ru":"yandex","yandex.com":"yandex",
"music.yandex.ru":"yandexmusic","drive.google.com":"googledrive","docs.google.com":"googledocs",
"photos.google.com":"googlephotos","maps.google.com":"googlemaps","play.google.com":"googleplay",
"calendar.google.com":"googlecalendar","meet.google.com":"googlemeet","netflix.com":"netflix",
"primevideo.com":"primevideo","disneyplus.com":"disneyplus","max.com":"max","hbomax.com":"max",
"crunchyroll.com":"crunchyroll","spotify.com":"spotify","open.spotify.com":"spotify",
"soundcloud.com":"soundcloud","deezer.com":"deezer","tidal.com":"tidal",
"music.apple.com":"applemusic","bandcamp.com":"bandcamp","audible.com":"audible",
"goodreads.com":"goodreads","steamcommunity.com":"steam","steampowered.com":"steam",
"store.steampowered.com":"steam","epicgames.com":"epicgames","roblox.com":"roblox",
"minecraft.net":"minecraft","playstation.com":"playstation","xbox.com":"xbox",
"nintendo.com":"nintendo","gog.com":"gogdotcom","itch.io":"itchdotio","ea.com":"ea",
"ubisoft.com":"ubisoft","github.com":"github","gitlab.com":"gitlab","bitbucket.org":"bitbucket",
"stackoverflow.com":"stackoverflow","stackexchange.com":"stackexchange","wikipedia.org":"wikipedia",
"medium.com":"medium","dev.to":"devdotto","wordpress.com":"wordpress","blogger.com":"blogger",
"notion.so":"notion","figma.com":"figma","canva.com":"canva","behance.net":"behance",
"dribbble.com":"dribbble","adobe.com":"adobe","blender.org":"blender","unity.com":"unity",
"unrealengine.com":"unrealengine","zoom.us":"zoom","slack.com":"slack",
"teams.microsoft.com":"microsoftteams","dropbox.com":"dropbox",
"onedrive.live.com":"microsoftonedrive","icloud.com":"icloud","coursera.org":"coursera",
"udemy.com":"udemy","duolingo.com":"duolingo","khanacademy.org":"khanacademy",
"amazon.com":"amazon","ebay.com":"ebay","aliexpress.com":"aliexpress","ozon.ru":"ozon",
"wildberries.ru":"wildberries","avito.ru":"avito","yahoo.com":"yahoo",
"booking.com":"bookingdotcom","airbnb.com":"airbnb","tripadvisor.com":"tripadvisor"
}
slug = next((v for d,v in sorted(domain_to_slug.items(), key=lambda item: len(item[0]), reverse=True) if host == d or host.endswith("." + d)), None)
icon = generic_icon
if slug:
    icon_dir = Path(user_dir) / "icons" / "brands"
    icon_dir.mkdir(parents=True, exist_ok=True)
    icon_file = icon_dir / (slug + ".svg")
    if not icon_file.exists():
        tmp = Path(str(icon_file) + ".tmp")
        try:
            result = subprocess.run(["curl","-fsSL","--max-time","6",
                "https://cdn.simpleicons.org/" + slug,"-o",str(tmp)],
                stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,timeout=8)
            if result.returncode == 0 and tmp.is_file() and "<svg" in tmp.read_text(encoding="utf-8")[:500]:
                os.replace(tmp, icon_file)
            else: tmp.unlink(missing_ok=True)
        except (OSError, subprocess.TimeoutExpired): tmp.unlink(missing_ok=True)
    if icon_file.is_file(): icon = str(icon_file)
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
