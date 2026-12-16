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
    assert "[Apps]" in content
    assert content.index("Browser;") > content.index("[Apps]")
    assert module.add_entry(config, found[0]) is False

# Flatpak/Snap directories and XDG Hidden overrides.
with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    user = root / "user"
    system = root / "system"
    flatpak = root / "flatpak"
    snap = root / "snap"
    for directory in (user, system, flatpak, snap):
        directory.mkdir()
    (user / "masked.desktop").write_text(
        "[Desktop Entry]\nType=Application\nName=Masked\nHidden=true\n",
        encoding="utf-8",
    )
    (system / "masked.desktop").write_text(
        "[Desktop Entry]\nType=Application\nName=Should not appear\nExec=masked\n",
        encoding="utf-8",
    )
    (flatpak / "flatpak-app.desktop").write_text(
        "[Desktop Entry]\nType=Application\nName=Flatpak App\nExec=flatpak run app\n",
        encoding="utf-8",
    )
    (snap / "snap-app.desktop").write_text(
        "[Desktop Entry]\nType=Application\nName=Snap App\nExec=snap run app\n",
        encoding="utf-8",
    )
    found = module.discover_apps((user, flatpak, snap, system))
    names = {item["name"] for item in found}
    assert "Flatpak App" in names
    assert "Snap App" in names
    assert "Should not appear" not in names

# Manually selected .desktop shortcuts are converted into launcher entries.
with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    shortcut = root / "Discord.desktop"
    shortcut.write_text(
        "[Desktop Entry]\nType=Application\nName=Discord\nExec=discord\nIcon=discord\n",
        encoding="utf-8",
    )
    app = module.selected_app(str(shortcut))
    assert app["name"] == "Discord"
    assert app["command"].startswith("gio launch ")
    config = root / "config.ini"
    config.write_text("[Apps]\n", encoding="utf-8")
    assert module.add_entry(config, app) is True
    assert "Discord;" in config.read_text(encoding="utf-8")


# AppImages can be selected directly; spaces in paths remain safely quoted.
with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    appimage = root / "Epic Games Launcher.AppImage"
    appimage.write_bytes(b"fake AppImage test fixture")
    appimage.chmod(0o755)
    app = module.selected_app(str(appimage))
    assert app["name"] == "Epic Games Launcher"
    assert app["command"].startswith("'") and "Epic Games Launcher.AppImage" in app["command"]
    config = root / "config.ini"
    config.write_text("[Apps]\n", encoding="utf-8")
    assert module.add_entry(config, app) is True
    assert app["command"] in config.read_text(encoding="utf-8")


# A non-executable AppImage is rejected instead of creating a broken tile.
with tempfile.TemporaryDirectory() as temp:
    appimage = Path(temp) / "not-executable.AppImage"
    appimage.write_bytes(b"fixture")
    try:
        module.selected_app(str(appimage))
    except RuntimeError as exc:
        assert "исполняемым" in str(exc)
    else:
        raise AssertionError("non-executable AppImage should be rejected")

print("Linux app picker tests passed")
