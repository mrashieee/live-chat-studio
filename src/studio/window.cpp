#include "studio.hpp"

static void on_alert_test_clicked(GtkButton*, gpointer)
{
    if (!g_alert_test_kind)
        return;
    const char* kinds[] = {"sub", "gift", "raid", "bits", "member", "superchat", "announce", "kick", "all"};
    guint idx = gtk_drop_down_get_selected(g_alert_test_kind);
    std::string kind = kinds[idx <= 8 ? idx : 8];
    std::string out;
    int rc = run_cmd({project_root() + "/bin/live-chat-alerts", "alert-test", kind}, &out);
    if (rc == 0)
        set_status("Queued test alert: " + kind);
    else
        set_status_from_error("Alert test failed (is alerts overlay running?)", out);
    refresh_states();
}

void on_apply(GtkButton*, gpointer)
{
    auto old_kv = read_config();
    std::string old_output = cfg_str(old_kv, "output_name", "");
    std::map<std::string, std::string> updates;
    updates["youtube_url"] = trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_yt_entry)));
    updates["twitch_url"] = trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_tw_entry)));
    updates["kick_url"] = trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_kick_entry)));

    std::string new_output;
    if (g_output_dropdown) {
        guint oi = gtk_drop_down_get_selected(g_output_dropdown);
        if (oi > 0 && oi - 1 < g_output_names.size())
            new_output = g_output_names[oi - 1];
    }
    updates["output_name"] = new_output;

    updates["font_size"] = fmt_num(gtk_spin_button_get_value(g_chat_font), 0);
    updates["scale"] = fmt_num(gtk_spin_button_get_value(g_chat_scale), 2);
    updates["background_opacity"] = fmt_num(gtk_spin_button_get_value(g_chat_opacity) / 100.0, 2);

    updates["alerts_font_size"] = fmt_num(gtk_spin_button_get_value(g_alerts_font), 0);
    updates["alerts_scale"] = fmt_num(gtk_spin_button_get_value(g_alerts_scale), 2);
    updates["alerts_background_opacity"] =
        fmt_num(gtk_spin_button_get_value(g_alerts_opacity) / 100.0, 2);
    updates["alert_duration"] = fmt_num(gtk_spin_button_get_value(g_alerts_duration), 1);
    updates["alerts_youtube_color"] = rgba_to_hex(gtk_color_dialog_button_get_rgba(g_yt_color));
    updates["alerts_twitch_color"] = rgba_to_hex(gtk_color_dialog_button_get_rgba(g_tw_color));
    updates["alerts_kick_color"] = rgba_to_hex(gtk_color_dialog_button_get_rgba(g_kick_color));

    auto sw = [](GtkSwitch* s) { return gtk_switch_get_active(s) ? "true" : "false"; };
    updates["alert_show_superchat"] = sw(g_show_superchat);
    updates["alert_show_memberships"] = sw(g_show_memberships);
    updates["alert_show_subs"] = sw(g_show_subs);
    updates["alert_show_gifts"] = sw(g_show_gifts);
    updates["alert_show_raids"] = sw(g_show_raids);
    updates["alert_show_bits"] = sw(g_show_bits);
    updates["alert_show_announcements"] = sw(g_show_announcements);

    updates["alert_image_superchat"] = trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_alert_image_superchat)));
    updates["alert_image_sub"] = trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_alert_image_sub)));
    updates["alert_image_gift"] = trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_alert_image_gift)));
    updates["alert_image_raid"] = trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_alert_image_raid)));
    updates["alert_image_bits"] = trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_alert_image_bits)));
    updates["alert_sound_enabled"] = sw(g_alert_sound_enabled);
    updates["alert_sound_file"] = trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_alert_sound_file)));
    updates["alert_sound_superchat"] = trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_alert_sound_superchat)));
    updates["alert_sound_sub"] = trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_alert_sound_sub)));
    updates["alert_sound_gift"] = trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_alert_sound_gift)));
    updates["alert_sound_raid"] = trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_alert_sound_raid)));
    updates["alert_sound_bits"] = trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_alert_sound_bits)));
    updates["alert_tts_enabled"] = sw(g_alert_tts_enabled);
    updates["alert_tts_template"] = trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_alert_tts_template)));

    updates["stats_font_size"] = fmt_num(gtk_spin_button_get_value(g_stats_font), 0);
    updates["stats_scale"] = fmt_num(gtk_spin_button_get_value(g_stats_scale), 2);
    updates["stats_background_opacity"] =
        fmt_num(gtk_spin_button_get_value(g_stats_opacity) / 100.0, 2);
    const char* scope_values[] = {"all", "session", "both"};
    guint scope_idx = gtk_drop_down_get_selected(g_stats_scope);
    updates["stats_counter_scope"] = scope_values[scope_idx <= 2 ? scope_idx : 0];
    for (const auto& [plat, metrics] : g_stat_metric_uis) {
        for (const auto& m : metrics) {
            if (!m.show || !m.goal)
                continue;
            updates["stats_" + plat + "_show_" + m.metric] = sw(m.show);
            updates["stats_" + plat + "_" + m.goal_key + "_goal"] =
                fmt_num(gtk_spin_button_get_value(m.goal), m.metric == "superchat" ? 2 : 0);
        }
    }

    std::vector<WidgetDef> widget_defs;
    for (WidgetUi* ui : g_widget_uis) {
        if (!ui || ui->removed)
            continue;
        update_widget_def(ui);
        widget_defs.push_back(ui->def);
    }
    if (!write_widgets(widget_defs)) {
        set_status("Failed to write widgets.conf");
        return;
    }
    if (!write_config_values(updates)) {
        set_status("Failed to write config.conf");
        return;
    }
    clean_legacy_config_keys();

    std::string out;
    int rc = run_cmd({project_root() + "/bin/live-chat-overlay", "reload-style-all"}, &out);
    if (rc == 0) {
        if (new_output != old_output)
            set_status("Saved and applied live; output changed - restart overlays to move them");
        else
            set_status("Saved and applied live (chat connections kept)");
    } else {
        set_status_from_error("Saved; overlays not running", out);
    }
    refresh_states();
}

static void on_all_overlays_toggled(GObject* obj, GParamSpec*, gpointer)
{
    if (g_updating_process_switches)
        return;
    GtkSwitch* toggle = GTK_SWITCH(obj);
    bool want = gtk_switch_get_active(toggle);
    g_switch_busy_until[toggle] = g_get_monotonic_time() + 3500000;
    if (want) {
        start_all_overlays();
        set_status("Starting all overlays and shared broker...");
    } else {
        stop_all_overlays();
        set_status("Stopped all overlays and shared broker");
    }
    g_timeout_add(1500, [](gpointer) -> gboolean {
        refresh_states();
        return G_SOURCE_REMOVE;
    }, nullptr);
    g_timeout_add(3600, [](gpointer) -> gboolean {
        refresh_states();
        return G_SOURCE_REMOVE;
    }, nullptr);
}

void on_edit_both(GtkButton*, gpointer)
{
    std::string out;
    int rc = run_cmd({project_root() + "/bin/live-chat-overlay", "toggle-edit-all"}, &out);
    if (rc == 0)
        set_status("Toggled edit mode on all overlays and widgets");
    else
        set_status_from_error("Edit all failed", out);
}

static void on_clear_media_cache(GtkButton*, gpointer)
{
    std::string out;
    int rc = run_cmd({project_root() + "/bin/live-chat-overlay", "--media", "clear-media-cache"}, &out);
    if (rc == 0)
        set_status("Cleared downloaded media cache and refreshed media overlay");
    else
        set_status_from_error("Clear media cache failed", out);
    refresh_states();
}

static void on_export_done(GObject* source, GAsyncResult* result, gpointer)
{
    GError* err = nullptr;
    GFile* file = gtk_file_dialog_save_finish(GTK_FILE_DIALOG(source), result, &err);
    if (!file) {
        if (err) {
            if (!(err->domain == GTK_DIALOG_ERROR && err->code == GTK_DIALOG_ERROR_DISMISSED))
                set_status_from_error("Export failed", err->message);
            g_error_free(err);
        }
        return;
    }
    char* path = g_file_get_path(file);
    g_object_unref(file);
    if (!path)
        return;
    std::string target = path;
    g_free(path);
    std::error_code ec;
    fs::path cfg_dir = config_path().parent_path();
    std::string out;
    int rc = run_cmd({"tar", "-czf", target, "-C", cfg_dir.string(), "."}, &out);
    if (rc == 0)
        set_status("Exported config bundle to " + target);
    else
        set_status_from_error("Export failed", out);
}

static void on_export_clicked(GtkButton*, gpointer)
{
    GtkFileDialog* dialog = gtk_file_dialog_new();
    gtk_file_dialog_set_title(dialog, "Export Live Chat Studio configuration");
    gtk_file_dialog_set_initial_name(dialog, "live-chat-overlay-config.tar.gz");
    gtk_file_dialog_save(dialog, g_main_window, nullptr, on_export_done, nullptr);
    g_object_unref(dialog);
}

static void on_import_done(GObject* source, GAsyncResult* result, gpointer)
{
    GError* err = nullptr;
    GFile* file = gtk_file_dialog_open_finish(GTK_FILE_DIALOG(source), result, &err);
    if (!file) {
        if (err) {
            if (!(err->domain == GTK_DIALOG_ERROR && err->code == GTK_DIALOG_ERROR_DISMISSED))
                set_status_from_error("Import failed", err->message);
            g_error_free(err);
        }
        return;
    }
    char* path = g_file_get_path(file);
    g_object_unref(file);
    if (!path)
        return;
    std::string source_path = path;
    g_free(path);
    fs::path cfg_dir = config_path().parent_path();
    std::error_code ec;
    fs::create_directories(cfg_dir, ec);
    std::string out;
    int rc = run_cmd({"tar", "-xzf", source_path, "-C", cfg_dir.string()}, &out);
    if (rc == 0) {
        clean_legacy_config_keys();
        run_cmd({project_root() + "/bin/live-chat-overlay", "reload-style-all"}, &out);
        set_status("Imported config bundle; restart Studio to refresh fields");
    } else {
        set_status_from_error("Import failed", out);
    }
}

static void on_import_clicked(GtkButton*, gpointer)
{
    GtkFileDialog* dialog = gtk_file_dialog_new();
    gtk_file_dialog_set_title(dialog, "Import Live Chat Studio configuration");
    GtkFileFilter* filter = gtk_file_filter_new();
    gtk_file_filter_set_name(filter, "Config bundle (.tar.gz)");
    gtk_file_filter_add_pattern(filter, "*.tar.gz");
    gtk_file_filter_add_pattern(filter, "*.tgz");
    GListStore* filters = g_list_store_new(GTK_TYPE_FILE_FILTER);
    g_list_store_append(filters, filter);
    gtk_file_dialog_set_filters(dialog, G_LIST_MODEL(filters));
    gtk_file_dialog_open(dialog, g_main_window, nullptr, on_import_done, nullptr);
    g_object_unref(filters);
    g_object_unref(filter);
    g_object_unref(dialog);
}

static AdwActionRow* make_entry_action_row(AdwEntryRow* entry)
{
    return ADW_ACTION_ROW(entry);
}

static void build_overlay_groups(AdwPreferencesPage* page, const std::map<std::string, std::string>& kv)
{
    // ---- Overlays placement ----
    AdwPreferencesGroup* place_group = ADW_PREFERENCES_GROUP(make_group("Overlays"));
    AdwActionRow* edit_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(edit_row), "Edit and place overlays");
    adw_action_row_set_subtitle(edit_row,
        "Click through normally. In edit mode: left-drag move, right-drag resize, OP -/+ opacity, red X closes.");
    add_action_button(edit_row, "Chat", "toggle-edit", false, "Toggled chat overlay edit mode");
    add_action_button(edit_row, "Alerts", "--alerts toggle-edit", false, "Toggled alerts overlay edit mode");
    add_action_button(edit_row, "Stats", "--stats toggle-edit", false, "Toggled stats overlay edit mode");
    add_action_button(edit_row, "All", "toggle-edit-all", true, "Toggled edit mode on all overlays and widgets");
    adw_preferences_group_add(place_group, GTK_WIDGET(edit_row));

    AdwActionRow* visibility_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(visibility_row), "Hide or show overlays");
    adw_action_row_set_subtitle(visibility_row,
        "Hide all overlays and widgets from the screen without stopping them, or show them again");
    add_action_button(visibility_row, "Hide / Show", "toggle-visibility-all", false,
                      "Toggled overlay visibility");
    add_action_button(visibility_row, "Reset positions", "reset-geometry-all", false,
                      "Reset overlay positions and sizes to defaults");
    adw_preferences_group_add(place_group, GTK_WIDGET(visibility_row));
    adw_preferences_page_add(page, place_group);
}

static void build_process_group(AdwPreferencesPage* page)
{
    AdwPreferencesGroup* proc_group = ADW_PREFERENCES_GROUP(make_group("Overlay processes"));
    auto add_proc = [&](const char* title, const char* subtitle, const char* wrapper, GtkSwitch** out_switch) {
        AdwActionRow* row = ADW_ACTION_ROW(adw_action_row_new());
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(row), title);
        adw_action_row_set_subtitle(row, subtitle);
        add_process_switch(row, wrapper, out_switch);
        adw_preferences_group_add(proc_group, GTK_WIDGET(row));
    };
    add_proc("Chat overlay", "Streaming chat messages from configured platforms (shared chat broker)",
             "live-chat-overlay", &g_sw_chat);
    add_proc("Event alerts overlay", "One animated special event alert at a time, hidden when idle",
             "live-chat-alerts", &g_sw_alerts);
    add_proc("Statistics overlay",
             "Subs, Gifts, Raids, Super Chat, Likes and Comments; all-time, session, or both",
             "live-chat-stats", &g_sw_stats);
    adw_preferences_page_add(page, proc_group);
}

static void build_links_group(AdwPreferencesPage* page, const std::map<std::string, std::string>& kv)
{
    AdwPreferencesGroup* links_group = ADW_PREFERENCES_GROUP(make_group("Stream links"));
    g_yt_entry = ADW_ENTRY_ROW(adw_entry_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(g_yt_entry),
        "YouTube Live URL (video or /live channel link; leave empty to disable)");
    gtk_editable_set_text(GTK_EDITABLE(g_yt_entry), cfg_str(kv, "youtube_url", "").c_str());
    adw_preferences_group_add(links_group, GTK_WIDGET(g_yt_entry));

    g_tw_entry = ADW_ENTRY_ROW(adw_entry_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(g_tw_entry),
        "Twitch channel URL or name (leave empty to disable)");
    gtk_editable_set_text(GTK_EDITABLE(g_tw_entry), cfg_str(kv, "twitch_url", "").c_str());
    adw_preferences_group_add(links_group, GTK_WIDGET(g_tw_entry));

    g_kick_entry = ADW_ENTRY_ROW(adw_entry_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(g_kick_entry),
        "Kick channel URL or name (leave empty to disable)");
    gtk_editable_set_text(GTK_EDITABLE(g_kick_entry), cfg_str(kv, "kick_url", "").c_str());
    adw_preferences_group_add(links_group, GTK_WIDGET(g_kick_entry));

    g_output_names = fetch_output_names();
    std::vector<std::string> storage;
    storage.push_back("First available output (automatic)");
    for (const auto& n : g_output_names)
        storage.push_back(n);
    std::vector<const char*> items;
    for (const auto& s : storage)
        items.push_back(s.c_str());
    items.push_back(nullptr);
    std::string saved_output = cfg_str(kv, "output_name", "");
    int selected = 0;
    for (size_t i = 0; i < g_output_names.size(); ++i) {
        if (g_output_names[i] == saved_output)
            selected = static_cast<int>(i) + 1;
    }
    AdwActionRow* output_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(output_row), "Wayland output / monitor");
    adw_action_row_set_subtitle(output_row,
        "Overlay target and HiDPI scale follow this output. Restart overlays after changing it.");
    GtkWidget* dd = gtk_drop_down_new_from_strings(items.data());
    gtk_drop_down_set_selected(GTK_DROP_DOWN(dd), selected);
    gtk_widget_set_valign(dd, GTK_ALIGN_CENTER);
    adw_action_row_add_suffix(output_row, dd);
    g_output_dropdown = GTK_DROP_DOWN(dd);
    adw_preferences_group_add(links_group, GTK_WIDGET(output_row));
    adw_preferences_page_add(page, links_group);
}

static void build_alert_groups(AdwPreferencesPage* page, const std::map<std::string, std::string>& kv,
                               double duration_v, GdkRGBA yt_color, GdkRGBA tw_color, GdkRGBA kick_color)
{
    AdwPreferencesGroup* alert_style = ADW_PREFERENCES_GROUP(make_group("Alerts overlay style"));
    adw_preferences_group_add(alert_style, GTK_WIDGET(make_spin_row(
        "Alert duration (seconds)", "How long each queued alert stays on screen", 1.0, 300.0, 1.0,
        1, &g_alerts_duration)));
    gtk_spin_button_set_value(g_alerts_duration, duration_v);
    adw_preferences_group_add(alert_style, GTK_WIDGET(make_spin_row(
        "Font size", "Alert text size before UI scale", 8.0, 64.0, 1.0, 0, &g_alerts_font)));
    adw_preferences_group_add(alert_style, GTK_WIDGET(make_spin_row(
        "UI scale", "Scales padding, icons and controls", 0.5, 3.0, 0.05, 2, &g_alerts_scale)));
    adw_preferences_group_add(alert_style, GTK_WIDGET(make_spin_row(
        "Background opacity (%)", "Feathered panel background opacity", 5.0, 100.0, 5.0, 0,
        &g_alerts_opacity)));
    adw_preferences_group_add(alert_style, GTK_WIDGET(make_color_row(
        "YouTube accent color", "Card fill, outline and horizontal border edges", yt_color, &g_yt_color)));
    adw_preferences_group_add(alert_style, GTK_WIDGET(make_color_row(
        "Twitch accent color", "Card fill, outline and horizontal border edges", tw_color, &g_tw_color)));
    adw_preferences_group_add(alert_style, GTK_WIDGET(make_color_row(
        "Kick accent color", "Card fill, outline and horizontal border edges", kick_color, &g_kick_color)));
    adw_preferences_page_add(page, alert_style);

    AdwPreferencesGroup* filters = ADW_PREFERENCES_GROUP(make_group("Alerts event filters"));
    adw_preferences_group_add(filters, GTK_WIDGET(make_switch_row(
        "YouTube Super Chats and Super Stickers", "Paid highlighted messages", true, &g_show_superchat)));
    adw_preferences_group_add(filters, GTK_WIDGET(make_switch_row(
        "YouTube memberships", "New and gifted channel memberships", true, &g_show_memberships)));
    adw_preferences_group_add(filters, GTK_WIDGET(make_switch_row(
        "Twitch / Kick subs and resubs", "Tier subscriptions and resubscriptions", true, &g_show_subs)));
    adw_preferences_group_add(filters, GTK_WIDGET(make_switch_row(
        "Twitch / Kick gifts and gift subs", "Gifted subs and community gifts", true, &g_show_gifts)));
    adw_preferences_group_add(filters, GTK_WIDGET(make_switch_row(
        "Twitch / Kick raids", "Incoming channel raids / hosts", true, &g_show_raids)));
    adw_preferences_group_add(filters, GTK_WIDGET(make_switch_row(
        "Twitch bits", "Cheers with bits", true, &g_show_bits)));
    adw_preferences_group_add(filters, GTK_WIDGET(make_switch_row(
        "Twitch announcements", "Streamer /announce messages", true, &g_show_announcements)));
    adw_preferences_page_add(page, filters);

    AdwPreferencesGroup* presentation = ADW_PREFERENCES_GROUP(
        make_group("Alerts presentation, sound and TTS"));
    auto add_alert_entry = [&](const char* title, const std::string& key, AdwEntryRow** out, bool picker) {
        AdwEntryRow* e = ADW_ENTRY_ROW(adw_entry_row_new());
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(e), title);
        gtk_editable_set_text(GTK_EDITABLE(e), cfg_str(kv, key, "").c_str());
        if (picker)
            attach_file_picker(e, "Choose media for alert", false);
        *out = e;
        adw_preferences_group_add(presentation, GTK_WIDGET(e));
    };
    add_alert_entry("Super Chat / sticker GIF or image (path or URL)", "alert_image_superchat",
                    &g_alert_image_superchat, true);
    add_alert_entry("Sub / member / announcement GIF or image", "alert_image_sub",
                    &g_alert_image_sub, true);
    add_alert_entry("Gift sub GIF or image", "alert_image_gift", &g_alert_image_gift, true);
    add_alert_entry("Raid / host GIF or image", "alert_image_raid", &g_alert_image_raid, true);
    add_alert_entry("Bits cheer GIF or image", "alert_image_bits", &g_alert_image_bits, true);

    g_alert_sound_enabled = nullptr;
    AdwActionRow* sound_row = make_switch_row(
        "Alert sound", "Play a sound file when a new alert reaches the front of the queue",
        cfg_bool(kv, "alert_sound_enabled", false), &g_alert_sound_enabled);
    adw_preferences_group_add(presentation, GTK_WIDGET(sound_row));
    g_alert_sound_file = ADW_ENTRY_ROW(adw_entry_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(g_alert_sound_file),
        "Default alert sound file (fallback for all event types)");
    gtk_editable_set_text(GTK_EDITABLE(g_alert_sound_file),
                          cfg_str(kv, "alert_sound_file", "").c_str());
    attach_file_picker(g_alert_sound_file, "Choose default alert sound", false);
    adw_preferences_group_add(presentation, GTK_WIDGET(g_alert_sound_file));

    auto add_sound_entry = [&](const char* title, const std::string& key, AdwEntryRow** out) {
        AdwEntryRow* e = ADW_ENTRY_ROW(adw_entry_row_new());
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(e), title);
        gtk_editable_set_text(GTK_EDITABLE(e), cfg_str(kv, key, "").c_str());
        attach_file_picker(e, "Choose sound for this alert type", false);
        *out = e;
        adw_preferences_group_add(presentation, GTK_WIDGET(e));
    };
    add_sound_entry("Super Chat / sticker alert sound", "alert_sound_superchat",
                    &g_alert_sound_superchat);
    add_sound_entry("Sub / member / announcement alert sound", "alert_sound_sub",
                    &g_alert_sound_sub);
    add_sound_entry("Gift sub alert sound", "alert_sound_gift", &g_alert_sound_gift);
    add_sound_entry("Raid / host alert sound", "alert_sound_raid", &g_alert_sound_raid);
    add_sound_entry("Bits cheer alert sound", "alert_sound_bits", &g_alert_sound_bits);

    g_alert_tts_enabled = nullptr;
    AdwActionRow* tts_row = make_switch_row(
        "Spoken alerts (TTS)", "Speak alerts with spd-say using the template below",
        cfg_bool(kv, "alert_tts_enabled", false), &g_alert_tts_enabled);
    adw_preferences_group_add(presentation, GTK_WIDGET(tts_row));
    g_alert_tts_template = ADW_ENTRY_ROW(adw_entry_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(g_alert_tts_template),
        "TTS template: {platform} {badge} {author} {text}");
    gtk_editable_set_text(GTK_EDITABLE(g_alert_tts_template),
                          cfg_str(kv, "alert_tts_template", "{platform} {badge} {author}: {text}").c_str());
    adw_preferences_group_add(presentation, GTK_WIDGET(g_alert_tts_template));

    AdwActionRow* queue_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(queue_row), "Alert queue controls");
    adw_action_row_set_subtitle(queue_row, "Skip or clear queued alerts, or test one event type");
    add_action_button(queue_row, "Skip", "--alerts alert-skip", false, "Skipped current alert");
    add_action_button(queue_row, "Clear", "--alerts alert-clear", false, "Cleared alert queue");
    const char* kinds[] = {"sub", "gift", "raid", "bits", "member", "superchat", "announce", "kick",
                           "all", nullptr};
    GtkWidget* kind_dd = gtk_drop_down_new_from_strings(kinds);
    gtk_widget_set_valign(kind_dd, GTK_ALIGN_CENTER);
    g_alert_test_kind = GTK_DROP_DOWN(kind_dd);
    adw_action_row_add_suffix(queue_row, kind_dd);
    GtkWidget* test_btn = gtk_button_new_with_label("Test");
    add_button_to_row(queue_row, test_btn);
    g_signal_connect(test_btn, "clicked", G_CALLBACK(on_alert_test_clicked), nullptr);
    adw_preferences_group_add(presentation, GTK_WIDGET(queue_row));
    adw_preferences_page_add(page, presentation);

    // Populate filter switches now that all rows exist.
    gtk_switch_set_active(g_show_superchat, cfg_bool(kv, "alert_show_superchat", true));
    gtk_switch_set_active(g_show_memberships, cfg_bool(kv, "alert_show_memberships", true));
    gtk_switch_set_active(g_show_subs, cfg_bool(kv, "alert_show_subs", true));
    gtk_switch_set_active(g_show_gifts, cfg_bool(kv, "alert_show_gifts", true));
    gtk_switch_set_active(g_show_raids, cfg_bool(kv, "alert_show_raids", true));
    gtk_switch_set_active(g_show_bits, cfg_bool(kv, "alert_show_bits", true));
    gtk_switch_set_active(g_show_announcements, cfg_bool(kv, "alert_show_announcements", true));
}

static void build_stats_groups(AdwPreferencesPage* page, const std::map<std::string, std::string>& kv)
{
    AdwPreferencesGroup* stats_style = ADW_PREFERENCES_GROUP(make_group("Statistics overlay style"));
    adw_preferences_group_add(stats_style, GTK_WIDGET(make_spin_row(
        "Font size", "Counter text size before UI scale", 8.0, 64.0, 1.0, 0, &g_stats_font)));
    adw_preferences_group_add(stats_style, GTK_WIDGET(make_spin_row(
        "UI scale", "Scales padding and progress bars", 0.5, 3.0, 0.05, 2, &g_stats_scale)));
    adw_preferences_group_add(stats_style, GTK_WIDGET(make_spin_row(
        "Background opacity (%)", "Feathered panel background opacity", 5.0, 100.0, 5.0, 0,
        &g_stats_opacity)));
    const char* scopes[] = {"All time", "Current session", "Session + all-time", nullptr};
    g_stats_scope = nullptr;
    AdwActionRow* scope_row = make_dropdown_row_options(
        "Counter scope", "All-time totals, current stream session, or both", scopes, &g_stats_scope);
    std::string scope = cfg_str(kv, "stats_counter_scope", "all");
    gtk_drop_down_set_selected(g_stats_scope, scope == "session" ? 1 : scope == "both" ? 2 : 0);
    adw_preferences_group_add(stats_style, GTK_WIDGET(scope_row));
    adw_preferences_page_add(page, stats_style);

    struct MetricSpec {
        const char* metric;
        const char* goal_key;
        const char* label;
        const char* legacy_show;
        const char* legacy_goal;
    };
    auto build_platform_group = [&](const std::string& plat, const char* title, const char* desc,
                                    const std::vector<MetricSpec>& specs) {
        AdwPreferencesGroup* g = ADW_PREFERENCES_GROUP(make_group(title));
        for (const auto& spec : specs) {
            std::string show_key = "stats_" + plat + "_show_" + spec.metric;
            std::string goal_key = "stats_" + plat + "_" + spec.goal_key + "_goal";
            bool show = cfg_bool(kv, show_key, cfg_bool(kv, spec.legacy_show, true));
            double goal = cfg_num(kv, goal_key, cfg_num(kv, spec.legacy_goal, 0.0));
            GtkSwitch* sw = nullptr;
            GtkSpinButton* spin = nullptr;
            AdwActionRow* row = make_counter_row(spec.label, show, goal, &sw, &spin);
            adw_preferences_group_add(g, GTK_WIDGET(row));
            g_stat_metric_uis[plat].push_back({spec.metric, spec.goal_key, sw, spin, row});
        }
        adw_preferences_group_set_description(g, desc);
        adw_preferences_page_add(page, g);
        return g;
    };

    g_stat_metric_uis.clear();
    g_stat_group_yt = build_platform_group("yt", "YouTube statistics",
        "Visible only when a YouTube link is set. Rows appear in the overlay under the YouTube logo.",
        {
            {"subs", "sub", "Subscribers", "stats_show_subs", "stats_sub_goal"},
            {"gifts", "gift", "Gifted Memberships", "stats_show_gifts", "stats_gift_goal"},
            {"superchat", "superchat", "Super Chats", "stats_show_superchat", "stats_superchat_goal"},
            {"likes", "likes", "Likes", "stats_show_likes", "stats_likes_goal"},
            {"comments", "comments", "Comments", "stats_show_comments", "stats_comments_goal"},
        });
    std::vector<MetricSpec> twitch_kick_specs = {
        {"subs", "sub", "Subs", "stats_show_subs", "stats_sub_goal"},
        {"gifts", "gift", "Gifts", "stats_show_gifts", "stats_gift_goal"},
        {"raids", "raid", "Raids", "stats_show_raids", "stats_raid_goal"},
        {"comments", "comments", "Comments", "stats_show_comments", "stats_comments_goal"},
    };
    g_stat_group_tw = build_platform_group("tw", "Twitch statistics",
        "Visible only when a Twitch link is set. Rows appear in the overlay under the Twitch logo.",
        twitch_kick_specs);
    g_stat_group_kk = build_platform_group("kk", "Kick statistics",
        "Visible only when a Kick link is set. Rows appear in the overlay under the Kick logo.",
        twitch_kick_specs);

    AdwPreferencesGroup* session_group = ADW_PREFERENCES_GROUP(
        make_group("Stream session and reset"));
    AdwActionRow* session_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(session_row), "Stream session");
    adw_action_row_set_subtitle(session_row,
        "Track a session separately; End archives it to sessions.tsv and starts fresh next time");
    add_action_button(session_row, "Start", "--stats session-start", false, "Started stream session counters");
    add_action_button(session_row, "End + archive", "--stats session-end", false,
                      "Ended and archived stream session");
    add_action_button(session_row, "Reset session", "--stats session-reset", false,
                      "Reset session counters");
    adw_preferences_group_add(session_group, GTK_WIDGET(session_row));

    AdwActionRow* reset_counters_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(reset_counters_row), "All counters");
    adw_action_row_set_subtitle(reset_counters_row,
        "Reset all-time and session totals for every platform back to zero");
    add_action_button(reset_counters_row, "Reset all", "--stats reset-counters", false,
                      "Reset all stream counters");
    adw_preferences_group_add(session_group, GTK_WIDGET(reset_counters_row));
    adw_preferences_page_add(page, session_group);
}

static void update_stats_platform_visibility()
{
    auto link_set = [](AdwEntryRow* entry) {
        if (!entry)
            return false;
        const char* text = gtk_editable_get_text(GTK_EDITABLE(entry));
        return text && !trim_copy(text).empty();
    };
    if (g_stat_group_yt)
        gtk_widget_set_visible(GTK_WIDGET(g_stat_group_yt), link_set(g_yt_entry));
    if (g_stat_group_tw)
        gtk_widget_set_visible(GTK_WIDGET(g_stat_group_tw), link_set(g_tw_entry));
    if (g_stat_group_kk)
        gtk_widget_set_visible(GTK_WIDGET(g_stat_group_kk), link_set(g_kick_entry));
}

static void build_media_group(AdwPreferencesPage* page, const std::map<std::string, std::string>& kv,
                              GdkRGBA media_text_color, guint fit_idx, guint pos_idx)
{
    AdwPreferencesGroup* media_group = ADW_PREFERENCES_GROUP(make_group("Media overlay (image / GIF / text)"));
    g_media_path_entry = ADW_ENTRY_ROW(adw_entry_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(g_media_path_entry),
        "Image or GIF path / URL (leave empty for text-only)");
    gtk_editable_set_text(GTK_EDITABLE(g_media_path_entry), cfg_str(kv, "media_path", "").c_str());
    attach_file_picker(g_media_path_entry, "Choose image or GIF", false);
    adw_preferences_group_add(media_group, GTK_WIDGET(g_media_path_entry));
    GtkWidget* fit_dd = nullptr;
    AdwActionRow* fit_row = make_dropdown_row(
        "Fit mode", "How the image scales inside the media overlay", &g_media_fit);
    fit_dd = GTK_WIDGET(g_media_fit);
    gtk_drop_down_set_selected(GTK_DROP_DOWN(fit_dd), fit_idx);
    adw_preferences_group_add(media_group, GTK_WIDGET(fit_row));
    adw_preferences_group_add(media_group, GTK_WIDGET(make_spin_row(
        "Opacity (%)", "Media overlay transparency", 5.0, 100.0, 5.0, 0, &g_media_opacity)));
    adw_preferences_group_add(media_group, GTK_WIDGET(make_spin_row(
        "Corner radius", "Rounded corner radius in pixels (0 = square)", 0.0, 400.0, 1.0, 0,
        &g_media_radius)));
    g_media_text_entry = ADW_ENTRY_ROW(adw_entry_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(g_media_text_entry),
        "Text overlay (optional; works as a text-only overlay without an image)");
    gtk_editable_set_text(GTK_EDITABLE(g_media_text_entry), cfg_str(kv, "media_text", "").c_str());
    adw_preferences_group_add(media_group, GTK_WIDGET(g_media_text_entry));
    adw_preferences_group_add(media_group, GTK_WIDGET(make_spin_row(
        "Text size", "Font size for the text overlay", 8.0, 200.0, 1.0, 0, &g_media_text_size)));
    adw_preferences_group_add(media_group, GTK_WIDGET(make_color_row(
        "Text color", "Custom text overlay color", media_text_color, &g_media_text_color)));
    const char* const pos_items[] = {"top", "center", "bottom", nullptr};
    g_media_text_pos = nullptr;
    AdwActionRow* pos_row = make_dropdown_row_options(
        "Text position", "Where text appears inside the media overlay", pos_items, &g_media_text_pos);
    gtk_drop_down_set_selected(g_media_text_pos, pos_idx);
    adw_preferences_group_add(media_group, GTK_WIDGET(pos_row));

    AdwActionRow* cache_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(cache_row), "Media cache and refresh");
    adw_action_row_set_subtitle(cache_row,
        "Re-download URL media, or clear cached downloads. Local paths reload immediately.");
    add_action_button(cache_row, "Refresh media", "--media reload-media", false, "Reloaded media overlay");
    GtkWidget* clear_btn = gtk_button_new_with_label("Clear cache");
    gtk_widget_set_valign(clear_btn, GTK_ALIGN_CENTER);
    g_signal_connect(clear_btn, "clicked", G_CALLBACK(on_clear_media_cache), nullptr);
    adw_action_row_add_suffix(cache_row, clear_btn);
    adw_preferences_group_add(media_group, GTK_WIDGET(cache_row));
    adw_preferences_page_add(page, media_group);
}

static void build_maker_group(AdwPreferencesPage* page)
{
    AdwPreferencesGroup* maker_group = ADW_PREFERENCES_GROUP(
        make_group("Overlay maker - placeable widgets"));
    AdwActionRow* add_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(add_row), "Add overlay widget");
    adw_action_row_set_subtitle(add_row,
        "Types: counter, stopwatch, static text, image/GIF, countdown, clock, goal, recent-event ticker. Use Edit for on-screen controls.");
    const char* types[] = {"Counter", "Stopwatch", "Text", "Media (image/GIF)", "Countdown", "Clock",
                           "Goal", "Ticker", nullptr};
    GtkWidget* dd = gtk_drop_down_new_from_strings(types);
    gtk_widget_set_valign(dd, GTK_ALIGN_CENTER);
    g_new_widget_type = GTK_DROP_DOWN(dd);
    adw_action_row_add_suffix(add_row, dd);
    GtkWidget* add_btn = gtk_button_new_with_label("Add");
    gtk_widget_add_css_class(add_btn, "suggested-action");
    gtk_widget_set_valign(add_btn, GTK_ALIGN_CENTER);
    g_signal_connect(add_btn, "clicked", G_CALLBACK(on_add_widget), nullptr);
    adw_action_row_add_suffix(add_row, add_btn);
    adw_preferences_group_add(maker_group, GTK_WIDGET(add_row));

    AdwPreferencesGroup* widgets_group = ADW_PREFERENCES_GROUP(adw_preferences_group_new());
    adw_preferences_group_set_title(widgets_group, "Widgets");
    g_widgets_group = widgets_group;
    auto initial_widgets = read_widgets();
    for (const auto& def : initial_widgets)
        create_widget_ui(def);
    adw_preferences_page_add(page, maker_group);
    adw_preferences_page_add(page, widgets_group);
}

static void build_bottom_groups(AdwPreferencesPage* page)
{
    AdwPreferencesGroup* history_group = ADW_PREFERENCES_GROUP(make_group("History"));
    AdwActionRow* comments_history_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(comments_history_row), "Comments history");
    adw_action_row_set_subtitle(comments_history_row,
        "Last 1000 chat comments, written by the shared broker and persisted across restarts");
    add_history_button(comments_history_row, false);
    adw_preferences_group_add(history_group, GTK_WIDGET(comments_history_row));
    AdwActionRow* alerts_history_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(alerts_history_row), "Alerts history");
    adw_action_row_set_subtitle(alerts_history_row,
        "Last 100 special alerts (Super Chats, subs, gifts, raids, bits)");
    add_history_button(alerts_history_row, true);
    adw_preferences_group_add(history_group, GTK_WIDGET(alerts_history_row));
    adw_preferences_page_add(page, history_group);

    AdwPreferencesGroup* backup_group = ADW_PREFERENCES_GROUP(make_group("Backup and configuration"));
    AdwActionRow* restore_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(restore_row), "Export or import configuration");
    adw_action_row_set_subtitle(restore_row,
        "Bundle config.conf and widgets.conf as a .tar.gz, or restore them on another machine");
    GtkWidget* export_btn = gtk_button_new_with_label("Export...");
    gtk_widget_set_valign(export_btn, GTK_ALIGN_CENTER);
    g_signal_connect(export_btn, "clicked", G_CALLBACK(on_export_clicked), nullptr);
    adw_action_row_add_suffix(restore_row, export_btn);
    GtkWidget* import_btn = gtk_button_new_with_label("Import...");
    gtk_widget_set_valign(import_btn, GTK_ALIGN_CENTER);
    g_signal_connect(import_btn, "clicked", G_CALLBACK(on_import_clicked), nullptr);
    adw_action_row_add_suffix(restore_row, import_btn);
    adw_preferences_group_add(backup_group, GTK_WIDGET(restore_row));
    adw_preferences_page_add(page, backup_group);

    AdwPreferencesGroup* status_group = ADW_PREFERENCES_GROUP(make_group("Status"));
    AdwActionRow* status_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(status_row), "Last action");
    g_status_label = gtk_label_new("Ready");
    gtk_label_set_xalign(GTK_LABEL(g_status_label), 1.0f);
    gtk_label_set_ellipsize(GTK_LABEL(g_status_label), PANGO_ELLIPSIZE_END);
    gtk_widget_set_valign(g_status_label, GTK_ALIGN_CENTER);
    adw_action_row_add_suffix(status_row, g_status_label);
    adw_preferences_group_add(status_group, GTK_WIDGET(status_row));
    adw_preferences_page_add(page, status_group);
}

void build_main_window(GApplication* app)
{
    clean_legacy_config_keys();
    auto kv = read_config();
    double chat_font_v = std::clamp(cfg_num(kv, "font_size", 13.0), 8.0, 64.0);
    double chat_scale_v = std::clamp(cfg_num(kv, "scale", 1.0), 0.5, 3.0);
    double chat_opacity_v = std::clamp(cfg_num(kv, "background_opacity", 0.36), 0.05, 1.0);
    double alerts_font_v = std::clamp(cfg_num(kv, "alerts_font_size", chat_font_v), 8.0, 64.0);
    double alerts_scale_v = std::clamp(cfg_num(kv, "alerts_scale", chat_scale_v), 0.5, 3.0);
    double alerts_opacity_v = std::clamp(cfg_num(kv, "alerts_background_opacity", chat_opacity_v), 0.05, 1.0);
    double duration_v = std::clamp(cfg_num(kv, "alert_duration", 8.0), 1.0, 300.0);

    GdkRGBA yt_color{};
    if (!parse_hex_color(cfg_str(kv, "alerts_youtube_color", "#ffd15c"), yt_color))
        yt_color = {1.0f, 0.82f, 0.36f, 1.0f};
    GdkRGBA tw_color{};
    if (!parse_hex_color(cfg_str(kv, "alerts_twitch_color", "#cc9eff"), tw_color))
        tw_color = {0.80f, 0.62f, 1.0f, 1.0f};
    GdkRGBA kick_color{};
    if (!parse_hex_color(cfg_str(kv, "alerts_kick_color", "#53fc18"), kick_color))
        kick_color = {0.33f, 0.99f, 0.10f, 1.0f};
    double stats_font_v = std::clamp(cfg_num(kv, "stats_font_size", chat_font_v), 8.0, 64.0);
    double stats_scale_v = std::clamp(cfg_num(kv, "stats_scale", chat_scale_v), 0.5, 3.0);
    double stats_opacity_v = std::clamp(cfg_num(kv, "stats_background_opacity", chat_opacity_v), 0.05, 1.0);
    double media_opacity_v = std::clamp(cfg_num(kv, "media_opacity", 1.0), 0.05, 1.0);
    double media_radius_v = std::clamp(cfg_num(kv, "media_radius", 0.0), 0.0, 400.0);
    std::string media_fit_v = cfg_str(kv, "media_fit", "contain");
    double media_text_size_v = std::clamp(cfg_num(kv, "media_text_size", 28.0), 8.0, 200.0);
    std::string media_text_pos_v = cfg_str(kv, "media_text_pos", "bottom");
    GdkRGBA media_text_color{};
    if (!parse_hex_color(cfg_str(kv, "media_text_color", "#ffffff"), media_text_color))
        media_text_color = {1.0f, 1.0f, 1.0f, 1.0f};

    AdwApplicationWindow* win = ADW_APPLICATION_WINDOW(adw_application_window_new(GTK_APPLICATION(app)));
    gtk_window_set_default_size(GTK_WINDOW(win), 860, 920);
    gtk_window_set_title(GTK_WINDOW(win), "Live Chat Studio");

    AdwToolbarView* toolbar = ADW_TOOLBAR_VIEW(adw_toolbar_view_new());
    AdwHeaderBar* header = ADW_HEADER_BAR(adw_header_bar_new());
    adw_header_bar_set_title_widget(header,
        adw_window_title_new("Live Chat Studio", "Overlays, links, alerts, widgets and media"));
    GtkWidget* apply_btn = gtk_button_new_with_label("Apply");
    gtk_widget_add_css_class(apply_btn, "suggested-action");
    gtk_widget_set_tooltip_text(apply_btn, "Save config, widgets and apply styles live without reconnecting chat");
    g_signal_connect(apply_btn, "clicked", G_CALLBACK(on_apply), nullptr);
    adw_header_bar_pack_end(header, apply_btn);
    GtkWidget* all_sw = gtk_switch_new();
    gtk_widget_set_valign(all_sw, GTK_ALIGN_CENTER);
    gtk_widget_set_tooltip_text(all_sw,
        "Turn the whole overlay service on or off: chat, alerts, stats, widgets and shared broker");
    g_sw_all = GTK_SWITCH(all_sw);
    g_signal_connect(all_sw, "notify::active", G_CALLBACK(on_all_overlays_toggled), nullptr);
    adw_header_bar_pack_start(header, all_sw);
    GtkWidget* edit_both = gtk_button_new_with_label("Edit all");
    gtk_widget_set_tooltip_text(edit_both, "Toggle placement/edit mode on all overlays and widgets");
    g_signal_connect(edit_both, "clicked", G_CALLBACK(on_edit_both), nullptr);
    adw_header_bar_pack_start(header, edit_both);
    adw_toolbar_view_add_top_bar(toolbar, GTK_WIDGET(header));

    // Tabs (AdwViewStack + AdwViewSwitcher) keep each area on its own page
    // instead of one long scrolling preferences page.
    AdwViewStack* stack = ADW_VIEW_STACK(adw_view_stack_new());
    auto add_tab = [&](const char* name, const char* title, const char* icon) {
        AdwPreferencesPage* tab = ADW_PREFERENCES_PAGE(adw_preferences_page_new());
        AdwViewStackPage* stack_page =
            adw_view_stack_add_titled(stack, GTK_WIDGET(tab), name, title);
        adw_view_stack_page_set_icon_name(stack_page, icon);
        return tab;
    };
    AdwPreferencesPage* overlays_page = add_tab("overlays", "Overlays", "applications-system-symbolic");
    AdwPreferencesPage* chat_page = add_tab("chat", "Chat", "user-available-symbolic");
    AdwPreferencesPage* alerts_page = add_tab("alerts", "Alerts", "notification-symbolic");
    AdwPreferencesPage* stats_page = add_tab("stats", "Stats", "utilities-system-monitor-symbolic");
    AdwPreferencesPage* widgets_page = add_tab("widgets", "Widgets", "applications-graphics-symbolic");
    AdwPreferencesPage* data_page = add_tab("data", "Data", "folder-saved-search-symbolic");

    GtkWidget* switcher = adw_view_switcher_new();
    adw_view_switcher_set_stack(ADW_VIEW_SWITCHER(switcher), stack);
    adw_view_switcher_set_policy(ADW_VIEW_SWITCHER(switcher), ADW_VIEW_SWITCHER_POLICY_WIDE);
    GtkWidget* tab_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_halign(tab_bar, GTK_ALIGN_CENTER);
    gtk_widget_set_margin_top(tab_bar, 4);
    gtk_widget_set_margin_bottom(tab_bar, 4);
    gtk_box_append(GTK_BOX(tab_bar), switcher);
    adw_toolbar_view_add_top_bar(toolbar, tab_bar);

    build_overlay_groups(overlays_page, kv);
    build_process_group(overlays_page);
    build_links_group(overlays_page, kv);

    // Chat style.
    AdwPreferencesGroup* chat_group = ADW_PREFERENCES_GROUP(make_group("Chat overlay style"));
    adw_preferences_group_add(chat_group, GTK_WIDGET(make_spin_row(
        "Font size", "Chat text size before UI scale", 8.0, 64.0, 1.0, 0, &g_chat_font)));
    adw_preferences_group_add(chat_group, GTK_WIDGET(make_spin_row(
        "UI scale", "Scales padding, icons and controls", 0.5, 3.0, 0.05, 2, &g_chat_scale)));
    adw_preferences_group_add(chat_group, GTK_WIDGET(make_spin_row(
        "Background opacity (%)", "Feathered panel background opacity", 5.0, 100.0, 5.0, 0,
        &g_chat_opacity)));
    adw_preferences_page_add(chat_page, chat_group);

    build_alert_groups(alerts_page, kv, duration_v, yt_color, tw_color, kick_color);
    build_stats_groups(stats_page, kv);
    g_signal_connect(g_yt_entry, "changed", G_CALLBACK(+[](GtkEditable*, gpointer) {
        update_stats_platform_visibility();
    }), nullptr);
    g_signal_connect(g_tw_entry, "changed", G_CALLBACK(+[](GtkEditable*, gpointer) {
        update_stats_platform_visibility();
    }), nullptr);
    g_signal_connect(g_kick_entry, "changed", G_CALLBACK(+[](GtkEditable*, gpointer) {
        update_stats_platform_visibility();
    }), nullptr);
    update_stats_platform_visibility();
    guint fit_idx = media_fit_v == "cover" ? 1 : media_fit_v == "stretch" ? 2 : 0;
    guint pos_idx = media_text_pos_v == "top" ? 0 : media_text_pos_v == "center" ? 1 : 2;
    (void)fit_idx;
    (void)pos_idx;
    (void)build_media_group;
    build_maker_group(widgets_page);
    build_bottom_groups(data_page);

    // Populate style widgets.
    gtk_spin_button_set_value(g_chat_font, chat_font_v);
    gtk_spin_button_set_value(g_chat_scale, chat_scale_v);
    gtk_spin_button_set_value(g_chat_opacity, std::round(chat_opacity_v * 100.0));
    gtk_spin_button_set_value(g_alerts_font, alerts_font_v);
    gtk_spin_button_set_value(g_alerts_scale, alerts_scale_v);
    gtk_spin_button_set_value(g_alerts_opacity, std::round(alerts_opacity_v * 100.0));
    gtk_spin_button_set_value(g_stats_font, stats_font_v);
    gtk_spin_button_set_value(g_stats_scale, stats_scale_v);
    gtk_spin_button_set_value(g_stats_opacity, std::round(stats_opacity_v * 100.0));
    (void)media_opacity_v;
    (void)media_radius_v;
    (void)media_text_size_v;
    (void)media_text_color;

    adw_toolbar_view_set_content(toolbar, GTK_WIDGET(stack));
    adw_application_window_set_content(win, GTK_WIDGET(toolbar));

    g_signal_connect(win, "close-request", G_CALLBACK(+[](GtkWindow* w, gpointer) -> gboolean {
        if (g_main_window == w)
            g_main_window = nullptr;
        g_status_label = nullptr;
        g_chat_state_label = nullptr;
        g_alerts_state_label = nullptr;
        g_stats_state_label = nullptr;
        g_media_state_label = nullptr;
        g_sw_all = nullptr;
        g_sw_chat = nullptr;
        g_sw_alerts = nullptr;
        g_sw_stats = nullptr;
        return FALSE;
    }), nullptr);

    g_main_window = GTK_WINDOW(win);
    gtk_window_present(GTK_WINDOW(win));
    refresh_states();
    if (g_auto_history >= 0) {
        extern void open_history_window(bool alerts);
        open_history_window(g_auto_history != 0);
        g_auto_history = -1;
    }
    g_timeout_add_seconds(2, [](gpointer) -> gboolean {
        refresh_states();
        return G_SOURCE_CONTINUE;
    }, nullptr);
    (void)make_entry_action_row;
}
