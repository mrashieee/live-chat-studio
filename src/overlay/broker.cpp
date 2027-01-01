// Copyright (c) 2026 Muhammad Rashid K
#include "overlay.hpp"
#include "../common/winproc.hpp"

#ifdef _WIN32
#ifndef ssize_t
using ssize_t = SSIZE_T;
#endif

static bool g_winsock_ready = false;

static void ensure_winsock()
{
    if (!g_winsock_ready) {
        WSADATA wsa{};
        WSAStartup(MAKEWORD(2, 2), &wsa);
        g_winsock_ready = true;
    }
}

// Keep in sync with backend/live_chat_backend/broker.py ipc_port().
static std::uint16_t ipc_port_for_key(const std::string& key)
{
    std::uint32_t h = 2166136261u;
    for (unsigned char c : key) {
        h ^= c;
        h *= 16777619u;
    }
    return static_cast<std::uint16_t>(23000u + (h % 12000u));
}

static SOCKET ipc_tcp_socket()
{
    ensure_winsock();
    return socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
}

static bool ipc_set_nonblocking(SOCKET s, bool nonblocking)
{
    u_long mode = nonblocking ? 1 : 0;
    return ioctlsocket(s, FIONBIO, &mode) == 0;
}

static SOCKET ipc_connect_key(const std::string& key, bool nonblocking)
{
    SOCKET s = ipc_tcp_socket();
    if (s == INVALID_SOCKET)
        return INVALID_SOCKET;
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(ipc_port_for_key(key));
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        closesocket(s);
        return INVALID_SOCKET;
    }
    if (nonblocking)
        ipc_set_nonblocking(s, true);
    return s;
}

static SOCKET ipc_listen_key(const std::string& key)
{
    SOCKET s = ipc_tcp_socket();
    if (s == INVALID_SOCKET)
        return INVALID_SOCKET;
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(ipc_port_for_key(key));
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0 || listen(s, 8) != 0) {
        closesocket(s);
        return INVALID_SOCKET;
    }
    ipc_set_nonblocking(s, true);
    return s;
}
#endif

std::string runtime_socket_path(const std::string& name)
{
#ifdef _WIN32
    // Windows uses deterministic loopback TCP ports; the returned key is
    // hashed to the port by ipc_port_for_key(). Matches broker.py.
    return name;
#else
    const char* rtd = std::getenv("XDG_RUNTIME_DIR");
    if (rtd && *rtd)
        return std::string(rtd) + "/" + name + ".sock";
    return std::string("/tmp/") + name + "-" + std::to_string(getuid()) + ".sock";
#endif
}

std::string socket_path_for_kind(int kind)
{
    const char* name = kind == 1 ? "live-chat-alerts"
                       : kind == 2 ? "live-chat-stats"
                       : kind == 3 ? "live-chat-media"
                                   : "live-chat-overlay";
    return runtime_socket_path(name);
}

std::string socket_path_for_widget(const std::string& id)
{
    return runtime_socket_path("live-chat-widget-" + id);
}

std::string socket_path()
{
    if (widget_mode)
        return socket_path_for_widget(widget_id);
    int kind = alerts_mode ? 1 : stats_mode ? 2 : media_mode ? 3 : 0;
    return socket_path_for_kind(kind);
}

int send_ipc_to(const std::string& path, const char* command, bool quiet)
{
#ifdef _WIN32
    SOCKET s = ipc_connect_key(path, false);
    if (s == INVALID_SOCKET) {
        if (!quiet)
            std::fprintf(stderr, "[overlay] no running overlay at %s (connection failed)\n", path.c_str());
        return 1;
    }
    int written = send(s, command, static_cast<int>(std::strlen(command)), 0);
    closesocket(s);
    return written >= 0 ? 0 : 1;
#else
    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) {
        if (!quiet)
            std::fprintf(stderr, "[overlay] socket() failed: %s\n", std::strerror(errno));
        return 1;
    }
    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    if (path.size() >= sizeof(addr.sun_path)) {
        close(fd);
        if (!quiet)
            std::fprintf(stderr, "[overlay] socket path too long\n");
        return 1;
    }
    std::strncpy(addr.sun_path, path.c_str(), sizeof(addr.sun_path) - 1);
    if (connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        if (!quiet)
            std::fprintf(stderr, "[overlay] no running overlay at %s (%s)\n",
                         path.c_str(), std::strerror(errno));
        close(fd);
        return 1;
    }
    ssize_t written = write(fd, command, std::strlen(command));
    (void)written;
    close(fd);
    return 0;
#endif
}

void ipc_close_handle(std::intptr_t& fd)
{
    if (fd < 0)
        return;
#ifdef _WIN32
    closesocket(static_cast<SOCKET>(fd));
#else
    close(static_cast<int>(fd));
#endif
    fd = -1;
}

int send_ipc_command(const char* command)
{
    return send_ipc_to(socket_path(), command, false);
}

static std::vector<std::string> running_widget_ids()
{
    std::vector<std::string> ids = list_widget_ids();
    auto add_unique = [&](const std::string& id) {
        if (!id.empty() && std::find(ids.begin(), ids.end(), id) == ids.end())
            ids.push_back(id);
    };
#ifndef _WIN32
    // Also discover standalone/widget processes whose ID is not in the
    // caller's widgets.conf (for example a widget started with a temporary
    // XDG_CONFIG_HOME), so toggle-edit-all / hide/show still reaches them.
    fs::path dir;
    if (const char* rtd = std::getenv("XDG_RUNTIME_DIR"); rtd && *rtd)
        dir = rtd;
    else
        dir = "/tmp";
    const std::string prefix = "live-chat-widget-";
    const std::string suffix = ".sock";
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        std::string name = it->path().filename().string();
        if (name.rfind(prefix, 0) != 0 || name.size() <= prefix.size() + suffix.size() ||
            name.compare(name.size() - suffix.size(), suffix.size(), suffix) != 0)
            continue;
        add_unique(name.substr(prefix.size(), name.size() - prefix.size() - suffix.size()));
    }
#endif
    return ids;
}

int send_to_all_overlays(const char* command, bool quiet_if_none)
{
    int ok = 0;
    for (int kind = 0; kind < 4; ++kind) {
        if (send_ipc_to(socket_path_for_kind(kind), command, true) == 0)
            ++ok;
    }
    for (const auto& id : running_widget_ids()) {
        if (send_ipc_to(socket_path_for_widget(id), command, true) == 0)
            ++ok;
    }
    if (ok == 0 && !quiet_if_none)
        std::fprintf(stderr, "[overlay] no running overlays\n");
    return ok > 0 ? 0 : 1;
}

bool setup_socket()
{
    std::string p = socket_path();
#ifdef _WIN32
    SOCKET s = ipc_listen_key(p);
    if (s == INVALID_SOCKET)
        return false;
    listen_fd = static_cast<std::intptr_t>(s);
    std::fprintf(stderr, "[%s] IPC socket 127.0.0.1:%u (%s)\n",
                 mode_tag(), static_cast<unsigned>(ipc_port_for_key(p)), p.c_str());
    return true;
#else
    ::unlink(p.c_str());
    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (fd < 0)
        return false;
    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    if (p.size() >= sizeof(addr.sun_path)) {
        close(fd);
        return false;
    }
    std::strncpy(addr.sun_path, p.c_str(), sizeof(addr.sun_path) - 1);
    if (bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0 || listen(fd, 8) < 0) {
        close(fd);
        return false;
    }
    chmod(p.c_str(), 0600);
    listen_fd = fd;
    std::fprintf(stderr, "[%s] IPC socket %s\n", mode_tag(), p.c_str());
    return true;
#endif
}

// ---------------------------------------------------------------------------
// Shared broker client
// ---------------------------------------------------------------------------

static std::chrono::steady_clock::time_point g_broker_last_try{};

#ifdef _WIN32
static std::string find_backend_dir()
{
    std::vector<fs::path> candidates;
    if (const char* env = std::getenv("LIVE_CHAT_OVERLAY_BACKEND_DIR"); env && *env)
        candidates.emplace_back(env);
    fs::path root = project_root();
    candidates.push_back(root / "backend");
    candidates.push_back(root / "share" / "live-chat-overlay" / "backend");
    candidates.push_back(root.parent_path() / "share" / "live-chat-overlay" / "backend");
    candidates.push_back(root / ".." / "backend");
    candidates.push_back(root / ".." / "share" / "live-chat-overlay" / "backend");
    candidates.push_back(fs::current_path() / "backend");
    candidates.push_back(fs::current_path() / "share" / "live-chat-overlay" / "backend");
    for (const auto& c : candidates) {
        std::error_code ec;
        if (fs::exists(c / "live_chat_backend" / "broker.py", ec)) {
            fs::path canon = fs::weakly_canonical(c, ec);
            return ec ? c.string() : canon.string();
        }
    }
    return "";
}

static void spawn_broker_windows()
{
    std::string backend = find_backend_dir();
    if (backend.empty()) {
        std::fprintf(stderr,
                     "[overlay] warning: Python backend not found; set LIVE_CHAT_OVERLAY_BACKEND_DIR\n");
        return;
    }
    const char* py_env = std::getenv("LIVE_CHAT_OVERLAY_PYTHON");
    std::string python = (py_env && *py_env) ? py_env : "";
    if (python.empty()) {
        std::error_code ec;
        fs::path bundled = project_root() / "python" / "python.exe";
        if (fs::exists(bundled, ec))
            python = bundled.string();
    }
    if (python.empty())
        python = "python";
    std::wstring wbackend = win_utf8_to_wide(backend);
    SetEnvironmentVariableW(L"PYTHONPATH", wbackend.c_str());
    std::error_code ec;
    fs::create_directories(state_dir(), ec);
    std::vector<std::string> args = {python, "-m", "live_chat_backend.broker"};
    if (!win_spawn_detached(args)) {
        std::fprintf(stderr, "[overlay] failed to start broker: %s\n",
                     python.c_str());
    }
}
#endif

int ensure_broker_connected()
{
    if (broker_fd >= 0)
        return 0;
    auto now = std::chrono::steady_clock::now();
    if (broker_spawn_attempted && now - g_broker_last_try < std::chrono::milliseconds(600))
        return 1;
    g_broker_last_try = now;

    std::string path = runtime_socket_path("live-chat-broker");
#ifdef _WIN32
    SOCKET s = ipc_connect_key(path, true);
    if (s != INVALID_SOCKET) {
        broker_fd = static_cast<std::intptr_t>(s);
        broker_buffer.clear();
        std::fprintf(stderr, "[%s] connected to shared chat broker\n", mode_tag());
        return 0;
    }
    if (!broker_spawn_attempted) {
        broker_spawn_attempted = true;
        spawn_broker_windows();
    }
    return 1;
#else
    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd >= 0) {
        sockaddr_un addr{};
        addr.sun_family = AF_UNIX;
        if (path.size() < sizeof(addr.sun_path)) {
            std::strncpy(addr.sun_path, path.c_str(), sizeof(addr.sun_path) - 1);
            if (connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0) {
                int flags = fcntl(fd, F_GETFL, 0);
                fcntl(fd, F_SETFL, flags | O_NONBLOCK);
                broker_fd = fd;
                broker_buffer.clear();
                std::fprintf(stderr, "[%s] connected to shared chat broker\n", mode_tag());
                return 0;
            }
        }
        close(fd);
    }

    if (!broker_spawn_attempted) {
        broker_spawn_attempted = true;
        std::string wrapper = (project_root() / "bin/live-chat-broker").string();
        if (fs::exists(wrapper)) {
            pid_t pid = fork();
            if (pid == 0) {
                setsid();
                std::error_code ec;
                fs::create_directories(state_dir(), ec);
                std::string log_path = (state_dir() / "live-chat-studio.log").string();
                int logfd = open(log_path.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
                if (logfd >= 0) {
                    dup2(logfd, STDOUT_FILENO);
                    dup2(logfd, STDERR_FILENO);
                    close(logfd);
                }
                execl(wrapper.c_str(), wrapper.c_str(), nullptr);
                _exit(127);
            }
        }
    }
    return 1;
#endif
}

void handle_broker_data()
{
    if (broker_fd < 0)
        return;
    bool closed = false;
#ifdef _WIN32
    SOCKET s = static_cast<SOCKET>(broker_fd);
    for (;;) {
        char buf[8192];
        int n = recv(s, buf, sizeof(buf), 0);
        if (n > 0) {
            broker_buffer.append(buf, static_cast<size_t>(n));
        } else if (n == 0) {
            closed = true;
            break;
        } else {
            int err = WSAGetLastError();
            if (err == WSAEINTR)
                continue;
            if (err == WSAEWOULDBLOCK)
                break;
            closed = true;
            break;
        }
    }
#else
    for (;;) {
        char buf[8192];
        ssize_t n = read(static_cast<int>(broker_fd), buf, sizeof(buf));
        if (n > 0) {
            broker_buffer.append(buf, static_cast<size_t>(n));
        } else if (n == 0) {
            closed = true;
            break;
        } else {
            if (errno == EINTR)
                continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                break;
            closed = true;
            break;
        }
    }
#endif
    size_t nl;
    while ((nl = broker_buffer.find('\n')) != std::string::npos) {
        std::string line = broker_buffer.substr(0, nl);
        broker_buffer.erase(0, nl + 1);
        if (!line.empty())
            parse_chat_line(line);
    }
    if (closed) {
        ipc_close_handle(broker_fd);
        broker_buffer.clear();
        broker_spawn_attempted = false;
        std::fprintf(stderr, "[%s] broker disconnected; will reconnect\n", mode_tag());
    }
}

void broker_request_reload()
{
    // Links are watched by the broker itself; overlays only need a style refresh.
    request_style_reload(false, false);
}

bool parse_chat_line(const std::string& line)
{
    if (std::count(line.begin(), line.end(), '\t') < 4)
        return false;
    std::vector<std::string> fields;
    size_t pos = 0;
    for (int i = 0; i < 5; ++i) {
        size_t tab = line.find('\t', pos);
        if (tab == std::string::npos) {
            fields.push_back(base64_decode(line.substr(pos)));
            pos = line.size();
        } else {
            fields.push_back(base64_decode(line.substr(pos, tab - pos)));
            pos = tab + 1;
        }
    }
    if (fields.size() < 4)
        return false;
    ChatMessage msg;
    msg.platform = fields[0];
    msg.kind = fields[1];
    msg.author = fields[2];
    msg.text = fields[3];
    msg.badge = fields.size() > 4 ? fields[4] : "";
    if (msg.platform.empty() || msg.author.empty())
        return false;

    if (msg.kind == "likes" || msg.kind == "subs_total" || msg.kind == "views") {
        if (stats_mode) {
            update_counters(msg);
            request_render();
        }
        return true;
    }

    if (alerts_mode) {
        if (!is_alert_event(msg))
            return true;
        prune_expired_alerts();
        auto now = std::chrono::steady_clock::now();
        auto ttl = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
            std::chrono::duration<double>(alert_duration_seconds));
        bool was_empty = alert_events.empty();
        alert_events.push_back({std::move(msg), now + ttl});
        while (alert_events.size() > kAlertQueueMax)
            alert_events.pop_front();
        if (was_empty)
            alert_feedback_played = false;
        request_render();
        return true;
    }
    if (stats_mode) {
        update_counters(msg);
        request_render();
        return true;
    }
    if (media_mode)
        return true;
    // Emote-only system notices are kept in the chat stream.
    chat_messages.push_back(std::move(msg));
    while (chat_messages.size() > kChatMessagesMax)
        chat_messages.pop_front();
    request_render();
    return true;
}

// ---------------------------------------------------------------------------
// IPC command handling
// ---------------------------------------------------------------------------

void handle_widget_command(const std::string& cmd)
{
    if (!widget_mode)
        return;
    if (cmd.rfind("widget-increment", 0) == 0)
        widget_increment();
    else if (cmd.rfind("widget-decrement", 0) == 0)
        widget_decrement();
    else if (cmd.rfind("widget-reset-stopwatch", 0) == 0)
        widget_reset_stopwatch();
    else if (cmd.rfind("widget-toggle-stopwatch", 0) == 0)
        widget_toggle_stopwatch();
    else if (cmd.rfind("widget-reset-countdown", 0) == 0)
        widget_reset_countdown();
    else if (cmd.rfind("widget-toggle-countdown", 0) == 0)
        widget_toggle_countdown();
    else if (cmd.rfind("widget-reset", 0) == 0)
        widget_reset_counter();
    else if (cmd.rfind("widget-toggle-video-pause", 0) == 0 ||
             cmd.rfind("widget-toggle-pip-pause", 0) == 0)
        widget_toggle_pip_pause();
    else if (cmd.rfind("widget-toggle-video-loop", 0) == 0 ||
             cmd.rfind("widget-toggle-pip-loop", 0) == 0)
        widget_toggle_pip_loop();
    else if (cmd.rfind("widget-video-reload", 0) == 0 ||
             cmd.rfind("widget-pip-reload", 0) == 0)
        widget_pip_reload();
    else if (cmd.rfind("widget-toggle-privacy", 0) == 0)
        widget_toggle_privacy();
    else if (cmd.rfind("widget-set-layer ", 0) == 0)
        widget_set_layer(trim_copy(cmd.substr(17)));
    else if (cmd.rfind("widget-set-corner-radius ", 0) == 0) {
        try {
            widget_set_corner_radius(std::stod(trim_copy(cmd.substr(25))));
        } catch (...) {
        }
    }
}

void handle_stats_command(const std::string& cmd)
{
    if (!stats_mode)
        return;
    if (cmd.rfind("session-start", 0) == 0) {
        start_session();
    } else if (cmd.rfind("session-end", 0) == 0) {
        end_session();
    } else if (cmd.rfind("session-reset", 0) == 0) {
        reset_session_counters();
    } else if (cmd.rfind("reset-counters", 0) == 0) {
        reset_all_counters();
    }
}

void request_style_reload(bool include_media, bool include_widget)
{
    load_overlay_config();
    if (widget_mode && include_widget) {
        load_widget_config();
        apply_widget_layer();
        widget_refresh_content_caches(true);
    }
    if (media_mode && include_media) {
        clear_media_cache();
        load_media();
    }
    if (alerts_mode)
        clear_alert_images();
    apply_style_from_config();
    if (stats_mode) {
        // Links/platform settings can change the number of stats rows; grow the
        // surface so all configured platform sections stay visible.
        int need_h = std::min(min_geom_h(), std::max(min_geom_h(), output_h - geom.y));
        if (geom.h < need_h) {
            geom.h = need_h;
#ifndef _WIN32
            if (layer_surface)
                zwlr_layer_surface_v1_set_size(layer_surface, geom.w, geom.h);
#endif
#ifdef _WIN32
            win32_apply_geometry();
#else
            x11_apply_geometry();
#endif
            save_geometry();
        }
    }
    request_render();
}

static std::intptr_t accept_client_socket()
{
#ifdef _WIN32
    SOCKET c = accept(static_cast<SOCKET>(listen_fd), nullptr, nullptr);
    if (c == INVALID_SOCKET)
        return -1;
    ipc_set_nonblocking(c, true);
    return static_cast<std::intptr_t>(c);
#else
    for (;;) {
        int c = accept4(static_cast<int>(listen_fd), nullptr, nullptr,
                        SOCK_NONBLOCK | SOCK_CLOEXEC);
        if (c >= 0)
            return c;
        if (errno == EINTR)
            continue;
        return -1;
    }
#endif
}

static void read_client_command(std::intptr_t cfd, std::string& cmd)
{
    char buf[256];
#ifdef _WIN32
    SOCKET s = static_cast<SOCKET>(cfd);
    for (;;) {
        int n = recv(s, buf, sizeof(buf) - 1, 0);
        if (n > 0) {
            cmd.append(buf, static_cast<size_t>(n));
            break;
        }
        if (n == 0)
            break;
        int err = WSAGetLastError();
        if (err == WSAEINTR)
            continue;
        if (err == WSAEWOULDBLOCK) {
            fd_set rd;
            FD_ZERO(&rd);
            FD_SET(s, &rd);
            timeval tv{0, 200000};
            if (select(0, &rd, nullptr, nullptr, &tv) > 0)
                continue;
        }
        break;
    }
#else
    for (;;) {
        ssize_t n = read(static_cast<int>(cfd), buf, sizeof(buf) - 1);
        if (n > 0) {
            cmd.append(buf, static_cast<size_t>(n));
            break;
        }
        if (n == 0)
            break;
        if (errno == EINTR)
            continue;
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            pollfd pfd{static_cast<int>(cfd), POLLIN, 0};
            if (poll(&pfd, 1, 200) > 0)
                continue;
        }
        break;
    }
#endif
}

void handle_socket_event()
{
    for (;;) {
        std::intptr_t cfd = accept_client_socket();
        if (cfd < 0)
            return;
        std::string cmd;
        read_client_command(cfd, cmd);
        ipc_close_handle(cfd);
        std::string c = trim_copy(cmd);
        if (c.rfind("quit", 0) == 0) {
            std::fprintf(stderr, "[overlay] quit requested\n");
            g_running = 0;
        } else if (c.rfind("reload-style", 0) == 0) {
            request_style_reload(true, true);
        } else if (c.rfind("reload-widget", 0) == 0) {
            if (widget_mode) {
                load_widget_config();
                widget_refresh_content_caches(true);
                apply_style_from_config();
                request_render();
            }
        } else if (c.rfind("reload-media", 0) == 0) {
            load_overlay_config();
            if (media_mode) {
                clear_media_cache();
                load_media();
            }
            request_render();
        } else if (c.rfind("reload", 0) == 0) {
            // Backwards-compatible alias: style-only reload; broker watches links.
            request_style_reload(true, true);
        } else if (c.rfind("reset-geometry", 0) == 0) {
            reset_geometry();
        } else if (c.rfind("emulate", 0) == 0 || c.rfind("demo", 0) == 0) {
            inject_demo_alerts();
        } else if (c.rfind("alert-", 0) == 0) {
            handle_alert_command(c);
        } else if (c.rfind("widget-", 0) == 0) {
            handle_widget_command(c);
            write_overlay_state_file();
        } else if (c.rfind("session-", 0) == 0 || c.rfind("reset-counters", 0) == 0) {
            handle_stats_command(c);
        } else if (c.rfind("toggle-visibility", 0) == 0) {
            hidden = !hidden;
            hidden_committed = false;
            if (hidden && edit_toggled) {
                edit_toggled = false;
                update_interactive();
            }
            std::fprintf(stderr, "[%s] visibility: %s\n", mode_tag(), hidden ? "hidden" : "shown");
            write_overlay_state_file();
            request_render();
        } else if (c.rfind("hide", 0) == 0) {
            hidden = true;
            hidden_committed = false;
            if (edit_toggled) {
                edit_toggled = false;
                update_interactive();
            }
            write_overlay_state_file();
            request_render();
        } else if (c.rfind("show", 0) == 0) {
            hidden = false;
            hidden_committed = false;
            write_overlay_state_file();
            request_render();
        } else if (c.rfind("edit-on", 0) == 0) {
            edit_toggled = true;
            update_interactive();
            write_overlay_state_file();
        } else if (c.rfind("edit-off", 0) == 0) {
            edit_toggled = false;
            update_interactive();
            write_overlay_state_file();
        } else if (c.rfind("toggle-edit", 0) == 0) {
            edit_toggled = !edit_toggled;
            update_interactive();
            write_overlay_state_file();
        }
    }
}
