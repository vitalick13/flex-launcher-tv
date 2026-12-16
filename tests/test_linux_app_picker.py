#!/usr/bin/env python3
from pathlib import Path
import importlib.util
import tempfile

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("add_linux_app", ROOT / "scripts/add-linux-app.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)

with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    apps = root / "apps"
    apps.mkdir()
    (apps / "browser.desktop").write_text(
        "[Desktop Entry]\nType=Application\nName=Browser\nExec=browser %U\nIcon=browser\n",
        encoding="utf-8",
    )
    (apps / "hidden.desktop").write_text(
        "[Desktop Entry]\nType=Application\nName=Hidden\nNoDisplay=true\nExec=hidden\n",
        encoding="utf-8",
    )
    found = module.discover_apps((apps,))
    assert [item["id"] for item in found] == ["browser"]

    config = root / "config.ini"
    config.write_text(
        "[Main]\nEntry1=YouTube;/icons/youtube.svg;chromium --kiosk https://youtube.com\n\n[Apps]\nEntry1=Telegram;/icons/telegram.svg;chromium --kiosk https://web.telegram.org\n",
        encoding="utf-8",
    )
    assert module.add_entry(config, found[0]) is True
    content = config.read_text(encoding="utf-8")
    assert "Browser;" in content
    assert "gio launch" in content
    assert "[Apps]" in content\n    assert content.index("Browser;") > content.index("[Apps]")
    assert module.add_entry(config, found[0]) is False
print("Linux app picker tests passed")
