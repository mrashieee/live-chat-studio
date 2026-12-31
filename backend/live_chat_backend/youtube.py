# Copyright (c) 2026 Muhammad Rashid K
from __future__ import annotations

import json
import re
import sys
import time
import urllib.parse

import requests

from .config import UA
from .emotes import ensure_youtube_emoji

YOUTUBE_HEADERS = {
    "User-Agent": UA,
    "Accept-Language": "en-US,en;q=0.9",
}


def extract_json_after(text: str, marker: str):
    idx = text.find(marker)
    if idx < 0:
        return None
    start = text.find("{", idx)
    if start < 0:
        return None
    depth = 0
    in_str = False
    esc = False
    for i in range(start, len(text)):
        c = text[i]
        if in_str:
            if esc:
                esc = False
            elif c == "\\":
                esc = True
            elif c == '"':
                in_str = False
        else:
            if c == '"':
                in_str = True
            elif c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
                if depth == 0:
                    try:
                        return json.loads(text[start : i + 1])
                    except ValueError:
                        return None
    return None


def runs_text(obj, use_emote_images: bool = False) -> str:
    if not obj:
        return ""
    if isinstance(obj, str):
        return obj
    if "simpleText" in obj:
        return obj["simpleText"]
    parts: list[str] = []
    for run in obj.get("runs", []) or []:
        if "text" in run:
            parts.append(run["text"])
        elif "emoji" in run:
            emoji = run["emoji"]
            emoji_id = emoji.get("emojiId", "")
            if emoji_id and any(ord(ch) > 127 for ch in emoji_id):
                parts.append(emoji_id)
                continue
            label = (
                ((emoji.get("image") or {}).get("accessibility") or {}).get(
                    "accessibilityData"
                )
                or {}
            ).get("label", "")
            if use_emote_images:
                thumbs = (emoji.get("image") or {}).get("thumbnails") or []
                url = ""
                if thumbs and isinstance(thumbs[0], dict):
                    url = thumbs[0].get("url", "")
                token = ensure_youtube_emoji(url, label) if url else None
                if token:
                    parts.append(token)
                    continue
            shortcut = (emoji.get("shortcuts") or [""])[0]
            parts.append(label or shortcut or emoji_id)
    return "".join(parts)


def fetch_like_count_from_html(html: str) -> int | None:
    """Extract the exact like count embedded in a YouTube watch page."""
    for pattern in (
        r'"likeCount":"([0-9]+)"',
        r'\\"likeCount\\":\\"([0-9]+)\\"',
        r'"likeCount"\s*:\s*"([0-9]+)"',
    ):
        match = re.search(pattern, html)
        if match:
            try:
                return int(match.group(1))
            except ValueError:
                return None
    return None


def parse_view_count(text: str) -> int | None:
    """Parse a YouTube live viewer phrase such as '1,234 watching now' or '1.2K'."""
    m = re.search(
        r"([0-9][0-9.,]*)\s*(thousand|million|billion|[KMB])?", text, re.IGNORECASE
    )
    if not m:
        return None
    try:
        value = float(m.group(1).replace(",", ""))
    except ValueError:
        return None
    suffix = (m.group(2) or "").lower()
    mult = {
        "k": 1_000,
        "thousand": 1_000,
        "m": 1_000_000,
        "million": 1_000_000,
        "b": 1_000_000_000,
        "billion": 1_000_000_000,
    }.get(suffix, 1)
    return max(0, int(round(value * mult)))


def parse_live_view_count_from_html(html: str) -> int | None:
    patterns = (
        r'"videoViewCountRenderer":\{"viewCount":\{"simpleText":"([^"]+)"',
        r'"videoViewCountRenderer":\{"viewCount":\{"runs":\[\{"text":"([^"]+)"',
        r'"videoViewCountRenderer":[^{}]*"originalViewCount":"([^"]+)"',
        r'"viewCount":"([0-9][0-9.,KMB]*)"',
    )
    for pattern in patterns:
        match = re.search(pattern, html, re.IGNORECASE)
        if match:
            count = parse_view_count(match.group(1))
            if count is not None:
                return count
    return None


def fetch_watch_stats(
    session: requests.Session, watch_url: str
) -> tuple[int | None, int | None]:
    try:
        resp = session.get(watch_url, headers=YOUTUBE_HEADERS, timeout=20)
        if resp.status_code != 200:
            return None, None
        return fetch_like_count_from_html(resp.text), parse_live_view_count_from_html(
            resp.text
        )
    except requests.RequestException:
        return None, None


def fetch_like_count(session: requests.Session, watch_url: str) -> int | None:
    likes, _views = fetch_watch_stats(session, watch_url)
    return likes


def youtube_video_id(url: str) -> str | None:
    s = url.strip()
    if re.fullmatch(r"[A-Za-z0-9_-]{11}", s):
        return s
    m = re.search(r"(?:v=|youtu\.be/|/live/|/embed/|/shorts/)([A-Za-z0-9_-]{11})", s)
    return m.group(1) if m else None


def resolve_youtube_video(session: requests.Session, url: str) -> str | None:
    vid = youtube_video_id(url)
    if vid:
        return vid
    raw = url.strip()
    if not re.match(r"https?://", raw):
        if raw.startswith("@"):
            raw = "https://www.youtube.com/" + raw
        else:
            raw = "https://www.youtube.com/@" + raw.lstrip("/@")
    for candidate in [raw.rstrip("/") + "/live", raw]:
        try:
            resp = session.get(
                candidate, headers=YOUTUBE_HEADERS, timeout=20, allow_redirects=True
            )
        except requests.RequestException:
            continue
        vid = youtube_video_id(resp.url)
        if vid:
            return vid
        # A channel /live page only has a watch canonical URL while the channel
        # is actually live. Offline channels list past streams instead, so do
        # not pick an arbitrary videoId from those cards.
        m = re.search(
            r'<link rel="canonical" href="https://www\.youtube\.com/watch\?v=([A-Za-z0-9_-]{11})"',
            resp.text,
        )
        if m:
            return m.group(1)
        if '"isLiveNow":true' in resp.text:
            m = re.search(r'"externalVideoId"\s*:\s*"([A-Za-z0-9_-]{11})"', resp.text)
            if not m:
                m = re.search(r'"videoId"\s*:\s*"([A-Za-z0-9_-]{11})"', resp.text)
            if m:
                return m.group(1)
    return None


def _find_continuation_token_in(obj):
    if isinstance(obj, dict):
        for key in (
            "reloadContinuationData",
            "invalidationContinuationData",
            "timedContinuationData",
            "liveChatReplayContinuationData",
        ):
            data = obj.get(key)
            if isinstance(data, dict) and data.get("continuation"):
                return data["continuation"]
        cc = obj.get("continuationCommand")
        if isinstance(cc, dict) and cc.get("token"):
            return cc["token"]
        for value in obj.values():
            found = _find_continuation_token_in(value)
            if found:
                return found
    elif isinstance(obj, list):
        for value in obj:
            found = _find_continuation_token_in(value)
            if found:
                return found
    return None


def find_live_chat_token(obj):
    if isinstance(obj, dict):
        if "liveChatRenderer" in obj:
            token = _find_continuation_token_in(obj["liveChatRenderer"])
            if token:
                return token
        for value in obj.values():
            token = find_live_chat_token(value)
            if token:
                return token
    elif isinstance(obj, list):
        for value in obj:
            token = find_live_chat_token(value)
            if token:
                return token
    return None


def find_continuation(resp: dict) -> tuple[str | None, int]:
    cont = (resp.get("continuationContents") or {}).get("liveChatContinuation") or {}
    timeout_ms = 3000
    for item in cont.get("continuations", []) or []:
        if isinstance(item, dict) and item.get("timeoutMs"):
            try:
                timeout_ms = int(item["timeoutMs"])
            except (TypeError, ValueError):
                pass
        for key in (
            "invalidationContinuationData",
            "timedContinuationData",
            "reloadContinuationData",
            "liveChatReplayContinuationData",
        ):
            data = item.get(key) if isinstance(item, dict) else None
            if isinstance(data, dict) and data.get("continuation"):
                return data["continuation"], timeout_ms
    return None, timeout_ms


def parse_youtube_action(action: dict, sink) -> None:
    item = (action.get("addChatItemAction") or {}).get("item") or {}
    if not item:
        return
    if "liveChatTextMessageRenderer" in item:
        r = item["liveChatTextMessageRenderer"]
        author = runs_text(r.get("authorName")) or "YouTube"
        text = runs_text(r.get("message"), use_emote_images=True)
        if text:
            sink.emit("yt", "chat", author, text)
        return
    if "liveChatPaidRenderer" in item:
        r = item["liveChatPaidRenderer"]
        author = runs_text(r.get("authorName")) or "YouTube"
        amount = runs_text(r.get("purchaseAmountText"))
        text = (
            runs_text(r.get("message"), use_emote_images=True) or f"Super Chat {amount}"
        )
        sink.emit("yt", "superchat", author, text, amount)
        return
    if "liveChatPaidStickerRenderer" in item:
        r = item["liveChatPaidStickerRenderer"]
        author = runs_text(r.get("authorName")) or "YouTube"
        amount = runs_text(r.get("purchaseAmountText"))
        sink.emit("yt", "superchat", author, "Sent a Super Sticker", amount)
        return
    if "liveChatMembershipItemRenderer" in item:
        r = item["liveChatMembershipItemRenderer"]
        author = runs_text(r.get("authorName")) or "YouTube"
        text = (
            runs_text(r.get("message"), use_emote_images=True)
            or "Became a channel member"
        )
        sink.emit("yt", "sub", author, text, "MEMBER")
        return
    if "liveChatSponsorshipsGiftPurchaseAnnouncementRenderer" in item:
        r = item["liveChatSponsorshipsGiftPurchaseAnnouncementRenderer"]
        author = runs_text(r.get("authorName")) or "YouTube"
        header = r.get("header") or {}
        text = (
            runs_text(header.get("primaryText"), use_emote_images=True)
            or "Gifted channel memberships"
        )
        sink.emit("yt", "sub", author, text, "GIFT")
        return
    if "liveChatSponsorshipsGiftRedemptionAnnouncementRenderer" in item:
        r = item["liveChatSponsorshipsGiftRedemptionAnnouncementRenderer"]
        author = runs_text(r.get("authorName")) or "YouTube"
        text = (
            runs_text(r.get("message"), use_emote_images=True)
            or "Redeemed a gifted membership"
        )
        sink.emit("yt", "sub", author, text, "MEMBER")


def parse_subscriber_count(text: str) -> int | None:
    """Parse an English YouTube subscriber phrase like '190 subscribers' or
    '15.8 million subscribers' into an integer."""
    m = re.search(
        r"([0-9][0-9.,]*)\s*(thousand|million|billion|[KMB])?\s+subscribers",
        text,
        re.IGNORECASE,
    )
    if not m:
        return None
    try:
        value = float(m.group(1).replace(",", ""))
    except ValueError:
        return None
    suffix = (m.group(2) or "").lower()
    mult = {
        "k": 1_000,
        "thousand": 1_000,
        "m": 1_000_000,
        "million": 1_000_000,
        "b": 1_000_000_000,
        "billion": 1_000_000_000,
    }.get(suffix, 1)
    return int(round(value * mult))


def fetch_subscriber_count(session: requests.Session, url: str) -> int | None:
    raw = url.strip()
    if not raw:
        return None
    if re.match(r"https?://", raw):
        candidates = [raw]
    elif raw.startswith("@"):
        candidates = ["https://www.youtube.com/" + raw]
    else:
        candidates = ["https://www.youtube.com/@" + raw.lstrip("/@")]
    is_video_url = bool(youtube_video_id(raw)) or bool(
        re.search(r"(?:youtube\.com/watch|youtu\.be/|/shorts/|/embed/)", raw)
    )
    channel_patterns = (
        # Channel page header: "190 subscribers, 31 videos" / "15.8 million subscribers, 506 videos"
        r'"accessibilityLabel":"([0-9][0-9.,]*\s*(?:thousand|million|billion|[KMB])?\s+subscribers,\s*[0-9][^"]*videos)"',
        r'"content":"([0-9][0-9.,]*\s*(?:thousand|million|billion|[KMB])?\s+subscribers[^"]*)"',
    )
    video_patterns = (
        # Watch page owner channel metadata.
        r'"subscriberCountText":\{"accessibility":\{"accessibilityData":\{"label":"([^"]+)"',
        r'"subscriberCountText":\{"simpleText":"([^"]+)"',
    )
    fallback_patterns = (
        r'"subscriberCountText":\{"accessibility":\{"accessibilityData":\{"label":"([^"]+)"',
        r'"subscriberCountText":\{"simpleText":"([^"]+)"',
        r'"accessibilityLabel":"([0-9][0-9.,]*\s*(?:thousand|million|billion|[KMB])?\s+subscribers[^"]*)"',
    )
    patterns = (
        video_patterns if is_video_url else channel_patterns
    ) + fallback_patterns
    for candidate in candidates:
        try:
            resp = session.get(
                candidate, headers=YOUTUBE_HEADERS, timeout=20, allow_redirects=True
            )
        except requests.RequestException:
            continue
        if resp.status_code != 200:
            continue
        for pattern in patterns:
            match = re.search(pattern, resp.text, re.IGNORECASE)
            if not match:
                continue
            count = parse_subscriber_count(match.group(1))
            if count is not None:
                return count
    return None


def youtube_global_subs_worker(url: str, sink, stop_event=None) -> None:
    """Periodically poll the channel's total subscriber count. The stats
    overlay only displays it when stats_yt_global_subs is enabled."""
    session = requests.Session()
    while not (stop_event and stop_event.is_set()):
        try:
            count = fetch_subscriber_count(session, url)
            if count is not None:
                sink.emit("yt", "subs_total", "YouTube", str(count), "")
        except Exception as exc:  # noqa: BLE001
            print(
                f"[youtube] subscriber poll error: {exc}", file=sys.stderr, flush=True
            )
        deadline = time.time() + 30.0
        while time.time() < deadline:
            if stop_event and stop_event.is_set():
                return
            time.sleep(0.25)


def youtube_worker(url: str, sink, stop_event=None) -> None:
    session = requests.Session()
    while not (stop_event and stop_event.is_set()):
        try:
            video_id = resolve_youtube_video(session, url)
            if not video_id:
                # Being offline is normal; do not spam the overlay with system
                # notices while waiting for the channel to go live.
                print(
                    f"[youtube] no active live stream for {url}; waiting",
                    file=sys.stderr,
                    flush=True,
                )
                time.sleep(15)
                continue
            watch_url = f"https://www.youtube.com/watch?v={video_id}&hl=en"
            resp = session.get(watch_url, headers=YOUTUBE_HEADERS, timeout=20)
            resp.raise_for_status()
            html = resp.text
            ytcfg = extract_json_after(html, "ytcfg.set({") or {}
            data = extract_json_after(html, "ytInitialData")
            api_key = (
                ytcfg.get("INNERTUBE_API_KEY")
                or "AIzaSyAO_FJ2SlqU8Q4STEHLGCilw_Y9_11qcW8"
            )
            client_version = ytcfg.get("INNERTUBE_CLIENT_VERSION") or "2.20260101.00.00"
            token = find_live_chat_token(data) if data else None
            if not token:
                print(
                    f"[youtube] no live chat found for video {video_id}; waiting",
                    file=sys.stderr,
                    flush=True,
                )
                time.sleep(15)
                continue
            sink.system("yt", f"Connected to YouTube live chat ({video_id})", "yt-ok")
            last_likes = -1
            initial_likes = fetch_like_count_from_html(html)
            if initial_likes is not None:
                last_likes = initial_likes
                sink.emit("yt", "likes", "YouTube", str(initial_likes), "")
            initial_views = parse_live_view_count_from_html(html)
            if initial_views is not None:
                sink.emit("yt", "views", "YouTube", str(initial_views), "")
            next_likes_poll = time.time() + 20.0
            poll_url = (
                "https://www.youtube.com/youtubei/v1/live_chat/get_live_chat"
                f"?key={urllib.parse.quote(api_key)}&prettyPrint=false"
            )
            headers = {
                **YOUTUBE_HEADERS,
                "Content-Type": "application/json",
                "Origin": "https://www.youtube.com",
                "Referer": watch_url,
                "X-YouTube-Client-Name": "1",
                "X-YouTube-Client-Version": client_version,
            }
            context = {
                "client": {
                    "clientName": "WEB",
                    "clientVersion": client_version,
                    "hl": "en",
                    "gl": "US",
                }
            }
            while not (stop_event and stop_event.is_set()):
                if time.time() >= next_likes_poll:
                    next_likes_poll = time.time() + 20.0
                    likes, views = fetch_watch_stats(session, watch_url)
                    if likes is not None:
                        # Broadcast on every poll so overlays that connect late
                        # (or restart) receive the current snapshot too.
                        last_likes = likes
                        sink.emit("yt", "likes", "YouTube", str(likes), "")
                    if views is not None:
                        sink.emit("yt", "views", "YouTube", str(views), "")
                payload = {"context": context, "continuation": token}
                chat_resp = session.post(
                    poll_url, headers=headers, json=payload, timeout=20
                )
                chat_resp.raise_for_status()
                chat_json = chat_resp.json()
                cont = (chat_json.get("continuationContents") or {}).get(
                    "liveChatContinuation"
                ) or {}
                for action in cont.get("actions") or []:
                    if isinstance(action, dict):
                        parse_youtube_action(action, sink)
                next_token, timeout_ms = find_continuation(chat_json)
                if not next_token:
                    break
                token = next_token
                time.sleep(max(1.0, min(timeout_ms / 1000.0, 5.0)))
        except Exception as exc:  # noqa: BLE001
            print(f"[youtube] chat error: {exc}", file=sys.stderr, flush=True)
            time.sleep(8)
