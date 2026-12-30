#!/usr/bin/env bash
# Copyright (c) 2026 Muhammad Rashid K
set -euo pipefail
dir="$(cd "$(dirname "$(readlink -f "$0")")/.." && pwd)"
cd "$dir"
python3 -m py_compile backend/chat_backend.py backend/live_chat_backend/*.py \
    tests/test_backend.py packaging/windows/dll_closure.py
for f in bin/* scripts/*.sh packaging/windows/assemble.sh; do bash -n "$f"; done
if python3 -c 'import requests, websockets' >/dev/null 2>&1; then
    python3 tests/test_backend.py
elif command -v nix >/dev/null 2>&1; then
    nix develop "$dir" --accept-flake-config --command python3 tests/test_backend.py
else
    echo "skipping backend tests: python3 lacks requests/websockets" >&2
fi
if [[ -n "${NIX_CFLAGS_COMPILE:-}" ]] && command -v meson >/dev/null 2>&1; then
    if [[ ! -f build/build.ninja ]]; then
        meson setup build >/dev/null
    fi
    meson compile -C build
else
    nix develop "$dir" --accept-flake-config -c bash -c 'set -e; if [[ ! -f build/build.ninja ]]; then meson setup build >/dev/null; fi; meson compile -C build'
fi
echo "checks passed"
