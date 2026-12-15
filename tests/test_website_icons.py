#!/usr/bin/env python3
from pathlib import Path
import importlib.util
import tempfile

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("website_icons", ROOT / "scripts/website-icons.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)

with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    brands = root / "brands"
    brands.mkdir()
    (root / "website.svg").write_text("<svg/>", encoding="utf-8")
    (root / "youtube.svg").write_text("<svg/>", encoding="utf-8")
    (root / "kinopoisk.svg").write_text("<svg/>", encoding="utf-8")
    (root / "chatgpt.svg").write_text("<svg/>", encoding="utf-8")
    (brands / "telegram.svg").write_text("<svg/>", encoding="utf-8")
    (brands / "youtube.svg").write_text("<svg id=brand/>", encoding="utf-8")
    (brands / "openai.svg").write_text("<svg/>", encoding="utf-8")
    (brands / "x.svg").write_text("<svg/>", encoding="utf-8")
    (brands / "kinopoisk.svg").write_text("<svg/>", encoding="utf-8")
    (brands / "vk.svg").write_text("<svg/>", encoding="utf-8")
    module.ROOT = root
    module.BRANDS = brands
    assert module.resolve("https://music.youtube.com", "YouTube Music").parent.name == "brands"
    assert module.resolve("https://chatgpt.com", "ChatGPT").name == "openai.svg"
    assert module.resolve("https://twitter.com", "Twitter").name == "x.svg"
    assert module.resolve("https://web.telegram.org/a", "Telegram A").name == "telegram.svg"
    assert module.resolve("https://webk.telegram.org", "Telegram K").name == "telegram.svg"
    assert module.resolve("https://vk.ru", "VK").name == "vk.svg"
    assert module.resolve("https://m.vk.com", "ВКонтакте").name == "vk.svg"
    assert module.resolve("https://kinopoisk.ru", "Kinopoisk").parent.name == "brands"
    assert module.resolve("https://example.com", "ChatGPT").name == "openai.svg"
    assert module.resolve("https://youtube.com.evil.example", "Unknown").name == "website.svg"
print("Website icon resolver tests passed")
