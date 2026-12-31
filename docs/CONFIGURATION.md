# Configuration reference

All files use simple `key=value` lines. Blank lines and lines starting with
`#` are ignored. Defaults are applied for missing keys; **Apply** in Studio
writes the full set on the next save.

## config.conf

Location on Linux: `$XDG_CONFIG_HOME/live-chat-overlay/config.conf` (default
`~/.config/live-chat-overlay/config.conf`). On Windows:
`%USERPROFILE%\.config\live-chat-overlay\config.conf`. The same layout applies
to `widgets.conf` and `*-geometry.conf`.

### Stream links and service switches

| Key | Default | Description |
| --- | --- | --- |
| `youtube_url` | empty | YouTube video URL, `/live` channel URL, handle or channel name |
| `twitch_url` | empty | Twitch channel URL or channel name |
| `kick_url` | empty | Kick channel URL or channel slug |
| `youtube_enabled` | `false` (fresh) | Connect YouTube when true and `youtube_url` is set; off keeps a saved link disconnected |
| `twitch_enabled` | `false` (fresh) | Connect Twitch when true and `twitch_url` is set |
| `kick_enabled` | `false` (fresh) | Connect Kick when true and `kick_url` is set |
| `output_name` | empty | Wayland output name (e.g. `eDP-1`), X11 XRandR output name, or Windows monitor device name (e.g. `\\.\DISPLAY1`); empty = primary/first available output. X11 falls back to the full X screen when XRandR or the name is unavailable; Windows falls back to the primary monitor |

Legacy configs without `*_enabled` keys keep the old behaviour: a non-empty
URL connects that service and existing overlays stay selected. Fresh configs
write explicit values.

### Services and overlay selection

| Key | Default | Description |
| --- | --- | --- |
| `setup_complete` | `false` (fresh) | Whether the first-run setup dialog has been saved or skipped |
| `overlay_chat_enabled` | `false` (fresh) | Include the chat overlay when the header switch or setup starts overlays |
| `overlay_alerts_enabled` | `false` (fresh) | Include the alerts overlay |
| `overlay_stats_enabled` | `false` (fresh) | Include the statistics overlay |
| `overlay_widgets_enabled` | `false` (fresh) | Include every widget from `widgets.conf` |

Fresh installs start with no overlay selected and no overlay process running.
The Setup & quick guide, first-run dialog and Surfaces toggles write these keys;
the header switch starts only the true entries. Individual Surfaces toggles
also start or stop that overlay immediately.

Environment overrides (not written to `config.conf`):

- `LIVE_CHAT_OVERLAY_BACKEND=auto|wayland|x11` selects the Linux overlay display backend (default `auto`); ignored on Windows, which always uses the Win32 backend.
- `LIVE_CHAT_OVERLAY_X11_SCALE=1..4` overrides X11 render scale. Otherwise scale comes from `GDK_SCALE`, then `Xft.dpi` (rounded to an integer 1–4), then 1.
- `LIVE_CHAT_OVERLAY_WIN_SCALE=1..4` overrides Windows render scale. Otherwise scale comes from `GDK_SCALE`, then the monitor DPI rounded to an integer 1–4.
- `LIVE_CHAT_OVERLAY_PYTHON` overrides the Python executable used for the broker (Windows portable package prefers its bundled `python\python.exe` first).
- `LIVE_CHAT_OVERLAY_BACKEND_DIR` points Windows at a different `backend/` folder containing `live_chat_backend/broker.py`.
- `PANGOCAIRO_BACKEND=fc`, `FONTCONFIG_FILE`, `GDK_PIXBUF_MODULE_FILE` and `GSETTINGS_SCHEMA_DIR` are set automatically by the Windows launchers to bundled resources when present.

### Chat overlay

| Key | Default | Description |
| --- | --- | --- |
| `font_size` | `13` | Chat text size before UI scale (8–64) |
| `scale` | `1.0` | Chat padding/icon/control scale (0.5–3.0) |
| `background_opacity` | `0.0` | Feathered panel opacity (0.0–1.0; 0 = text only, no panel background) |

### Alerts overlay

| Key | Default | Description |
| --- | --- | --- |
| `alert_duration` | `8` | Seconds each queued alert stays on screen (1–300) |
| `alerts_font_size` | chat font | Alert text size |
| `alerts_scale` | chat scale | Alert UI scale |
| `alerts_background_opacity` | `0.0` | Alert panel opacity |
| `alerts_youtube_color` | `#ffd15c` | YouTube card accent |
| `alerts_twitch_color` | `#cc9eff` | Twitch card accent |
| `alerts_kick_color` | `#53fc18` | Kick card accent |
| `alert_show_superchat` | `true` | YouTube Super Chats and stickers |
| `alert_show_memberships` | `true` | YouTube memberships |
| `alert_show_subs` | `true` | Twitch/Kick subs and resubs |
| `alert_show_gifts` | `true` | Twitch/Kick gifts and gift subs |
| `alert_show_raids` | `true` | Twitch/Kick raids and hosts |
| `alert_show_bits` | `true` | Twitch bits |
| `alert_show_announcements` | `true` | Twitch announcements |
| `alert_image_superchat` | empty | Local path or URL image/GIF for Super Chats |
| `alert_image_sub` | empty | Image/GIF for subs, memberships and announcements |
| `alert_image_gift` | empty | Image/GIF for gift subs |
| `alert_image_raid` | empty | Image/GIF for raids/hosts |
| `alert_image_bits` | empty | Image/GIF for bits cheers |
| `alert_sound_enabled` | `false` | Play a sound when an alert becomes current |
| `alert_sound_file` | empty | Default fallback sound file (pw-play/paplay/mpv) |
| `alert_sound_superchat` | empty | Sound for Super Chat/sticker alerts |
| `alert_sound_sub` | empty | Sound for subs/memberships/announcements |
| `alert_sound_gift` | empty | Sound for gift subs |
| `alert_sound_raid` | empty | Sound for raids/hosts |
| `alert_sound_bits` | empty | Sound for bits cheers |
| `alert_tts_enabled` | `false` | Speak alerts with `spd-say` |
| `alert_tts_template` | `{platform} {badge} {author}: {text}` | TTS text template |

### Statistics overlay

Global style/scope keys:

| Key | Default | Description |
| --- | --- | --- |
| `stats_font_size` | chat font | Counter text size |
| `stats_scale` | chat scale | Counter padding/progress bar scale |
| `stats_background_opacity` | `0.36` | Stats panel opacity |
| `stats_counter_scope` | `all` | `all`, `session`, or `both` |
| `stats_yt_global_subs` | `false` | Show the YouTube channel's total subscriber count polled from YouTube instead of subs counted during the overlay session. Also applies to `subs` Goal widgets. |
| `stats_show_views` / `stats_views_goal` | `true` / `0` | Legacy default visibility and target for the YouTube Live views counter; per-platform keys are `stats_yt_show_views` and `stats_yt_views_goal`. |
| `superchat_currency` | empty | Currency symbol/code shown for Super Chat totals and goals (e.g. `$`, `₹`, `€`, `£`). Empty auto-detects from Super Chat badges. Studio writes this key on Apply. |

Per-platform counters are controlled separately. The overlay renders a section
with the platform logo only when that platform is enabled (`*_enabled=true`)
and its link (`youtube_url`, `twitch_url`, `kick_url`) is non-empty:

| Platform code | Link | Metrics shown |
| --- | --- | --- |
| `yt` | `youtube_url` | Subscribers, Gifted Memberships, Super Chat, Likes, Live views, Chats |
| `tw` | `twitch_url` | Subs, Gifts, Raids, Chats |
| `kk` | `kick_url` | Subs, Gifts, Raids, Chats |

Keys for platform `<p>` in `{yt,tw,kk}` and metric `<m>` in
`{subs,gifts,raids,superchat,likes,comments}` (`comments` is displayed as Chats):

| Key | Default | Description |
| --- | --- | --- |
| `stats_<p>_show_<m>` | `true` / legacy fallback | Show that metric for that platform |
| `stats_<p>_<goal>_goal` | `0` / legacy fallback | Goal (`sub`, `gift`, `raid`, `superchat`, `likes`, `comments`) |

Examples: `stats_yt_show_likes=false`, `stats_yt_likes_goal=30000`,
`stats_tw_sub_goal=25`, `stats_kk_comments_goal=1000`.

Legacy aggregate keys (`stats_show_subs`, `stats_show_gifts`,
`stats_show_raids`, `stats_show_superchat`, `stats_show_likes`,
`stats_show_comments`, `stats_sub_goal`, `stats_gift_goal`, `stats_raid_goal`,
`stats_superchat_goal`, `stats_likes_goal`, `stats_comments_goal`) are still
read as fallbacks when per-platform keys are absent. Studio writes the
per-platform keys on Apply.

When a goal is greater than zero, the row displays `current / target` and a
progress bar. Subscriber counts are tracked from live sub/resub events; YouTube
Likes are polled from the live video watch page every ~20 seconds. The overlay
auto-grows vertically when more platform sections become visible.

Removed legacy keys (`stats_show_bits`, `stats_bits_goal`,
`stats_show_stopwatch`, `stats_custom_*_label`) are deleted by Studio. Bits are
still tracked/alerted when enabled, but are not a Statistics row.

### Media overlay

| Key | Default | Description |
| --- | --- | --- |
| `media_path` | empty | Local path, `file://` URL or `http(s)://` URL; image/GIF/video via GdkPixbuf |
| `media_fit` | `contain` | `contain`, `cover`, or `stretch` |
| `media_opacity` | `1.0` | Image/text opacity (0.0–1.0) |
| `media_radius` | `0` | Rounded corner radius in pixels |
| `media_text` | empty | Optional centered text (works as text-only overlay) |
| `media_text_size` | `28` | Text size before UI scale |
| `media_text_color` | `#ffffff` | Text color |
| `media_text_pos` | `bottom` | `top`, `center`, or `bottom` |

## widgets.conf

Location: `$XDG_CONFIG_HOME/live-chat-overlay/widgets.conf`.

```ini
widgets=counter-1,stopwatch-1,goal-1
widget.counter-1.type=counter
widget.counter-1.title=Sub Goal
widget.counter-1.show_title=true
widget.counter-1.title_pos=above
widget.counter-1.title_align=left
widget.counter-1.opacity=0.55
widget.counter-1.font_size=16
widget.counter-1.scale=1.2
widget.stopwatch-1.type=stopwatch
widget.stopwatch-1.title=Stream Timer
widget.stopwatch-1.show_title=true
widget.stopwatch-1.opacity=0.42
widget.stopwatch-1.font_size=14
widget.stopwatch-1.scale=1.1
widget.goal-1.type=goal
widget.goal-1.title=Subscribers
widget.goal-1.counter_source=subs
widget.goal-1.goal=10
```

Common fields: `type`, `title`, `show_title`, `title_pos`, `title_align`,
`opacity`, `corner_radius`, `font_size`, `scale`, `text`, `image_path`,
`counter_source`, `counter_platform`, `stat_source`, `goal`, `countdown_seconds`,
`video_source`, `video_opacity`, `video_fit`, `video_loop`, `output_name`, `layer`, `privacy`.

`corner_radius` is the widget's rounded-corner radius in logical pixels
(0–128; default `12`, or `0` for `video` widgets and migrated `pip` configs). Set `0` for square corners so
rounded edges never clip video frames.

Embedded video and per-widget fields:

| Key | Default | Description |
| --- | --- | --- |
| `video_source` | empty | Local video path, `file://` URL or direct HTTP(S)/HLS/RTSP/RTMP URL; optional `video:` prefix. Needs `ffmpeg`/`ffprobe`; silent. Legacy `pip_source` is read as a fallback. |
| `video_opacity` | `0.85` | Video content opacity (0.0–1.0); independent of panel `opacity` |
| `video_fit` | `contain` | `contain` (letterbox, full frame) or `cover` (crop fill) |
| `video_loop` | `true` | Loop local video files; set `false` to stop at the end (press Play to replay) |
| `output_name` | empty | Per-widget display override (output/monitor name); empty uses global `output_name` from `config.conf`; changing it restarts the widget |
| `layer` | `overlay` | `overlay`, `top`, `bottom` or `background`; Wayland layer-shell layer, approximated on Windows/X11 |
| `privacy` | `false` | Hide this widget from the OBS source mirror; Windows also excludes it from screen capture via `WDA_EXCLUDEFROMCAPTURE` |
| `stat_source` | `manual` | `counter` widget source: `manual` keeps the +/− button counter; or `subs`, `gifts`, `raids`, `superchat`, `superchat_count`, `likes`, `views`, `comments` mirrors a Statistics counter |
| `counter_platform` | `all` | Platform for `goal` and statistical `counter` widgets: `all` (combined total), `yt`, `tw` or `kk` |

Video playback runs `ffmpeg` as a child process and reads raw BGRA frames;
play/pause stops and resumes reading (which backpressures ffmpeg), Reload
restarts the process. Video audio is not routed into the overlay. Local paths,
`file://` URLs and direct HTTP(S)/HLS/RTSP/RTMP URLs are accepted with or
without the `video:` prefix. The old PiP window/region capture source is no
longer available.

- `title_pos`: `above` (above the value, default), `below` (below the value),
  `before` (same-line prefix) or `after` (same-line suffix). Before/after titles
  use the same font family, size, weight and color as the value/text; `before`
  adds a colon automatically (for example `Deaths: 0`).
- `title_align`: `left`, `center` or `right`; when the title is above or
  below, this alignment applies to both the title and the value/number so they
  line up. It is ignored (and disabled in Studio) for `before`/`after` titles.
  Text widgets use `text_align` for inline positions.
- Text widgets also support `font_family`, `text_align`
  (`left`/`center`/`right`), `text_color` (hex) and `text_shadow`
  (`true`/`false`).

- `type`: `counter`, `stopwatch`, `text`, `image`, `countdown`, `clock`,
  `goal`, `ticker`, `video`. Old `type=pip` configs are migrated to `video`.
- `counter_source` for `goal`: `subs`, `gifts`, `raids`, `superchat`,
  `likes`, `comments`. The widget renders `current / target` with a bar. `comments` is displayed as Chats in Studio.
- `counter_source` for `ticker`: `comments` or `alerts`.
- `image` widgets are the Media widgets (local path or URL, GIF animation
  supported). The dedicated `live-chat-media` process remains as a legacy CLI
  overlay but is no longer listed in Studio's overlay processes.

Widget runtime state lives in
`$XDG_STATE_HOME/live-chat-overlay/widget-<id>.conf`:

- counter: `count`
- stopwatch: `elapsed`, `running`
- countdown: `countdown_remaining`, `countdown_running`

## Geometry files

`~/.config/live-chat-overlay/geometry.conf` (chat),
`alerts-geometry.conf`, `stats-geometry.conf`, `media-geometry.conf` and
`widget-<id>-geometry.conf`. Each contains `x`, `y`, `w`, `h` in logical
output pixels. Studio's **Reset positions** removes them and computes defaults.

## State files

State lives in `$XDG_STATE_HOME/live-chat-overlay` on Linux and
`%USERPROFILE%\.local\state\live-chat-overlay` on Windows.

- `counters.conf`:  aggregate legacy keys plus per-platform keys prefixed with
  `yt_`, `tw_`, `kk_` (`yt_subs`, `tw_gifts`, `kk_comments`, `yt_likes`, ...).
  Session snapshots use the same prefixed keys in `session.conf`.
- `session.conf`: `active` plus the same counter keys for the current session.
- `sessions.tsv`: tab-separated archive rows:
  `timestamp, subs, gifts, raids, superchat_count, superchat_total, comments`.
- `comments.history.tsv`: up to 1000 chat records.
- `alerts.history.tsv`: up to 100 records.

---

<p align="center">
  <sub><strong>Live Chat Studio</strong> · Built by <a href="https://github.com/mrashieee">Muhammad Rashid K</a> · MIT licensed · © 2026</sub>
</p>
