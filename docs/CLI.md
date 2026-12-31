# CLI reference

Run `./bin/live-chat-overlay --help` (Linux) or
`live-chat-overlay.exe --help` (Windows) for the built-in summary. On Windows
there is one `live-chat-overlay.exe`; pass the mode flags `--alerts`,
`--stats`, `--media` or `--widget ID` before the command. Linux wrapper scripts
select the mode for you:

| Wrapper | Equivalent |
| --- | --- |
| `bin/live-chat-overlay` | `live-chat-overlay` |
| `bin/live-chat-alerts` | `live-chat-overlay --alerts` |
| `bin/live-chat-stats` | `live-chat-overlay --stats` |
| `bin/live-chat-media` | `live-chat-overlay --media` (legacy standalone media overlay; Studio now uses Media widgets) |
| `bin/live-chat-widget ID` | `live-chat-overlay --widget ID` |
| `bin/live-chat-studio` | Studio GUI (`--page overview\|surfaces\|channels\|chat\|alerts\|stats\|widgets\|data`, `--history alerts` opens a history window directly) |
| `bin/live-chat-broker` | Shared broker (`--config PATH`, `--reload`, `--quit`) |
| `bin/live-chat-widget-slot SLOT [reset|toggle|edit]` | Act on the Nth widget in `widgets.conf` |

Linux IPC uses Unix-domain sockets under `$XDG_RUNTIME_DIR` (falling back to
`/tmp`). Windows uses deterministic loopback TCP ports
`23000 + FNV1a(name) % 12000` on `127.0.0.1`; the protocol (one short command
per connection) and all commands below are identical. Both shells work the
same way; in PowerShell quote arguments normally and use `.exe`:

```powershell
.\live-chat-overlay.exe --alerts alert-test superchat
.\live-chat-overlay.exe --stats reset-counters
.\live-chat-overlay.exe --widget counter-1 increment
.\live-chat-overlay.exe broker-status
```

## Overlay and geometry

| Command | Description |
| --- | --- |
| `toggle-edit` / `toggle-edit-all` | Toggle edit/placement mode |
| `edit-on` / `edit-off` (+ `-all`, aliases `enable-edit`/`disable-edit`) | Explicitly enable or disable placement/edit mode for one overlay or every overlay and widget |
| `toggle-visibility` / `hide` / `show` (+ `-all`) | Toggle visibility without stopping |
| `reset-geometry` / `reset-geometry-all` | Delete saved geometry and apply defaults |
| `reload-style` / `reload-style-all` | Reload config and repaint without reconnecting chat |
| `reload` / `reload-all` | Aliases for style reload (links are watched by the broker) |
| `reload-widget` | Widget mode: reload this widget's definition |
| `reload-media` / `--media refresh-media` | Clear URL media cache and reload media |
| `--media clear-media-cache` | Delete `~/.cache/live-chat-overlay/media` and reload media |
| `quit` | Close the targeted overlay |

Opacity shortcuts: `live-chat-overlay opacity-down` / `opacity-up` adjust the
chat panel, `live-chat-alerts opacity-down` / `opacity-up` adjust alerts, and
`live-chat-stats opacity-down` / `opacity-up` adjust statistics. Each step is 5%
unless a percent is passed, for example `opacity-up 10`.

## Alerts (`bin/live-chat-alerts ...`)

| Command | Description |
| --- | --- |
| `emulate` / `demo` | Queue all sample alerts |
| `alert-test KIND` | Queue `sub`, `gift`, `raid`, `bits`, `member`, `superchat`, `announce`, `kick`, or `all` |
| `alert-skip` | Advance to the next queued alert |
| `alert-clear` | Empty the alert queue |

## Statistics and sessions (`bin/live-chat-stats ...`)

| Command | Description |
| --- | --- |
| `session-start` | Zero session counters and mark a session active |
| `session-end` | Archive the current session to `sessions.tsv` and reset it |
| `session-reset` | Zero session counters without archiving |
| `reset-counters` / `reset-all-counters` | Zero all-time and session counters |

## Widgets (`bin/live-chat-widget ID ...`)

| Command | Applies to | Description |
| --- | --- | --- |
| `increment` / `decrement` / `reset` | counter | Change manual counter |
| `toggle-stopwatch` / `reset-stopwatch` | stopwatch | Start/pause or zero |
| `toggle-countdown` / `reset-countdown` | countdown | Start/pause or restore duration |
| `toggle-video-pause` | video | Freeze or resume embedded video; in edit mode the media bar shows play/pause, -10s/+10s and a draggable seek bar (old `toggle-pip-pause` alias accepted) |
| `toggle-video-loop` | video | Turn video looping on/off (restarts the video with the new loop setting; old `toggle-pip-loop` alias accepted) |
| `reload-video` | video | Restart the embedded video or reload its URL (old `pip-reload` alias accepted) |
| `toggle-privacy` | all | Toggle hiding the widget from the OBS mirror (and Windows capture exclusion) |
| `set-layer overlay\|top\|bottom\|background` | all | Change the widget layer live |
| `set-corner-radius PX` | all | Set the widget corner radius live (0 = square corners, no video edge clipping) |
| `toggle-edit` | all | Toggle this widget's edit buttons |
| `edit-on` / `edit-off` | all | Explicitly enable or disable this widget's edit buttons |
| `reload-widget` | all | Reload title/style/content config |
| `hide` / `show` / `toggle-visibility` | all | Hide/show without quitting |
| `quit` | all | Close and save widget state |

## Configuration and broker

| Command | Description |
| --- | --- |
| `set-config KEY VALUE` | Write one config key and live-reload overlays |
| `set-youtube URL` / `set-twitch URL` / `set-kick URL` | Update a stream link |
| `set-output NAME` | Set target Wayland output, X11 XRandR output, or Windows monitor device name (restart overlays to apply; X11 falls back to the full X screen, Windows to the primary monitor) |
| `set-font-size N` / `set-scale N` | Quick chat style updates |
| `set-opacity N` | Set panel opacity (0–1); chat by default, or add `--alerts` / `--stats` |
| `opacity-up [PERCENT]` / `opacity-down [PERCENT]` | Raise/lower panel opacity by 5% (or the given percent step); chat by default, or add `--alerts` / `--stats` |
| `set-alert-duration S` | Quick alert duration update |
| `broker-status` | Print broker running/stopped |
| `broker-reload` | Ask broker to restart platform workers |
| `stop-broker` | Stop all overlays and the broker |

---

<p align="center">
  <sub><strong>Live Chat Studio</strong> · Built by <a href="https://github.com/mrashieee">Muhammad Rashid K</a> · MIT licensed · © 2026</sub>
</p>
