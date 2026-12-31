// Copyright (c) 2026 Muhammad Rashid K
#include "overlay.hpp"

static const std::set<std::string> kWidgetTypes = {
    "counter", "stopwatch", "text", "image", "countdown", "clock", "goal", "ticker", "video"};

static std::string get_widget_field(const std::string& field, const std::string& fallback = "")
{
    auto kv = std::map<std::string, std::string>{};
    std::ifstream in(widgets_file());
    std::string line;
    std::string prefix = "widget." + widget_id + ".";
    while (std::getline(in, line)) {
        auto eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        std::string key = trim_copy(line.substr(0, eq));
        if (key.rfind(prefix, 0) != 0)
            continue;
        kv[key.substr(prefix.size())] = trim_copy(line.substr(eq + 1));
    }
    auto it = kv.find(field);
    return it == kv.end() ? fallback : it->second;
}

void set_widget_field(const std::string& field, const std::string& value)
{
    std::vector<std::string> lines;
    std::string line;
    std::string key = "widget." + widget_id + "." + field;
    bool replaced = false;
    {
        std::ifstream in(widgets_file());
        while (std::getline(in, line)) {
            auto eq = line.find('=');
            if (eq != std::string::npos && trim_copy(line.substr(0, eq)) == key) {
                lines.push_back(key + "=" + value);
                replaced = true;
            } else {
                lines.push_back(line);
            }
        }
    }
    if (!replaced)
        lines.push_back(key + "=" + value);
    std::error_code ec;
    fs::create_directories(config_dir(), ec);
    fs::path tmp = widgets_file();
    tmp += ".tmp";
    {
        std::ofstream out(tmp);
        for (const auto& l : lines)
            out << l << "\n";
    }
    fs::rename(tmp, widgets_file(), ec);
}

void load_widget_config()
{
    if (!widget_mode)
        return;
    widget_type = get_widget_field("type", "counter");
    if (widget_type == "pip") widget_type = "video";
    if (!kWidgetTypes.count(widget_type))
        widget_type = "counter";
    widget_title = get_widget_field("title", widget_type == "stopwatch" ? "Stopwatch"
                                             : widget_type == "counter" ? "Counter"
                                             : widget_type == "video" ? "Embedded video"
                                                                    : "");
    widget_show_title = parse_bool_value(get_widget_field("show_title", "true"), true);
    widget_text = get_widget_field("text", "");
    widget_image_path = get_widget_field("image_path", "");
    widget_counter_source = get_widget_field("counter_source", "subs");
    widget_counter_platform = get_widget_field("counter_platform", "all");
    if (widget_counter_platform != "all" && widget_counter_platform != "yt" &&
        widget_counter_platform != "tw" && widget_counter_platform != "kk")
        widget_counter_platform = "all";
    widget_stat_source = get_widget_field("stat_source", "manual");
    {
        static const std::set<std::string> kStatSources = {
            "manual", "subs", "gifts", "raids", "superchat",
            "superchat_count", "likes", "views", "comments"};
        if (!kStatSources.count(widget_stat_source))
            widget_stat_source = "manual";
    }
    try { widget_goal = std::max(1.0, std::stod(get_widget_field("goal", "10"))); }
    catch (...) { widget_goal = 10.0; }
    try { widget_opacity = std::clamp(std::stod(get_widget_field("opacity", "0.36")), 0.0, 1.0); }
    catch (...) { widget_opacity = 0.36; }
    {
        std::string radius_default = widget_type == "video" ? "0" : "12";
        try {
            widget_corner_radius =
                std::clamp(std::stod(get_widget_field("corner_radius", radius_default)), 0.0, 128.0);
        } catch (...) {
            widget_corner_radius = widget_type == "video" ? 0.0 : 12.0;
        }
    }
    try { widget_font_size = std::clamp(std::stod(get_widget_field("font_size", "13")), 8.0, 64.0); }
    catch (...) { widget_font_size = 13.0; }
    try { widget_scale = std::clamp(std::stod(get_widget_field("scale", "1.0")), 0.5, 3.0); }
    catch (...) { widget_scale = 1.0; }
    widget_font_family = get_widget_field("font_family", "Sans");
    if (trim_copy(widget_font_family).empty())
        widget_font_family = "Sans";
    widget_text_align = get_widget_field("text_align", "left");
    if (widget_text_align != "left" && widget_text_align != "center" && widget_text_align != "right")
        widget_text_align = "left";
    double tr = 0.96, tg = 0.96, tb = 0.98;
    if (parse_hex_color_value(get_widget_field("text_color", "#f5f5fa"), tr, tg, tb)) {
        widget_text_r = tr; widget_text_g = tg; widget_text_b = tb;
    }
    widget_text_shadow = parse_bool_value(get_widget_field("text_shadow", "true"), true);
    widget_title_pos = get_widget_field("title_pos", "above");
    if (widget_title_pos != "above" && widget_title_pos != "below" &&
        widget_title_pos != "before" && widget_title_pos != "after")
        widget_title_pos = "above";
    widget_title_align = get_widget_field("title_align", "left");
    if (widget_title_align != "left" && widget_title_align != "center" &&
        widget_title_align != "right")
        widget_title_align = "left";
    try { widget_countdown_seconds = std::max(1.0, std::stod(get_widget_field("countdown_seconds", "300"))); }
    catch (...) { widget_countdown_seconds = 300.0; }
    widget_pip_source = trim_copy(get_widget_field("video_source", get_widget_field("pip_source", "")));
    try { widget_pip_opacity = std::clamp(std::stod(get_widget_field("video_opacity", get_widget_field("pip_opacity", "0.85"))), 0.0, 1.0); }
    catch (...) { widget_pip_opacity = 0.85; }
    widget_pip_fit = get_widget_field("video_fit", get_widget_field("pip_fit", "contain"));
    if (widget_pip_fit != "contain" && widget_pip_fit != "cover")
        widget_pip_fit = "contain";
    widget_pip_loop = parse_bool_value(get_widget_field("video_loop", get_widget_field("pip_loop", "true")), true);
    widget_privacy = parse_bool_value(get_widget_field("privacy", "false"), false);
    widget_output_name = trim_copy(get_widget_field("output_name", ""));
    widget_layer = get_widget_field("layer", "overlay");
    if (widget_layer != "overlay" && widget_layer != "top" &&
        widget_layer != "bottom" && widget_layer != "background")
        widget_layer = "overlay";
    widget_pip_paused = false;
    apply_widget_style();
    pip_load_config();
}

void apply_widget_style()
{
    if (!widget_mode)
        return;
    overlay_cfg.font_size = std::clamp(widget_font_size, 8.0, 64.0);
    overlay_cfg.scale = std::clamp(widget_scale, 0.5, 3.0);
    overlay_cfg.background_opacity = std::clamp(widget_opacity, 0.0, 1.0);
}

double widget_stopwatch_total()
{
    double total = widget_sw_elapsed;
    if (widget_sw_running)
        total += std::chrono::duration<double>(
                     std::chrono::steady_clock::now() - widget_sw_started).count();
    return std::max(0.0, total);
}

double widget_countdown_total()
{
    double remaining = widget_countdown_remaining;
    if (widget_countdown_running)
        remaining -= std::chrono::duration<double>(
                         std::chrono::steady_clock::now() - widget_countdown_started).count();
    return std::max(0.0, remaining);
}

void load_widget_state()
{
    widget_count = 0;
    widget_sw_elapsed = 0.0;
    widget_sw_running = false;
    widget_countdown_remaining = widget_countdown_seconds;
    widget_countdown_running = false;
    if (!widget_mode || widget_state_loaded)
        return;
    widget_state_loaded = true;
    bool saw_remaining = false;
    std::ifstream in(widget_state_file());
    std::string line;
    while (std::getline(in, line)) {
        auto eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        std::string key = trim_copy(line.substr(0, eq));
        std::string val = trim_copy(line.substr(eq + 1));
        try {
            if (key == "count") widget_count = std::stoll(val);
            else if (key == "elapsed") widget_sw_elapsed = std::stod(val);
            else if (key == "running") widget_sw_running = parse_bool_value(val, false);
            else if (key == "countdown_remaining") {
                widget_countdown_remaining = std::max(0.0, std::stod(val));
                saw_remaining = true;
            } else if (key == "countdown_running") {
                widget_countdown_running = parse_bool_value(val, false);
            }
        } catch (...) {
        }
    }
    if (widget_type == "countdown" && !saw_remaining)
        widget_countdown_remaining = widget_countdown_seconds;
    if (widget_sw_running) {
        widget_sw_started = std::chrono::steady_clock::now();
        widget_sw_last_save = widget_sw_started;
    }
    if (widget_countdown_running) {
        widget_countdown_started = std::chrono::steady_clock::now();
        widget_countdown_last_save = widget_countdown_started;
    }
    widget_refresh_content_caches(true);
}

void save_widget_state()
{
    if (!widget_mode)
        return;
    std::error_code ec;
    fs::create_directories(state_dir(), ec);
    fs::path tmp = widget_state_file();
    tmp += ".tmp";
    {
        std::ofstream out(tmp);
        if (!out)
            return;
        if (widget_type == "stopwatch") {
            out << "elapsed=" << fmt_num_plain(widget_stopwatch_total()) << "\n"
                << "running=" << (widget_sw_running ? "true" : "false") << "\n";
        } else if (widget_type == "countdown") {
            out << "countdown_remaining=" << fmt_num_plain(widget_countdown_total()) << "\n"
                << "countdown_running=" << (widget_countdown_running ? "true" : "false") << "\n";
        } else if (widget_type == "counter") {
            out << "count=" << widget_count << "\n";
        }
    }
    fs::rename(tmp, widget_state_file(), ec);
}

void widget_increment()
{
    if (!widget_mode || widget_type != "counter" || widget_stat_source != "manual")
        return;
    widget_count++;
    save_widget_state();
    request_render();
}

void widget_decrement()
{
    if (!widget_mode || widget_type != "counter" || widget_stat_source != "manual")
        return;
    if (widget_count > 0)
        widget_count--;
    save_widget_state();
    request_render();
}

void widget_reset_counter()
{
    if (!widget_mode || widget_type != "counter" || widget_stat_source != "manual")
        return;
    widget_count = 0;
    save_widget_state();
    request_render();
}

void widget_start_stopwatch()
{
    widget_sw_running = true;
    widget_sw_started = std::chrono::steady_clock::now();
    widget_sw_last_save = widget_sw_started;
}

void widget_toggle_stopwatch()
{
    if (!widget_mode || widget_type != "stopwatch")
        return;
    if (widget_sw_running) {
        widget_sw_elapsed = widget_stopwatch_total();
        widget_sw_running = false;
    } else {
        widget_start_stopwatch();
    }
    save_widget_state();
    request_render();
}

void widget_reset_stopwatch()
{
    if (!widget_mode || widget_type != "stopwatch")
        return;
    widget_sw_elapsed = 0.0;
    if (widget_sw_running)
        widget_sw_started = std::chrono::steady_clock::now();
    save_widget_state();
    request_render();
}

void widget_toggle_countdown()
{
    if (!widget_mode || widget_type != "countdown")
        return;
    if (widget_countdown_running) {
        widget_countdown_remaining = widget_countdown_total();
        widget_countdown_running = false;
    } else {
        if (widget_countdown_remaining <= 0.01)
            widget_countdown_remaining = widget_countdown_seconds;
        widget_countdown_running = true;
        widget_countdown_started = std::chrono::steady_clock::now();
        widget_countdown_last_save = widget_countdown_started;
    }
    save_widget_state();
    request_render();
}

void widget_reset_countdown()
{
    if (!widget_mode || widget_type != "countdown")
        return;
    widget_countdown_running = false;
    widget_countdown_remaining = widget_countdown_seconds;
    save_widget_state();
    request_render();
}

void widget_set_opacity(double value)
{
    widget_opacity = std::clamp(value, 0.0, 1.0);
    overlay_cfg.background_opacity = widget_opacity;
    set_widget_field("opacity", fmt_num_plain(widget_opacity));
    request_render();
}

void widget_set_corner_radius(double value)
{
    widget_corner_radius = std::clamp(value, 0.0, 128.0);
    set_widget_field("corner_radius", fmt_num_plain(widget_corner_radius));
    std::fprintf(stderr, "[widget] corner radius: %.0fpx\n", widget_corner_radius);
    request_render();
}

void widget_advance_timers()
{
    if (!widget_mode)
        return;
    auto now = std::chrono::steady_clock::now();
    if (widget_type == "stopwatch" && widget_sw_running) {
        request_render();
        if (std::chrono::duration_cast<std::chrono::seconds>(now - widget_sw_last_save).count() >= 5) {
            save_widget_state();
            widget_sw_last_save = now;
        }
    }
    if (widget_type == "countdown" && widget_countdown_running) {
        if (widget_countdown_total() <= 0.0) {
            widget_countdown_remaining = 0.0;
            widget_countdown_running = false;
            save_widget_state();
            std::fprintf(stderr, "[widget] countdown finished\n");
        }
        request_render();
        if (std::chrono::duration_cast<std::chrono::seconds>(now - widget_countdown_last_save).count() >= 5) {
            save_widget_state();
            widget_countdown_last_save = now;
        }
    }
    if (widget_type == "video")
        pip_tick();
    widget_refresh_content_caches(false);
}

int widget_timeout_ms()
{
    if (!widget_mode)
        return -1;
    if (widget_type == "stopwatch" && widget_sw_running)
        return 250;
    if (widget_type == "countdown" && widget_countdown_running)
        return 250;
    if (widget_type == "video")
        return pip_timeout_ms();
    if (widget_type == "clock")
        return 1000;
    if (widget_type == "ticker")
        return 2000;
    if (widget_type == "goal" ||
        (widget_type == "counter" && widget_stat_source != "manual"))
        return 1000;
    return -1;
}

bool widget_has_primary_controls()
{
    return widget_mode && (widget_type == "counter" || widget_type == "stopwatch" ||
                           widget_type == "countdown" || widget_type == "video");
}

ButtonRect widget_btn1_rect()
{
    int size = close_button_size();
    int margin = close_button_margin();
    return {static_cast<double>(margin), static_cast<double>(margin),
            static_cast<double>(size), static_cast<double>(size)};
}

ButtonRect widget_btn2_rect()
{
    ButtonRect b = widget_btn1_rect();
    b.x += b.w + button_gap();
    return b;
}

static std::string strip_emote_tokens(const std::string& text)
{
    std::string out;
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\x01') {
            size_t close = text.find('\x02', i + 1);
            if (close != std::string::npos) {
                i = close;
                out += "[emote]";
                continue;
            }
        }
        out += text[i];
    }
    return out;
}

void widget_refresh_content_caches(bool force)
{
    if (!widget_mode)
        return;
    auto now = std::chrono::steady_clock::now();
    if (widget_type == "ticker") {
        if (force || now - widget_ticker_last_read >= std::chrono::seconds(2)) {
            widget_ticker_last_read = now;
            widget_ticker_lines.clear();
            fs::path hist = state_dir() /
                (widget_counter_source == "alerts" ? "alerts.history.tsv" : "comments.history.tsv");
            std::ifstream in(hist);
            std::vector<std::string> raw;
            std::string line;
            while (std::getline(in, line)) {
                if (!line.empty())
                    raw.push_back(line);
            }
            size_t start = raw.size() > 5 ? raw.size() - 5 : 0;
            for (size_t i = start; i < raw.size(); ++i) {
                auto fields = std::vector<std::string>{};
                size_t pos = 0;
                for (int f = 0; f < 6; ++f) {
                    size_t tab = raw[i].find('\t', pos);
                    fields.push_back(base64_decode(raw[i].substr(
                        pos, tab == std::string::npos ? std::string::npos : tab - pos)));
                    if (tab == std::string::npos)
                        break;
                    pos = tab + 1;
                }
                if (fields.size() >= 4) {
                    std::string text = strip_emote_tokens(fields[3]);
                    widget_ticker_lines.push_back(fields[2] + ": " + text);
                }
            }
            request_render();
        }
    } else if (widget_type == "goal" ||
               (widget_type == "counter" && widget_stat_source != "manual")) {
        if (force || now - widget_ticker_last_read >= std::chrono::seconds(1)) {
            widget_ticker_last_read = now;
            counters_loaded = false;
            load_counters();
            request_render();
        }
    } else if (widget_type == "clock") {
        if (force || now - widget_clock_last >= std::chrono::milliseconds(900)) {
            widget_clock_last = now;
            request_render();
        }
    }
}

static const StreamCounters& widget_counter_set()
{
    if (widget_counter_platform == "yt") return platform_counters[0];
    if (widget_counter_platform == "tw") return platform_counters[1];
    if (widget_counter_platform == "kk") return platform_counters[2];
    return counters;
}

static bool widget_uses_global_subs()
{
    if (!stats_yt_global_subs)
        return false;
    return widget_counter_platform == "all" || widget_counter_platform == "yt";
}

static double stat_source_value(const StreamCounters& c, const std::string& source)
{
    if (source == "gifts") return static_cast<double>(c.gifts);
    if (source == "raids") return static_cast<double>(c.raids);
    if (source == "superchat") return c.superchat_total;
    if (source == "superchat_count") return static_cast<double>(c.superchat_count);
    if (source == "comments") return static_cast<double>(c.comments);
    if (source == "likes") return static_cast<double>(c.likes);
    if (source == "views") return static_cast<double>(c.views);
    return static_cast<double>(c.subs);
}

static double goal_widget_value()
{
    if (widget_counter_source == "subs" && widget_uses_global_subs()) {
        return static_cast<double>(widget_counter_platform == "yt"
                                       ? platform_counters[0].global_subs
                                       : counters.global_subs);
    }
    return stat_source_value(widget_counter_set(), widget_counter_source);
}

static std::string stat_counter_text()
{
    const StreamCounters& c = widget_counter_set();
    if (widget_stat_source == "superchat") {
        char buf[96];
        std::snprintf(buf, sizeof(buf), "%s%.2f",
                      superchat_display_currency(c.superchat_currency).c_str(),
                      c.superchat_total);
        return buf;
    }
    if (widget_stat_source == "subs" && widget_uses_global_subs()) {
        long long value = widget_counter_platform == "yt"
                              ? platform_counters[0].global_subs
                              : counters.global_subs;
        return std::to_string(value);
    }
    return std::to_string(static_cast<long long>(
        std::llround(stat_source_value(c, widget_stat_source))));
}

static PangoLayout* make_widget_title_layout(cairo_t* cr, int font_size, int width)
{
    PangoLayout* layout = pango_cairo_create_layout(cr);
    PangoFontDescription* desc = pango_font_description_from_string(
        ("Sans " + std::to_string(std::max(8, font_size - 1))).c_str());
    pango_font_description_set_weight(desc, PANGO_WEIGHT_BOLD);
    pango_layout_set_font_description(layout, desc);
    pango_font_description_free(desc);
    if (width > 0) {
        pango_layout_set_width(layout, width * PANGO_SCALE);
        pango_layout_set_wrap(layout, PANGO_WRAP_WORD_CHAR);
        pango_layout_set_alignment(layout,
            widget_title_align == "center" ? PANGO_ALIGN_CENTER
            : widget_title_align == "right" ? PANGO_ALIGN_RIGHT : PANGO_ALIGN_LEFT);
    }
    pango_layout_set_text(layout, widget_title.c_str(), -1);
    return layout;
}

static void widget_title_size(cairo_t* cr, int font_size, int width, int& tw, int& th)
{
    PangoLayout* layout = make_widget_title_layout(cr, font_size, width);
    tw = 0;
    th = 0;
    pango_layout_get_pixel_size(layout, &tw, &th);
    g_object_unref(layout);
}

static int draw_widget_title(cairo_t* cr, int x, int y, int width, int font_size)
{
    PangoLayout* layout = make_widget_title_layout(cr, font_size, width);
    int tw = 0, th = 0;
    pango_layout_get_pixel_size(layout, &tw, &th);
    cairo_move_to(cr, x, y);
    outline_pango_layout(cr, layout, 1.35);
    cairo_set_source_rgba(cr, 0.82, 0.86, 0.95, 0.92);
    cairo_move_to(cr, x, y);
    pango_cairo_show_layout(cr, layout);
    g_object_unref(layout);
    return th;
}

static int draw_widget_styled_text(cairo_t* cr, const std::string& text, int x, int y,
                                   int width, int font_size, double scale,
                                   const std::string& align)
{
    PangoLayout* layout = pango_cairo_create_layout(cr);
    PangoFontDescription* desc = pango_font_description_from_string(
        (widget_font_family + " " + std::to_string(font_size)).c_str());
    pango_layout_set_font_description(layout, desc);
    pango_font_description_free(desc);
    pango_layout_set_width(layout, width * PANGO_SCALE);
    pango_layout_set_wrap(layout, PANGO_WRAP_WORD_CHAR);
    pango_layout_set_alignment(layout,
        align == "center" ? PANGO_ALIGN_CENTER
        : align == "right" ? PANGO_ALIGN_RIGHT : PANGO_ALIGN_LEFT);
    pango_layout_set_text(layout, text.c_str(), -1);
    int tw = 0, th = 0;
    pango_layout_get_pixel_size(layout, &tw, &th);
    if (widget_text_shadow) {
        double off = std::max(1.0, 1.5 * scale);
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.70);
        cairo_move_to(cr, x + off, y + off);
        pango_cairo_show_layout(cr, layout);
        cairo_move_to(cr, x - off * 0.5, y);
        pango_cairo_show_layout(cr, layout);
    }
    cairo_move_to(cr, x, y);
    outline_pango_layout(cr, layout, std::max(1.2, 1.4 * scale));
    cairo_set_source_rgba(cr, widget_text_r, widget_text_g, widget_text_b, 0.97);
    cairo_move_to(cr, x, y);
    pango_cairo_show_layout(cr, layout);
    g_object_unref(layout);
    return th;
}


// Draw a value/date/ticker line. When a title sits above or below the value,
// title_align controls both the title and the value line so they line up.
static int draw_widget_value_line(cairo_t* cr, const std::string& text, int x, int y,
                                  int width, const char* font, double r, double g,
                                  double b, double a, bool bold, bool use_title_align)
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
        if (use_title_align) {
            pango_layout_set_alignment(layout,
                widget_title_align == "center" ? PANGO_ALIGN_CENTER
                : widget_title_align == "right" ? PANGO_ALIGN_RIGHT : PANGO_ALIGN_LEFT);
        }
    }
    pango_layout_set_text(layout, text.c_str(), -1);
    cairo_move_to(cr, x, y);
    outline_pango_layout(cr, layout, 1.35);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_move_to(cr, x, y);
    pango_cairo_show_layout(cr, layout);
    int tw = 0, th = 0;
    pango_layout_get_pixel_size(layout, &tw, &th);
    g_object_unref(layout);
    return th;
}

static void draw_widget_image(cairo_t* cr, int x, int y, int w, int h, double opacity)
{
    AlertImage* img = get_alert_image(widget_image_path);
    if (!img || !img->surface || img->width <= 0 || img->height <= 0) {
        draw_plain_text(cr, widget_image_path.empty() ? "Image widget - set an image path in Studio"
                                                       : "Image not found",
                        x, y, w, "Sans 10", 0.85, 0.85, 0.88, 0.85);
        return;
    }
    double sx = static_cast<double>(w) / img->width;
    double sy = static_cast<double>(h) / img->height;
    double s = std::min(sx, sy);
    double dw = img->width * s;
    double dh = img->height * s;
    cairo_save(cr);
    cairo_rectangle(cr, x, y, w, h);
    cairo_clip(cr);
    cairo_translate(cr, x + (w - dw) / 2.0, y + (h - dh) / 2.0);
    cairo_scale(cr, dw / img->width, dh / img->height);
    cairo_set_source_surface(cr, img->surface, 0, 0);
    cairo_paint_with_alpha(cr, opacity);
    cairo_restore(cr);
}

static std::string inline_title_wrap(const std::string& value)
{
    std::string title = trim_copy(widget_title);
    if (title.empty())
        return value;
    if (widget_title_pos == "before") {
        if (title.back() != ':')
            title += ":";
        return title + " " + value;
    }
    if (widget_title_pos == "after")
        return value + " " + title;
    return value;
}

// Before/After titles share the value line. Shrink the combined line to fit
// the widget width on one line instead of wrapping the title and clipping the
// value underneath it.
static int draw_inline_fit_line(cairo_t* cr, const std::string& text, int x, int y,
                                int width, int start_px, double r, double g, double b,
                                double a, bool bold)
{
    int px = std::max(8, start_px);
    int natural = 0;
    int th = 0;
    PangoLayout* layout = nullptr;
    for (;;) {
        if (layout)
            g_object_unref(layout);
        layout = pango_cairo_create_layout(cr);
        PangoFontDescription* desc = pango_font_description_from_string(
            (std::string("Sans ") + (bold ? "Bold " : "") + std::to_string(px)).c_str());
        pango_layout_set_font_description(layout, desc);
        pango_font_description_free(desc);
        pango_layout_set_text(layout, text.c_str(), -1);
        pango_layout_get_pixel_size(layout, &natural, &th);
        if (natural <= width || px <= 9)
            break;
        int next = static_cast<int>(std::floor(
            px * static_cast<double>(std::max(1, width)) / std::max(1, natural)));
        px = std::max(9, std::min(px - 1, next));
    }
    if (natural > width) {
        pango_layout_set_width(layout, width * PANGO_SCALE);
        pango_layout_set_ellipsize(layout, PANGO_ELLIPSIZE_END);
        pango_layout_set_text(layout, text.c_str(), -1);
    }
    cairo_move_to(cr, x, y);
    outline_pango_layout(cr, layout, 1.35);
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_move_to(cr, x, y);
    pango_cairo_show_layout(cr, layout);
    int tw = 0;
    pango_layout_get_pixel_size(layout, &tw, &th);
    g_object_unref(layout);
    return th;
}

void render_widget_content(cairo_t* cr, int pad, int top, int content_w, int bottom,
                           int font_size, double scale)
{
    const bool has_title = widget_show_title && !trim_copy(widget_title).empty();
    const std::string& pos = widget_title_pos;
    const bool inline_title = has_title && (pos == "before" || pos == "after");
    const bool align_to_title = has_title && !inline_title;
    const int gap = std::max(3, static_cast<int>(std::lround(5.0 * scale)));
    int x = pad;
    int y = top;
    int w = content_w;
    int content_bottom = bottom;
    int below_title_y = -1;

    // Above/below titles keep the compact muted header style. Before/after
    // titles are merged into the value/text line with matching font and size.
    if (has_title && !inline_title) {
        if (pos == "above") {
            int tw = 0, th = 0;
            widget_title_size(cr, font_size, content_w, tw, th);
            draw_widget_title(cr, pad, top, content_w, font_size);
            y += th + gap;
        } else { // below
            int tw = 0, th = 0;
            widget_title_size(cr, font_size, content_w, tw, th);
            below_title_y = bottom - th;
            content_bottom = bottom - th - gap;
        }
    }

    if (widget_type == "video") {
        pip_draw_frame(cr, x, y, w, std::max(10, content_bottom - y),
                       widget_pip_opacity, widget_pip_fit);
    } else if (widget_type == "image") {
        int img_y = y;
        if (inline_title) {
            int label_px = std::max(12, static_cast<int>(std::lround(font_size * 1.7)));
            char lfont[32];
            std::snprintf(lfont, sizeof(lfont), "Sans %d", label_px);
            std::string label = trim_copy(widget_title);
            if (pos == "before" && !label.empty() && label.back() != ':')
                label += ":";
            img_y += draw_plain_text(cr, label, x, img_y, w, lfont,
                                     0.98, 0.98, 1.0, 0.98, true) + gap;
        }
        draw_widget_image(cr, x, img_y, w, std::max(10, content_bottom - img_y), 1.0);
    } else if (widget_type == "clock") {
        auto now = std::time(nullptr);
        char time_buf[32], date_buf[64];
        std::strftime(time_buf, sizeof(time_buf), "%H:%M:%S", std::localtime(&now));
        std::strftime(date_buf, sizeof(date_buf), "%a, %d %b", std::localtime(&now));
        std::string time_text = inline_title ? inline_title_wrap(time_buf) : std::string(time_buf);
        int value_px = std::min(std::max(12, static_cast<int>(std::lround(font_size * 2.2))),
                                std::max(12, w / 3));
        if (inline_title) {
            y += draw_inline_fit_line(cr, time_text, x, y, w, value_px,
                                      0.98, 0.98, 1.0, 0.98, true);
        } else {
            char vfont[32];
            std::snprintf(vfont, sizeof(vfont), "Sans %d", value_px);
            y += draw_widget_value_line(cr, time_text, x, y, w, vfont,
                                        0.98, 0.98, 1.0, 0.98, true, align_to_title);
        }
        char dfont[32];
        std::snprintf(dfont, sizeof(dfont), "Sans %d", std::max(8, font_size - 2));
        if (y < content_bottom)
            draw_widget_value_line(cr, date_buf, x, y, w, dfont,
                                   0.82, 0.86, 0.95, 0.90, false, align_to_title);
    } else if (widget_type == "ticker") {
        if (widget_ticker_lines.empty()) {
            draw_widget_value_line(cr, "Waiting for chat activity...", x, y, w,
                                   "Sans 10", 0.82, 0.84, 0.90, 0.85, false, align_to_title);
        } else {
            char tfont[32];
            std::snprintf(tfont, sizeof(tfont), "Sans %d", std::max(8, font_size - 1));
            bool first = true;
            for (const auto& raw_line : widget_ticker_lines) {
                std::string line = (inline_title && first) ? inline_title_wrap(raw_line) : raw_line;
                first = false;
                int h = draw_widget_value_line(cr, line, x, y, w, tfont,
                                               0.93, 0.93, 0.96, 0.92, false, align_to_title);
                y += h + std::max(2, static_cast<int>(std::lround(3.0 * scale)));
                if (y > content_bottom)
                    break;
            }
        }
    } else if (widget_type == "text") {
        std::string text = inline_title ? inline_title_wrap(widget_text) : widget_text;
        const std::string& text_align =
            (has_title && !inline_title) ? widget_title_align : widget_text_align;
        draw_widget_styled_text(cr, text, x, y, w, font_size, scale, text_align);
    } else if (widget_type == "goal") {
        double value = goal_widget_value();
        double fraction = widget_goal > 0.0 ? std::clamp(value / widget_goal, 0.0, 1.0) : 0.0;
        char value_buf[96];
        if (widget_counter_source == "superchat") {
            std::string cur = superchat_display_currency(widget_counter_set().superchat_currency);
            std::snprintf(value_buf, sizeof(value_buf), "%s%.2f / %s%.0f",
                          cur.c_str(), value, cur.c_str(), widget_goal);
        } else
            std::snprintf(value_buf, sizeof(value_buf), "%.0f / %.0f", value, widget_goal);
        std::string value_text = inline_title ? inline_title_wrap(value_buf) : std::string(value_buf);
        int value_px = std::max(12, static_cast<int>(std::lround(font_size * 1.5)));
        if (inline_title) {
            y += draw_inline_fit_line(cr, value_text, x, y, w, value_px,
                                      0.98, 0.98, 1.0, 0.98, true);
        } else {
            char vfont[32];
            std::snprintf(vfont, sizeof(vfont), "Sans %d", value_px);
            y += draw_widget_value_line(cr, value_text, x, y, w, vfont,
                                        0.98, 0.98, 1.0, 0.98, true, align_to_title);
        }
        y += std::max(5, static_cast<int>(std::lround(6.0 * scale)));
        int bar_h = std::max(5, static_cast<int>(std::lround(8.0 * scale)));
        if (y + bar_h <= content_bottom) {
            rounded_rect(cr, x, y, w, bar_h, bar_h / 2.0);
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.14);
            cairo_fill(cr);
            double fill_w = w * fraction;
            if (fill_w > 0.5) {
                rounded_rect(cr, x, y, std::max(static_cast<double>(bar_h), fill_w), bar_h,
                             bar_h / 2.0);
                cairo_set_source_rgba(cr, 0.55, 0.78, 1.0, 0.90);
                cairo_fill(cr);
            }
        }
    } else {
        std::string value;
        if (widget_type == "stopwatch")
            value = format_stopwatch(widget_stopwatch_total());
        else if (widget_type == "countdown")
            value = format_stopwatch(widget_countdown_total());
        else if (widget_type == "counter" && widget_stat_source != "manual")
            value = stat_counter_text();
        else
            value = std::to_string(widget_count);
        if (inline_title)
            value = inline_title_wrap(value);
        int value_px = std::max(12, static_cast<int>(std::lround(font_size * 1.7)));
        if (inline_title) {
            draw_inline_fit_line(cr, value, x, y, w, value_px,
                                 0.98, 0.98, 1.0, 0.98, true);
        } else {
            char vfont[32];
            std::snprintf(vfont, sizeof(vfont), "Sans %d", value_px);
            draw_widget_value_line(cr, value, x, y, w, vfont,
                                   0.98, 0.98, 1.0, 0.98, true, align_to_title);
        }
    }

    if (has_title && below_title_y >= 0)
        draw_widget_title(cr, pad, below_title_y, content_w, font_size);
}
