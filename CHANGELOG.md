# Changelog

All notable changes to Live Chat Overlay are documented in this file. The
format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/); versions
use [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Fixed

- The OBS source plugin no longer disturbs OBS when an overlay is not
  running. A missing, stale, dead-owner or cleanly-offline mirror now shows
  a dark **OFFLINE / NOT CONNECTED** placeholder in the source (at the last
  known size, or 400x200 before the first frame) and switches back to the
  live frame automatically when the overlay publishes again. The shared
  mirror header gained an explicit live/offline state (`reserved[1]`) sent
  by the overlay on setup, publish and clean teardown, and the plugin
  validates frame dimensions/payload bounds and guards its callbacks so a
  bad mirror can never abort OBS. This also fixes a heap-corruption abort
  caused by the custom OBS source icon callback returning storage that OBS
  frees with `bfree()`; it now returns the `obs_module_file` result directly.

## [0.6.0] - 2026-12-31

### Removed

- Removed the PiP window/region capture widget. Native Wayland windows cannot
  be captured reliably on Niri; PiP is gone from Studio. Old `type=pip` widget
  configs are migrated to `video`, with legacy `pip_*` keys read as fallbacks
  and rewritten as `video_*` on the next Studio save.

### Added

- New **Embedded video** widget (`type=video`): plays local files or direct
  video/HLS/RTSP/RTMP URLs, with an optional `video:` prefix (plain paths and
  URLs work), media controls in edit mode (play/pause, -10s/+10s, seek
  timeline), loop, contain/cover fit, independent video opacity, corner
  radius, privacy, layer and display controls. Requires `ffmpeg`/`ffprobe`;
  playback is video-only/silent.

### Changed

- Default panel opacity for the chat and alerts overlays is now `0%`; both
  remain adjustable from Studio, edit mode and the opacity CLI/shortcuts.

### Added

- In-app **App updates** section in History & files and header menu **Check for
  updates**: checks GitHub Releases on demand, detects the install port and
  installs the matching asset for Windows portable ZIP, Debian/Ubuntu .deb,
  Fedora/openSUSE RPM, Arch package, AppImage, Nix/NixOS, with manual guidance
  for Flatpak/source installations. Adds `live-chat-studio --check-updates`.
- Native OBS source plugin now registers its custom icon (app chat-bubble icon, `obs_module_file("icon.png")`) for dark and light OBS themes where the installed libobs supports theme icon callbacks; older libobs builds remain supported.
- YouTube **Live views** counter in Statistics (live viewer count polled with
  the existing YouTube watch-page refresh).
- Every Statistics counter can now be used by a counter widget through
  `stat_source` (`manual`, `subs`, `gifts`, `raids`, `superchat`,
  `superchat_count`, `likes`, `views`, `comments`). Goal and statistical
  counter widgets can target a platform (`counter_platform`: `all`, `yt`,
  `tw`, `kk`) so each Statistics row can be mirrored individually.
- Installed builds resolve their package root correctly, so Studio
  starts overlays and the Python broker from the installed prefix instead of
  only from a source checkout.
- `live-chat-overlay opacity-up` / `opacity-down` CLI commands raise or lower
  panel opacity by 5% (optional percent step). Use `--alerts` or `--stats` to
  target those overlays; `set-opacity` accepts the same mode flags.
- First-run **Welcome to Live Chat Studio** quick start guide covering app
  usage, exact channel link formats and step-by-step connection, one shared
  opacity value, and optional keyboard shortcut bindings for Niri, Hyprland,
  Sway, GNOME, KDE Plasma and Windows.

### Changed

- Studio buttons now use semantic Adwaita styles and matching symbolic icons:
  primary actions (Apply, Start, Install, Restart, Add) use `suggested-action`,
  destructive actions (Clear, Reset all, Remove, End and archive) use
  `destructive-action`, release links are flat, and the rest are neutral
  secondary buttons with content-aware icons (refresh, edit, hide, folder,
  save/import, copy, play/pause, reset and delete).

### Fixed

- OBS source mirror frames no longer contain edit-mode controls (OP -/+,
  close, widget buttons or extra edit padding); edit controls remain on the
  desktop only while OBS receives the clean overlay content.
- Edit mode can be set explicitly instead of only toggled: per overlay/widget
  `edit-on`, `edit-off`, and global `edit-on-all`, `edit-off-all` (with
  `enable-edit`/`disable-edit` aliases), plus explicit Enable/Disable edit
  rows in Studio Surfaces. This avoids accidentally turning some surfaces off
  while enabling a newly started widget.
- Studio refreshes its style controls when overlay edit-mode OP -/+ buttons or
  CLI shortcuts change `config.conf`, so there is one shared opacity value and
  stale Studio values no longer overwrite overlay changes.
- Studio detects running overlays and the broker through their IPC sockets on
  Linux (including installed builds), preventing duplicate overlay processes.

## [0.5.0] - 2026-12-31

### Added

- Customizable per-widget **Corner radius** (`corner_radius` in `widgets.conf`,
  0–64 px in Studio, `set-corner-radius PX` CLI). Set 0 for square corners so
  picture-in-picture videos and widgets are not clipped at the edges; new PiP
  widgets default to 0 and other widget types to 12.
- Unified append-only **application log file** at
  `~/.local/state/live-chat-overlay/live-chat-studio.log` (or the Windows
  `%USERPROFILE%\.local\state\live-chat-overlay\live-chat-studio.log`). Studio,
  overlays, widgets and the Python broker append timestamped diagnostics with a
  versioned session header to the same file. Studio **History & files →
  Application log file** has **Copy** and **Open** buttons, and the README /
  issue template point users to attach or paste the log when reporting bugs.
  `broker.log` is superseded by this shared log.

- Picture-in-picture (`pip`) widget: translucent live window/region capture
  with independent media opacity, `cover`/`contain` fit, pause/reload, privacy
  controls and `video:/path/or/url` playback through `ffmpeg`/`ffprobe`.
  Video widgets show a YouTube-style edit-mode bar with play/pause, -10s/+10s
  skip, current/total time and a draggable seek timeline with live preview.
  Video looping is optional (`pip_loop`, Studio **Loop video** switch, or
  `toggle-pip-loop` CLI); when disabled the video stops on its last frame and
  Play restarts it.
  Video widgets auto-fit and keep the video aspect ratio while resizing;
  right-drag resize is corner-aware for every widget (the opposite corner
  stays fixed, with aspect lock for video PiP).
- Per-widget display override (`output_name` in `widgets.conf`, **Widgets → Display** in Studio, `Use global output` by default) for multi-monitor setups; changing the display restarts that widget on the selected monitor. Studio displays GDK monitor connector names on Wayland and X11 and monitor device names on Windows.
- `toggle-edit-all`/`toggle-visibility-all` also discover running widget
  processes by their runtime sockets, so temporary or externally-launched
  widgets respond to the Niri `Mod+E`/`Mod+Alt+E` shortcuts. Windows captures windows with `PrintWindow` and regions
  with GDI `BitBlt`; X11 captures windows (XComposite when available) or
  regions; Wayland captures output regions with `wlr-screencopy`. Per-widget
  layer selection (`overlay`/`top`/`bottom`/`background`) and privacy
  (OBS source mirror clearing plus Windows `WDA_EXCLUDEFROMCAPTURE`) are
  available for every widget through Studio and the widget CLI.
- First-run setup and service/overlay selection: fresh installs start with no
  overlays running and open a **Set up Live Chat Studio** dialog to choose
  streaming services (YouTube, Twitch, Kick with links) and overlays (Chat,
  Alerts, Statistics, Widgets). The choice is saved in `config.conf`
  (`setup_complete`, `*_enabled`, `overlay_*_enabled`), the header switch
  starts only selected overlays, Surfaces toggles selection/processes, Channels
  gains per-service switches, and the broker/statistics ignore links whose
  service is off. Legacy configs keep their old all-overlays behaviour.
- Windows 10/11 x64 support: native Win32 layered-window overlay backend
  (`src/overlay/win32.cpp`) with `WS_EX_LAYERED | WS_EX_TRANSPARENT |
  WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE`, `UpdateLayeredWindow`
  premultiplied ARGB presentation, per-monitor DPI scale and monitor selection
  (`LIVE_CHAT_OVERLAY_WIN_SCALE`, `output_name`), edit-mode drag/resize/opacity/
  close controls, hide/show, and Win32 named-mapping OBS mirror
  (`Local\live-chat-obs-<surface>`).
- Windows IPC transport: deterministic loopback TCP ports for broker and
  overlay control sockets in both `src/overlay/broker.cpp` and
  `backend/live_chat_backend/broker.py`, plus Windows file locking
  (`msvcrt.locking`), Windows path/home handling, bundled Python broker
  spawning and PowerShell alert sounds/TTS.
- Windows Studio port: GTK4/libadwaita Studio builds and runs with Win32 monitor
  enumeration, native tool command construction (`tool_args`), TCP-port
  process detection, GUI subsystem and embedded app icon resource, bundled
  runtime environment (fontconfig/FreeType Pango backend, GSettings schemas,
  GdkPixbuf loaders, icons and fonts).
- Windows portable packaging: `packaging/windows/assemble.sh`,
  `dll_closure.py`, `fonts.conf`, `README.md`, `README-WINDOWS.txt`,
  `obs-plugin.def`; `packaging/windows/README.md` documents native MSYS2 and
  cross-build steps plus the Windows OBS plugin DLL build.
- Windows OBS plugin build: `src/obs/` has Win32 named-mapping support and the
  Windows DLL was verified against OBS 33.1 API stubs (source registration,
  alerts mirror frame read, texture upload and draw).
- X11 display backend for the overlay binary: 32-bit ARGB override-redirect
  window, XFixes click-through input shaping, edit-mode move/resize/opacity and
  widget controls, hide/show via window mapping, and the same OBS frame mirror.
  XRandR output selection (optional, fallback to full X screen), X11 render
  scale from `LIVE_CHAT_OVERLAY_X11_SCALE` / `GDK_SCALE` / `Xft.dpi`
  (integer 1–4) and a startup warning when no X compositing manager owns
  `_NET_WM_CM_S<screen>`. Selected automatically on X11 sessions or with
  `LIVE_CHAT_OVERLAY_BACKEND=x11`; Wayland layer-shell remains the default on
  Wayland sessions. Meson enables X11 when `x11`/`xfixes` pkg-config modules
  are found, and adds XRandR when `xrandr` is present.
- Promo film (30 s 16:9 and 9:16 cuts, original soundbed, posters and loop GIF)
  embedded in the README from `media/promo/`.
- Platform-support research note covering Windows feasibility and the X11 port
  (`research/2026-12-30-platform-support-windows-x11.md`), updated with the
  implemented Windows architecture and Wine/Xvfb verification results.
- Redesigned final scenario advertisement (`media/promo/final-16x9.png` and
  `media/promo/final-9x16.png`): streamer POV showing click-through live chat,
  alerts and stats over gameplay, and gamer POV showing a translucent
  tutorial with media controls pinned over a game, replacing keyword-list
  copy with use-case storytelling. Rebuilt the 30-second 16:9 and 9:16 promo
  videos, posters and preview GIF to match the same scenario story: streamer
  POV live chat/alert/stats, gamer POV tutorial PiP with pause, ±10s skip,
  timeline seek and corner resize, combined POV recap, and an end card.
- Author signature and branding throughout: centered README "Created by"
  header with platform/OBS badges and final ad hero, README/doc/package footer
  signatures, copyright headers in source files, Studio About/website/developer
  details, and "Built by Muhammad Rashid K" on the ad kit, platform posters and
  promo video end card.

### Changed

- Studio output discovery uses GDK monitor connectors on Wayland and X11
  (Hyprland, Sway, River and X11 window managers), with `niri msg outputs`
  and `xrandr --query` as fallbacks.
- Studio output selection reads X11 XRandR outputs via `xrandr --query` when
  `niri msg outputs` is unavailable and enumerates Windows monitors via
  `EnumDisplayMonitors`; help/UI text refers to display backends generically
  (Windows layered window, Wayland layer-shell or X11 window).
- Studio uses cross-platform icon names for the Alerts/Statistics sidebar rows
  and a unified `tool_args()` launcher layer for Linux and Windows.
- README, install, CLI, configuration and architecture docs now cover Windows,
  all platforms, the final promo/ad assets and the actual verification matrix.
- Packaging recipes and Nix flake now include `libX11`, `libXfixes` and
  `libXrandr` dependencies; Windows packaging is documented under
  `packaging/windows/`.

## [0.4.0] - 2026-12-29

### Added

- Native OBS Studio source plugin (`live-chat-overlay-obs.so`) rendering chat,
  alerts, statistics, widgets and legacy media directly inside OBS scenes with
  no screen capture. Overlay processes publish frames to per-surface shared
  memory (`live-chat-obs-*.shm`); hidden overlays still serve OBS while staying
  invisible on the desktop.
- Redesigned Live Chat Studio control-room shell with sidebar navigation:
  Overview, Surfaces, Channels, Chat style, Alerts, Statistics, Widgets and
  History & files. Persistent action bar removed in favour of a clean layout;
  Overview shows live service/broker state, channel links, quick actions and
  recent chat.
- Overlay Maker widgets are expandable per-widget cards showing live values and
  controls. New widgets open expanded; empty state included.
- Header master switch starts/stops all overlays, widgets and the shared broker.
- Unsaved-change tracking (`Apply changes *`) with discard confirmation dialog.
- Studio `--page NAME` deep-linking (`overview`, `surfaces`, `channels`, `chat`,
  `alerts`, `stats`, `widgets`, `data`).
- Configurable Super Chat currency (`superchat_currency`, e.g. `₹`, `$`, `€`)
  with automatic badge symbol detection as fallback; goals show the currency too.
- Optional **Global subscriber count** for YouTube statistics and `subs` Goal
  widgets. Polls the channel's total subscribers from YouTube and persists it in
  `counters.conf` (`global_subs` / `yt_global_subs`).
- Opacity controls now accept 0% (no panel background) through 100% for chat,
  alerts, statistics and widgets.
- Desktop entry, AppStream metainfo and scalable/PNG app icons.
- Native packaging recipes: Debian (`debian/`), RPM spec and build script,
  Arch `PKGBUILD`, experimental Flatpak manifest and AppImage build script.
- Distro-friendly Meson install target (`libexec/live-chat-overlay`, launchers
  in `bin/`, backend in `datadir`, docs/desktop files) and generic Linux install
  guide (`docs/INSTALL.md`). OBS plugin build is optional when `libobs` is
  missing.
- Nix flake package and app outputs (`nix build`, `nix run`) in addition to the
  dev shell.
- Backend unit tests for YouTube parsing/config helpers; CI workflow.

### Changed

- Renamed user-facing “Comments” statistics labels to “Chats” across the
  overlay, Studio and widget sources. Config keys remain `comments` for
  compatibility.
- YouTube stream resolution now ignores offline channel cards (no more
  `400 Bad Request` spam or stale VOD selection); it waits quietly and connects
  when the channel is live.
- Studio defaults to GTK's Cairo renderer (`GSK_RENDERER=cairo`) to avoid tiny
  white speckle artifacts from the GL renderer on some Wayland/Mesa setups.
- Rewritten README with screenshots, control-room guide, OBS plugin setup,
  distro install instructions, configuration pointers and limitations.
- `scripts/check.sh` now runs backend tests and always compiles inside the Nix
  dev shell when the shell environment is not already active.
- Launchers now resolve both in-repo builds and installed `libexec` binaries;
  the broker falls back to `nix develop` only when system Python lacks
  `requests`/`websockets`.

### Fixed

- Unified live chat/emote rendering, alert queue/media/sound/TTS, per-platform
  statistics and widgets at commit `3818479` are included in this release
  baseline.
- Hidden overlays continue updating the OBS mirror; alert test/media images and
  overlay fonts keep black glyph outlines for light backgrounds.
- Global subscriber/chat polling updates the frame mirror and persists across
  restarts.
- Widget ticker/goal source labels show “Chats” while storing the legacy
  `comments` value.

### Documentation

- Added `AI_DISCLOSURE.md` and a README AI disclosure section.

### Licensing

- Core project remains MIT. The optional OBS source plugin links libobs and is
  distributed under GPL-2.0-or-later; see `NOTICE.md` and `LICENSES/GPL-2.0.txt`.

## Earlier history

- `0.3.0` and earlier: initial Wayland layer-shell overlay suite, shared Python
  broker, Live Chat Studio, alerts, statistics, widgets and documentation.
