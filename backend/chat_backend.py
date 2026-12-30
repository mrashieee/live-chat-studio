# Copyright (c) 2026 Muhammad Rashid K
"""Compatibility entry point for the shared chat broker.

The implementation lives in the :mod:`live_chat_backend` package. Existing
scripts that call `python3 backend/chat_backend.py` continue to work.
"""
from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from live_chat_backend.broker import main

if __name__ == "__main__":
    raise SystemExit(main())
