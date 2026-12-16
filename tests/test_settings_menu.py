#!/usr/bin/env python3
"""Regression checks for the fixed-size TV Settings shelf."""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
config = (root / "config/config.ini.in").read_text(encoding="utf-8")
launcher = (root / "src/launcher.c").read_text(encoding="utf-8")
migration = (root / "scripts/start-flex-launcher.sh").read_text(encoding="utf-8")

match = re.search(r"(?ms)^\[Settings\]\n(.*?)(?=^\[|\Z)", config)
assert match, "Settings section missing from default config"
entries = re.findall(r"^Entry\d+\s*=", match.group(1), re.M)
assert len(entries) <= 12, f"Settings has {len(entries)} entries; TV grid supports 12"
assert 'strcmp(menu->name, "Settings") == 0' in launcher
assert "cursor != NULL && available < buttons" in launcher
assert "card_entry != NULL" in launcher
assert "return 6;" in launcher
assert "const int columns = dashboard ? 6 : 4;" in launcher
assert "current_menu->highlight_position == 5" in launcher
assert r"Entry\d+\s*=\s*Back" in migration
assert "Entry6=Add App;@ICONS_PREFIX@add-app.svg;:fork python3 /usr/share/flex-launcher/scripts/add-linux-app.py" in config
assert '"Entry6=Add App;/usr/share/flex-launcher/assets/icons/add-app.svg;:fork python3 /usr/share/flex-launcher/scripts/add-linux-app.py"' in migration
assert (root / "assets/icons/add-app.svg").is_file()
print("Settings shelf bounds tests passed")
