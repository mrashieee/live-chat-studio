# Live Chat Overlay

Source: https://github.com/mrashieee/live-chat-studio

A native Linux overlay suite for streamers: unified live chat from **YouTube
Live, Twitch and Kick**, animated event alerts, per-platform statistics, and a
placeable widget builder — drawn directly on your desktop as click-through
surfaces. Uses Wayland layer-shell on compositors that support it, and a native
X11 ARGB window on X11 desktops. Optional native OBS source plugin for
camera-only scenes, no browser source, no account login.

**Live Chat Studio** is the companion GTK4/libadwaita control room. It is a
local desktop app that connects the channels, edits styles and widgets, and
turns the whole overlay service on or off from one header switch.

![Live Chat Studio control room](docs/screenshots/control-room.png)

Built for NixOS and developed in a reproducible Nix dev shell. Free and open
source under the MIT license.

## Watch the promo

| 16:9 master — 30 s | 9:16 vertical cut — 30 s |
| --- | --- |
| [![Play the 16:9 Live Chat Studio promo](media/promo/poster-16x9.png)](media/promo/live-chat-studio-promo-16x9.mp4) | [![Play the 9:16 Live Chat Studio promo](media/promo/poster-9x16.png)](media/promo/live-chat-studio-promo-9x16.mp4) |

[Watch / download 16:9 MP4](media/promo/live-chat-studio-promo-16x9.mp4) ·
[Watch / download 9:16 MP4](media/promo/live-chat-studio-promo-9x16.mp4) ·
[Looping preview GIF](media/promo/preview.gif)

Platform-support ad (Wayland + X11 + OBS):
[16:9 poster](media/promo/platforms-16x9.png) ·
[9:16 poster](media/promo/platforms-9x16.png)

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
  widget is its own independent layer surface with saved position and state.
- **Live Chat Studio**: a sidebar control room with an Overview dashboard,
  Surfaces, Channels, Chat style, Alerts, Statistics, Widgets and History &
  files pages. Apply styles live without reconnecting chat; the header master
  switch starts or stops every overlay, widget and the shared broker.
- **Native OBS Studio source plugin** (optional): render chat, alerts,
  statistics and widgets directly inside OBS scenes without screen capture.
  Built from `src/obs/` and installed with `./scripts/install-obs-plugin.sh`.
- **Shared Python broker**: one local process connects to each configured
  platform and fans messages out to every overlay, so chat, alerts and
  statistics never open duplicate connections.
- **Privacy-minded by default**: public chat endpoints only, no accounts, no
  telemetry, local-only IPC over Unix sockets. State stays in XDG directories.
- **Native desktop placement**: click-through by default on both Wayland and
  X11. Edit mode supports left-drag move, right-drag resize, opacity +/- and a
  close button. Wayland uses layer-shell for multi-output and HiDPI scaling;
  X11 uses a 32-bit ARGB override-redirect window with XRandR output selection
  and Xft.dpi / GDK_SCALE-aware rendering.
- **Readable over anything**: a small black glyph outline on overlay text keeps
  white/colored text legible on white or busy backgrounds at low opacity.

### What it is not

- It is **read-only** — it shows chat and events; it does not send messages.
- It is **not** an OBS/browser overlay — it uses `wlr-layer-shell` directly
  on Wayland, or an override-redirect ARGB window on X11. On Wayland use a
  compositor that implements layer-shell (Niri, Hyprland, Sway, River and
  similar). On X11 a compositing manager is required for transparent alpha.
- It is **not a cloud service** — Studio makes no network requests; only the
  local Python broker talks to public platform endpoints.

## Screenshots

| Surfaces | Widgets |
| --- | --- |
| ![Overlay surfaces page](docs/screenshots/surfaces.png) | ![Widget builder page](docs/screenshots/widgets.png) |

## Requirements

- Linux desktop: Wayland on a compositor with `wlr-layer-shell`, or X11 with a
  compositing manager. The backend is picked automatically; override with
  `LIVE_CHAT_OVERLAY_BACKEND=wayland` or `x11` if needed.
- Build tools and libraries for your distribution, or [Nix](https://nixos.org/)
  with flakes enabled. Distro package lists and install steps are in
  [docs/INSTALL.md](docs/INSTALL.md). X11 support needs `libX11` and
  `libXfixes`, plus `libXrandr` for multi-monitor output selection; Meson
  builds the X11 backend when X11 + XFixes are found and enables XRandR when
  available.
- Windows is not supported in this release; see the
  [Windows feasibility roadmap](research/2026-12-30-platform-support-windows-x11.md).
- Python 3 with `requests` and `websockets` for the broker (bundled/wrapped by
  the Nix package and dev shell).
- Optional runtime tools, used only when the related feature is enabled:
  - OBS Studio (33+) — optional; only needed for the native OBS source plugin
  - `curl` — downloading URL media for alert images and Media widgets
  - `pw-play`, `paplay` or `mpv` — alert sounds
  - `spd-say` — spoken alerts (TTS)
  - `niri` — output discovery in Studio's output selector (other compositors
    can still use the automatic first-output option)
  - `tar` — config export/import bundles

The overlays and Studio are standalone processes; a NixOS/Home Manager setup
is optional. See [docs/INSTALL.md](docs/INSTALL.md) for Fedora, Debian/Ubuntu,
Arch, openSUSE and generic Meson instructions.

## Quick start

### Nix (recommended)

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
  per-surface shared-memory file under `$XDG_RUNTIME_DIR/live-chat-obs-*.shm`.
- The OBS source plugin reads that frame and draws it as a transparent source
  using libobs — no screen capture, no browser source, no extra connection.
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
| **Channels** | YouTube, Twitch, Kick links with live linked/not-linked descriptions; target display output (Wayland output selection; X11 uses the X screen) |
| **Chat style** | Font size, UI scale and background opacity for the chat overlay |
| **Alerts** | Queue skip/clear and test alerts; duration and style; platform accent colors; event filters; per-event images and sounds in expanders; TTS |
| **Statistics** | Style and counter scope; per-platform metric show switches and goals (groups appear only when that platform's link is set); stream session start/end/reset and counter reset |
| **Widgets** | Add a widget type and expand each widget to edit its title, content, style and live controls |
| **History & files** | Open chat/alerts history windows, export/import configuration bundles, open config/state/cache folders, About |

**Apply changes** writes `config.conf` and `widgets.conf`, then reloads styles
live without reconnecting chat unless a stream link changed. Widget fields save
immediately and reload only that widget. On Wayland, changing the target
output requires restarting overlays so their layer surfaces can be recreated on
the new output; the X11 backend targets the full X screen.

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
Each is a separate layer-shell surface with its own geometry file and runtime
state. In edit mode, counters show `-`/`+`, timers show play/pause and reset.
Media is added here as a widget rather than as a separate overlay process.

## Configuration and files

All XDG environment variables (`XDG_CONFIG_HOME`, `XDG_STATE_HOME`,
`XDG_CACHE_HOME`, `XDG_RUNTIME_DIR`) are respected.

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
`live-chat-overlay` binary, selected by mode. They connect to one local Unix
socket exposed by the broker. Control commands also travel over Unix sockets,
which keeps the CLI and Studio simple and scriptable. Studio itself performs no
network access; it launches overlays and sends CLI commands through `bin/`.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for module boundaries, IPC
commands, broker lifecycle and protocol details.

## CLI cheat sheet

Every command is available through wrapper scripts. Run
`./bin/live-chat-overlay --help` for the full list.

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
src/overlay/                 overlay executable modules (Wayland + X11 backends)
src/studio/                  Adwaita Studio modules
src/obs/                     native OBS source plugin and shared frame-mirror header
bin/                         source-checkout wrappers and helper scripts
data/                        desktop entry, AppStream metadata and app icon
packaging/                   installed launcher template
scripts/                     checks and OBS plugin installer
tests/                       offline backend regression tests
docs/                        architecture, install, CLI, configuration, screenshots
protocols/                   wlr-layer-shell and xdg-shell XML protocols
research/                    dated competitor/UX research notes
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
  default 1). The OBS source plugin works with either backend because it reads
  the shared-memory mirror, not the display server.
- Platform chat access uses public/undocumented web endpoints (YouTube
  InnerTube, Twitch IRC, Kick web realtime). They can change without notice.
- Studio shows the configured output list from `niri msg outputs` on Wayland;
  other Wayland compositors fall back to the automatic first output. On X11 it
  reads connected outputs from `xrandr --query` when available, otherwise the
  full X screen is used.
- Changing the target output requires restarting overlays to recreate their
  layer surfaces.
- Studio defaults to GTK's Cairo renderer (`GSK_RENDERER=cairo`) to avoid tiny
  white speckle artifacts from the GL renderer on some Wayland/Mesa setups.
  Export a different `GSK_RENDERER` before launching Studio to override it.
- Alert TTS uses `spd-say`; alert sounds use `pw-play`, `paplay` or `mpv` when
  available.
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

Core Live Chat Overlay is MIT — see [LICENSE](LICENSE). The optional OBS plugin
links `libobs` and is GPL-2.0-or-later — see [NOTICE.md](NOTICE.md) and
[LICENSES/GPL-2.0.txt](LICENSES/GPL-2.0.txt).
