# Copyright (c) 2026 Muhammad Rashid K
from __future__ import annotations

import base64
import threading
import time


def encode_fields(fields: list[str]) -> str:
    return "\t".join(
        base64.b64encode(f.encode("utf-8", "replace")).decode("ascii") for f in fields
    )


def encode_message(
    platform: str, kind: str, author: str, text: str, badge: str = ""
) -> str:
    return encode_fields([platform, kind, author, text, badge])


PLATFORM_LABELS = {"yt": "YouTube", "tw": "Twitch", "kk": "Kick"}


class SystemThrottle:
    def __init__(self, cooldown: float = 30.0) -> None:
        self.cooldown = cooldown
        self._last: dict[str, float] = {}
        self._lock = threading.Lock()

    def allow(self, key: str) -> bool:
        now = time.time()
        with self._lock:
            if now - self._last.get(key, 0.0) < self.cooldown:
                return False
            self._last[key] = now
            return True
