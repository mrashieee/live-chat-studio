// Copyright (c) 2026 Muhammad Rashid K
#include "overlay.hpp"

void rounded_rect(cairo_t* cr, double x, double y, double w, double h, double r)
{
    r = std::clamp(r, 0.0, std::min(w, h) / 2.0);
    if (r <= 0.01) {
        cairo_rectangle(cr, x, y, w, h);
        return;
    }
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -M_PI / 2.0, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, M_PI / 2.0);
    cairo_arc(cr, x + r, y + h - r, r, M_PI / 2.0, M_PI);
    cairo_arc(cr, x + r, y + r, r, M_PI, 3.0 * M_PI / 2.0);
    cairo_close_path(cr);
}

void draw_platform_icon(cairo_t* cr, double x, double y, double s, bool youtube)
{
    rounded_rect(cr, x, y, s, s, s * 0.24);
    if (youtube) {
        cairo_set_source_rgb(cr, 0.90, 0.13, 0.13);
        cairo_fill(cr);
        cairo_move_to(cr, x + s * 0.39, y + s * 0.28);
        cairo_line_to(cr, x + s * 0.39, y + s * 0.72);
        cairo_line_to(cr, x + s * 0.72, y + s * 0.50);
        cairo_close_path(cr);
        cairo_set_source_rgb(cr, 1, 1, 1);
        cairo_fill(cr);
    } else {
        cairo_set_source_rgb(cr, 0.57, 0.27, 1.0);
        cairo_fill(cr);
        cairo_rectangle(cr, x + s * 0.27, y + s * 0.25, s * 0.46, s * 0.36);
        cairo_set_source_rgb(cr, 1, 1, 1);
        cairo_fill(cr);
        cairo_rectangle(cr, x + s * 0.36, y + s * 0.61, s * 0.12, s * 0.15);
        cairo_fill(cr);
        cairo_set_source_rgb(cr, 0.57, 0.27, 1.0);
        cairo_rectangle(cr, x + s * 0.40, y + s * 0.34, s * 0.07, s * 0.18);
        cairo_fill(cr);
        cairo_rectangle(cr, x + s * 0.53, y + s * 0.34, s * 0.07, s * 0.18);
        cairo_fill(cr);
    }
}

// Black outline around glyphs so white/colored text stays readable on white or
// busy backgrounds. Call after positioning the current point at the text origin,
// then draw/fill the layout as usual.
void outline_pango_layout(cairo_t* cr, PangoLayout* layout, double width)
{
    if (!layout || width <= 0.0)
        return;
    cairo_save(cr);
    cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.94);
    cairo_set_line_width(cr, width);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    pango_cairo_layout_path(cr, layout);
    cairo_stroke(cr);
    cairo_restore(cr);
}

int draw_plain_text(cairo_t* cr, const std::string& text, int x, int y, int width,
                    const char* font, double r, double g, double b, double a,
                    bool bold)
{
    PangoLayout* layout = pango_cairo_create_layout(cr);
    PangoFontDescription* desc = pango_font_description_from_string(font);
    if (bold)
        pango_font_description_set_weight(desc, PANGO_WEIGHT_BOLD);
    pango_layout_set_font_description(layout, desc);
    pango_font_description_free(desc);
    if (width > 0) {
        pango_layout_set_width(layout, width * PANGO_SCALE);
        pango_layout_set_wrap(layout, PANGO_WRAP_WORD_CHAR);
    }
    pango_layout_set_text(layout, text.c_str(), -1);
    int tw = 0, th = 0;
    pango_layout_get_pixel_size(layout, &tw, &th);
    cairo_move_to(cr, x, y);
    outline_pango_layout(cr, layout, 1.35);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_move_to(cr, x, y);
    pango_cairo_show_layout(cr, layout);
    g_object_unref(layout);
    return th;
}

void draw_plain_text_right(cairo_t* cr, const std::string& text, int x, int y,
                           int width, const char* font, double r, double g,
                           double b, double a, bool bold)
{
    PangoLayout* layout = pango_cairo_create_layout(cr);
    PangoFontDescription* desc = pango_font_description_from_string(font);
    if (bold)
        pango_font_description_set_weight(desc, PANGO_WEIGHT_BOLD);
    pango_layout_set_font_description(layout, desc);
    pango_font_description_free(desc);
    pango_layout_set_text(layout, text.c_str(), -1);
    int tw = 0, th = 0;
    pango_layout_get_pixel_size(layout, &tw, &th);
    int tx = x + std::max(0, width - tw);
    cairo_move_to(cr, tx, y);
    outline_pango_layout(cr, layout, 1.35);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_move_to(cr, tx, y);
    pango_cairo_show_layout(cr, layout);
    g_object_unref(layout);
}

#ifndef _WIN32
// ---------------------------------------------------------------------------
// wl_shm buffer management
// ---------------------------------------------------------------------------

static void buffer_release(void* data, wl_buffer*)
{
    auto* b = static_cast<Buffer*>(data);
    if (b->wl)
        wl_buffer_destroy(b->wl);
    if (b->data && b->data != MAP_FAILED)
        munmap(b->data, b->size);
    delete b;
}
static wl_buffer_listener buffer_listener{};

static Buffer* create_buffer(int w, int h)
{
    if (!shm || w <= 0 || h <= 0)
        return nullptr;
    int stride = w * 4;
    size_t size = static_cast<size_t>(stride) * static_cast<size_t>(h);
    int fd = memfd_create("live-chat-overlay", MFD_CLOEXEC);
    if (fd < 0)
        return nullptr;
    if (ftruncate(fd, static_cast<off_t>(size)) < 0) {
        close(fd);
        return nullptr;
    }
    void* data = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (data == MAP_FAILED) {
        close(fd);
        return nullptr;
    }
    wl_shm_pool* pool = wl_shm_create_pool(shm, fd, static_cast<int>(size));
    wl_buffer* wl = wl_shm_pool_create_buffer(pool, 0, w, h, stride, WL_SHM_FORMAT_ARGB8888);
    wl_shm_pool_destroy(pool);
    close(fd);
    auto* b = new Buffer{wl, data, size};
    buffer_listener.release = buffer_release;
    wl_buffer_add_listener(wl, &buffer_listener, b);
    return b;
}
#endif

// ---------------------------------------------------------------------------
// Edit-mode controls
// ---------------------------------------------------------------------------

void render_controls(cairo_t* cr, int pad, double scale)
{
    ButtonRect close_r = close_button_rect();
    ButtonRect plus_r = opacity_plus_rect();
    ButtonRect minus_r = opacity_minus_rect();

    auto draw_dark_button = [&](const ButtonRect& r) {
        rounded_rect(cr, r.x, r.y, r.w, r.h, std::max(4.0, r.w * 0.25));
        cairo_set_source_rgba(cr, 0.18, 0.18, 0.22, 0.90);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.28);
        cairo_set_line_width(cr, 1.0);
        cairo_stroke(cr);
    };

    rounded_rect(cr, close_r.x, close_r.y, close_r.w, close_r.h,
                 std::max(4.0, close_r.w * 0.25));
    cairo_set_source_rgba(cr, 0.78, 0.16, 0.16, 0.88);
    cairo_fill(cr);
    cairo_set_source_rgba(cr, 0.96, 0.96, 0.96, 0.96);
    cairo_set_line_width(cr, std::max(1.5, scale * 2.0));
    double inset = close_r.w * 0.30;
    cairo_move_to(cr, close_r.x + inset, close_r.y + inset);
    cairo_line_to(cr, close_r.x + close_r.w - inset, close_r.y + close_r.h - inset);
    cairo_move_to(cr, close_r.x + close_r.w - inset, close_r.y + inset);
    cairo_line_to(cr, close_r.x + inset, close_r.y + close_r.h - inset);
    cairo_stroke(cr);

    draw_dark_button(plus_r);
    draw_dark_button(minus_r);
    cairo_set_source_rgba(cr, 0.96, 0.96, 0.96, 0.96);
    cairo_set_line_width(cr, std::max(1.5, scale * 2.0));
    double arm = plus_r.w * 0.20;
    double pcx = plus_r.x + plus_r.w * 0.5;
    double pcy = plus_r.y + plus_r.h * 0.5;
    cairo_move_to(cr, pcx - arm, pcy);
    cairo_line_to(cr, pcx + arm, pcy);
    cairo_move_to(cr, pcx, pcy - arm);
    cairo_line_to(cr, pcx, pcy + arm);
    cairo_stroke(cr);
    double mcx = minus_r.x + minus_r.w * 0.5;
    double mcy = minus_r.y + minus_r.h * 0.5;
    cairo_move_to(cr, mcx - arm, mcy);
    cairo_line_to(cr, mcx + arm, mcy);
    cairo_stroke(cr);

    if (widget_mode && widget_has_primary_controls()) {
        ButtonRect b1 = widget_btn1_rect();
        ButtonRect b2 = widget_btn2_rect();
        draw_dark_button(b1);
        draw_dark_button(b2);
        cairo_set_source_rgba(cr, 0.96, 0.96, 0.96, 0.96);
        cairo_set_line_width(cr, std::max(1.5, scale * 2.0));
        double warm = b1.w * 0.22;
        double c1x = b1.x + b1.w * 0.5, c1y = b1.y + b1.h * 0.5;
        double c2x = b2.x + b2.w * 0.5, c2y = b2.y + b2.h * 0.5;
        if (widget_type == "counter") {
            cairo_move_to(cr, c1x - warm, c1y);
            cairo_line_to(cr, c1x + warm, c1y);
            cairo_stroke(cr);
            cairo_move_to(cr, c2x - warm, c2y);
            cairo_line_to(cr, c2x + warm, c2y);
            cairo_move_to(cr, c2x, c2y - warm);
            cairo_line_to(cr, c2x, c2y + warm);
            cairo_stroke(cr);
        } else if (widget_type == "video") {
            if (!widget_pip_paused) {
                double bw = warm * 0.65;
                cairo_rectangle(cr, c1x - warm * 0.85, c1y - warm, bw, warm * 2.0);
                cairo_rectangle(cr, c1x + warm * 0.20, c1y - warm, bw, warm * 2.0);
                cairo_fill(cr);
            } else {
                cairo_move_to(cr, c1x - warm * 0.65, c1y - warm);
                cairo_line_to(cr, c1x + warm * 0.90, c1y);
                cairo_line_to(cr, c1x - warm * 0.65, c1y + warm);
                cairo_close_path(cr);
                cairo_fill(cr);
            }
            if (widget_privacy)
                cairo_set_source_rgba(cr, 1.0, 0.72, 0.35, 0.98);
            cairo_rectangle(cr, c2x - warm * 0.72, c2y - warm * 0.05,
                            warm * 1.44, warm * 1.05);
            cairo_fill(cr);
            cairo_arc(cr, c2x, c2y - warm * 0.05, warm * 0.52,
                      M_PI, 2.0 * M_PI);
            cairo_stroke(cr);
        } else {
            bool running = widget_type == "countdown" ? widget_countdown_running : widget_sw_running;
            if (running) {
                double bw = warm * 0.65;
                cairo_rectangle(cr, c1x - warm * 0.85, c1y - warm, bw, warm * 2.0);
                cairo_rectangle(cr, c1x + warm * 0.20, c1y - warm, bw, warm * 2.0);
                cairo_fill(cr);
            } else {
                cairo_move_to(cr, c1x - warm * 0.65, c1y - warm);
                cairo_line_to(cr, c1x + warm * 0.90, c1y);
                cairo_line_to(cr, c1x - warm * 0.65, c1y + warm);
                cairo_close_path(cr);
                cairo_fill(cr);
            }
            draw_plain_text(cr, "R", static_cast<int>(b2.x + b2.w * 0.40),
                            static_cast<int>(b2.y + b2.h * 0.25), 0,
                            "Sans 9", 0.96, 0.96, 0.96, 0.96, true);
        }
    }

    char pct[32];
    double shown_opacity = media_mode ? media_opacity
                          : (widget_mode && widget_type == "video") ? widget_pip_opacity
                                                                   : overlay_cfg.background_opacity;
    std::snprintf(pct, sizeof(pct), "OP %d%%",
                  static_cast<int>(std::lround(shown_opacity * 100.0)));
    double lx = std::max(static_cast<double>(pad), minus_r.x - 72.0 * scale);
    draw_plain_text(cr, pct, static_cast<int>(lx),
                    static_cast<int>(minus_r.y + 5.0 * scale), 0,
                    "Sans 9", 0.90, 0.90, 0.94, 0.86, true);
    if (widget_mode && widget_type == "video" && pip_is_video())
        pip_draw_media_controls(cr, pad, scale);
}

// ---------------------------------------------------------------------------
// Main frame renderer
// ---------------------------------------------------------------------------

// Paints one complete frame into an already-scaled Cairo context. The caller
// owns the target buffer and may copy it to the OBS shared-memory mirror before
// attaching it to Wayland (or clearing it when the overlay is hidden).
static void paint_overlay_frame(cairo_t* cr, bool clean_obs_mirror)
{
    const bool saved_interactive = interactive;
    if (clean_obs_mirror)
        interactive = false;
    cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_rgba(cr, 0, 0, 0, 0);
    cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);

    const double scale = overlay_cfg.scale;
    const int font_size = std::max(8, static_cast<int>(std::lround(overlay_cfg.font_size * scale)));
    const int pad = std::max(8, static_cast<int>(std::lround(14.0 * scale)));

    prune_expired_alerts();
    bool show_panel = true;
    if (widget_mode)
        show_panel = true;
    else if (alerts_mode)
        show_panel = interactive || !alert_events.empty();
    else if (stats_mode)
        show_panel = interactive || stats_any_visible();
    else if (media_mode)
        show_panel = interactive || media_has_content();

    if (show_panel) {
        if (!media_mode || interactive) {
            // Soft feathered dark backing.
            const double target_opacity = std::clamp(overlay_cfg.background_opacity, 0.0, 1.0);
            const int fade_steps = 8;
            const double fade_step = std::max(1.0, 1.5 * scale);
            const double layer_alpha = 1.0 - std::pow(1.0 - target_opacity, 1.0 / fade_steps);
            for (int i = 0; i < fade_steps; ++i) {
                double inset = i * fade_step;
                double rw = geom.w - 1.0 - inset * 2.0;
                double rh = geom.h - 1.0 - inset * 2.0;
                if (rw <= 0.0 || rh <= 0.0)
                    break;
                double radius = widget_mode
                                    ? std::max(0.0, widget_corner_radius * scale - inset)
                                    : std::max(4.0, 20.0 * scale - inset);
                rounded_rect(cr, inset + 0.5, inset + 0.5, rw, rh, radius);
                cairo_set_source_rgba(cr, 0.05, 0.05, 0.07, layer_alpha);
                cairo_fill(cr);
            }
        }

        const int content_w = std::max(40, geom.w - pad * 2);
        const int btn_size = close_button_size();
        const int top = interactive ? pad + btn_size + 6 : pad;
        const int bottom = geom.h - pad;

        if (widget_mode) {
            render_widget_content(cr, pad, top, content_w, bottom, font_size, scale);
        } else if (alerts_mode) {
            draw_alerts_content(cr, pad, top, bottom, content_w, font_size, scale);
        } else if (stats_mode) {
            draw_stats_content(cr, pad, top, content_w, bottom, font_size, scale);
        } else if (media_mode) {
            draw_media_content(cr, pad, top, bottom, content_w, font_size, scale);
        } else {
            draw_chat_content(cr, pad, top, bottom, content_w, font_size, scale);
        }

        if (interactive)
            render_controls(cr, pad, scale);
    }
    if (clean_obs_mirror)
        interactive = saved_interactive;
}

static void publish_visible_frame(const void* pixels, int width, int height, int stride)
{
    if (widget_mode && widget_privacy)
        clear_obs_mirror(width, height);
    else
        publish_obs_mirror(pixels, width, height, stride);
}

void render()
{
    if (!configured || geom.w <= 0 || geom.h <= 0)
        return;

#ifdef _WIN32
    if (win32_backend) {
        const int surface_scale = std::clamp(output_scale, 1, 4);
        const int buf_w = geom.w * surface_scale;
        const int buf_h = geom.h * surface_scale;
        std::vector<unsigned char> pixels(static_cast<size_t>(buf_w) * static_cast<size_t>(buf_h) * 4u, 0);
        cairo_surface_t* cs = cairo_image_surface_create_for_data(
            pixels.data(), CAIRO_FORMAT_ARGB32, buf_w, buf_h, buf_w * 4);
        if (cairo_surface_status(cs) != CAIRO_STATUS_SUCCESS) {
            cairo_surface_destroy(cs);
            return;
        }
        cairo_t* cr = cairo_create(cs);
        auto draw_frame = [&](bool clean_mirror) {
            cairo_save(cr);
            cairo_scale(cr, surface_scale, surface_scale);
            paint_overlay_frame(cr, clean_mirror);
            cairo_restore(cr);
            cairo_surface_flush(cs);
        };
        draw_frame(true);
        publish_visible_frame(pixels.data(), buf_w, buf_h, buf_w * 4);
        if (interactive)
            draw_frame(false);
        cairo_destroy(cr);
        cairo_surface_destroy(cs);
        win32_present(pixels.data(), buf_w, buf_h, buf_w * 4, hidden);
        return;
    }
    return;
#else
    if (x11_backend) {
        const int surface_scale = std::clamp(output_scale, 1, 4);
        const int buf_w = geom.w * surface_scale;
        const int buf_h = geom.h * surface_scale;
        std::vector<unsigned char> pixels(static_cast<size_t>(buf_w) * static_cast<size_t>(buf_h) * 4u, 0);
        cairo_surface_t* cs = cairo_image_surface_create_for_data(
            pixels.data(), CAIRO_FORMAT_ARGB32, buf_w, buf_h, buf_w * 4);
        if (cairo_surface_status(cs) != CAIRO_STATUS_SUCCESS) {
            cairo_surface_destroy(cs);
            return;
        }
        cairo_t* cr = cairo_create(cs);
        auto draw_frame = [&](bool clean_mirror) {
            cairo_save(cr);
            cairo_scale(cr, surface_scale, surface_scale);
            paint_overlay_frame(cr, clean_mirror);
            cairo_restore(cr);
            cairo_surface_flush(cs);
        };
        draw_frame(true);
        publish_visible_frame(pixels.data(), buf_w, buf_h, buf_w * 4);
        if (interactive)
            draw_frame(false);
        cairo_destroy(cr);
        cairo_surface_destroy(cs);
        x11_present(pixels.data(), buf_w, buf_h, buf_w * 4, hidden);
        return;
    }

    if (!surface || !shm)
        return;

    const int surface_scale = std::clamp(output_scale, 1, 4);
    const int buf_w = geom.w * surface_scale;
    const int buf_h = geom.h * surface_scale;
    Buffer* buffer = create_buffer(buf_w, buf_h);
    if (!buffer)
        return;

    cairo_surface_t* cs = cairo_image_surface_create_for_data(
        static_cast<unsigned char*>(buffer->data), CAIRO_FORMAT_ARGB32,
        buf_w, buf_h, buf_w * 4);
    cairo_t* cr = cairo_create(cs);
    auto draw_frame = [&](bool clean_mirror) {
        cairo_save(cr);
        cairo_scale(cr, surface_scale, surface_scale);
        paint_overlay_frame(cr, clean_mirror);
        cairo_restore(cr);
    };

    draw_frame(true);
    publish_visible_frame(buffer->data, buf_w, buf_h, buf_w * 4);
    if (interactive)
        draw_frame(false);

    if (hidden) {
        if (!hidden_committed) {
            // Keep the desktop surface invisible while the OBS mirror above
            // still carries the rendered content.
            cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
            cairo_set_source_rgba(cr, 0, 0, 0, 0);
            cairo_paint(cr);
            if (compositor) {
                wl_region* empty = wl_compositor_create_region(compositor);
                wl_surface_set_input_region(surface, empty);
                wl_region_destroy(empty);
            }
            wl_surface_attach(surface, buffer->wl, 0, 0);
            wl_surface_damage(surface, 0, 0, geom.w, geom.h);
            wl_surface_commit(surface);
            wl_display_flush(display);
            hidden_committed = true;
        } else {
            buffer_release(buffer, buffer->wl);
        }
        cairo_destroy(cr);
        cairo_surface_destroy(cs);
        return;
    }

    if (interactive && compositor) {
        wl_surface_set_input_region(surface, nullptr);
    } else if (compositor) {
        wl_region* empty = wl_compositor_create_region(compositor);
        wl_surface_set_input_region(surface, empty);
        wl_region_destroy(empty);
    }

    wl_surface_set_buffer_scale(surface, surface_scale);
    wl_surface_attach(surface, buffer->wl, 0, 0);
    wl_surface_damage(surface, 0, 0, geom.w, geom.h);
    wl_surface_commit(surface);
    wl_display_flush(display);

    cairo_destroy(cr);
    cairo_surface_destroy(cs);
#endif
}
