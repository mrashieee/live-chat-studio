#include "overlay.hpp"

bool stats_any_visible()
{
    return stats_show_comments || stats_show_subs || stats_show_gifts ||
           stats_show_raids || stats_show_superchat || stats_show_likes;
}

bool stats_need_animation_frame()
{
    return false;
}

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
    std::string label;
    std::string value;
    double fraction = 0.0;
    bool has_goal = false;
    double r = 1.0, g = 1.0, b = 1.0;
};

static std::string fmt_goal_number(double v)
{
    char buf[64];
    if (std::abs(v - std::round(v)) < 0.001)
        std::snprintf(buf, sizeof(buf), "%.0f", v);
    else
        std::snprintf(buf, sizeof(buf), "%.2f", v);
    return buf;
}

static std::string format_count_value(long long all, long long session, long long selected)
{
    (void)selected;
    if (stats_counter_scope == "session")
        return std::to_string(session);
    if (stats_counter_scope == "both")
        return std::to_string(session) + " (" + std::to_string(all) + " total)";
    return std::to_string(all);
}

static std::string format_money_value(const StreamCounters& all, const StreamCounters& session)
{
    char s_val[64], a_val[64];
    std::snprintf(s_val, sizeof(s_val), "%s%.2f", session.superchat_currency.c_str(),
                  session.superchat_total);
    std::snprintf(a_val, sizeof(a_val), "%s%.2f", all.superchat_currency.c_str(),
                  all.superchat_total);
    if (stats_counter_scope == "session")
        return s_val;
    if (stats_counter_scope == "both")
        return std::string(s_val) + " (" + a_val + " total)";
    return a_val;
}

void draw_stats_content(cairo_t* cr, int pad, int top, int content_w, int bottom,
                        int font_size, double scale)
{
    load_counters();
    std::vector<StatRow> rows;
    const bool use_session = stats_counter_scope == "session";
    auto add_count_row = [&](bool enabled, const char* label, long long all_value,
                             long long session_value, double goal, double r, double g, double b) {
        if (!enabled)
            return;
        StatRow row;
        row.label = label;
        row.r = r; row.g = g; row.b = b;
        long long selected = use_session ? session_value : all_value;
        row.value = format_count_value(all_value, session_value, selected);
        if (goal > 0.0) {
            row.has_goal = true;
            row.fraction = std::clamp(static_cast<double>(selected) / goal, 0.0, 1.0);
            row.value += " / " + fmt_goal_number(goal);
        }
        rows.push_back(row);
    };

    add_count_row(stats_show_subs, "Subs", counters.subs, session_counters.subs,
                  stats_sub_goal, 0.74, 0.58, 1.0);
    add_count_row(stats_show_gifts, "Gifts", counters.gifts, session_counters.gifts,
                  stats_gift_goal, 0.84, 0.66, 1.0);
    add_count_row(stats_show_raids, "Raids", counters.raids, session_counters.raids,
                  stats_raid_goal, 1.0, 0.55, 0.55);

    if (stats_show_superchat) {
        StatRow row;
        row.label = "Super Chat";
        row.r = 1.0; row.g = 0.82; row.b = 0.36;
        row.value = format_money_value(counters, session_counters);
        double selected_total = use_session ? session_counters.superchat_total
                                            : counters.superchat_total;
        if (stats_superchat_goal > 0.0) {
            row.has_goal = true;
            row.fraction = std::clamp(selected_total / stats_superchat_goal, 0.0, 1.0);
            char goal[64];
            std::snprintf(goal, sizeof(goal), "%.0f", stats_superchat_goal);
            row.value += " / ";
            row.value += goal;
        }
        rows.push_back(row);
    }

    add_count_row(stats_show_likes, "Likes", counters.likes, session_counters.likes,
                  stats_likes_goal, 1.0, 0.45, 0.55);
    add_count_row(stats_show_comments, "Comments", counters.comments, session_counters.comments,
                  stats_comments_goal, 0.78, 0.84, 0.94);

    if (rows.empty()) {
        if (interactive) {
            char font_small[32];
            std::snprintf(font_small, sizeof(font_small), "Sans %d", std::max(9, font_size - 2));
            draw_plain_text(cr, "Stats overlay - enable counters in Live Chat Studio",
                            pad, top + 4, content_w, font_small, 0.90, 0.88, 0.82, 0.9);
        }
        return;
    }

    char font_name[32];
    std::snprintf(font_name, sizeof(font_name), "Sans %d", font_size);
    const int bar_h = std::max(4, static_cast<int>(std::lround(5.0 * scale)));
    const int gap = std::max(4, static_cast<int>(std::lround(8.0 * scale)));
    const int line_h = static_cast<int>(std::lround(font_size * 1.45));
    int y = top;
    for (const auto& row : rows) {
        int needed = line_h + (row.has_goal ? bar_h + gap / 2 : 0);
        if (y + needed > bottom && y > top)
            break;
        draw_plain_text(cr, row.label, pad, y, content_w, font_name,
                        0.94, 0.93, 0.90, 0.95, true);
        draw_plain_text_right(cr, row.value, pad, y, content_w, font_name,
                              row.r, row.g, row.b, 0.98, true);
        if (row.has_goal) {
            int by = y + line_h - static_cast<int>(std::lround(2.0 * scale));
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
            y += bar_h + gap / 2;
        }
        y += line_h + gap;
    }
}
