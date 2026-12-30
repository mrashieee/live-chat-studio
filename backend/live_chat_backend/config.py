# Copyright (c) 2026 Muhammad Rashid K
from __future__ import annotations

import os
from pathlib import Path

UA = (
    "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 "
    "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36"
)


def config_path() -> Path:
    return (
        Path(os.environ.get("XDG_CONFIG_HOME", Path.home() / ".config"))
        / "live-chat-overlay"
        / "config.conf"
    )


def state_dir() -> Path:
    return (
        Path(os.environ.get("XDG_STATE_HOME", Path.home() / ".local" / "state"))
        / "live-chat-overlay"
    )


def cache_dir() -> Path:
    return (
        Path(os.environ.get("XDG_CACHE_HOME", Path.home() / ".cache"))
        / "live-chat-overlay"
    )


def _truthy(value: str) -> bool:
    return value.strip().lower() in ("1", "true", "yes", "on")


def service_enabled(cfg: dict[str, str], service: str) -> bool:
    """Return whether a streaming service is opted in.

    Configs from before the service switches only stored a URL: a present
    URL means enabled, so existing installs keep connecting. New configs write
    an explicit <service>_enabled=true/false key.
    """
    key = f"{service}_enabled"
    if key not in cfg:
        return True
    return _truthy(cfg[key])


def active_service_url(cfg: dict[str, str], service: str) -> str:
    if not service_enabled(cfg, service):
        return ""
    return cfg.get(f"{service}_url", "").strip()


def load_config(path: Path | None = None) -> dict[str, str]:
    path = path or config_path()
    cfg: dict[str, str] = {
        "youtube_url": "",
        "twitch_url": "",
        "kick_url": "",
    }
    try:
        for line in path.read_text(encoding="utf-8").splitlines():
            line = line.strip()
            if not line or line.startswith("#") or "=" not in line:
                continue
            key, value = line.split("=", 1)
            cfg[key.strip()] = value.strip()
    except OSError:
        pass
    return cfg
