#!/usr/bin/env python3
# Copyright (c) 2026 Muhammad Rashid K
"""Copy the MSYS2/MinGW runtime DLL closure needed by staged Windows binaries.

Usage: dll_closure.py <mingw64-prefix> <staging-dir> <root> [<root> ...]

Each root is a path relative to the staging directory (an .exe, .dll or a
directory of DLLs). Imports are followed recursively and matching DLLs are
copied from <mingw64-prefix>/bin into the staging root. Windows system DLLs
that are not present in the prefix are ignored.
"""

from __future__ import annotations

import shutil
import subprocess
import sys
from pathlib import Path


def imports_of(path: Path) -> list[str]:
    out = subprocess.run(
        ["objdump", "-p", str(path)],
        check=True,
        capture_output=True,
        text=True,
        errors="replace",
    ).stdout
    names = []
    for line in out.splitlines():
        line = line.strip()
        if line.startswith("DLL Name:"):
            names.append(line.split(":", 1)[1].strip())
    return names


def main() -> int:
    if len(sys.argv) < 4:
        print(__doc__, file=sys.stderr)
        return 2
    prefix = Path(sys.argv[1])
    staging = Path(sys.argv[2])
    bin_dir = prefix / "bin"
    available = {p.name.lower(): p for p in bin_dir.glob("*.dll")}

    queue: list[Path] = []
    for arg in sys.argv[3:]:
        target = staging / arg
        if target.is_dir():
            queue.extend(sorted(target.glob("*.dll")))
        else:
            queue.append(target)

    needed: dict[str, Path] = {}
    seen_roots: set[Path] = set()
    while queue:
        item = queue.pop(0)
        if item in seen_roots:
            continue
        seen_roots.add(item)
        for name in imports_of(item):
            low = name.lower()
            if low in needed:
                continue
            src = available.get(low)
            if src is None:
                continue  # system DLL or provided elsewhere (e.g. python/)
            needed[low] = src
            queue.append(src)

    for src in sorted(needed.values(), key=lambda p: p.name.lower()):
        dst = staging / src.name
        if not dst.exists():
            shutil.copy2(src, dst)
    print(f"copied {len(needed)} runtime DLLs")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
