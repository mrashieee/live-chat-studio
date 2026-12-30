# Copyright (c) 2026 Muhammad Rashid K
from __future__ import annotations

import asyncio
import re
import time
import urllib.parse

import websockets

from .emotes import twitch_emote_text


def twitch_channel(url: str) -> str | None:
    s = url.strip()
    if not s:
        return None
    if not re.match(r"https?://", s):
        s = "https://www.twitch.tv/" + s.lstrip("/@")
    parsed = urllib.parse.urlparse(s)
    if "twitch.tv" not in (parsed.netloc or "").lower():
        return None
    parts = [p for p in parsed.path.split("/") if p]
    if not parts:
        return None
    channel = parts[0].lower()
    if channel in ("directory", "videos", "search"):
        return None
    return channel


def irc_unescape(value: str) -> str:
    return (
        value.replace("\\s", " ")
        .replace("\\:", ";")
        .replace("\\\\", "\\")
        .replace("\\r", "\r")
        .replace("\\n", "\n")
    )


def parse_irc_tags(raw: str) -> dict[str, str]:
    tags: dict[str, str] = {}
    if not raw.startswith("@"):
        return tags
    for pair in raw[1:].split(";"):
        if "=" in pair:
            k, v = pair.split("=", 1)
            tags[k] = irc_unescape(v)
        else:
            tags[pair] = ""
    return tags


async def twitch_loop(channel: str, sink, stop_event=None) -> None:
    uri = "wss://irc-ws.chat.twitch.tv:443"
    while not (stop_event and stop_event.is_set()):
        try:
            async with websockets.connect(uri, ping_interval=30, ping_timeout=20) as ws:
                await ws.send("CAP REQ :twitch.tv/tags twitch.tv/commands")
                await ws.send("PASS SCHMOOPIIE")
                await ws.send("NICK justinfan12345")
                await ws.send(f"JOIN #{channel}")
                sink.system("tw", f"Connected to Twitch chat (#{channel})", "tw-ok")
                async for raw_msg in ws:
                    if stop_event and stop_event.is_set():
                        return
                    for line in str(raw_msg).split("\r\n"):
                        if not line:
                            continue
                        if line.startswith("PING"):
                            await ws.send("PONG :tmi.twitch.tv")
                            continue
                        tags: dict[str, str] = {}
                        rest = line
                        if rest.startswith("@"):
                            tag_part, rest = rest.split(" ", 1)
                            tags = parse_irc_tags(tag_part)
                        if rest.startswith(":"):
                            prefix, rest = rest[1:].split(" ", 1)
                        else:
                            prefix = ""
                        if " :" in rest:
                            head, trailing = rest.split(" :", 1)
                        else:
                            head, trailing = rest, ""
                        parts = head.split()
                        if not parts:
                            continue
                        command = parts[0]
                        nick = prefix.split("!", 1)[0] if prefix else ""
                        if command == "PRIVMSG":
                            author = tags.get("display-name") or nick or "Twitch"
                            text = twitch_emote_text(trailing, tags.get("emotes", ""))
                            bits = tags.get("bits")
                            if bits:
                                sink.emit("tw", "bits", author, text, f"{bits} bits")
                            else:
                                sink.emit("tw", "chat", author, text)
                        elif command == "USERNOTICE":
                            msg_id = tags.get("msg-id", "")
                            if msg_id in (
                                "sub",
                                "resub",
                                "subgift",
                                "submysterygift",
                                "giftpaidupgrade",
                                "primepaidupgrade",
                                "raid",
                                "announcement",
                            ):
                                author = (
                                    tags.get("display-name")
                                    or tags.get("login")
                                    or "Twitch"
                                )
                                text = tags.get("system-msg") or trailing
                                badge = {
                                    "sub": "SUB",
                                    "resub": "RESUB",
                                    "subgift": "GIFT",
                                    "submysterygift": "GIFT",
                                    "giftpaidupgrade": "SUB",
                                    "primepaidupgrade": "SUB",
                                    "raid": "RAID",
                                    "announcement": "ANNOUNCE",
                                }.get(msg_id, "EVENT")
                                if text:
                                    sink.emit("tw", "sub", author, text, badge)
                        elif command == "RECONNECT":
                            break
        except Exception as exc:  # noqa: BLE001
            sink.system("tw", f"Twitch chat error: {exc}", "tw-error")
            await asyncio.sleep(6)


def twitch_worker(url: str, sink, stop_event=None) -> None:
    channel = twitch_channel(url)
    if not channel:
        sink.system("tw", f"Could not parse Twitch channel from: {url}", "tw-parse")
        return
    while not (stop_event and stop_event.is_set()):
        try:
            asyncio.run(twitch_loop(channel, sink, stop_event))
        except Exception as exc:  # noqa: BLE001
            sink.system("tw", f"Twitch chat error: {exc}", "tw-error")
            time.sleep(6)
