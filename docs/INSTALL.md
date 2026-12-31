# Installing Live Chat Overlay

Live Chat Overlay runs on Windows 10/11 (64-bit) and Linux desktops: Wayland
compositors implementing `wlr-layer-shell` (Niri, Hyprland, Sway, River and
similar), or X11 desktops with a compositing manager. On Linux the backend is
selected automatically; set `LIVE_CHAT_OVERLAY_BACKEND=wayland` or
`LIVE_CHAT_OVERLAY_BACKEND=x11` to force one. Windows uses its native layered
window backend.

The app has three independent parts:

1. `live-chat-overlay` — the C++ overlay binary (chat, alerts, stats, widgets,
   media modes) with Win32 layered-window, Wayland layer-shell and X11 ARGB
   window backends.
2. `live-chat-studio` — the GTK4/libadwaita control room.
3. `live-chat-broker` — the Python backend that talks to YouTube, Twitch and
   Kick and fans messages out over local IPC (Unix socket on Linux, loopback
   TCP on Windows).

All three are installed by the same Meson build. The OBS plugin is optional and
is built when `libobs` development headers/import libraries are found; the
Windows portable package includes a prebuilt DLL.

## Windows 10/11 x64

The supported Windows distribution is a portable folder, not an installer.

1. Get `live-chat-studio-0.6.0-windows-x64.zip` from the GitHub Releases
   page (or build it below) and extract `LiveChatStudio\` somewhere permanent.
2. Run `live-chat-studio.exe`. The folder already contains GTK4, libadwaita,
   Cairo/Pango, GdkPixbuf, the Python broker runtime with requests/websockets,
   font and icon data and the OBS plugin DLL. Nothing runs by default: the
   first-run **Welcome to Live Chat Studio** dialog shows a quick start guide
   and asks which services (YouTube, Twitch, Kick) and overlays (Chat, Alerts,
   Statistics, Widgets) you want. Link hints and desktop shortcut examples are
   in the guide.
3. Choose services and overlays in the setup dialog, optionally paste links,
   then press **Start selected overlays** or **Save without starting**. Later
   use per-service switches and links in **Channels** with **Apply changes**,
   and toggle or select overlays in **Surfaces**. The header switch starts only
   the selected overlays. Overlays are click-through layered windows; **Edit
   all** enables placement, drag/resize, opacity +/- and the close button.
4. Optional OBS: copy `obs-plugins\64bit\live-chat-overlay.dll` to
   `<OBS install>\obs-plugins\64bit\` and `data\obs-plugins\live-chat-overlay\`
   to `<OBS install>\data\obs-plugins\live-chat-overlay\`, restart OBS, then
   add source **Live Chat Overlay** (one source per surface).

Windows runtime details:

- `LIVE_CHAT_OVERLAY_WIN_SCALE=1..4` overrides the per-monitor DPI scale.
- `output_name` selects a monitor device name such as `\\.\DISPLAY1`; Studio
  lists them in Channels/Surfaces using `EnumDisplayMonitors`.
- Config, state and cache live under `%USERPROFILE%\.config\live-chat-overlay`,
  `%USERPROFILE%\.local\state\live-chat-overlay` and
  `%USERPROFILE%\.cache\live-chat-overlay`.
- IPC uses deterministic loopback TCP ports `23000 + FNV1a(key) % 12000`.
- Alert sounds and TTS use Windows PowerShell (`MediaPlayer` and
  `System.Speech`); URL media downloads use `curl.exe`.
- The Windows OBS mirror is the named mapping `Local\live-chat-obs-<surface>`.

### Windows build (MSYS2/MinGW-w64)

From an MSYS2 **MINGW64** shell:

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

Then prepare an embeddable Python runtime and assemble the portable folder with
`packaging/windows/assemble.sh build /mingw64 <python-runtime> dist/windows/LiveChatStudio`.
Full steps (including the OBS plugin import library) are in
[packaging/windows/README.md](../packaging/windows/README.md).

The Windows build also works as a Linux cross-build with an MSYS2 MinGW64
prefix and the Nix `x86_64-w64-mingw32` compiler; the same
`packaging/windows/assemble.sh` script accepts any MinGW64 prefix containing
the DLLs, loaders, schemas and icon themes.

## NixOS / Nix (recommended for Nix users)

The flake provides a package, app and development shell:

```bash
# Run Studio directly from the flake
nix run .

# Build the package
nix build .
./result/bin/live-chat-studio

# Install for the current user
nix profile install .

# Development shell (source checkout)
nix develop --accept-flake-config
meson setup build
meson compile -C build
```

The package bundles Python `requests`/`websockets` and the OBS plugin. To load
the OBS plugin in OBS, run `./scripts/install-obs-plugin.sh` from a source
checkout (installs into `~/.config/obs-studio/plugins/live-chat-overlay/`), or
add the plugin path to your OBS/NixOS configuration.

## Generic Linux distributions (Meson)

### Dependencies

Build dependencies:

- C++20 compiler (`gcc`/`g++` or `clang`)
- `meson`, `ninja`, `pkg-config`
- `wayland-scanner`
- Wayland client, Cairo, Pango, GLib, libevdev, GDK-Pixbuf
- X11: `libX11`, `libXfixes` and `libXext` development packages (enables the
  X11 backend and edit-mode input shape; Meson skips it when the pkg-config
  modules `x11`/`xfixes`/`xext` are absent), plus `libXrandr` for XRandR output
  selection and `libXcomposite` for optional X11 window capture support
  (both optional; XRandR falls back to the full X screen)
- GTK 4, libadwaita, GSettings desktop schemas
- Optional: OBS Studio development headers (`libobs.pc`) for the native plugin

Runtime dependencies:

- Python 3 with `requests` and `websockets`
- Optional: `curl` (URL media/alert images), `pw-play`/`paplay`/`mpv` (alert
  sounds), `spd-say` (speech alerts), `niri` (output discovery), `tar`
  (config export/import)

Package names (names can vary slightly by release):

| Distribution | Build dependencies | Python runtime packages |
| --- | --- | --- |
| Fedora | `gcc gcc-c++ meson ninja-build pkgconf-pkg-config wayland-devel wayland-protocols-devel libX11-devel libXext-devel libXfixes-devel libXrender-devel libXrandr-devel libXcomposite-devel cairo-devel pango-devel glib2-devel libevdev-devel gdk-pixbuf2-devel gtk4-devel libadwaita-devel gsettings-desktop-schemas-devel` | `python3-requests python3-websockets` |
| Debian / Ubuntu | `build-essential meson ninja-build pkg-config libwayland-dev libwayland-bin wayland-protocols libx11-dev libxext-dev libxfixes-dev libxrender-dev libxrandr-dev libxcomposite-dev libcairo2-dev libpango1.0-dev libglib2.0-dev libevdev-dev libgdk-pixbuf-2.0-dev libgtk-4-dev libadwaita-1-dev gsettings-desktop-schemas-dev` | `python3-requests python3-websockets` |
| Arch | `base-devel meson ninja pkgconf wayland wayland-protocols libx11 libxext libxfixes libxrender libxrandr libxcomposite cairo pango glib2 libevdev gdk-pixbuf2 gtk4 libadwaita gsettings-desktop-schemas` | `python-requests python-websockets` |
| openSUSE | `gcc gcc-c++ meson ninja pkg-config wayland-devel wayland-protocols-devel libX11-devel libXext-devel libXfixes-devel libXrender-devel libXrandr-devel libXcomposite-devel cairo-devel pango-devel glib2-devel libevdev-devel gdk-pixbuf-devel gtk4-devel libadwaita-devel gsettings-desktop-schemas-devel` | `python3-requests python3-websockets` |

Optional OBS plugin build dependencies: `obs-studio-devel` (Fedora/openSUSE),
`obs-studio` (Arch), `libobs-dev` (Debian/Ubuntu), `obs-studio` (Nix). If the
`libobs` pkg-config module is absent, Meson simply skips the plugin and builds
the rest.

### Build and install

```bash
meson setup build --prefix=/usr/local -Dbuildtype=release
meson compile -C build
sudo meson install -C build
```

To install per-user without root:

```bash
meson setup build --prefix="$HOME/.local" -Dbuildtype=release
meson compile -C build
meson install -C build
# ensure ~/.local/bin is in PATH
```

Installed layout (under the chosen prefix):

| Path | Contents |
| --- | --- |
| `bin/live-chat-studio` | Installed launcher for Studio |
| `bin/live-chat-overlay`, `bin/live-chat-alerts`, `bin/live-chat-stats`, `bin/live-chat-media`, `bin/live-chat-widget`, `bin/live-chat-broker`, `bin/chat-backend`, `bin/live-chat-widget-slot` | Installed launchers |
| `libexec/live-chat-overlay/live-chat-overlay`, `live-chat-studio` | Compiled binaries |
| `share/live-chat-overlay/backend/` | Python broker package |
| `lib/obs-plugins/live-chat-overlay-obs.so` | Native OBS plugin (when built) |
| `share/applications/dev.rashix.LiveChatStudio.desktop` | Desktop entry |
| `share/metainfo/dev.rashix.LiveChatStudio.metainfo.xml` | AppStream metadata |
| `share/icons/hicolor/scalable/apps/dev.rashix.LiveChatStudio.svg` | App icon |
| `share/doc/live-chat-overlay/` | README, CHANGELOG, docs and licenses |

The installed `live-chat-broker` launcher uses system `python3`. If your
`python3` does not have `requests` and `websockets` on its path, set
`LIVE_CHAT_OVERLAY_PYTHON=/path/to/python` or wrap the launcher with your
distro's Python environment.

Because the compiled binaries are under `libexec/live-chat-overlay`, launch the
command through the wrappers (`live-chat-studio`, `live-chat-overlay`, etc.).

### Native package builds

The repository includes native packaging recipes as starting points:

- **Debian/Ubuntu** — `debian/` (`dpkg-buildpackage -b -us -uc` after installing
  the `debian/control` Build-Depends; produces a `.deb`).
- **Fedora/openSUSE** — `packaging/rpm/live-chat-overlay.spec` and
  `packaging/rpm/build-rpm.sh`.
- **Arch** — `packaging/arch/PKGBUILD`.
- **Flatpak** — `packaging/flatpak/dev.rashix.LiveChatStudio.yml` (experimental;
  layer-shell and OBS plugin access inside Flatpak are limited).
- **AppImage** — `packaging/appimage/build-appimage.sh` (run on an older
  glibc distro such as Ubuntu 24.04 / Debian trixie with `appimagetool`).

Build binary packages on their target distribution (or distro-specific CI) so
they link the distribution's own GTK4/libadwaita/glibc rather than Nix store
paths. See `packaging/README.md` for notes and the Snap limitation.

### Post-install desktop refresh (optional)

```bash
sudo update-desktop-database /usr/local/share/applications
sudo gtk-update-icon-cache -f -t /usr/local/share/icons/hicolor 2>/dev/null || true
```

### OBS plugin installation

If Meson built the plugin, it is installed into `<libdir>/obs-plugins`. OBS
packages that search the system plugin directory will find it after restarting
OBS. If your OBS uses a different path (Flatpak, custom build), pass it at
configure time:

```bash
meson setup build --prefix=/usr/local -Dobs_plugin_dir=/path/to/obs/plugins
```

For per-user OBS installs (including Flatpak-compatible native paths), run
from a source checkout:

```bash
./scripts/install-obs-plugin.sh
```

This installs `live-chat-overlay.so`, its locale file and its source icon under
`${XDG_CONFIG_HOME:-$HOME/.config}/obs-studio/plugins/live-chat-overlay/`.
Restart OBS, then add source **Live Chat Overlay**. Flatpak OBS cannot see host
plugins unless the plugin is added inside the Flatpak environment.

On Windows, copy `obs-plugins\64bit\live-chat-overlay.dll` from the portable
package to `<OBS install>\obs-plugins\64bit\` and
`data\obs-plugins\live-chat-overlay\` to
`<OBS install>\data\obs-plugins\live-chat-overlay\`, restart OBS and add
source **Live Chat Overlay**. The plugin reads the named mapping
`Local\live-chat-obs-<surface>`; hidden overlays keep updating it.

### Non-Nix source checkout

For source checkouts on other distributions, the `bin/` wrappers use
`build/live-chat-overlay` when present, otherwise an installed
`libexec/live-chat-overlay` next to the prefix. If system Python lacks the
broker packages, the launcher tries `nix develop` when Nix is installed;
otherwise install `python3-requests`/`python3-websockets` (or equivalent) and
rerun.

```bash
meson setup build
meson compile -C build
./bin/live-chat-studio
```

### Uninstall

If installed with a package manager use that tool. For a manual Meson install,
remove the files listed above from the chosen prefix (or reinstall from a
clean package build with your package manager).

## Optional runtime tools

These are only invoked when the related feature is enabled:

- `curl` / `curl.exe` — download URL alert images and Media widget media
- `pw-play`, `paplay` or `mpv` (Linux), PowerShell `MediaPlayer` (Windows)
  — alert sounds
- `spd-say` (Linux), PowerShell `System.Speech` (Windows) — spoken alert TTS
- Studio output discovery uses GDK monitor connectors (Hyprland, Sway, River
  and X11); `niri msg outputs` and `xrandr --query` are optional fallbacks
  (automatic first output always works); Windows enumerates monitors natively
- `tar` / `tar.exe` — Studio config export/import
- `ffmpeg` and `ffprobe` — optional video playback in the Embedded video widget (`/path/to/video.mp4` or direct URL)

On Wayland, use a compositor with `wlr-layer-shell`; GNOME/Mutter and KDE
Plasma do not expose it directly. On X11, a compositing manager is needed for
transparent overlay alpha and a warning is logged if none is detected. X11
output selection uses XRandR when available (otherwise the full X screen), and
its render scale comes from `LIVE_CHAT_OVERLAY_X11_SCALE`, `GDK_SCALE` or
`Xft.dpi` (integer 1–4, default 1).

Live Chat Studio itself makes no network calls; only the Python broker connects
to public YouTube/Twitch/Kick endpoints. Those endpoints are unofficial web
endpoints and can change without notice.

---

<p align="center">
  <sub><strong>Live Chat Studio</strong> · Built by <a href="https://github.com/mrashieee">Muhammad Rashid K</a> · MIT licensed · © 2026</sub>
</p>
