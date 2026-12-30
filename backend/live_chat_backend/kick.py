# Copyright (c) 2026 Muhammad Rashid K
from __future__ import annotations

import asyncio
import json
import re
import time
import urllib.parse
import uuid

import requests
import websockets

from .config import UA
from .emotes import kick_emote_text

KICK_HEADERS = {
    "User-Agent": UA,
    "Accept": "application/json",
    "Origin": "https://kick.com",
}


def kick_channel_slug(url: str) -> str | None:
    s = url.strip()
    if not s:
        return None
    if not re.match(r"https?://", s):
        s = (
            "https://" + s
            if "kick.com" in s.lower()
            else "https://kick.com/" + s.lstrip("/@")
        )
    parsed = urllib.parse.urlparse(s)
    if "kick.com" not in (parsed.netloc or "").lower():
        return None
    parts = [p for p in parsed.path.split("/") if p]
    if not parts:
        return None
    slug = parts[0].lower()
    if slug in (
        "categories",
        "following",
        "browse",
        "video",
        "videos",
        "clips",
        "search",
    ):
        return None
    if not re.fullmatch(r"[a-z0-9_.-]+", slug):
        return None
    return slug


def kick_prepare(session: requests.Session, slug: str):
    referer = f"https://kick.com/{slug}"
    headers = {**KICK_HEADERS, "Referer": referer}
    resp = session.get(
        f"https://kick.com/api/v2/channels/{urllib.parse.quote(slug)}",
        headers=headers,
        timeout=20,
    )
    resp.raise_for_status()
    info = resp.json()
    channel_id = info.get("id")
    chatroom_id = (info.get("chatroom") or {}).get("id")
    if not channel_id or not chatroom_id:
        raise ValueError("Kick channel or chatroom not found")
    client_id = str(uuid.uuid4())
    json_headers = {**headers, "Content-Type": "application/json"}
    auth_resp = session.post(
        "https://web.kick.com/api/v1/realtime/auth/connection",
        headers=json_headers,
        json={"client_id": client_id},
        timeout=20,
    )
    auth_resp.raise_for_status()
    token = ((auth_resp.json().get("data") or {}).get("token")) or ""
    capability_body = {
        "client": {"id": client_id, "type": "web"},
        "capabilities": {
            "accepted_providers": [{"provider": "pusher"}, {"provider": "centrifugo"}]
        },
    }
    desc_resp = session.post(
        f"https://web.kick.com/api/v1/realtime/channels/{channel_id}/chat/connection",
        headers=json_headers,
        json=capability_body,
        timeout=20,
    )
    desc_resp.raise_for_status()
    connections = (desc_resp.json().get("data") or {}).get("connections") or []
    centrifugo = next(
        (
            c
            for c in connections
            if isinstance(c, dict) and c.get("provider") == "centrifugo"
        ),
        None,
    )
    if not centrifugo:
        raise ValueError("Kick realtime Centrifugo provider unavailable")
    ws_url = (centrifugo.get("credentials") or {}).get("url")
    if not ws_url:
        raise ValueError("Kick websocket URL missing")
    return chatroom_id, token, ws_url


def handle_kick_event(event: str, payload: dict, sink) -> None:
    if event == "App\\Events\\ChatMessageEvent":
        sender = payload.get("sender") or {}
        author = sender.get("username") or payload.get("username") or "Kick"
        text = kick_emote_text(str(payload.get("content") or ""))
        if author and text:
            sink.emit("kk", "chat", author, text)
        return
    if event == "App\\Events\\SubscriptionEvent":
        user = payload.get("user") or {}
        author = (
            payload.get("username")
            or user.get("username")
            or (payload.get("sender") or {}).get("username")
            or "Kick"
        )
        months = (
            payload.get("months")
            or payload.get("count")
            or payload.get("duration")
            or 1
        )
        try:
            months_num = int(months)
        except (TypeError, ValueError):
            months_num = 1
        text = (
            payload.get("message") or f"{author} subscribed for {months_num} month(s)"
        )
        sink.emit("kk", "sub", author, text, "RESUB" if months_num > 1 else "SUB")
        return
    if event == "App\\Events\\GiftedSubscriptionsEvent":
        author = (
            payload.get("gifter_username")
            or payload.get("gifterUsername")
            or payload.get("username")
            or "Anonymous"
        )
        total = (
            payload.get("gifted_total")
            or payload.get("total")
            or len(payload.get("gifted_usernames") or [])
            or 1
        )
        sink.emit(
            "kk", "sub", author, f"{author} gifted {total} subscription(s)", "GIFT"
        )
        return
    if event in ("App\\Events\\StreamHostEvent", "App\\Events\\HostEvent"):
        author = (
            payload.get("host_username")
            or payload.get("hostUsername")
            or payload.get("username")
            or (payload.get("host") or {}).get("username")
            or "Kick"
        )
        viewers = (
            payload.get("viewer_count")
            or payload.get("viewers")
            or payload.get("host_viewers")
            or payload.get("hostViewers")
        )
        text = (
            f"{author} hosted with {viewers} viewers"
            if viewers
            else f"{author} hosted the stream"
        )
        sink.emit("kk", "sub", author, text, "RAID")


async def kick_loop(
    slug: str, chatroom_id, token: str, ws_url: str, sink, stop_event=None
) -> None:
    headers = {"Origin": "https://kick.com", "User-Agent": UA}
    async with websockets.connect(
        ws_url,
        additional_headers=headers,
        ping_interval=20,
        ping_timeout=20,
        open_timeout=15,
    ) as ws:
        await ws.send(json.dumps({"id": 1, "connect": {"token": token}}))
        first = json.loads(await asyncio.wait_for(ws.recv(), timeout=15))
        if isinstance(first, dict) and first.get("error"):
            raise RuntimeError(f"Kick connect failed: {first.get('error')}")
        sink.system("kk", f"Connected to Kick chat ({slug})", "kk-ok")
        await ws.send(
            json.dumps(
                {"id": 2, "subscribe": {"channel": f"chatrooms.{chatroom_id}.v2"}}
            )
        )
        async for raw_msg in ws:
            if stop_event and stop_event.is_set():
                return
            if isinstance(raw_msg, bytes):
                raw_msg = raw_msg.decode("utf-8", "replace")
            for raw_line in str(raw_msg).splitlines():
                raw_line = raw_line.strip()
                if not raw_line:
                    continue
                try:
                    msg = json.loads(raw_line)
                except (TypeError, ValueError):
                    continue
                if not msg:
                    await ws.send("{}")
                    continue
                if isinstance(msg, dict) and "id" in msg and msg.get("error"):
                    raise RuntimeError(f"Kick subscribe failed: {msg.get('error')}")
                push = msg.get("push") if isinstance(msg, dict) else None
                if not isinstance(push, dict):
                    continue
                pub = push.get("pub") or {}
                data = pub.get("data") or {}
                if not isinstance(data, dict):
                    continue
                event = data.get("event") or (pub.get("tags") or {}).get("event") or ""
                payload = data.get("data")
                if isinstance(payload, str):
                    try:
                        payload = json.loads(payload)
                    except ValueError:
                        payload = {}
                if not isinstance(payload, dict):
                    payload = {}
                if event and isinstance(event, str):
                    handle_kick_event(event, payload, sink)


def kick_worker(url: str, sink, stop_event=None) -> None:
    slug = kick_channel_slug(url)
    if not slug:
        sink.system("kk", f"Could not parse Kick channel from: {url}", "kk-parse")
        return
    session = requests.Session()
    while not (stop_event and stop_event.is_set()):
        try:
            chatroom_id, token, ws_url = kick_prepare(session, slug)
            asyncio.run(kick_loop(slug, chatroom_id, token, ws_url, sink, stop_event))
            time.sleep(1)
        except Exception as exc:  # noqa: BLE001
            sink.system("kk", f"Kick chat error: {exc}", "kk-error")
            time.sleep(8)
