// Copyright (c) 2026 Muhammad Rashid K
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include "studio.hpp"
#include "../common/winproc.hpp"
#ifndef _WIN32
#include <sys/socket.h>
#include <sys/un.h>
#endif

std::string project_root()
{
#ifdef _WIN32
    wchar_t buf[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (n == 0 || n >= MAX_PATH)
        return ".";
    return fs::path(std::wstring(buf, n)).parent_path().string();
#else
    char buf[4096];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n <= 0)
        return ".";
    buf[n] = '\0';
    fs::path exe_dir = fs::path(buf).parent_path();
    std::error_code ec;
    // Development build: <repo>/build/live-chat-studio-bin -> <repo>.
    // Installed build: <prefix>/libexec/live-chat-overlay/live-chat-studio-bin -> <prefix>.
    for (fs::path p = exe_dir; !p.empty(); p = p.parent_path()) {
        if (fs::exists(p / "bin" / "live-chat-overlay", ec) ||
            fs::exists(p / "bin" / "live-chat-studio", ec))
            return p.string();
        if (p == p.parent_path())
            break;
    }
    return exe_dir.parent_path().string();
#endif
}

std::string tool_path(const std::string& name)
{
#ifdef _WIN32
    std::error_code ec;
    fs::path root = project_root();
    fs::path root_exe = root / (name + ".exe");
    if (fs::exists(root_exe, ec))
        return root_exe.string();
    return (root / "bin" / (name + ".exe")).string();
#else
    return project_root() + "/bin/" + name;
#endif
}

std::vector<std::string> tool_args(const std::string& name,
                                   std::vector<std::string> extra)
{
#ifdef _WIN32
    std::vector<std::string> args{tool_path("live-chat-overlay")};
    if (name == "live-chat-alerts") {
        args.push_back("--alerts");
    } else if (name == "live-chat-stats") {
        args.push_back("--stats");
    } else if (name == "live-chat-media") {
        args.push_back("--media");
    } else if (name == "live-chat-widget" && !extra.empty()) {
        args.push_back("--widget");
        args.push_back(extra.front());
        extra.erase(extra.begin());
    }
    args.insert(args.end(), extra.begin(), extra.end());
    return args;
#else
    std::vector<std::string> args{project_root() + "/bin/" + name};
    args.insert(args.end(), extra.begin(), extra.end());
    return args;
#endif
}

fs::path config_path()
{
    const char* xdg = g_getenv("XDG_CONFIG_HOME");
    fs::path base = (xdg && *xdg) ? fs::path(xdg) : fs::path(g_get_home_dir()) / ".config";
    return base / "live-chat-overlay" / "config.conf";
}

std::string trim_copy(const std::string& s)
{
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos)
        return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

fs::path widgets_file_path()
{
    return config_path().parent_path() / "widgets.conf";
}

std::map<std::string, std::string> read_config()
{
    std::map<std::string, std::string> kv;
    std::ifstream in(config_path());
    std::string line;
    while (std::getline(in, line)) {
        auto eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        std::string key = trim_copy(line.substr(0, eq));
        if (!key.empty() && key[0] != '#')
            kv[key] = trim_copy(line.substr(eq + 1));
    }
    return kv;
}

bool config_file_exists()
{
    std::error_code ec;
    return fs::exists(config_path(), ec);
}

bool needs_setup()
{
    auto kv = read_config();
    auto it = kv.find("setup_complete");
    if (it != kv.end())
        return !cfg_bool(kv, "setup_complete", false);
    return !config_file_exists();
}

static bool is_legacy_config(const std::map<std::string, std::string>& kv)
{
    return config_file_exists() && kv.find("setup_complete") == kv.end();
}

bool service_enabled_in_config(const std::map<std::string, std::string>& kv,
                               const std::string& service)
{
    const std::string key = service + "_enabled";
    auto it = kv.find(key);
    if (it != kv.end())
        return cfg_bool(kv, key, false);
    // Older configs only had URLs; an existing link meant that platform was on.
    if (is_legacy_config(kv))
        return !trim_copy(cfg_str(kv, service + "_url", "")).empty();
    return false;
}

OverlaySelection read_overlay_selection(const std::map<std::string, std::string>& kv)
{
    const bool legacy = is_legacy_config(kv);
    auto get = [&](const char* key) {
        auto it = kv.find(key);
        if (it != kv.end())
            return cfg_bool(kv, key, false);
        // Existing 0.4.x configs did not store a selection and gated only by
        // the header switch. Keep their old "all overlays" behaviour.
        return legacy;
    };
    OverlaySelection sel;
    sel.chat = get("overlay_chat_enabled");
    sel.alerts = get("overlay_alerts_enabled");
    sel.stats = get("overlay_stats_enabled");
    sel.widgets = get("overlay_widgets_enabled");
    return sel;
}

OverlaySelection read_overlay_selection()
{
    return read_overlay_selection(read_config());
}

bool any_overlay_selected(const OverlaySelection& sel)
{
    return sel.chat || sel.alerts || sel.stats || sel.widgets;
}

bool save_overlay_selection(const OverlaySelection& sel)
{
    return write_config_values({
        {"setup_complete", "true"},
        {"overlay_chat_enabled", sel.chat ? "true" : "false"},
        {"overlay_alerts_enabled", sel.alerts ? "true" : "false"},
        {"overlay_stats_enabled", sel.stats ? "true" : "false"},
        {"overlay_widgets_enabled", sel.widgets ? "true" : "false"},
    });
}

bool write_config_values(const std::map<std::string, std::string>& updates)
{
    std::error_code ec;
    fs::path path = config_path();
    fs::create_directories(path.parent_path(), ec);
    std::vector<std::string> out;
    std::map<std::string, bool> written;
    {
        std::ifstream in(path);
        std::string line;
        while (std::getline(in, line)) {
            auto eq = line.find('=');
            if (eq != std::string::npos && line[0] != '#') {
                std::string key = trim_copy(line.substr(0, eq));
                auto it = updates.find(key);
                if (it != updates.end()) {
                    if (!written[key]) {
                        out.push_back(key + "=" + it->second);
                        written[key] = true;
                    }
                    continue;
                }
            }
            out.push_back(line);
        }
    }
    for (const auto& [key, value] : updates) {
        if (!written[key])
            out.push_back(key + "=" + value);
    }
    fs::path tmp = path;
    tmp += ".tmp";
    {
        std::ofstream f(tmp);
        if (!f)
            return false;
        for (const auto& line : out)
            f << line << "\n";
    }
    fs::rename(tmp, path, ec);
    return !ec;
}

std::string cfg_str(const std::map<std::string, std::string>& kv,
                           const std::string& key, const std::string& fallback)
{
    auto it = kv.find(key);
    return it == kv.end() ? fallback : it->second;
}

double cfg_num(const std::map<std::string, std::string>& kv,
                      const std::string& key, double fallback)
{
    auto it = kv.find(key);
    if (it == kv.end())
        return fallback;
    try {
        return std::stod(it->second);
    } catch (...) {
        return fallback;
    }
}

bool cfg_bool(const std::map<std::string, std::string>& kv,
                     const std::string& key, bool fallback)
{
    auto it = kv.find(key);
    if (it == kv.end())
        return fallback;
    std::string v = it->second;
    std::transform(v.begin(), v.end(), v.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (v == "1" || v == "true" || v == "yes" || v == "on")
        return true;
    if (v == "0" || v == "false" || v == "no" || v == "off")
        return false;
    return fallback;
}

bool parse_hex_color(const std::string& text, GdkRGBA& out)
{
    std::string v = trim_copy(text);
    if (!v.empty() && v[0] == '#')
        v.erase(0, 1);
    if (v.size() != 6)
        return false;
    try {
        unsigned long n = std::stoul(v, nullptr, 16);
        out.red = static_cast<float>((n >> 16) & 0xff) / 255.0f;
        out.green = static_cast<float>((n >> 8) & 0xff) / 255.0f;
        out.blue = static_cast<float>(n & 0xff) / 255.0f;
        out.alpha = 1.0f;
        return true;
    } catch (...) {
        return false;
    }
}

std::string rgba_to_hex(const GdkRGBA* c)
{
    auto channel = [](float v) {
        return static_cast<int>(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f));
    };
    char buf[16];
    std::snprintf(buf, sizeof(buf), "#%02x%02x%02x",
                  channel(c->red), channel(c->green), channel(c->blue));
    return buf;
}

std::string fmt_num(double v, int digits)
{
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.*f", digits, v);
    std::string s = buf;
    if (s.find('.') != std::string::npos) {
        while (!s.empty() && s.back() == '0')
            s.pop_back();
        if (!s.empty() && s.back() == '.')
            s.pop_back();
    }
    return s;
}

int run_cmd(const std::vector<std::string>& args, std::string* output)
{
#ifdef _WIN32
    std::string raw;
    int rc = win_run_command(args, &raw);
    if (output)
        *output = trim_copy(raw);
    return rc;
#else
    std::vector<gchar*> argv;
    argv.reserve(args.size() + 1);
    for (const auto& a : args)
        argv.push_back(const_cast<gchar*>(a.c_str()));
    argv.push_back(nullptr);

    gchar* out_buf = nullptr;
    gchar* err_buf = nullptr;
    gint wait_status = 0;
    GError* error = nullptr;
    gboolean ok = g_spawn_sync(nullptr, argv.data(), nullptr,
                               G_SPAWN_SEARCH_PATH, nullptr, nullptr,
                               &out_buf, &err_buf, &wait_status, &error);
    std::string combined;
    if (out_buf)
        combined += out_buf;
    if (err_buf) {
        if (!combined.empty() && combined.back() != '\n')
            combined += "\n";
        combined += err_buf;
    }
    if (output)
        *output = trim_copy(combined);
    if (out_buf)
        g_free(out_buf);
    if (err_buf)
        g_free(err_buf);
    if (!ok) {
        if (output)
            *output = error ? error->message : "command failed";
        if (error)
            g_error_free(error);
        return -1;
    }
    if (error)
        g_error_free(error);
    return g_spawn_check_wait_status(wait_status, nullptr) ? 0 : 1;
#endif
}

void spawn_overlay(const std::string& wrapper)
{
    std::vector<std::string> args = tool_args(wrapper);
    std::string path = args.front();
    if (!fs::exists(path))
        return;
#ifdef _WIN32
    if (!win_spawn_detached(args))
        g_printerr("[studio] could not start %s\n", path.c_str());
#else
    gchar* argv[] = {
        const_cast<gchar*>("setsid"),
        const_cast<gchar*>("-f"),
        const_cast<gchar*>(path.c_str()),
        nullptr,
    };
    g_spawn_async(nullptr, argv, nullptr,
                  static_cast<GSpawnFlags>(G_SPAWN_SEARCH_PATH |
                                           G_SPAWN_STDOUT_TO_DEV_NULL |
                                           G_SPAWN_STDERR_TO_DEV_NULL),
                  nullptr, nullptr, nullptr, nullptr);
#endif
}

std::string overlay_cli(const std::string& args)
{
    std::string out;
    run_cmd(tool_args("live-chat-overlay", {args}), &out);
    return out;
}

void set_status(const std::string& text)
{
    if (g_status_label)
        gtk_label_set_text(GTK_LABEL(g_status_label), text.c_str());
}

void set_status_from_error(const std::string& prefix, const std::string& output)
{
    std::string msg = output;
    std::replace(msg.begin(), msg.end(), '\n', ' ');
    if (msg.size() > 120)
        msg = msg.substr(0, 117) + "...";
    set_status(msg.empty() ? prefix : prefix + ": " + msg);
}

void mark_config_dirty(bool dirty)
{
    if (g_config_dirty == dirty)
        return;
    g_config_dirty = dirty;
    if (!g_apply_button)
        return;
    set_content_button_label(g_apply_button, dirty ? "Apply changes *" : "Apply changes");
    gtk_widget_set_tooltip_text(g_apply_button,
        dirty ? "There are unsaved changes"
              : "Save config and apply styles live without reconnecting chat");
}

std::string format_sw_value(double sec)
{
    long long total = static_cast<long long>(sec);
    long long h = total / 3600;
    long long m = (total % 3600) / 60;
    long long s = total % 60;
    char buf[64];
    if (h > 0)
        std::snprintf(buf, sizeof(buf), "%lld:%02lld:%02lld", h, m, s);
    else
        std::snprintf(buf, sizeof(buf), "%02lld:%02lld", m, s);
    return buf;
}

bool process_running(const std::string& list, int kind)
{
    size_t start = 0;
    while (start < list.size()) {
        size_t end = list.find('\n', start);
        std::string line = list.substr(start, end == std::string::npos ? std::string::npos : end - start);
        if (line.find("/build/live-chat-overlay") != std::string::npos &&
            line.find("pgrep") == std::string::npos &&
            line.find("sh -c") == std::string::npos) {
            int line_kind = line.find("--alerts") != std::string::npos ? 1
                            : line.find("--stats") != std::string::npos ? 2
                            : line.find("--media") != std::string::npos ? 3
                            : line.find("--widget") != std::string::npos ? 4
                                                                         : 0;
            if (line_kind == kind)
                return true;
        }
        if (end == std::string::npos)
            break;
        start = end + 1;
    }
    return false;
}

std::vector<WidgetDef> read_widgets()
{
    auto kv = read_config();
    // widgets.conf is parsed as key=value just like config.conf.
    std::map<std::string, std::string> wkv;
    std::vector<std::string> order;
    {
        std::ifstream in(widgets_file_path());
        std::string line;
        while (std::getline(in, line)) {
            auto eq = line.find('=');
            if (eq == std::string::npos)
                continue;
            std::string key = trim_copy(line.substr(0, eq));
            std::string val = trim_copy(line.substr(eq + 1));
            if (key == "widgets") {
                size_t pos = 0;
                while (pos <= val.size()) {
                    size_t comma = val.find(',', pos);
                    std::string id = trim_copy(val.substr(
                        pos, comma == std::string::npos ? std::string::npos : comma - pos));
                    if (!id.empty() && std::find(order.begin(), order.end(), id) == order.end())
                        order.push_back(id);
                    if (comma == std::string::npos)
                        break;
                    pos = comma + 1;
                }
            } else {
                wkv[key] = val;
            }
        }
    }
    (void)kv;
    auto get = [&](const std::string& id, const std::string& field,
                   const std::string& fallback = "") {
        auto it = wkv.find("widget." + id + "." + field);
        return it == wkv.end() ? fallback : it->second;
    };
    auto to_double = [](const std::string& v, double fb) {
        try { return std::stod(v); } catch (...) { return fb; }
    };
    std::vector<WidgetDef> defs;
    for (const auto& id : order) {
        WidgetDef def;
        def.id = id;
        std::string type = get(id, "type", "counter");
        if (type == "pip") type = "video";
        if (type == "counter" || type == "stopwatch" || type == "text" || type == "image" ||
            type == "countdown" || type == "clock" || type == "goal" || type == "ticker" ||
            type == "video")
            def.type = type;
        def.title = get(id, "title", def.type == "stopwatch" ? "Stopwatch"
                                       : def.type == "counter" ? "Counter" : "");
        std::string st = get(id, "show_title", "true");
        std::transform(st.begin(), st.end(), st.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        def.show_title = !(st == "0" || st == "false" || st == "no" || st == "off");
        def.title_pos = get(id, "title_pos", "above");
        if (def.title_pos != "above" && def.title_pos != "below" &&
            def.title_pos != "before" && def.title_pos != "after")
            def.title_pos = "above";
        def.title_align = get(id, "title_align", "left");
        if (def.title_align != "left" && def.title_align != "center" &&
            def.title_align != "right")
            def.title_align = "left";
        def.text = get(id, "text", "");
        def.image_path = get(id, "image_path", "");
        def.counter_source = get(id, "counter_source", "subs");
        def.counter_platform = get(id, "counter_platform", "all");
        if (def.counter_platform != "all" && def.counter_platform != "yt" &&
            def.counter_platform != "tw" && def.counter_platform != "kk")
            def.counter_platform = "all";
        def.stat_source = get(id, "stat_source", "manual");
        if (def.stat_source != "manual" && def.stat_source != "subs" &&
            def.stat_source != "gifts" && def.stat_source != "raids" &&
            def.stat_source != "superchat" && def.stat_source != "superchat_count" &&
            def.stat_source != "likes" && def.stat_source != "views" &&
            def.stat_source != "comments")
            def.stat_source = "manual";
        def.font_family = get(id, "font_family", "Sans");
        def.text_align = get(id, "text_align", "left");
        def.text_color = get(id, "text_color", "#f5f5fa");
        std::string shadow = get(id, "text_shadow", "true");
        std::transform(shadow.begin(), shadow.end(), shadow.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        def.text_shadow = !(shadow == "0" || shadow == "false" || shadow == "no" || shadow == "off");
        def.goal = std::max(1.0, to_double(get(id, "goal", "10"), 10.0));
        def.opacity = std::clamp(to_double(get(id, "opacity", "0.36"), 0.36), 0.0, 1.0);
        def.corner_radius = std::clamp(
            to_double(get(id, "corner_radius", def.type == "video" ? "0" : "12"),
                      def.type == "video" ? 0.0 : 12.0),
            0.0, 128.0);
        def.font_size = std::clamp(to_double(get(id, "font_size", "13"), 13.0), 8.0, 64.0);
        def.scale = std::clamp(to_double(get(id, "scale", "1.0"), 1.0), 0.5, 3.0);
        def.countdown_seconds = std::max(1.0, to_double(get(id, "countdown_seconds", "300"), 300.0));
        def.pip_source = get(id, "video_source", get(id, "pip_source", ""));
        def.pip_opacity = std::clamp(to_double(get(id, "video_opacity", get(id, "pip_opacity", "0.85")), 0.85), 0.0, 1.0);
        def.pip_fit = get(id, "video_fit", get(id, "pip_fit", "contain"));
        if (def.pip_fit != "contain" && def.pip_fit != "cover")
            def.pip_fit = "contain";
        std::string ploop = get(id, "video_loop", get(id, "pip_loop", "true"));
        std::transform(ploop.begin(), ploop.end(), ploop.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        def.pip_loop = !(ploop == "0" || ploop == "false" || ploop == "no" || ploop == "off");
        def.output_name = get(id, "output_name", "");
        def.layer = get(id, "layer", "overlay");
        if (def.layer != "overlay" && def.layer != "top" &&
            def.layer != "bottom" && def.layer != "background")
            def.layer = "overlay";
        std::string priv = get(id, "privacy", "false");
        std::transform(priv.begin(), priv.end(), priv.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        def.privacy = (priv == "1" || priv == "true" || priv == "yes" || priv == "on");
        defs.push_back(def);
    }
    return defs;
}

bool write_widgets(const std::vector<WidgetDef>& defs)
{
    fs::path path = widgets_file_path();
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    fs::path tmp = path;
    tmp += ".tmp";
    {
        std::ofstream out(tmp);
        if (!out)
            return false;
        std::string ids;
        for (size_t i = 0; i < defs.size(); ++i) {
            if (i)
                ids += ",";
            ids += defs[i].id;
        }
        out << "widgets=" << ids << "\n";
        for (const auto& d : defs) {
            out << "widget." << d.id << ".type=" << d.type << "\n"
                << "widget." << d.id << ".title=" << d.title << "\n"
                << "widget." << d.id << ".show_title=" << (d.show_title ? "true" : "false") << "\n"
                << "widget." << d.id << ".title_pos=" << d.title_pos << "\n"
                << "widget." << d.id << ".title_align=" << d.title_align << "\n"
                << "widget." << d.id << ".text=" << d.text << "\n"
                << "widget." << d.id << ".image_path=" << d.image_path << "\n"
                << "widget." << d.id << ".counter_source=" << d.counter_source << "\n"
                << "widget." << d.id << ".counter_platform=" << d.counter_platform << "\n"
                << "widget." << d.id << ".stat_source=" << d.stat_source << "\n"
                << "widget." << d.id << ".font_family=" << d.font_family << "\n"
                << "widget." << d.id << ".text_align=" << d.text_align << "\n"
                << "widget." << d.id << ".text_color=" << d.text_color << "\n"
                << "widget." << d.id << ".text_shadow=" << (d.text_shadow ? "true" : "false") << "\n"
                << "widget." << d.id << ".goal=" << fmt_num(d.goal, 2) << "\n"
                << "widget." << d.id << ".opacity=" << fmt_num(d.opacity, 2) << "\n"
                << "widget." << d.id << ".corner_radius=" << fmt_num(d.corner_radius, 0) << "\n"
                << "widget." << d.id << ".font_size=" << fmt_num(d.font_size, 2) << "\n"
                << "widget." << d.id << ".scale=" << fmt_num(d.scale, 2) << "\n"
                << "widget." << d.id << ".countdown_seconds=" << fmt_num(d.countdown_seconds, 1)
                << "\n"
                << "widget." << d.id << ".video_source=" << d.pip_source << "\n"
                << "widget." << d.id << ".video_opacity=" << fmt_num(d.pip_opacity, 2) << "\n"
                << "widget." << d.id << ".video_fit=" << d.pip_fit << "\n"
                << "widget." << d.id << ".video_loop=" << (d.pip_loop ? "true" : "false") << "\n"
                << "widget." << d.id << ".output_name=" << d.output_name << "\n"
                << "widget." << d.id << ".layer=" << d.layer << "\n"
                << "widget." << d.id << ".privacy=" << (d.privacy ? "true" : "false") << "\n";
        }
    }
    fs::rename(tmp, path, ec);
    return !ec;
}


fs::path history_state_dir()
{
    const char* xdg = g_getenv("XDG_STATE_HOME");
    fs::path base = (xdg && *xdg) ? fs::path(xdg)
                                  : fs::path(g_get_home_dir()) / ".local" / "state";
    return base / "live-chat-overlay";
}

fs::path history_file_path(bool alerts)
{
    return history_state_dir() /
           (alerts ? "alerts.history.tsv" : "comments.history.tsv");
}

bool clean_legacy_config_keys()
{
    const std::vector<std::string> legacy = {
        "stats_show_bits", "stats_bits_goal", "stats_show_stopwatch",
        "stats_custom_1_label", "stats_custom_2_label", "stats_custom_3_label"};
    fs::path path = config_path();
    std::ifstream in(path);
    if (!in)
        return true;
    std::vector<std::string> out;
    std::string line;
    bool changed = false;
    while (std::getline(in, line)) {
        auto eq = line.find('=');
        std::string key = eq == std::string::npos ? "" : trim_copy(line.substr(0, eq));
        if (std::find(legacy.begin(), legacy.end(), key) != legacy.end()) {
            changed = true;
            continue;
        }
        out.push_back(line);
    }
    in.close();
    if (!changed)
        return true;
    std::error_code ec;
    fs::path tmp = path;
    tmp += ".tmp";
    {
        std::ofstream f(tmp);
        if (!f)
            return false;
        for (const auto& l : out)
            f << l << "\n";
    }
    fs::rename(tmp, path, ec);
    return !ec;
}

std::vector<std::string> fetch_output_names()
{
#ifdef _WIN32
    std::vector<std::string> names;
    EnumDisplayMonitors(nullptr, nullptr,
        [](HMONITOR monitor, HDC, LPRECT, LPARAM lparam) -> BOOL {
            auto* out = reinterpret_cast<std::vector<std::string>*>(lparam);
            MONITORINFOEXA info{};
            info.cbSize = sizeof(info);
            if (GetMonitorInfoA(monitor, &info)) {
                std::string name = info.szDevice;
                if (!name.empty() && std::find(out->begin(), out->end(), name) == out->end())
                    out->push_back(name);
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&names));
    return names;
#else
    std::vector<std::string> names;
    // GDK's monitor list exposes connector names (eDP-1, DP-1, HDMI-A-1...)
    // on Wayland and X11, so the output dropdown works on Hyprland, Sway,
    // River, wlroots compositors and X11 window managers too.
    if (GdkDisplay* display = gdk_display_get_default()) {
        GListModel* monitors = gdk_display_get_monitors(display);
        guint n = monitors ? g_list_model_get_n_items(monitors) : 0;
        for (guint i = 0; i < n; ++i) {
            GdkMonitor* monitor = GDK_MONITOR(g_list_model_get_item(monitors, i));
            if (!monitor)
                continue;
            const char* connector = gdk_monitor_get_connector(monitor);
            if (connector && *connector) {
                std::string name = trim_copy(connector);
                if (!name.empty() && std::find(names.begin(), names.end(), name) == names.end())
                    names.push_back(name);
            }
            g_object_unref(monitor);
        }
        if (!names.empty())
            return names;
    }
    std::string out;
    run_cmd({"niri", "msg", "outputs"}, &out);
    size_t pos = 0;
    while (pos < out.size()) {
        size_t nl = out.find('\n', pos);
        std::string line = trim_copy(out.substr(pos, nl == std::string::npos ? std::string::npos : nl - pos));
        const std::string prefix = "Output \"";
        if (line.rfind(prefix, 0) == 0) {
            size_t end = line.find('"', prefix.size());
            if (end != std::string::npos) {
                std::string name = line.substr(prefix.size(), end - prefix.size());
                if (!name.empty() && std::find(names.begin(), names.end(), name) == names.end())
                    names.push_back(name);
            }
        }
        if (nl == std::string::npos)
            break;
        pos = nl + 1;
    }
    if (names.empty()) {
        const char* wayland = g_getenv("WAYLAND_DISPLAY");
        const char* session = g_getenv("XDG_SESSION_TYPE");
        bool x11_session = (!wayland || !*wayland) ||
                           (session && std::string(session) == "x11");
        if (x11_session) {
            std::string xout;
            if (run_cmd({"xrandr", "--query"}, &xout) == 0) {
                size_t p = 0;
                while (p < xout.size()) {
                    size_t nl = xout.find('\n', p);
                    std::string line = trim_copy(xout.substr(p, nl == std::string::npos ? std::string::npos : nl - p));
                    if (line.find(" connected") != std::string::npos) {
                        size_t sp = line.find(' ');
                        std::string name = sp == std::string::npos ? line : line.substr(0, sp);
                        if (!name.empty() && std::find(names.begin(), names.end(), name) == names.end())
                            names.push_back(name);
                    }
                    if (nl == std::string::npos)
                        break;
                    p = nl + 1;
                }
            }
        }
    }
    return names;
#endif
}

void cleanup_widget_files(const std::string& id)
{
    std::error_code ec;
    fs::remove(history_state_dir() / ("widget-" + id + ".conf"), ec);
    fs::remove(config_path().parent_path() / ("widget-" + id + "-geometry.conf"), ec);
}

void spawn_widget_process(const std::string& id)
{
    std::vector<std::string> args = tool_args("live-chat-widget", {id});
    std::string path = args.front();
    if (!fs::exists(path))
        return;
#ifdef _WIN32
    if (!win_spawn_detached(args))
        g_printerr("[studio] could not start %s\n", path.c_str());
#else
    gchar* argv[] = {
        const_cast<gchar*>("setsid"),
        const_cast<gchar*>("-f"),
        const_cast<gchar*>(path.c_str()),
        const_cast<gchar*>(id.c_str()),
        nullptr,
    };
    g_spawn_async(nullptr, argv, nullptr,
                  static_cast<GSpawnFlags>(G_SPAWN_SEARCH_PATH |
                                           G_SPAWN_STDOUT_TO_DEV_NULL |
                                           G_SPAWN_STDERR_TO_DEV_NULL),
                  nullptr, nullptr, nullptr, nullptr);
#endif
}

void start_all_overlays()
{
    // Only start the services and overlays chosen by the user. A fresh
    // install has no selection, so the header switch stays a no-op until the
    // setup assistant or Surfaces page enables at least one overlay.
    auto sel = read_overlay_selection();
    if (sel.chat)
        spawn_overlay("live-chat-overlay");
    if (sel.alerts)
        spawn_overlay("live-chat-alerts");
    if (sel.stats)
        spawn_overlay("live-chat-stats");
    if (sel.widgets) {
        for (const auto& def : read_widgets())
            spawn_widget_process(def.id);
    }
}

void stop_all_overlays()
{
    // stop-broker quits every overlay/widget socket and the shared broker.
    std::string out;
    run_cmd(tool_args("live-chat-overlay", {"stop-broker"}), &out);
}

#ifdef _WIN32
static std::uint32_t ipc_port_for_name(const std::string& key)
{
    std::uint32_t h = 2166136261u;
    for (unsigned char c : key) {
        h ^= c;
        h *= 16777619u;
    }
    return 23000u + (h % 12000u);
}

static bool ipc_port_open(const std::string& key)
{
    GSocket* sock = g_socket_new(G_SOCKET_FAMILY_IPV4, G_SOCKET_TYPE_STREAM,
                                 G_SOCKET_PROTOCOL_TCP, nullptr);
    if (!sock)
        return false;
    GInetAddress* addr = g_inet_address_new_from_string("127.0.0.1");
    GSocketAddress* sa = g_inet_socket_address_new(addr, static_cast<guint16>(ipc_port_for_name(key)));
    GError* err = nullptr;
    gboolean ok = g_socket_connect(sock, sa, nullptr, &err);
    if (err)
        g_error_free(err);
    g_object_unref(sa);
    g_object_unref(addr);
    g_object_unref(sock);
    return ok;
}
#endif

#ifndef _WIN32
static std::string unix_socket_path(const std::string& key)
{
    const char* rtd = g_getenv("XDG_RUNTIME_DIR");
    return (rtd && *rtd)
        ? std::string(rtd) + "/" + key + ".sock"
        : std::string("/tmp/") + key + "-" + std::to_string(getuid()) + ".sock";
}

static bool unix_socket_open(const std::string& key)
{
    std::string path = unix_socket_path(key);
    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0)
        return false;
    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    if (path.size() >= sizeof(addr.sun_path)) {
        close(fd);
        return false;
    }
    std::strncpy(addr.sun_path, path.c_str(), sizeof(addr.sun_path) - 1);
    bool ok = connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0;
    close(fd);
    return ok;
}

static bool unix_socket_exists(const std::string& key)
{
    return g_file_test(unix_socket_path(key).c_str(), G_FILE_TEST_EXISTS);
}
#endif

static void sync_style_controls_from_config()
{
    auto kv = read_config();
    double chat_font_v = std::clamp(cfg_num(kv, "font_size", 13.0), 8.0, 64.0);
    double chat_scale_v = std::clamp(cfg_num(kv, "scale", 1.0), 0.5, 3.0);
    double chat_opacity_v = std::clamp(cfg_num(kv, "background_opacity", 0.0), 0.0, 1.0);
    double alerts_font_v = std::clamp(cfg_num(kv, "alerts_font_size", chat_font_v), 8.0, 64.0);
    double alerts_scale_v = std::clamp(cfg_num(kv, "alerts_scale", chat_scale_v), 0.5, 3.0);
    double alerts_opacity_v =
        std::clamp(cfg_num(kv, "alerts_background_opacity", 0.0), 0.0, 1.0);
    double stats_font_v = std::clamp(cfg_num(kv, "stats_font_size", chat_font_v), 8.0, 64.0);
    double stats_scale_v = std::clamp(cfg_num(kv, "stats_scale", chat_scale_v), 0.5, 3.0);
    double stats_opacity_v =
        std::clamp(cfg_num(kv, "stats_background_opacity", 0.36), 0.0, 1.0);

    g_updating_from_config = true;
    if (g_chat_font)
        gtk_spin_button_set_value(g_chat_font, chat_font_v);
    if (g_chat_scale)
        gtk_spin_button_set_value(g_chat_scale, chat_scale_v);
    if (g_chat_opacity)
        gtk_spin_button_set_value(g_chat_opacity, std::round(chat_opacity_v * 100.0));
    if (g_alerts_font)
        gtk_spin_button_set_value(g_alerts_font, alerts_font_v);
    if (g_alerts_scale)
        gtk_spin_button_set_value(g_alerts_scale, alerts_scale_v);
    if (g_alerts_opacity)
        gtk_spin_button_set_value(g_alerts_opacity, std::round(alerts_opacity_v * 100.0));
    if (g_stats_font)
        gtk_spin_button_set_value(g_stats_font, stats_font_v);
    if (g_stats_scale)
        gtk_spin_button_set_value(g_stats_scale, stats_scale_v);
    if (g_stats_opacity)
        gtk_spin_button_set_value(g_stats_opacity, std::round(stats_opacity_v * 100.0));
    g_updating_from_config = false;
    mark_config_dirty(false);
}

static long long config_mtime_stamp()
{
    std::error_code ec;
    auto t = fs::last_write_time(config_path(), ec);
    return ec ? 0 : static_cast<long long>(t.time_since_epoch().count());
}

void refresh_states()
{
    // The overlay edit-mode OP -/+ buttons write the same opacity keys.
    // Reflect external config edits in Studio's style controls so there is
    // one shared value, unless the user has unsaved Studio edits.
    static long long last_config_mtime = 0;
    long long mtime = config_mtime_stamp();
    if (last_config_mtime == 0) {
        last_config_mtime = mtime;
    } else if (mtime != last_config_mtime) {
        last_config_mtime = mtime;
        if (!g_config_dirty)
            sync_style_controls_from_config();
    }
    bool chat_running = false;
    bool alerts_running = false;
    bool stats_running = false;
    bool media_running = false;
    bool widgets_running = false;
    bool broker_running = false;
    int overlay_count = 0;
#ifdef _WIN32
    chat_running = ipc_port_open("live-chat-overlay");
    alerts_running = ipc_port_open("live-chat-alerts");
    stats_running = ipc_port_open("live-chat-stats");
    media_running = ipc_port_open("live-chat-media");
    broker_running = ipc_port_open("live-chat-broker");
    int widget_count = 0;
    for (const auto& def : read_widgets()) {
        if (ipc_port_open("live-chat-widget-" + def.id)) {
            widgets_running = true;
            ++widget_count;
        }
    }
    overlay_count = (chat_running ? 1 : 0) + (alerts_running ? 1 : 0) +
                    (stats_running ? 1 : 0) + (media_running ? 1 : 0) + widget_count;
#else
    chat_running = unix_socket_open("live-chat-overlay");
    alerts_running = unix_socket_open("live-chat-alerts");
    stats_running = unix_socket_open("live-chat-stats");
    media_running = unix_socket_open("live-chat-media");
    broker_running = unix_socket_exists("live-chat-broker");
    int widget_count = 0;
    for (const auto& def : read_widgets()) {
        if (unix_socket_open("live-chat-widget-" + def.id)) {
            widgets_running = true;
            ++widget_count;
        }
    }
    overlay_count = (chat_running ? 1 : 0) + (alerts_running ? 1 : 0) +
                    (stats_running ? 1 : 0) + (media_running ? 1 : 0) + widget_count;
#endif
    if (g_chat_state_label)
        set_status_pill(g_chat_state_label, chat_running ? "Running" : "Stopped", chat_running);
    if (g_alerts_state_label)
        set_status_pill(g_alerts_state_label, alerts_running ? "Running" : "Stopped", alerts_running);
    if (g_stats_state_label)
        set_status_pill(g_stats_state_label, stats_running ? "Running" : "Stopped", stats_running);
    if (g_widgets_state_label)
        set_status_pill(g_widgets_state_label, widgets_running ? "Running" : "Stopped", widgets_running);
    if (g_broker_state_label)
        set_status_pill(g_broker_state_label, broker_running ? "Running" : "Stopped", broker_running);

    bool service_live = chat_running || alerts_running || stats_running ||
                       media_running || widgets_running || overlay_count > 0;
    if (g_ov_service_pill)
        set_status_pill(g_ov_service_pill, service_live ? "LIVE" : "OFFLINE", service_live);
    if (g_ov_detail_row) {
        std::string detail = service_live
            ? std::to_string(overlay_count) + (overlay_count == 1 ? " process running" : " processes running") +
                  (broker_running ? " · shared broker connected" : " · broker not running")
            : "All overlays are stopped. Choose overlays on Surfaces or run Setup, then use the header switch.";
        set_row_subtitle(GTK_WIDGET(g_ov_detail_row), detail);
    }
    if (g_header_subtitle) {
        std::string sub = service_live
            ? std::to_string(overlay_count) + (overlay_count == 1 ? " overlay process running" : " overlay processes running")
            : "Overlays stopped";
        adw_window_title_set_subtitle(ADW_WINDOW_TITLE(g_header_subtitle), sub.c_str());
    }

    auto kv = read_config();
    auto set_channel_row = [&](AdwActionRow* row, GtkWidget* pill, const char* service) {
        std::string key = std::string(service) + "_url";
        std::string url = trim_copy(cfg_str(kv, key, ""));
        bool enabled = service_enabled_in_config(kv, service);
        bool linked = enabled && !url.empty();
        if (pill)
            set_status_pill(pill, linked ? "Linked" : (enabled ? "Not linked" : "Off"), linked);
        if (row) {
            std::string text = linked ? url
                                      : (enabled ? "Enabled, no link configured"
                                                 : "Disabled. Turn on in Channels or Setup.");
            adw_action_row_set_subtitle(row, text.c_str());
        }
    };
    set_channel_row(g_ov_yt_row, g_ov_yt_pill, "youtube");
    set_channel_row(g_ov_tw_row, g_ov_tw_pill, "twitch");
    set_channel_row(g_ov_kk_row, g_ov_kk_pill, "kick");

    if (g_ov_recent_row) {
        auto lines = recent_history_lines(false, 5);
        std::string text;
        for (const auto& line : lines) {
            if (!text.empty())
                text += "\n";
            text += line;
        }
        if (text.empty())
            text = "No chat messages yet. Connect a channel and start the overlays.";
        if (std::string(adw_action_row_get_subtitle(g_ov_recent_row)) != text)
            adw_action_row_set_subtitle(g_ov_recent_row, text.c_str());
    }
    auto sync_switch = [&](GtkSwitch* sw, bool running) {
        if (!sw)
            return;
        auto it = g_switch_busy_until.find(sw);
        if (it != g_switch_busy_until.end()) {
            if (g_get_monotonic_time() < it->second)
                return; // start/stop still in progress
            g_switch_busy_until.erase(it);
        }
        if (gtk_switch_get_active(sw) == running)
            return;
        gtk_switch_set_active(sw, running);
    };
    g_updating_process_switches = true;
    bool any_running = chat_running || alerts_running || stats_running ||
                       media_running || widgets_running;
    auto sel = read_overlay_selection(kv);
    sync_switch(g_sw_all, any_running);
    sync_switch(g_sw_chat, sel.chat);
    sync_switch(g_sw_alerts, sel.alerts);
    sync_switch(g_sw_stats, sel.stats);
    sync_switch(g_sw_widgets, sel.widgets);
    g_updating_process_switches = false;
    for (WidgetUi* ui : g_widget_uis) {
        if (!ui || ui->removed || !ui->expander)
            continue;
        std::ifstream win(history_state_dir() / ("widget-" + ui->def.id + ".conf"));
        std::string line;
        double elapsed = 0.0;
        double remaining = 0.0;
        bool running = false;
        bool cd_running = false;
        long long count = 0;
        while (std::getline(win, line)) {
            auto eq = line.find('=');
            if (eq == std::string::npos)
                continue;
            std::string key = trim_copy(line.substr(0, eq));
            std::string v = trim_copy(line.substr(eq + 1));
            try {
                if (key == "count") count = std::stoll(v);
                else if (key == "elapsed") elapsed = std::stod(v);
                else if (key == "running") running = (v == "true" || v == "1");
                else if (key == "countdown_remaining") remaining = std::stod(v);
                else if (key == "countdown_running") cd_running = (v == "true" || v == "1");
            } catch (...) {
            }
        }
        std::string val;
        if (ui->def.type == "stopwatch") {
            val = format_sw_value(elapsed) + (running ? " (running)" : "");
        } else if (ui->def.type == "countdown") {
            val = format_sw_value(remaining) + (cd_running ? " (running)" : "");
        } else if (ui->def.type == "counter") {
            val = std::to_string(count);
        } else if (ui->def.type == "goal") {
            val = "reads counters live";
        } else if (ui->def.type == "clock") {
            val = "live clock";
        } else if (ui->def.type == "ticker") {
            val = "latest history lines";
        } else if (ui->def.type == "image") {
            val = ui->def.image_path.empty() ? "no image selected" : fs::path(ui->def.image_path).filename().string();
        } else if (ui->def.type == "video") {
            val = ui->def.pip_source.empty() ? "no video source" : ui->def.pip_source;
        } else {
            val = ui->def.text.empty() ? "empty text" : "text";
        }
        std::string sub = "Current: " + val;
        adw_expander_row_set_subtitle(ui->expander, sub.c_str());
    }
    refresh_state_buttons();
}
