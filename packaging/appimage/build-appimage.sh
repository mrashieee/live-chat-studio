#!/usr/bin/env bash
# Build a portable AppImage. Run on the oldest supported glibc-based distro
# (recommended: Ubuntu 24.04 or Debian trixie) with build dependencies installed.
# Requires appimagetool (https://github.com/AppImage/appimagetool) and optionally
# linuxdeploy for bundling additional libraries. The script builds an AppDir with
# meson install --prefix=/usr into the AppDir, so launchers resolve libexec and
# backend relative to the AppImage mount.
set -euo pipefail
root="$(cd "$(dirname "$(readlink -f "$0")")/../.." && pwd)"
dist="$root/dist"
appdir="$dist/AppDir"
builddir="$dist/appimage-build"
version="$(sed -n "s/^[[:space:]]*version[[:space:]]*:[[:space:]]*'\([^']*\)'.*/\1/p" "$root/meson.build" | head -1)"
arch="${ARCH:-$(uname -m)}"
appimagetool_bin="${APPIMAGETOOL:-appimagetool}"
rm -rf "$builddir" "$appdir"
mkdir -p "$dist"

meson setup "$builddir" "$root" \
  --prefix=/usr \
  --libdir=lib \
  --libexecdir=libexec \
  --buildtype=release \
  -Dobs_plugin_dir=lib/obs-plugins
meson compile -C "$builddir"
DESTDIR="$appdir" meson install -C "$builddir" --no-rebuild

cat > "$appdir/AppRun" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
HERE="$(dirname "$(readlink -f "$0")")"
exec "$HERE/usr/bin/live-chat-studio" "$@"
EOF
chmod +x "$appdir/AppRun"
cp "$root/data/dev.rashix.LiveChatStudio.desktop" "$appdir/dev.rashix.LiveChatStudio.desktop"
cp "$root/data/icons/dev.rashix.LiveChatStudio.png" "$appdir/dev.rashix.LiveChatStudio.png"
cp "$root/data/icons/dev.rashix.LiveChatStudio.svg" "$appdir/dev.rashix.LiveChatStudio.svg"

if command -v "$appimagetool_bin" >/dev/null 2>&1; then
  "$appimagetool_bin" --no-appstream "$appdir" "$dist/live-chat-overlay-$version-$arch.AppImage"
  echo "Built $dist/live-chat-overlay-$version-$arch.AppImage"
else
  echo "AppDir ready at $appdir; install appimagetool to finish the AppImage." >&2
  echo "Set APPIMAGETOOL=/path/to/appimagetool and rerun." >&2
fi
