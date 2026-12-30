# Architecture

## Process model

```
┌──────────────────────────────┐
│ live-chat-broker (Python)    │  one per desktop session
│  ├─ youtube_worker           │
│  ├─ twitch_worker            │
│  ├─ kick_worker              │
│  ├─ HistoryStore             │
│  └─ Unix socket clients      │
└──────────────┬───────────────┘
               │ newline-delimited base64 fields
   ┌───────────┼────────────┬──────────────────┐
   ▼           ▼            ▼                  ▼
 chat        alerts       stats          (ignored modes)
 overlay     overlay      overlay
```

Each overlay is its own process from the same `live-chat-overlay` binary, selected
by mode (`--alerts`, `--stats`, `--media`, `--widget ID`). Each owns a display
surface (Wayland layer-shell surface or X11 override-redirect ARGB window), an
IPC socket and a geometry file. Media and widget
overlays do not connect to the broker (goal/ticker widgets read files written by
the broker/stats overlay).

### Shared broker lifecycle

- An overlay connects to `$XDG_RUNTIME_DIR/live-chat-broker.sock`.
- If no socket is reachable, the first overlay spawns `bin/live-chat-broker`
  detached and logs its output to `~/.local/state/live-chat-overlay/broker.log`.
- `backend/live_chat_backend/broker.py` takes an exclusive file lock in
  `broker.lock`, so concurrent overlay starts cannot create duplicate brokers.
- The broker watches `config.conf`. When a stream link changes, it restarts its
  platform workers with a new generation; messages from old workers are ignored.
- When the last overlay disconnects, the broker waits 8 seconds and exits.

## Wire protocol

Overlay-facing records are one line per event:

```
base64(platform) TAB base64(kind) TAB base64(author) TAB base64(text) TAB base64(badge)
```

- `platform`: `yt`, `tw`, `kk`, or `info` for local notices.
- `kind`: `chat`, `superchat`, `sub`, `bits`, or `system`.
- `badge`: event detail such as `SUB`, `RESUB`, `GIFT`, `RAID`, `MEMBER`,
  `ANNOUNCE`, `$9.99`, or `500 bits`.
- Emote tokens inside `text` use `\x01<cache_id>\x02`. The overlay resolves the
  ID to `~/.cache/live-chat-overlay/emotes/<cache_id>.png` and renders the image
  (PNG/JPEG/WebP/GIF supported through GdkPixbuf).

History files use a timestamp column followed by the same five base64 fields.

## C++ overlay modules (`src/overlay/`)

| File | Responsibility |
| --- | --- |
| `overlay.hpp` | Shared runtime state, data structures, constants and module API |
| `main.cpp` | Mode parsing, CLI command dispatch, startup and shutdown |
| `config.cpp` | XDG paths, geometry load/save/reset, config parsing/writing, mode style, edit control geometry |
| `storage.cpp` | Base64 codec, all-time counters, stream sessions and archive |
| `broker.cpp` | IPC sockets, CLI forwarding, broker spawning/reconnect, incoming event routing, socket command handling |
| `wayland.cpp` | Wayland layer-shell setup, output selection/HiDPI scale, pointer handling/drag, edit mode, event loop |
| `x11.cpp` | X11 ARGB override-redirect window, XFixes input shaping, XRandR output selection, Xft.dpi/GDK_SCALE scale, compositor check, pointer/drag handling, hide/show, X11 poll loop |
| `render.cpp` | Frame composition, feathered panel, edit controls, Wayland SHM buffers / X11 image presentation, OBS mirror publish |
| `obs_mirror.cpp` | Per-surface shared-memory frame mirror (`live-chat-obs-*.shm`) for the OBS plugin |
| `chat.cpp` | Pango markup/layout for messages, emote shapes, chat scrolling renderer, message card art |
| `emojis.cpp` | Emote cache loading and GIF frame timing |
| `alerts.cpp` | Alert filtering, queue, fade/slide transition, images, sound/TTS, queue commands, alert renderer |
| `stats.cpp` | Statistics rows, goals/progress bars and scope formatting |
| `media.cpp` | URL media download/cache, image decode/animation, media renderer, alert image animation |
| `widgets.cpp` | Widget config/state, counters/stopwatches/countdowns, text/image/clock/goal/ticker renderers |

The modules share the state declared inline in `overlay.hpp`. No module starts
threads; all rendering and IPC handling happens on the single active backend
poll loop (Wayland or X11).
Slow work (platform networking) is isolated in the Python broker, and media
downloads happen in a short-lived `curl` child before decode.

### Backend selection

`LIVE_CHAT_OVERLAY_BACKEND` selects `auto` (default), `wayland`, or `x11`.
Auto prefers Wayland when a Wayland session is present, otherwise X11 when
`DISPLAY` is set; if Wayland setup fails it falls back to X11 when available.
Wayland requires `wlr-layer-shell`; X11 requires the XFixes extension and a
32-bit TrueColor ARGB visual (transparency needs a compositing manager; the
backend warns when `_NET_WM_CM_S<screen>` has no owner). X11 output selection
uses XRandR when available (falling back to the full X screen), and X11 scale
is read from `LIVE_CHAT_OVERLAY_X11_SCALE`, `GDK_SCALE` or `Xft.dpi`
(integer 1–4).

### Rendering pipeline

1. The active event loop receives display events (Wayland protocol events or
   X11 events on the X connection), overlay IPC and broker socket data.
2. `request_render()` sets a flag; rendering is rate-limited to ~80 fps.
3. `render()` draws the frame with Cairo at the active backend's scale. Wayland
   allocates a `wl_shm` buffer scaled by the output scale and commits the
   layer surface. X11 renders into a scale-aware image buffer and presents it to
   the override-redirect 32-bit window with `XPutImage`.
4. Both paths publish the same ARGB frame to the OBS shared-memory mirror
   before presenting or hiding.
5. Hidden Wayland overlays commit a fully transparent frame once; hidden X11
   windows are unmapped. Click-through sets an empty input region (Wayland
   `wl_region` or XFixes `ShapeInput`); edit mode clears it and enables pointer
   input so drag/resize/controls work.

### IPC commands

Overlay sockets accept one short command per connection. Key commands:

- Common: `toggle-edit`, `toggle-visibility`, `hide`, `show`, `quit`,
  `reload-style`, `reload-widget`, `reload-media`, `reset-geometry`.
- Alerts: `emulate`, `alert-skip`, `alert-clear`, `alert-test <kind>`.
- Statistics: `reset-counters`, `session-start`, `session-end`,
  `session-reset`.
- Widgets: `widget-increment`, `widget-decrement`, `widget-reset`,
  `widget-toggle-stopwatch`, `widget-reset-stopwatch`,
  `widget-toggle-countdown`, `widget-reset-countdown`.

## Python backend package (`backend/live_chat_backend/`)

| File | Responsibility |
| --- | --- |
| `broker.py` | Socket server, client fan-out, generation-scoped workers, config watch, auto exit |
| `config.py` | XDG paths, config parser, HTTP user agent |
| `protocol.py` | Base64 record encoding, platform labels, system message throttle |
| `history.py` | Bounded comment/alert history files |
| `emotes.py` | Download/cache Twitch, Kick and YouTube emote images and emit emote tokens |
| `youtube.py` | Live video resolution, InnerTube chat polling, YouTube renderer parsing |
| `twitch.py` | Anonymous IRC-over-WebSocket client, tags/emotes, USERNOTICE events |
| `kick.py` | Channel lookup, realtime token negotiation, Centrifugo WebSocket events |

`backend/chat_backend.py` is a compatibility entry point that delegates to
`live_chat_backend.broker.main`.

## Studio modules (`src/studio/`)

| File | Responsibility |
| --- | --- |
| `studio.hpp` | GTK widget state, `WidgetDef`/`WidgetUi`, shared declarations |
| `main.cpp` | Gtk/Adwaita application setup and `--history` argument handling |
| `config.cpp` | Config/widget read-write, cleanup, CLI helpers, process detection, state refresh |
| `ui_helpers.cpp` | Reusable Adwaita rows/buttons, status pills, process controls, file picker helper |
| `history.cpp` | History file decode, recent-activity helper and viewer windows |
| `widgets.cpp` | Overlay Maker expander cards, immediate widget persistence/reload, widget process actions |
| `window.cpp` | Studio shell (header, sidebar navigation, page stack), Overview, Surfaces, Channels, Chat, Alerts, Stats, Widgets, Data, Apply/reload, alert tests, export/import, About |

Studio launches overlays and invokes CLI commands through the scripts in
`bin/`, using `g_spawn_sync` / `g_spawn_async`. It performs no network access
itself.

## Install layout

`meson install` installs the compiled binaries under `libexec/live-chat-overlay/`
and generates launchers in `bin/` from `packaging/live-chat-wrapper.sh.in`.
Launchers dispatch by basename (`live-chat-overlay`, `live-chat-alerts`,
`live-chat-stats`, `live-chat-widget`, `live-chat-studio`, `live-chat-broker`,
`chat-backend`) and resolve `@LIBEXECDIR@` / `@DATADIR@` at configure time.
The Python backend package is installed under `share/live-chat-overlay/backend`;
the broker launcher uses system `python3` when it has `requests`/`websockets`,
otherwise the Nix package wraps it with a packaged Python environment. Source
checkouts keep `bin/` wrappers usable against `build/`.

Desktop files (`data/`), docs, changelog and licenses are installed under the
standard `share/applications`, `share/metainfo`, `share/icons/hicolor` and
`share/doc/live-chat-overlay` directories. The optional OBS plugin installs to
`<libdir>/obs-plugins` by default (override with `-Dobs_plugin_dir=...`).

## OBS plugin and frame mirror (`src/obs/`)

Every overlay process creates one shared-memory mirror at
`$XDG_RUNTIME_DIR/live-chat-obs-<surface>.shm` (`chat`, `alerts`, `stats`,
`media`, `widget-<id>`). The file holds a `LiveChatObsShmHeader` (magic,
version, seqlock `seq`, width, height, stride, update timestamp, owner PID in
`reserved[0]`) followed by a 4096×4096 ARGB32 frame area. The file is sparse;
only the active frame dimensions consume memory. The renderer writes a frame
under the seqlock and unlinks the file on exit.

`src/obs/live-chat-overlay.cpp` builds as `live-chat-overlay-obs.so` and is
installed as a user OBS plugin by `scripts/install-obs-plugin.sh`
(`~/.config/obs-studio/plugins/live-chat-overlay/bin/64bit/live-chat-overlay.so`
plus locale data). It registers the `live-chat-overlay-obs-source` input source
with overlay/widget properties and copies the latest stable frame into a
`GS_BGRA` texture, drawing it with `obs_source_draw`/`gs_draw_sprite` as a
transparent OBS source. Hidden overlays still publish mirror frames while
presenting a transparent Wayland surface or an unmapped X11 window, so Studio's
Hide/Show controls the desktop without cutting off OBS. The mirror is
display-server agnostic and works identically with both Linux backends.

No extra platform connection is opened by the plugin: it reads the same mirror
produced by the normal overlay processes, so alerts/statistics/sounds remain
single-instance and consistent with Studio.

## External tools

- OBS Studio 33+ with libobs headers in the dev shell (optional): native OBS
  overlay source plugin.
- `niri` (optional): output discovery in Studio; keybinds in the example NixOS
  config.
- `curl`: URL media download for alert images and the media overlay.
- `pw-play` / `paplay` / `mpv`: alert sound playback when enabled.
- `spd-say`: spoken alerts when enabled.
- `tar`: configuration export/import bundles.
