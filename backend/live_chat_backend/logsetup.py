# Copyright (c) 2026 Muhammad Rashid K
"""Shared append-only log-file setup for the Python broker."""

from __future__ import annotations

import os
import platform
import sys
import threading
import time
from pathlib import Path

from . import __version__ as VERSION
from .config import state_dir


def log_file_path() -> Path:
    return state_dir() / "live-chat-studio.log"


def _stamp() -> str:
    return time.strftime("%Y-%m-%d %H:%M:%S")


class _LogTee:
    """Mirror stderr to both the terminal and the shared log file."""

    def __init__(self, original, logfile) -> None:
        self.original = original
        self.log = logfile
        self._buf = ""
        self._lock = threading.Lock()

    def write(self, data) -> int:
        if not isinstance(data, str):
            data = str(data)
        if self.original is not None:
            try:
                self.original.write(data)
            except Exception:
                pass
        with self._lock:
            self._buf += data
            while "\n" in self._buf:
                line, self._buf = self._buf.split("\n", 1)
                try:
                    self.log.write(f"{_stamp()} {line}\n")
                    self.log.flush()
                except Exception:
                    pass
        return len(data)

    def flush(self) -> None:
        if self.original is not None:
            try:
                self.original.flush()
            except Exception:
                pass
        with self._lock:
            try:
                self.log.flush()
            except Exception:
                pass

    def isatty(self) -> bool:
        try:
            return bool(self.original and self.original.isatty())
        except Exception:
            return False

    @property
    def encoding(self) -> str:
        return "utf-8"

    @property
    def errors(self) -> str:
        return "replace"

    def fileno(self):
        if self.original is None:
            raise OSError("no stderr")
        return self.original.fileno()


class _LinePrefixer:
    """Prefix lines with timestamps when stderr already points at the log file."""

    def __init__(self, target) -> None:
        self.target = target
        self._buf = ""
        self._lock = threading.Lock()

    def write(self, data) -> int:
        if not isinstance(data, str):
            data = str(data)
        with self._lock:
            self._buf += data
            while "\n" in self._buf:
                line, self._buf = self._buf.split("\n", 1)
                try:
                    self.target.write(f"{_stamp()} {line}\n")
                    self.target.flush()
                except Exception:
                    pass
        return len(data)

    def flush(self) -> None:
        try:
            self.target.flush()
        except Exception:
            pass

    def isatty(self) -> bool:
        return False

    @property
    def encoding(self) -> str:
        return "utf-8"

    @property
    def errors(self) -> str:
        return "replace"

    def fileno(self):
        return self.target.fileno()


def init_logging(component: str = "broker") -> None:
    """Write a versioned header and mirror broker diagnostics to the log file."""
    global _initialized
    if _initialized:
        return
    _initialized = True

    path = log_file_path()
    try:
        path.parent.mkdir(parents=True, exist_ok=True)
        with open(path, "a", encoding="utf-8", errors="replace") as f:
            f.write(
                f"\n===== Live Chat Studio {VERSION} | {_stamp()} | "
                f"{component} | python {platform.python_version()} =====\n"
            )
    except OSError:
        return

    # When the parent overlay already redirected stderr to the same log file,
    # don't mirror lines twice.
    try:
        if sys.stderr is not None and sys.stderr.fileno() >= 0:
            st = os.fstat(sys.stderr.fileno())
            lf = os.stat(path)
            if st.st_dev == lf.st_dev and st.st_ino == lf.st_ino:
                sys.stderr = _LinePrefixer(sys.stderr)
                return
    except (OSError, ValueError, AttributeError):
        pass

    try:
        logfile = open(path, "a", encoding="utf-8", errors="replace", buffering=1)
    except OSError:
        return
    sys.stderr = _LogTee(sys.stderr, logfile)


_initialized = False
