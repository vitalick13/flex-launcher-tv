#!/bin/sh
set -eu
# Avoid stale per-session Fontconfig overrides breaking SDL_ttf.
unset FONTCONFIG_FILE FONTCONFIG_PATH || true
USER_CONFIG="${XDG_CONFIG_HOME:-$HOME/.config}/flex-launcher/config.ini"
mkdir -p "$(dirname "$USER_CONFIG")"
if [ ! -f "$USER_CONFIG" ]; then cp /usr/share/flex-launcher/config.ini "$USER_CONFIG"; fi
REMOTE_STARTER="/usr/share/flex-launcher/scripts/start-remote-control.sh"
if [ -x "$REMOTE_STARTER" ]; then
    "$REMOTE_STARTER" >/dev/null 2>&1 || true
fi
if [ -f "$USER_CONFIG" ]; then
    # Migrate existing configs: keep management actions inside System.
    python3 - "$USER_CONFIG" <<'PY'
import re, sys
path = sys.argv[1]
with open(path, encoding="utf-8") as f:
    lines = f.readlines()

def bounds(section):
    try:
        start = next(i for i, line in enumerate(lines) if line.strip() == f"[{section}]")
    except StopIteration:
        return None
    end = next((i for i in range(start + 1, len(lines)) if re.match(r"^\s*\[", lines[i])), len(lines))
    return start, end

main = bounds("Main")
system = bounds("System")
if main and system:
    ms, me = main
    ss, se = system
    main_entries = lines[ms+1:me]
    system_entries = lines[ss+1:se]

    # Remove old home-screen management tiles and transfer them into System.
    moved = []
    kept = []
    for line in main_entries:
        if re.match(r"\s*Entry\d+\s*=.*;\s*(?::wallpaper|:fork /usr/share/flex-launcher/scripts/(?:add-website|manage-websites)\.sh)", line, re.I):
            moved.append(line.split("=", 1)[1].strip())
        else:
            kept.append(line)

    desired = [
        ("Wallpaper", ":wallpaper"),
        ("Add Website", ":fork /usr/share/flex-launcher/scripts/add-website.sh"),
        ("Manage Websites", ":fork /usr/share/flex-launcher/scripts/manage-websites.sh"),
    ]
    for label, command in desired:
        if not any(command in line for line in system_entries + moved):
            moved.append(f"{label};/usr/share/flex-launcher/assets/icons/system.png;{command}")

    # Rebuild main menu in order, always keeping System as its final tile.
    system_tile = next((line.split("=",1)[1].strip() for line in kept if re.search(r";\s*:submenu\s+System\s*$", line)), None)
    kept = [line for line in kept if not re.search(r";\s*:submenu\s+System\s*$", line)]
    if system_tile is None:
        system_tile = "System;/usr/share/flex-launcher/assets/icons/system.svg;:submenu System"
    rebuilt = [f"Entry{i}={line.split('=',1)[1].strip()}\n" for i,line in enumerate(kept,1)]
    if system_tile:
        rebuilt.append(f"Entry{len(rebuilt)+1}={system_tile}\n")
    lines[ms+1:me] = rebuilt

    # Remove the old duplicate Wallpaper shortcut from Settings.
    settings = bounds("Settings")
    if settings:
        st, en = settings
        lines[st+1:en] = [line for line in lines[st+1:en] if ":wallpaper" not in line]

    # Transfer legacy management entries from Main into System first.
    # The previous migration detected these entries but accidentally discarded
    # the collected values instead of inserting them into the System section.
    system = bounds("System")
    ss, se = system
    system_entries = lines[ss+1:se]
    for value in moved:
        if not any(command in value for _, command in desired):
            continue
        if not any(value in line for line in system_entries):
            system_entries.append(f"Entry{len(system_entries)+1}={value}\n")

    # Keep one copy of each management action in System. Old versions could
    # leave several identical Add/Manage Website entries after repeated migrations.
    filtered_system = []
    seen_actions = set()
    for line in system_entries:
        action = next((command for _, command in desired if command in line), None)
        if action is not None:
            if action in seen_actions:
                continue
            seen_actions.add(action)
        filtered_system.append(line)
    system_entries = filtered_system

    # Ensure all three management actions exist, preserving unrelated System entries.
    for label, command in desired:
        if command not in seen_actions:
            system_entries.append(f"Entry{len(system_entries)+1}={label};/usr/share/flex-launcher/assets/icons/system.svg;{command}\n")
    # Renumber only actual menu entries. Keep blank lines and comments intact:
    # older user configs may contain section notes or non-Entry directives.
    normalized = []
    entry_number = 1
    for line in system_entries:
        if re.match(r"^\s*Entry\d+\s*=", line):
            value = line.split("=", 1)[1].strip()
            normalized.append(f"Entry{entry_number}={value}\n")
            entry_number += 1
        else:
            normalized.append(line)
    lines[ss+1:se] = normalized

    # Refresh action icons in existing per-user configs without overwriting
    # custom icons for unrelated entries or websites.
    icon_root = "/usr/share/flex-launcher/assets/icons/"
    icon_by_title = {
        "wallpaper": "wallpaper.svg",
        "add website": "add-website.svg",
        "manage websites": "manage-websites.svg",
        "settings": "settings.svg",
        "shutdown": "power.svg",
        "back": "back.svg",
        "system": "system.svg",
        "show desktop": "desktop.svg",
        "restart": "restart.svg",
        "sleep": "sleep.svg",
        "pinterest": "pinterest.svg",
        "airplay": "airplay.svg",
    }
    for section_name in ("Main", "System", "Settings"):
        section = bounds(section_name)
        if not section:
            continue
        begin, finish = section
        for index in range(begin + 1, finish):
            match = re.match(r"^(\s*Entry\d+\s*=\s*)([^;]+);([^;]*);(.*)$", lines[index])
            if not match:
                continue
            prefix, title, old_icon, command = match.groups()
            title_key = title.strip().lower()
            icon_name = icon_by_title.get(title_key)
            if "--app=" in command:
                icon_name = "pinterest.svg" if title_key == "pinterest" else (
                    "website.svg" if old_icon.endswith("system.png") or old_icon.endswith("pinterest.svg") else None
                )
            if icon_name:
                lines[index] = f"{prefix}{title};{icon_root}{icon_name};{command.rstrip()}\n"

    # Migrate only the previous fork defaults to the Material 3 palette.
    # User-customized values are deliberately left untouched.
    theme_updates = {
        "Background": {
            "Color": ("#0B111E", "#08090D"),
            "OverlayColor": ("#120814", "#08090D"),
        },
        "Layout": {"VCenter": ("78%", "74%"), "MaxButtons": ("6", "12")},
        "Titles": {
            "Color": ("#FFF2F7", "#E6E0E9"),
            "Shadows": ("true", "false"),
            "Font": ("OpenSans-Regular.ttf", "Inter-Regular.ttf"),
        },
        "Clock": {
            "FontColor": ("#FFE8F1", "#E6E0E9"),
            "Shadows": ("true", "false"),
            "Font": ("SourceSansPro-Regular.ttf", "Inter-Regular.ttf"),
        },
        "Highlight": {
            "FillColor": ("#B83D78", "#0A84FF"),
            "FillOpacity": ("32%", "22%"),
            "OutlineColor": ("#E88CB7", "#0A84FF"),
        },
    }
    for section_name, settings in theme_updates.items():
        section = bounds(section_name)
        if not section:
            continue
        begin, finish = section
        for index in range(begin + 1, finish):
            for key, (old_value, new_value) in settings.items():
                match = re.match(r"^(\s*" + re.escape(key) + r"\s*=\s*)(.*?)(\s+#.*)?$", lines[index])
                if match:
                    current_value = match.group(2).strip()
                    exact_match = current_value.lower() == old_value.lower()
                    font_match = key == "Font" and current_value.lower().endswith(old_value.lower())
                    if exact_match or font_match:
                        replacement = new_value
                        if font_match:
                            replacement = current_value[:-len(old_value)] + new_value
                        lines[index] = match.group(1) + replacement + (match.group(3) or "") + "\n"



    # Migrate the immediately previous Material 3 defaults as well.
    # Customized values outside these exact old defaults are left untouched.
    previous_palette = {
        "Background": {
            "Color": ("#141218", "#08090D"),
            "OverlayColor": ("#141218", "#08090D"),
        },
        "Highlight": {
            "FillColor": ("#D0BCFF", "#0A84FF"),
            "OutlineColor": ("#D0BCFF", "#0A84FF"),
        },
    }
    for section_name, settings in previous_palette.items():
        section = bounds(section_name)
        if not section:
            continue
        begin, finish = section
        for index in range(begin + 1, finish):
            for key, (old_value, new_value) in settings.items():
                match = re.match(r"^(\s*" + re.escape(key) + r"\s*=\s*)(.*?)(\s+#.*)?$", lines[index])
                if match and match.group(2).strip().lower() == old_value.lower():
                    lines[index] = match.group(1) + new_value + (match.group(3) or "") + "\n"

    # Add the AirPlay receiver tile to existing per-user Home menus.
    main = bounds("Main")
    if main:
        ms, me = main
        main_lines = lines[ms+1:me]
        airplay_command = ":fork python3 /usr/share/flex-launcher/scripts/airplay-control.py toggle"
        if not any(airplay_command in line for line in main_lines):
            system_index = next((i for i, line in enumerate(main_lines)
                                 if re.search(r";\s*:submenu\s+System\s*$", line)), len(main_lines))
            main_lines.insert(system_index, f"Entry{len(main_lines)+1}=AirPlay;/usr/share/flex-launcher/assets/icons/airplay.svg;{airplay_command}\n")
        normalized = []
        number = 1
        for line in main_lines:
            if re.match(r"^\s*Entry\d+\s*=", line):
                normalized.append(f"Entry{number}={line.split('=',1)[1].strip()}\n")
                number += 1
            else:
                normalized.append(line)
        lines[ms+1:me] = normalized

    # Keep website and wallpaper management in Settings, not on the home screen
    # or duplicated in System. Preserve unrelated custom entries.
    system = bounds("System")
    settings = bounds("Settings")
    settings_actions = [
        ("Wallpaper", ":wallpaper"),
        ("Add Website", ":fork /usr/share/flex-launcher/scripts/add-website.sh"),
        ("Manage Websites", ":fork /usr/share/flex-launcher/scripts/manage-websites.sh"),
        ("Weather location", ":fork /usr/share/flex-launcher/scripts/set-weather-location.sh"),
        ("Check updates", ":fork python3 /usr/share/flex-launcher/scripts/update-manager.py check"),
        ("Download updates", ":fork python3 /usr/share/flex-launcher/scripts/update-manager.py download"),
    ]
    if system and settings:
        ss, se = system
        system_lines = [line for line in lines[ss+1:se]
                        if not any(command in line for _, command in settings_actions)]
        lines[ss+1:se] = system_lines
        settings = bounds("Settings")
        st, en = settings
        settings_lines = lines[st+1:en]
        for label, command in settings_actions:
            if not any(command in line for line in settings_lines):
                settings_lines.append(f"Entry{len(settings_lines)+1}={label};/usr/share/flex-launcher/assets/icons/settings.svg;{command}\n")
        normalized = []
        number = 1
        for line in settings_lines:
            if re.match(r"^\s*Entry\d+\s*=", line):
                normalized.append(f"Entry{number}={line.split('=',1)[1].strip()}\n")
                number += 1
            else:
                normalized.append(line)
        lines[st+1:en] = normalized

    # Expand the Settings Center into native SDL menu categories backed by
    # the lightweight system helper. Replace only the old generic entry.
    settings = bounds("Settings")
    if settings:
        st, en = settings
        settings_lines = [
            line for line in lines[st+1:en]
            if "system-settings.py" not in line
        ]
        categories = [
            ("Network & Wi-Fi", "network"),
            ("Bluetooth", "bluetooth"),
            ("Audio", "audio"),
            ("Display", "display"),
        ]
        for label, page in categories:
            command = f":fork python3 /usr/share/flex-launcher/scripts/system-settings.py {page}"
            if not any(command in line for line in settings_lines):
                settings_lines.append(
                    f"Entry{len(settings_lines)+1}={label};/usr/share/flex-launcher/assets/icons/settings.svg;{command}\n"
                )
        normalized = []
        number = 1
        for line in settings_lines:
            if re.match(r"^\s*Entry\d+\s*=", line):
                normalized.append(f"Entry{number}={line.split('=',1)[1].strip()}\n")
                number += 1
            else:
                normalized.append(line)
        lines[st+1:en] = normalized

    # Add Quick Settings to the System menu without disturbing custom actions.
    system = bounds("System")
    if system:
        ss, se = system
        system_lines = lines[ss+1:se]
        quick_action = ":fork python3 /usr/share/flex-launcher/scripts/system-settings.py quick"
        recent_action = ":fork python3 /usr/share/flex-launcher/scripts/recent-apps.py"
        additions = [
            ("Quick Settings", quick_action),
            ("Recent Apps", recent_action),
            ("Show desktop", ":desktop"),
        ]
        for label, command in additions:
            if not any(command in line for line in system_lines):
                system_lines.append(
                    f"Entry{len(system_lines)+1}={label};/usr/share/flex-launcher/assets/icons/settings.svg;{command}\n"
                )
        normalized = []
        number = 1
        for line in system_lines:
            if re.match(r"^\s*Entry\d+\s*=", line):
                normalized.append(f"Entry{number}={line.split('=',1)[1].strip()}\n")
                number += 1
            else:
                normalized.append(line)
        lines[ss+1:se] = normalized


    # TV 3.1: split the Dashboard from the Apps catalogue and promote
    # AirPlay/Quick Settings to system features. Preserve user-defined apps.
    def section_bounds(name):
        try:
            begin = next(i for i, line in enumerate(lines) if line.strip() == f"[{name}]")
        except StopIteration:
            return None
        finish = next((i for i in range(begin + 1, len(lines))
                       if re.match(r"^\s*\[", lines[i])), len(lines))
        return begin, finish

    def read_entries(name):
        bounds_ = section_bounds(name)
        if not bounds_:
            return []
        begin, finish = bounds_
        return [line.rstrip("\n") for line in lines[begin+1:finish]
                if re.match(r"^\s*Entry\d+\s*=", line)]

    def write_entries(name, entries):
        bounds_ = section_bounds(name)
        normalized = []
        number = 1
        for line in entries:
            if re.match(r"^\s*Entry\d+\s*=", line):
                value = line.split("=", 1)[1].strip()
                normalized.append(f"Entry{number}={value}\n")
                number += 1
        if bounds_:
            begin, finish = bounds_
            non_entries = [line for line in lines[begin+1:finish]
                           if not re.match(r"^\s*Entry\d+\s*=", line)]
            lines[begin+1:finish] = normalized + non_entries
        else:
            if lines and lines[-1].strip():
                lines.append("\n")
            lines.extend([f"[{name}]\n"] + normalized)

    main_entries = read_entries("Main")
    apps_entries = read_entries("Apps")
    settings_entries = read_entries("Settings")
    system_entries = read_entries("System")
    all_app_entries = []
    for line in apps_entries + main_entries:
        value = line.split("=", 1)[1].strip()
        fields = value.split(";", 2)
        if len(fields) == 3 and not fields[2].startswith(":"):
            if not any(existing.split("=", 1)[1].split(";", 2)[2] == fields[2]
                       for existing in all_app_entries):
                all_app_entries.append(line)

    # Keep the original four starter apps as first-run defaults; future
    # recency tracking will reorder these without resetting user choices.
    preferred = ["YouTube", "Kinopoisk", "Spotify", "ChatGPT"]
    def app_title(line):
        return line.split("=", 1)[1].split(";", 1)[0].strip()
    all_app_entries.sort(key=lambda line: (
        preferred.index(app_title(line)) if app_title(line) in preferred else len(preferred),
        app_title(line).lower()
    ))
    dashboard_apps = all_app_entries[:4]
    dashboard = dashboard_apps + [
        "Entry5=Settings;/usr/share/flex-launcher/assets/icons/settings.svg;:submenu Settings",
        "Entry6=Add App;/usr/share/flex-launcher/assets/icons/add-app.svg;:fork python3 /usr/share/flex-launcher/scripts/add-linux-app.py",
    ]
    write_entries("Main", dashboard)
    write_entries("Apps", all_app_entries)

    # Settings is the single home for system controls and maintenance.
    remove_commands = (
        "system-settings.py network", "system-settings.py bluetooth",
        "system-settings.py audio", "system-settings.py display",
        "system-settings.py quick", "recent-apps.py", ":desktop",
        "airplay-control.py toggle"
    )
    settings_entries = [line for line in settings_entries
                        if not any(token in line for token in remove_commands)
                        and not re.match(r"^\s*Entry\d+\s*=\s*Back\s*;", line, re.I)
                        and not re.search(r";\s*:back\s*$", line, re.I)]
    settings_actions = [
        ("Quick Settings", "/usr/share/flex-launcher/assets/icons/settings.svg",
         ":fork python3 /usr/share/flex-launcher/scripts/system-settings.py quick"),
        ("Recent Apps", "/usr/share/flex-launcher/assets/icons/settings.svg",
         ":fork python3 /usr/share/flex-launcher/scripts/recent-apps.py"),
        ("Show desktop", "/usr/share/flex-launcher/assets/icons/desktop.svg", ":desktop"),
        ("AirPlay", "/usr/share/flex-launcher/assets/icons/airplay.svg",
         ":fork python3 /usr/share/flex-launcher/scripts/airplay-control.py toggle"),
        ("Power", "/usr/share/flex-launcher/assets/icons/power.svg", ":submenu System"),
        ("Add Linux app", "/usr/share/flex-launcher/assets/icons/settings.svg",
         ":fork python3 /usr/share/flex-launcher/scripts/add-linux-app.py"),
    ]
    for label, icon, command in settings_actions:
        if not any(command in line for line in settings_entries):
            settings_entries.append(f"Entry{len(settings_entries)+1}={label};{icon};{command}")
    write_entries("Settings", settings_entries)

    # The System submenu remains limited to power actions; Settings is
    # reachable directly from the Dashboard.
    system_entries = [line for line in system_entries
                      if not any(token in line for token in
                                 ("Quick Settings", "Recent Apps", "Show desktop",
                                  ":submenu Settings", "airplay-control.py"))]
    write_entries("System", system_entries)

    # Remove the former standalone AirPlay tile and obsolete Apps shortcut
    # from any migrated custom menu.
    main = section_bounds("Main")
    if main:
        begin, finish = main
        lines[begin+1:finish] = [
            line for line in lines[begin+1:finish]
            if "airplay-control.py" not in line and not re.search(r";\s*:submenu Apps\s*$", line)
        ]

    with open(path, "w", encoding="utf-8") as f:
        f.writelines(lines)
PY
    python3 /usr/share/flex-launcher/scripts/refresh-website-icons.py "$USER_CONFIG"
    exec /usr/bin/flex-launcher -c "$USER_CONFIG"
fi
exec /usr/bin/flex-launcher -c /usr/share/flex-launcher/config.ini
