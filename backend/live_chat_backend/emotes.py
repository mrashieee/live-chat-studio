# Copyright (c) 2026 Muhammad Rashid K
from __future__ import annotations

import hashlib
import re
from pathlib import Path

import requests

from .config import UA, cache_dir

TWITCH_KNOWN: dict[str, bool] = {}
KICK_KNOWN: dict[str, bool] = {}
YOUTUBE_KNOWN: dict[str, bool] = {}


def emote_cache_dir() -> Path:
    return cache_dir() / "emotes"


def _cache_path(cache_id: str) -> Path:
    return emote_cache_dir() / f"{cache_id}.png"


def _valid_image_head(head: bytes) -> bool:
    return (
        head.startswith(bytes([0x89]) + b"PNG")
        or head.startswith(b"GIF87a")
        or head.startswith(b"GIF89a")
        or head.startswith(b"RIFF")
        or head.startswith(bytes([0xFF, 0xD8]))
    )


def _download_to_cache(cache_id: str, url: str, timeout: int = 12) -> bool:
    if not cache_id:
        return False
    path = _cache_path(cache_id)
    if path.exists() and path.stat().st_size > 0:
        return True
    try:
        resp = requests.get(
            url, headers={"User-Agent": UA, "Accept": "image/*"}, timeout=timeout
        )
        if resp.status_code != 200 or len(resp.content) <= 8:
            return False
        if not _valid_image_head(resp.content[:16]):
            return False
        emote_cache_dir().mkdir(parents=True, exist_ok=True)
        tmp = path.with_suffix(".tmp")
        tmp.write_bytes(resp.content)
        tmp.replace(path)
        return True
    except requests.RequestException:
        return False


def ensure_twitch_emote(emote_id: str) -> bool:
    if not re.fullmatch(r"[A-Za-z0-9_]+", emote_id or ""):
        return False
    if emote_id in TWITCH_KNOWN:
        return TWITCH_KNOWN[emote_id]
    ok = False
    for size in ("2.0", "1.0"):
        url = (
            f"https://static-cdn.jtvnw.net/emoticons/v2/{emote_id}/default/dark/{size}"
        )
        if _download_to_cache(emote_id, url):
            ok = True
            break
    TWITCH_KNOWN[emote_id] = ok
    return ok


def twitch_emote_text(text: str, emotes_tag: str) -> str:
    if not emotes_tag:
        return text
    ranges: list[tuple[int, int, str]] = []
    for group in emotes_tag.split("/"):
        if ":" not in group:
            continue
        emote_id, spans = group.split(":", 1)
        for span in spans.split(","):
            if "-" not in span:
                continue
            try:
                start_s, end_s = span.split("-", 1)
                start, end = int(start_s), int(end_s)
            except ValueError:
                continue
            if start < 0 or end < start or start >= len(text) or end >= len(text):
                continue
            ranges.append((start, end, emote_id))
    if not ranges:
        return text
    ranges.sort()
    out: list[str] = []
    pos = 0
    for start, end, emote_id in ranges:
        if start < pos:
            continue
        if not ensure_twitch_emote(emote_id):
            continue
        out.append(text[pos:start])
        out.append("\x01" + emote_id + "\x02")
        pos = end + 1
    out.append(text[pos:])
    return "".join(out)


KICK_EMOTE_RE = re.compile(r"\[emote:(\d+):([^\]]+)\]")


def ensure_kick_emote(emote_id: str) -> bool:
    if not re.fullmatch(r"[0-9]+", emote_id or ""):
        return False
    cache_id = f"kick_{emote_id}"
    if cache_id in KICK_KNOWN:
        return KICK_KNOWN[cache_id]
    url = f"https://files.kick.com/emotes/{emote_id}/fullsize"
    ok = _download_to_cache(cache_id, url)
    KICK_KNOWN[cache_id] = ok
    return ok


def kick_clean_text(text: str) -> str:
    return KICK_EMOTE_RE.sub(lambda m: m.group(2), text or "")


def kick_emote_text(text: str) -> str:
    def repl(match: re.Match[str]) -> str:
        emote_id, name = match.group(1), match.group(2)
        if ensure_kick_emote(emote_id):
            return "\x01kick_" + emote_id + "\x02"
        return name

    return KICK_EMOTE_RE.sub(repl, text or "")


def ensure_youtube_emoji(url: str, label: str = "") -> str | None:
    if not url.startswith("https://"):
        return None
    cache_id = "yt_" + hashlib.sha1(url.encode("utf-8")).hexdigest()[:12]
    if cache_id in YOUTUBE_KNOWN:
        return "\x01" + cache_id + "\x02" if YOUTUBE_KNOWN[cache_id] else None
    ok = _download_to_cache(cache_id, url)
    YOUTUBE_KNOWN[cache_id] = ok
    if ok:
        return "\x01" + cache_id + "\x02"
    return None
