// Copyright (c) 2026 Muhammad Rashid K
#include "overlay.hpp"

std::string format_stopwatch(double seconds)
{
    long long total = static_cast<long long>(std::floor(std::max(0.0, seconds)));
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

struct StatRow {
    bool header = false;
    int platform = -1; // 0=YouTube, 1=Twitch, 2=Kick for header rows
    std::string label;
    std::string value;
    double fraction = 0.0;
    bool has_goal = false;
    double r = 1.0, g = 1.0, b = 0.94;
};

bool stats_need_animation_frame()
{
    return false;
}

static std::string fmt_goal_number(double v)
{
    char buf[64];
    if (std::abs(v - std::round(v)) < 0.001)
        std::snprintf(buf, sizeof(buf), "%.0f", v);
    else
        std::snprintf(buf, sizeof(buf), "%.2f", v);
    return buf;
}

static std::string format_count_value(long long all, long long session)
{
    if (stats_counter_scope == "session")
        return std::to_string(session);
    if (stats_counter_scope == "both")
        return std::to_string(session) + " (" + std::to_string(all) + " total)";
    return std::to_string(all);
}

std::string superchat_display_currency(const std::string& detected)
{
    std::string configured = trim_copy(superchat_currency_config);
    if (!configured.empty())
        return configured;
    std::string fallback = trim_copy(detected);
    return fallback.empty() ? std::string("$") : fallback;
}

static std::string format_money_value(const StreamCounters& all, const StreamCounters& session)
{
    char s_val[80], a_val[80];
    std::string s_cur = superchat_display_currency(session.superchat_currency);
    std::string a_cur = superchat_display_currency(all.superchat_currency);
    std::snprintf(s_val, sizeof(s_val), "%s%.2f", s_cur.c_str(), session.superchat_total);
    std::snprintf(a_val, sizeof(a_val), "%s%.2f", a_cur.c_str(), all.superchat_total);
    if (stats_counter_scope == "session")
        return s_val;
    if (stats_counter_scope == "both")
        return std::string(s_val) + " (" + a_val + " total)";
    return a_val;
}

static bool platform_configured(int idx)
{
    if (idx == 0) return youtube_enabled && !trim_copy(youtube_url).empty();
    if (idx == 1) return twitch_enabled && !trim_copy(twitch_url).empty();
    if (idx == 2) return kick_enabled && !trim_copy(kick_url).empty();
    return false;
}

static void add_count_stat(std::vector<StatRow>& rows, bool enabled, const char* label,
                           long long all_value, long long session_value, double goal,
                           double r, double g, double b)
{
    if (!enabled)
        return;
    StatRow row;
    row.label = label;
    row.r = r; row.g = g; row.b = b;
    bool use_session = stats_counter_scope == "session";
    long long selected = use_session ? session_value : all_value;
    row.value = format_count_value(all_value, session_value);
    if (goal > 0.0) {
        row.has_goal = true;
        row.fraction = std::clamp(static_cast<double>(selected) / goal, 0.0, 1.0);
        row.value += " / " + fmt_goal_number(goal);
    }
    rows.push_back(row);
}

static void add_single_count_stat(std::vector<StatRow>& rows, bool enabled, const char* label,
                                  long long value, double goal, double r, double g, double b)
{
    if (!enabled)
        return;
    StatRow row;
    row.label = label;
    row.r = r; row.g = g; row.b = b;
    row.value = std::to_string(value);
    if (goal > 0.0) {
        row.has_goal = true;
        row.fraction = std::clamp(static_cast<double>(value) / goal, 0.0, 1.0);
        row.value += " / " + fmt_goal_number(goal);
    }
    rows.push_back(row);
}

static void add_superchat_stat(std::vector<StatRow>& rows, const StreamCounters& all,
                               const StreamCounters& session, bool enabled, double goal)
{
    if (!enabled)
        return;
    StatRow row;
    row.label = "Super Chat";
    row.r = 1.0; row.g = 0.82; row.b = 0.36;
    row.value = format_money_value(all, session);
    double selected_total = stats_counter_scope == "session" ? session.superchat_total
                                                             : all.superchat_total;
    if (goal > 0.0) {
        row.has_goal = true;
        row.fraction = std::clamp(selected_total / goal, 0.0, 1.0);
        row.value += " / " + superchat_display_currency(all.superchat_currency) + fmt_goal_number(goal);
    }
    rows.push_back(row);
}

static void build_platform_section(std::vector<StatRow>& rows, int idx)
{
    if (!platform_configured(idx))
        return;
    const PlatformStatsConfig& pc = platform_stats_cfg[idx];
    const StreamCounters& all = platform_counters[idx];
    const StreamCounters& session = session_platform_counters[idx];
    std::vector<StatRow> metrics;

    // Platform-specific naming: YouTube has Subscribers and Gifted Memberships;
    // Twitch/Kick use Subs and Gifts.
    if (idx == 0 && stats_yt_global_subs) {
        add_single_count_stat(metrics, pc.show_subs, "Subscribers", all.global_subs,
                              pc.sub_goal, 0.74, 0.58, 1.0);
    } else {
        add_count_stat(metrics, pc.show_subs, idx == 0 ? "Subscribers" : "Subs",
                       all.subs, session.subs, pc.sub_goal, 0.74, 0.58, 1.0);
    }
    add_count_stat(metrics, pc.show_gifts, idx == 0 ? "Gifted Memberships" : "Gifts",
                   all.gifts, session.gifts, pc.gift_goal, 0.84, 0.66, 1.0);
    if (idx != 0) {
        // Raids and hosts are Twitch/Kick events.
        add_count_stat(metrics, pc.show_raids, "Raids", all.raids, session.raids,
                       pc.raid_goal, 1.0, 0.55, 0.55);
    }
    if (idx == 0) {
        // Super Chat and Likes are YouTube metrics.
        add_superchat_stat(metrics, all, session, pc.show_superchat, pc.superchat_goal);
        add_count_stat(metrics, pc.show_likes, "Likes", all.likes, session.likes,
                       pc.likes_goal, 1.0, 0.45, 0.55);
        add_single_count_stat(metrics, pc.show_views, "Live views", all.views,
                              pc.views_goal, 0.55, 0.78, 1.0);
    }
    add_count_stat(metrics, pc.show_comments, "Chats", all.comments, session.comments,
                   pc.comments_goal, 0.78, 0.84, 0.94);
    if (metrics.empty())
        return;

    StatRow header;
    header.header = true;
    header.platform = idx;
    rows.push_back(header);
    rows.insert(rows.end(), metrics.begin(), metrics.end());
}

static std::vector<StatRow> build_stats_rows()
{
    load_counters();
    std::vector<StatRow> rows;
    // Each platform section is shown only when its stream link is configured.
    build_platform_section(rows, 0);
    build_platform_section(rows, 1);
    build_platform_section(rows, 2);
    return rows;
}

bool stats_any_visible()
{
    return !build_stats_rows().empty();
}

static int stats_logo_size(int font_size)
{
    return std::max(14, static_cast<int>(std::lround(font_size * 1.2)));
}

int stats_min_height()
{
    std::vector<StatRow> rows = build_stats_rows();
    if (rows.empty())
        return 120;
    const int font_size = std::max(8, static_cast<int>(std::lround(stats_font_size * stats_scale)));
    const double scale = std::clamp(stats_scale, 0.5, 3.0);
    const int pad = std::max(8, static_cast<int>(std::lround(14.0 * scale)));
    const int gap = std::max(4, static_cast<int>(std::lround(8.0 * scale)));
    const int bar_h = std::max(4, static_cast<int>(std::lround(5.0 * scale)));
    const int bar_gap = std::max(3, static_cast<int>(std::lround(4.0 * scale)));
    const int line_h = static_cast<int>(std::lround(font_size * 1.45));
    const int logo = stats_logo_size(font_size);
    int content = 0;
    for (const auto& row : rows) {
        if (row.header) {
            content += logo + gap / 2;
        } else {
            content += line_h + gap;
            if (row.has_goal)
                content += bar_gap + bar_h + gap / 2;
        }
    }
    // Reserve edit-mode controls so placement buttons are never clipped.
    const int controls = std::max(20, static_cast<int>(std::lround(24.0 * scale))) + 6;
    return content + pad * 2 + controls + 6;
}

static void draw_stats_platform_logo(cairo_t* cr, double x, double y, double s, int platform)
{
    if (platform == 2) {
        // Kick: green rounded square with a black K.
        rounded_rect(cr, x, y, s, s, s * 0.24);
        cairo_set_source_rgb(cr, 0.33, 0.99, 0.10);
        cairo_fill(cr);
        cairo_set_source_rgb(cr, 0.03, 0.03, 0.04);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_set_line_width(cr, std::max(1.5, s * 0.13));
        cairo_move_to(cr, x + s * 0.32, y + s * 0.25);
        cairo_line_to(cr, x + s * 0.32, y + s * 0.75);
        cairo_move_to(cr, x + s * 0.68, y + s * 0.25);
        cairo_line_to(cr, x + s * 0.37, y + s * 0.50);
        cairo_line_to(cr, x + s * 0.70, y + s * 0.75);
        cairo_stroke(cr);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
    } else if (platform == 1) {
        draw_platform_icon(cr, x, y, s, false); // Twitch
    } else {
        draw_platform_icon(cr, x, y, s, true);  // YouTube
    }
}

void draw_stats_content(cairo_t* cr, int pad, int top, int content_w, int bottom,
                        int font_size, double scale)
{
    std::vector<StatRow> rows = build_stats_rows();
    if (rows.empty()) {
        if (interactive) {
            char font_small[32];
            std::snprintf(font_small, sizeof(font_small), "Sans %d", std::max(9, font_size - 2));
            draw_plain_text(cr, "Add a YouTube, Twitch or Kick link in Live Chat Studio",
                            pad, top + 4, content_w, font_small, 0.90, 0.88, 0.82, 0.9);
        }
        return;
    }

    char font_name[32];
    std::snprintf(font_name, sizeof(font_name), "Sans %d", font_size);
    const int bar_h = std::max(4, static_cast<int>(std::lround(5.0 * scale)));
    const int bar_gap = std::max(3, static_cast<int>(std::lround(4.0 * scale)));
    const int gap = std::max(4, static_cast<int>(std::lround(8.0 * scale)));
    const int line_h = static_cast<int>(std::lround(font_size * 1.45));
    const int logo = stats_logo_size(font_size);
    int y = top;
    for (const auto& row : rows) {
        if (row.header) {
            int needed = logo + gap / 2;
            if (y + needed > bottom && y > top)
                break;
            draw_stats_platform_logo(cr, pad, y, logo, row.platform);
            double line_x1 = pad + logo + std::max(4.0, 6.0 * scale);
            double line_x2 = pad + content_w;
            if (line_x2 > line_x1) {
                cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.16);
                cairo_set_line_width(cr, std::max(1.0, scale));
                cairo_move_to(cr, line_x1, y + logo / 2.0);
                cairo_line_to(cr, line_x2, y + logo / 2.0);
                cairo_stroke(cr);
            }
            y += needed;
            continue;
        }
        int needed = line_h + (row.has_goal ? bar_gap + bar_h + gap / 2 : 0);
        if (y + needed > bottom && y > top)
            break;
        draw_plain_text(cr, row.label, pad, y, content_w, font_name,
                        0.94, 0.93, 0.90, 0.95, true);
        draw_plain_text_right(cr, row.value, pad, y, content_w, font_name,
                              row.r, row.g, row.b, 0.98, true);
        if (row.has_goal) {
            // Leave breathing room between the text baseline and progress bar.
            int by = y + line_h + bar_gap;
            double bx = pad;
            double bw = content_w;
            rounded_rect(cr, bx, by, bw, bar_h, bar_h / 2.0);
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.12);
            cairo_fill(cr);
            double fill_w = bw * row.fraction;
            if (fill_w > 0.5) {
                rounded_rect(cr, bx, by, std::max(static_cast<double>(bar_h), fill_w), bar_h,
                             bar_h / 2.0);
                cairo_set_source_rgba(cr, row.r, row.g, row.b, 0.80);
                cairo_fill(cr);
            }
            y += bar_gap + bar_h + gap / 2;
        }
        y += line_h + gap;
    }
}
