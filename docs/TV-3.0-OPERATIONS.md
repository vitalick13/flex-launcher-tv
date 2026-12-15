# Flex TV 3.0 operations

## Supported build

The TV fork is built and tested as a Debian 13 amd64 package. Windows and Raspberry Pi CI targets are intentionally disabled.

## AirPlay

The Debian package contains the upstream UxPlay 1.73.7 binary built from the pinned upstream commit `df67c21` with `NO_MARCH_NATIVE=ON`, so the executable does not depend on the CI runner's CPU instruction set. The corresponding source archive, including the upstream license, is installed under:

`/usr/share/doc/flex-launcher/uxplay-1.73.7-source.tar.gz`

The Home tile starts or stops UxPlay on demand. It is not a permanent daemon. UxPlay advertises the receiver as **Flex Launcher**, opens a fullscreen X11 window when mirroring starts, and uses GStreamer's default audio sink. The package supplies the PulseAudio GStreamer sink so PipeWire-Pulse and PulseAudio sessions can route iPhone audio to the current system output.

Both devices must be on the same local network. Avahi provides DNS-SD/mDNS discovery. Do not expose AirPlay ports to the public Internet. Protected streaming apps may restrict mirroring.

## Updates

The Settings menu contains two actions:

1. **Check updates** queries the repository's latest GitHub Release and compares its semantic version with the installed `version.txt`.
2. **Download updates** downloads the amd64 Debian package and `SHA256SUMS`, verifies SHA-256, asks for administrator authorization through PolicyKit, installs with apt, then relaunches the launcher.

The updater accepts release assets only from this repository and refuses a missing or mismatched checksum. It does not store the administrator password. A GitHub Release must be published with the Debian package and `SHA256SUMS` before the updater can discover it.

## Phone remote

The remote is designed for one phone viewport without page scrolling. It provides window close, context-sensitive Back, launcher activation, a large touchpad, horizontal navigation, text input and Enter. Back sends Backspace while the launcher is active and Escape in other applications.

## Desktop

The System menu's **Show desktop** action uses the X11 window manager's EWMH show-desktop command. The phone remote's **Launcher** action can bring the launcher back to the foreground.
