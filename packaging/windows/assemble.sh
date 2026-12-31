#!/usr/bin/env bash
# Copyright (c) 2026 Muhammad Rashid K
# Assemble a self-contained Windows x64 folder for Live Chat Studio.
#
# Usage:
#   packaging/windows/assemble.sh <build-dir> <mingw64-prefix> <python-dir> <out-dir>
#
#   build-dir       Meson cross/native build directory containing
#                   live-chat-studio-bin.exe and live-chat-overlay-bin.exe
#   mingw64-prefix  MSYS2 mingw64 prefix (e.g. /mingw64 or an extracted MSYS2 root)
#   python-dir      Windows embeddable Python with requests + websockets in
#                   Lib/site-packages
#   out-dir         Output folder (created/cleaned), e.g. dist/windows/LiveChatStudio
#
# Optional environment:
#   LOADERS_CACHE   pre-generated gdk-pixbuf loaders.cache (otherwise generated)
#   SCHEMAS_COMPILED pre-generated gschemas.compiled (otherwise generated)
#   BUNDLED_FONT    .ttf/.otf font to copy into share/fonts
#   OBS_PLUGIN_DLL  Windows OBS plugin DLL to include in the package
set -euo pipefail

if [[ $# -ne 4 ]]; then
  sed -n '2,20p' "$0" >&2
  exit 2
fi

repo="$(cd "$(dirname "$(readlink -f "$0")")/../.." && pwd)"
build_dir="$(readlink -f "$1")"
mingw="$(readlink -f "$2")"
python_dir="$(readlink -f "$3")"
out="$(readlink -f -m "$4")"

rm -rf "$out"
mkdir -p "$out/backend" "$out/etc/fonts" "$out/lib/gdk-pixbuf-2.0/2.10.0/loaders" \
         "$out/share/glib-2.0/schemas" "$out/share/icons" "$out/share/fonts" "$out/docs"

cp "$build_dir/live-chat-studio-bin.exe" "$out/live-chat-studio.exe"
cp "$build_dir/live-chat-overlay-bin.exe" "$out/live-chat-overlay.exe"
cp "$mingw/bin/gspawn-win64-helper.exe" "$mingw/bin/gspawn-win64-helper-console.exe" "$out/"

# Python broker runtime.
cp -a "$python_dir" "$out/python"
pth="$(find "$out/python" -maxdepth 1 -name 'python*._pth' | head -1 || true)"
if [[ -n "$pth" ]]; then
  cat > "$pth" <<'PTH'
python314.zip
.
Lib\site-packages
..\backend
import site
PTH
fi

# Backend package.
cp "$repo/backend/chat_backend.py" "$out/backend/"
cp -a "$repo/backend/live_chat_backend" "$out/backend/"
find "$out/backend" -name '__pycache__' -type d -prune -exec rm -rf {} +

# Fontconfig and optional bundled fallback font.
cp "$repo/packaging/windows/fonts.conf" "$out/etc/fonts/fonts.conf"
if [[ -n "${BUNDLED_FONT:-}" && -f "${BUNDLED_FONT}" ]]; then
  cp "${BUNDLED_FONT}" "$out/share/fonts/"
fi

# GdkPixbuf loaders (PNG/JPEG/GIF/SVG/... used for alerts, media and icons).
cp "$mingw"/lib/gdk-pixbuf-2.0/2.10.0/loaders/*.dll \
   "$out/lib/gdk-pixbuf-2.0/2.10.0/loaders/"
cache="$out/lib/gdk-pixbuf-2.0/2.10.0/loaders.cache"
if [[ -n "${LOADERS_CACHE:-}" && -f "${LOADERS_CACHE}" ]]; then
  cp "${LOADERS_CACHE}" "$cache"
elif command -v gdk-pixbuf-query-loaders >/dev/null 2>&1; then
  (cd "$out" && gdk-pixbuf-query-loaders \
    lib/gdk-pixbuf-2.0/2.10.0/loaders/*.dll > "$cache")
elif [[ -x "$mingw/bin/gdk-pixbuf-query-loaders.exe" ]] && command -v wine >/dev/null 2>&1; then
  (cd "$out" && wine "$mingw/bin/gdk-pixbuf-query-loaders.exe" \
    lib/gdk-pixbuf-2.0/2.10.0/loaders/*.dll > "$cache" 2>/dev/null)
else
  echo "warning: no gdk-pixbuf-query-loaders; pass LOADERS_CACHE" >&2
fi

# GSettings schemas and icon themes.
cp "$mingw"/share/glib-2.0/schemas/*.xml "$out/share/glib-2.0/schemas/"
if [[ -n "${SCHEMAS_COMPILED:-}" && -f "${SCHEMAS_COMPILED}" ]]; then
  cp "${SCHEMAS_COMPILED}" "$out/share/glib-2.0/schemas/gschemas.compiled"
elif command -v glib-compile-schemas >/dev/null 2>&1; then
  glib-compile-schemas "$out/share/glib-2.0/schemas"
elif [[ -x "$mingw/bin/glib-compile-schemas.exe" ]] && command -v wine >/dev/null 2>&1; then
  (cd "$out" && wine "$mingw/bin/glib-compile-schemas.exe" --strict \
    share/glib-2.0/schemas >/dev/null 2>&1)
fi
for theme in Adwaita AdwaitaLegacy hicolor; do
  if [[ -d "$mingw/share/icons/$theme" ]]; then
    cp -a "$mingw/share/icons/$theme" "$out/share/icons/"
  fi
done
if [[ -d "$mingw/share/mime" ]]; then
  cp -a "$mingw/share/mime" "$out/share/"
fi

# Optional Windows OBS plugin DLL.
if [[ -n "${OBS_PLUGIN_DLL:-}" && -f "${OBS_PLUGIN_DLL}" ]]; then
  mkdir -p "$out/obs-plugins/64bit" "$out/data/obs-plugins/live-chat-overlay/locale"
  cp "${OBS_PLUGIN_DLL}" "$out/obs-plugins/64bit/live-chat-overlay.dll"
  cp "$repo/src/obs/data/locale/en-US.ini" "$out/data/obs-plugins/live-chat-overlay/locale/"
  cp "$repo/src/obs/data/icon.png" "$out/data/obs-plugins/live-chat-overlay/icon.png"
fi

# Documentation.
for f in README.md CHANGELOG.md LICENSE NOTICE.md AI_DISCLOSURE.md; do
  cp "$repo/$f" "$out/"
done
cp "$repo/packaging/windows/README-WINDOWS.txt" "$out/README-WINDOWS.txt"
cp -a "$repo/docs/." "$out/docs/"
find "$out/docs" -name '*.png' -o -name '*.gif' | head -1 >/dev/null || true

# Runtime DLL closure for all staged executables, helpers and image loaders.
python3 "$repo/packaging/windows/dll_closure.py" "$mingw" "$out" \
  live-chat-studio.exe live-chat-overlay.exe \
  gspawn-win64-helper.exe gspawn-win64-helper-console.exe \
  lib/gdk-pixbuf-2.0/2.10.0/loaders

echo "Windows package assembled at $out"
