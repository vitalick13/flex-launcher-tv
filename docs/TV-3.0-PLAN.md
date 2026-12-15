# Flex TV 3.0 — Product and implementation plan

## Current implementation status

Implemented on the `tv-3.0` branch:
- Native SDL multi-row landscape tile layout for Home and Settings (four columns, up to three visible rows).
- Keyboard and gamepad vertical focus navigation; horizontal focus stays within a shelf and still pages when a shelf has more entries.
- Responsive tile sizing for common projector resolutions; restrained focus/launch animation remains lightweight.
- Settings menu split into Network, Bluetooth, Audio and Display categories; existing per-user configs are migrated additively.
- Compact Quick Settings menu for Wi-Fi, Bluetooth, output volume/mute and shortcuts to detailed controls.
- System helper supports NetworkManager, BlueZ, PipeWire/WirePlumber with PulseAudio fallback, and XRandR.
- Display mode changes have a 15-second automatic rollback unless the new mode is confirmed.
- Debian package CI has passed on intermediate commits through the system helper and display rollback. The latest C-renderer changes are being rebuilt.

Still required before a user test build:
- Finish a single unified native SDL Settings Center and true overlay-style Quick Settings (the current detailed controls still use lightweight Zenity dialogs).
- Add category metadata and per-row horizontal scrolling beyond the current four visible tiles.
- Complete audio input level meter, display rotation/scale/brightness where hardware supports them, and deeper connection/device status.
- Add widgets, Recent Apps, Ambient Mode/screensaver, Home Assistant read-only cards and remote integration.
- Run the final Debian package build against the final head, then verify install/launch/rollback and resource use on the target Debian laptop.

## Product direction

Flex TV 3.0 turns the existing lightweight SDL launcher into a living-room shell for Debian/X11. The visual target combines Apple TV/macOS polish with Android TV's multi-row discovery layout. It remains a native, low-overhead C/SDL application; system operations live in small, independently testable helpers.

Design decisions:
- Dark, cinematic canvas; large bold typography; restrained translucent surfaces; rounded app artwork; soft depth and focus glow.
- Home is a vertically scrollable set of horizontal shelves, not a single flat menu. Initial shelves: Favorites, Continue/Recent, Media, Internet, Tools. Empty shelves are hidden.
- D-pad/keyboard navigation moves within a row and between rows. Mouse/touch focus follows pointer. Remote supports directional navigation, select/back/home, pointer and media controls.
- Focus uses a spring-like scale/raise/glow animation. Shelf changes and settings navigation use short eased transitions. Respect reduced-motion and low-power modes.
- Preserve the existing config and user-added website entries. Migrate settings additively; never overwrite user configuration or delete user cards.
- Debian laptop is resource-constrained: avoid heavyweight desktop-shell dependencies, background polling loops, always-on services, and unnecessary GPU effects.

## Workstreams

### 1. Home experience and rendering
- Introduce a view model for shelves and cards while retaining the existing INI menu as a backward-compatible source.
- Add optional Category and Favorite metadata to entries; old entries default to a sensible category.
- Build a virtualized row renderer: only visible rows/cards allocate textures; reuse loaded textures.
- Add smooth vertical shelf scrolling, horizontal row scrolling, focus spring, launch/loading pulse, cross-fade/slide transitions.
- Add a compact top status area for time/date, weather, network/audio state and remote PIN (PIN visibility configurable).
- Add keyboard/gamepad focus restoration and mouse/touch interaction parity.

### 2. Settings center and quick controls
- Settings becomes a first-class multi-page view with Network, Bluetooth, Audio, Display, Appearance, Home Screen, Weather & Clock, Screensaver, Remote, System and About.
- Quick Settings overlay exposes Wi-Fi, Bluetooth, output volume, mute, output selection, brightness and screensaver.
- Keep existing Wallpaper, Add Website, Manage Websites and Weather Location actions accessible in the new Settings center.
- System helper calls must fail gracefully when optional tools or hardware are unavailable and explain why.

### 3. Network
- Use NetworkManager's nmcli when available. Show Wi-Fi state, saved/visible networks, signal, connection state, IPv4 address and Ethernet status.
- Support enable/disable, scan, connect and disconnect. Password entry must not be written to logs or config files.
- Warn that changing the active network can disconnect the phone remote. Never expose network control on the remote web endpoint by default.

### 4. Bluetooth
- Use BlueZ via bluetoothctl/D-Bus-compatible commands. Show adapter state and paired/discovered devices.
- Support power, scan, pair, connect, disconnect and remove. Handle missing adapters and pairing confirmation clearly.
- Do not assume every Bluetooth device supports battery reporting or audio profiles.

### 5. Audio
- Prefer PipeWire/WirePlumber (wpctl) when present; fall back to PulseAudio-compatible pactl.
- Independently list and select default output sinks and input sources; expose mute and volume; show live input level where the backend supports it.
- Treat HDMI/projector, laptop speakers, USB audio, Bluetooth headsets and Alice as devices only when Linux actually exposes them as audio endpoints. Do not promise Alice microphone access merely because an Alice speaker is on the LAN.
- Device changes should take effect immediately without restarting the launcher. Keep the system's existing audio server and routing policy; do not install or replace audio stacks automatically.

### 6. Display
- Detect X11 outputs with xrandr; expose resolution, refresh rate, orientation and scale choices supported by the connected display.
- Expose brightness only when a controllable backlight exists. Software dimming is a separate, clearly labelled fallback and must not be described as hardware brightness.
- Include a safe revert timeout when changing resolution.

### 7. Widgets, ambient and screensaver
- Widgets: weather, clock, now-playing, calendar (optional), system load and Home Assistant entity/status cards.
- Home Assistant integration is opt-in and read-only initially; credentials stay outside the launcher config and logs.
- Ambient Mode and screensaver reuse the existing slideshow pipeline, with clock/weather overlays and configurable idle timeout. No network image downloads by default.
- Recent Apps is a lightweight X11 window list using EWMH/wmctrl when available; closing a window must target only the selected client.

### 8. Remote
- Keep the PIN-protected LAN remote, add shelf navigation, quick settings and audio/media shortcuts.
- Keep private-network filtering and do not recommend WAN port forwarding. Any future remote system controls require an explicit setting and confirmation.

## Release sequence

### 3.0.0 — Foundation and Home
- Shelf/category data model and migration.
- Multi-row home renderer and navigation.
- Focus/scroll/tab transitions and reduced-motion setting.
- Settings center navigation shell.
- CI build and config migration tests.

### 3.1.0 — System controls
- NetworkManager Wi-Fi/Ethernet page.
- BlueZ Bluetooth page.
- PipeWire/PulseAudio input/output page.
- Quick Settings overlay.
- Display page with safe resolution rollback.

### 3.2.0 — Living-room experience
- Recent Apps, widgets, screensaver/Ambient Mode.
- Home Assistant read-only widgets.
- Remote integration and phone layout refinements.

## Engineering and QA gates

- No changes to Minecraft, Home Assistant, router settings or unrelated host services.
- No automatic reboot, service replacement, or installation of heavyweight desktop environments.
- Unit/syntax tests for helpers and config migration; Debian package build in CI.
- Test with absent NetworkManager, BlueZ, PipeWire, xrandr and no Bluetooth/audio hardware.
- Test keyboard, gamepad, mouse, touchscreen and remote navigation.
- Measure idle CPU/RAM and scrolling smoothness on the target 4 GB Debian laptop.
- Keep the current stable branch installable; develop 3.0 on this branch until the new shell passes the gates.