from __future__ import annotations

import argparse
import fcntl
import os
import signal
import socket
import sys
import threading
import time
from pathlib import Path

from .config import config_path, load_config, state_dir
from .history import HistoryStore
from .kick import kick_worker
from .protocol import PLATFORM_LABELS, SystemThrottle, encode_message
from .twitch import twitch_worker
from .youtube import youtube_global_subs_worker, youtube_worker


def broker_socket_path() -> Path:
    runtime = os.environ.get("XDG_RUNTIME_DIR")
    name = "live-chat-broker.sock"
    if runtime:
        return Path(runtime) / name
    return Path("/tmp") / f"live-chat-broker-{os.getuid()}.sock"


class Sink:
    """Per-generation emitter handed to platform workers."""

    def __init__(self, broker: "Broker", generation: int) -> None:
        self.broker = broker
        self.generation = generation

    def emit(
        self, platform: str, kind: str, author: str, text: str, badge: str = ""
    ) -> None:
        self.broker.publish(self.generation, platform, kind, author, text, badge)

    def system(self, platform: str, text: str, key: str | None = None) -> None:
        label = PLATFORM_LABELS.get(platform, "Info")
        self.broker.publish_system(self.generation, platform, label, text, key)


class Broker:
    def __init__(self, cfg_path: Path) -> None:
        self.cfg_path = cfg_path
        self.history = HistoryStore()
        self.throttle = SystemThrottle()
        self.clients: list[socket.socket] = []
        self.clients_lock = threading.Lock()
        self.generation = 0
        self.stop_events: list[threading.Event] = []
        self.workers_lock = threading.Lock()
        self.running = True
        self.config_mtime = 0.0

    def publish(
        self,
        generation: int,
        platform: str,
        kind: str,
        author: str,
        text: str,
        badge: str,
    ) -> None:
        if generation != self.generation:
            return
        self.history.record(platform, kind, author, text, badge)
        line = encode_message(platform, kind, author, text, badge)
        self._broadcast(line)

    def publish_system(
        self, generation: int, platform: str, label: str, text: str, key: str | None
    ) -> None:
        if generation != self.generation:
            return
        if not self.throttle.allow(key or text):
            return
        line = encode_message(platform, "system", label, text, "")
        self._broadcast(line)

    def _broadcast(self, line: str) -> None:
        data = (line + "\n").encode("utf-8")
        with self.clients_lock:
            dead = []
            for client in self.clients:
                try:
                    client.sendall(data)
                except OSError:
                    dead.append(client)
            for client in dead:
                try:
                    client.close()
                except OSError:
                    pass
                self.clients.remove(client)

    def start_workers(self) -> None:
        cfg = load_config(self.cfg_path)
        yt_url = cfg.get("youtube_url", "").strip()
        tw_url = cfg.get("twitch_url", "").strip()
        kick_url = cfg.get("kick_url", "").strip()
        with self.workers_lock:
            for ev in self.stop_events:
                ev.set()
            self.generation += 1
            generation = self.generation
            sink = Sink(self, generation)
            stop = threading.Event()
            self.stop_events = [stop]
            if yt_url:
                threading.Thread(
                    target=youtube_worker, args=(yt_url, sink, stop), daemon=True
                ).start()
                threading.Thread(
                    target=youtube_global_subs_worker,
                    args=(yt_url, sink, stop),
                    daemon=True,
                ).start()
            if tw_url:
                threading.Thread(
                    target=twitch_worker, args=(tw_url, sink, stop), daemon=True
                ).start()
            if kick_url:
                threading.Thread(
                    target=kick_worker, args=(kick_url, sink, stop), daemon=True
                ).start()
        self.config_mtime = self._mtime()
        print(
            f"[broker] workers started (gen {self.generation}): yt={bool(yt_url)} tw={bool(tw_url)} kk={bool(kick_url)}",
            file=sys.stderr,
            flush=True,
        )

    def _mtime(self) -> float:
        try:
            return self.cfg_path.stat().st_mtime
        except OSError:
            return 0.0

    def _links(self) -> tuple[str, str, str]:
        cfg = load_config(self.cfg_path)
        return (
            cfg.get("youtube_url", "").strip(),
            cfg.get("twitch_url", "").strip(),
            cfg.get("kick_url", "").strip(),
        )

    def watch_config(self) -> None:
        last_links = self._links()
        had_client = False
        zero_since: float | None = None
        while self.running:
            time.sleep(1.0)
            if not self.running:
                break
            with self.clients_lock:
                client_count = len(self.clients)
            if client_count > 0:
                had_client = True
                zero_since = None
            else:
                now = time.monotonic()
                if zero_since is None:
                    zero_since = now
                idle_limit = 8.0 if had_client else 20.0
                if now - zero_since >= idle_limit:
                    reason = (
                        "no overlays connected"
                        if had_client
                        else "no overlay ever connected"
                    )
                    print(f"[broker] {reason}; exiting", file=sys.stderr, flush=True)
                    self.running = False
                    break
            try:
                mtime = self._mtime()
                if mtime != self.config_mtime:
                    self.config_mtime = mtime
                    links = self._links()
                    if links != last_links:
                        last_links = links
                        print(
                            "[broker] stream links changed, restarting workers",
                            file=sys.stderr,
                            flush=True,
                        )
                        self.start_workers()
            except Exception as exc:  # noqa: BLE001
                print(
                    f"[broker] config watch error: {exc}", file=sys.stderr, flush=True
                )

    def handle_client(self, conn: socket.socket) -> None:
        with self.clients_lock:
            self.clients.append(conn)
        print("[broker] overlay client connected", file=sys.stderr, flush=True)
        conn.settimeout(None)
        try:
            while self.running:
                try:
                    data = conn.recv(256)
                except OSError:
                    break
                if not data:
                    break
                cmd = data.decode("utf-8", "replace").strip()
                if cmd == "quit":
                    self.running = False
                elif cmd == "reload":
                    self.start_workers()
                    try:
                        conn.sendall(b"ok\n")
                    except OSError:
                        pass
                elif cmd == "status":
                    try:
                        conn.sendall(b"running\n")
                    except OSError:
                        pass
        finally:
            with self.clients_lock:
                if conn in self.clients:
                    self.clients.remove(conn)
            try:
                conn.close()
            except OSError:
                pass

    def serve(self, sock_path: Path) -> None:
        try:
            sock_path.unlink()
        except OSError:
            pass
        sock_path.parent.mkdir(parents=True, exist_ok=True)
        server = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        server.bind(str(sock_path))
        os.chmod(sock_path, 0o600)
        server.listen(16)
        server.settimeout(0.5)
        print(f"[broker] listening on {sock_path}", file=sys.stderr, flush=True)
        threading.Thread(target=self.watch_config, daemon=True).start()
        self.start_workers()
        while self.running:
            try:
                conn, _ = server.accept()
            except socket.timeout:
                continue
            except OSError:
                break
            threading.Thread(
                target=self.handle_client, args=(conn,), daemon=True
            ).start()
        try:
            server.close()
        except OSError:
            pass
        try:
            sock_path.unlink()
        except OSError:
            pass


def main() -> int:
    parser = argparse.ArgumentParser(prog="live-chat-broker")
    parser.add_argument("--config", type=Path, default=config_path())
    parser.add_argument("--reload", action="store_true", help=argparse.SUPPRESS)
    parser.add_argument("--quit", action="store_true", help=argparse.SUPPRESS)
    args = parser.parse_args()

    sock_path = broker_socket_path()
    if args.quit:
        return 0 if _send_simple(sock_path, "quit\n") == 0 else 1
    if args.reload:
        return 0 if _send_simple(sock_path, "reload\n") == 0 else 1

    state_dir().mkdir(parents=True, exist_ok=True)
    lock_fd = open(state_dir() / "broker.lock", "w")
    try:
        fcntl.flock(lock_fd.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError:
        print("[broker] another broker is already running", file=sys.stderr)
        lock_fd.close()
        return 0

    broker = Broker(args.config)

    def stop(*_args):
        broker.running = False

    signal.signal(signal.SIGINT, stop)
    signal.signal(signal.SIGTERM, stop)
    broker.serve(sock_path)
    try:
        lock_fd.close()
    except OSError:
        pass
    return 0


def _send_simple(path: Path, command: str) -> int:
    s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    try:
        s.connect(str(path))
        s.sendall(command.encode("utf-8"))
        return 0
    except OSError as exc:
        print(f"[broker] {exc}", file=sys.stderr)
        return 1
    finally:
        s.close()


if __name__ == "__main__":
    raise SystemExit(main())
