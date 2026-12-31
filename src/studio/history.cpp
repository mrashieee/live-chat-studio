// Copyright (c) 2026 Muhammad Rashid K
#include "studio.hpp"

struct HistoryEntry {
    long long timestamp = 0;
    std::string platform;
    std::string kind;
    std::string author;
    std::string text;
    std::string badge;
};

struct HistoryWindow {
    bool alerts = false;
    GtkWidget* window = nullptr;
    GtkTextView* view = nullptr;
    guint timer = 0;
    std::string last_text;
};

std::string b64_decode(const std::string& input)
{
    static const int8_t table[256] = {
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,62,-1,-1,-1,63,
        52,53,54,55,56,57,58,59,60,61,-1,-1,-1,-1,-1,-1,
        -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9,10,11,12,13,14,
        15,16,17,18,19,20,21,22,23,24,25,-1,-1,-1,-1,-1,
        -1,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,
        41,42,43,44,45,46,47,48,49,50,51,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1
    };
    std::string out;
    out.reserve(input.size() * 3 / 4 + 3);
    int val = 0;
    int bits = -8;
    for (unsigned char c : input) {
        if (c == '=')
            break;
        int8_t d = table[c];
        if (d < 0)
            continue;
        val = (val << 6) + d;
        bits += 6;
        if (bits >= 0) {
            out.push_back(static_cast<char>((val >> bits) & 0xFF));
            bits -= 8;
        }
    }
    return out;
}

std::vector<std::string> split_tabs(const std::string& line)
{
    std::vector<std::string> fields;
    size_t pos = 0;
    while (true) {
        size_t tab = line.find('\t', pos);
        if (tab == std::string::npos) {
            fields.push_back(line.substr(pos));
            break;
        }
        fields.push_back(line.substr(pos, tab - pos));
        pos = tab + 1;
    }
    return fields;
}

std::vector<HistoryEntry> load_history(bool alerts, size_t max_entries)
{
    std::vector<HistoryEntry> entries;
    std::ifstream in(history_file_path(alerts));
    std::string line;
    std::deque<std::string> lines;
    while (std::getline(in, line)) {
        if (line.empty())
            continue;
        lines.push_back(line);
        while (lines.size() > max_entries)
            lines.pop_front();
    }
    for (const auto& raw : lines) {
        auto fields = split_tabs(raw);
        if (fields.size() < 6)
            continue;
        HistoryEntry e;
        try {
            e.timestamp = std::stoll(fields[0]);
        } catch (...) {
            e.timestamp = 0;
        }
        e.platform = b64_decode(fields[1]);
        e.kind = b64_decode(fields[2]);
        e.author = b64_decode(fields[3]);
        e.text = b64_decode(fields[4]);
        e.badge = b64_decode(fields[5]);
        entries.push_back(std::move(e));
    }
    return entries;
}

std::string clean_history_text(std::string text)
{
    std::string out;
    for (size_t i = 0; i < text.size();) {
        if (text[i] == '\x01') {
            size_t close = text.find('\x02', i + 1);
            if (close != std::string::npos) {
                out += "[emote]";
                i = close + 1;
                continue;
            }
        }
        char c = text[i++];
        if (c == '\n' || c == '\r' || c == '\t')
            out += ' ';
        else if (static_cast<unsigned char>(c) >= 32 || static_cast<unsigned char>(c) >= 128)
            out += c;
    }
    return out;
}

std::string format_history_entry(const HistoryEntry& e)
{
    char ts[40] = "";
    time_t t = static_cast<time_t>(e.timestamp);
    struct tm tmv{};
#ifdef _WIN32
    if (localtime_s(&tmv, &t) == 0)
#else
    if (localtime_r(&t, &tmv))
#endif
        std::strftime(ts, sizeof(ts), "%m-%d %H:%M:%S", &tmv);
    std::string platform = e.platform == "yt" ? "YouTube"
                           : e.platform == "tw" ? "Twitch"
                           : e.platform == "kk" ? "Kick"
                                                : e.platform;
    std::string out = ts;
    out += "  [" + platform + "] ";
    if (e.kind == "superchat" || e.kind == "sub" || e.kind == "bits") {
        if (!e.badge.empty())
            out += "[" + e.badge + "] ";
    }
    out += e.author + ": " + clean_history_text(e.text);
    return out;
}

void refresh_history_window(HistoryWindow* hw)
{
    const size_t max_entries = hw->alerts ? 100 : 1000;
    auto entries = load_history(hw->alerts, max_entries);
    std::string text;
    text.reserve(entries.size() * 80);
    for (auto it = entries.rbegin(); it != entries.rend(); ++it) {
        text += format_history_entry(*it);
        text += "\n";
    }
    if (text == hw->last_text)
        return;
    hw->last_text = text;
    std::string body = text.empty() ? "(no history yet)" : text;
    GtkTextBuffer* buffer = gtk_text_view_get_buffer(hw->view);
    gtk_text_buffer_set_text(buffer, body.c_str(), -1);
    std::string title = hw->alerts ? "Alerts history" : "Chat history";
    title += " (" + std::to_string(entries.size()) + "/" +
             std::to_string(max_entries) + ")";
    gtk_window_set_title(GTK_WINDOW(hw->window), title.c_str());
}

void open_history_window(bool alerts)
{
    auto* hw = new HistoryWindow;
    hw->alerts = alerts;

    GtkWidget* win = adw_window_new();
    gtk_window_set_default_size(GTK_WINDOW(win), 900, 680);
    if (g_main_window)
        gtk_window_set_transient_for(GTK_WINDOW(win), g_main_window);
    gtk_window_set_title(GTK_WINDOW(win),
                         alerts ? "Alerts history" : "Chat history");

    GtkWidget* toolbar = adw_toolbar_view_new();
    AdwHeaderBar* header = ADW_HEADER_BAR(adw_header_bar_new());
    adw_header_bar_set_title_widget(header,
        adw_window_title_new(alerts ? "Alerts history" : "Chat history",
                             alerts ? "Last 100 special alerts"
                                    : "Last 1000 chat messages"));

    GtkWidget* refresh_btn = make_content_button("Refresh", "view-refresh-symbolic");
    GtkWidget* clear_btn = make_content_button("Clear", "edit-delete-symbolic",
                                               "destructive-action");
    g_signal_connect(refresh_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer data) {
        refresh_history_window(static_cast<HistoryWindow*>(data));
    }), hw);
    g_signal_connect(clear_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer data) {
        auto* w = static_cast<HistoryWindow*>(data);
        std::ofstream out(history_file_path(w->alerts), std::ios::trunc);
        out.close();
        w->last_text.clear();
        refresh_history_window(w);
        set_status(w->alerts ? "Cleared alerts history" : "Cleared chat history");
    }), hw);
    adw_header_bar_pack_start(header, clear_btn);
    adw_header_bar_pack_end(header, refresh_btn);
    adw_toolbar_view_add_top_bar(ADW_TOOLBAR_VIEW(toolbar), GTK_WIDGET(header));

    GtkWidget* scroll = gtk_scrolled_window_new();
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                   GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(scroll, TRUE);
    GtkWidget* view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(view), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(view), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(view), GTK_WRAP_WORD_CHAR);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(view), 18);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(view), 18);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(view), 14);
    gtk_text_view_set_bottom_margin(GTK_TEXT_VIEW(view), 14);
    gtk_widget_add_css_class(view, "monospace");
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), view);
    adw_toolbar_view_set_content(ADW_TOOLBAR_VIEW(toolbar), scroll);
    adw_window_set_content(ADW_WINDOW(win), toolbar);

    hw->window = win;
    hw->view = GTK_TEXT_VIEW(view);
    if (g_main_window) {
        GtkApplication* app = gtk_window_get_application(g_main_window);
        if (app)
            gtk_window_set_application(GTK_WINDOW(win), app);
    }
    g_signal_connect(win, "close-request", G_CALLBACK(+[](GtkWindow*, gpointer data) -> gboolean {
        auto* w = static_cast<HistoryWindow*>(data);
        if (w->timer) {
            g_source_remove(w->timer);
            w->timer = 0;
        }
        delete w;
        return FALSE;
    }), hw);

    refresh_history_window(hw);
    hw->timer = g_timeout_add_seconds(2, +[](gpointer data) -> gboolean {
        refresh_history_window(static_cast<HistoryWindow*>(data));
        return G_SOURCE_CONTINUE;
    }, hw);
    std::fprintf(stderr, "[studio] history window opening: %s (%zu entries)\n",
                 alerts ? "alerts" : "comments", load_history(alerts, alerts ? 100 : 1000).size());
    gtk_window_present(GTK_WINDOW(win));
}

std::vector<std::string> recent_history_lines(bool alerts, size_t count)
{
    auto entries = load_history(alerts, alerts ? 100 : 1000);
    std::vector<std::string> lines;
    for (auto it = entries.rbegin(); it != entries.rend() && lines.size() < count; ++it)
        lines.push_back(format_history_entry(*it));
    return lines;
}

void add_history_button(AdwActionRow* row, bool alerts)
{
    GtkWidget* btn = make_content_button("Open", "folder-open-symbolic");
    gtk_widget_set_valign(btn, GTK_ALIGN_CENTER);
    g_signal_connect(btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer data) {
        open_history_window(GPOINTER_TO_INT(data) != 0);
    }), GINT_TO_POINTER(alerts ? 1 : 0));
    adw_action_row_add_suffix(row, btn);
}
