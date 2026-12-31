#!/usr/bin/env bash
# Copyright (c) 2026 Muhammad Rashid K
# Install the native Live Chat Overlay OBS source plugin for the current user.
set -euo pipefail
root="$(cd "$(dirname "$(readlink -f "$0")")/.." && pwd)"
src="$root/build/live-chat-overlay-obs.so"
if [[ ! -f "$src" ]]; then
    echo "OBS plugin is not built. Run:" >&2
    echo "  nix develop --accept-flake-config -c bash -c 'meson compile -C build'" >&2
    exit 1
fi
dest="${XDG_CONFIG_HOME:-$HOME/.config}/obs-studio/plugins/live-chat-overlay"
install -Dm755 "$src" "$dest/bin/64bit/live-chat-overlay.so"
install -Dm644 "$root/src/obs/data/locale/en-US.ini" "$dest/data/locale/en-US.ini"
install -Dm644 "$root/src/obs/data/icon.png" "$dest/data/icon.png"
echo "Installed OBS plugin: $dest/bin/64bit/live-chat-overlay.so"
echo "Restart OBS, then add source: + > Live Chat Overlay"
