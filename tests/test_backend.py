#!/usr/bin/env python3
# Copyright (c) 2026 Muhammad Rashid K
"""Offline regression tests for the Python backend helpers."""

from __future__ import annotations

import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "backend"))

from live_chat_backend.config import (  # noqa: E402
    active_service_url,
    load_config,
    service_enabled,
)
from live_chat_backend.youtube import (  # noqa: E402
    parse_live_view_count_from_html,
    parse_subscriber_count,
    parse_view_count,
    parse_youtube_action,
    youtube_video_id,
)


class Sink:
    def __init__(self) -> None:
        self.events: list[tuple[str, ...]] = []

    def emit(
        self, platform: str, kind: str, author: str, text: str, badge: str = ""
    ) -> None:
        self.events.append((platform, kind, author, text, badge))

    def system(self, platform: str, text: str, key: str | None = None) -> None:
        self.events.append((platform, "system", text, key or ""))


def test_subscriber_parsing() -> None:
    assert parse_subscriber_count("190 subscribers") == 190
    assert parse_subscriber_count("15.8 million subscribers") == 15_800_000
    assert parse_subscriber_count("1.2K subscribers") == 1_200
    assert parse_subscriber_count("15.8 million subscribers, 123 videos") == 15_800_000
    assert parse_subscriber_count("no numbers here") is None


def test_view_count_parsing() -> None:
    assert parse_view_count("1,234 watching now") == 1234
    assert parse_view_count("1.2K watching now") == 1200
    assert parse_view_count("2.5 million watching now") == 2_500_000
    assert parse_view_count("no viewers here") is None
    html = (
        '({"videoViewCountRenderer":{"viewCount":{"simpleText":"1,234 watching now"},'
        '"isLive":true}})'
    )
    assert parse_live_view_count_from_html(html) == 1234
    assert parse_live_view_count_from_html('{"viewCount":"4321"}') == 4321
    assert parse_live_view_count_from_html("no count") is None


def test_video_ids() -> None:
    assert (
        youtube_video_id("https://www.youtube.com/watch?v=4t4AQ15yj1M") == "4t4AQ15yj1M"
    )
    assert youtube_video_id("https://youtu.be/4t4AQ15yj1M") == "4t4AQ15yj1M"
    assert youtube_video_id("https://www.youtube.com/@rashocean/live") is None
    assert youtube_video_id("4t4AQ15yj1M") == "4t4AQ15yj1M"


def test_youtube_action_parsing() -> None:
    sink = Sink()
    parse_youtube_action(
        {
            "addChatItemAction": {
                "item": {
                    "liveChatTextMessageRenderer": {
                        "authorName": {"simpleText": "@viewer"},
                        "message": {"runs": [{"text": "hello chat"}]},
                    }
                }
            }
        },
        sink,
    )
    assert sink.events == [("yt", "chat", "@viewer", "hello chat", "")]

    sink = Sink()
    parse_youtube_action(
        {
            "addChatItemAction": {
                "item": {
                    "liveChatPaidRenderer": {
                        "authorName": {"simpleText": "@supporter"},
                        "purchaseAmountText": {"simpleText": "₹100.00"},
                        "message": {"runs": [{"text": "keep it up"}]},
                    }
                }
            }
        },
        sink,
    )
    assert sink.events == [("yt", "superchat", "@supporter", "keep it up", "₹100.00")]


def test_load_config() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "config.conf"
        path.write_text(
            "# comment\n"
            "youtube_url=https://www.youtube.com/@rashocean\n"
            "superchat_currency=₹\n"
            "stats_yt_global_subs=true\n",
            encoding="utf-8",
        )
        cfg = load_config(path)
        assert cfg["youtube_url"] == "https://www.youtube.com/@rashocean"
        assert cfg["superchat_currency"] == "₹"
        assert cfg["stats_yt_global_subs"] == "true"
        assert cfg["twitch_url"] == ""
        assert cfg["kick_url"] == ""


def test_service_enabled() -> None:
    # Legacy config without *_enabled keys: a link means the service is on.
    legacy = {"youtube_url": "https://youtube.com/@rashocean", "twitch_url": ""}
    assert service_enabled(legacy, "youtube") is True
    assert active_service_url(legacy, "youtube") == "https://youtube.com/@rashocean"
    assert service_enabled(legacy, "twitch") is True
    assert active_service_url(legacy, "twitch") == ""

    # New config writes explicit switches; off ignores even a saved link.
    opted_out = {
        "youtube_url": "https://youtube.com/@rashocean",
        "youtube_enabled": "false",
        "twitch_url": "https://twitch.tv/rashocean",
        "twitch_enabled": "true",
        "kick_enabled": "on",
        "kick_url": "",
    }
    assert service_enabled(opted_out, "youtube") is False
    assert active_service_url(opted_out, "youtube") == ""
    assert service_enabled(opted_out, "twitch") is True
    assert active_service_url(opted_out, "twitch") == "https://twitch.tv/rashocean"
    assert service_enabled(opted_out, "kick") is True
    assert active_service_url(opted_out, "kick") == ""


def main() -> int:
    tests = [
        test_subscriber_parsing,
        test_view_count_parsing,
        test_video_ids,
        test_youtube_action_parsing,
        test_load_config,
        test_service_enabled,
    ]
    for test in tests:
        test()
        print(f"ok {test.__name__}")
    print("backend tests passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
