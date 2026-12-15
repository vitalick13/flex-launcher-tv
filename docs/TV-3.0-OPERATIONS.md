# Flex TV 3.1 operations

## Supported build

The TV fork is built and tested as a Debian 13 amd64 package. Windows and Raspberry Pi CI targets are intentionally disabled.

## Dashboard and Apps navigation

The Dashboard keeps the clock/date, weather and remote PIN in the status area, with four app tiles along the bottom and a direct Settings tile. Press **Right** from the Dashboard to open the separate Apps catalogue; press **Left** from its first item to return. The catalogue uses a four-column grid and moves between pages with Left/Right. Weather, clock/date and remote PIN are not drawn over the catalogue.

The four Dashboard app slots are refreshed from actual launches. Recent titles are stored in:

`~/.config/flex-launcher/recent-apps.txt`

The list survives launcher and machine restarts. On first run, the default order is YouTube, Kinopoisk, Spotify and ChatGPT. User-installed app entries remain in Apps.

## AirPlay

The Debian package contains the upstream UxPlay 1.73.7 binary built from the pinned upstream commit `df67c21` with `NO_MARCH_NATIVE=ON`, so the executable does not depend on the CI runner's CPU instruction set. The corresponding source archive, including the upstream license, is installed under:

`/usr/share/doc/flex-launcher/uxplay-1.73.7-source.tar.gz`

The **Settings → AirPlay** action starts or stops UxPlay on demand. It is not a permanent daemon. UxPlay advertises the receiver as **Flex Launcher**, opens a fullscreen X11 window when mirroring starts, and uses GStreamer's default audio sink. The package supplies the PulseAudio GStreamer sink so PipeWire-Pulse and PulseAudio sessions can route iPhone audio to the current system output.

Both devices must be on the same local network. Avahi provides DNS-SD/mDNS discovery. Do not expose AirPlay ports to the public Internet. Protected streaming apps may restrict mirroring.

## Updates

The **Settings** screen groups Quick Settings, Recent Apps, Show desktop, AirPlay and maintenance actions on one page. It also contains two update actions:

1. **Check updates** queries the repository's latest GitHub Release and compares its semantic version with the installed `version.txt`.
2. **Download updates** downloads the amd64 Debian package and `SHA256SUMS`, verifies SHA-256, asks for administrator authorization through PolicyKit, installs with apt, then relaunches the launcher.

The updater accepts release assets only from this repository and refuses a missing or mismatched checksum. It does not store the administrator password. A GitHub Release must be published with the Debian package and `SHA256SUMS` before the updater can discover it.

## Phone remote

The remote is designed for one phone viewport without page scrolling. It provides window close, context-sensitive Back, launcher activation, a large touchpad, horizontal navigation, text input and Enter. Back sends Backspace while the launcher is active and Escape in other applications.

## Desktop

The **Settings → Show desktop** action uses the X11 window manager's EWMH show-desktop command. The phone remote's **Launcher** action can bring the launcher back to the foreground.
