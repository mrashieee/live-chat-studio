#!/usr/bin/env bash
set -euo pipefail
dir="$(cd "$(dirname "$(readlink -f "$0")")/.." && pwd)"
cd "$dir"
python3 -m py_compile backend/chat_backend.py backend/live_chat_backend/*.py
for f in bin/* scripts/*.sh; do bash -n "$f"; done
if [[ -n "${NIX_CFLAGS_COMPILE:-}" && -f build/build.ninja ]] && command -v meson >/dev/null 2>&1; then
    meson compile -C build
else
    nix develop "$dir" --accept-flake-config -c bash -c 'set -e; if [[ ! -f build/build.ninja ]]; then meson setup build >/dev/null; fi; meson compile -C build'
fi
echo "checks passed"
