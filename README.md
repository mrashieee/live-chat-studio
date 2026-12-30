# Live Chat Overlay

<p align="center">
  <strong>Created by <a href="https://github.com/mrashieee">Muhammad Rashid K</a></strong>
</p>

<p align="center">
  <a href="./LICENSE"><img alt="MIT License" src="https://img.shields.io/badge/license-MIT-72b8ff?style=for-the-badge&amp;labelColor=0b111a" /></a>
  <img alt="Version 0.4.0" src="https://img.shields.io/badge/version-0.4.0-72b8ff?style=for-the-badge&amp;labelColor=0b111a" />
  <img alt="Windows 10/11" src="https://img.shields.io/badge/platform-Windows%2010%2F11-72b8ff?style=for-the-badge&amp;labelColor=0b111a" />
  <img alt="Linux Wayland + X11" src="https://img.shields.io/badge/platform-Linux%20Wayland%20%2B%20X11-72b8ff?style=for-the-badge&amp;labelColor=0b111a" />
  <img alt="Native OBS source plugin" src="https://img.shields.io/badge/OBS-native%20source-65d38a?style=for-the-badge&amp;labelColor=0b111a" />
</p>

<p align="center">
  <img src="./media/promo/final-16x9.png" alt="Live Chat Studio all-platform ad: Windows 10/11, Linux Wayland, Linux X11 and OBS" width="100%" />
</p>

A native cross-platform overlay suite for streamers: unified live chat from
**YouTube Live, Twitch and Kick**, animated event alerts, per-platform
statistics, and a placeable widget builder — drawn directly on your desktop as
click-through surfaces. Runs on **Windows 10/11**, **Linux Wayland**
(wlr-layer-shell) and **Linux X11** (ARGB window), with an optional native OBS
source plugin for camera-only scenes, no browser source and no account login.

**Live Chat Studio** is the companion GTK4/libadwaita control room. It is a
local desktop app that connects the channels, edits styles and widgets, and
turns the whole overlay service on or off from one header switch.

![Live Chat Studio control room](docs/screenshots/control-room.png)

Free and open source under the MIT license. Developed on NixOS with a
reproducible Nix dev shell; the Windows build is a portable x64 folder with
the overlay, Studio, broker runtime and DLLs included.

## Platform support

| Platform | Overlay backend | Status |
| --- | --- | --- |
| **Windows 10/11 x64** | Native Win32 layered window: `WS_EX_LAYERED`, always-on-top, click-through, per-monitor DPI scale, monitor selection, edit-mode drag/resize/opacity/close, OBS shared-memory mirror | Supported — Studio, overlays, broker IPC, hidden-overlay mirror and OBS plugin API exercised under Wine/Xvfb in development |
| **Linux Wayland** | `wlr-layer-shell` layer surfaces, click-through input region, multi-output and HiDPI scale | Supported (Niri, Hyprland, Sway, River and compatible compositors) |
| **Linux X11** | 32-bit ARGB override-redirect window, XFixes click-through, XRandR output selection, integer DPI scale, compositor warning | Supported |
| **OBS Studio** | Native source plugin reading the shared-memory frame mirror on Linux and Windows | Included; works on Windows, Wayland and X11 without screen capture |

The Windows portable package is built by `packaging/windows/assemble.sh` and
is laid out under `dist/github/windows-package/` when produced locally. See
[docs/INSTALL.md](docs/INSTALL.md#windows-1011-x64) and
[packaging/windows/README-WINDOWS.txt](packaging/windows/README-WINDOWS.txt).

## Watch the promo

| 16:9 master — 30 s | 9:16 vertical cut — 30 s |
| --- | --- |
| [![Play the 16:9 Live Chat Studio promo](media/promo/poster-16x9.png)](media/promo/live-chat-studio-promo-16x9.mp4) | [![Play the 9:16 Live Chat Studio promo](media/promo/poster-9x16.png)](media/promo/live-chat-studio-promo-9x16.mp4) |

[Watch / download 16:9 MP4](media/promo/live-chat-studio-promo-16x9.mp4) ·
[Watch / download 9:16 MP4](media/promo/live-chat-studio-promo-9x16.mp4) ·
[Looping preview GIF](media/promo/preview.gif)

**Final all-platform ad** — Windows 10/11, Linux Wayland, Linux X11 and OBS:
[16:9 poster](media/promo/final-16x9.png) ·
[9:16 poster](media/promo/final-9x16.png)

Platform-support posters ([Wayland + X11 + OBS](media/promo/platforms-16x9.png) ·
[9:16](media/promo/platforms-9x16.png)) remain alongside the final artwork.

## What it does

- **One combined chat feed** for YouTube Live, Twitch and Kick, with platform
  icons, highlighted Super Chats / subs / gifts / bits, twitch/kick/YouTube
  emotes (including animated GIFs), wrapping and 1000-message scrollback.
- **Event alerts** queued one at a time for Super Chats, memberships, subs,
  resubs, gifts, raids, bits and announcements. Includes fade/slide
  transitions, optional per-type GIF/image, per-type sounds with a default
  fallback, spoken alerts (TTS), skip/clear controls, test alerts and a
  100-alert history.
- **Per-platform statistics** under YouTube, Twitch and Kick logo sections
  with independent show switches, goals and progress bars. YouTube tracks
  Subscribers, Gifted Memberships, Super Chats, Likes and Chats; Twitch
  and Kick track Subs, Gifts, Raids and Chats. Counters can show all-time,
  the current stream session, or both; sessions archive to `sessions.tsv`.
  Super Chat totals and goals use the configurable `superchat_currency`
  symbol/code (empty detects the symbol from badges). An optional **Global
  subscriber count** toggle in YouTube statistics shows the channel's total
  subscribers polled from YouTube instead of subs counted during the overlay
  session.
- **Overlay Maker widgets**: counter, stopwatch, static text, image/GIF
  (Media), countdown, clock, goal progress and recent-event ticker. Every
  widget is its own independent native surface with saved position and state.
- **Live Chat Studio**: a sidebar control room with an Overview dashboard,
  Surfaces, Channels, Chat style, Alerts, Statistics, Widgets and History &
  files pages. Apply styles live without reconnecting chat; the header master
  switch starts or stops every overlay, widget and the shared broker.
- **Native OBS Studio source plugin** (optional): render chat, alerts,
  statistics and widgets directly inside OBS scenes without screen capture.
  Built from `src/obs/`, installed on Linux with
  `./scripts/install-obs-plugin.sh` and included as a Windows DLL in the
  portable package.
- **Shared Python broker**: one local process connects to each configured
  platform and fans messages out to every overlay, so chat, alerts and
  statistics never open duplicate connections. On Windows the portable package
  bundles the Python runtime and its `requests`/`websockets` dependencies.
- **Privacy-minded by default**: public chat endpoints only, no accounts, no
  telemetry, local-only IPC (Unix sockets on Linux, deterministic loopback TCP
  ports on Windows). State stays in local config/state/cache directories.
- **Native desktop placement**: click-through by default on Windows, Wayland
  and X11. Edit mode supports left-drag move, right-drag resize, opacity +/- and
  a close button. Windows uses a native Win32 layered window
  (`WS_EX_LAYERED`, always-on-top, tool window, no activation) with
  per-monitor DPI scale and monitor selection; Wayland uses layer-shell for
  multi-output and HiDPI scaling; X11 uses a 32-bit ARGB override-redirect
  window with XRandR output selection and Xft.dpi / GDK_SCALE-aware rendering.
- **Readable over anything**: a small black glyph outline on overlay text keeps
  white/colored text legible on white or busy backgrounds at low opacity.

### What it is not

- It is **read-only** — it shows chat and events; it does not send messages.
- It is **not** a browser-source overlay — it uses a native Win32 layered
  window on Windows, `wlr-layer-shell` directly on Wayland, or an
  override-redirect ARGB window on X11. On Wayland use a compositor that
  implements layer-shell (Niri, Hyprland, Sway, River and similar). On X11 a
  compositing manager is required for transparent alpha.
- It is **not a cloud service** — Studio makes no network requests; only the
  local Python broker talks to public platform endpoints.

## Screenshots

| Surfaces | Widgets |
| --- | --- |
| ![Overlay surfaces page](docs/screenshots/surfaces.png) | ![Widget builder page](docs/screenshots/widgets.png) |

## Requirements

**Windows 10/11 (64-bit), portable package**

- Extract the `LiveChatStudio` folder and run `live-chat-studio.exe`. No
  separate install, admin rights or Python installation is required: GTK4,
  libadwaita, Cairo/Pango, GdkPixbuf, the Python broker runtime with
  `requests`/`websockets`, and the Windows OBS plugin DLL are bundled.
- Optional: OBS Studio 33+ for the native OBS source — copy
  `obs-plugins\64bit\live-chat-overlay.dll` and
  `data\obs-plugins\live-chat-overlay\` into the OBS install folder, then add
  the **Live Chat Overlay** source.
- Windows uses PowerShell (built into Windows) for alert sounds and spoken
  alerts, and `curl.exe` (built into Windows 10/11) for URL media.
- Build-from-source requirements (MSYS2/MinGW-w64 or the cross-build recipe)
  are in [docs/INSTALL.md](docs/INSTALL.md#windows-1011-x64) and
  [packaging/windows/](packaging/windows/).

**Linux desktop**

- Wayland on a compositor with `wlr-layer-shell`, or X11 with a compositing
  manager. The backend is picked automatically; override with
  `LIVE_CHAT_OVERLAY_BACKEND=wayland` or `x11` if needed.
- Build tools and libraries for your distribution, or [Nix](https://nixos.org/)
  with flakes enabled. Distro package lists and install steps are in
  [docs/INSTALL.md](docs/INSTALL.md). X11 support needs `libX11` and
  `libXfixes`, plus `libXrandr` for multi-monitor output selection; Meson
  builds the X11 backend when X11 + XFixes are found and enables XRandR when
  available.
- Python 3 with `requests` and `websockets` for the broker (bundled/wrapped by
  the Nix package and dev shell).
- Optional runtime tools, used only when the related feature is enabled:
  - OBS Studio (33+) — optional; only needed for the native OBS source plugin
  - `curl` — downloading URL media for alert images and Media widgets
  - `pw-play`, `paplay` or `mpv` — alert sounds
  - `spd-say` — spoken alerts (TTS)
  - `niri` — output discovery in Studio's output selector (other compositors
    can still use the automatic first-output option)
  - `xrandr` — optional X11 output discovery and selection
  - `tar` — config export/import bundles

The overlays and Studio are standalone processes; a NixOS/Home Manager setup
is optional. See [docs/INSTALL.md](docs/INSTALL.md) for Windows, Fedora,
Debian/Ubuntu, Arch, openSUSE and generic Meson instructions.

## Quick start

### Windows 10/11 (portable)

1. Download the
   [Windows x64 ZIP](https://github.com/mrashieee/live-chat-studio/releases/download/v0.4.0/live-chat-studio-0.4.0-windows-x64.zip)
   from the [GitHub Releases page](https://github.com/mrashieee/live-chat-studio/releases)
   (or build it with `packaging/windows/assemble.sh` — see
   [Windows build](#windows-build)).
2. Extract `LiveChatStudio` somewhere permanent and run
   `live-chat-studio.exe`.
3. Open **Channels**, paste your YouTube / Twitch / Kick links, press **Apply
   changes**.
4. Flip the switch at the top-left of the header. Overlays appear as
   click-through, always-on-top layered windows; **Edit all** enables moving,
   resizing, opacity +/- and the close button.
5. Optional OBS: copy `obs-plugins\64bit\live-chat-overlay.dll` and
   `data\obs-plugins\live-chat-overlay\` into your OBS Studio install, restart
   OBS, and add **Live Chat Overlay** as a source.

The Windows overlay binary also exposes the same CLI through
`live-chat-overlay.exe`:

```powershell
.\live-chat-overlay.exe --alerts alert-test superchat
.\live-chat-overlay.exe --stats session-start
.\live-chat-overlay.exe toggle-edit-all
.\live-chat-overlay.exe stop-broker
.\live-chat-overlay.exe broker-status
```

`LIVE_CHAT_OVERLAY_WIN_SCALE=1..4` overrides the per-monitor DPI scale, and
`output_name=\\.\DISPLAY1` (or another monitor device name) selects the
display target.

### Nix (recommended on Linux)

```bash
# Run Studio straight from the flake
nix run .

# Or build/install the package
nix build .
./result/bin/live-chat-studio
nix profile install .
```

### Any Linux distribution (Meson)

Install the build dependencies listed in [docs/INSTALL.md](docs/INSTALL.md),
then:

```bash
meson setup build --prefix=/usr/local -Dbuildtype=release
meson compile -C build
sudo meson install -C build    # or --prefix="$HOME/.local"
live-chat-studio
```

### Source checkout development

```bash
git clone https://github.com/mrashieee/live-chat-studio.git
cd live-chat-studio

# Inside the Nix dev shell
nix develop --accept-flake-config
meson setup build
meson compile -C build

# Open Live Chat Studio
./bin/live-chat-studio
```

Then in Studio:

1. Open **Channels** and paste your live URLs:
   - YouTube: a live video URL, `/live` channel URL, handle, or channel name
   - Twitch: channel URL or name
   - Kick: channel URL or slug
2. Press **Apply changes** at the top right. Only configured platforms are
   shown in statistics and alerts. No login or API key is needed.
3. Flip the **switch at the top-left of the header** on. It starts the chat,
   alerts and statistics overlays, every configured widget and the shared
   broker. Flip it off to stop everything.
4. Open **Overview** to confirm channel and service status; use **Surfaces**
   for placement/edit controls and individual process switches.

You can also launch overlays directly:

```bash
./bin/live-chat-overlay          # chat overlay
./bin/live-chat-alerts           # alert overlay
./bin/live-chat-stats            # statistics overlay
./bin/live-chat-widget counter-1 # one widget (pass any ID from widgets.conf)
./bin/live-chat-broker           # shared broker (auto-started by overlays)
./bin/live-chat-media            # legacy standalone media overlay CLI
```

Any overlay automatically starts the shared broker if one is not already
running. The broker exits shortly after the last overlay disconnects.

## Windows build

Native MSYS2/MinGW-w64 (recommended on Windows; all commands in an MSYS2
**MINGW64** shell):

```bash
pacman -S --needed git meson ninja pkgconf \
  mingw-w64-x86_64-gcc mingw-w64-x86_64-cairo mingw-w64-x86_64-pango \
  mingw-w64-x86_64-glib2 mingw-w64-x86_64-gdk-pixbuf2 \
  mingw-w64-x86_64-gtk4 mingw-w64-x86_64-libadwaita \
  mingw-w64-x86_64-gsettings-desktop-schemas \
  mingw-w64-x86_64-python python

meson setup build --prefix=/c/live-chat-build -Dbuildtype=release
meson compile -C build
```

`packaging/windows/assemble.sh` then bundles the compiled exes with the
MinGW runtime DLLs (computed by import-table closure), GSettings schemas,
Adwaita icons, GdkPixbuf loaders, font configuration and a Windows embeddable
Python runtime (download the CPython embeddable zip for the same version and
`pip install --target ... requests websockets`; see
[packaging/windows/README.md](packaging/windows/README.md)). The same script
works with a cross-build directory from Linux. Optional Windows OBS plugin:
compile `src/obs/live-chat-overlay.cpp` against OBS Studio 33.1 headers and an
import library for `obs.dll`, then pass the DLL as `OBS_PLUGIN_DLL` to
`assemble.sh`.

## OBS Studio source plugin (no screen capture)

For a camera-only or mixed OBS scene you do not need display capture: add the
native **Live Chat Overlay** source to OBS and pick which overlay it should
show.

```bash
# Build the plugin and install it for the current user
./scripts/install-obs-plugin.sh

# Restart OBS, then in a scene:
#   Sources + > Live Chat Overlay
#   Overlay: Chat overlay / Alerts overlay / Statistics overlay / Widget / Media
#   Widget ID: counter-1 (when Overlay is Widget)
```

How it works:

- Every overlay process continuously mirrors its rendered frame into a
  per-surface shared memory: `$XDG_RUNTIME_DIR/live-chat-obs-*.shm` on Linux,
  and a Win32 named file mapping `Local\live-chat-obs-<surface>` on Windows.
- The OBS source plugin reads that frame and draws it as a transparent source
  using libobs — no screen capture, no browser source, no extra connection.
  On Windows, copy `obs-plugins\64bit\live-chat-overlay.dll` from the
  portable package to `<OBS install>\obs-plugins\64bit\` and
  `data\obs-plugins\live-chat-overlay\` to
  `<OBS install>\data\obs-plugins\live-chat-overlay\`, then restart OBS.
- Start the overlays from **Live Chat Studio** as usual (header switch or
  individual Surfaces switches). Keep Studio's service running while OBS uses
  the source.
- **Hide / Show** in Studio hides overlays from your desktop but keeps sending
  frames to OBS. This is useful for a camera-only scene: hide the desktop
  overlays and add the OBS sources only to the scenes that need them.
- Add one source per surface you want in the scene. If you also use a
  screen-share scene with on-screen overlays, don't include the OBS overlay
  sources in that scene too, or you will double-render them.
- Changing a source's Overlay or Widget ID reconnects it automatically. The
  plugin tracks restarts of the overlay processes and clears the picture when
  the overlay service stops.

## Using Live Chat Studio

The header has the master overlay switch (top-left, unlabeled), **Edit all**
for placement mode, **Apply changes**, and a menu with **About** and **Open
configuration folder**. Unsaved config edits show `Apply changes *` and are
guarded on close.

| Page | What you do there |
| --- | --- |
| **Overview** | Live service/broker status, configured channel rows, quick actions (edit all, hide/show, test Super Chat alert, history), recent chat and shortcut hints |
| **Surfaces** | Start/stop chat, alerts and stats processes; placement/edit mode; hide/show; reset positions; broker state and worker reload |
| **Channels** | YouTube, Twitch, Kick links with live linked/not-linked descriptions; target display output (Wayland output selection, X11 XRandR outputs, Windows monitor device names such as `\\.\DISPLAY1`) |
| **Chat style** | Font size, UI scale and background opacity for the chat overlay |
| **Alerts** | Queue skip/clear and test alerts; duration and style; platform accent colors; event filters; per-event images and sounds in expanders; TTS |
| **Statistics** | Style and counter scope; per-platform metric show switches and goals (groups appear only when that platform's link is set); stream session start/end/reset and counter reset |
| **Widgets** | Add a widget type and expand each widget to edit its title, content, style and live controls |
| **History & files** | Open chat/alerts history windows, export/import configuration bundles, open config/state/cache folders, About |

**Apply changes** writes `config.conf` and `widgets.conf`, then reloads styles
live without reconnecting chat unless a stream link changed. Widget fields save
immediately and reload only that widget. On Wayland, changing the target
output requires restarting overlays so their layer surfaces can be recreated on
the new output. On X11 and Windows the overlay is recreated on the selected
monitor (or the full X screen when XRandR is unavailable).

Useful Studio options:

```bash
./bin/live-chat-studio --page alerts       # open directly to a page
./bin/live-chat-studio --history alerts    # open alerts history directly
```

Valid `--page` names: `overview`, `surfaces`, `channels`, `chat`, `alerts`,
`stats`, `widgets`, `data`.

## Overlay Maker widgets

| Type | What it shows | Special fields |
| --- | --- | --- |
| `counter` | Manual integer with -/+ controls in edit mode | none |
| `stopwatch` | Elapsed time with start/pause/reset | none |
| `text` | Static wrapped text | `text`, `font_family`, `text_align`, `text_color`, `text_shadow` |
| `image` | Media widget: local or URL image/GIF with contain fit | `image_path` |
| `countdown` | Remaining time, auto-stops at zero | `countdown_seconds` |
| `clock` | Live local time and date | none |
| `goal` | Dynamic progress bar (`current / target`) for Subs, Gifts, Raids, Super Chat, Likes or Chats | `counter_source`, `goal` |
| `ticker` | Latest history lines | `counter_source` = `comments` or `alerts` |

Every widget has its own `title`, `show_title`, `title_pos` (`above`, `below`,
`before` or `after` the value/text), `title_align` (aligns title and value for
above/below; disabled for before/after), `opacity`, `font_size` and `scale`.
Each is a separate native surface (Wayland layer-shell, X11 ARGB window or
Windows layered window) with its own geometry file and runtime state. In edit
mode, counters show `-`/`+`, timers show play/pause and reset. Media is added
here as a widget rather than as a separate overlay process.

## Configuration and files

On Linux all XDG environment variables (`XDG_CONFIG_HOME`, `XDG_STATE_HOME`,
`XDG_CACHE_HOME`, `XDG_RUNTIME_DIR`) are respected. On Windows the same
folder layout lives under `%USERPROFILE%\.config`,
`%USERPROFILE%\.local\state` and `%USERPROFILE%\.cache`; the runtime
directory is replaced by deterministic loopback TCP ports.

| Path | Purpose |
| --- | --- |
| `~/.config/live-chat-overlay/config.conf` | Global links, styles, alert/media/stats settings |
| `~/.config/live-chat-overlay/widgets.conf` | Overlay Maker widget definitions and styles |
| `~/.config/live-chat-overlay/*-geometry.conf` | Position and size per overlay/widget |
| `~/.local/state/live-chat-overlay/counters.conf` | All-time statistics counters |
| `~/.local/state/live-chat-overlay/session.conf` | Current stream-session counters |
| `~/.local/state/live-chat-overlay/sessions.tsv` | Archived stream sessions |
| `~/.local/state/live-chat-overlay/comments.history.tsv` | Last 1000 chat messages (written by the broker) |
| `~/.local/state/live-chat-overlay/alerts.history.tsv` | Last 100 special alerts (written by the broker) |
| `~/.local/state/live-chat-overlay/widget-<id>.conf` | Widget runtime state |
| `~/.local/state/live-chat-overlay/broker.log` | Broker log when auto-started by an overlay |
| `~/.cache/live-chat-overlay/emotes/` | Downloaded Twitch/Kick/YouTube emote images |
| `~/.cache/live-chat-overlay/media/` | Downloaded URL media |

See [docs/CONFIGURATION.md](docs/CONFIGURATION.md) for every config key,
default and legacy fallback.

## How it works

```text
YouTube Live ─┐
Twitch IRC  ─┼─► live-chat-broker (Python) ──newline-framed base64 records──► chat overlay
Kick realtime┘         │                                                       alerts overlay
                       ├─► history files (1000 chats / 100 alerts)          stats overlay
                       └─► shared by all overlays                             goal/ticker widgets
```

Each overlay is a small native client process from the same
`live-chat-overlay` binary, selected by mode. They connect to one local broker
socket: Unix-domain sockets on Linux and deterministic loopback TCP ports on
Windows (FNV-1a of the surface name, shared by `broker.cpp` and `broker.py`).
Control commands travel over the same local IPC, which keeps the CLI and
Studio simple and scriptable. Studio itself performs no network access; it
launches overlays and sends commands through the bundled launcher binaries.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for module boundaries, IPC
commands, broker lifecycle and protocol details.

## CLI cheat sheet

Every command is available through the wrapper scripts on Linux
(`./bin/live-chat-overlay`) or through `live-chat-overlay.exe` flags on
Windows (`--alerts`, `--stats`, `--media`, `--widget ID`). Run
`live-chat-overlay --help` for the full list.

```bash
# Placement and visibility
./bin/live-chat-overlay toggle-edit-all
./bin/live-chat-overlay --alerts toggle-edit
./bin/live-chat-overlay toggle-visibility-all
./bin/live-chat-overlay reset-geometry-all
./bin/live-chat-overlay reload-style-all

# Whole-service control
./bin/live-chat-overlay stop-broker      # stop all overlays/widgets and broker
./bin/live-chat-overlay broker-status

# Alerts
./bin/live-chat-alerts emulate                 # preview all demo alert types
./bin/live-chat-alerts alert-test superchat    # sub|gift|raid|bits|member|superchat|announce|kick|all
./bin/live-chat-alerts alert-skip
./bin/live-chat-alerts alert-clear

# Statistics and stream sessions
./bin/live-chat-stats session-start
./bin/live-chat-stats session-end              # archive to sessions.tsv
./bin/live-chat-stats session-reset
./bin/live-chat-stats reset-counters

# Widgets
./bin/live-chat-widget counter-1 increment
./bin/live-chat-widget stopwatch-1 toggle-stopwatch
./bin/live-chat-widget countdown-1 toggle-countdown
./bin/live-chat-widget counter-1 toggle-edit
./bin/live-chat-widget-slot 1 reset      # reset 1st widget slot regardless of type
./bin/live-chat-widget-slot 1 toggle     # toggle slot 1 if it is a timer
```

Full command reference: [docs/CLI.md](docs/CLI.md).

## Keyboard shortcuts

These are wired in the author's separate Niri configuration
(`~/Projects/rashix`); the overlay repository itself does not install them.

| Shortcut | Action |
| --- | --- |
| `Mod+E` | Toggle edit mode on all overlays and widgets |
| `Mod+Alt+E` | Hide/show all overlays and widgets |
| `Mod+Alt+L` | Open Live Chat Studio |
| `Mod+Alt+Shift+1/2/3` | Reset overlay-maker widget slot 1/2/3 |
| `Mod+Alt+Shift+T` | Toggle (start/pause) slot 1 if it is a stopwatch/countdown |

## Development

```bash
nix develop --accept-flake-config
meson setup build
meson compile -C build
./scripts/check.sh   # compile, shell syntax, Python compile + backend tests
```

Source layout:

```text
backend/live_chat_backend/   broker, config, protocol, history, emotes, platforms
src/overlay/                 overlay executable modules (Wayland, X11 and Win32 backends)
src/overlay/win32.cpp        Windows layered window, edit-mode input, DPI/monitor selection
src/common/winenv.hpp        runtime environment setup for the Windows package
src/studio/                  Adwaita Studio modules
src/obs/                     native OBS source plugin and shared frame-mirror header
bin/                         source-checkout wrappers and helper scripts
data/                        desktop entry, AppStream metadata, app icon and Windows RC
packaging/                   installed launcher template and Windows packaging scripts
scripts/                     checks and OBS plugin installer
tests/                       offline backend regression tests
docs/                        architecture, install, CLI, configuration, screenshots
protocols/                   wlr-layer-shell and xdg-shell XML protocols
research/                    dated research and platform-support verification notes
DESIGN.md                    Studio design contract and review checklist
CHANGELOG.md                 release history
NOTICE.md                    third-party / OBS license notice
AI_DISCLOSURE.md             AI-assisted development disclosure
LICENSES/                    GPL-2.0 text for the OBS plugin
```

Build and check:

```bash
./scripts/check.sh          # compile + Python syntax + backend tests
nix build .#                # Nix package
meson install -C build      # distro install (after meson setup --prefix)
```

See [CHANGELOG.md](CHANGELOG.md) for release history and
[docs/INSTALL.md](docs/INSTALL.md) for distro-specific dependencies.

- Start with [CONTRIBUTING.md](CONTRIBUTING.md) before opening a pull request.
- Run `./scripts/check.sh`; it runs Python backend tests in
  [tests/test_backend.py](tests/test_backend.py) and compiles the project.
- Release history lives in [CHANGELOG.md](CHANGELOG.md); licensing details for
  the OBS plugin are in [NOTICE.md](NOTICE.md); AI-assisted development is
  disclosed in [AI_DISCLOSURE.md](AI_DISCLOSURE.md).
- Read [DESIGN.md](DESIGN.md) before changing Studio UI.
- See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the process model and
  module responsibilities.
- Background on comparable tools and the Studio redesign:
  [research/2026-12-29-multiplatform-chat-overlay-ux.md](research/2026-12-29-multiplatform-chat-overlay-ux.md).
- X11 port notes and Windows feasibility roadmap:
  [research/2026-12-30-platform-support-windows-x11.md](research/2026-12-30-platform-support-windows-x11.md).

## Known limitations

- On Wayland, `wlr-layer-shell` is required. GNOME/Mutter and KDE Plasma do not
  implement it directly; use a compatible compositor, nested session, or an X11
  session/XWayland with the X11 backend.
- On X11, transparent overlays require a compositing manager; the overlay logs
  a warning when none is detected. Output selection uses XRandR when available
  (falling back to the full X screen), and scale is read from
  `LIVE_CHAT_OVERLAY_X11_SCALE`, `GDK_SCALE` or `Xft.dpi` (integer 1–4,
  default 1). The OBS source plugin works with every backend because it reads
  the shared-memory mirror, not the display server.
- Windows support is implemented as a native Win32 layered-window backend
  (`src/overlay/win32.cpp`) with loopback-TCP IPC, Win32 named file mappings
  for OBS and a bundled Python/GTK runtime. The complete Windows package was
  exercised under Wine + Xvfb (Studio, all overlay modes, edit-mode style
  toggling, hide/show, shared broker startup, fake-chat rendering, OBS mirror
  and the Windows OBS plugin DLL against OBS 33.1 API stubs); test on your
  Windows hardware and report anything that differs.
- Platform chat access uses public/undocumented web endpoints (YouTube
  InnerTube, Twitch IRC, Kick web realtime). They can change without notice.
- Studio shows the configured output list from `niri msg outputs` on Wayland;
  other Wayland compositors fall back to the automatic first output. On X11 it
  reads connected outputs from `xrandr --query` when available, otherwise the
  full X screen is used. On Windows it enumerates monitors with
  `EnumDisplayMonitors` and lists device names such as `\\.\DISPLAY1`.
- Changing the target output requires restarting overlays to recreate their
  surfaces (layer-shell surfaces on Wayland; layered windows on Windows).
- Studio defaults to GTK's Cairo renderer (`GSK_RENDERER=cairo`) to avoid tiny
  white speckle artifacts from the GL renderer on some Wayland/Mesa setups.
  Export a different `GSK_RENDERER` before launching Studio to override it.
  On Windows it also uses Pango's fontconfig/FreeType Cairo backend for
  consistent text rendering.
- Alert TTS uses `spd-say` on Linux and PowerShell `System.Speech` on
  Windows; alert sounds use `pw-play`, `paplay` or `mpv` on Linux and
  PowerShell `MediaPlayer` on Windows.
- On Windows, overlay edit mode and placement use the native layered window
  mouse events; global keyboard shortcuts are not installed (they remain in the
  separate `rashix` NixOS configuration for Niri).
- Clipboard privacy and KDE/Noctalia integration live in the separate
  `rashix` NixOS configuration, not in this repository.

## AI disclosure

Substantial portions of the code, tests, documentation and packaging in this
repository were written with AI coding assistance (OpenCode / DeepSeek) and
reviewed, live-tested and directed by the maintainer. See
[AI_DISCLOSURE.md](AI_DISCLOSURE.md) for details. AI-generated code can contain
mistakes; run the checks and test on your compositor/OBS setup before relying on
it for a stream.

## License

<p align="center">
  <a href="./LICENSE"><img alt="MIT License" src="https://img.shields.io/badge/license-MIT-72b8ff?style=for-the-badge&amp;labelColor=0b111a" /></a>
</p>

<p align="center">
  <strong>MIT License</strong><br />
  Copyright © 2026 Muhammad Rashid K
</p>

Core Live Chat Overlay is MIT — see [LICENSE](LICENSE). The optional OBS plugin
links `libobs` and is GPL-2.0-or-later — see [NOTICE.md](NOTICE.md) and
[LICENSES/GPL-2.0.txt](LICENSES/GPL-2.0.txt).

---

<p align="center">
  <strong>Live Chat Studio</strong><br />
  Built by <a href="https://github.com/mrashieee">Muhammad Rashid K</a><br />
  <sub>MIT licensed · © 2026 · <a href="https://github.com/mrashieee/live-chat-studio">github.com/mrashieee/live-chat-studio</a></sub>
</p>
