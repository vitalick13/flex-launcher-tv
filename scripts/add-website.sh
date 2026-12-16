#!/usr/bin/env python3
"""Add a website or a desktop application to Flex Launcher."""
import configparser, os, re, shlex, shutil, subprocess, sys, tempfile
from pathlib import Path
from urllib.parse import urlsplit

CONFIG = Path(os.environ.get("XDG_CONFIG_HOME", str(Path.home()/".config"))) / "flex-launcher/config.ini"
SYSTEM = Path("/usr/share/flex-launcher/config.ini")
ICONS = Path("/usr/share/flex-launcher/assets/icons")
URL_RE = re.compile(r"""https?://[^\s\"'<>]+""", re.I)

def ui(args, data=None):
    p = subprocess.run(["zenity", *args], input=data, text=True, capture_output=True)
    return p.stdout.rstrip("\r\n") if p.returncode == 0 else None

def normalize_url(raw):
    raw = raw.strip()
    if raw.startswith("//"): raw = "https:" + raw
    elif "://" not in raw: raw = "https://" + raw
    p = urlsplit(raw)
    if p.scheme.lower() not in ("http", "https") or not p.hostname:
        raise ValueError("Некорректный адрес. Пример: youtube.com")
    if any(c in raw for c in ";|[]\"\\\r\n\t"):
        raise ValueError("Адрес содержит недопустимые символы (;, кавычки или перенос строки).")
    return raw

def bounds(lines, section):
    a = next((i for i,x in enumerate(lines) if x.strip() == f"[{section}]"), None)
    if a is None: return None
    b = next((i for i in range(a+1,len(lines)) if re.match(r"^\s*\[",lines[i])),len(lines))
    return a,b

def apps():
    result = {}
    for root in (Path.home()/".local/share/applications", Path.home()/".local/share/flatpak/exports/share/applications",
                 Path("/var/lib/flatpak/exports/share/applications"), Path("/var/lib/snapd/desktop/applications"),
                 Path("/usr/local/share/applications"), Path("/usr/share/applications")):
        if not root.is_dir(): continue
        for f in root.rglob("*.desktop"):
            try:
                cp = configparser.ConfigParser(interpolation=None, strict=False)
                cp.optionxform = str
                cp.read(f, encoding="utf-8")
                d = cp["Desktop Entry"]
                if d.get("Type","Application") != "Application" or d.getboolean("NoDisplay",fallback=False) or d.getboolean("Hidden",fallback=False) or d.getboolean("Terminal",fallback=False): continue
                name = d.get("Name","").strip()
                if name and d.get("Exec","").strip(): result.setdefault(f.name,(name,str(f)))
            except (OSError,KeyError,ValueError,configparser.Error): pass
    return sorted(result.values(), key=lambda x:x[0].casefold())

def save(kind, name, target):
    CONFIG.parent.mkdir(parents=True,exist_ok=True)
    if not CONFIG.exists():
        if not SYSTEM.exists(): raise RuntimeError("Не найден системный config.ini")
        shutil.copy2(SYSTEM,CONFIG)
    lines = CONFIG.read_text(encoding="utf-8").splitlines(keepends=True)
    b = bounds(lines,"Main")
    if not b: raise RuntimeError("В config.ini не найден раздел [Main]")
    a,z = b
    entries=[]; system=None
    for line in lines[a+1:z]:
        m=re.match(r"^\s*Entry\d+\s*=\s*([^;]*);([^;]*);(.*)$",line)
        if not m: continue
        title,icon,cmd=(x.strip() for x in m.groups())
        if re.search(r";\s*:submenu\s+System\s*$",line):
            if system is None: system=f"{title};{icon};{cmd}"
            continue
        if kind=="website":
            found=URL_RE.search(cmd)
            if found and title.casefold() not in {"youtube","kinopoisk","spotify","chatgpt","telegram"} and found.group(0).rstrip("/") == target.rstrip("/"): continue
        elif cmd==target: continue
        entries.append(f"{title};{icon};{cmd}")
    if kind=="website":
        command=f"/usr/share/flex-launcher/scripts/open-website.sh {shlex.quote(target)}"
        icon=ICONS/"website.svg"
    else:
        command=f"/usr/share/flex-launcher/scripts/launch-desktop-app.sh {shlex.quote(target)}"
        icon=ICONS/"linux-app.svg"
    entries.append(f"{name};{icon};{command}")
    entries.append(system or f"System;{ICONS/'system.svg'};:submenu System")
    lines[a+1:z]=[f"Entry{i}={v}\n" for i,v in enumerate(entries,1)]
    fd,tmp=tempfile.mkstemp(prefix=".config.ini.",dir=CONFIG.parent,text=True)
    try:
        with os.fdopen(fd,"w",encoding="utf-8") as f:
            f.writelines(lines); f.flush(); os.fsync(f.fileno())
        os.replace(tmp,CONFIG)
    finally:
        if os.path.exists(tmp): os.unlink(tmp)

def restart():
    subprocess.Popen(["sh","-c","sleep 1; pkill -x flex-launcher 2>/dev/null || true; exec /usr/share/flex-launcher/scripts/start-flex-launcher.sh"],
        stdin=subprocess.DEVNULL,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,start_new_session=True)

def main():
    mode=ui(["--list","--radiolist","--title=Добавить карточку","--text=Что добавить на главный экран?",
        "--column=","--column=Тип","TRUE","Сайт","FALSE","Приложение Linux","--hide-header","--print-column=2","--width=520","--height=240"])
    if mode is None: return
    if mode=="Сайт":
        form=ui(["--forms","--title=Добавить сайт","--text=Протокол http:// или https:// добавится автоматически.",
            "--add-entry=Название карточки","--add-entry=Адрес сайта (например youtube.com)","--separator=|","--width=560","--height=220"])
        if form is None: return
        parts=form.split("|",1)
        if len(parts)!=2 or not parts[0].strip(): raise ValueError("Заполни название и адрес сайта.")
        name,url=parts[0].strip(),normalize_url(parts[1])
        if any(c in name for c in ";|[]\"\\\r\n\t"): raise ValueError("Недопустимые символы в названии.")
        save("website",name,url)
        msg=f"Добавлен сайт: {name}"
    else:
        items=apps()
        if not items: raise RuntimeError("Не найдены установленные приложения Linux.")
        data="".join(f"{n.replace(chr(9),' ')}\t{p}\n" for n,p in items)
        selected=ui(["--list","--title=Добавить приложение Linux","--text=Выбери установленное приложение.",
            "--column=Приложение","--column=Desktop file","--hide-column=2","--print-column=2","--separator=|","--width=900","--height=650"],data)
        if not selected: return
        path=selected.splitlines()[0].split("|",1)[0].strip()
        item=next((x for x in items if x[1]==path),None)
        if not item: raise RuntimeError("Не удалось определить приложение.")
        save("application",item[0],item[1])
        msg=f"Добавлено приложение: {item[0]}"
    ui(["--info","--title=Flex Launcher",f"--text={msg}"])
    restart()

if __name__=="__main__":
    try: main()
    except Exception as e:
        try: ui(["--error","--title=Flex Launcher",f"--text={e}"])
        except Exception: print(e,file=sys.stderr)
        sys.exit(1)
