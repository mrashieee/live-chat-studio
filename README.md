# Live Chat Overlay

A project-local, click-through live chat and stream overlay suite for Wayland
compositors that support `wlr-layer-shell` (Niri, Hyprland, Sway, River, ...).
It connects to YouTube Live, Twitch and Kick chat, renders a unified Adwaita
control room (**Live Chat Studio**), and places independent overlay surfaces on
top of your stream or desktop.

Built for NixOS and developed in a reproducible Nix dev shell. No global
packages are required.

## Features

- **Live chat overlay** for YouTube Live, Twitch and Kick in one feed.
  - Twitch, Kick and YouTube custom emoji are downloaded, cached and rendered as
    images, including animated GIF emotes.
  - Platform icons, highlighted Super Chats / subs / gifts / bits, dynamic text
    wrapping and 1000-message scrollback.
- **Event alerts overlay**
  - Queues subs, resubs, gifts, raids, bits, Super Chats, memberships and
    announcements; shows one alert at a time with `+N queued`.
  - Fade/slide transitions, optional per-type GIF/image, per-type sound files
    (with a default fallback) and spoken TTS alerts.
  - Queue controls (skip, clear, test one event type) and 100-alert history.
- **Statistics overlay**
  - Platform-separated sections for YouTube, Twitch and Kick, identified in the
    overlay by their logos. A section appears only while that platform's link
    is configured in Studio.
  - YouTube: Subscribers, Gifted Memberships, Super Chat, Likes, Comments.
    Twitch/Kick: Subs, Gifts, Raids, Comments. Each platform's counters have
    their own show switches and goals; values with a goal display as
    `current / target` with a progress bar. Likes come from the YouTube live
    watch page.
  - Studio shows separate YouTube, Twitch and Kick statistics groups, shown or
    hidden as the corresponding link is present.
  - All-time totals, current stream session, or both. End a session to archive
    it to `sessions.tsv`.
- **Overlay Maker** for independent placeable widgets:
  counter, stopwatch, static text, Media (image/GIF), countdown, clock, progress
  goal (including Subs and Likes sources) and recent-event ticker. Media is
  managed as a widget rather than a fixed overlay process.
- **Live Chat Studio** (GTK4 / libadwaita)
  - Tabbed UI: Overlays, Chat, Alerts, Stats, Widgets and Data.
  - Overlay processes use on/off switches for Chat, Alerts and Statistics.
  - Stream links, output selector, styles, alert filters/presentation, counters
    and sessions, widget maker, history viewers, config export/import.
  - Apply styles live without reconnecting chat.
- **Shared chat broker**
  - One process connects to YouTube/Twitch/Kick and fans messages out to every
    overlay, so chat, alerts and statistics do not each open duplicate
    connections.
- **Wayland-native placement**
  - Click-through by default. Edit mode supports left-drag move, right-drag
    resize, opacity +/- and close.
  - Multi-output selection and HiDPI buffer scale.
- **Light-background readability**
  - A small black glyph outline on all overlay fonts, so white/colored text
    remains visible on white or busy backgrounds even at low panel opacity.
- **Privacy-minded defaults**
  - Overlay state stays in XDG config/state/cache directories.

## Requirements

- Linux with a Wayland compositor implementing `wlr-layer-shell`.
- Nix with flakes enabled (for the included dev shell).
- A NixOS/Home Manager style setup is optional; any Wayland session can launch
  the scripts in `bin/`.

The repository includes a NixOS configuration in this workspace that wires up
Niri keybinds and a desktop entry, but the overlay itself is standalone.

## Quick start

```bash
cd ~/Work/live-chat-overlay

# Build the C++ binaries inside the project dev shell
nix develop --accept-flake-config -c bash -c 'meson setup build && meson compile -C build'

# Open Live Chat Studio (tabs: Overlays, Chat, Alerts, Stats, Widgets, Data)
./bin/live-chat-studio

# Or start/stop individual overlays
./bin/live-chat-overlay          # chat overlay
./bin/live-chat-alerts           # alert overlay
./bin/live-chat-stats            # statistics overlay
./bin/live-chat-media            # legacy standalone media overlay (use Media widget in Studio)
./bin/live-chat-broker           # shared chat broker (auto-started by overlays)
```

Any running overlay automatically starts the shared broker if one is not already
running. The broker exits shortly after the last overlay disconnects.

### Default configuration paths

| Path | Purpose |
| --- | --- |
| `~/.config/live-chat-overlay/config.conf` | Global links, styles, alert/media/stats settings |
| `~/.config/live-chat-overlay/widgets.conf` | Overlay Maker widget definitions and per-widget styles |
| `~/.config/live-chat-overlay/*-geometry.conf` | Position and size per overlay/widget |
| `~/.local/state/live-chat-overlay/counters.conf` | All-time statistics counters |
| `~/.local/state/live-chat-overlay/session.conf` | Current stream-session counters |
| `~/.local/state/live-chat-overlay/sessions.tsv` | Archived stream sessions |
| `~/.local/state/live-chat-overlay/comments.history.tsv` | Last 1000 comments (written by the broker) |
| `~/.local/state/live-chat-overlay/alerts.history.tsv` | Last 100 special alerts (written by the broker) |
| `~/.local/state/live-chat-overlay/widget-<id>.conf` | Widget runtime state |
| `~/.local/state/live-chat-overlay/broker.log` | Broker log when auto-started by an overlay |
| `~/.cache/live-chat-overlay/emotes/` | Downloaded Twitch/Kick/YouTube emote images |
| `~/.cache/live-chat-overlay/media/` | Downloaded URL media |

All XDG environment variables (`XDG_CONFIG_HOME`, `XDG_STATE_HOME`,
`XDG_CACHE_HOME`, `XDG_RUNTIME_DIR`) are respected.

## How it works

```
YouTube Live ─┐
Twitch IRC  ─┼─► live-chat-broker (Python) ──newline-framed base64 records──► chat overlay
Kick realtime┘         │                                                       alerts overlay
                       ├─► history files (1000 comments / 100 alerts)          stats overlay
                       └─► shared by all overlays                             widgets / media
```

Each overlay is a separate small Wayland client process (`live-chat-overlay`
with a mode flag). They all connect to one local Unix socket exposed by the
broker. Overlay control is also done over Unix sockets, which makes the CLI and
Studio simple and scriptable.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for module boundaries, IPC
commands, broker lifecycle and protocol details.

## Using Live Chat Studio

Open Studio with:

```bash
./bin/live-chat-studio
```

The header bar has a master switch that turns the whole service on or off:
it starts or stops the chat, alerts and statistics overlays, every configured
widget and the shared chat broker.

Studio uses tabs across the top so each area has its own page:

1. **Overlays** – edit/hide/show controls, Chat/Alerts/Statistics process
   switches and stream links (YouTube, Twitch, Kick, target Wayland output).
2. **Chat** – font size, UI scale, feathered background opacity.
3. **Alerts** – duration, style, platform accent colors, event filters,
   per-event GIF/image, default and per-event sound files, TTS and queue
   controls.
4. **Stats** – style, counter scope, platform groups (YouTube, Twitch, Kick)
   with per-platform show toggles and goals. A group only appears when its
   stream link is filled in on the Overlays tab; the overlay shows the matching
   platform logo sections.
5. **Widgets** – overlay maker: add counters, timers, text, Media (image/GIF),
   clock, goal or ticker widgets; edit title position/alignment, visibility,
   type fields, per-widget opacity/font/scale; controls and remove. Media is
   added here as a widget instead of as a separate overlay process.
6. **Data** – comments/alerts history viewers and config export/import.

**Apply** saves `config.conf`/`widgets.conf` and sends a live style reload to
all overlays. It does **not** reconnect platform chat workers unless a stream
link changed. Widget fields save immediately and trigger a widget-only reload.

## Overlay Maker widgets

Widget types and their config fields:

| Type | What it shows | Special fields |
| --- | --- | --- |
| `counter` | Manual integer with +/- buttons in edit mode | none |
| `stopwatch` | Elapsed time with start/pause/reset | none |
| `text` | Static wrapped text | `text`, `font_family`, `text_align`, `text_color`, `text_shadow` |
| `image` | Media widget: local or URL image/GIF with contain fit | `image_path` |
| `countdown` | Remaining time, auto-stops at zero | `countdown_seconds` |
| `clock` | Live local time and date | none |
| `goal` | Dynamic progress bar (`current / target`) for Subs, Gifts, Raids, Super Chat, Likes or Comments | `counter_source`, `goal` |
| `ticker` | Latest history lines | `counter_source` = `comments` or `alerts` |

Every widget has its own `title`, `show_title`, `title_pos` (above, below,
before or after the value/text), `title_align` (left/center/right; aligns both
title and value for above/below positions and is disabled for before/after),
`opacity`, `font_size` and `scale`; it is a separate layer-shell surface with
its own geometry file and runtime state.

In edit mode, `counter` shows `-`/`+`, while `stopwatch` and `countdown`
show play/pause and reset buttons. Text widgets can pick a font family, alignment,
color and optional drop shadow/outline.

## CLI cheat sheet

Every command is available through the wrapper scripts. Run
`./bin/live-chat-overlay --help` for the full list.

```bash
# Placement and visibility
./bin/live-chat-overlay toggle-edit-all
./bin/live-chat-overlay --alerts toggle-edit
./bin/live-chat-overlay toggle-visibility-all
./bin/live-chat-overlay reset-geometry-all
./bin/live-chat-overlay reload-style-all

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
./bin/live-chat-widget stopwatch-1 reset-stopwatch
./bin/live-chat-widget countdown-1 toggle-countdown
./bin/live-chat-widget countdown-1 reset-countdown
./bin/live-chat-widget counter-1 toggle-edit
./bin/live-chat-widget-slot 1 reset             # reset 1st widget slot regardless of type
./bin/live-chat-widget-slot 1 toggle            # toggle slot 1 if it is a timer

# Media and broker
./bin/live-chat-overlay --media refresh-media
./bin/live-chat-overlay --media clear-media-cache
./bin/live-chat-overlay broker-status
./bin/live-chat-overlay broker-reload
./bin/live-chat-overlay stop-broker
```

## Keyboard shortcuts

These are wired in the Niri configuration in
`~/Projects/rashix/home/niri.nix`:

| Shortcut | Action |
| --- | --- |
| `Mod+E` | Toggle edit mode on all overlays and widgets |
| `Mod+Alt+E` | Hide/show all overlays and widgets |
| `Mod+Alt+L` | Open Live Chat Studio |
| `Mod+Alt+Shift+1/2/3` | Reset overlay-maker widget slot 1/2/3 |
| `Mod+Alt+Shift+T` | Toggle (start/pause) slot 1 if it is a stopwatch/countdown |

Run `sudo nixos-rebuild switch --flake ~/Projects/rashix#rashix` after pulling
Niri config changes.

## Configuration

See [docs/CONFIGURATION.md](docs/CONFIGURATION.md) for all `config.conf` and
`widgets.conf` keys, defaults and examples.

## Development

```bash
nix develop --accept-flake-config
meson setup build
meson compile -C build
```

Source layout (C++ overlay and Studio are split by responsibility; Python
backend is a package):

```
backend/live_chat_backend/   broker, config, protocol, history, emotes, platforms
src/overlay/                 Wayland overlay executable modules
src/studio/                  Adwaita Studio modules
bin/                         user-facing wrappers and helper scripts
docs/                        architecture and configuration reference
protocols/                   wlr-layer-shell and xdg-shell XML protocols
```

Please see [CONTRIBUTING.md](CONTRIBUTING.md) before opening a pull request.

## Known limitations

- `wlr-layer-shell` is required. GNOME/Mutter and KDE Plasma do not implement it
  directly; use a compatible compositor or nested session.
- Platform chat access uses public/undocumented web endpoints (YouTube
  InnerTube, Twitch IRC, Kick web realtime). They can change without notice.
- Studio shows the configured output list from `niri msg outputs`; on other
  compositors the automatic first-output option is still available.
- Changing the target output requires restarting the overlays to recreate their
  layer surfaces.
- Alert TTS uses `spd-say`; alert sounds use `pw-play`, `paplay` or `mpv` when
  available.
- Clipboard privacy and KDE/Noctalia integration live in the separate
  `rashix` NixOS configuration, not in this repository.

## License

MIT. See [LICENSE](LICENSE).
