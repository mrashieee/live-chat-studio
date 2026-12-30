# Platform support research: X11 and Windows

Date: 2026-12-30
Scope: making Live Chat Overlay / Studio work beyond Wayland layer-shell.

## Summary

| Platform | Status in this tree | Notes |
| --- | --- | --- |
| Linux Wayland (wlr-layer-shell) | Supported, existing backend | Native layer-shell surface; multi-output + HiDPI scale; requires Niri/Hyprland/Sway/River-style compositor |
| Linux X11 | **Implemented and smoke-tested** | 32-bit ARGB override-redirect window, XFixes click-through, XRandR output selection, Xft.dpi/GDK_SCALE scaling, compositor warning, edit mode pointer controls, hide/show, shared OBS mirror |
| Windows | **Not shipped; feasible as a separate port milestone** | No Windows binary or CI runner yet; claiming support now would be untested. Roadmap below |

The X11 backend is implemented in `src/overlay/x11.cpp` and shares the Cairo
renderer, configuration, broker protocol and OBS frame mirror with the Wayland
backend. Windows is a larger platform abstraction job, not a small compile fix;
details and a staged implementation plan follow.

## Linux X11 implementation (shipped in this tree)

### What changed

- `src/overlay/x11.cpp`: Xlib backend selected at runtime.
  - Finds a 32-bit TrueColor visual and creates an override-redirect window at
    the saved geometry, mapped above normal windows.
  - Presents a scale-aware ARGB Cairo buffer through `XPutImage` (32-bit ZPixmap
    matching the visual channel masks).
  - Uses XRandR (when built with `xrandr`) to resolve the selected/primary
    output rectangle; falls back to the full X screen. Scale is read from
    `LIVE_CHAT_OVERLAY_X11_SCALE`, `GDK_SCALE` or `Xft.dpi` (integer 1–4).
  - Checks `_NET_WM_CM_S<screen>` at startup and logs a clear warning when no
    X11 compositing manager is active.
  - Sets click-through via an empty XFixes `ShapeInput` region; interactive / edit
    mode removes the shape so the whole window receives pointer input.
  - Implements pointer edit controls: left-drag move, right-drag resize, close,
    opacity +/- and widget primary buttons; wheel maps to chat scroll.
  - Hides by unmapping the window while continuing to publish OBS mirror frames;
    showing re-maps and repaints.
  - Uses the X connection fd in a `poll()` loop alongside the existing IPC and
    broker sockets.
- `src/overlay/render.cpp`: branches to an X11 image buffer + `x11_present()`;
  the Wayland `wl_shm` path is unchanged.
- `src/overlay/main.cpp`: backend selection.
  - `LIVE_CHAT_OVERLAY_BACKEND=auto` (default): X11-first when the session is X11
    or when no Wayland display is available; otherwise Wayland first, with X11
    fallback if Wayland setup fails and `DISPLAY` exists.
  - `LIVE_CHAT_OVERLAY_BACKEND=wayland|x11` forces a backend.
- `src/overlay/config.cpp`, `broker.cpp`, `wayland.cpp`: geometry/reset and edit
  mode notify the X11 backend when active.
- `meson.build` / `flake.nix`: optional `x11`, `xfixes` and `xrandr` pkg-config
  dependencies; `-DHAVE_X11` enables the real backend and `-DHAVE_XRANDR` adds
  XRandR output selection, otherwise stubs compile and only Wayland is available.
- Packaging recipes and `docs/INSTALL.md` list the X11 build dependencies.
- Studio reads X11 output names from `xrandr --query` when `niri msg outputs`
  is unavailable, and its wording says display output / Wayland layer-shell or
  X11 window; GTK4 Studio itself already runs on both GDK backends.

### X11 limitations to keep visible

- A compositing manager is required for transparent ARGB windows. Without one,
  overlays display as opaque rectangles; the overlay logs a warning naming
  `_NET_WM_CM_S<screen>` when none is detected. The compositor intentionally is
  not bundled with the app.
- XRandR is used for output selection when available; without XRandR (or with
  an unknown output name) the backend falls back to the full X screen. X11
  scale is read from `LIVE_CHAT_OVERLAY_X11_SCALE`, `GDK_SCALE` or `Xft.dpi`
  and clamped to integer 1–4; fractional scaling is not supported.
- XFixes is required for click-through input shaping. If missing, setup fails
  with a clear diagnostic; it ships as a standard distro library dependency.
- X11 overlay windows are override-redirect (no window manager decorations),
  which is what makes click-through streaming overlays practical.
- XWayland may work when forced with `LIVE_CHAT_OVERLAY_BACKEND=x11`, but native
  Wayland remains the supported path on Wayland compositors.

### Verification done

Under Xvfb (1920x1080x24, separate display, isolated XDG dirs/config):

- `LIVE_CHAT_OVERLAY_BACKEND=x11` starts, creates a 420x560 depth-32 window at
  the configured geometry, and paints non-zero ARGB pixels.
- `XShapeGetRectangles(ShapeInput)`: 0 rectangles in click-through mode, 1 full
  window rectangle in edit mode, 0 again after toggling edit off.
- Synthetic left click on opacity +: log `opacity: 41%`, config updated from
  0.36 to 0.41.
- Synthetic left-drag move: window moved from +1476+80 to +1526+120 and geometry
  file saved `x=1526 y=120`.
- `hide` unmaps the window; `show` remaps and repaints; the OBS shared-memory
  mirror file remains present throughout.
- XRandR selected output: log `output=screen geometry x=1476 y=80 420x560`;
  configuring a missing output logs `configured X11 output ... not found;
  using screen`.
- Scale override `LIVE_CHAT_OVERLAY_X11_SCALE=2` with clean geometry produces
  logical geometry `420x460` and a physical window `840x920` at `+1032+160`.
- Without a compositor owner the overlay logs the `_NET_WM_CM_S0` warning; with
  a selection owner on `_NET_WM_CM_S0` the warning disappears.
- `meson compile` succeeds with `-DHAVE_X11` and `-DHAVE_XRANDR`.

## Windows feasibility

### Verdict

Technically feasible, but not a drop-in build and not supportable without a
real Windows test/CI loop. The existing renderer and much of the UI stack are
portable; the process/IPC/display/shm code is Linux/POSIX-specific. Shipping an
unverified Windows backend and advertising "Windows supported" would be
dishonest, so the current ad/copy only claims Linux Wayland + X11 support.

### What already portable

- C++20 rendering logic in `src/overlay/` (Cairo/Pango/GDK-Pixbuf/GLib):
  `chat.cpp`, `alerts.cpp`, `stats.cpp`, `widgets.cpp`, `emojis.cpp`,
  `media.cpp` and the paint portions of `render.cpp` do not call Wayland or
  X11 directly.
- GTK4 + libadwaita Studio: available for Windows through MSYS2 (GTK4/libadwaita
  packages) and GLib's `g_spawn_*` works on Windows.
- Python backend protocol: base64 framing and JSON/HTTP/WebSocket client logic
  in `backend/live_chat_backend/` is mostly cross-platform; `requests` and
  `websockets` run on Windows.

### Concrete blockers mapped to the repository

| Area | Current dependency | Windows requirement |
| --- | --- | --- |
| Overlay display | `src/overlay/wayland.cpp`, `x11.cpp`; `wl_shm` / Xlib | Win32 layered window: `WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW` + `UpdateLayeredWindow` with a 32-bpp premultiplied DIB; edit mode toggles `WS_EX_TRANSPARENT` and handles `WM_LBUTTONDOWN`/`WM_MOUSEMOVE`/`WM_RBUTTONDOWN`; monitor placement via `EnumDisplayMonitors` / per-monitor DPI v2 |
| Headers / includes | `overlay.hpp` unconditionally includes Wayland/X11/Linux/POSIX headers (`linux/input-event-codes.h`, `sys/socket.h`, `sys/mman.h`, `poll.h`, `unistd.h`, `sys/wait.h`) | Split platform headers behind `#ifdef _WIN32`; replace `BTN_LEFT/RIGHT` with backend events or constants |
| IPC transport | AF_UNIX sockets in `overlay/broker.cpp` and `backend/live_chat_backend/broker.py`; `poll()` | Loopback TCP (127.0.0.1) or Windows named pipes with the same newline/base64 protocol; verify Python asyncio on Windows (Unix-domain-socket asyncio services are not the portable path) |
| Process spawning / discovery | `fork/exec/setsid` and `pgrep` in `src/overlay/broker.cpp`, `src/studio/config.cpp`, launcher shell wrappers | `CreateProcessW` / `g_spawn_async` with native executables (no `setsid`, `bin/*` bash wrappers, or `pgrep`), single-instance/liveness checks via named mutex or process handles; Studio status via a broker/process query instead of `pgrep` |
| OBS frame mirror | POSIX shm files + `mmap`, `stat` inode identity, `kill(pid,0)` and `getuid()` in `src/obs/obs_shm.h`, `src/overlay/obs_mirror.cpp`, `src/obs/live-chat-overlay.cpp` | Named `CreateFileMapping`/`OpenFileMapping` + `MapViewOfFile` with a shared name; owner liveness via `OpenProcess` + `GetExitCodeProcess`; build the plugin as an OBS Windows DLL (CMake/MSYS2 + libobs SDK); same seqlock header layout |
| Data/config paths | `$XDG_*`, `HOME` fallback to `/tmp`, `/proc/self/exe` in `src/overlay/config.cpp`, `src/studio/config.cpp` | Shared path helper using `%APPDATA%` / `%LOCALAPPDATA%` (or retain XDG-style under `%USERPROFILE%`) and `GetModuleFileNameW`; keep Python and C++ paths identical |
| Media / audio / TTS | `fork` + `curl` in `src/overlay/media.cpp`; `pw-play`/`paplay`/`mpv` and `spd-say` in `src/overlay/alerts.cpp` | libcurl or bundled download helper; Windows audio playback (e.g. `PlaySound`/WinRT media player) and SAPI TTS; configurable command hooks as fallback |
| Studio platform glue | `project_root()` reads `/proc/self/exe`; `spawn_overlay()` runs `setsid -f` + bash wrappers; `refresh_states()` runs `pgrep`; `fetch_output_names()` runs `niri msg outputs` | Native executable path + spawn helper; status from the native IPC layer; output names optional (Windows full desktop or Win32 monitor enum); installer with GTK/libadwaita/Python runtime |
| Packaging | Nix, Debian, RPM, Arch, Flatpak, AppImage recipes (all Linux) | MSYS2 build first for development, then an installer (e.g. MSIX/Inno Setup) bundling GTK4/libadwaita DLLs and Python broker or a frozen backend executable; code signing and Windows CI needed |

### Feasibility by component

| Component | Complexity | Notes |
| --- | --- | --- |
| Win32 overlay window backend | Medium | Well-understood Win32 layered-window APIs; Cairo already produces the exact BGRA buffer needed. Input/edit controls mirror existing logic. |
| OBS Windows plugin + mirror | Medium-High | Data layout is unchanged; replace shm/open/liveness calls. Needs a Windows OBS build environment and live OBS test. |
| IPC + process lifecycle | Medium-High | Touches overlay C++, Python broker, Studio C++ and launchers; must preserve protocol compatibility and single-broker behavior. |
| Studio on Windows | Medium | GTK4/libadwaita work on Windows, but Studio assumes Linux paths, wrappers and `pgrep`; needs platform helper cleanup and Windows packaging. |
| Media/audio/TTS + polish | Medium | External CLI dependencies need native alternatives. |
| CI and release hardening | High | GitHub-hosted Windows runners could build MSYS2 artifacts, but interactive overlay + OBS verification needs a Windows machine/manual QA checklist. |

### Recommended phased Windows plan

1. **Platform abstraction cleanup (1-2 days)** — split `overlay.hpp` platform
   includes; define a backend interface (present, hide/show, input shape/mode,
   geometry, event polling); introduce `platform/paths`, `platform/ipc`,
   `platform/shm`, `platform/process` helpers. (The X11 backend is the first
   step of this split.)
2. **Win32 overlay prototype (2-4 days)** — Cairo frame -> `UpdateLayeredWindow`
   on Windows; geometry/drag/resize/edit controls; test with a local broker
   stand-in; no Studio integration yet.
3. **Portable IPC + broker (1-3 days)** — loopback TCP or named pipes selected
   by platform; adapt `broker.py` async server and C++ `broker.cpp`; verify
   multi-overlay fan-out and single broker lock on Windows.
4. **Windows OBS plugin (2-4 days)** — shared-memory mapping wrapper and OBS
   DLL build; test in OBS Windows against live overlays and hidden overlays.
5. **Studio Windows glue + packaging (3-5 days)** — native paths/spawn/status,
   MSYS2 build script, installer with runtime DLLs + Python broker; add README
   install section and a Windows CI build job.
6. **QA/release (ongoing)** — Windows 10/11 + OBS + compositor-free desktop
   verification, DPI/multi-monitor, antivirus/signing, update path. Only after
   these pass should the ad/README claim Windows support.

### Unresolved research questions before committing to Windows

- Which supported Windows versions/architectures are targeted (x64 only vs
  arm64)? OBS plugin ABI must match the installed OBS build.
- Is GTK4/libadwaita on Windows acceptable for Studio's look/behavior, or is a
  native WinUI/Win32 settings UI preferable?
- Should the Windows OBS plugin and overlay share named file mappings with
  per-session names to avoid collisions, and how should stale mappings be
  reclaimed after a crash?
- How will Python (with `requests`/`websockets`) be distributed: MSYS2 Python,
  embeddable Python, or a frozen executable?
- Which OBS Windows plugin build route is sustainable in CI (MSYS2 toolchain +
  OBS headers/libs vs OBS's own plugin templates)?

## References

- GTK Windows installation: <https://www.gtk.org/docs/installations/windows/>
- MSYS2 GTK4 package: <https://packages.msys2.org/package/mingw-w64-x86_64-gtk4>
- Win32 layered windows: <https://learn.microsoft.com/en-us/windows/win32/winmsg/window-features#layered-windows>
- `UpdateLayeredWindow`: <https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-updatelayeredwindow>
- OBS plugin development: <https://obsproject.com/kb/plugin-development>
- Python asyncio platform notes (Windows event loop differences):
  <https://docs.python.org/3/library/asyncio-platforms.html>

## Decision

Ship and advertise Linux **Wayland + X11** now. Keep Windows as a scoped port
milestone with the phases above; do not put "Windows supported" in the app, README
or ads until a Windows build and OBS plugin have been tested on real Windows.
