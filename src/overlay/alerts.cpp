// Copyright (c) 2026 Muhammad Rashid K
#include "overlay.hpp"
#include "../common/winproc.hpp"

std::string alert_kind_for(const ChatMessage& msg)
{
    if (msg.kind == "superchat")
        return "superchat";
    if (msg.kind == "bits")
        return "bits";
    if (msg.kind == "sub") {
        if (msg.badge == "RAID") return "raid";
        if (msg.badge == "GIFT") return "gift";
        if (msg.badge == "ANNOUNCE") return "announce";
        if (msg.badge == "MEMBER") return "member";
        if (msg.badge == "SUB" || msg.badge == "RESUB") return "sub";
    }
    return "";
}

bool is_alert_event(const ChatMessage& msg)
{
    if (msg.kind == "superchat")
        return alert_show_superchat;
    if (msg.kind == "bits")
        return alert_show_bits;
    if (msg.kind != "sub")
        return false;
    if (msg.badge == "RAID")
        return alert_show_raids;
    if (msg.badge == "GIFT")
        return alert_show_gifts;
    if (msg.badge == "ANNOUNCE")
        return alert_show_announcements;
    if (msg.badge == "MEMBER")
        return alert_show_memberships;
    if (msg.badge == "SUB" || msg.badge == "RESUB")
        return alert_show_subs;
    return true;
}

static const std::string& alert_image_for_kind(const std::string& kind)
{
    static const std::string empty;
    if (kind == "superchat") return alert_image_superchat;
    if (kind == "gift") return alert_image_gift;
    if (kind == "raid") return alert_image_raid;
    if (kind == "bits") return alert_image_bits;
    if (kind == "sub" || kind == "member" || kind == "announce") return alert_image_sub;
    return empty;
}

static std::string replace_all(std::string text, const std::string& from, const std::string& to)
{
    if (from.empty())
        return text;
    size_t pos = 0;
    while ((pos = text.find(from, pos)) != std::string::npos) {
        text.replace(pos, from.size(), to);
        pos += to.size();
    }
    return text;
}

static std::string platform_label(const std::string& p)
{
    if (p == "yt") return "YouTube";
    if (p == "tw") return "Twitch";
    if (p == "kk") return "Kick";
    return "Live";
}

static void spawn_program(const std::vector<std::string>& args)
{
    if (args.empty())
        return;
#ifdef _WIN32
    if (!win_spawn_detached(args))
        std::fprintf(stderr, "[alerts] failed to launch %s\n", args[0].c_str());
#else
    std::vector<gchar*> argv;
    argv.reserve(args.size() + 1);
    for (const auto& a : args)
        argv.push_back(const_cast<gchar*>(a.c_str()));
    argv.push_back(nullptr);
    GError* err = nullptr;
    g_spawn_async(nullptr, argv.data(), nullptr, G_SPAWN_SEARCH_PATH,
                  nullptr, nullptr, nullptr, &err);
    if (err) {
        std::fprintf(stderr, "[alerts] failed to launch %s: %s\n",
                     args[0].c_str(), err->message);
        g_error_free(err);
    }
#endif
}

static const std::string& alert_sound_for_kind(const std::string& kind)
{
    static const std::string empty;
    if (kind == "superchat") return alert_sound_superchat;
    if (kind == "gift") return alert_sound_gift;
    if (kind == "raid") return alert_sound_raid;
    if (kind == "bits") return alert_sound_bits;
    if (kind == "sub" || kind == "member" || kind == "announce") return alert_sound_sub;
    return empty;
}

#ifdef _WIN32
static std::string ps_escape(const std::string& value)
{
    std::string out;
    out.reserve(value.size() + 8);
    for (char c : value) {
        if (c == '\'')
            out += "''";
        else
            out += c;
    }
    return out;
}
#endif

void play_alert_feedback(const ChatMessage& msg)
{
    if (alert_sound_enabled) {
        std::string chosen = alert_sound_for_kind(alert_kind_for(msg));
        if (trim_copy(chosen).empty())
            chosen = alert_sound_file;
        std::string sound = expand_home_path(trim_copy(chosen));
        if (!sound.empty() && fs::exists(sound)) {
#ifdef _WIN32
            std::string cmd =
                "Add-Type -AssemblyName presentationCore; "
                "$p = New-Object System.Windows.Media.MediaPlayer; "
                "$p.Open([Uri]'" + ps_escape(sound) + "'); $p.Play(); Start-Sleep -Milliseconds 1600";
            spawn_program({"powershell.exe", "-NoProfile", "-Sta", "-WindowStyle", "Hidden", "-Command", cmd});
#else
            std::vector<std::string> args;
            if (g_find_program_in_path("pw-play"))
                args = {"pw-play", sound};
            else if (g_find_program_in_path("paplay"))
                args = {"paplay", sound};
            else if (g_find_program_in_path("mpv"))
                args = {"mpv", "--no-video", "--really-quiet", sound};
            spawn_program(args);
#endif
        }
    }
#ifdef _WIN32
    if (alert_tts_enabled) {
#else
    if (alert_tts_enabled && g_find_program_in_path("spd-say")) {
#endif
        std::string text = alert_tts_template;
        text = replace_all(text, "{platform}", platform_label(msg.platform));
        text = replace_all(text, "{badge}", msg.badge);
        text = replace_all(text, "{author}", msg.author);
        text = replace_all(text, "{text}", msg.text);
        text = replace_all(text, "\x01", "");
        text = replace_all(text, "\x02", "");
        text = trim_copy(text);
        if (!text.empty()) {
#ifdef _WIN32
            std::string cmd =
                "Add-Type -AssemblyName System.Speech; "
                "(New-Object System.Speech.Synthesis.SpeechSynthesizer).Speak('" +
                ps_escape(text) + "')";
            spawn_program({"powershell.exe", "-NoProfile", "-WindowStyle", "Hidden", "-Command", cmd});
#else
            spawn_program({"spd-say", "-w", text});
#endif
        }
    }
}

static void ensure_alert_feedback()
{
    if (alert_events.empty()) {
        alert_feedback_played = false;
        return;
    }
    if (!alert_feedback_played) {
        alert_feedback_played = true;
        current_alert_started = std::chrono::steady_clock::now();
        play_alert_feedback(alert_events.front().msg);
    }
}

void prune_expired_alerts()
{
    if (!alerts_mode)
        return;
    ensure_alert_feedback();
    auto now = std::chrono::steady_clock::now();
    auto ttl = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
        std::chrono::duration<double>(alert_duration_seconds));
    bool popped = false;
    while (!alert_events.empty() && alert_events.front().expires_at <= now) {
        alert_events.pop_front();
        popped = true;
        if (!alert_events.empty())
            alert_events.front().expires_at = now + ttl;
    }
    if (popped) {
        alert_feedback_played = false;
        ensure_alert_feedback();
    }
}

static bool alert_transition_active()
{
    if (alert_events.empty())
        return false;
    auto now = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(now - current_alert_started).count();
    double remaining = std::chrono::duration<double>(alert_events.front().expires_at - now).count();
    return elapsed < 0.35 || remaining < 0.35;
}

int alert_timeout_ms()
{
    if (!alerts_mode || alert_events.empty())
        return -1;
    auto now = std::chrono::steady_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                  alert_events.front().expires_at - now).count();
    if (alert_transition_active())
        return ms <= 0 ? 0 : std::min<long long>(std::max<long long>(ms, 1), 33);
    if (ms <= 0)
        return 0;
    return static_cast<int>(std::min<long long>(ms + 10, 30000));
}

bool alerts_need_animation_frame()
{
    return alerts_mode && alert_transition_active();
}

static void push_alert(ChatMessage msg, std::chrono::steady_clock::time_point now, bool front)
{
    auto ttl = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
        std::chrono::duration<double>(alert_duration_seconds));
    AlertEvent ev{std::move(msg), now + ttl};
    if (front && !alert_events.empty()) {
        alert_events.front().expires_at = now;
        alert_events.push_front(std::move(ev));
    } else {
        if (alert_events.empty())
            ev.expires_at = now + ttl;
        alert_events.push_back(std::move(ev));
    }
    while (alert_events.size() > kAlertQueueMax)
        alert_events.pop_front();
    alert_feedback_played = false;
}

static std::vector<ChatMessage> demo_events_for_kind(const std::string& kind)
{
    if (kind == "sub")
        return {{"tw", "sub", "SubFan", "Subscribed at Tier 1", "SUB"}};
    if (kind == "gift")
        return {{"tw", "sub", "GiftGoblin", "Gifted 5 Tier 1 subs", "GIFT"}};
    if (kind == "raid")
        return {{"tw", "sub", "RaidLeader", "12 raiders from PixelPals", "RAID"}};
    if (kind == "bits")
        return {{"tw", "bits", "BitLord", "cheer500 nice overlay", "500 bits"}};
    if (kind == "member")
        return {{"yt", "sub", "MemberMike", "Became a channel member", "MEMBER"}};
    if (kind == "superchat")
        return {{"yt", "superchat", "BigSpender", "Great stream! Keep it up.", "$9.99"}};
    if (kind == "announce")
        return {{"tw", "sub", "ModTeam", "Announcement: stream starts now!", "ANNOUNCE"}};
    if (kind == "kick")
        return {{"kk", "sub", "KickFan", "Gifted 3 subscriptions", "GIFT"}};
    return {
        {"tw", "sub", "SubFan", "Subscribed at Tier 1", "SUB"},
        {"tw", "sub", "GiftGoblin", "Gifted 5 Tier 1 subs", "GIFT"},
        {"tw", "sub", "RaidLeader", "12 raiders from PixelPals", "RAID"},
        {"tw", "bits", "BitLord", "cheer500 nice overlay", "500 bits"},
        {"yt", "sub", "MemberMike", "Became a channel member", "MEMBER"},
        {"yt", "superchat", "StickerStar", "Sent a Super Sticker", "$4.99"},
        {"yt", "superchat", "BigSpender", "Great stream! Keep it up.", "$9.99"},
    };
}

void inject_demo_alerts()
{
    if (!alerts_mode)
        return;
    auto now = std::chrono::steady_clock::now();
    for (auto& msg : demo_events_for_kind("all"))
        push_alert(std::move(msg), now, false);
    alert_feedback_played = false;
    std::fprintf(stderr, "[alerts] injected demo alerts (duration %.1fs)\n",
                 alert_duration_seconds);
    request_render();
}

void handle_alert_command(const std::string& cmd)
{
    if (!alerts_mode)
        return;
    if (cmd.rfind("alert-skip", 0) == 0) {
        if (!alert_events.empty()) {
            alert_events.pop_front();
            auto now = std::chrono::steady_clock::now();
            auto ttl = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                std::chrono::duration<double>(alert_duration_seconds));
            if (!alert_events.empty())
                alert_events.front().expires_at = now + ttl;
            alert_feedback_played = false;
        }
        std::fprintf(stderr, "[alerts] skipped current alert\n");
        request_render();
    } else if (cmd.rfind("alert-clear", 0) == 0) {
        alert_events.clear();
        alert_feedback_played = false;
        std::fprintf(stderr, "[alerts] queue cleared\n");
        request_render();
    } else if (cmd.rfind("alert-test", 0) == 0) {
        std::string kind = trim_copy(cmd.substr(std::string("alert-test").size()));
        if (kind.empty())
            kind = "all";
        auto now = std::chrono::steady_clock::now();
        bool first = true;
        for (auto& msg : demo_events_for_kind(kind)) {
            push_alert(std::move(msg), now, first);
            first = false;
        }
        alert_feedback_played = false;
        std::fprintf(stderr, "[alerts] test event: %s\n", kind.c_str());
        request_render();
    }
}

void draw_alerts_content(cairo_t* cr, int pad, int top, int bottom, int content_w,
                         int font_size, double scale)
{
    if (alert_events.empty()) {
        if (!interactive)
            return;
        char font_small[32];
        std::snprintf(font_small, sizeof(font_small), "Sans %d", std::max(9, font_size - 2));
        int y = top + 4;
        y += draw_plain_text(cr, "Event alerts - waiting for events", pad, y,
                             content_w, font_small, 0.96, 0.78, 0.42, 0.96, true) + 8;
        y += draw_plain_text(cr, "Twitch / Kick: subs, resubs, gifts, raids and bits", pad, y,
                             content_w, font_small, 0.86, 0.78, 0.98, 0.92) + 4;
        y += draw_plain_text(cr, "YouTube: Super Chats, Super Stickers and memberships",
                             pad, y, content_w, font_small, 0.86, 0.78, 0.98, 0.92) + 8;
        draw_plain_text(cr, "Drag to move  |  Right-drag to resize  |  OP -/+ opacity",
                        pad, y, content_w, font_small, 0.78, 0.78, 0.84, 0.85);
        return;
    }

    ensure_alert_feedback();
    const AlertEvent& ev = alert_events.front();
    auto now = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(now - current_alert_started).count();
    double remaining = std::chrono::duration<double>(ev.expires_at - now).count();
    double transition = 0.30;
    double in_t = std::clamp(elapsed / transition, 0.0, 1.0);
    double out_t = std::clamp(remaining / transition, 0.0, 1.0);
    double alpha = std::min(in_t, out_t);
    // Ease out cubic and slide in from above.
    double eased = 1.0 - std::pow(1.0 - in_t, 3.0);
    double slide_y = -(1.0 - eased) * 14.0 * scale;

    std::string kind = alert_kind_for(ev.msg);
    const std::string& image_spec = alert_image_for_kind(kind);
    AlertImage* image = image_spec.empty() ? nullptr : get_alert_image(image_spec);
    double gap = std::max(6.0, 12.0 * scale);
    double image_size = 64.0 * scale;
    int img_space = image ? static_cast<int>(std::lround(image_size + gap)) : 0;
    int text_w = std::max(80, content_w - img_space);

    cairo_save(cr);
    cairo_rectangle(cr, pad, top, content_w, std::max(0, bottom - top));
    cairo_clip(cr);
    cairo_push_group(cr);
    cairo_translate(cr, 0.0, slide_y);

    MessageLayout ml = build_message_layout(cr, ev.msg, pad, text_w, font_size, scale);
    double card_extra = std::max(2.0, 4.0 * scale);
    draw_message_at(cr, pad, top + card_extra, text_w, ev.msg, ml, scale);

    if (image && image->surface && image->width > 0 && image->height > 0) {
        double ix = pad + content_w - image_size;
        double iy = top + card_extra;
        double aspect = static_cast<double>(image->width) / image->height;
        double dw = image_size;
        double dh = image_size / aspect;
        if (dh > image_size) {
            dh = image_size;
            dw = image_size * aspect;
            ix += (image_size - dw);
        }
        cairo_save(cr);
        cairo_translate(cr, ix + (image_size - dw) / 2.0, iy + (image_size - dh) / 2.0);
        cairo_scale(cr, dw / image->width, dh / image->height);
        cairo_set_source_surface(cr, image->surface, 0, 0);
        cairo_paint(cr);
        cairo_restore(cr);
    }

    if (alert_events.size() > 1) {
        char more[64];
        std::snprintf(more, sizeof(more), "+%zu queued", alert_events.size() - 1);
        char font_small[32];
        std::snprintf(font_small, sizeof(font_small), "Sans %d", std::max(8, font_size - 2));
        draw_plain_text(cr, more, pad,
                        static_cast<int>(top + card_extra + ml.height + gap),
                        text_w, font_small, 0.78, 0.78, 0.84, 0.78);
    }
    cairo_pop_group_to_source(cr);
    cairo_paint_with_alpha(cr, std::clamp(alpha, 0.0, 1.0));
    cairo_restore(cr);
}
