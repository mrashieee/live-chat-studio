// Copyright (c) 2026 Muhammad Rashid K
#include "studio.hpp"

static const char* const kGoalSources[] = {"subs", "gifts", "raids", "superchat",
                                             "superchat_count", "likes", "views", "comments", nullptr};
static const char* const kGoalSourceLabels[] = {"Subscribers / Subs", "Gifted Memberships / Gifts",
                                                 "Raids", "Super Chat total", "Super Chat count",
                                                 "Likes", "Live views", "Chats", nullptr};
static const char* const kCounterSources[] = {"manual", "subs", "gifts", "raids", "superchat",
                                               "superchat_count", "likes", "views", "comments", nullptr};
static const char* const kCounterSourceLabels[] = {"Manual (+ / - buttons)", "Subscribers / Subs",
                                                    "Gifted Memberships / Gifts", "Raids",
                                                    "Super Chat total", "Super Chat count",
                                                    "Likes", "Live views", "Chats", nullptr};
static const char* const kCounterPlatforms[] = {"all", "yt", "tw", "kk", nullptr};
static const char* const kCounterPlatformLabels[] = {"All platforms (combined)", "YouTube",
                                                      "Twitch", "Kick", nullptr};
static const char* const kTickerSources[] = {"comments", "alerts", nullptr};
static const char* const kTickerSourceLabels[] = {"Chats", "Alerts", nullptr};
static const char* const kWidgetTypes[] = {"counter", "stopwatch", "text", "image", "countdown",
                                           "clock", "goal", "ticker", "video", nullptr};

static std::string widget_type_label(const std::string& type)
{
    if (type == "counter") return "Counter";
    if (type == "stopwatch") return "Stopwatch";
    if (type == "text") return "Text";
    if (type == "image") return "Image / GIF";
    if (type == "countdown") return "Countdown";
    if (type == "clock") return "Clock";
    if (type == "goal") return "Goal";
    if (type == "ticker") return "Ticker";
    if (type == "video") return "Embedded video";
    return type;
}

static const char* widget_type_icon(const std::string& type)
{
    if (type == "counter") return "list-add-symbolic";
    if (type == "stopwatch") return "timer-symbolic";
    if (type == "text") return "text-x-generic-symbolic";
    if (type == "image") return "image-x-generic-symbolic";
    if (type == "countdown") return "alarm-symbolic";
    if (type == "clock") return "preferences-system-time-symbolic";
    if (type == "goal") return "emblem-ok-symbolic";
    if (type == "ticker") return "view-list-symbolic";
    if (type == "video") return "video-display-symbolic";
    return "applications-graphics-symbolic";
}

static std::string default_title_for(const std::string& type)
{
    if (type == "counter") return "Counter";
    if (type == "stopwatch") return "Stopwatch";
    if (type == "text") return "Text";
    if (type == "image") return "Image";
    if (type == "countdown") return "Countdown";
    if (type == "clock") return "Clock";
    if (type == "goal") return "Goal";
    if (type == "ticker") return "Recent chat";
    if (type == "video") return "Embedded video";
    return "";
}

static int index_of(const char* const* items, const std::string& value, int fallback)
{
    for (int i = 0; items[i]; ++i) {
        if (value == items[i])
            return i;
    }
    return fallback;
}

static void update_widget_empty_state()
{
    if (!g_widget_placeholder)
        return;
    bool any = false;
    for (WidgetUi* ui : g_widget_uis) {
        if (ui && !ui->removed) {
            any = true;
            break;
        }
    }
    gtk_widget_set_visible(g_widget_placeholder, !any);
}

void update_widget_def(WidgetUi* ui)
{
    if (!ui)
        return;
    if (ui->title_entry)
        ui->def.title = trim_copy(gtk_editable_get_text(GTK_EDITABLE(ui->title_entry)));
    if (ui->show_switch)
        ui->def.show_title = gtk_switch_get_active(ui->show_switch);
    if (ui->title_pos_dropdown) {
        const char* positions[] = {"above", "below", "before", "after"};
        guint idx = gtk_drop_down_get_selected(ui->title_pos_dropdown);
        ui->def.title_pos = positions[idx <= 3 ? idx : 0];
    }
    if (ui->title_align_dropdown) {
        const char* aligns[] = {"left", "center", "right"};
        guint idx = gtk_drop_down_get_selected(ui->title_align_dropdown);
        ui->def.title_align = aligns[idx <= 2 ? idx : 0];
    }
    if (ui->text_entry)
        ui->def.text = trim_copy(gtk_editable_get_text(GTK_EDITABLE(ui->text_entry)));
    if (ui->image_entry)
        ui->def.image_path = trim_copy(gtk_editable_get_text(GTK_EDITABLE(ui->image_entry)));
    if (ui->font_family_entry) {
        std::string ff = trim_copy(gtk_editable_get_text(GTK_EDITABLE(ui->font_family_entry)));
        ui->def.font_family = ff.empty() ? "Sans" : ff;
    }
    if (ui->align_dropdown) {
        const char* aligns[] = {"left", "center", "right"};
        guint idx = gtk_drop_down_get_selected(ui->align_dropdown);
        ui->def.text_align = aligns[idx <= 2 ? idx : 0];
    }
    if (ui->text_color_button)
        ui->def.text_color = rgba_to_hex(gtk_color_dialog_button_get_rgba(ui->text_color_button));
    if (ui->text_shadow_switch)
        ui->def.text_shadow = gtk_switch_get_active(ui->text_shadow_switch);
    if (ui->source_dropdown) {
        guint idx = gtk_drop_down_get_selected(ui->source_dropdown);
        if (ui->def.type == "ticker") {
            const char* const* items = kTickerSources;
            ui->def.counter_source = items[idx <= 1 ? idx : 0];
        } else if (ui->def.type == "counter") {
            const char* const* items = kCounterSources;
            ui->def.stat_source = items[idx <= 8 ? idx : 0];
        } else {
            const char* const* items = kGoalSources;
            ui->def.counter_source = items[idx <= 7 ? idx : 0];
        }
    }
    if (ui->platform_dropdown) {
        guint idx = gtk_drop_down_get_selected(ui->platform_dropdown);
        const char* const* items = kCounterPlatforms;
        ui->def.counter_platform = items[idx <= 3 ? idx : 0];
    }
    if (ui->goal_spin)
        ui->def.goal = gtk_spin_button_get_value(ui->goal_spin);
    if (ui->countdown_spin)
        ui->def.countdown_seconds = gtk_spin_button_get_value(ui->countdown_spin);
    if (ui->opacity_spin)
        ui->def.opacity = gtk_spin_button_get_value(ui->opacity_spin) / 100.0;
    if (ui->corner_spin)
        ui->def.corner_radius = gtk_spin_button_get_value(ui->corner_spin);
    if (ui->font_spin)
        ui->def.font_size = gtk_spin_button_get_value(ui->font_spin);
    if (ui->scale_spin)
        ui->def.scale = gtk_spin_button_get_value(ui->scale_spin);
    if (ui->pip_entry)
        ui->def.pip_source = trim_copy(gtk_editable_get_text(GTK_EDITABLE(ui->pip_entry)));
    if (ui->pip_opacity_spin)
        ui->def.pip_opacity = gtk_spin_button_get_value(ui->pip_opacity_spin) / 100.0;
    if (ui->pip_fit_dropdown) {
        guint idx = gtk_drop_down_get_selected(ui->pip_fit_dropdown);
        ui->def.pip_fit = idx == 1 ? "cover" : "contain";
    }
    if (ui->pip_loop_switch)
        ui->def.pip_loop = gtk_switch_get_active(ui->pip_loop_switch);
    if (ui->output_dropdown) {
        guint idx = gtk_drop_down_get_selected(ui->output_dropdown);
        if (idx > 0 && idx - 1 < g_output_names.size())
            ui->def.output_name = g_output_names[idx - 1];
        else
            ui->def.output_name.clear();
    }
    if (ui->layer_dropdown) {
        static const char* const layers[] = {"overlay", "top", "bottom", "background"};
        guint idx = gtk_drop_down_get_selected(ui->layer_dropdown);
        ui->def.layer = layers[idx <= 3 ? idx : 0];
    }
    if (ui->privacy_switch)
        ui->def.privacy = gtk_switch_get_active(ui->privacy_switch);
}

void persist_widget_defs()
{
    std::vector<WidgetDef> defs;
    for (WidgetUi* ui : g_widget_uis) {
        if (!ui || ui->removed)
            continue;
        update_widget_def(ui);
        defs.push_back(ui->def);
    }
    if (!write_widgets(defs))
        set_status("Failed to write widgets.conf");
}

static void reload_widget_process(const std::string& id)
{
    std::string out;
    run_cmd(tool_args("live-chat-widget", {id, "reload-widget"}), &out);
}

// Title alignment only applies to Above/Below positions. For Before/After the
// title shares the value line, so gray out the alignment row.
static void update_title_align_sensitivity(WidgetUi* ui)
{
    if (!ui || !ui->title_pos_dropdown || !ui->title_align_row)
        return;
    guint idx = gtk_drop_down_get_selected(ui->title_pos_dropdown);
    bool enabled = idx <= 1; // Above text (0) / Below text (1)
    gtk_widget_set_sensitive(GTK_WIDGET(ui->title_align_row), enabled);
    if (ui->title_align_dropdown)
        gtk_widget_set_sensitive(GTK_WIDGET(ui->title_align_dropdown), enabled);
}

static void restart_widget_process(const std::string& id)
{
    std::string out;
    int rc = run_cmd(tool_args("live-chat-widget", {id, "quit"}), &out);
    if (rc != 0)
        return;
    g_timeout_add(350, [](gpointer data) -> gboolean {
        auto* idp = static_cast<std::string*>(data);
        spawn_widget_process(*idp);
        delete idp;
        g_timeout_add(1500, [](gpointer) -> gboolean {
            refresh_states();
            return G_SOURCE_REMOVE;
        }, nullptr);
        return G_SOURCE_REMOVE;
    }, new std::string(id));
}

static void on_widget_field_changed(GtkWidget*, gpointer data)
{
    auto* ui = static_cast<WidgetUi*>(data);
    if (!ui || ui->removed)
        return;
    std::string old_output = ui->def.output_name;
    update_widget_def(ui);
    update_title_align_sensitivity(ui);
    persist_widget_defs();
    if (ui->def.output_name != old_output) {
        restart_widget_process(ui->def.id);
        if (ui->def.output_name.empty())
            set_status("Widget " + ui->def.id + " moved to the global display");
        else
            set_status("Widget " + ui->def.id + " moved to " + ui->def.output_name);
    } else {
        reload_widget_process(ui->def.id);
        set_status("Updated widget " + ui->def.id);
    }
    refresh_states();
}

static void on_widget_field_notify(GObject*, GParamSpec*, gpointer data)
{
    on_widget_field_changed(nullptr, data);
}

static void connect_widget_signals(WidgetUi* ui)
{
    auto connect_entry = [&](GtkWidget* w) {
        if (w)
            g_signal_connect(w, "changed", G_CALLBACK(on_widget_field_changed), ui);
    };
    auto connect_switch = [&](GtkWidget* w) {
        if (w)
            g_signal_connect(w, "notify::active", G_CALLBACK(on_widget_field_notify), ui);
    };
    auto connect_spin = [&](GtkWidget* w) {
        if (w)
            g_signal_connect(w, "value-changed", G_CALLBACK(on_widget_field_changed), ui);
    };
    auto connect_dropdown = [&](GtkWidget* w) {
        if (w)
            g_signal_connect(w, "notify::selected", G_CALLBACK(on_widget_field_notify), ui);
    };
    connect_entry(GTK_WIDGET(ui->title_entry));
    connect_entry(GTK_WIDGET(ui->text_entry));
    connect_entry(GTK_WIDGET(ui->image_entry));
    connect_entry(GTK_WIDGET(ui->font_family_entry));
    connect_switch(GTK_WIDGET(ui->show_switch));
    connect_switch(GTK_WIDGET(ui->text_shadow_switch));
    if (ui->text_color_button)
        g_signal_connect(ui->text_color_button, "notify::rgba", G_CALLBACK(on_widget_field_notify), ui);
    connect_dropdown(GTK_WIDGET(ui->align_dropdown));
    connect_spin(GTK_WIDGET(ui->goal_spin));
    connect_spin(GTK_WIDGET(ui->countdown_spin));
    connect_spin(GTK_WIDGET(ui->opacity_spin));
    connect_spin(GTK_WIDGET(ui->corner_spin));
    connect_spin(GTK_WIDGET(ui->font_spin));
    connect_spin(GTK_WIDGET(ui->scale_spin));
    connect_dropdown(GTK_WIDGET(ui->source_dropdown));
    connect_dropdown(GTK_WIDGET(ui->title_pos_dropdown));
    connect_dropdown(GTK_WIDGET(ui->title_align_dropdown));
    connect_entry(GTK_WIDGET(ui->pip_entry));
    connect_spin(GTK_WIDGET(ui->pip_opacity_spin));
    connect_switch(GTK_WIDGET(ui->pip_loop_switch));
    connect_dropdown(GTK_WIDGET(ui->pip_fit_dropdown));
    connect_dropdown(GTK_WIDGET(ui->output_dropdown));
    connect_dropdown(GTK_WIDGET(ui->layer_dropdown));
    connect_switch(GTK_WIDGET(ui->privacy_switch));
}

static void on_widget_remove(WidgetUi* ui)
{
    std::string out;
    run_cmd(tool_args("live-chat-widget", {ui->def.id, "quit"}), &out);
    ui->removed = true;
    persist_widget_defs();
    cleanup_widget_files(ui->def.id);
    for (GtkWidget* row : ui->rows) {
        if (row)
            gtk_widget_set_visible(row, FALSE);
    }
    update_widget_empty_state();
    set_status("Removed widget " + ui->def.id + " and its state files");
    refresh_states();
}

void on_widget_button(GtkButton* button, gpointer data)
{
    auto* ui = static_cast<WidgetUi*>(data);
    if (!ui)
        return;
    const char* action = static_cast<const char*>(g_object_get_data(G_OBJECT(button), "action"));
    if (!action)
        return;
    if (std::string(action) == "remove") {
        on_widget_remove(ui);
        return;
    }
    persist_widget_defs();
    std::string out;
    int rc = run_cmd(tool_args("live-chat-widget", {ui->def.id, action}), &out);
    if (rc == 0)
        set_status(std::string(ui->def.id) + ": " + action);
    else
        set_status_from_error("Widget action failed", out);
    refresh_states();
}

static GtkWidget* add_widget_button(AdwActionRow* row, WidgetUi* ui, const char* label,
                                    const char* action, bool suggested)
{
    std::string act = action ? action : "";
    const char* icon = "document-edit-symbolic";
    if (act == "increment") icon = "list-add-symbolic";
    else if (act == "decrement") icon = "list-remove-symbolic";
    else if (act == "reset" || act == "reset-stopwatch" || act == "reset-countdown")
        icon = "edit-undo-symbolic";
    else if (act == "toggle-stopwatch" || act == "toggle-countdown" ||
             act == "toggle-video-pause" || act == "toggle-pip-pause")
        icon = "media-playback-start-symbolic";
    else if (act == "toggle-video-loop" || act == "toggle-pip-loop")
        icon = "media-playlist-repeat-symbolic";
    else if (act == "reload-video" || act == "pip-reload")
        icon = "view-refresh-symbolic";
    else if (act == "toggle-privacy")
        icon = "view-conceal-symbolic";
    else if (act == "toggle-edit")
        icon = "document-edit-symbolic";
    else if (act == "remove")
        icon = "edit-delete-symbolic";
    const char* css = suggested ? "suggested-action"
                      : act == "remove" ? "destructive-action" : nullptr;
    GtkWidget* btn = make_content_button(label, icon, css);
    gtk_widget_set_valign(btn, GTK_ALIGN_CENTER);
    g_object_set_data_full(G_OBJECT(btn), "action", g_strdup(action), g_free);
    if (ui && !ui->def.id.empty()) {
        std::string wkey = "widget-" + ui->def.id;
        if (act == "toggle-privacy")
            register_state_button(btn, wkey, "privacy");
        else if (act == "toggle-edit")
            register_state_button(btn, wkey, "edit");
        else if (act == "toggle-video-loop" || act == "toggle-pip-loop")
            register_state_button(btn, wkey, "loop");
        else if (act == "toggle-video-pause" || act == "toggle-pip-pause")
            register_state_button(btn, wkey, "paused");
        else if (act == "toggle-stopwatch")
            register_state_button(btn, wkey, "running");
        else if (act == "toggle-countdown")
            register_state_button(btn, wkey, "countdown_running");
    }
    g_signal_connect(btn, "clicked", G_CALLBACK(on_widget_button), ui);
    adw_action_row_add_suffix(row, btn);
    return btn;
}

static void add_widget_entry(WidgetUi* ui, const char* title, const std::string& value,
                             AdwEntryRow** out)
{
    AdwEntryRow* entry = ADW_ENTRY_ROW(adw_entry_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(entry), title);
    gtk_editable_set_text(GTK_EDITABLE(entry), value.c_str());
    *out = entry;
    if (ui->expander)
        adw_expander_row_add_row(ui->expander, GTK_WIDGET(entry));
}

static GtkSpinButton* add_widget_spin(WidgetUi* ui, const char* title, const char* subtitle,
                                      double min, double max, double step, int digits,
                                      double value)
{
    GtkSpinButton* spin = nullptr;
    AdwActionRow* row = make_spin_row(title, subtitle, min, max, step, digits, &spin);
    gtk_spin_button_set_value(spin, value);
    if (ui->expander)
        adw_expander_row_add_row(ui->expander, GTK_WIDGET(row));
    return spin;
}

static void add_widget_row(WidgetUi* ui, AdwActionRow* row)
{
    if (ui->expander && row)
        adw_expander_row_add_row(ui->expander, GTK_WIDGET(row));
}

void create_widget_ui(const WidgetDef& def)
{
    auto* ui = new WidgetUi;
    ui->def = def;

    AdwExpanderRow* expander = ADW_EXPANDER_ROW(adw_expander_row_new());
    ui->expander = expander;
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(expander),
                                  (widget_type_label(def.type) + " · " + def.id).c_str());
    adw_expander_row_set_subtitle(expander, "Current: -");
    GtkWidget* icon = gtk_image_new_from_icon_name(widget_type_icon(def.type));
    gtk_widget_set_valign(icon, GTK_ALIGN_CENTER);
    adw_expander_row_add_prefix(expander, icon);
    ui->rows.push_back(GTK_WIDGET(expander));
    if (g_widgets_group)
        adw_preferences_group_add(g_widgets_group, GTK_WIDGET(expander));

    if (def.type == "text") {
        add_widget_entry(ui, "Text", def.text, &ui->text_entry);
        add_widget_entry(ui, "Font family", def.font_family, &ui->font_family_entry);
        const char* aligns[] = {"left", "center", "right", nullptr};
        AdwActionRow* align_row = make_dropdown_row_options(
            "Text alignment", "Horizontal text alignment inside the widget", aligns,
            &ui->align_dropdown);
        gtk_drop_down_set_selected(ui->align_dropdown, index_of(aligns, def.text_align, 0));
        add_widget_row(ui, align_row);
        GdkRGBA text_color{};
        if (!parse_hex_color(def.text_color, text_color))
            text_color = {0.96f, 0.96f, 0.98f, 1.0f};
        AdwActionRow* color_row = make_color_row(
            "Text color", "Text color (outline is optional)", text_color, &ui->text_color_button);
        add_widget_row(ui, color_row);
        AdwActionRow* shadow_row = make_switch_row(
            "Text outline", "Draw a dark outline/shadow behind text for busy backgrounds",
            def.text_shadow, &ui->text_shadow_switch);
        add_widget_row(ui, shadow_row);
    } else if (def.type == "image") {
        add_widget_entry(ui, "Image or GIF path / URL", def.image_path, &ui->image_entry);
        attach_file_picker(ui->image_entry, "Choose image or GIF for widget", false);
    } else if (def.type == "video") {
        AdwActionRow* hint_row = ADW_ACTION_ROW(adw_action_row_new());
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(hint_row), "Embedded video source");
        adw_action_row_set_subtitle(hint_row,
            "Local path (for example /home/me/tutorial.mp4) or direct URL (https://..., HLS m3u8). A video: prefix is optional. Requires ffmpeg and ffprobe; playback is video-only/silent.");
        adw_action_row_set_subtitle_lines(hint_row, 3);
        add_widget_row(ui, hint_row);
        add_widget_entry(ui, "Video path or URL", def.pip_source, &ui->pip_entry);
        const char* fits[] = {"Contain (show full frame)", "Cover (fill and crop)", nullptr};
        AdwActionRow* fit_row = make_dropdown_row_options(
            "Video fit", "How the embedded video fills the widget frame", fits,
            &ui->pip_fit_dropdown);
        gtk_drop_down_set_selected(ui->pip_fit_dropdown, def.pip_fit == "cover" ? 1 : 0);
        add_widget_row(ui, fit_row);
        ui->pip_opacity_spin = add_widget_spin(
            ui, "Video opacity (%)", "Transparency of the embedded video content",
            0.0, 100.0, 5.0, 0, std::round(def.pip_opacity * 100.0));
        AdwActionRow* loop_row = make_switch_row(
            "Loop video", "Restart from the beginning when a local video ends",
            def.pip_loop, &ui->pip_loop_switch);
        add_widget_row(ui, loop_row);
    } else if (def.type == "counter" || def.type == "goal") {
        AdwActionRow* source_row = ADW_ACTION_ROW(adw_action_row_new());
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(source_row),
            def.type == "counter" ? "Counter source" : "Goal counter source");
        GtkWidget* dd = gtk_drop_down_new_from_strings(
            def.type == "counter" ? kCounterSourceLabels : kGoalSourceLabels);
        gtk_drop_down_set_selected(GTK_DROP_DOWN(dd),
            index_of(def.type == "counter" ? kCounterSources : kGoalSources,
                     def.type == "counter" ? def.stat_source : def.counter_source, 0));
        gtk_widget_set_valign(dd, GTK_ALIGN_CENTER);
        adw_action_row_add_suffix(source_row, dd);
        ui->source_dropdown = GTK_DROP_DOWN(dd);
        add_widget_row(ui, source_row);

        AdwActionRow* platform_row = ADW_ACTION_ROW(adw_action_row_new());
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(platform_row), "Counter platform");
        adw_action_row_set_subtitle(platform_row,
            "Use a platform row from Statistics, or All platforms for the combined total");
        GtkWidget* pdd = gtk_drop_down_new_from_strings(kCounterPlatformLabels);
        gtk_drop_down_set_selected(GTK_DROP_DOWN(pdd),
                                   index_of(kCounterPlatforms, def.counter_platform, 0));
        gtk_widget_set_valign(pdd, GTK_ALIGN_CENTER);
        adw_action_row_add_suffix(platform_row, pdd);
        ui->platform_dropdown = GTK_DROP_DOWN(pdd);
        add_widget_row(ui, platform_row);

        AdwActionRow* hint_row = ADW_ACTION_ROW(adw_action_row_new());
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(hint_row), "Live statistics source");
        adw_action_row_set_subtitle(hint_row,
            "Subscribers, Gifts, Raids, Super Chat, Likes, Live views (YouTube) and Chats read the same counters as the Statistics overlay. Keep the Statistics overlay running to update them; manual counters do not need it.");
        adw_action_row_set_subtitle_lines(hint_row, 3);
        add_widget_row(ui, hint_row);

        if (def.type == "goal") {
            ui->goal_spin = add_widget_spin(ui, "Goal target",
                                            "Counter value that fills the progress bar",
                                            1.0, 10000000.0, 1.0, 0, def.goal);
        }
    } else if (def.type == "ticker") {
        AdwActionRow* source_row = ADW_ACTION_ROW(adw_action_row_new());
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(source_row), "History source");
        GtkWidget* dd = gtk_drop_down_new_from_strings(kTickerSourceLabels);
        gtk_drop_down_set_selected(GTK_DROP_DOWN(dd),
                                   index_of(kTickerSources, def.counter_source, 0));
        gtk_widget_set_valign(dd, GTK_ALIGN_CENTER);
        adw_action_row_add_suffix(source_row, dd);
        ui->source_dropdown = GTK_DROP_DOWN(dd);
        add_widget_row(ui, source_row);
    } else if (def.type == "countdown") {
        ui->countdown_spin = add_widget_spin(ui, "Countdown seconds",
                                             "Duration in seconds; reset restores this value",
                                             1.0, 86400.0, 1.0, 0, def.countdown_seconds);
    }

    add_widget_entry(ui, "Title", def.title, &ui->title_entry);

    AdwActionRow* show_row = make_switch_row(
        "Show title", "Turn this widget's title text on or off",
        def.show_title, &ui->show_switch);
    add_widget_row(ui, show_row);

    const char* title_positions[] = {"Above text", "Below text", "Before text", "After text", nullptr};
    const char* title_aligns[] = {"Left", "Center", "Right", nullptr};
    AdwActionRow* pos_row = make_dropdown_row_options(
        "Title position", "Above/below the value, or before/after it on the same row",
        title_positions, &ui->title_pos_dropdown);
    int pos_idx = def.title_pos == "below" ? 1 : def.title_pos == "before" ? 2
                  : def.title_pos == "after" ? 3 : 0;
    gtk_drop_down_set_selected(ui->title_pos_dropdown, pos_idx);
    add_widget_row(ui, pos_row);

    AdwActionRow* talign_row = make_dropdown_row_options(
        "Title alignment", "Horizontal alignment for titles above or below the value",
        title_aligns, &ui->title_align_dropdown);
    int talign_idx = def.title_align == "center" ? 1 : def.title_align == "right" ? 2 : 0;
    gtk_drop_down_set_selected(ui->title_align_dropdown, talign_idx);
    ui->title_align_row = talign_row;
    add_widget_row(ui, talign_row);
    update_title_align_sensitivity(ui);

    ui->opacity_spin = add_widget_spin(ui, "Background opacity (%)",
                                       "Per-widget feathered panel opacity", 0.0, 100.0, 5.0, 0,
                                       std::round(def.opacity * 100.0));
    ui->corner_spin = add_widget_spin(ui, "Corner radius (px)",
                                      "0 = square corners; rounded corners clip video corners",
                                      0.0, 64.0, 1.0, 0, def.corner_radius);
    ui->font_spin = add_widget_spin(ui, "Font size", "Widget text size before UI scale",
                                    8.0, 64.0, 1.0, 0, def.font_size);
    ui->scale_spin = add_widget_spin(ui, "UI scale", "Widget padding, controls and value scale",
                                     0.5, 3.0, 0.05, 2, def.scale);

    {
        std::vector<std::string> names;
        names.push_back("Use global output (Channels)");
        for (const auto& n : g_output_names)
            names.push_back(n);
        std::vector<const char*> items;
        items.reserve(names.size() + 1);
        for (const auto& n : names)
            items.push_back(n.c_str());
        items.push_back(nullptr);
        AdwActionRow* display_row = make_dropdown_row_options(
            "Display", "Monitor for this widget; changing restarts the widget",
            items.data(), &ui->output_dropdown);
        int display_idx = 0;
        for (size_t i = 0; i < g_output_names.size(); ++i) {
            if (g_output_names[i] == def.output_name)
                display_idx = static_cast<int>(i) + 1;
        }
        gtk_drop_down_set_selected(ui->output_dropdown, display_idx);
        add_widget_row(ui, display_row);
    }

    const char* layers[] = {"Overlay (topmost layer)", "Top", "Bottom", "Background", nullptr};
    AdwActionRow* layer_row = make_dropdown_row_options(
        "Layer", "Wayland layer-shell layer; Windows/X11 approximate top or lower",
        layers, &ui->layer_dropdown);
    int layer_idx = def.layer == "top" ? 1 : def.layer == "bottom" ? 2
                  : def.layer == "background" ? 3 : 0;
    gtk_drop_down_set_selected(ui->layer_dropdown, layer_idx);
    add_widget_row(ui, layer_row);
    AdwActionRow* privacy_row = make_switch_row(
        "Private widget",
        "Hide from the OBS source mirror; Windows also excludes it from screen capture",
        def.privacy, &ui->privacy_switch);
    add_widget_row(ui, privacy_row);

    AdwActionRow* controls_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(controls_row), "Widget controls");
    const char* controls_hint = def.type == "counter"
                                  ? (def.stat_source == "manual" ? "Edit value or placement"
                                                                 : "Live statistics counter, placement or removal")
                              : (def.type == "stopwatch" || def.type == "countdown")
                                  ? "Run, reset or place"
                              : def.type == "video"
                                  ? "Video playback, loop, privacy, placement or removal"
                                  : "Place or remove";
    adw_action_row_set_subtitle(controls_row, controls_hint);
    if (def.type == "counter") {
        if (def.stat_source == "manual") {
            add_widget_button(controls_row, ui, "+1", "increment", true);
            add_widget_button(controls_row, ui, "-1", "decrement", false);
            add_widget_button(controls_row, ui, "Reset", "reset", false);
        }
    } else if (def.type == "stopwatch") {
        add_widget_button(controls_row, ui, "Start / Pause", "toggle-stopwatch", true);
        add_widget_button(controls_row, ui, "Reset", "reset-stopwatch", false);
    } else if (def.type == "countdown") {
        add_widget_button(controls_row, ui, "Start / Pause", "toggle-countdown", true);
        add_widget_button(controls_row, ui, "Reset", "reset-countdown", false);
    } else if (def.type == "video") {
        add_widget_button(controls_row, ui, "Play / Pause", "toggle-video-pause", true);
        add_widget_button(controls_row, ui, "Loop", "toggle-video-loop", false);
        add_widget_button(controls_row, ui, "Reload", "reload-video", false);
        add_widget_button(controls_row, ui, "Privacy", "toggle-privacy", false);
    }
    add_widget_button(controls_row, ui, "Edit", "toggle-edit", false);
    add_widget_button(controls_row, ui, "Remove", "remove", false);
    add_widget_row(ui, controls_row);

    connect_widget_signals(ui);
    g_widget_uis.push_back(ui);
    update_widget_empty_state();
}

void add_new_widget(const std::string& type)
{
    auto defs = read_widgets();
    std::string prefix = type + "-";
    int n = 1;
    std::string id;
    while (true) {
        id = prefix + std::to_string(n);
        bool exists = false;
        for (const auto& d : defs) {
            if (d.id == id) {
                exists = true;
                break;
            }
        }
        if (!exists)
            break;
        ++n;
    }
    WidgetDef def;
    def.id = id;
    def.type = type;
    def.title = default_title_for(type);
    def.show_title = !(type == "ticker");
    if (type == "text") {
        def.text = "Your text here";
        def.font_size = 20.0;
    } else if (type == "countdown") {
        def.countdown_seconds = 300.0;
    } else if (type == "goal") {
        def.counter_source = "subs";
        def.goal = 10.0;
    } else if (type == "ticker") {
        def.counter_source = "comments";
        def.opacity = 0.42;
    } else if (type == "image") {
        // Images are drawn without a panel unless the widget is in edit mode;
        // keep opacity modest so edit mode remains readable.
        def.opacity = 0.25;
    } else if (type == "video") {
        def.opacity = 0.0;
        def.corner_radius = 0.0;
        def.pip_opacity = 0.85;
        def.pip_fit = "contain";
        def.pip_loop = true;
        def.show_title = false;
        def.scale = 1.0;
    }
    defs.push_back(def);
    if (!write_widgets(defs)) {
        set_status("Failed to write widgets.conf");
        return;
    }
    auto sel = read_overlay_selection();
    if (!sel.widgets) {
        sel.widgets = true;
        save_overlay_selection(sel);
    }
    spawn_widget_process(id);
    create_widget_ui(def);
    if (!g_widget_uis.empty() && g_widget_uis.back()->expander)
        adw_expander_row_set_expanded(g_widget_uis.back()->expander, TRUE);
    set_status("Added " + widget_type_label(type) + " widget " + id);
    g_timeout_add(900, [](gpointer) -> gboolean {
        refresh_states();
        return G_SOURCE_REMOVE;
    }, nullptr);
}

void on_add_widget(GtkButton*, gpointer)
{
    int idx = g_new_widget_type ? static_cast<int>(gtk_drop_down_get_selected(g_new_widget_type)) : 0;
    int count = 0;
    while (kWidgetTypes[count])
        ++count;
    if (idx < 0 || idx >= count)
        idx = 0;
    add_new_widget(kWidgetTypes[idx]);
}
