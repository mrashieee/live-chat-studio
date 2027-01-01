# Live Chat Overlay

<p align="center">
  <strong>Created by <a href="https://github.com/mrashieee">Muhammad Rashid K</a></strong>
</p>

<p align="center">
  <a href="./LICENSE"><img alt="MIT License" src="https://img.shields.io/badge/license-MIT-72b8ff?style=for-the-badge&amp;labelColor=0b111a" /></a>
  <img alt="Version 0.6.0" src="https://img.shields.io/badge/version-0.6.0-72b8ff?style=for-the-badge&amp;labelColor=0b111a" />
  <img alt="Windows 10/11" src="https://img.shields.io/badge/platform-Windows%2010%2F11-72b8ff?style=for-the-badge&amp;labelColor=0b111a" />
  <img alt="Linux Wayland + X11" src="https://img.shields.io/badge/platform-Linux%20Wayland%20%2B%20X11-72b8ff?style=for-the-badge&amp;labelColor=0b111a" />
  <img alt="Native OBS source plugin" src="https://img.shields.io/badge/OBS-native%20source-65d38a?style=for-the-badge&amp;labelColor=0b111a" />
</p>

<p align="center">
  <img src="./media/promo/final-16x9.png" alt="Live Chat Studio: streamer POV with click-through chat, alerts and stats, and gamer POV with a translucent tutorial pinned over the game" width="100%" />
</p>

**Live Chat Studio** is a native, local-first overlay suite for streamers and
gamers. It combines **YouTube Live, Twitch and Kick** chat, animated event
alerts, per-platform statistics, a flexible widget builder and translucent
embedded video into click-through surfaces that sit directly on your
desktop.

It runs on **Windows 10/11**, **Linux Wayland** (via `wlr-layer-shell`) and
**Linux X11** (via an ARGB override-redirect window), with an optional native
**OBS Studio source plugin** that needs no browser source and no screen capture.

Use it as your **stream control room** — chat, alerts, goals and stats over
your game — or as a **gamer overlay**: pin a tutorial, video or call above your
game, adjust its opacity, pause or seek it, and resize it from any corner while
keeping the video's aspect ratio.

**Live Chat Studio** is the companion GTK4/libadwaita desktop app. It is where
you connect channels, choose services and overlays, edit styles and widgets,
place surfaces on screen and control the shared broker. Fresh installs start
with **no overlays running**; a first-run setup lets you pick only the services
and overlays you want.

<p align="center">
  <img src="docs/screenshots/control-room.png" alt="Live Chat Studio control room" width="100%" />
</p>

Free and open source under the MIT license. Built and tested on NixOS with a
reproducible Nix flake; Windows builds use a portable x64 package assembled
from MSYS2/MinGW-w64.

## Contents

- [What you can use it for](#what-you-can-use-it-for)
- [Features](#features)
- [Platform support](#platform-support)
- [Watch the promo](#watch-the-promo)
- [Requirements](#requirements)
- [Quick start](#quick-start)
- [Live Chat Studio guide](#live-chat-studio-guide)
- [Widgets and embedded video](#widgets-and-embedded-video)
- [Multiple displays](#multiple-displays)
- [OBS Studio source plugin](#obs-studio-source-plugin)
- [Configuration and files](#configuration-and-files)
- [How it works](#how-it-works)
- [CLI cheat sheet](#cli-cheat-sheet)
- [Optional desktop shortcuts](#optional-desktop-shortcuts)
- [Development and builds](#development-and-builds)
- [Verification](#verification)
- [Known limitations](#known-limitations)
- [AI disclosure](#ai-disclosure)
- [License](#license)

## What you can use it for

- **Streaming with one chat feed.** Show YouTube, Twitch and Kick together,
  with alerts, goals and live stats over your game while keeping your mouse
  click-through to the game.
- **Playing with a tutorial or call pinned on screen.** Play a local or URL
  video in a resizable embedded video widget, keep it translucent over a
  game, and pause, skip 10 seconds, seek or loop it in edit mode.
- **Camera-only OBS scenes.** Add the native OBS source for chat, alerts, stats
  or a widget to a scene without capturing your desktop or using a browser
  source.
- **Multi-monitor setups.** Lock overlays and widgets to a chosen display, or
  give individual widgets their own monitor.
- **A clean stream layout.** Start with no overlays enabled, choose which
  overlays and services you need, hide overlays from the desktop while still
  feeding OBS, and mark sensitive widgets private.

## Features

### Live chat
- One combined chat feed for **YouTube Live, Twitch and Kick**.
- Platform icons, highlighted Super Chats, subscriptions, gifts, bits and
  raids, plus Twitch/Kick/YouTube emotes including animated GIFs.
- Text wrapping, outline shadows for readability over busy games, and a
  1000-message scrollback.
- No account login and no API key required: reads public chat endpoints.

### Alerts
- One event at a time in a queue for Super Chats, memberships, subs, resubs,
  gifts, raids, bits and announcements.
- Fade/slide transitions, optional per-event image/GIF and sound files, a
  default sound fallback, and spoken alerts via TTS.
- Queue skip/clear, test alerts for each event kind, event filters and a
  100-alert history.

### Statistics
- Per-platform sections for YouTube, Twitch and Kick with independent show
  switches, goals and progress bars.
- **YouTube:** Subscribers, Gifted Memberships, Super Chats, Likes, Live views and Chats.
- **Twitch and Kick:** Subs, Gifts, Raids and Chats.
- All-time, current stream session, or both counter scopes; sessions archive to
  `sessions.tsv`.
- Configurable Super Chat currency symbol/code (empty auto-detects from badges,
  including `₹`), and optional YouTube global subscriber count polling.

### Overlay Maker widgets
- **Counter**, **stopwatch**, **static text**, **image/GIF**, **countdown**,
  **clock**, **goal progress**, **recent-event ticker** and
  **embedded video**.
- Every widget is its own native surface with saved position, size, state,
  opacity and style.
- Per-widget **layer** (`overlay`, `top`, `bottom`, `background`),
  **privacy**, **display/monitor override** and **corner radius**
  (0 = square corners so video edges are never clipped).
- Live controls in Studio and edit mode; CLI commands for scripting.

### Embedded video media
- **Embedded video widget:** play a local file or direct URL (`/path/video.mp4`,
  `https://...`, HLS `.m3u8`, or with the optional `video:` prefix). Requires
  `ffmpeg` and `ffprobe` on `PATH`; playback is video-only/silent.
- **Media controls in edit mode:** play/pause, −10s/+10s skip, current and
  total time, draggable seek timeline, loop toggle and reload.
- **Independent opacity** for video content and panel background, plus
  `contain` (default, full frame) or `cover` fit.
- **Aspect-ratio lock** on load and while resizing; corner-aware right-drag
  resize keeps the opposite corner fixed.
- **Translucency, privacy and layers** work like every other widget.

### Live Chat Studio
- GTK4/libadwaita control room with Overview, Surfaces, Channels, Chat style,
  Alerts, Statistics, Widgets and History & files.
- First-run **Welcome to Live Chat Studio** dialog with a **Quick start
  guide**: how to use the app, channel link hints, one shared opacity control
  and optional keyboard shortcut bindings for Niri, Hyprland, Sway, GNOME, KDE
  and Windows. All services and overlays start off; choose what you need
  before anything runs.
- Per-service switches for YouTube, Twitch and Kick; only enabled services with
  links connect and appear in statistics and alerts.
- The header master switch starts only the overlays selected in Setup or
  Surfaces, plus their widgets and the shared broker.
- Apply changes reloads styles live without reconnecting chat unless a link
  changed; unsaved changes are guarded on close.
- Live placement: left-drag move, right-drag resize from the corner you pull,
  opacity +/− and close in edit mode.
- **Setup & quick guide** can be reopened any time from Overview.

### Native OBS source
- Renders chat, alerts, statistics, widgets or media directly inside OBS
  scenes without screen capture or a browser source.
- Per-surface shared-memory frame mirror on Linux and Windows.
- Hidden overlays keep feeding OBS while invisible on the desktop.
- OBS keeps the clean overlay frame: edit-mode buttons, handles and labels are shown only on the desktop, never in the OBS source mirror. If an overlay is not running, its OBS source shows a dark **OFFLINE / NOT CONNECTED** placeholder instead of blank/failing, and returns to the live frame automatically.
- Private widgets clear their OBS mirror to transparent; on Windows they also
  use `WDA_EXCLUDEFROMCAPTURE`.

### Shared broker and local-first design
- One local Python broker connects to configured platforms and fans messages
  out to every overlay; no duplicate platform connections.
- Studio performs no platform network requests; only the local broker talks to
  the public platform endpoints.
- No accounts, no telemetry, no cloud service. Config, state and cache live in
  local XDG-style directories on Linux and `%USERPROFILE%` on Windows.
- Local IPC only: Unix-domain sockets on Linux and deterministic loopback TCP
  ports on Windows.

### What it is not
- **Read-only:** it displays chat and events; it does not send messages.
- **Not a browser-source overlay:** it uses native surfaces for each platform.
  On Wayland the compositor must implement `wlr-layer-shell` (Niri, Hyprland,
  Sway, River and compatible compositors); GNOME/Mutter and KDE Plasma do not
  expose it directly. On X11 a compositing manager is required for transparent
  alpha.
- **Not a cloud service:** no account or hosted backend is involved.

## Platform support

| Platform | Overlay backend | Status |
| --- | --- | --- |
| **Windows 10/11 x64** | Native Win32 layered window (`WS_EX_LAYERED`, always-on-top, click-through, per-monitor DPI, monitor selection, edit-mode drag/resize/opacity/close, named-mapping OBS mirror) | Supported; portable package includes Studio, runtime DLLs, embedded Python broker and OBS plugin DLL. Exercised under Wine + Xvfb in development; real Windows hardware QA remains manual. |
| **Linux Wayland** | `wlr-layer-shell` layer surfaces, click-through input region, multi-output, HiDPI scale, `wlr-screencopy` region capture, `relative-pointer` drag/resize | Supported on Niri, Hyprland, Sway, River and compatible compositors |
| **Linux X11** | 32-bit ARGB override-redirect window, XFixes click-through, XRandR output selection, XComposite window capture when available, integer DPI scale, compositor warning | Supported |
| **OBS Studio** | Native source plugin reading the shared-memory frame mirror on Linux and Windows | Included; no screen capture required |

Screen output discovery uses GDK monitor connectors on Wayland and X11
(Hyprland, Sway, River, X11 window managers), with `niri msg outputs` and
`xrandr --query` as optional fallbacks. Windows uses
`EnumDisplayMonitors` and lists device names such as `\\.\DISPLAY1`.

## Watch the promo

<p align="center">
  <a href="media/promo/live-chat-studio-promo-16x9.mp4"><img src="media/promo/thumbnail-16x9.png" alt="Play the 16:9 Live Chat Studio promo" width="100%" /></a>
</p>

**30-second promo film (16:9):**
[Watch / download MP4](media/promo/live-chat-studio-promo-16x9.mp4) ·
[Video thumbnail](media/promo/thumbnail-16x9.png) ·
[Looping preview GIF](media/promo/preview.gif)

The 30-second promo tells the story in two scenarios: a **streamer POV** with
click-through live chat, alerts and stats over gameplay, then a **gamer POV**
with a translucent tutorial pinned over the game — including pause, ±10s skip,
timeline seek and aspect-locked corner resize.

**Final scenario ad (16:9):**
[16:9 poster](media/promo/final-16x9.png)

Platform-support poster:
[16:9](media/promo/platforms-16x9.png)

## Screenshots

| Surfaces | Widgets |
| --- | --- |
| ![Surfaces page in Live Chat Studio](docs/screenshots/surfaces.png) | ![Widgets page in Live Chat Studio](docs/screenshots/widgets.png) |

## Requirements

### Windows 10/11 (64-bit)

- Download and extract the portable `LiveChatStudio` folder; run
  `live-chat-studio.exe`. No installer, admin rights, Python installation or
  Visual C++ runtime setup is required.
- Bundled: GTK4, libadwaita, Cairo/Pango, GdkPixbuf, GSettings schemas, icons,
  fonts, the Python broker runtime with `requests`/`websockets`, and the
  Windows OBS plugin DLL.
- Optional: **OBS Studio 33+** for the native OBS source plugin.
- Optional runtime tools: `ffmpeg` + `ffprobe` on `PATH` for embedded video
  playback, `curl.exe` (built into Windows 10/11) for URL media, and
  PowerShell (built in) for alert sounds and TTS.
- Build-from-source requirements are in [docs/INSTALL.md](docs/INSTALL.md#windows-1011-x64)
  and [packaging/windows/README.md](packaging/windows/README.md).

### Linux

- **Wayland:** a compositor implementing `wlr-layer-shell` (Niri, Hyprland,
  Sway, River, etc.).
- **X11:** a compositing manager for transparent alpha.
- **Build/runtime libraries:** see [docs/INSTALL.md](docs/INSTALL.md). Nix
  flakes are the easiest route; distro packages are listed for Debian/Ubuntu,
  Fedora, Arch and openSUSE. X11 support uses `libX11`, `libXfixes` and
  `libXext`, with optional `libXrandr` for output selection and
  `libXcomposite` for optional X11 window capture support.
- Python 3 with `requests` and `websockets` for the broker (bundled/wrapped
  by the Nix package and Windows package).
- Optional runtime tools, only when the related feature is used:
  - `ffmpeg` + `ffprobe` — embedded video playback (`video:/path/or/url`)
  - `curl` — download URL media for alert images and Media widgets
  - `pw-play`, `paplay` or `mpv` — alert sounds
  - `spd-say` — spoken alerts (TTS)
  - `tar` — config export/import bundles
  - `niri` / `xrandr` — optional output discovery fallbacks

The overlays and Studio are standalone processes. A NixOS/Home Manager setup is
optional; see [docs/INSTALL.md](docs/INSTALL.md) for Windows, Fedora,
Debian/Ubuntu, Arch, openSUSE and generic Meson instructions.

## Quick start

### Windows portable package

1. Download the
   [Windows x64 ZIP](https://github.com/mrashieee/live-chat-studio/releases/download/v0.6.0/live-chat-studio-0.6.0-windows-x64.zip)
   from [GitHub Releases](https://github.com/mrashieee/live-chat-studio/releases).
2. Extract `LiveChatStudio` somewhere permanent and run
   `live-chat-studio.exe`.
3. Nothing runs yet: the first-run **Welcome to Live Chat Studio** dialog opens
   with a quick start guide and every service and overlay switched off. Follow
   the guide, choose services (YouTube, Twitch, Kick), paste links using the
   shown formats (`youtube.com/@handle` or `/live`, `twitch.tv/username` or
   `/live`, `kick.com/slug`), and choose overlays (Chat, Alerts, Statistics,
   Widgets). Press **Start selected overlays**, or **Save without starting**.
4. Edit links and service switches in **Channels**, then press **Apply changes**.
   Flip the header switch at the top-left to start only the selected overlays
   and widgets. Use **Edit all** for placement; OP -/+ changes the same opacity
   shown in Studio. Reopen **Overview → Setup & quick guide** for link hints,
   opacity help and desktop shortcut examples.
5. Optional OBS: copy `obs-plugins\64bit\live-chat-overlay.dll` and
   `data\obs-plugins\live-chat-overlay\` into your OBS Studio install, restart
   OBS and add **Live Chat Overlay** as a source.

The Windows overlay binary exposes the same CLI through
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
global target display.

### Nix (Linux)

```bash
# Run Studio straight from the flake
nix run .

# Or build/install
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

nix develop --accept-flake-config
meson setup build
meson compile -C build

./bin/live-chat-studio
```

### First run in Studio

1. On first launch, the **Welcome to Live Chat Studio** dialog opens with a
   **Quick start guide** (how to use the app, link hints, opacity and
   per-system shortcuts) and every service and overlay off.
2. Switch on the services you use and paste their links (or add them later in
   **Channels**):
   - YouTube: `https://www.youtube.com/@your_handle` or
     `https://www.youtube.com/@your_handle/live` (a live video URL or handle
     also works; the channel must be live, otherwise the broker waits)
   - Twitch: `https://www.twitch.tv/your_username` or
     `https://www.twitch.tv/your_username/live` (a plain username also works)
   - Kick: `https://kick.com/your_slug` (a plain slug also works)
3. Switch on the overlays you use: **Chat**, **Alerts**, **Statistics**,
   **Widgets**. Press **Start selected overlays**, or **Save without
   starting**.
4. With overlays running, press **Edit all** (or your desktop shortcut) to move,
   resize, change opacity or close overlays. **OP -/+** changes the same
   background opacity shown in Studio's Chat style / Alerts / Statistics pages
   (5% steps), so both controls stay in sync. Right-drag resize detects the
   corner you pull and keeps the opposite corner fixed.
5. Use **Channels** for service switches and links, **Surfaces** for overlay
   selection and process control, and **Overview → Setup & quick guide** to
   reopen the guide and setup choices any time.

You can also launch individual overlays directly:

```bash
./bin/live-chat-overlay          # chat overlay
./bin/live-chat-alerts           # alert overlay
./bin/live-chat-stats            # statistics overlay
./bin/live-chat-widget counter-1 # one widget by ID from widgets.conf
./bin/live-chat-broker           # shared broker (auto-started by overlays)
./bin/live-chat-media            # legacy standalone media overlay CLI
```

Any overlay automatically starts the shared broker if none is running; the
broker exits shortly after the last overlay disconnects.

## Live Chat Studio guide

The header contains the master overlay switch (top-left, unlabeled), **Edit
all** for placement mode, **Apply changes**, and the menu with **About** and
**Open configuration folder**. Unsaved config edits show **Apply changes *** and
are guarded when closing.

| Page | What it is for |
| --- | --- |
| **Overview** | Live service/broker status, configured channel rows, setup assistant, placement/hide-show, alert test, history and recent chat |
| **Surfaces** | Choose which overlays belong to the service (chat, alerts, statistics, widgets) and start/stop them; edit mode; hide/show; reset positions; shared broker state and worker reload |
| **Channels** | Per-service switches for YouTube, Twitch and Kick with live linked/off descriptions; links; target display output |
| **Chat style** | Font size, UI scale and background opacity for the chat overlay |
| **Alerts** | Queue skip/clear and test alerts; duration, style, accent colors; event filters; per-event images and sounds; TTS |
| **Statistics** | Style, counter scope, per-platform metric switches and goals; stream session start/end/reset; reset all counters |
| **Widgets** | Add, configure, place, pause/reload, toggle loop/privacy and remove widgets; per-widget display and layer |
| **History & files** | Open chat/alerts history, copy/open the application log file, export/import configuration bundles, open config/state/cache folders, check/install app updates, About |

**Apply changes** writes `config.conf` and `widgets.conf` and reloads styles
live without reconnecting chat unless a stream link changed. Widget fields save
immediately and reload only that widget. Changing the global target output
restarts overlays so surfaces are recreated on the new monitor; changing a
widget's **Display** restarts that widget only.

Useful Studio options:

```bash
./bin/live-chat-studio --page alerts       # open directly to a page
./bin/live-chat-studio --history alerts    # open alerts history directly
./bin/live-chat-studio --check-updates     # print latest release / detected port and exit
```

Valid `--page` values: `overview`, `surfaces`, `channels`, `chat`,
`alerts`, `stats`, `widgets`, `data`.

## Widgets and embedded video

### Widget types

| Type | What it shows | Key fields |
| --- | --- | --- |
| `counter` | Manual integer with −/+ controls in edit mode, or any Statistics counter (`stat_source` + `counter_platform`) | `stat_source`, `counter_platform` |
| `stopwatch` | Elapsed time with start/pause/reset | none |
| `text` | Static wrapped text | `text`, `font_family`, `text_align`, `text_color`, `text_shadow` |
| `image` | Image/GIF media with contain fit | `image_path` |
| `countdown` | Remaining time, stops at zero | `countdown_seconds` |
| `clock` | Live local time and date | none |
| `goal` | Progress bar (`current / target`) for Subs, Gifts, Raids, Super Chats, Likes, Live views or Chats, per platform or combined | `counter_source`, `counter_platform`, `goal` |
| `ticker` | Latest chat or alert history lines | `counter_source` |
| `video` | Embedded local/URL video with media controls | `video_source`, `video_opacity`, `video_fit`, `video_loop` |

Every widget has its own `title`, `show_title`, `title_pos` (`above`,
`below`, `before`, `after`), `title_align`, `opacity`, `corner_radius`,
`font_size`, `scale`, `layer`, `privacy` and `output_name` (display override;
empty uses the global Channels display). `corner_radius` is in logical pixels
(0–128; Studio exposes 0–64); set it to `0` for square corners. The embedded
`video` widget defaults to `0` so the full video frame is visible without its
corners cut; other widget types default to `12`. Each surface has its own
geometry file and runtime state.

The old window/region capture PiP widget was removed in 0.6.0. Existing
`type=pip` widget configs are migrated to `video`; old `pip_source`/`pip_fit`/
`pip_opacity`/`pip_loop` keys are read as fallbacks and rewritten as
`video_*` on the next Studio save. A migrated source that is not a video path
or URL shows a clear error instead of attempting capture.

### Embedded video sources

- **Local file:** `/home/me/clip.mp4` or `file:///home/me/clip.mp4`
- **Direct URL:** `https://example.com/clip.mp4`, HLS `.m3u8`, RTSP/RTMP URL
- **Optional prefix:** `video:/path/or/url` is still accepted but no longer
  required.
- Requires `ffmpeg` and `ffprobe` on `PATH`. Playback is video-only/silent.
  Local files loop by default; turn off **Loop video** in Studio or run
  `live-chat-widget ID toggle-video-loop` to stop on the last frame and replay
  with Play.

### Embedded video controls and behaviour

- **Edit mode media bar:** play/pause, −10s and +10s skip, current/total time,
  draggable seek timeline with live preview, and privacy from the top controls.
  Pause freezes the frame; Reload restarts playback.
- **Opacity and fit:** `video_opacity` controls video content transparency
  separately from panel `opacity`; `video_fit` is `contain` (default, full
  frame) or `cover`.
- **Corners:** set **Corner radius (px)** to `0` in Studio (or run
  `live-chat-widget ID set-corner-radius 0`) for square corners and the full
  video frame. A non-zero radius clips the widget and video to rounded
  corners; new `video` widgets start at `0`.
- **Aspect ratio:** video widgets adjust to the loaded video's aspect ratio and
  keep it while resizing. Right-drag resize from any corner keeps the opposite
  corner fixed, and for video preserves the ratio.
- **Privacy:** `privacy=true` clears the widget's OBS source mirror to
  transparent. On Windows it also excludes the window from screen capture with
  `WDA_EXCLUDEFROMCAPTURE`. Linux desktop-capture exclusion is not
  standardized; use the OBS source mirror for stream-safe private widgets.
- **Layer:** `overlay` (default layer-shell overlay), `top`, `bottom` or
  `background`. Wayland applies the exact layer-shell layer; Windows maps
  top/overlay to always-on-top and bottom/background to lowered; X11 raises or
  lowers the override-redirect window.

## Multiple displays

Every overlay is placed on **one** display at a time. By default it uses the
global **Channels → Target output / monitor** setting (empty = first/primary
output). Each widget can override that with **Widgets → Display** (or
`output_name=` in `widgets.conf`).

- Positions and sizes are logical coordinates relative to that display's
  top-left corner; dragging clamps inside the chosen display.
- Wayland layer-shell surfaces are bound to an output at creation, so changing
  a widget's Display (or the global output) restarts the widget or overlays on
  the new monitor. Windows and X11 behave the same way.
- Each widget uses its selected monitor's scale factor; moving it to a
  higher-DPI monitor keeps its logical size and renders at that monitor's scale.
- Dragging a window across monitor boundaries is intentionally not supported;
  use the Studio Display selector to move it. If a saved display is missing,
  the overlay logs a warning and falls back to the primary/first output.

## OBS Studio source plugin

For a camera-only or mixed OBS scene you do not need display capture: add the
native **Live Chat Overlay** source to OBS and pick which overlay it should
show.

```bash
# Build and install for the current user
./scripts/install-obs-plugin.sh

# Restart OBS, then add:
#   Sources + > Live Chat Overlay
#   Overlay: Chat overlay / Alerts overlay / Statistics overlay / Widget / Media
#   Widget ID: counter-1 (when Overlay is Widget)
```

How it works:

- Every overlay process mirrors its rendered frame into per-surface shared
  memory: `$XDG_RUNTIME_DIR/live-chat-obs-*.shm` on Linux and a Win32 named
  mapping `Local\live-chat-obs-<surface>` on Windows.
- The OBS source plugin reads that frame and draws it as a transparent source
  with libobs — no screen capture, no browser source and no extra platform
  connection.
- On Windows, copy `obs-plugins\64bit\live-chat-overlay.dll` into
  `<OBS install>\obs-plugins\64bit\` and
  `data\obs-plugins\live-chat-overlay\` into
  `<OBS install>\data\obs-plugins\live-chat-overlay\`, then restart OBS.
- Start overlays from **Live Chat Studio** as usual. Keep the overlay service
  running while OBS uses the source.
- **Hide / Show** hides overlays from your desktop but keeps sending frames to
  OBS. This is useful for camera-only scenes.
- Add one source per surface. If you also use a screen-share scene with
  on-screen overlays, do not include the OBS sources in that scene too or you
  will double-render them.
- Changing a source's Overlay or Widget ID reconnects automatically. The
  plugin tracks overlay restarts and clears the picture when the service stops.
- A private widget clears its mirror, so its OBS source renders transparent.

## Configuration and files

On Linux all XDG environment variables (`XDG_CONFIG_HOME`, `XDG_STATE_HOME`,
`XDG_CACHE_HOME`, `XDG_RUNTIME_DIR`) are respected. On Windows the same
layout lives under `%USERPROFILE%\.config`, `%USERPROFILE%\.local\state`
and `%USERPROFILE%\.cache`; the runtime directory is replaced by
deterministic loopback TCP ports.

| Path | Purpose |
| --- | --- |
| `~/.config/live-chat-overlay/config.conf` | Global links, styles, alert/media/stats settings |
| `~/.config/live-chat-overlay/widgets.conf` | Widget definitions, styles, privacy/layer/display settings |
| `~/.config/live-chat-overlay/*-geometry.conf` | Position and size per overlay/widget |
| `~/.local/state/live-chat-overlay/counters.conf` | All-time statistics counters |
| `~/.local/state/live-chat-overlay/session.conf` | Current stream-session counters |
| `~/.local/state/live-chat-overlay/sessions.tsv` | Archived stream sessions |
| `~/.local/state/live-chat-overlay/comments.history.tsv` | Last 1000 chat messages (written by the broker) |
| `~/.local/state/live-chat-overlay/alerts.history.tsv` | Last 100 special alerts (written by the broker) |
| `~/.local/state/live-chat-overlay/widget-<id>.conf` | Widget runtime state |
| `~/.local/state/live-chat-overlay/live-chat-studio.log` | Shared application log for Studio, overlays, widgets and broker (versioned session headers, timestamps, errors) |
| `~/.cache/live-chat-overlay/emotes/` | Downloaded emote images |
| `~/.cache/live-chat-overlay/media/` | Downloaded URL media |

See [docs/CONFIGURATION.md](docs/CONFIGURATION.md) for every config key,
default and legacy fallback.

### Log file and reporting issues

The shared log file is `~/.local/state/live-chat-overlay/live-chat-studio.log`
(`%USERPROFILE%\.local\state\live-chat-overlay\live-chat-studio.log` on
Windows). Every Studio, overlay, widget and broker session appends a timestamped
header with the app version, followed by diagnostics and errors, so logs from
older and newer versions can be compared. The file is never truncated
automatically.

In Studio open **History & files → Application log file** and press **Copy**
to paste the log into a GitHub issue, or **Open** to attach the file. When
reporting a problem, include the app version, what you were doing, and the
most recent log section (or the whole file). Remove any stream links or other
sensitive values from the log before posting it publicly.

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
Control commands travel over the same local IPC, keeping the CLI and Studio
simple and scriptable. Studio performs no network access; it launches overlays
and sends commands through the bundled launcher binaries.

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
./bin/live-chat-widget video-1 toggle-video-pause
./bin/live-chat-widget video-1 toggle-video-loop
./bin/live-chat-widget video-1 reload-video
./bin/live-chat-widget video-1 toggle-privacy
./bin/live-chat-widget video-1 set-layer top
./bin/live-chat-widget video-1 set-corner-radius 0   # square corners, full video
./bin/live-chat-widget counter-1 toggle-edit
./bin/live-chat-widget-slot 1 reset      # reset 1st widget slot regardless of type
./bin/live-chat-widget-slot 1 toggle     # toggle slot 1 if it is a timer
```

Full command reference: [docs/CLI.md](docs/CLI.md).

## In-app updates

**History & files → App updates** (or the header menu **Check for updates**)
checks GitHub Releases on demand. Nothing is sent automatically; only the
manual Check button contacts the GitHub API. The updater detects the install
port and selects the matching release asset:

| Port | Update action |
| --- | --- |
| Windows portable ZIP | Downloads the ZIP, replaces the app folder after Studio exits and relaunches it |
| Debian / Ubuntu `.deb` | Downloads the amd64 package and installs it with `pkexec apt-get` |
| Fedora / openSUSE `.rpm` | Downloads the x86_64 RPM and installs it with `pkexec dnf` / `zypper` |
| Arch Linux package | Downloads the x86_64 pkg.tar.zst and installs it with `pkexec pacman -U` |
| AppImage (when published) | Downloads the new AppImage and replaces the running file |
| Nix / NixOS | Builds `github:mrashieee/live-chat-studio` and updates the `live-chat-overlay` profile entry |
| Flatpak / source checkout | Shows the release page and the appropriate manual update command |

For package-manager ports a system authentication dialog may appear. After a
successful install, use **Restart Studio**. `live-chat-studio --check-updates`
prints the current version, detected port, latest tag and selected asset
without changing anything.

## Optional desktop shortcuts

Global keyboard shortcuts are **not installed by this repository**; bind the
commands in your compositor or window manager if you want them. The built-in
**Setup & quick guide** also lists these examples. Useful commands:

| Command | Action |
| --- | --- |
| `live-chat-overlay toggle-edit-all` | Toggle edit mode on all overlays and widgets |
| `live-chat-overlay edit-on` / `edit-off` | Explicitly enable/disable edit mode for one overlay (use `--alerts`, `--stats`, or `live-chat-widget ID`) |
| `live-chat-overlay edit-on-all` / `edit-off-all` | Explicitly enable/disable edit mode on every overlay and widget |
| `live-chat-overlay toggle-visibility-all` | Hide/show all overlays and widgets |
| `live-chat-overlay toggle-visibility` / `live-chat-alerts toggle-visibility` / `live-chat-stats toggle-visibility` | Hide/show one overlay while it keeps running and updating counters |
| `live-chat-overlay opacity-down` / `opacity-up` | Lower/raise chat panel opacity by 5% |
| `live-chat-alerts opacity-down` / `opacity-up` | Lower/raise alerts panel opacity by 5% |
| `live-chat-stats opacity-down` / `opacity-up` | Lower/raise stats panel opacity by 5% |
| `live-chat-studio` | Open Live Chat Studio |

`opacity-up` / `opacity-down` take an optional percent step, for example
`live-chat-overlay opacity-down 10`.

Examples by desktop:

```kdl
# Niri (config.kdl)
binds {
    Mod+Alt+E       { spawn "live-chat-overlay" "edit-on-all"; }
    Mod+Alt+Shift+E { spawn "live-chat-overlay" "edit-off-all"; }
    Mod+Alt+Minus   { spawn "live-chat-overlay" "opacity-down"; }
    Mod+Alt+Equal   { spawn "live-chat-overlay" "opacity-up"; }
}
```

```ini
# Hyprland (hyprland.conf)
bind = SUPER ALT, E, exec, live-chat-overlay edit-on-all
bind = SUPER ALT SHIFT, E, exec, live-chat-overlay edit-off-all
bind = SUPER ALT, minus, exec, live-chat-overlay opacity-down
bind = SUPER ALT, equal, exec, live-chat-overlay opacity-up
```

```text
# Sway (~/.config/sway/config)
bindsym $mod+Alt+e exec live-chat-overlay edit-on-all
bindsym $mod+Alt+Shift+e exec live-chat-overlay edit-off-all
bindsym $mod+Alt+minus exec live-chat-overlay opacity-down
bindsym $mod+Alt+equal exec live-chat-overlay opacity-up
```

- **GNOME:** Settings → Keyboard → Custom Shortcuts → +, then use the command
  `live-chat-overlay opacity-down` (repeat for `opacity-up`).
- **KDE Plasma:** System Settings → Shortcuts → Custom Shortcuts → New → Global
  Shortcut → Command/URL, then enter `live-chat-overlay opacity-down`.
- **Windows 10/11:** Create a shortcut whose target is
  `live-chat-overlay.exe opacity-down` (or use your keyboard software), then
  assign the key in the shortcut's Properties. Repeat for `opacity-up`.

If a command is not on `PATH`, use its full path, for example
`~/.nix-profile/bin/live-chat-overlay`. On Windows, edit mode and placement use
the native layered window mouse events; desktop shortcuts remain optional.
`toggle-edit-all` and `toggle-visibility-all` discover running widget
processes by their runtime sockets, so independently launched widgets respond
too.

## Development and builds

```bash
nix develop --accept-flake-config
meson setup build
meson compile -C build
./scripts/check.sh   # compile, shell syntax, Python compile + backend tests
```

### Windows build

Native MSYS2/MinGW-w64 (recommended on Windows; run in an MSYS2 **MINGW64**
shell):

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

`packaging/windows/assemble.sh` bundles the compiled executables with MinGW
runtime DLLs (import-table closure), GSettings schemas, Adwaita icons,
GdkPixbuf loaders, font configuration and an embeddable Python runtime
(download the CPython embeddable zip for the same version and
`pip install --target ... requests websockets`; see
[packaging/windows/README.md](packaging/windows/README.md)). The same script
works with a cross-build directory on Linux. To include the Windows OBS plugin,
compile `src/obs/live-chat-overlay.cpp` against OBS Studio 33.1 headers and an
import library for `obs.dll`, then pass the DLL as `OBS_PLUGIN_DLL` to
`assemble.sh`.

### Source layout

```text
backend/live_chat_backend/   broker, config, protocol, history, emotes, platforms
src/overlay/                 overlay executable modules (Wayland, X11 and Win32 backends)
src/overlay/win32.cpp        Windows layered window, edit-mode input, DPI/monitor selection
src/overlay/pip.cpp          embedded video playback, media controls, aspect lock
src/common/winenv.hpp        runtime environment setup for the Windows package
src/studio/                  Adwaita Studio modules
src/obs/                     native OBS source plugin and shared frame-mirror header
bin/                         source-checkout wrappers and helper scripts
data/                        desktop entry, AppStream metadata, app icon and Windows RC
packaging/                   installed launcher template and Windows packaging scripts
scripts/                     checks and OBS plugin installer
tests/                       offline backend regression tests
docs/                        architecture, install, CLI, configuration, screenshots
protocols/                   wlr-layer-shell, xdg-shell, wlr-screencopy and relative-pointer XML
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

See [CHANGELOG.md](CHANGELOG.md) for release history,
[docs/INSTALL.md](docs/INSTALL.md) for distro-specific dependencies, and
[CONTRIBUTING.md](CONTRIBUTING.md) before opening a pull request. Read
[DESIGN.md](DESIGN.md) before changing Studio UI; architecture details are in
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md). Background research:
[comparative UX notes](research/2026-12-29-multiplatform-chat-overlay-ux.md)
and [Windows/X11 platform notes](research/2026-12-30-platform-support-windows-x11.md).

## Verification

- `./scripts/check.sh` passes: Python compilation, shell syntax, backend tests
  and C++ compilation.
- `nix build .#` succeeds.
- Windows cross-compile succeeds and the portable package can be assembled
  with `packaging/windows/assemble.sh`.
- Development verification under Wine + Xvfb covers Studio startup/stop,
  overlay modes, bundled Python broker, fake chat, alerts demo, media, widget
  IPC, hide/show, OBS mirror updates while hidden and the Windows OBS plugin
  DLL against OBS 33.1 API stubs.
- Embedded-video verification covers video playback, pause/resume, ±10s skip,
  timeline seek, loop on/off, aspect lock, corner resize and privacy mirror
  clearing on Linux Xvfb.
- Real Windows 10/11 hardware, real multi-monitor hardware and the OBS GUI
  remain manual QA steps; report platform-specific issues on the issue tracker.

## Known limitations

- **Wayland:** requires a compositor implementing `wlr-layer-shell`
  (Niri, Hyprland, Sway, River and similar). GNOME/Mutter and KDE Plasma do not
  implement it directly; use a compatible compositor, nested session or X11/
  XWayland with the X11 backend.
- **X11:** transparent overlays require a compositing manager; a warning is
  logged when none is detected. Output selection uses XRandR when available
  (falling back to the full X screen), and scale comes from
  `LIVE_CHAT_OVERLAY_X11_SCALE`, `GDK_SCALE` or `Xft.dpi` (integer 1–4,
  default 1).
- **Windows:** the package is exercised under Wine + Xvfb in development; real
  Windows hardware, DPI edge cases and the OBS GUI should be tested manually.
  Global keyboard shortcuts are not installed.
- **Chat endpoints:** platform chat access uses public/undocumented endpoints
  (YouTube InnerTube, Twitch IRC, Kick web realtime) and can change without
  notice.
- **Multi-monitor:** changing the global output or a widget's Display restarts
  the affected surfaces. Dragging across display boundaries is intentionally
  not supported. Missing display names fall back with a warning.
- **Embedded video:** requires `ffmpeg` and `ffprobe` on `PATH` and is
  video-only; audio is not routed into the overlay. Window/region capture was
  removed in 0.6.0 because native Wayland windows cannot be captured reliably
  by Niri; use a video file/URL or a dedicated recorder instead.
- **Privacy:** per-widget privacy clears the OBS source mirror on all
  platforms; Windows additionally excludes private widgets from screen capture
  with `WDA_EXCLUDEFROMCAPTURE`. Linux desktop screen-capture exclusion is not
  standardized.
- **Studio rendering:** defaults to GTK's Cairo renderer
  (`GSK_RENDERER=cairo`) to avoid tiny white speckle artifacts from the GL
  renderer on some Wayland/Mesa setups. Set a different `GSK_RENDERER` before
  launching Studio to override it. Windows uses Pango's fontconfig/FreeType
  Cairo backend for consistent text rendering.
- **Audio/TTS:** alert sounds use `pw-play`, `paplay` or `mpv` on Linux and
  PowerShell `MediaPlayer` on Windows; spoken alerts use `spd-say` on Linux
  and PowerShell `System.Speech` on Windows.
- **External integration:** clipboard privacy and KDE/Noctalia integration
  live in the separate `rashix` NixOS configuration, not this repository.

## AI disclosure

Substantial portions of the code, tests, documentation and packaging in this
repository were written with AI coding assistance (OpenCode / DeepSeek) and
reviewed, live-tested and directed by the maintainer. See
[AI_DISCLOSURE.md](AI_DISCLOSURE.md) for details. AI-generated code can contain
mistakes; run the checks and test on your compositor/OBS setup before relying
on it for a stream.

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
