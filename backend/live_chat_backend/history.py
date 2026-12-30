# Copyright (c) 2026 Muhammad Rashid K
from __future__ import annotations

import base64
import threading
import time
from collections import deque
from pathlib import Path

from .config import state_dir

COMMENTS_MAX = 1000
ALERTS_MAX = 100


def _encode_history_line(msg: tuple[str, str, str, str, str]) -> str:
    platform, kind, author, text, badge = msg
    ts = str(int(time.time()))
    fields = [ts] + [
        base64.b64encode(v.encode("utf-8", "replace")).decode("ascii")
        for v in (platform, kind, author, text, badge)
    ]
    return "\t".join(fields)


class HistoryStore:
    """Persists the comment (1000) and special-alert (100) histories."""

    def __init__(self, directory: Path | None = None) -> None:
        self.dir = directory or state_dir()
        self.comments_path = self.dir / "comments.history.tsv"
        self.alerts_path = self.dir / "alerts.history.tsv"
        self._comments: deque[str] = deque(maxlen=COMMENTS_MAX)
        self._alerts: deque[str] = deque(maxlen=ALERTS_MAX)
        self._comment_rewrites = 0
        self._alert_rewrites = 0
        self._lock = threading.Lock()
        self._load(self.comments_path, self._comments, COMMENTS_MAX)
        self._load(self.alerts_path, self._alerts, ALERTS_MAX)

    def _load(self, path: Path, lines: deque[str], limit: int) -> None:
        try:
            raw = [l for l in path.read_text(encoding="utf-8").splitlines() if l]
        except OSError:
            return
        for line in raw[-limit:]:
            lines.append(line)
        if len(raw) > limit:
            self._rewrite(path, lines)

    def _rewrite(self, path: Path, lines: deque[str]) -> None:
        try:
            path.parent.mkdir(parents=True, exist_ok=True)
            tmp = path.with_suffix(".tmp")
            tmp.write_text("".join(l + "\n" for l in lines), encoding="utf-8")
            tmp.replace(path)
        except OSError:
            pass

    def record(
        self, platform: str, kind: str, author: str, text: str, badge: str
    ) -> None:
        if kind in ("system", "likes", "subs_total"):
            return
        line = _encode_history_line((platform, kind, author, text, badge))
        with self._lock:
            self._comments.append(line)
            self._comment_rewrites += 1
            try:
                self.dir.mkdir(parents=True, exist_ok=True)
                with self.comments_path.open("a", encoding="utf-8") as fh:
                    fh.write(line + "\n")
            except OSError:
                pass
            if self._comment_rewrites >= 50:
                self._comment_rewrites = 0
                self._rewrite(self.comments_path, self._comments)
            if kind in ("superchat", "sub", "bits"):
                self._alerts.append(line)
                self._alert_rewrites += 1
                try:
                    with self.alerts_path.open("a", encoding="utf-8") as fh:
                        fh.write(line + "\n")
                except OSError:
                    pass
                if self._alert_rewrites >= 20:
                    self._alert_rewrites = 0
                    self._rewrite(self.alerts_path, self._alerts)

    def snapshot(self) -> dict[str, str]:
        with self._lock:
            return {
                "comments": "\n".join(self._comments),
                "alerts": "\n".join(self._alerts),
            }
