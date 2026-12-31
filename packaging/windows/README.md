# Windows packaging

The Windows distribution is a self-contained portable folder
(`LiveChatStudio`). It contains the Studio GUI, the overlay executable, the
Python broker runtime, GTK/Cairo/Pango/GLib/GdkPixbuf DLLs, GSettings schemas,
Adwaita icons, GdkPixbuf loaders, the optional OBS source plugin DLL and docs.
No installer, admin rights or separately installed Python are needed.

## Layout

```text
LiveChatStudio/
  live-chat-studio.exe        GTK4/libadwaita control room (GUI subsystem, app icon)
  live-chat-overlay.exe       overlay binary; also the CLI
  gspawn-win64-helper*.exe    GLib child-process helpers
  *.dll                       MinGW runtime closure
  backend/                    Python broker package
  python/                     CPython embeddable runtime + requests/websockets
  etc/fonts/fonts.conf        fontconfig config (Windows fonts + bundled fallback)
  lib/gdk-pixbuf-2.0/...      image loaders + loaders.cache
  share/glib-2.0/schemas/     compiled GSettings schemas
  share/icons/                Adwaita / AdwaitaLegacy / hicolor icon themes
  share/fonts/                bundled DejaVuSans fallback
  obs-plugins/64bit/live-chat-overlay.dll
  data/obs-plugins/live-chat-overlay/locale/en-US.ini
  data/obs-plugins/live-chat-overlay/icon.png
  README-WINDOWS.txt, README.md, docs/, LICENSE, CHANGELOG.md, NOTICE.md
```

Studio launches the overlays with
`live-chat-overlay.exe [--alerts|--stats|--media|--widget ID]`.
The overlay automatically prefers `python/python.exe` for the broker and falls
back to `LIVE_CHAT_OVERLAY_PYTHON`, then `python` on `PATH`.

## Native MSYS2 build

Install the MINGW64 toolchain and dependencies from an MSYS2 MINGW64 shell:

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

Meson builds `build/live-chat-studio-bin.exe` and
`build/live-chat-overlay-bin.exe`. On Windows the Studio target uses the GUI
subsystem and embeds `data/icons/dev.rashix.LiveChatStudio.ico`.

## Python embeddable runtime

Download the 64-bit Windows embeddable ZIP for the Python version you want from
python.org, extract it to a folder `python-runtime/`, and install the two pure
Python broker dependencies for Windows CPython:

```bash
curl -LO https://www.python.org/ftp/python/3.14.11/python-3.14.11-embed-amd64.zip
mkdir python-runtime && cd python-runtime
unzip ../python-3.14.11-embed-amd64.zip
# Host Python with pip (Linux or Windows):
python -m pip install --target Lib/site-packages \
  --platform win_amd64 --python-version 3.14 \
  --implementation cp --abi cp314 --only-binary=:all: \
  requests websockets
```

The assembly script rewrites `python*._pth` so `Lib/site-packages` and
`..\backend` are importable by the embedded interpreter.

## Assemble the portable folder

```bash
packaging/windows/assemble.sh build /mingw64 python-runtime dist/windows/LiveChatStudio
```

Arguments:

1. Meson build directory containing the two `*-bin.exe` binaries.
2. MinGW64 prefix containing `bin/*.dll`, `bin/gspawn-win64-helper*.exe`,
   GdkPixbuf loaders, schemas and icon themes (for example `/mingw64` on MSYS2,
   or an extracted MSYS2 root used by the Linux cross-build).
3. Prepared embeddable Python directory (above).
4. Output folder (cleaned before assembly).

The script computes the required DLL closure by parsing PE import tables
(`packaging/windows/dll_closure.py`), compiles the GSettings schema and
generates `loaders.cache`. On Linux, `gdk-pixbuf-query-loaders.exe` and
`glib-compile-schemas.exe` can be run through Wine; alternatively pass
`LOADERS_CACHE=...` and `SCHEMAS_COMPILED=...` pre-generated files. Set
`BUNDLED_FONT=/path/to/DejaVuSans.ttf` to include the fallback font and
`OBS_PLUGIN_DLL=/path/to/live-chat-overlay.dll` to include the OBS source.

Create the ZIP from the parent directory:

```bash
cd dist/windows && zip -qr ../live-chat-studio-0.6.0-windows-x64.zip LiveChatStudio
```

## OBS plugin (Windows)

The plugin source is `src/obs/live-chat-overlay.cpp`. It only needs the OBS
source headers and an import library for the 17 symbols in
`packaging/windows/obs-plugin.def` (the table below matches OBS Studio 33.1):

```bash
# 1. Headers from OBS Studio 33.1.0 source (OBS-Studio-33.1.0-Sources.tar.gz):
mkdir -p /tmp/obs-sdk/include/obs
cp -a obs-src/libobs/. /tmp/obs-sdk/include/obs/
cat > /tmp/obs-sdk/include/obs/obsconfig.h <<'EOF'
#pragma once
#define OBS_DATA_PATH "data"
#define OBS_PLUGIN_PATH "obs-plugins/64bit"
#define OBS_PLUGIN_DESTINATION "obs-plugins/64bit"
#define OBS_RELEASE_CANDIDATE 0
#define OBS_BETA 0
#ifndef OBS_INSTALL_PREFIX
#define OBS_INSTALL_PREFIX ""
#endif
EOF

# 2. Import library from the 19 exports listed in obs-plugin.def
x86_64-w64-mingw32-dlltool -d packaging/windows/obs-plugin.def -l /tmp/obs-sdk/libobs.dll.a

# 3. Compile and link the plugin (static C++ runtime; only obs.dll and system DLLs remain)
x86_64-w64-mingw32-g++ -std=c++17 -O2 -DWIN32_LEAN_AND_MEAN -DNOMINMAX \
  -DHAVE_OBS_SOURCE_ICONS \
  -I/tmp/obs-sdk/include -Isrc/obs -c src/obs/live-chat-overlay.cpp -o /tmp/obs-sdk/plugin.o
x86_64-w64-mingw32-g++ -shared -o live-chat-overlay.dll /tmp/obs-sdk/plugin.o \
  /tmp/obs-sdk/libobs.dll.a -static-libgcc -static-libstdc++ -lws2_32
```

On Nix cross builds add the mcfgthread include and link it statically:
`-I<prefix>/include` and `-L<prefix>/lib -Wl,-Bstatic -lmcfgthread -Wl,-Bdynamic`.
The resulting DLL imports only `KERNEL32.dll`, `msvcrt.dll`, `ntdll.dll` and
`obs.dll`; it is self-contained and loads in OBS Studio 33.x.

## Runtime notes

- Overlay and Studio environment:
  - `PANGOCAIRO_BACKEND=fc` is set by `setup_windows_runtime_env()` so Pango
    uses fontconfig/FreeType and finds Windows fonts consistently.
  - `FONTCONFIG_FILE` points at `etc/fonts/fonts.conf` when present.
  - `GDK_PIXBUF_MODULE_FILE` points at the bundled `loaders.cache`.
  - `GSETTINGS_SCHEMA_DIR` and `XDG_DATA_DIRS` point at bundled `share/`.
- `LIVE_CHAT_OVERLAY_WIN_SCALE=1..4` overrides the per-monitor DPI scale.
- Config and state live under `%USERPROFILE%\.config\live-chat-overlay`,
  `%USERPROFILE%\.local\state\live-chat-overlay` and
  `%USERPROFILE%\.cache\live-chat-overlay`.
- IPC uses deterministic loopback TCP ports `23000 + (FNV-1a(key) % 12000)`
  computed identically in `src/overlay/broker.cpp` and
  `backend/live_chat_backend/broker.py`.

## Verification performed in this repository

Under Wine 11 + Xvfb on Linux, with the assembled folder:

- Studio opens (GTK4, bundled fonts/icons/schemas), shows the first-run setup
  with no overlays running, starts/stops only the selected overlays and the
  bundled Python broker from the header switch, and reports LIVE status.
- Overlay chat renders feed lines from a test broker; alerts render the demo
  queue; media loads a PNG; widgets render and accept IPC commands.
- Hide/show hides the window from the screen while the OBS named mapping keeps
  advancing frames; WS_EX_LAYERED/TRANSPARENT/TOPMOST/TOOLWINDOW/NOACTIVATE
  styles and edit-mode toggle were inspected with Win32 APIs.
- The Windows OBS plugin DLL loads against OBS 33.1 API stubs, registers the
  source, opens `Local\live-chat-obs-alerts`, reads a 500×300 frame from the
  running alerts overlay and drives texture create/update/draw.
- Real Windows 10/11 hardware and the OBS GUI are not available in this
  environment; report hardware-specific issues on the issue tracker.

---

Built by [Muhammad Rashid K](https://github.com/mrashieee) · Live Chat Studio · MIT licensed · © 2026
