<div align="center">
  <a>
    <img src="docs/flex-launcher.svg" alt="Logo" width="150" height="150">
  </a>


# Flex Launcher
</div>
<details open>
  <summary>Table of Contents</summary>
  <ol>
    <li><a href="#about">About</a></li>
    <li><a href="#screenshots">Screenshots</a></li>
    <li><a href="#installation">Installation</a></li>
    <li><a href="#usage">Usage</a></li>
    <li><a href="#development-status">Development Status</a></li>
    <li><a href="#documentation">Documentation</a></li>
    <li><a href="#credits">Credits</a></li>
  </ol>
</details>

## TV Edition (Debian / XFCE)

This fork ships a living-room preset for Debian 12/13 on X11:
- YouTube, Kinopoisk, Spotify Web, ChatGPT and Telegram shortcuts opened in Falkon.
- Built-in 24-hour clock with date.
- Kafka-inspired burgundy and plum palette, lower app rail and rounded focus highlight.
- Six Dashboard tiles with a dedicated Add App shortcut; the Apps and Settings shelves use a four-column TV grid.
- System submenu for shutdown, restart and sleep.

The launcher is configured with `OnLaunch=None`: it stays alive behind the application rather than replacing itself with a blank screen. When the launched app closes, the launcher should be exposed again by the X11 window manager. Browser shortcuts no longer force a new Falkon window; Falkon can route URLs into its existing browser process/window. This is not a custom window manager and does not guarantee restoration of a particular minimized tab.

The Kafka wallpaper is installed separately; see [TV Edition notes](docs/TV-EDITION.md). Existing user config files are not overwritten by package installation.

### Material 3 LAN Remote

The launcher starts a small Python HTTP server on port **8765**, bound to the local network and restricted to private/loopback client addresses. Open `http://<debian-lan-ip>:8765` on a phone connected to the same trusted Wi-Fi. The six-digit pairing PIN is stored in `~/.config/flex-launcher/remote.pin`; retrieve it with:

```sh
ip -4 route get 1.1.1.1 | awk '{for(i=1;i<=NF;i++) if($i=="src"){print $(i+1);exit}}'
cat ~/.config/flex-launcher/remote.pin
```

The pairing PIN is also displayed on the launcher home screen below the weather label, so it does not need to be retrieved from a terminal. The remote switches between two exclusive layouts: a touchpad and a physical-remote-style D-pad with four directional buttons and a central OK key. Touchpad swipes send directional navigation while Flex Launcher is active; in other applications, one finger moves the pointer and taps click, a two-finger tap right-clicks, two-finger movement scrolls, a 0.7-second hold starts dragging, and four simultaneous fingers open text entry. Quick actions include volume, media keys, display gamma, Escape, launcher focus and closing the active window. The remote uses `xdotool`, `xclip`, `pactl`, and `xrandr`; do not forward port 8765 to the public internet.

The **Dashboard → Add App** tile opens a native file picker for `.desktop` shortcuts and executable `.AppImage` files. The selected application is added to the Apps catalogue; `.desktop` files launch through GIO, while AppImages launch from their original location. The same action is also available in Settings. Website addresses are normalized to HTTPS when no scheme is supplied.\n\nWhen adding a website, the launcher recognizes popular domains and downloads the matching SVG brand mark from [Simple Icons](https://simpleicons.org/) into the user's local Flex Launcher icon cache. The curated domain catalogue covers services such as Gmail, Reddit, Instagram, Steam, GitHub, Netflix, Discord, and many others. Unknown domains keep the generic website icon. Simple Icons brand assets are distributed under CC0 1.0. Re-adding the same URL updates its existing card instead of creating another copy; Manage Websites also offers removal of all duplicate cards for a URL.

## About

Flex Launcher is a customizable application launcher and front end designed with a TV-friendly [10 foot user interface](https://en.wikipedia.org/wiki/10-foot_user_interface), intending to mimic the look and feel of a streaming box or game console. Flex Launcher allows you to launch applications on your HTPC or couch gaming PC entirely by use of a TV remote or a gamepad. No keyboard or mouse required!

Flex Launcher is compatible with both Windows and Linux (including Raspberry Pi devices).

## Screenshots
![Screenshot 1](docs/assets/screenshots/screenshot1.png "Screenshot 1")

## Installation

Executables are available for Windows 64 bit, Linux x86-64, and Raspberry Pi. You can also compile the program yourself using the [compilation guide](docs/compilation.md).

### Windows
Download the win64 .zip file from the [latest release](https://github.com/complexlogic/flex-launcher/releases/latest) and extract the contents to a directory of your choice.

### Linux
Binary packages are available for APT and pacman based distributions. For the Debian TV fork, use the [TV release](https://github.com/vitalick13/flex-launcher-tv/releases/tag/tv-v3.2.5).

#### Copying Assets to Home Directory
The Linux packages install a default config file and assets to `/usr/share/flex-launcher`. It is strongly recommended to not edit this config file directly, as it will be overwritten if you upgrade. Existing user config files take precedence.

## Usage

Flex Launcher uses an INI file to configure the menus and settings. The program searches for a config file in the current directory, beside the executable, `~/.config/flex-launcher`, then `/usr/share/flex-launcher`.

### Controls
The keyboard arrow keys move the highlight cursor left and right. Enter selects the current entry, backspace goes back to the previous menu, and Esc quits the program.

### Debugging
Run `flex-launcher -d` to enable debug logging.

## Development Status
Flex Launcher is a lightweight SDL launcher rather than a complete Android TV shell. This fork keeps its changes focused on a reliable Debian/XFCE living-room preset.

## Documentation
- [Configuration](docs/configuration.md#configuring-flex-launcher)
- [TV Edition notes](docs/TV-EDITION.md)
- [Compilation Guide](docs/compilation.md)

## Credits
Flex Launcher is made possible by SDL, SDL_image, SDL_ttf, NanoSVG, inih, Numix icons and Google Material Symbols Rounded (Apache License 2.0), and Simple Icons (CC0 1.0).
