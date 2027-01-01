// Copyright (c) 2026 Muhammad Rashid K
#include "overlay.hpp"

std::string trim_copy(const std::string& input)
{
    size_t a = input.find_first_not_of(" \t\r\n");
    if (a == std::string::npos)
        return "";
    size_t b = input.find_last_not_of(" \t\r\n");
    return input.substr(a, b - a + 1);
}

std::string fmt_num_plain(double v)
{
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.2f", v);
    return buf;
}

std::string read_text_file(const fs::path& path)
{
    std::ifstream in(path);
    if (!in)
        return "";
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

const char* mode_tag()
{
    if (alerts_mode)
        return "alerts";
    if (stats_mode)
        return "stats";
    if (media_mode)
        return "media";
    if (widget_mode)
        return "widget";
    return "overlay";
}

std::string geometry_filename()
{
    if (alerts_mode)
        return "alerts-geometry.conf";
    if (stats_mode)
        return "stats-geometry.conf";
    if (media_mode)
        return "media-geometry.conf";
    if (widget_mode)
        return "widget-" + widget_id + "-geometry.conf";
    return "geometry.conf";
}

int min_geom_w()
{
    if (alerts_mode)
        return 260;
    if (stats_mode)
        return 240;
    if (media_mode)
        return 80;
    if (widget_mode)
        return 120;
    return 220;
}

int min_geom_h()
{
    if (alerts_mode)
        return 100;
    if (stats_mode)
        return std::max(120, stats_min_height());
    if (media_mode)
        return 80;
    if (widget_mode)
        return 60;
    return 140;
}

fs::path home_dir()
{
    const char* home = std::getenv("HOME");
    if (home && *home)
        return fs::path(home);
#ifdef _WIN32
    const char* profile = std::getenv("USERPROFILE");
    if (profile && *profile)
        return fs::path(profile);
    const char* drive = std::getenv("HOMEDRIVE");
    const char* path = std::getenv("HOMEPATH");
    if (drive && path && *drive && *path)
        return fs::path(std::string(drive) + path);
#endif
    std::error_code ec;
    fs::path tmp = fs::temp_directory_path(ec);
    if (!ec)
        return tmp;
    return fs::path(".");
}

fs::path config_dir()
{
    const char* xdg = std::getenv("XDG_CONFIG_HOME");
    fs::path base = (xdg && *xdg) ? fs::path(xdg) : home_dir() / ".config";
    return base / "live-chat-overlay";
}

fs::path config_file() { return config_dir() / "config.conf"; }
fs::path widgets_file() { return config_dir() / "widgets.conf"; }

fs::path state_dir()
{
    const char* xdg = std::getenv("XDG_STATE_HOME");
    fs::path base = (xdg && *xdg) ? fs::path(xdg) : home_dir() / ".local" / "state";
    return base / "live-chat-overlay";
}

fs::path cache_dir()
{
    const char* xdg = std::getenv("XDG_CACHE_HOME");
    fs::path base = (xdg && *xdg) ? fs::path(xdg) : home_dir() / ".cache";
    return base / "live-chat-overlay";
}

fs::path counters_file() { return state_dir() / "counters.conf"; }
fs::path session_file() { return state_dir() / "session.conf"; }
fs::path sessions_archive_file() { return state_dir() / "sessions.tsv"; }
fs::path widget_state_file() { return state_dir() / ("widget-" + widget_id + ".conf"); }

// Small live-state file Studio reads to mark toggle buttons active (white):
// hidden/edit per surface, plus widget privacy/paused/loop and our pid so
// Studio can ignore the file once this process is gone.
void write_overlay_state_file()
{
    std::string slug = widget_mode ? ("widget-" + widget_id)
                       : alerts_mode ? "alerts"
                       : stats_mode ? "stats"
                       : media_mode ? "media"
                                    : "chat";
    std::error_code ec;
    fs::create_directories(state_dir(), ec);
    fs::path tmp = state_dir() / ("overlay-" + slug + ".state.tmp");
    {
        std::ofstream out(tmp);
        if (!out)
            return;
#ifdef _WIN32
        unsigned long pid = GetCurrentProcessId();
#else
        long pid = static_cast<long>(::getpid());
#endif
        out << "pid=" << pid << "\n"
            << "hidden=" << (hidden ? "true" : "false") << "\n"
            << "edit=" << (edit_toggled ? "true" : "false") << "\n"
            << "privacy=" << (widget_mode && widget_privacy ? "true" : "false") << "\n"
            << "paused=" << (widget_mode && widget_pip_paused ? "true" : "false") << "\n"
            << "loop=" << (widget_mode && widget_pip_loop ? "true" : "false") << "\n";
    }
    fs::rename(tmp, state_dir() / ("overlay-" + slug + ".state"), ec);
}

std::vector<std::string> list_widget_ids()
{
    std::vector<std::string> ids;
    std::ifstream in(widgets_file());
    std::string line;
    while (std::getline(in, line)) {
        auto eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        if (trim_copy(line.substr(0, eq)) != "widgets")
            continue;
        std::string value = line.substr(eq + 1);
        size_t pos = 0;
        while (pos <= value.size()) {
            size_t comma = value.find(',', pos);
            std::string id = trim_copy(value.substr(
                pos, comma == std::string::npos ? std::string::npos : comma - pos));
            if (!id.empty() && std::find(ids.begin(), ids.end(), id) == ids.end())
                ids.push_back(id);
            if (comma == std::string::npos)
                break;
            pos = comma + 1;
        }
    }
    return ids;
}

bool load_geometry()
{
    std::ifstream in(config_dir() / geometry_filename());
    if (!in)
        return false;
    std::string line;
    while (std::getline(in, line)) {
        auto eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        std::string key = trim_copy(line.substr(0, eq));
        std::string val = trim_copy(line.substr(eq + 1));
        try {
            int n = std::stoi(val);
            if (key == "x") geom.x = n;
            else if (key == "y") geom.y = n;
            else if (key == "w") geom.w = n;
            else if (key == "h") geom.h = n;
        } catch (...) {
        }
    }
    geom.w = std::max(geom.w, min_geom_w());
    geom.h = std::max(geom.h, min_geom_h());
    geom.x = std::max(geom.x, 0);
    geom.y = std::max(geom.y, 0);
    return true;
}

void save_geometry()
{
    std::error_code ec;
    fs::create_directories(config_dir(), ec);
    std::string out;
    out += "x=" + std::to_string(geom.x) + "\n";
    out += "y=" + std::to_string(geom.y) + "\n";
    out += "w=" + std::to_string(geom.w) + "\n";
    out += "h=" + std::to_string(geom.h) + "\n";
    fs::path tmp = config_dir() / (geometry_filename() + ".tmp");
    {
        std::ofstream f(tmp);
        f << out;
    }
    fs::rename(tmp, config_dir() / geometry_filename(), ec);
}

static void default_geometry()
{
    if (alerts_mode) {
        geom.w = 500;
        geom.h = 300;
        geom.x = std::max(24, (output_w - geom.w) / 2);
        geom.y = 90;
    } else if (stats_mode) {
        geom.w = 460;
        geom.h = std::max(240, stats_min_height());
        geom.x = std::max(24, output_w - geom.w - 24);
        geom.y = 90;
    } else if (media_mode) {
        geom.w = 400;
        geom.h = 300;
        geom.x = std::max(24, output_w - geom.w - 24);
        geom.y = std::max(24, output_h - geom.h - 60);
    } else if (widget_mode) {
        if (widget_type == "video") {
            geom.w = 420;
            geom.h = 260;
        } else {
            geom.w = 260;
            geom.h = 110;
        }
        auto ids = list_widget_ids();
        int idx = 0;
        for (size_t i = 0; i < ids.size(); ++i) {
            if (ids[i] == widget_id) {
                idx = static_cast<int>(i);
                break;
            }
        }
        if (widget_type == "video") {
            geom.x = std::max(24, output_w - geom.w - 40);
            geom.y = std::max(24, output_h - geom.h - 60);
        } else {
            geom.x = 80 + (idx % 3) * 280;
            geom.y = 120 + (idx / 3) * 140;
        }
    } else {
        geom.w = 420;
        geom.h = 560;
        geom.x = std::max(24, output_w - geom.w - 24);
        geom.y = 80;
    }
    geom.x = std::clamp(geom.x, 0, std::max(0, output_w - 60));
    geom.y = std::clamp(geom.y, 0, std::max(0, output_h - 40));
    geom.w = std::clamp(geom.w, min_geom_w(), std::max(min_geom_w(), output_w - geom.x));
    geom.h = std::clamp(geom.h, min_geom_h(), std::max(min_geom_h(), output_h - geom.y));
}

void reset_geometry()
{
    std::error_code ec;
    fs::remove(config_dir() / geometry_filename(), ec);
    default_geometry();
    save_geometry();
#ifndef _WIN32
    if (layer_surface) {
        zwlr_layer_surface_v1_set_size(layer_surface, geom.w, geom.h);
        zwlr_layer_surface_v1_set_margin(layer_surface, geom.y, 0, 0, geom.x);
    }
#endif
#ifdef _WIN32
    win32_apply_geometry();
#else
    x11_apply_geometry();
#endif
    std::fprintf(stderr, "[%s] geometry reset to %d,%d %dx%d\n", mode_tag(),
                 geom.x, geom.y, geom.w, geom.h);
    request_render();
}

void apply_geometry_defaults()
{
    default_geometry();
    if (load_geometry()) {
        geom.x = std::clamp(geom.x, 0, std::max(0, output_w - 60));
        geom.y = std::clamp(geom.y, 0, std::max(0, output_h - 40));
        geom.w = std::clamp(geom.w, min_geom_w(), std::max(min_geom_w(), output_w - geom.x));
        geom.h = std::clamp(geom.h, min_geom_h(), std::max(min_geom_h(), output_h - geom.y));
    }
    save_geometry();
}

ResizeCorner detect_resize_corner(const Geometry& start, double local_x, double local_y)
{
    bool left = local_x < start.w * 0.5;
    bool top = local_y < start.h * 0.5;
    if (top && left)
        return ResizeCorner::TopLeft;
    if (top)
        return ResizeCorner::TopRight;
    if (left)
        return ResizeCorner::BottomLeft;
    return ResizeCorner::BottomRight;
}

void compute_resize_geometry(const Geometry& start, ResizeCorner corner, double dx, double dy,
                             double aspect, Geometry& out)
{
    bool left = corner == ResizeCorner::TopLeft || corner == ResizeCorner::BottomLeft;
    bool top = corner == ResizeCorner::TopLeft || corner == ResizeCorner::TopRight;
    double anchor_x = left ? start.x + start.w : start.x;
    double anchor_y = top ? start.y + start.h : start.y;
    double avail_x = std::max(1.0, left ? anchor_x : (output_w - anchor_x));
    double avail_y = std::max(1.0, top ? anchor_y : (output_h - anchor_y));
    double minw = static_cast<double>(min_geom_w());
    double minh = static_cast<double>(min_geom_h());
    int iw = start.w;
    int ih = start.h;
    if (aspect > 0.01) {
        double dirx = left ? -1.0 : 1.0;
        double diry = top ? -1.0 : 1.0;
        double start_corner_x = left ? start.x : start.x + start.w;
        double start_corner_y = top ? start.y : start.y + start.h;
        double vx = start_corner_x + dx - anchor_x;
        double vy = start_corner_y + dy - anchor_y;
        double denom = 1.0 + 1.0 / (aspect * aspect);
        double w = (vx * dirx + (vy * diry) / aspect) / denom;
        double min_w = std::max(minw, minh * aspect);
        double max_w = std::min(avail_x, avail_y * aspect);
        if (max_w < min_w)
            max_w = min_w;
        w = std::clamp(w, min_w, max_w);
        iw = std::max(1, static_cast<int>(std::lround(w)));
        ih = std::max(1, static_cast<int>(std::lround(iw / aspect)));
        if (iw > avail_x) {
            iw = std::max(1, static_cast<int>(std::floor(avail_x)));
            ih = std::max(1, static_cast<int>(std::lround(iw / aspect)));
        }
        if (ih > avail_y) {
            ih = std::max(1, static_cast<int>(std::floor(avail_y)));
            iw = std::max(1, static_cast<int>(std::lround(ih * aspect)));
        }
    } else {
        double raw_w = static_cast<double>(start.w) + (left ? -dx : dx);
        double raw_h = static_cast<double>(start.h) + (top ? -dy : dy);
        int max_w = std::max(static_cast<int>(minw), static_cast<int>(std::floor(avail_x)));
        int max_h = std::max(static_cast<int>(minh), static_cast<int>(std::floor(avail_y)));
        iw = std::clamp(static_cast<int>(std::lround(raw_w)), static_cast<int>(minw), max_w);
        ih = std::clamp(static_cast<int>(std::lround(raw_h)), static_cast<int>(minh), max_h);
    }
    out.w = std::max(1, iw);
    out.h = std::max(1, ih);
    out.x = static_cast<int>(std::lround(left ? anchor_x - out.w : anchor_x));
    out.y = static_cast<int>(std::lround(top ? anchor_y - out.h : anchor_y));
    out.x = std::clamp(out.x, 0, std::max(0, output_w - 20));
    out.y = std::clamp(out.y, 0, std::max(0, output_h - 20));
}

void apply_geometry_to_backend()
{
#ifdef _WIN32
    win32_apply_geometry();
#else
    if (x11_backend) {
        x11_apply_geometry();
    } else if (layer_surface) {
        zwlr_layer_surface_v1_set_size(layer_surface, geom.w, geom.h);
        zwlr_layer_surface_v1_set_margin(layer_surface, geom.y, 0, 0, geom.x);
    }
#endif
}

void apply_widget_aspect_ratio(double aspect)
{
    if (!widget_mode || aspect <= 0.01)
        return;
    double minw = static_cast<double>(min_geom_w());
    double minh = static_cast<double>(min_geom_h());
    double w = static_cast<double>(geom.w);
    double h = w / aspect;
    if (h < minh) {
        h = minh;
        w = h * aspect;
    }
    if (w < minw) {
        w = minw;
        h = w / aspect;
    }
    double maxw = std::max(minw, static_cast<double>(output_w - geom.x));
    double maxh = std::max(minh, static_cast<double>(output_h - geom.y));
    if (w > maxw) {
        w = maxw;
        h = w / aspect;
    }
    if (h > maxh) {
        h = maxh;
        w = h * aspect;
    }
    int nw = std::max(static_cast<int>(minw), static_cast<int>(std::lround(w)));
    int nh = std::max(static_cast<int>(minh), static_cast<int>(std::lround(h)));
    if (nw > output_w - geom.x)
        nw = std::max(static_cast<int>(minw), output_w - geom.x);
    if (nh > output_h - geom.y)
        nh = std::max(static_cast<int>(minh), output_h - geom.y);
    if (nw == geom.w && nh == geom.h)
        return;
    geom.w = nw;
    geom.h = nh;
    apply_geometry_to_backend();
    save_geometry();
    request_render();
}

void ensure_config_exists()
{
    fs::path path = config_file();
    if (fs::exists(path))
        return;
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    std::string out =
        "setup_complete=false\n"
        "youtube_enabled=false\n"
        "twitch_enabled=false\n"
        "kick_enabled=false\n"
        "overlay_chat_enabled=false\n"
        "overlay_alerts_enabled=false\n"
        "overlay_stats_enabled=false\n"
        "overlay_widgets_enabled=false\n"
        "youtube_url=\n"
        "twitch_url=\n"
        "kick_url=\n"
        "font_size=13\n"
        "scale=1.0\n"
        "background_opacity=0.0\n"
        "alerts_font_size=13\n"
        "alerts_scale=1.0\n"
        "alerts_background_opacity=0.0\n"
        "alert_duration=8.0\n"
        "alerts_youtube_color=#ffd15c\n"
        "alerts_twitch_color=#cc9eff\n"
        "alerts_kick_color=#53fc18\n"
        "alert_show_superchat=true\n"
        "alert_show_memberships=true\n"
        "alert_show_subs=true\n"
        "alert_show_gifts=true\n"
        "alert_show_raids=true\n"
        "alert_show_bits=true\n"
        "alert_show_announcements=true\n"
        "alert_image_superchat=\n"
        "alert_image_sub=\n"
        "alert_image_gift=\n"
        "alert_image_raid=\n"
        "alert_image_bits=\n"
        "alert_sound_enabled=false\n"
        "alert_sound_file=\n"
        "alert_sound_superchat=\n"
        "alert_sound_sub=\n"
        "alert_sound_gift=\n"
        "alert_sound_raid=\n"
        "alert_sound_bits=\n"
        "alert_tts_enabled=false\n"
        "alert_tts_template={platform} {badge} {author}: {text}\n"
        "stats_font_size=13\n"
        "stats_scale=1.0\n"
        "stats_background_opacity=0.36\n"
        "stats_counter_scope=all\n"
        "stats_yt_global_subs=false\n"
        "superchat_currency=\n"
        "stats_show_comments=true\n"
        "stats_show_subs=true\n"
        "stats_show_gifts=true\n"
        "stats_show_raids=true\n"
        "stats_show_superchat=true\n"
        "stats_show_likes=true\n"
        "stats_show_views=true\n"
        "stats_comments_goal=0\n"
        "stats_sub_goal=0\n"
        "stats_gift_goal=0\n"
        "stats_raid_goal=0\n"
        "stats_superchat_goal=0\n"
        "stats_likes_goal=0\n"
        "stats_views_goal=0\n"
        "media_path=\n"
        "media_fit=contain\n"
        "media_opacity=1.0\n"
        "media_radius=0\n"
        "media_text=\n"
        "media_text_size=28\n"
        "media_text_color=#ffffff\n"
        "media_text_pos=bottom\n"
        "output_name=\n";
    std::ofstream f(path);
    f << out;
}

bool parse_bool_value(const std::string& value, bool fallback)
{
    std::string v = value;
    std::transform(v.begin(), v.end(), v.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (v == "1" || v == "true" || v == "yes" || v == "on")
        return true;
    if (v == "0" || v == "false" || v == "no" || v == "off")
        return false;
    return fallback;
}

bool parse_hex_color_value(const std::string& value, double& r, double& g, double& b)
{
    std::string v = trim_copy(value);
    if (!v.empty() && v[0] == '#')
        v.erase(0, 1);
    if (v.size() != 6)
        return false;
    try {
        unsigned long n = std::stoul(v, nullptr, 16);
        r = static_cast<double>((n >> 16) & 0xff) / 255.0;
        g = static_cast<double>((n >> 8) & 0xff) / 255.0;
        b = static_cast<double>(n & 0xff) / 255.0;
        return true;
    } catch (...) {
        return false;
    }
}

void apply_style_from_config()
{
    overlay_cfg = OverlayConfig{};
    overlay_cfg.font_size = std::clamp(stats_font_size, 8.0, 64.0);
    overlay_cfg.scale = std::clamp(stats_scale, 0.5, 3.0);
    overlay_cfg.background_opacity = std::clamp(stats_background_opacity, 0.0, 1.0);
    if (alerts_mode) {
        overlay_cfg.font_size = std::clamp(alerts_font_size, 8.0, 64.0);
        overlay_cfg.scale = std::clamp(alerts_scale, 0.5, 3.0);
        overlay_cfg.background_opacity = std::clamp(alerts_background_opacity, 0.0, 1.0);
    } else if (stats_mode) {
        // already loaded above
    } else if (widget_mode) {
        overlay_cfg.font_size = std::clamp(widget_font_size, 8.0, 64.0);
        overlay_cfg.scale = std::clamp(widget_scale, 0.5, 3.0);
        overlay_cfg.background_opacity = std::clamp(widget_opacity, 0.0, 1.0);
    } else {
        overlay_cfg.font_size = std::clamp(chat_font_size, 8.0, 64.0);
        overlay_cfg.scale = std::clamp(chat_scale, 0.5, 3.0);
        overlay_cfg.background_opacity = std::clamp(chat_background_opacity, 0.0, 1.0);
    }
}

void load_overlay_config()
{
    auto kv = std::map<std::string, std::string>{};
    {
        std::ifstream in(config_file());
        std::string line;
        while (std::getline(in, line)) {
            auto eq = line.find('=');
            if (eq == std::string::npos)
                continue;
            kv[trim_copy(line.substr(0, eq))] = trim_copy(line.substr(eq + 1));
        }
    }
    auto get_str = [&](const std::string& key, const std::string& fallback) {
        auto it = kv.find(key);
        return it == kv.end() ? fallback : it->second;
    };
    auto get_dbl = [&](const std::string& key, double fallback) {
        auto it = kv.find(key);
        if (it == kv.end())
            return fallback;
        try { return std::stod(it->second); } catch (...) { return fallback; }
    };
    auto get_bool = [&](const std::string& key, bool fallback) {
        auto it = kv.find(key);
        return it == kv.end() ? fallback : parse_bool_value(it->second, fallback);
    };

    youtube_url = get_str("youtube_url", "");
    twitch_url = get_str("twitch_url", "");
    kick_url = get_str("kick_url", "");
    // Old configs without *_enabled connect whenever a URL is present; new
    // configs write explicit false defaults so services are opt-in.
    youtube_enabled = get_bool("youtube_enabled", !trim_copy(youtube_url).empty());
    twitch_enabled = get_bool("twitch_enabled", !trim_copy(twitch_url).empty());
    kick_enabled = get_bool("kick_enabled", !trim_copy(kick_url).empty());
    double chat_font = std::clamp(get_dbl("font_size", 13.0), 8.0, 64.0);
    double chat_scale = std::clamp(get_dbl("scale", 1.0), 0.5, 3.0);
    double chat_opacity = std::clamp(get_dbl("background_opacity", 0.0), 0.0, 1.0);
    // Chat style is stored in overlay_cfg for chat mode in apply_style_from_config.
    alerts_font_size = std::clamp(get_dbl("alerts_font_size", chat_font), 8.0, 64.0);
    alerts_scale = std::clamp(get_dbl("alerts_scale", chat_scale), 0.5, 3.0);
    alerts_background_opacity =
        std::clamp(get_dbl("alerts_background_opacity", 0.0), 0.0, 1.0);
    alert_duration_config = std::clamp(get_dbl("alert_duration", 8.0), 1.0, 300.0);
    alert_duration_seconds = alert_duration_config;

    double r, g, b;
    if (parse_hex_color_value(get_str("alerts_youtube_color", "#ffd15c"), r, g, b)) {
        alert_youtube_r = r; alert_youtube_g = g; alert_youtube_b = b;
    }
    if (parse_hex_color_value(get_str("alerts_twitch_color", "#cc9eff"), r, g, b)) {
        alert_twitch_r = r; alert_twitch_g = g; alert_twitch_b = b;
    }
    if (parse_hex_color_value(get_str("alerts_kick_color", "#53fc18"), r, g, b)) {
        alert_kick_r = r; alert_kick_g = g; alert_kick_b = b;
    }
    alert_show_superchat = get_bool("alert_show_superchat", true);
    alert_show_memberships = get_bool("alert_show_memberships", true);
    alert_show_subs = get_bool("alert_show_subs", true);
    alert_show_gifts = get_bool("alert_show_gifts", true);
    alert_show_raids = get_bool("alert_show_raids", true);
    alert_show_bits = get_bool("alert_show_bits", true);
    alert_show_announcements = get_bool("alert_show_announcements", true);
    alert_image_superchat = get_str("alert_image_superchat", "");
    alert_image_sub = get_str("alert_image_sub", "");
    alert_image_gift = get_str("alert_image_gift", "");
    alert_image_raid = get_str("alert_image_raid", "");
    alert_image_bits = get_str("alert_image_bits", "");
    alert_sound_enabled = get_bool("alert_sound_enabled", false);
    alert_sound_file = get_str("alert_sound_file", "");
    alert_sound_superchat = get_str("alert_sound_superchat", "");
    alert_sound_sub = get_str("alert_sound_sub", "");
    alert_sound_gift = get_str("alert_sound_gift", "");
    alert_sound_raid = get_str("alert_sound_raid", "");
    alert_sound_bits = get_str("alert_sound_bits", "");
    alert_tts_enabled = get_bool("alert_tts_enabled", false);
    alert_tts_template = get_str("alert_tts_template", "{platform} {badge} {author}: {text}");

    stats_font_size = std::clamp(get_dbl("stats_font_size", chat_font), 8.0, 64.0);
    stats_scale = std::clamp(get_dbl("stats_scale", chat_scale), 0.5, 3.0);
    stats_background_opacity =
        std::clamp(get_dbl("stats_background_opacity", 0.36), 0.0, 1.0);
    stats_counter_scope = get_str("stats_counter_scope", "all");
    if (stats_counter_scope != "all" && stats_counter_scope != "session" &&
        stats_counter_scope != "both")
        stats_counter_scope = "all";
    stats_yt_global_subs = get_bool("stats_yt_global_subs", false);
    superchat_currency_config = trim_copy(get_str("superchat_currency", ""));
    stats_show_comments = get_bool("stats_show_comments", true);
    stats_show_subs = get_bool("stats_show_subs", true);
    stats_show_gifts = get_bool("stats_show_gifts", true);
    stats_show_raids = get_bool("stats_show_raids", true);
    stats_show_superchat = get_bool("stats_show_superchat", true);
    stats_show_likes = get_bool("stats_show_likes", true);
    stats_show_views = get_bool("stats_show_views", true);
    stats_comments_goal = std::max(0.0, get_dbl("stats_comments_goal", 0.0));
    stats_sub_goal = std::max(0.0, get_dbl("stats_sub_goal", 0.0));
    stats_gift_goal = std::max(0.0, get_dbl("stats_gift_goal", 0.0));
    stats_raid_goal = std::max(0.0, get_dbl("stats_raid_goal", 0.0));
    stats_superchat_goal = std::max(0.0, get_dbl("stats_superchat_goal", 0.0));
    stats_likes_goal = std::max(0.0, get_dbl("stats_likes_goal", 0.0));
    stats_views_goal = std::max(0.0, get_dbl("stats_views_goal", 0.0));

    // Per-platform counter settings. Missing keys inherit the legacy aggregate
    // values above so existing configs keep working.
    auto load_platform_stats = [&](int idx, const std::string& p) {
        PlatformStatsConfig pc;
        pc.show_subs = get_bool("stats_" + p + "_show_subs", stats_show_subs);
        pc.show_gifts = get_bool("stats_" + p + "_show_gifts", stats_show_gifts);
        pc.show_raids = get_bool("stats_" + p + "_show_raids", stats_show_raids);
        pc.show_superchat = get_bool("stats_" + p + "_show_superchat", stats_show_superchat);
        pc.show_likes = get_bool("stats_" + p + "_show_likes", stats_show_likes);
        pc.show_views = get_bool("stats_" + p + "_show_views", stats_show_views);
        pc.show_comments = get_bool("stats_" + p + "_show_comments", stats_show_comments);
        pc.sub_goal = std::max(0.0, get_dbl("stats_" + p + "_sub_goal", stats_sub_goal));
        pc.gift_goal = std::max(0.0, get_dbl("stats_" + p + "_gift_goal", stats_gift_goal));
        pc.raid_goal = std::max(0.0, get_dbl("stats_" + p + "_raid_goal", stats_raid_goal));
        pc.superchat_goal = std::max(0.0, get_dbl("stats_" + p + "_superchat_goal", stats_superchat_goal));
        pc.likes_goal = std::max(0.0, get_dbl("stats_" + p + "_likes_goal", stats_likes_goal));
        pc.views_goal = std::max(0.0, get_dbl("stats_" + p + "_views_goal", stats_views_goal));
        pc.comments_goal = std::max(0.0, get_dbl("stats_" + p + "_comments_goal", stats_comments_goal));
        platform_stats_cfg[idx] = pc;
    };
    load_platform_stats(0, "yt");
    load_platform_stats(1, "tw");
    load_platform_stats(2, "kk");

    media_spec = get_str("media_path", "");
    media_fit = get_str("media_fit", "contain");
    if (media_fit != "contain" && media_fit != "cover" && media_fit != "stretch")
        media_fit = "contain";
    media_opacity = std::clamp(get_dbl("media_opacity", 1.0), 0.0, 1.0);
    media_radius = std::clamp(get_dbl("media_radius", 0.0), 0.0, 400.0);
    media_text = get_str("media_text", "");
    media_text_size = std::clamp(get_dbl("media_text_size", 28.0), 8.0, 200.0);
    if (parse_hex_color_value(get_str("media_text_color", "#ffffff"), r, g, b)) {
        media_text_r = r; media_text_g = g; media_text_b = b;
    }
    media_text_pos = get_str("media_text_pos", "bottom");
    if (media_text_pos != "top" && media_text_pos != "center" && media_text_pos != "bottom")
        media_text_pos = "bottom";
    output_name_config = get_str("output_name", "");

    chat_font_size = chat_font;
    chat_scale = chat_scale;
    chat_background_opacity = chat_opacity;
    apply_style_from_config();
}

void set_config_value(const std::string& key, const std::string& value)
{
    ensure_config_exists();
    fs::path path = config_file();
    std::vector<std::string> lines;
    std::string line;
    bool replaced = false;
    {
        std::ifstream in(path);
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
    fs::path tmp = path;
    tmp += ".tmp";
    {
        std::ofstream out(tmp);
        for (const auto& l : lines)
            out << l << "\n";
    }
    std::error_code ec;
    fs::rename(tmp, path, ec);
}

double get_config_value_double(const std::string& key, double fallback)
{
    std::ifstream in(config_file());
    std::string line;
    while (std::getline(in, line)) {
        auto eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        if (trim_copy(line.substr(0, eq)) == key) {
            try {
                return std::stod(trim_copy(line.substr(eq + 1)));
            } catch (...) {
                return fallback;
            }
        }
    }
    return fallback;
}

int close_button_size()
{
    return std::max(20, static_cast<int>(std::lround(24.0 * overlay_cfg.scale)));
}

int close_button_margin()
{
    return std::max(6, static_cast<int>(std::lround(10.0 * overlay_cfg.scale)));
}

double button_gap()
{
    return std::max(4.0, static_cast<double>(std::lround(6.0 * overlay_cfg.scale)));
}

ButtonRect close_button_rect()
{
    int size = close_button_size();
    int margin = close_button_margin();
    return {geom.w - margin - size, static_cast<double>(margin),
            static_cast<double>(size), static_cast<double>(size)};
}

ButtonRect opacity_plus_rect()
{
    ButtonRect c = close_button_rect();
    return {c.x - button_gap() - c.w, c.y, c.w, c.h};
}

ButtonRect opacity_minus_rect()
{
    ButtonRect p = opacity_plus_rect();
    return {p.x - button_gap() - p.w, p.y, p.w, p.h};
}

bool point_in_rect(int x, int y, const ButtonRect& r)
{
    return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h;
}

void adjust_background_opacity(double delta)
{
    if (media_mode) {
        media_opacity = std::clamp(media_opacity + delta, 0.0, 1.0);
        set_config_value("media_opacity", fmt_num_plain(media_opacity));
        std::fprintf(stderr, "[media] opacity: %.0f%%\n", media_opacity * 100.0);
        request_render();
        return;
    }
    if (widget_mode && widget_type == "video") {
        widget_pip_opacity = std::clamp(widget_pip_opacity + delta, 0.0, 1.0);
        set_widget_field("video_opacity", fmt_num_plain(widget_pip_opacity));
        std::fprintf(stderr, "[widget] media opacity: %.0f%%\n", widget_pip_opacity * 100.0);
        request_render();
        return;
    }
    double value = std::clamp(overlay_cfg.background_opacity + delta, 0.0, 1.0);
    overlay_cfg.background_opacity = value;
    if (alerts_mode) {
        alerts_background_opacity = value;
        set_config_value("alerts_background_opacity", fmt_num_plain(value));
    } else if (stats_mode) {
        stats_background_opacity = value;
        set_config_value("stats_background_opacity", fmt_num_plain(value));
    } else if (widget_mode) {
        widget_set_opacity(value);
    } else {
        set_config_value("background_opacity", fmt_num_plain(value));
    }
    std::fprintf(stderr, "[%s] opacity: %.0f%%\n", mode_tag(), value * 100.0);
    request_render();
}

void request_render()
{
    render_requested = true;
}

fs::path project_root()
{
#ifdef _WIN32
    char buf[MAX_PATH];
    DWORD n = GetModuleFileNameA(nullptr, buf, sizeof(buf));
    if (n == 0 || n >= sizeof(buf))
        return ".";
    return fs::path(std::string(buf, n)).parent_path().string();
#else
    char buf[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n <= 0)
        return ".";
    buf[n] = '\0';
    fs::path exe_dir = fs::path(buf).parent_path();
    std::error_code ec;
    // Development build: <repo>/build/live-chat-overlay-bin -> <repo>.
    // Installed build: <prefix>/libexec/live-chat-overlay/live-chat-overlay-bin -> <prefix>.
    for (fs::path p = exe_dir; !p.empty(); p = p.parent_path()) {
        if (fs::exists(p / "bin" / "live-chat-overlay", ec))
            return p.string();
        if (p == p.parent_path())
            break;
    }
    return exe_dir.parent_path().string();
#endif
}
