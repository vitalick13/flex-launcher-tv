#!/usr/bin/env python3
import importlib.util
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("update_manager", ROOT / "scripts/update-manager.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)

def release(tag, version):
    package = f"flex-launcher_{version}_amd64.deb"
    base = f"https://github.com/{module.REPOSITORY}/releases/download/{tag}/"
    return {
        "tag_name": tag,
        "draft": False,
        "prerelease": False,
        "assets": [
            {"name": package, "browser_download_url": base + package, "size": 1234},
            {"name": "SHA256SUMS", "browser_download_url": base + "SHA256SUMS", "size": 64},
        ],
    }

module.request_json = lambda _url: [
    release("tv-v2.2.17", "2.2.17"),
    release("tv-v3.2.3", "3.2.3"),
    release("tv-v3.2.4", "3.2.4"),
]
selected = module.latest_release()
assert selected["tag"] == "tv-v3.2.4"
assert selected["version"] == "3.2.4"
assert selected["package_name"] == "flex-launcher_3.2.4_amd64.deb"
print("3.x release channel tests passed")
