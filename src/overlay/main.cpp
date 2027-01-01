// Copyright (c) 2026 Muhammad Rashid K
#include "overlay.hpp"
#include "../common/winenv.hpp"
#include "../common/logfile.hpp"

static void on_signal(int) { g_running = 0; }

static int send_kind_command(int kind, const std::string& command)
{
    return send_ipc_to(socket_path_for_kind(kind), command.c_str(), false);
}

static void print_help()
{
    std::printf(
        "usage: live-chat-overlay [--alerts|--stats|--media|--widget ID] [command]\n"
        "\n"
        "Overlay control:\n"
        "  toggle-edit | toggle-edit-all        Toggle placement/edit mode\n"
        "  edit-on | edit-off                   Enable/disable placement/edit mode explicitly\n"
        "  edit-on-all | edit-off-all           Enable/disable edit mode on every overlay/widget\n"
        "  toggle-visibility | hide | show      Toggle an overlay (use *-all for every overlay)\n"
        "  reload-style | reload-style-all      Reload style config without reconnecting chat\n"
        "  reset-geometry | reset-geometry-all  Restore default position and size\n"
        "  quit | reload | reload-all\n"
        "\n"
        "Alerts (use with --alerts):\n"
        "  emulate | demo                       Queue all demo alert types\n"
        "  alert-skip | alert-clear             Skip current / clear queued alerts\n"
        "  alert-test KIND                      Test sub|gift|raid|bits|member|superchat|announce|kick\n"
        "\n"
        "Statistics (use with --stats or --stats ID for widgets):\n"
        "  reset-counters | reset-all-counters  Reset all-time (+ session) counters\n"
        "  session-start | session-end | session-reset\n"
        "\n"
        "Widgets (use with --widget ID):\n"
        "  increment | decrement | reset\n"
        "  toggle-stopwatch | reset-stopwatch | toggle-countdown | reset-countdown\n"
        "  toggle-video-pause | reload-video  Freeze/resume or restart embedded video\n"
        "  toggle-video-loop                  Toggle looping for embedded video widgets\n"
        "  toggle-privacy                      Toggle OBS/capture privacy for this widget\n"
        "  set-layer overlay|top|bottom|background\n"
        "  set-corner-radius PX                Set widget corner radius (0 = square corners)\n"
        "\n"
        "Configuration / broker:\n"
        "  set-config KEY VALUE                 Update config.conf and reload styles\n"
        "  opacity-up | opacity-down [PERCENT]   Raise/lower chat panel opacity (5%% default)\n"
        "  set-youtube URL | set-twitch URL | set-kick URL\n"
        "  set-output OUTPUT                    Select display output (Wayland; restart overlays to apply)\n"
        "  broker-status | broker-reload | stop-broker\n"
        "  --media clear-media-cache            Delete downloaded media cache\n"
        "\n"
        "Live Chat Studio " LIVE_CHAT_OVERLAY_VERSION " · Built by Muhammad Rashid K\n"
        "https://github.com/mrashieee/live-chat-studio\n");
}

static int handle_cli(int argc, char** argv)
{
    if (argc < 2)
        return -1;
    std::string cmd = argv[1];
    int active_kind = alerts_mode ? 1 : stats_mode ? 2 : media_mode ? 3 : 0;

    if (cmd == "--help" || cmd == "-h") { print_help(); return 0; }

    if (widget_mode) {
        const char* wcmd = nullptr;
        std::string dynamic_cmd;
        if (cmd == "increment") wcmd = "widget-increment\n";
        else if (cmd == "decrement") wcmd = "widget-decrement\n";
        else if (cmd == "reset") wcmd = "widget-reset\n";
        else if (cmd == "toggle-stopwatch") wcmd = "widget-toggle-stopwatch\n";
        else if (cmd == "reset-stopwatch") wcmd = "widget-reset-stopwatch\n";
        else if (cmd == "toggle-countdown") wcmd = "widget-toggle-countdown\n";
        else if (cmd == "reset-countdown") wcmd = "widget-reset-countdown\n";
        else if (cmd == "toggle-video-pause" || cmd == "toggle-pip-pause") wcmd = "widget-toggle-video-pause\n";
        else if (cmd == "toggle-video-loop" || cmd == "toggle-pip-loop") wcmd = "widget-toggle-video-loop\n";
        else if (cmd == "reload-video" || cmd == "pip-reload") wcmd = "widget-video-reload\n";
        else if (cmd == "toggle-privacy") wcmd = "widget-toggle-privacy\n";
        else if (cmd == "set-layer" && argc >= 3) {
            dynamic_cmd = std::string("widget-set-layer ") + argv[2] + "\n";
            wcmd = dynamic_cmd.c_str();
        } else if (cmd == "set-corner-radius" && argc >= 3) {
            dynamic_cmd = std::string("widget-set-corner-radius ") + argv[2] + "\n";
            wcmd = dynamic_cmd.c_str();
        }
        if (wcmd)
            return send_ipc_command(wcmd);
    }

    if (cmd == "edit-on" || cmd == "enable-edit") return send_ipc_command("edit-on\n");
    if (cmd == "edit-off" || cmd == "disable-edit") return send_ipc_command("edit-off\n");
    if (cmd == "toggle-edit") return send_ipc_command("toggle-edit\n");
    if (cmd == "quit") return send_ipc_command("quit\n");
    if (cmd == "toggle-visibility") return send_ipc_command("toggle-visibility\n");
    if (cmd == "hide") return send_ipc_command("hide\n");
    if (cmd == "show") return send_ipc_command("show\n");
    if (cmd == "reload-style" || cmd == "reload") return send_ipc_command("reload-style\n");
    if (cmd == "reset-geometry") return send_ipc_command("reset-geometry\n");

    if (cmd == "edit-on-all" || cmd == "enable-edit-all")
        return send_to_all_overlays("edit-on\n");
    if (cmd == "edit-off-all" || cmd == "disable-edit-all")
        return send_to_all_overlays("edit-off\n");
    if (cmd == "toggle-edit-all")
        return send_to_all_overlays("toggle-edit\n");
    if (cmd == "reload-style-all" || cmd == "reload-all")
        return send_to_all_overlays("reload-style\n");
    if (cmd == "reset-geometry-all")
        return send_to_all_overlays("reset-geometry\n");
    if (cmd == "toggle-visibility-all" || cmd == "hide-all" || cmd == "show-all") {
        const char* c = cmd == "hide-all" ? "hide\n" : cmd == "show-all" ? "show\n"
                                                                        : "toggle-visibility\n";
        return send_to_all_overlays(c);
    }

    if (cmd == "emulate" || cmd == "demo") {
        if (!alerts_mode) {
            std::fprintf(stderr, "[overlay] emulate is only available via live-chat-alerts\n");
            return 2;
        }
        return send_ipc_command("emulate\n");
    }
    if (alerts_mode) {
        if (cmd == "alert-skip" || cmd == "alert-clear")
            return send_ipc_command((cmd + "\n").c_str());
        if (cmd == "alert-test") {
            std::string kind = argc >= 3 ? argv[2] : "all";
            return send_ipc_command(("alert-test " + kind + "\n").c_str());
        }
    }

    if (cmd == "reset-counters")
        return send_kind_command(2, "reset-counters\n");
    if (cmd == "reset-all-counters")
        return send_kind_command(2, "reset-counters\n");
    if (cmd == "session-start" || cmd == "session-end" || cmd == "session-reset")
        return send_kind_command(2, cmd + "\n");

    if (cmd == "clear-media-cache") {
        bool ok = clear_media_cache();
        std::printf(ok ? "media cache cleared\n" : "failed to clear media cache\n");
        send_kind_command(3, "reload-media\n");
        return ok ? 0 : 1;
    }
    if (media_mode && cmd == "refresh-media")
        return send_ipc_command("reload-media\n");
    if (widget_mode && (cmd == "reload-widget" || cmd == "reload-style"))
        return send_ipc_command("reload-widget\n");

    std::string broker_sock = runtime_socket_path("live-chat-broker");
    if (cmd == "broker-reload") {
        int rc = send_ipc_to(broker_sock, "reload\n", false);
        if (rc == 0)
            send_to_all_overlays("reload-style\n", true);
        return rc;
    }
    if (cmd == "stop-broker") {
        send_to_all_overlays("quit\n", true);
        return send_ipc_to(broker_sock, "quit\n", false);
    }
    if (cmd == "broker-status") {
        int rc = send_ipc_to(broker_sock, "status\n", true);
        std::printf(rc == 0 ? "broker: running\n" : "broker: stopped\n");
        return rc;
    }

    if (argc >= 3 && cmd == "set-youtube") {
        bool on = !std::string(argv[2]).empty();
        set_config_value("youtube_url", argv[2]);
        set_config_value("youtube_enabled", on ? "true" : "false");
        send_to_all_overlays("reload-style\n", true);
        return 0;
    }
    if (argc >= 3 && cmd == "set-twitch") {
        bool on = !std::string(argv[2]).empty();
        set_config_value("twitch_url", argv[2]);
        set_config_value("twitch_enabled", on ? "true" : "false");
        send_to_all_overlays("reload-style\n", true);
        return 0;
    }
    if (argc >= 3 && cmd == "set-kick") {
        bool on = !std::string(argv[2]).empty();
        set_config_value("kick_url", argv[2]);
        set_config_value("kick_enabled", on ? "true" : "false");
        send_to_all_overlays("reload-style\n", true);
        return 0;
    }
    if (argc >= 3 && cmd == "set-output") {
        set_config_value("output_name", argv[2]);
        return 0;
    }
    if (argc >= 3 && cmd == "set-font-size") {
        set_config_value("font_size", argv[2]);
        send_to_all_overlays("reload-style\n", true);
        return 0;
    }
    if (argc >= 3 && cmd == "set-scale") {
        set_config_value("scale", argv[2]);
        send_to_all_overlays("reload-style\n", true);
        return 0;
    }
    if (argc >= 3 && (cmd == "set-background-opacity" || cmd == "set-opacity")) {
        const char* key = alerts_mode ? "alerts_background_opacity"
                          : stats_mode ? "stats_background_opacity"
                                       : "background_opacity";
        set_config_value(key, argv[2]);
        send_to_all_overlays("reload-style\n", true);
        return 0;
    }
    if (cmd == "opacity-up" || cmd == "opacity-down") {
        double step = 0.05;
        if (argc >= 3) {
            try {
                step = std::stod(argv[2]) / 100.0;
            } catch (...) {
                step = 0.05;
            }
            step = std::max(0.01, std::min(1.0, step));
        }
        const char* key = alerts_mode ? "alerts_background_opacity"
                          : stats_mode ? "stats_background_opacity"
                                       : "background_opacity";
        double fallback = alerts_mode ? 0.0 : stats_mode ? 0.36 : 0.0;
        double current = get_config_value_double(key, fallback);
        double next = std::max(0.0, std::min(1.0, current + (cmd == "opacity-up" ? step : -step)));
        set_config_value(key, fmt_num_plain(next));
        send_to_all_overlays("reload-style\n", true);
        std::printf("%s=%.2f\n", key, next);
        return 0;
    }
    if (argc >= 3 && cmd == "set-alert-duration") {
        set_config_value("alert_duration", argv[2]);
        send_to_all_overlays("reload-style\n", true);
        return 0;
    }
    if (argc >= 4 && cmd == "set-config") {
        set_config_value(argv[2], argv[3]);
        send_to_all_overlays("reload-style\n", true);
        return 0;
    }

    std::fprintf(stderr, "[overlay] unknown option: %s\n", cmd.c_str());
    (void)active_kind;
    return 2;
}

#ifdef _WIN32
static void apply_windows_launcher_mode(int& argc, char**& argv)
{
    if (argc <= 0 || !argv || !argv[0])
        return;
    std::string base = argv[0];
    size_t slash = base.find_last_of("\\/");
    if (slash != std::string::npos)
        base = base.substr(slash + 1);
    std::transform(base.begin(), base.end(), base.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (base.size() > 4 && base.compare(base.size() - 4, 4, ".exe") == 0)
        base.resize(base.size() - 4);
    if (base == "live-chat-alerts") {
        alerts_mode = true;
    } else if (base == "live-chat-stats") {
        stats_mode = true;
    } else if (base == "live-chat-media") {
        media_mode = true;
    } else if (base == "live-chat-widget" && argc > 1) {
        widget_mode = true;
        widget_id = argv[1];
        --argc;
        ++argv;
    }
}
#endif

int main(int argc, char** argv)
{
#ifdef _WIN32
    // Use Pango's FreeType/fontconfig Cairo backend on Windows too. It works
    // consistently with the bundled MinGW libraries and discovers the
    // installed Windows fonts through fontconfig.
    setup_windows_runtime_env();
    apply_windows_launcher_mode(argc, argv);
#endif
    if (argc > 1 && std::strcmp(argv[1], "--alerts") == 0) {
        alerts_mode = true; --argc; ++argv;
    } else if (argc > 1 && std::strcmp(argv[1], "--stats") == 0) {
        stats_mode = true; --argc; ++argv;
    } else if (argc > 1 && std::strcmp(argv[1], "--media") == 0) {
        media_mode = true; --argc; ++argv;
    } else if (argc > 2 && std::strcmp(argv[1], "--widget") == 0) {
        widget_mode = true;
        widget_id = argv[2];
        argc -= 2;
        argv += 2;
    }

    if (argc > 1) {
        int rc = handle_cli(argc, argv);
        if (rc >= 0)
            return rc;
    }

#ifdef _WIN32
    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);
#else
    struct sigaction sa{};
    sa.sa_handler = on_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);
#endif

    {
        std::string component = mode_tag();
        if (widget_mode && !widget_id.empty())
            component += " " + widget_id;
        lc_log::redirect_stderr(component);
    }
    ensure_config_exists();
    load_overlay_config();
    if (widget_mode) {
        load_widget_config();
        load_widget_state();
        apply_widget_style();
    } else if (media_mode) {
        load_media();
    } else if (stats_mode) {
        load_counters();
    }
    apply_style_from_config();
    setup_obs_mirror();
    write_overlay_state_file();

    if (!setup_socket())
        std::fprintf(stderr, "[overlay] warning: could not create IPC socket\n");
#ifdef _WIN32
    bool started = setup_win32();
#else
    std::string backend_env = std::getenv("LIVE_CHAT_OVERLAY_BACKEND")
                                  ? std::getenv("LIVE_CHAT_OVERLAY_BACKEND")
                                  : "auto";
    for (char& c : backend_env) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    const char* wl_env = std::getenv("WAYLAND_DISPLAY");
    const char* x11_env = std::getenv("DISPLAY");
    const char* session_env = std::getenv("XDG_SESSION_TYPE");
    std::string session_type = session_env ? session_env : "";
    for (char& c : session_type) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    bool have_wl = (wl_env && *wl_env) || session_type == "wayland";
    bool have_x11 = x11_env && *x11_env;
    bool started = false;
    if (backend_env == "x11") {
        started = setup_x11();
    } else if (backend_env == "wayland") {
        started = setup_wayland();
    } else if (backend_env == "auto" || backend_env.empty()) {
        bool prefer_x11 = session_type == "x11" || (!have_wl && have_x11);
        if (prefer_x11 && have_x11) {
            started = setup_x11();
            if (!started && have_wl) {
                teardown_x11();
                started = setup_wayland();
            }
        } else if (have_wl) {
            started = setup_wayland();
            if (!started) {
                teardown_wayland();
                if (have_x11)
                    started = setup_x11();
            }
        } else if (have_x11) {
            started = setup_x11();
        } else {
            started = setup_wayland();
        }
    } else {
        std::fprintf(stderr, "[overlay] unknown LIVE_CHAT_OVERLAY_BACKEND '%s' (use auto, wayland or x11)\n",
                     backend_env.c_str());
    }
#endif
    if (!started) {
        ipc_close_handle(listen_fd);
#ifndef _WIN32
        ::unlink(socket_path().c_str());
        teardown_wayland();
        teardown_x11();
#else
        teardown_win32();
#endif
        teardown_obs_mirror();
        return 1;
    }
    if (widget_mode)
        apply_widget_layer();

#ifdef _WIN32
    run_event_loop_win32();
#else
    if (x11_backend)
        run_event_loop_x11();
    else
        run_event_loop();
#endif

    ipc_close_handle(broker_fd);
    if (widget_mode)
        pip_shutdown();
    if (stats_mode)
        save_counters();
    if (media_mode)
        free_media_state();
    if (widget_mode)
        save_widget_state();
    clear_alert_images();
    clear_emote_cache();
    teardown_obs_mirror();
    ipc_close_handle(listen_fd);
#ifndef _WIN32
    ::unlink(socket_path().c_str());
    if (x11_backend)
        teardown_x11();
    else
        teardown_wayland();
#else
    teardown_win32();
#endif
    return 0;
}
