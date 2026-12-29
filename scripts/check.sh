#!/usr/bin/env bash
set -euo pipefail
dir="$(cd "$(dirname "$(readlink -f "$0")")/.." && pwd)"
cd "$dir"
python3 -m py_compile backend/chat_backend.py backend/live_chat_backend/*.py
for f in bin/* scripts/*.sh; do bash -n "$f"; done
if [[ -f build/build.ninja ]] && command -v meson >/dev/null 2>&1; then
    meson compile -C build
else
    nix develop "$dir" --accept-flake-config -c bash -c 'set -e; meson setup build >/dev/null 2>&1 || true; meson compile -C build'
fi
echo "checks passed"
