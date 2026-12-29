#include "overlay.hpp"

static zwlr_layer_surface_v1_listener layer_listener{};
static wl_output_listener output_listener{};
static wl_pointer_listener pointer_listener{};
static wl_seat_listener seat_listener{};
static wl_registry_listener registry_listener{};

static bool g_exit_requested = false;

static void apply_selected_output(OutputInfo* info, bool log_change = false)
{
    if (!info)
        return;
    output = info->output;
    output_scale = std::clamp(info->scale > 0 ? info->scale : 1, 1, 4);
    if (info->width > 0 && info->height > 0) {
        output_w = std::max(1, info->width / output_scale);
        output_h = std::max(1, info->height / output_scale);
    }
    if (log_change)
        std::fprintf(stderr, "[%s] output=%s logical=%dx%d scale=%d\n", mode_tag(),
                     info->name.empty() ? "(unnamed)" : info->name.c_str(),
                     output_w, output_h, output_scale);
}

static void select_best_output(OutputInfo* preferred = nullptr)
{
    if (preferred) {
        apply_selected_output(preferred, false);
        return;
    }
    if (!output_name_config.empty()) {
        for (auto& info : outputs) {
            if (info->name == output_name_config && info->output) {
                apply_selected_output(info.get(), true);
                return;
            }
        }
        if (!outputs.empty())
            std::fprintf(stderr, "[%s] configured output '%s' not found; using first output\n",
                         mode_tag(), output_name_config.c_str());
    }
    for (auto& info : outputs) {
        if (info->output && info->has_mode) {
            apply_selected_output(info.get(), true);
            return;
        }
    }
    if (!outputs.empty())
        apply_selected_output(outputs.front().get(), true);
}

void update_interactive()
{
    bool want = edit_toggled;
    if (interactive == want)
        return;
    interactive = want;
    std::fprintf(stderr, "[%s] mode: %s\n", mode_tag(),
                 interactive ? "INTERACTIVE" : "CLICK-THROUGH");
    if (!interactive) {
        scroll_offset = 0.0;
        if (drag != DragMode::None) {
            drag = DragMode::None;
            save_geometry();
        }
    }
    request_render();
}

void layer_configure(void*, zwlr_layer_surface_v1* layer, uint32_t serial,
                     uint32_t width, uint32_t height)
{
    zwlr_layer_surface_v1_ack_configure(layer, serial);
    if (width > 0 && height > 0) {
        geom.w = static_cast<int>(width);
        geom.h = static_cast<int>(height);
    }
    configured = true;
    hidden_committed = false;
    request_render();
}

void layer_closed(void*, zwlr_layer_surface_v1*)
{
    g_running = 0;
}

static void output_geometry(void*, wl_output*, int32_t, int32_t, int32_t, int32_t, int32_t,
                            const char*, const char*, int32_t)
{
}

static void output_mode(void* data, wl_output*, uint32_t flags, int32_t width, int32_t height,
                        int32_t)
{
    auto* info = static_cast<OutputInfo*>(data);
    if (info && (flags & WL_OUTPUT_MODE_CURRENT) && width > 0 && height > 0) {
        info->width = width;
        info->height = height;
        info->has_mode = true;
        // Update the selected output immediately so layer geometry uses the right size.
        if (!output || output == info->output)
            select_best_output(info);
    }
}

static void output_done(void*, wl_output*) {}
static void output_scale_changed(void* data, wl_output*, int32_t factor)
{
    auto* info = static_cast<OutputInfo*>(data);
    if (info && factor > 0) {
        info->scale = factor;
        if (output == info->output)
            apply_selected_output(info, false);
    }
}
static void output_name(void* data, wl_output*, const char* name)
{
    auto* info = static_cast<OutputInfo*>(data);
    if (info && name) {
        info->name = name;
        if (!output_name_config.empty() && info->name == output_name_config &&
            output != info->output && !layer_surface) {
            output = info->output;
            apply_selected_output(info, false);
        }
    }
}
static void output_description(void*, wl_output*, const char*) {}

static void pointer_enter(void*, wl_pointer*, uint32_t, wl_surface*, wl_fixed_t sx, wl_fixed_t sy)
{
    pointer_x = wl_fixed_to_int(sx);
    pointer_y = wl_fixed_to_int(sy);
}

static void pointer_leave(void*, wl_pointer*, uint32_t, wl_surface*) {}

static void pointer_motion(void*, wl_pointer*, uint32_t, wl_fixed_t sx, wl_fixed_t sy)
{
    double nx = wl_fixed_to_double(sx);
    double ny = wl_fixed_to_double(sy);
    pointer_x = static_cast<int>(std::lround(nx));
    pointer_y = static_cast<int>(std::lround(ny));
    if (drag == DragMode::None)
        return;

    if (drag == DragMode::Move) {
        // Pointer coordinates are surface-local. As the layer surface moves, its
        // local origin moves with it, so accumulate relative to the current
        // geometry using the original grab offset inside the surface.
        int new_x = geom.x + static_cast<int>(std::lround(nx - drag_start_px));
        int new_y = geom.y + static_cast<int>(std::lround(ny - drag_start_py));
        new_x = std::clamp(new_x, 0, std::max(0, output_w - 60));
        new_y = std::clamp(new_y, 0, std::max(0, output_h - 40));
        if (new_x != geom.x || new_y != geom.y) {
            geom.x = new_x;
            geom.y = new_y;
            if (layer_surface)
                zwlr_layer_surface_v1_set_margin(layer_surface, geom.y, 0, 0, geom.x);
            std::fprintf(stderr, "[%s] drag move to x=%d y=%d\n", mode_tag(), geom.x, geom.y);
            request_render();
        }
    } else if (drag == DragMode::Resize) {
        int new_w = drag_start_geom.w + static_cast<int>(std::lround(nx - drag_start_px));
        int new_h = drag_start_geom.h + static_cast<int>(std::lround(ny - drag_start_py));
        new_w = std::clamp(new_w, min_geom_w(), std::max(min_geom_w(), output_w - geom.x));
        new_h = std::clamp(new_h, min_geom_h(), std::max(min_geom_h(), output_h - geom.y));
        if (new_w != geom.w || new_h != geom.h) {
            geom.w = new_w;
            geom.h = new_h;
            if (layer_surface)
                zwlr_layer_surface_v1_set_size(layer_surface, geom.w, geom.h);
            request_render();
        }
    }
}

static void pointer_button(void*, wl_pointer*, uint32_t, uint32_t, uint32_t button, uint32_t state)
{
    if (!interactive)
        return;
    if (state == WL_POINTER_BUTTON_STATE_PRESSED) {
        std::fprintf(stderr, "[%s] pointer press x=%d y=%d button=%u\n",
                     mode_tag(), pointer_x, pointer_y, button);
        if (button == BTN_LEFT && point_in_rect(pointer_x, pointer_y, close_button_rect())) {
            g_running = 0;
            return;
        }
        if (button == BTN_LEFT && point_in_rect(pointer_x, pointer_y, opacity_plus_rect())) {
            adjust_background_opacity(0.05);
            return;
        }
        if (button == BTN_LEFT && point_in_rect(pointer_x, pointer_y, opacity_minus_rect())) {
            adjust_background_opacity(-0.05);
            return;
        }
        if (widget_mode && button == BTN_LEFT && widget_has_primary_controls() &&
            point_in_rect(pointer_x, pointer_y, widget_btn1_rect())) {
            if (widget_type == "counter")
                widget_decrement();
            else if (widget_type == "stopwatch")
                widget_toggle_stopwatch();
            else if (widget_type == "countdown")
                widget_toggle_countdown();
            return;
        }
        if (widget_mode && button == BTN_LEFT && widget_has_primary_controls() &&
            point_in_rect(pointer_x, pointer_y, widget_btn2_rect())) {
            if (widget_type == "counter")
                widget_increment();
            else if (widget_type == "stopwatch")
                widget_reset_stopwatch();
            else if (widget_type == "countdown")
                widget_reset_countdown();
            return;
        }
        if (button == BTN_LEFT && drag == DragMode::None) {
            drag = DragMode::Move;
            drag_start_geom = geom;
            drag_start_px = pointer_x;
            drag_start_py = pointer_y;
            request_render();
        } else if (button == BTN_RIGHT && drag == DragMode::None) {
            drag = DragMode::Resize;
            drag_start_geom = geom;
            drag_start_px = pointer_x;
            drag_start_py = pointer_y;
            request_render();
        }
    } else if (state == WL_POINTER_BUTTON_STATE_RELEASED) {
        if (drag != DragMode::None) {
            drag = DragMode::None;
            save_geometry();
            request_render();
        }
    }
}

static void pointer_axis(void*, wl_pointer*, uint32_t, uint32_t axis, wl_fixed_t value)
{
    if (!interactive || axis != WL_POINTER_AXIS_VERTICAL_SCROLL)
        return;
    double delta = wl_fixed_to_double(value);
    if (std::abs(delta) < 1e-6)
        return;
    scroll_offset = std::max(0.0, scroll_offset - delta * 28.0);
    request_render();
}

static void seat_capabilities(void*, wl_seat* s, uint32_t caps)
{
    if ((caps & WL_SEAT_CAPABILITY_POINTER) && !pointer) {
        pointer = wl_seat_get_pointer(s);
        wl_pointer_add_listener(pointer, &pointer_listener, nullptr);
    } else if (!(caps & WL_SEAT_CAPABILITY_POINTER) && pointer) {
        wl_pointer_destroy(pointer);
        pointer = nullptr;
    }
}

static void seat_name(void*, wl_seat*, const char*) {}

static void registry_global(void*, wl_registry* reg, uint32_t name,
                            const char* iface, uint32_t version)
{
    if (std::strcmp(iface, wl_compositor_interface.name) == 0) {
        compositor = static_cast<wl_compositor*>(
            wl_registry_bind(reg, name, &wl_compositor_interface, std::min(version, 4u)));
    } else if (std::strcmp(iface, wl_shm_interface.name) == 0) {
        shm = static_cast<wl_shm*>(wl_registry_bind(reg, name, &wl_shm_interface, 1));
    } else if (std::strcmp(iface, wl_seat_interface.name) == 0 && !seat) {
        seat = static_cast<wl_seat*>(
            wl_registry_bind(reg, name, &wl_seat_interface, std::min(version, 1u)));
    } else if (std::strcmp(iface, wl_output_interface.name) == 0) {
        auto info = std::make_unique<OutputInfo>();
        info->global_name = name;
        info->output = static_cast<wl_output*>(
            wl_registry_bind(reg, name, &wl_output_interface, std::min(version, 4u)));
        wl_output_add_listener(info->output, &output_listener, info.get());
        outputs.push_back(std::move(info));
    } else if (std::strcmp(iface, zwlr_layer_shell_v1_interface.name) == 0) {
        layer_shell = static_cast<zwlr_layer_shell_v1*>(
            wl_registry_bind(reg, name, &zwlr_layer_shell_v1_interface, std::min(version, 4u)));
    }
}

static void registry_remove(void*, wl_registry*, uint32_t) {}

bool setup_wayland()
{
    display = wl_display_connect(nullptr);
    if (!display) {
        std::fprintf(stderr, "[overlay] could not connect to Wayland display\n");
        return false;
    }
    layer_listener.configure = layer_configure;
    layer_listener.closed = layer_closed;
    output_listener.geometry = output_geometry;
    output_listener.mode = output_mode;
    output_listener.done = output_done;
    output_listener.scale = output_scale_changed;
    output_listener.name = output_name;
    output_listener.description = output_description;
    pointer_listener.enter = pointer_enter;
    pointer_listener.leave = pointer_leave;
    pointer_listener.motion = pointer_motion;
    pointer_listener.button = pointer_button;
    pointer_listener.axis = pointer_axis;
    seat_listener.capabilities = seat_capabilities;
    seat_listener.name = seat_name;
    registry_listener.global = registry_global;
    registry_listener.global_remove = registry_remove;

    registry = wl_display_get_registry(display);
    wl_registry_add_listener(registry, &registry_listener, nullptr);
    wl_display_roundtrip(display);
    wl_display_roundtrip(display);
    if (!compositor || !shm || !layer_shell) {
        std::fprintf(stderr, "[overlay] missing compositor/shm/layer-shell globals\n");
        return false;
    }
    if (seat) {
        wl_seat_add_listener(seat, &seat_listener, nullptr);
        wl_display_roundtrip(display);
    }
    select_best_output();
    apply_geometry_defaults();

    surface = wl_compositor_create_surface(compositor);
    std::string widget_namespace = widget_mode ? ("live-chat-widget-" + widget_id) : std::string();
    const char* layer_namespace = alerts_mode ? "live-chat-alerts"
                                     : stats_mode ? "live-chat-stats"
                                     : media_mode ? "live-chat-media"
                                     : widget_mode ? widget_namespace.c_str()
                                                   : "live-chat-overlay";
    layer_surface = zwlr_layer_shell_v1_get_layer_surface(
        layer_shell, surface, output, ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY, layer_namespace);
    zwlr_layer_surface_v1_add_listener(layer_surface, &layer_listener, nullptr);
    zwlr_layer_surface_v1_set_size(layer_surface, geom.w, geom.h);
    zwlr_layer_surface_v1_set_anchor(
        layer_surface, ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP | ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT);
    zwlr_layer_surface_v1_set_margin(layer_surface, geom.y, 0, 0, geom.x);
    zwlr_layer_surface_v1_set_exclusive_zone(layer_surface, 0);
    zwlr_layer_surface_v1_set_keyboard_interactivity(
        layer_surface, ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE);
    wl_surface_set_buffer_scale(surface, output_scale);

    wl_region* empty = wl_compositor_create_region(compositor);
    wl_surface_set_input_region(surface, empty);
    wl_region_destroy(empty);
    wl_surface_commit(surface);
    wl_display_roundtrip(display);

    std::fprintf(stderr, "[%s] started: geometry x=%d y=%d %dx%d scale=%d, click-through\n",
                 mode_tag(), geom.x, geom.y, geom.w, geom.h, output_scale);
    return true;
}

void teardown_wayland()
{
    if (pointer) { wl_pointer_destroy(pointer); pointer = nullptr; }
    if (seat) { wl_seat_destroy(seat); seat = nullptr; }
    for (auto& info : outputs) {
        if (info->output) wl_output_destroy(info->output);
    }
    outputs.clear();
    if (layer_surface) { zwlr_layer_surface_v1_destroy(layer_surface); layer_surface = nullptr; }
    if (surface) { wl_surface_destroy(surface); surface = nullptr; }
    if (registry) { wl_registry_destroy(registry); registry = nullptr; }
    if (display) { wl_display_disconnect(display); display = nullptr; }
}

static void maybe_render()
{
    if (!render_requested)
        return;
    auto now = std::chrono::steady_clock::now();
    bool first = last_render_time.time_since_epoch().count() == 0;
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_render_time);
    if (!first && elapsed < kFrameInterval)
        return;
    render_requested = false;
    last_render_time = now;
    render();
}

void run_event_loop()
{
    while (g_running) {
        if (!media_mode && !widget_mode)
            ensure_broker_connected();
        maybe_render();

        while (wl_display_prepare_read(display) != 0) {
            if (wl_display_dispatch_pending(display) < 0)
                return;
            maybe_render();
        }
        if (wl_display_flush(display) < 0 && errno != EAGAIN) {
            wl_display_cancel_read(display);
            return;
        }

        std::vector<pollfd> fds;
        fds.reserve(3);
        fds.push_back({wl_display_get_fd(display), POLLIN, 0});
        int listen_idx = -1, broker_idx = -1;
        if (listen_fd >= 0) {
            listen_idx = static_cast<int>(fds.size());
            fds.push_back({listen_fd, POLLIN, 0});
        }
        if (broker_fd >= 0) {
            broker_idx = static_cast<int>(fds.size());
            fds.push_back({broker_fd, POLLIN, 0});
        }

        int timeout_ms = -1;
        auto take_timeout = [&](int ms) {
            if (ms >= 0 && (timeout_ms < 0 || ms < timeout_ms))
                timeout_ms = ms;
        };
        if (render_requested) {
            auto now = std::chrono::steady_clock::now();
            bool first = last_render_time.time_since_epoch().count() == 0;
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_render_time);
            if (first || elapsed >= kFrameInterval)
                timeout_ms = 0;
            else
                timeout_ms = static_cast<int>(std::max<long long>(1, (kFrameInterval - elapsed).count()));
        }
        take_timeout(alert_timeout_ms());
        take_timeout(media_timeout_ms());
        take_timeout(widget_timeout_ms());
        take_timeout(emote_timeout_ms());
        take_timeout(alert_images_timeout_ms());
        if (!media_mode && !widget_mode && broker_fd < 0)
            take_timeout(250);

        int ret = poll(fds.data(), fds.size(), timeout_ms);
        if (ret < 0) {
            wl_display_cancel_read(display);
            if (errno == EINTR)
                continue;
            break;
        }
        if (ret == 0) {
            wl_display_cancel_read(display);
            if (alerts_mode) {
                prune_expired_alerts();
                request_render();
            }
            if (media_mode)
                advance_media_frame_if_due();
            if (widget_mode) {
                widget_advance_timers();
                if (widget_image_path.size() || widget_type == "image")
                    advance_alert_images();
            }
            advance_emote_animations();
            advance_alert_images();
            // Timers only fire when a repaint or timer update is pending.
            if (render_requested || alerts_mode || stats_mode || widget_mode || media_mode)
                request_render();
            maybe_render();
            continue;
        }

        short wl_revents = fds[0].revents;
        if (wl_revents & POLLIN) {
            if (wl_display_read_events(display) < 0)
                break;
        } else {
            wl_display_cancel_read(display);
        }
        if (wl_revents & (POLLERR | POLLHUP | POLLNVAL))
            break;

        if (listen_idx >= 0 && (fds[listen_idx].revents & POLLIN))
            handle_socket_event();
        if (broker_idx >= 0 && (fds[broker_idx].revents & (POLLIN | POLLHUP | POLLERR)))
            handle_broker_data();
        if (broker_idx >= 0 && broker_fd != -1 && broker_idx < static_cast<int>(fds.size()) &&
            (fds[broker_idx].revents & (POLLHUP | POLLERR)))
            handle_broker_data();

        if (wl_display_dispatch_pending(display) < 0)
            break;
        maybe_render();
        wl_display_flush(display);
    }
    (void)g_exit_requested;
}
