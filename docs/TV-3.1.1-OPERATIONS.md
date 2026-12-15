# Flex Launcher TV 3.1.1

## Offline website icons

The Debian package contains 600 brand SVG icons built from the pinned Simple Icons 16.41.0 package. The artwork is distributed under CC0-1.0; brand names and marks remain trademarks of their respective owners. The pack is installed under:

`/usr/share/flex-launcher/assets/icons/brands/`

Website tiles resolve icons locally. No CDN access is required at runtime. Matching uses the normalized URL hostname (exact domain or a true subdomain suffix), then a title alias as fallback. Examples include YouTube and YouTube Music → YouTube, Telegram web/K/A → Telegram, and vk.com/vk.ru → VK. Kinopoisk and the built-in launcher services reuse their existing local SVG artwork. Unknown sites use the generic website icon.

Editing a website recalculates its icon; adding the same domain in a different URL path still uses the same brand mark.

## Display settings

On X11/XFCE, a confirmed resolution change updates the matching XFCE display-profile `Resolution` property before applying RandR. The 15-second rollback restores both the saved profile and the RandR mode if the new mode is rejected or the confirmation dialog times out. SDL window-size events recalculate menu geometry, the clock/date positioning, and the vignette so the interface follows the new resolution.

System dialogs temporarily set XFCE panel autohide to Always Hide and restore each panel's previous setting when the dialog closes. This applies to network, Bluetooth, audio, display, and update dialogs.

## Updates

The updater expects the latest GitHub Release to contain both:

- `flex-launcher_<version>_amd64.deb`
- `SHA256SUMS`

The updater validates the release version, downloads both assets, checks the package's SHA-256, then requests authorization through PolicyKit and installs using APT. It never trusts a package without a matching checksum.
