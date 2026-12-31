// Copyright (c) 2026 Muhammad Rashid K
#include "studio.hpp"
#include "updater.hpp"

#ifndef LIVE_CHAT_OVERLAY_VERSION
#define LIVE_CHAT_OVERLAY_VERSION "0.6.0"
#endif

static void update_channels_ui();
static void update_stats_platform_visibility();

static void on_alert_test_clicked(GtkButton*, gpointer)
{
    if (!g_alert_test_kind)
        return;
    const char* kinds[] = {"sub", "gift", "raid", "bits", "member", "superchat", "announce", "kick", "all"};
    guint idx = gtk_drop_down_get_selected(g_alert_test_kind);
    std::string kind = kinds[idx <= 8 ? idx : 8];
    std::string out;
    int rc = run_cmd(tool_args("live-chat-alerts", {"alert-test", kind}), &out);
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
    updates["setup_complete"] = "true";
    updates["youtube_url"] = trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_yt_entry)));
    updates["twitch_url"] = trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_tw_entry)));
    updates["kick_url"] = trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_kick_entry)));
    updates["youtube_enabled"] = gtk_switch_get_active(g_yt_enabled) ? "true" : "false";
    updates["twitch_enabled"] = gtk_switch_get_active(g_tw_enabled) ? "true" : "false";
    updates["kick_enabled"] = gtk_switch_get_active(g_kick_enabled) ? "true" : "false";
    auto overlay_sel = read_overlay_selection(old_kv);
    updates["overlay_chat_enabled"] = overlay_sel.chat ? "true" : "false";
    updates["overlay_alerts_enabled"] = overlay_sel.alerts ? "true" : "false";
    updates["overlay_stats_enabled"] = overlay_sel.stats ? "true" : "false";
    updates["overlay_widgets_enabled"] = overlay_sel.widgets ? "true" : "false";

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
    updates["superchat_currency"] =
        trim_copy(gtk_editable_get_text(GTK_EDITABLE(g_superchat_currency)));
    updates["stats_yt_global_subs"] = sw(g_stats_yt_global_subs);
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
    int rc = run_cmd(tool_args("live-chat-overlay", {"reload-style-all"}), &out);
    if (rc == 0) {
        if (new_output != old_output)
            set_status("Saved and applied live; output changed - restart overlays to move them");
        else
            set_status("Saved and applied live (chat connections kept)");
    } else {
        set_status_from_error("Saved; overlays not running", out);
    }
    update_channels_ui();
    update_stats_platform_visibility();
    mark_config_dirty(false);
    refresh_states();
}

static void on_all_overlays_toggled(GObject* obj, GParamSpec*, gpointer)
{
    if (g_updating_process_switches)
        return;
    GtkSwitch* toggle = GTK_SWITCH(obj);
    bool want = gtk_switch_get_active(toggle);
    if (want && !any_overlay_selected(read_overlay_selection())) {
        g_updating_process_switches = true;
        gtk_switch_set_active(toggle, false);
        g_updating_process_switches = false;
        set_status("No overlays selected yet. Choose services and overlays in Setup.");
        open_setup_dialog();
        return;
    }
    g_switch_busy_until[toggle] = g_get_monotonic_time() + 3500000;
    if (want) {
        start_all_overlays();
        set_status("Starting selected overlays and shared broker...");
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
    int rc = run_cmd(tool_args("live-chat-overlay", {"toggle-edit-all"}), &out);
    if (rc == 0)
        set_status("Toggled edit mode on all overlays and widgets");
    else
        set_status_from_error("Edit all failed", out);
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
        run_cmd(tool_args("live-chat-overlay", {"reload-style-all"}), &out);
        set_status("Imported config bundle; restart Studio to refresh fields");
        mark_config_dirty(false);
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

static void on_open_path_done(GObject* source, GAsyncResult* result, gpointer)
{
    GError* err = nullptr;
    if (!gtk_file_launcher_launch_finish(GTK_FILE_LAUNCHER(source), result, &err)) {
        set_status_from_error("Could not open location", err ? err->message : "");
        if (err)
            g_error_free(err);
    }
}

static void open_path(const std::string& path, bool directory)
{
    if (directory) {
        std::error_code ec;
        fs::create_directories(path, ec);
    }
    GFile* file = g_file_new_for_path(path.c_str());
    GtkFileLauncher* launcher = gtk_file_launcher_new(file);
    gtk_file_launcher_launch(launcher, g_main_window, nullptr, on_open_path_done, nullptr);
    g_object_unref(launcher);
    g_object_unref(file);
}

void open_about_window()
{
    if (!g_main_window)
        return;
    AdwAboutDialog* about = ADW_ABOUT_DIALOG(adw_about_dialog_new());
    adw_about_dialog_set_application_name(about, "Live Chat Overlay");
    GtkIconTheme* theme = gtk_icon_theme_get_for_display(gdk_display_get_default());
    const char* app_icon = (theme && gtk_icon_theme_has_icon(theme, "dev.rashix.LiveChatStudio"))
                               ? "dev.rashix.LiveChatStudio"
                               : "video-display-symbolic";
    adw_about_dialog_set_application_icon(about, app_icon);
    adw_about_dialog_set_developer_name(about, "Muhammad Rashid K (Rashocean)");
    adw_about_dialog_set_version(about, LIVE_CHAT_OVERLAY_VERSION);
    adw_about_dialog_set_comments(about,
        "Native Windows and Linux live chat, alerts, statistics and widgets for "
        "YouTube Live, Twitch and Kick. Local-first, click-through Win32 layered, "
        "Wayland layer-shell or X11 ARGB overlays with a shared Python chat broker "
        "and a native OBS source plugin. Free and open source under the MIT license.");
    adw_about_dialog_set_website(about, "https://github.com/mrashieee/live-chat-studio");
    adw_about_dialog_set_issue_url(about, "https://github.com/mrashieee/live-chat-studio/issues");
    static const char* developers[] = {"Muhammad Rashid K (https://github.com/mrashieee)", nullptr};
    adw_about_dialog_set_developers(about, developers);
    adw_about_dialog_set_license_type(about, GTK_LICENSE_MIT_X11);
    adw_about_dialog_set_copyright(about, "© 2026 Muhammad Rashid K");
    adw_dialog_present(ADW_DIALOG(about), GTK_WIDGET(g_main_window));
}

// ---------------------------------------------------------------------------
// Shared helpers for the redesigned pages
// ---------------------------------------------------------------------------

static AdwPreferencesPage* new_page()
{
    return ADW_PREFERENCES_PAGE(adw_preferences_page_new());
}

static std::string version_text()
{
    return std::string("Version ") + LIVE_CHAT_OVERLAY_VERSION +
           " · MIT license\nBuilt by Muhammad Rashid K";
}

static void connect_dirty_signal(GtkWidget* widget, const char* signal)
{
    if (!widget)
        return;
    g_signal_connect(widget, signal, G_CALLBACK(+[](GtkWidget*, gpointer) {
        if (!g_updating_from_config)
            mark_config_dirty(true);
    }), nullptr);
}

static GtkWidget* add_row_button(AdwActionRow* row, const char* label, GCallback cb,
                                 gpointer data, bool suggested = false,
                                 const char* icon_override = nullptr)
{
    std::string l = label ? label : "";
    std::transform(l.begin(), l.end(), l.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const char* icon = icon_override;
    if (!icon) {
        if (l == "open") icon = "folder-open-symbolic";
        else if (l == "chats") icon = "text-x-generic-symbolic";
        else if (l == "alerts") icon = "preferences-system-notifications-symbolic";
        else if (l.find("export") != std::string::npos) icon = "document-save-symbolic";
        else if (l.find("import") != std::string::npos) icon = "document-open-symbolic";
        else if (l == "about") icon = "help-about-symbolic";
        else if (l == "add") icon = "list-add-symbolic";
    }
    GtkWidget* btn = make_content_button(label, icon, suggested ? "suggested-action" : nullptr);
    gtk_widget_set_valign(btn, GTK_ALIGN_CENTER);
    g_signal_connect(btn, "clicked", cb, data);
    adw_action_row_add_suffix(row, btn);
    return btn;
}

// ---------------------------------------------------------------------------
// Overview
// ---------------------------------------------------------------------------

static AdwActionRow* make_overview_channel_row(AdwPreferencesGroup* group, const char* title,
                                               GtkWidget** out_pill)
{
    AdwActionRow* row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(row), title);
    adw_action_row_set_subtitle(row, "No link configured");
    GtkWidget* suffix = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_valign(suffix, GTK_ALIGN_CENTER);
    *out_pill = make_status_pill("Not linked");
    gtk_box_append(GTK_BOX(suffix), *out_pill);
    GtkWidget* edit = make_content_button("Edit", "document-edit-symbolic");
    gtk_widget_set_valign(edit, GTK_ALIGN_CENTER);
    g_signal_connect(edit, "clicked", G_CALLBACK(+[](GtkButton*, gpointer) {
        show_page("channels");
    }), nullptr);
    gtk_box_append(GTK_BOX(suffix), edit);
    adw_action_row_add_suffix(row, suffix);
    adw_preferences_group_add(group, GTK_WIDGET(row));
    return row;
}

static AdwPreferencesPage* build_overview_page()
{
    AdwPreferencesPage* page = new_page();

    AdwPreferencesGroup* live = ADW_PREFERENCES_GROUP(make_group("Live status"));
    adw_preferences_group_set_description(live,
        "Nothing runs until you choose overlays. The header switch starts only the overlays selected in Setup or Surfaces.");
    AdwActionRow* service_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(service_row), "Overlay service");
    adw_action_row_set_subtitle(service_row, "Checking process state...");
    adw_action_row_set_subtitle_lines(service_row, 2);
    g_ov_detail_row = service_row;
    g_ov_service_pill = make_status_pill("OFFLINE");
    adw_action_row_add_suffix(service_row, g_ov_service_pill);
    adw_preferences_group_add(live, GTK_WIDGET(service_row));
    adw_preferences_page_add(page, live);

    AdwPreferencesGroup* channels = ADW_PREFERENCES_GROUP(make_group("Channels"));
    adw_preferences_group_set_description(channels,
        "Paste a live channel link on the Channels page. Public chat needs no login or API key.");
    g_ov_yt_row = make_overview_channel_row(channels, "YouTube", &g_ov_yt_pill);
    g_ov_tw_row = make_overview_channel_row(channels, "Twitch", &g_ov_tw_pill);
    g_ov_kk_row = make_overview_channel_row(channels, "Kick", &g_ov_kk_pill);
    adw_preferences_page_add(page, channels);

    AdwPreferencesGroup* actions = ADW_PREFERENCES_GROUP(make_group("Quick actions"));
    adw_preferences_group_set_description(actions,
        "Fast controls for live placement, visibility, alert previews and history.");

    AdwActionRow* setup_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(setup_row), "Setup and quick guide");
    adw_action_row_set_subtitle(setup_row,
        "How to use it, opacity controls, shortcuts for each system, services and overlays");
    add_row_button(setup_row, "Open", G_CALLBACK(+[](GtkButton*, gpointer) {
        open_setup_dialog();
    }), nullptr, false, "help-browser-symbolic");
    adw_preferences_group_add(actions, GTK_WIDGET(setup_row));

    AdwActionRow* place_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(place_row), "Edit and visibility");
    adw_action_row_set_subtitle(place_row,
        "Move or resize overlays on screen, or hide them without stopping the processes.");
    add_action_button(place_row, "Edit all", "toggle-edit-all", true,
                      "Toggled edit mode on all overlays and widgets");
    add_action_button(place_row, "Hide / Show", "toggle-visibility-all", false,
                      "Toggled overlay visibility");
    adw_preferences_group_add(actions, GTK_WIDGET(place_row));

    AdwActionRow* alert_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(alert_row), "Alert preview");
    adw_action_row_set_subtitle(alert_row,
        "Queue a sample Super Chat alert. Requires the alerts overlay to be running.");
    add_action_button(alert_row, "Test Super Chat", "--alerts alert-test superchat", false,
                      "Queued test alert: superchat");
    adw_preferences_group_add(actions, GTK_WIDGET(alert_row));

    AdwActionRow* history_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(history_row), "History");
    adw_action_row_set_subtitle(history_row,
        "Read the last 1000 chat messages or the last 100 special alerts.");
    add_row_button(history_row, "Chats", G_CALLBACK(+[](GtkButton*, gpointer) {
        open_history_window(false);
    }), nullptr);
    add_row_button(history_row, "Alerts", G_CALLBACK(+[](GtkButton*, gpointer) {
        open_history_window(true);
    }), nullptr);
    adw_preferences_group_add(actions, GTK_WIDGET(history_row));
    adw_preferences_page_add(page, actions);

    AdwPreferencesGroup* recent_group = ADW_PREFERENCES_GROUP(make_group("Recent chat"));
    g_ov_recent_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(g_ov_recent_row), "Latest messages");
    adw_preferences_row_set_use_markup(ADW_PREFERENCES_ROW(g_ov_recent_row), FALSE);
    adw_action_row_set_subtitle_lines(g_ov_recent_row, 0);
    adw_action_row_set_subtitle(g_ov_recent_row,
        "No chat messages yet. Connect a channel and start the overlays.");
    adw_preferences_group_add(recent_group, GTK_WIDGET(g_ov_recent_row));
    adw_preferences_page_add(page, recent_group);

    AdwPreferencesGroup* shortcuts = ADW_PREFERENCES_GROUP(make_group("Shortcuts"));
    AdwActionRow* shortcut_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(shortcut_row), "Keyboard shortcuts");
    adw_action_row_set_subtitle_lines(shortcut_row, 0);
    adw_action_row_set_subtitle(shortcut_row,
        "Open Setup and quick guide for Niri, Hyprland, Sway, GNOME, KDE and Windows bindings, including opacity-up / opacity-down for every overlay.");
    adw_preferences_group_add(shortcuts, GTK_WIDGET(shortcut_row));
    adw_preferences_page_add(page, shortcuts);

    return page;
}

// ---------------------------------------------------------------------------
// Surfaces
// ---------------------------------------------------------------------------

static AdwPreferencesPage* build_surfaces_page()
{
    AdwPreferencesPage* page = new_page();

    AdwPreferencesGroup* proc_group = ADW_PREFERENCES_GROUP(make_group("Overlay selection and processes"));
    adw_preferences_group_set_description(proc_group,
        "Choose the overlays you want and start or stop them here. The header switch starts every selected overlay (Wayland layer-shell, X11 window or Windows layered window); unselected overlays stay off.");
    auto add_proc = [&](const char* title, const char* subtitle, const char* wrapper,
                        GtkSwitch** out_switch, GtkWidget** out_pill) {
        AdwActionRow* row = ADW_ACTION_ROW(adw_action_row_new());
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(row), title);
        adw_action_row_set_subtitle(row, subtitle);
        *out_pill = make_status_pill("Stopped");
        adw_action_row_add_suffix(row, *out_pill);
        add_process_switch(row, wrapper, out_switch);
        adw_preferences_group_add(proc_group, GTK_WIDGET(row));
    };
    add_proc("Chat overlay",
             "Streaming chat from YouTube, Twitch and Kick through the shared broker",
             "live-chat-overlay", &g_sw_chat, &g_chat_state_label);
    add_proc("Alerts overlay",
             "One animated special event alert at a time, hidden when idle",
             "live-chat-alerts", &g_sw_alerts, &g_alerts_state_label);
    add_proc("Statistics overlay",
             "Subs, Gifts, Raids, Super Chat, Likes, Live views and Chats per platform",
             "live-chat-stats", &g_sw_stats, &g_stats_state_label);
    {
        AdwActionRow* row = ADW_ACTION_ROW(adw_action_row_new());
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(row), "Widgets");
        adw_action_row_set_subtitle(row,
            "Counter, timer, text, media, goal and ticker overlays from the Widgets page");
        g_widgets_state_label = make_status_pill("Stopped");
        adw_action_row_add_suffix(row, g_widgets_state_label);
        add_widgets_process_switch(row, &g_sw_widgets);
        adw_preferences_group_add(proc_group, GTK_WIDGET(row));
    }
    adw_preferences_page_add(page, proc_group);

    AdwPreferencesGroup* place_group = ADW_PREFERENCES_GROUP(make_group("Placement and visibility"));
    AdwActionRow* edit_on_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(edit_on_row), "Enable edit mode");
    adw_action_row_set_subtitle(edit_on_row,
        "Show placement controls on one overlay or all running overlays/widgets. Drag to move, right-drag to resize, OP -/+ opacity, red X closes.");
    adw_action_row_set_subtitle_lines(edit_on_row, 2);
    add_action_button(edit_on_row, "Chat", "edit-on", false, "Enabled chat overlay edit mode");
    add_action_button(edit_on_row, "Alerts", "--alerts edit-on", false, "Enabled alerts overlay edit mode");
    add_action_button(edit_on_row, "Stats", "--stats edit-on", false, "Enabled stats overlay edit mode");
    add_action_button(edit_on_row, "All", "edit-on-all", true,
                      "Enabled edit mode on all overlays and widgets");
    adw_preferences_group_add(place_group, GTK_WIDGET(edit_on_row));

    AdwActionRow* edit_off_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(edit_off_row), "Disable edit mode");
    adw_action_row_set_subtitle(edit_off_row,
        "Turn placement controls off for one overlay or all overlays/widgets without changing which surfaces are running.");
    adw_action_row_set_subtitle_lines(edit_off_row, 2);
    add_action_button(edit_off_row, "Chat", "edit-off", false, "Disabled chat overlay edit mode");
    add_action_button(edit_off_row, "Alerts", "--alerts edit-off", false, "Disabled alerts overlay edit mode");
    add_action_button(edit_off_row, "Stats", "--stats edit-off", false, "Disabled stats overlay edit mode");
    add_action_button(edit_off_row, "All", "edit-off-all", false,
                      "Disabled edit mode on all overlays and widgets");
    adw_preferences_group_add(place_group, GTK_WIDGET(edit_off_row));

    AdwActionRow* visibility_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(visibility_row), "Hide or show overlays");
    adw_action_row_set_subtitle(visibility_row,
        "Hide all overlays and widgets without stopping them, or restore the saved positions");
    add_action_button(visibility_row, "Hide / Show", "toggle-visibility-all", false,
                      "Toggled overlay visibility");
    add_action_button(visibility_row, "Reset positions", "reset-geometry-all", false,
                      "Reset overlay positions and sizes to defaults");
    adw_preferences_group_add(place_group, GTK_WIDGET(visibility_row));

    AdwActionRow* per_overlay_vis = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(per_overlay_vis),
        "Hide or show one overlay");
    adw_action_row_set_subtitle(per_overlay_vis,
        "Toggle a single overlay while it keeps running in the background. Hide Statistics when not needed; counter widgets keep updating.");
    adw_action_row_set_subtitle_lines(per_overlay_vis, 2);
    add_action_button(per_overlay_vis, "Chat", "toggle-visibility", false,
                      "Toggled chat overlay visibility");
    add_action_button(per_overlay_vis, "Alerts", "--alerts toggle-visibility", false,
                      "Toggled alerts overlay visibility");
    add_action_button(per_overlay_vis, "Statistics", "--stats toggle-visibility", false,
                      "Toggled statistics overlay visibility");
    adw_preferences_group_add(place_group, GTK_WIDGET(per_overlay_vis));
    adw_preferences_page_add(page, place_group);

    AdwPreferencesGroup* broker_group = ADW_PREFERENCES_GROUP(make_group("Shared broker"));
    adw_preferences_group_set_description(broker_group,
        "One local Python process connects to each configured platform and fans messages out to all overlays.");
    AdwActionRow* broker_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(broker_row), "Chat broker");
    adw_action_row_set_subtitle(broker_row,
        "Starts automatically with the first overlay and exits shortly after the last one disconnects.");
    adw_action_row_set_subtitle_lines(broker_row, 2);
    g_broker_state_label = make_status_pill("Stopped");
    adw_action_row_add_suffix(broker_row, g_broker_state_label);
    add_action_button(broker_row, "Reload", "broker-reload", false,
                      "Reloaded broker workers and overlay styles");
    adw_preferences_group_add(broker_group, GTK_WIDGET(broker_row));
    adw_preferences_page_add(page, broker_group);

    return page;
}

// ---------------------------------------------------------------------------
// Channels
// ---------------------------------------------------------------------------

static void update_channels_ui()
{
    struct Channel {
        AdwEntryRow* entry;
        GtkSwitch* enabled;
        AdwPreferencesGroup* group;
        const char* service;
        const char* hint;
    };
    Channel channels[] = {
        {g_yt_entry, g_yt_enabled, g_yt_group, "YouTube", "YouTube live video, /live channel URL or handle"},
        {g_tw_entry, g_tw_enabled, g_tw_group, "Twitch", "Twitch channel URL or name"},
        {g_kick_entry, g_kick_enabled, g_kk_group, "Kick", "Kick channel URL or slug"},
    };
    for (const auto& c : channels) {
        if (!c.entry || !c.group)
            continue;
        std::string url = trim_copy(gtk_editable_get_text(GTK_EDITABLE(c.entry)));
        bool on = c.enabled && gtk_switch_get_active(c.enabled);
        std::string desc;
        if (!on) {
            desc = std::string(c.service) + " is off. Turn it on to connect this service; "
                   "a saved link stays stored but is ignored.";
        } else if (url.empty()) {
            desc = std::string(c.service) + " is on. Paste a " + c.hint + " above, then Apply changes.";
        } else {
            desc = std::string(c.service) + " linked to " + url +
                   ". Public chat connects when the overlays are running.";
        }
        adw_preferences_group_set_description(c.group, desc.c_str());
    }
}

static AdwPreferencesGroup* build_channel_group(const char* title, const char* entry_title,
                                                const char* service, const char* key,
                                                const std::map<std::string, std::string>& kv,
                                                AdwEntryRow** out_entry, GtkSwitch** out_enabled)
{
    AdwPreferencesGroup* group = ADW_PREFERENCES_GROUP(make_group(title));
    AdwActionRow* enable_row = make_switch_row(
        (std::string("Connect ") + title).c_str(),
        "Off keeps this service disconnected even when a link is saved",
        service_enabled_in_config(kv, service), out_enabled);
    adw_preferences_group_add(group, GTK_WIDGET(enable_row));
    AdwEntryRow* entry = ADW_ENTRY_ROW(adw_entry_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(entry), entry_title);
    gtk_editable_set_text(GTK_EDITABLE(entry), cfg_str(kv, key, "").c_str());
    adw_preferences_group_add(group, GTK_WIDGET(entry));
    *out_entry = entry;
    return group;
}

static AdwPreferencesPage* build_channels_page(const std::map<std::string, std::string>& kv)
{
    AdwPreferencesPage* page = new_page();

    g_yt_group = build_channel_group("YouTube", "YouTube Live URL", "youtube", "youtube_url",
                                     kv, &g_yt_entry, &g_yt_enabled);
    g_tw_group = build_channel_group("Twitch", "Twitch channel URL or name", "twitch", "twitch_url",
                                     kv, &g_tw_entry, &g_tw_enabled);
    g_kk_group = build_channel_group("Kick", "Kick channel URL or name", "kick", "kick_url",
                                     kv, &g_kick_entry, &g_kick_enabled);
    adw_preferences_page_add(page, g_yt_group);
    adw_preferences_page_add(page, g_tw_group);
    adw_preferences_page_add(page, g_kk_group);

    AdwPreferencesGroup* output_group = ADW_PREFERENCES_GROUP(make_group("Display output"));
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
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(output_row), "Target output / monitor");
    adw_action_row_set_subtitle(output_row,
        "Target output and scale are read at overlay start. X11 uses XRandR output geometry and scale from Xft.dpi / GDK_SCALE; Wayland uses output scale. Restart overlays after changing it.");
    adw_action_row_set_subtitle_lines(output_row, 3);
    GtkWidget* dd = gtk_drop_down_new_from_strings(items.data());
    gtk_drop_down_set_selected(GTK_DROP_DOWN(dd), selected);
    gtk_widget_set_valign(dd, GTK_ALIGN_CENTER);
    adw_action_row_add_suffix(output_row, dd);
    g_output_dropdown = GTK_DROP_DOWN(dd);
    adw_preferences_group_add(output_group, GTK_WIDGET(output_row));
    adw_preferences_page_add(page, output_group);

    AdwPreferencesGroup* notes = ADW_PREFERENCES_GROUP(make_group("How links work"));
    AdwActionRow* note_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(note_row), "Local and login-free");
    adw_action_row_set_subtitle(note_row,
        "Chats are read from public web endpoints. Turn a service off or leave its link empty to "
        "disable that platform. Press Apply changes to reconnect workers when a link or switch changes.");
    adw_action_row_set_subtitle_lines(note_row, 0);
    adw_preferences_group_add(notes, GTK_WIDGET(note_row));
    adw_preferences_page_add(page, notes);

    return page;
}

// ---------------------------------------------------------------------------
// Chat style
// ---------------------------------------------------------------------------

static AdwPreferencesPage* build_chat_page()
{
    AdwPreferencesPage* page = new_page();
    AdwPreferencesGroup* chat_group = ADW_PREFERENCES_GROUP(make_group("Chat overlay style"));
    adw_preferences_group_set_description(chat_group,
        "Size, padding and feathered panel opacity for the unified chat overlay.");
    adw_preferences_group_add(chat_group, GTK_WIDGET(make_spin_row(
        "Font size", "Chat text size before UI scale", 8.0, 64.0, 1.0, 0, &g_chat_font)));
    adw_preferences_group_add(chat_group, GTK_WIDGET(make_spin_row(
        "UI scale", "Scales padding, icons and controls", 0.5, 3.0, 0.05, 2, &g_chat_scale)));
    adw_preferences_group_add(chat_group, GTK_WIDGET(make_spin_row(
        "Background opacity (%)", "Feathered panel background opacity", 0.0, 100.0, 5.0, 0,
        &g_chat_opacity)));
    adw_preferences_page_add(page, chat_group);
    return page;
}

// ---------------------------------------------------------------------------
// Alerts
// ---------------------------------------------------------------------------

static AdwExpanderRow* add_expander(AdwPreferencesGroup* group, const char* title, const char* subtitle)
{
    AdwExpanderRow* row = ADW_EXPANDER_ROW(adw_expander_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(row), title);
    adw_expander_row_set_subtitle(row, subtitle);
    adw_preferences_group_add(group, GTK_WIDGET(row));
    return row;
}

static void add_guide_row(AdwExpanderRow* expander, const char* title, const char* subtitle)
{
    AdwActionRow* row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(row), title);
    adw_action_row_set_subtitle(row, subtitle);
    adw_action_row_set_subtitle_lines(row, 0);
    adw_expander_row_add_row(expander, GTK_WIDGET(row));
}

static AdwPreferencesPage* build_alerts_page(const std::map<std::string, std::string>& kv,
                                            double duration_v, GdkRGBA yt_color,
                                            GdkRGBA tw_color, GdkRGBA kick_color)
{
    AdwPreferencesPage* page = new_page();

    AdwPreferencesGroup* queue_group = ADW_PREFERENCES_GROUP(make_group("Queue and test"));
    adw_preferences_group_set_description(queue_group,
        "Controls for the live alert queue. Requires the alerts overlay to be running.");
    AdwActionRow* queue_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(queue_row), "Alert queue");
    adw_action_row_set_subtitle(queue_row, "Skip the current alert or clear everything waiting");
    add_action_button(queue_row, "Skip", "--alerts alert-skip", false, "Skipped current alert");
    add_action_button(queue_row, "Clear", "--alerts alert-clear", false, "Cleared alert queue");
    adw_preferences_group_add(queue_group, GTK_WIDGET(queue_row));

    AdwActionRow* test_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(test_row), "Test alert");
    adw_action_row_set_subtitle(test_row,
        "Queue a sample event to check layout, images, sound and speech");
    const char* kinds[] = {"sub", "gift", "raid", "bits", "member", "superchat", "announce", "kick",
                           "all", nullptr};
    GtkWidget* kind_dd = gtk_drop_down_new_from_strings(kinds);
    gtk_widget_set_valign(kind_dd, GTK_ALIGN_CENTER);
    g_alert_test_kind = GTK_DROP_DOWN(kind_dd);
    adw_action_row_add_suffix(test_row, kind_dd);
    GtkWidget* test_btn = make_content_button("Test", "media-playback-start-symbolic");
    add_button_to_row(test_row, test_btn);
    g_signal_connect(test_btn, "clicked", G_CALLBACK(on_alert_test_clicked), nullptr);
    adw_preferences_group_add(queue_group, GTK_WIDGET(test_row));
    adw_preferences_page_add(page, queue_group);

    AdwPreferencesGroup* alert_style = ADW_PREFERENCES_GROUP(make_group("Timing and style"));
    adw_preferences_group_add(alert_style, GTK_WIDGET(make_spin_row(
        "Alert duration (seconds)", "How long each queued alert stays on screen", 1.0, 300.0, 1.0,
        1, &g_alerts_duration)));
    gtk_spin_button_set_value(g_alerts_duration, duration_v);
    adw_preferences_group_add(alert_style, GTK_WIDGET(make_spin_row(
        "Font size", "Alert text size before UI scale", 8.0, 64.0, 1.0, 0, &g_alerts_font)));
    adw_preferences_group_add(alert_style, GTK_WIDGET(make_spin_row(
        "UI scale", "Scales padding, icons and controls", 0.5, 3.0, 0.05, 2, &g_alerts_scale)));
    adw_preferences_group_add(alert_style, GTK_WIDGET(make_spin_row(
        "Background opacity (%)", "Feathered panel background opacity", 0.0, 100.0, 5.0, 0,
        &g_alerts_opacity)));
    adw_preferences_group_add(alert_style, GTK_WIDGET(make_color_row(
        "YouTube accent color", "Card fill, outline and horizontal border edges", yt_color, &g_yt_color)));
    adw_preferences_group_add(alert_style, GTK_WIDGET(make_color_row(
        "Twitch accent color", "Card fill, outline and horizontal border edges", tw_color, &g_tw_color)));
    adw_preferences_group_add(alert_style, GTK_WIDGET(make_color_row(
        "Kick accent color", "Card fill, outline and horizontal border edges", kick_color, &g_kick_color)));
    adw_preferences_page_add(page, alert_style);

    AdwPreferencesGroup* filters = ADW_PREFERENCES_GROUP(make_group("Event filters"));
    adw_preferences_group_set_description(filters,
        "Choose which events enter the alert queue. Events are still counted for statistics.");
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

    AdwPreferencesGroup* media = ADW_PREFERENCES_GROUP(make_group("Alert media"));
    adw_preferences_group_set_description(media,
        "Optional per-event GIF/image overrides and alert sounds. Sounds play with pw-play, paplay or mpv.");

    auto add_alert_entry_child = [&](AdwExpanderRow* expander, const char* title,
                                     const std::string& key, AdwEntryRow** out,
                                     const char* picker_title) {
        AdwEntryRow* e = ADW_ENTRY_ROW(adw_entry_row_new());
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(e), title);
        gtk_editable_set_text(GTK_EDITABLE(e), cfg_str(kv, key, "").c_str());
        attach_file_picker(e, picker_title, false);
        *out = e;
        adw_expander_row_add_row(expander, GTK_WIDGET(e));
    };

    AdwExpanderRow* images_exp = add_expander(media, "Per-event images",
        "GIF or image shown beside each alert type (path or URL)");
    add_alert_entry_child(images_exp, "Super Chat / sticker GIF or image", "alert_image_superchat",
                          &g_alert_image_superchat, "Choose media for alert");
    add_alert_entry_child(images_exp, "Sub / member / announcement GIF or image", "alert_image_sub",
                          &g_alert_image_sub, "Choose media for alert");
    add_alert_entry_child(images_exp, "Gift sub GIF or image", "alert_image_gift",
                          &g_alert_image_gift, "Choose media for alert");
    add_alert_entry_child(images_exp, "Raid / host GIF or image", "alert_image_raid",
                          &g_alert_image_raid, "Choose media for alert");
    add_alert_entry_child(images_exp, "Bits cheer GIF or image", "alert_image_bits",
                          &g_alert_image_bits, "Choose media for alert");

    AdwActionRow* sound_row = make_switch_row(
        "Alert sounds", "Play a sound file when a new alert reaches the front of the queue",
        cfg_bool(kv, "alert_sound_enabled", false), &g_alert_sound_enabled);
    adw_preferences_group_add(media, GTK_WIDGET(sound_row));
    AdwEntryRow* default_sound = ADW_ENTRY_ROW(adw_entry_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(default_sound),
        "Default sound file (fallback for every type)");
    gtk_editable_set_text(GTK_EDITABLE(default_sound), cfg_str(kv, "alert_sound_file", "").c_str());
    attach_file_picker(default_sound, "Choose default alert sound", false);
    g_alert_sound_file = default_sound;
    adw_preferences_group_add(media, GTK_WIDGET(default_sound));

    AdwExpanderRow* sounds_exp = add_expander(media, "Per-event sounds",
        "Optional sound overrides; the default file is used when empty");
    add_alert_entry_child(sounds_exp, "Super Chat / sticker alert sound", "alert_sound_superchat",
                          &g_alert_sound_superchat, "Choose sound for this alert type");
    add_alert_entry_child(sounds_exp, "Sub / member / announcement alert sound", "alert_sound_sub",
                          &g_alert_sound_sub, "Choose sound for this alert type");
    add_alert_entry_child(sounds_exp, "Gift sub alert sound", "alert_sound_gift",
                          &g_alert_sound_gift, "Choose sound for this alert type");
    add_alert_entry_child(sounds_exp, "Raid / host alert sound", "alert_sound_raid",
                          &g_alert_sound_raid, "Choose sound for this alert type");
    add_alert_entry_child(sounds_exp, "Bits cheer alert sound", "alert_sound_bits",
                          &g_alert_sound_bits, "Choose sound for this alert type");
    adw_preferences_page_add(page, media);

    AdwPreferencesGroup* tts = ADW_PREFERENCES_GROUP(make_group("Spoken alerts"));
    adw_preferences_group_set_description(tts,
        "Uses spd-say to speak alerts aloud. Placeholders: {platform} {badge} {author} {text}.");
    g_alert_tts_enabled = nullptr;
    AdwActionRow* tts_row = make_switch_row(
        "Spoken alerts (TTS)", "Speak new alerts with spd-say using the template below",
        cfg_bool(kv, "alert_tts_enabled", false), &g_alert_tts_enabled);
    adw_preferences_group_add(tts, GTK_WIDGET(tts_row));
    g_alert_tts_template = ADW_ENTRY_ROW(adw_entry_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(g_alert_tts_template),
        "TTS template");
    gtk_editable_set_text(GTK_EDITABLE(g_alert_tts_template),
                          cfg_str(kv, "alert_tts_template", "{platform} {badge} {author}: {text}").c_str());
    adw_preferences_group_add(tts, GTK_WIDGET(g_alert_tts_template));
    adw_preferences_page_add(page, tts);

    // Populate filter switches now that all rows exist.
    gtk_switch_set_active(g_show_superchat, cfg_bool(kv, "alert_show_superchat", true));
    gtk_switch_set_active(g_show_memberships, cfg_bool(kv, "alert_show_memberships", true));
    gtk_switch_set_active(g_show_subs, cfg_bool(kv, "alert_show_subs", true));
    gtk_switch_set_active(g_show_gifts, cfg_bool(kv, "alert_show_gifts", true));
    gtk_switch_set_active(g_show_raids, cfg_bool(kv, "alert_show_raids", true));
    gtk_switch_set_active(g_show_bits, cfg_bool(kv, "alert_show_bits", true));
    gtk_switch_set_active(g_show_announcements, cfg_bool(kv, "alert_show_announcements", true));

    return page;
}

// ---------------------------------------------------------------------------
// Statistics
// ---------------------------------------------------------------------------

static void update_stats_platform_visibility()
{
    auto active = [](AdwEntryRow* entry, GtkSwitch* enabled) {
        if (!entry || !enabled || !gtk_switch_get_active(enabled))
            return false;
        const char* text = gtk_editable_get_text(GTK_EDITABLE(entry));
        return text && !trim_copy(text).empty();
    };
    if (g_stat_group_yt)
        gtk_widget_set_visible(GTK_WIDGET(g_stat_group_yt), active(g_yt_entry, g_yt_enabled));
    if (g_stat_group_tw)
        gtk_widget_set_visible(GTK_WIDGET(g_stat_group_tw), active(g_tw_entry, g_tw_enabled));
    if (g_stat_group_kk)
        gtk_widget_set_visible(GTK_WIDGET(g_stat_group_kk), active(g_kick_entry, g_kick_enabled));
}

static AdwPreferencesPage* build_stats_page(const std::map<std::string, std::string>& kv)
{
    AdwPreferencesPage* page = new_page();

    AdwPreferencesGroup* stats_style = ADW_PREFERENCES_GROUP(make_group("Statistics overlay style"));
    adw_preferences_group_add(stats_style, GTK_WIDGET(make_spin_row(
        "Font size", "Counter text size before UI scale", 8.0, 64.0, 1.0, 0, &g_stats_font)));
    adw_preferences_group_add(stats_style, GTK_WIDGET(make_spin_row(
        "UI scale", "Scales padding and progress bars", 0.5, 3.0, 0.05, 2, &g_stats_scale)));
    adw_preferences_group_add(stats_style, GTK_WIDGET(make_spin_row(
        "Background opacity (%)", "Feathered panel background opacity", 0.0, 100.0, 5.0, 0,
        &g_stats_opacity)));
    const char* scopes[] = {"All time", "Current session", "Session + all-time", nullptr};
    g_stats_scope = nullptr;
    AdwActionRow* scope_row = make_dropdown_row_options(
        "Counter scope", "All-time totals, current stream session, or both", scopes, &g_stats_scope);
    std::string scope = cfg_str(kv, "stats_counter_scope", "all");
    gtk_drop_down_set_selected(g_stats_scope, scope == "session" ? 1 : scope == "both" ? 2 : 0);
    adw_preferences_group_add(stats_style, GTK_WIDGET(scope_row));
    g_superchat_currency = ADW_ENTRY_ROW(adw_entry_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(g_superchat_currency),
        "Super Chat currency symbol or code (leave empty to detect, e.g. $, ₹, €, £)");
    gtk_editable_set_text(GTK_EDITABLE(g_superchat_currency),
                          cfg_str(kv, "superchat_currency", "").c_str());
    adw_preferences_group_add(stats_style, GTK_WIDGET(g_superchat_currency));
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
        if (plat == "yt") {
            g_stats_yt_global_subs = nullptr;
            AdwActionRow* global_row = make_switch_row(
                "Global subscriber count",
                "Show total YouTube subscribers polled from the channel instead of subs counted during this overlay session",
                cfg_bool(kv, "stats_yt_global_subs", false), &g_stats_yt_global_subs);
            adw_preferences_group_add(g, GTK_WIDGET(global_row));
        }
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
        "Visible only when a YouTube link is set. Rows appear under the YouTube logo; 0 goal hides the bar.",
        {
            {"subs", "sub", "Subscribers", "stats_show_subs", "stats_sub_goal"},
            {"gifts", "gift", "Gifted Memberships", "stats_show_gifts", "stats_gift_goal"},
            {"superchat", "superchat", "Super Chats", "stats_show_superchat", "stats_superchat_goal"},
            {"likes", "likes", "Likes", "stats_show_likes", "stats_likes_goal"},
            {"views", "views", "Live views", "stats_show_views", "stats_views_goal"},
            {"comments", "comments", "Chats", "stats_show_comments", "stats_comments_goal"},
        });
    std::vector<MetricSpec> twitch_kick_specs = {
        {"subs", "sub", "Subs", "stats_show_subs", "stats_sub_goal"},
        {"gifts", "gift", "Gifts", "stats_show_gifts", "stats_gift_goal"},
        {"raids", "raid", "Raids", "stats_show_raids", "stats_raid_goal"},
        {"comments", "comments", "Chats", "stats_show_comments", "stats_comments_goal"},
    };
    g_stat_group_tw = build_platform_group("tw", "Twitch statistics",
        "Visible only when a Twitch link is set. Rows appear under the Twitch logo; 0 goal hides the bar.",
        twitch_kick_specs);
    g_stat_group_kk = build_platform_group("kk", "Kick statistics",
        "Visible only when a Kick link is set. Rows appear under the Kick logo; 0 goal hides the bar.",
        twitch_kick_specs);

    AdwPreferencesGroup* session_group = ADW_PREFERENCES_GROUP(make_group("Stream sessions and reset"));
    adw_preferences_group_set_description(session_group,
        "Track counters separately for the current stream. Ending a session archives it to sessions.tsv.");
    AdwActionRow* session_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(session_row), "Stream session");
    adw_action_row_set_subtitle(session_row,
        "Start, end and archive, or reset only the current session counters");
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

    return page;
}

// ---------------------------------------------------------------------------
// Widgets
// ---------------------------------------------------------------------------

static AdwPreferencesPage* build_widgets_page()
{
    AdwPreferencesPage* page = new_page();

    AdwPreferencesGroup* maker_group = ADW_PREFERENCES_GROUP(make_group("Add a widget"));
    adw_preferences_group_set_description(maker_group,
        "Each widget is its own click-through layer-shell surface with saved position and state.");
    AdwActionRow* add_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(add_row), "Widget type");
    adw_action_row_set_subtitle(add_row,
        "Counter, stopwatch, text, image/GIF, countdown, clock, goal, ticker or embedded video");
    const char* types[] = {"Counter", "Stopwatch", "Text", "Media (image/GIF)", "Countdown", "Clock",
                           "Goal", "Ticker", "Embedded video", nullptr};
    GtkWidget* dd = gtk_drop_down_new_from_strings(types);
    gtk_widget_set_valign(dd, GTK_ALIGN_CENTER);
    g_new_widget_type = GTK_DROP_DOWN(dd);
    adw_action_row_add_suffix(add_row, dd);
    GtkWidget* add_btn = make_content_button("Add", "list-add-symbolic", "suggested-action");
    gtk_widget_set_valign(add_btn, GTK_ALIGN_CENTER);
    g_signal_connect(add_btn, "clicked", G_CALLBACK(on_add_widget), nullptr);
    adw_action_row_add_suffix(add_row, add_btn);
    adw_preferences_group_add(maker_group, GTK_WIDGET(add_row));
    adw_preferences_page_add(page, maker_group);

    g_widgets_group = ADW_PREFERENCES_GROUP(adw_preferences_group_new());
    adw_preferences_group_set_title(g_widgets_group, "Widgets");
    adw_preferences_group_set_description(g_widgets_group,
        "Expand a widget to edit its title, content, style and live controls.");
    AdwActionRow* placeholder = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(placeholder), "No widgets yet");
    adw_action_row_set_subtitle(placeholder, "Pick a widget type above and press Add.");
    g_widget_placeholder = GTK_WIDGET(placeholder);
    adw_preferences_group_add(g_widgets_group, GTK_WIDGET(placeholder));
    auto initial_widgets = read_widgets();
    bool first_widget = true;
    for (const auto& def : initial_widgets) {
        create_widget_ui(def);
        if (first_widget && !g_widget_uis.empty() && g_widget_uis.back()->expander)
            adw_expander_row_set_expanded(g_widget_uis.back()->expander, TRUE);
        first_widget = false;
    }
    adw_preferences_page_add(page, g_widgets_group);

    return page;
}

// ---------------------------------------------------------------------------
// Data
// ---------------------------------------------------------------------------

static AdwPreferencesPage* build_data_page()
{
    AdwPreferencesPage* page = new_page();

    AdwPreferencesGroup* history_group = ADW_PREFERENCES_GROUP(make_group("History"));
    adw_preferences_group_set_description(history_group,
        "History is written by the shared broker and persists across restarts.");
    AdwActionRow* comments_history_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(comments_history_row), "Chat history");
    adw_action_row_set_subtitle(comments_history_row, "Last 1000 chat messages");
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
    adw_preferences_group_set_description(backup_group,
        "Bundles config.conf, widgets.conf and per-overlay geometry as a .tar.gz.");
    AdwActionRow* export_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(export_row), "Export configuration");
    adw_action_row_set_subtitle(export_row, "Save the current Studio setup to a config bundle");
    add_row_button(export_row, "Export…", G_CALLBACK(on_export_clicked), nullptr);
    adw_preferences_group_add(backup_group, GTK_WIDGET(export_row));

    AdwActionRow* import_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(import_row), "Import configuration");
    adw_action_row_set_subtitle(import_row, "Restore a config bundle and reload overlay styles");
    add_row_button(import_row, "Import…", G_CALLBACK(on_import_clicked), nullptr);
    adw_preferences_group_add(backup_group, GTK_WIDGET(import_row));
    adw_preferences_page_add(page, backup_group);

    AdwPreferencesGroup* files_group = ADW_PREFERENCES_GROUP(make_group("Files and logs"));
    adw_preferences_group_set_description(files_group,
        "Everything is stored in XDG config, state and cache directories. Open them for debugging or backup.");
    auto add_path_row = [&](const char* title, const char* subtitle, const std::string& path) {
        AdwActionRow* row = ADW_ACTION_ROW(adw_action_row_new());
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(row), title);
        adw_action_row_set_subtitle(row, subtitle);
        GtkWidget* btn = make_content_button("Open", "folder-open-symbolic");
        gtk_widget_set_valign(btn, GTK_ALIGN_CENTER);
        g_object_set_data_full(G_OBJECT(btn), "open-path", g_strdup(path.c_str()), g_free);
        g_signal_connect(btn, "clicked", G_CALLBACK(+[](GtkButton* button, gpointer data) {
            (void)data;
            const char* p = static_cast<const char*>(g_object_get_data(G_OBJECT(button), "open-path"));
            if (p)
                open_path(p, true);
        }), nullptr);
        adw_action_row_add_suffix(row, btn);
        adw_preferences_group_add(files_group, GTK_WIDGET(row));
    };
    fs::path cfg_dir = config_path().parent_path();
    fs::path state_dir = history_state_dir();
    const char* xdg_cache = g_getenv("XDG_CACHE_HOME");
    fs::path cache_base = (xdg_cache && *xdg_cache) ? fs::path(xdg_cache)
                                                    : fs::path(g_get_home_dir()) / ".cache";
    fs::path cache_dir = cache_base / "live-chat-overlay";
    add_path_row("Configuration folder", "config.conf, widgets.conf and geometry files", cfg_dir.string());
    add_path_row("State folder", "Counters, sessions, history files, widget state and application log", state_dir.string());
    add_path_row("Cache folder", "Downloaded emotes and media", cache_dir.string());
    {
        fs::path log_path = state_dir / "live-chat-studio.log";
        AdwActionRow* log_row = ADW_ACTION_ROW(adw_action_row_new());
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(log_row), "Application log file");
        adw_action_row_set_subtitle(log_row,
            "Version, timestamps and errors from Studio, overlays and the broker. Attach or paste it when reporting an issue.");
        adw_action_row_set_subtitle_lines(log_row, 2);
        GtkWidget* copy_btn = make_content_button("Copy", "edit-copy-symbolic");
        gtk_widget_set_valign(copy_btn, GTK_ALIGN_CENTER);
        g_signal_connect(copy_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer data) {
            fs::path path = *static_cast<fs::path*>(data);
            std::ifstream in(path, std::ios::binary);
            if (!in) {
                set_status("No log entries yet");
                return;
            }
            std::string text((std::istreambuf_iterator<char>(in)),
                             std::istreambuf_iterator<char>());
            if (text.empty()) {
                set_status("No log entries yet");
                return;
            }
            const size_t limit = 512 * 1024;
            if (text.size() > limit) {
                text = "... (earlier entries omitted; full log: " + path.string() + ")\n" +
                       text.substr(text.size() - limit);
            }
            GdkClipboard* clipboard = gdk_display_get_clipboard(gdk_display_get_default());
            if (clipboard) {
                gdk_clipboard_set_text(clipboard, text.c_str());
                set_status("Copied application log to clipboard");
            } else {
                set_status("Clipboard is unavailable");
            }
        }), new fs::path(log_path));
        adw_action_row_add_suffix(log_row, copy_btn);
        GtkWidget* open_btn = make_content_button("Open", "folder-open-symbolic");
        gtk_widget_set_valign(open_btn, GTK_ALIGN_CENTER);
        g_signal_connect(open_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer data) {
            fs::path path = *static_cast<fs::path*>(data);
            std::error_code ec;
            fs::create_directories(path.parent_path(), ec);
            if (!fs::exists(path, ec)) {
                std::ofstream touch(path, std::ios::app);
            }
            open_path(path.string(), false);
        }), new fs::path(log_path));
        adw_action_row_add_suffix(log_row, open_btn);
        adw_preferences_group_add(files_group, GTK_WIDGET(log_row));
    }
    adw_preferences_page_add(page, files_group);

    adw_preferences_page_add(page, build_update_group());

    AdwPreferencesGroup* about_group = ADW_PREFERENCES_GROUP(make_group("About"));
    AdwActionRow* about_row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(about_row), "Live Chat Overlay");
    adw_action_row_set_subtitle(about_row, version_text().c_str());
    add_row_button(about_row, "About", G_CALLBACK(+[](GtkButton*, gpointer) {
        open_about_window();
    }), nullptr);
    adw_preferences_group_add(about_group, GTK_WIDGET(about_row));
    adw_preferences_page_add(page, about_group);

    return page;
}

// ---------------------------------------------------------------------------
// Shell
// ---------------------------------------------------------------------------

static GtkWidget* wrap_page(AdwPreferencesPage* prefs, const char* title, const char* subtitle)
{
    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget* header = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_widget_set_margin_top(header, 22);
    gtk_widget_set_margin_bottom(header, 6);
    gtk_widget_set_margin_start(header, 12);
    gtk_widget_set_margin_end(header, 12);
    GtkWidget* title_label = gtk_label_new(title);
    gtk_widget_add_css_class(title_label, "title-1");
    gtk_label_set_xalign(GTK_LABEL(title_label), 0.0f);
    GtkWidget* subtitle_label = gtk_label_new(subtitle);
    gtk_widget_add_css_class(subtitle_label, "dim-label");
    gtk_label_set_xalign(GTK_LABEL(subtitle_label), 0.0f);
    gtk_label_set_wrap(GTK_LABEL(subtitle_label), TRUE);
    gtk_label_set_wrap_mode(GTK_LABEL(subtitle_label), PANGO_WRAP_WORD_CHAR);
    gtk_box_append(GTK_BOX(header), title_label);
    gtk_box_append(GTK_BOX(header), subtitle_label);
    AdwClamp* clamp = ADW_CLAMP(adw_clamp_new());
    adw_clamp_set_maximum_size(clamp, 600);
    adw_clamp_set_tightening_threshold(clamp, 480);
    adw_clamp_set_child(clamp, header);
    gtk_box_append(GTK_BOX(box), GTK_WIDGET(clamp));
    gtk_widget_set_hexpand(GTK_WIDGET(prefs), TRUE);
    gtk_widget_set_vexpand(GTK_WIDGET(prefs), TRUE);
    gtk_box_append(GTK_BOX(box), GTK_WIDGET(prefs));
    return box;
}

static void add_nav_section(GtkWidget* list, const char* label)
{
    GtkWidget* row = gtk_list_box_row_new();
    gtk_list_box_row_set_activatable(GTK_LIST_BOX_ROW(row), FALSE);
    gtk_list_box_row_set_selectable(GTK_LIST_BOX_ROW(row), FALSE);
    GtkWidget* text = gtk_label_new(label);
    gtk_widget_add_css_class(text, "caption");
    gtk_widget_add_css_class(text, "dim-label");
    gtk_label_set_xalign(GTK_LABEL(text), 0.0f);
    gtk_widget_set_margin_top(text, 12);
    gtk_widget_set_margin_bottom(text, 4);
    gtk_widget_set_margin_start(text, 12);
    gtk_widget_set_margin_end(text, 12);
    gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), text);
    gtk_list_box_append(GTK_LIST_BOX(list), row);
}

static GtkListBoxRow* add_nav_row(GtkWidget* list, const char* name, const char* label, const char* icon)
{
    GtkWidget* row = gtk_list_box_row_new();
    g_object_set_data_full(G_OBJECT(row), "page-name", g_strdup(name), g_free);
    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_widget_set_margin_top(box, 8);
    gtk_widget_set_margin_bottom(box, 8);
    gtk_widget_set_margin_start(box, 10);
    gtk_widget_set_margin_end(box, 10);
    GtkWidget* image = gtk_image_new_from_icon_name(icon);
    gtk_image_set_pixel_size(GTK_IMAGE(image), 16);
    gtk_widget_set_valign(image, GTK_ALIGN_CENTER);
    GtkWidget* text = gtk_label_new(label);
    gtk_label_set_xalign(GTK_LABEL(text), 0.0f);
    gtk_widget_set_hexpand(text, TRUE);
    gtk_box_append(GTK_BOX(box), image);
    gtk_box_append(GTK_BOX(box), text);
    gtk_list_box_row_set_child(GTK_LIST_BOX_ROW(row), box);
    gtk_list_box_append(GTK_LIST_BOX(list), row);
    return GTK_LIST_BOX_ROW(row);
}

void show_page(const std::string& name)
{
    if (!g_nav_list || !g_page_stack)
        return;
    gtk_stack_set_visible_child_name(GTK_STACK(g_page_stack), name.c_str());
    GtkListBoxRow* target = nullptr;
    for (int i = 0;; ++i) {
        GtkListBoxRow* row = gtk_list_box_get_row_at_index(GTK_LIST_BOX(g_nav_list), i);
        if (!row)
            break;
        const char* page = static_cast<const char*>(g_object_get_data(G_OBJECT(row), "page-name"));
        if (page && name == page) {
            target = row;
            break;
        }
    }
    if (target && gtk_list_box_row_get_selectable(target) &&
        gtk_list_box_get_selected_row(GTK_LIST_BOX(g_nav_list)) != target)
        gtk_list_box_select_row(GTK_LIST_BOX(g_nav_list), target);
}

static GtkWidget* make_header_menu_button()
{
    GtkWidget* menu_btn = gtk_menu_button_new();
    gtk_menu_button_set_icon_name(GTK_MENU_BUTTON(menu_btn), "open-menu-symbolic");
    gtk_widget_set_tooltip_text(menu_btn, "Main menu");
    GtkWidget* popover = gtk_popover_new();
    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_widget_set_margin_top(box, 6);
    gtk_widget_set_margin_bottom(box, 6);
    gtk_widget_set_margin_start(box, 6);
    gtk_widget_set_margin_end(box, 6);
    GtkWidget* updates_btn = make_content_button("Check for updates",
        "software-update-available-symbolic", "flat");
    g_signal_connect(updates_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer data) {
        gtk_popover_popdown(GTK_POPOVER(data));
        show_page("data");
        updates_check_async();
    }), popover);
    gtk_box_append(GTK_BOX(box), updates_btn);
    GtkWidget* about_btn = make_content_button("About Live Chat Overlay",
        "help-about-symbolic", "flat");
    g_signal_connect(about_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer data) {
        gtk_popover_popdown(GTK_POPOVER(data));
        open_about_window();
    }), popover);
    gtk_box_append(GTK_BOX(box), about_btn);
    GtkWidget* cfg_btn = make_content_button("Open configuration folder",
        "folder-open-symbolic", "flat");
    g_signal_connect(cfg_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer data) {
        gtk_popover_popdown(GTK_POPOVER(data));
        open_path(config_path().parent_path().string(), true);
    }), popover);
    gtk_box_append(GTK_BOX(box), cfg_btn);
    gtk_popover_set_child(GTK_POPOVER(popover), box);
    gtk_menu_button_set_popover(GTK_MENU_BUTTON(menu_btn), popover);
    return menu_btn;
}

static void connect_all_dirty_signals()
{
    auto connect_entry = [](GtkWidget* w) { connect_dirty_signal(w, "changed"); };
    auto connect_switch = [](GtkWidget* w) { connect_dirty_signal(w, "notify::active"); };
    auto connect_spin = [](GtkWidget* w) { connect_dirty_signal(w, "value-changed"); };
    auto connect_dropdown = [](GtkWidget* w) { connect_dirty_signal(w, "notify::selected"); };
    auto connect_color = [](GtkWidget* w) { connect_dirty_signal(w, "notify::rgba"); };

    connect_entry(GTK_WIDGET(g_yt_entry));
    connect_entry(GTK_WIDGET(g_tw_entry));
    connect_entry(GTK_WIDGET(g_kick_entry));
    connect_switch(GTK_WIDGET(g_yt_enabled));
    connect_switch(GTK_WIDGET(g_tw_enabled));
    connect_switch(GTK_WIDGET(g_kick_enabled));
    connect_dropdown(GTK_WIDGET(g_output_dropdown));

    connect_spin(GTK_WIDGET(g_chat_font));
    connect_spin(GTK_WIDGET(g_chat_scale));
    connect_spin(GTK_WIDGET(g_chat_opacity));

    connect_spin(GTK_WIDGET(g_alerts_font));
    connect_spin(GTK_WIDGET(g_alerts_scale));
    connect_spin(GTK_WIDGET(g_alerts_opacity));
    connect_spin(GTK_WIDGET(g_alerts_duration));
    connect_color(GTK_WIDGET(g_yt_color));
    connect_color(GTK_WIDGET(g_tw_color));
    connect_color(GTK_WIDGET(g_kick_color));

    connect_switch(GTK_WIDGET(g_stats_yt_global_subs));
    connect_switch(GTK_WIDGET(g_show_superchat));
    connect_switch(GTK_WIDGET(g_show_memberships));
    connect_switch(GTK_WIDGET(g_show_subs));
    connect_switch(GTK_WIDGET(g_show_gifts));
    connect_switch(GTK_WIDGET(g_show_raids));
    connect_switch(GTK_WIDGET(g_show_bits));
    connect_switch(GTK_WIDGET(g_show_announcements));

    connect_entry(GTK_WIDGET(g_alert_image_superchat));
    connect_entry(GTK_WIDGET(g_alert_image_sub));
    connect_entry(GTK_WIDGET(g_alert_image_gift));
    connect_entry(GTK_WIDGET(g_alert_image_raid));
    connect_entry(GTK_WIDGET(g_alert_image_bits));
    connect_switch(GTK_WIDGET(g_alert_sound_enabled));
    connect_entry(GTK_WIDGET(g_alert_sound_file));
    connect_entry(GTK_WIDGET(g_alert_sound_superchat));
    connect_entry(GTK_WIDGET(g_alert_sound_sub));
    connect_entry(GTK_WIDGET(g_alert_sound_gift));
    connect_entry(GTK_WIDGET(g_alert_sound_raid));
    connect_entry(GTK_WIDGET(g_alert_sound_bits));
    connect_switch(GTK_WIDGET(g_alert_tts_enabled));
    connect_entry(GTK_WIDGET(g_alert_tts_template));

    connect_spin(GTK_WIDGET(g_stats_font));
    connect_spin(GTK_WIDGET(g_stats_scale));
    connect_spin(GTK_WIDGET(g_stats_opacity));
    connect_dropdown(GTK_WIDGET(g_stats_scope));
    connect_entry(GTK_WIDGET(g_superchat_currency));
    for (const auto& [plat, metrics] : g_stat_metric_uis) {
        for (const auto& m : metrics) {
            if (m.show)
                connect_switch(GTK_WIDGET(m.show));
            if (m.goal)
                connect_spin(GTK_WIDGET(m.goal));
        }
    }
}

struct SetupDialogUi {
    AdwDialog* dialog = nullptr;
    GtkSwitch* yt_sw = nullptr;
    GtkSwitch* tw_sw = nullptr;
    GtkSwitch* kk_sw = nullptr;
    AdwEntryRow* yt_entry = nullptr;
    AdwEntryRow* tw_entry = nullptr;
    AdwEntryRow* kk_entry = nullptr;
    GtkSwitch* chat_sw = nullptr;
    GtkSwitch* alerts_sw = nullptr;
    GtkSwitch* stats_sw = nullptr;
    GtkSwitch* widgets_sw = nullptr;
    bool first_run = true;
};

static AdwDialog* g_setup_dialog = nullptr;

static void finish_setup_dialog(SetupDialogUi* ui, bool start_now)
{
    if (!ui)
        return;
    std::string yt_url = trim_copy(gtk_editable_get_text(GTK_EDITABLE(ui->yt_entry)));
    std::string tw_url = trim_copy(gtk_editable_get_text(GTK_EDITABLE(ui->tw_entry)));
    std::string kk_url = trim_copy(gtk_editable_get_text(GTK_EDITABLE(ui->kk_entry)));
    bool yt_on = gtk_switch_get_active(ui->yt_sw);
    bool tw_on = gtk_switch_get_active(ui->tw_sw);
    bool kk_on = gtk_switch_get_active(ui->kk_sw);
    OverlaySelection sel;
    sel.chat = gtk_switch_get_active(ui->chat_sw);
    sel.alerts = gtk_switch_get_active(ui->alerts_sw);
    sel.stats = gtk_switch_get_active(ui->stats_sw);
    sel.widgets = gtk_switch_get_active(ui->widgets_sw);

    std::map<std::string, std::string> updates = {
        {"setup_complete", "true"},
        {"youtube_url", yt_url},
        {"twitch_url", tw_url},
        {"kick_url", kk_url},
        {"youtube_enabled", yt_on ? "true" : "false"},
        {"twitch_enabled", tw_on ? "true" : "false"},
        {"kick_enabled", kk_on ? "true" : "false"},
        {"overlay_chat_enabled", sel.chat ? "true" : "false"},
        {"overlay_alerts_enabled", sel.alerts ? "true" : "false"},
        {"overlay_stats_enabled", sel.stats ? "true" : "false"},
        {"overlay_widgets_enabled", sel.widgets ? "true" : "false"},
    };
    if (!write_config_values(updates)) {
        set_status("Failed to write config.conf");
        return;
    }

    if (g_yt_entry)
        gtk_editable_set_text(GTK_EDITABLE(g_yt_entry), yt_url.c_str());
    if (g_tw_entry)
        gtk_editable_set_text(GTK_EDITABLE(g_tw_entry), tw_url.c_str());
    if (g_kick_entry)
        gtk_editable_set_text(GTK_EDITABLE(g_kick_entry), kk_url.c_str());
    if (g_yt_enabled)
        gtk_switch_set_active(g_yt_enabled, yt_on);
    if (g_tw_enabled)
        gtk_switch_set_active(g_tw_enabled, tw_on);
    if (g_kick_enabled)
        gtk_switch_set_active(g_kick_enabled, kk_on);
    update_channels_ui();
    update_stats_platform_visibility();
    mark_config_dirty(false);

    const bool reopen = !ui->first_run;
    if (reopen)
        stop_all_overlays();
    if (start_now && any_overlay_selected(sel)) {
        if (reopen) {
            set_status("Setup saved; restarting selected overlays...");
            g_timeout_add(900, [](gpointer) -> gboolean {
                start_all_overlays();
                refresh_states();
                return G_SOURCE_REMOVE;
            }, nullptr);
        } else {
            start_all_overlays();
            set_status("Setup saved; starting selected overlays and shared broker...");
        }
        g_timeout_add(1500, [](gpointer) -> gboolean {
            refresh_states();
            return G_SOURCE_REMOVE;
        }, nullptr);
        g_timeout_add(2600, [](gpointer) -> gboolean {
            refresh_states();
            return G_SOURCE_REMOVE;
        }, nullptr);
        g_timeout_add(4400, [](gpointer) -> gboolean {
            refresh_states();
            return G_SOURCE_REMOVE;
        }, nullptr);
    } else if (start_now) {
        set_status("Setup saved. No overlays selected, so nothing is running.");
    } else if (reopen) {
        set_status("Setup saved. All overlays stopped; flip the header switch to start the selection.");
        g_timeout_add(1500, [](gpointer) -> gboolean {
            refresh_states();
            return G_SOURCE_REMOVE;
        }, nullptr);
    } else {
        set_status("Setup saved. Overlays stay stopped until you flip the header switch.");
    }
    refresh_states();
    adw_dialog_close(ui->dialog);
}

void open_setup_dialog()
{
    if (!g_main_window)
        return;
    if (g_setup_dialog) {
        adw_dialog_present(g_setup_dialog, GTK_WIDGET(g_main_window));
        return;
    }
    auto kv = read_config();
    OverlaySelection sel = read_overlay_selection(kv);
    SetupDialogUi* ui = g_new0(SetupDialogUi, 1);
    ui->first_run = needs_setup();

    AdwDialog* dialog = ADW_DIALOG(adw_dialog_new());
    ui->dialog = dialog;
    adw_dialog_set_title(dialog, ui->first_run ? "Welcome to Live Chat Studio" : "Setup and quick guide");
    adw_dialog_set_content_width(dialog, 720);
    adw_dialog_set_content_height(dialog, 780);

    AdwPreferencesPage* page = ADW_PREFERENCES_PAGE(adw_preferences_page_new());

    AdwPreferencesGroup* guide = ADW_PREFERENCES_GROUP(make_group("Quick start guide"));
    adw_preferences_group_set_description(guide,
        "New here? Follow the quick guide, then choose your services and overlays below. Nothing runs until you press Start.");

    AdwExpanderRow* steps_exp = add_expander(guide, "How to use Live Chat Studio",
        "Connect a channel, choose overlays, start them, then place and fade them");
    add_guide_row(steps_exp, "1. Connect a channel",
        "Channels → paste a YouTube, Twitch or Kick link and switch it on. Public chat needs no login or API key.");
    add_guide_row(steps_exp, "2. Choose overlays",
        "Chat, Alerts, Statistics or Widgets. Only the selected overlays start; use this guide any time from Overview → Setup and quick guide.");
    add_guide_row(steps_exp, "3. Start",
        "Press Start selected overlays below, or flip the unlabeled master switch at the top-left of Studio.");
    add_guide_row(steps_exp, "4. Place and adjust",
        "Edit all shows move/resize, OP -/+ opacity (5% steps) and a close button on every overlay. Apply changes saves Studio edits.");
    adw_expander_row_set_expanded(steps_exp, TRUE);

    AdwExpanderRow* links_exp = add_expander(guide, "Connect a channel: links and steps",
        "Paste a public channel address, flip the service switch on, then press Start");
    add_guide_row(links_exp, "YouTube",
        "Use https://www.youtube.com/@your_handle or https://www.youtube.com/@your_handle/live (a live video URL also works). The channel must be live; if it is offline the broker waits and retries automatically.");
    add_guide_row(links_exp, "Twitch",
        "Use https://www.twitch.tv/your_username or https://www.twitch.tv/your_username/live. A plain username also works.");
    add_guide_row(links_exp, "Kick",
        "Use https://kick.com/your_slug. A plain slug also works.");
    add_guide_row(links_exp, "Steps",
        "1. Switch the service on.  2. Paste its link.  3. Select overlays below.  4. Press Start selected overlays (or Start / Apply changes in Studio).\nNo account, login or API key is needed. Links stay saved when you switch a service off; use Channels later to change links or reconnect.");
    adw_expander_row_set_expanded(links_exp, TRUE);

    AdwExpanderRow* opacity_exp = add_expander(guide, "Opacity: one shared value",
        "Studio and overlay edit mode change the same setting; edits sync both ways");
    add_guide_row(opacity_exp, "In Studio",
        "Chat style, Alerts or Statistics → Background opacity (%). Lower values make the panel more transparent; 0% leaves text only.");
    add_guide_row(opacity_exp, "On the overlay",
        "Turn on Edit all, then click OP - or OP + above any panel. Each click changes 5%; the value is saved to config.conf.");
    add_guide_row(opacity_exp, "By keyboard shortcut",
        "Bind live-chat-overlay opacity-down and opacity-up. For the other surfaces use live-chat-alerts or live-chat-stats before opacity-down / opacity-up.");
    add_guide_row(opacity_exp, "Note",
        "Embedded video widgets have a separate Media opacity for video content, plus Background opacity for the panel.");
    adw_expander_row_set_expanded(opacity_exp, TRUE);

    AdwExpanderRow* keys_exp = add_expander(guide, "Keyboard shortcuts by system",
        "Optional examples: edit placement, hide/show and opacity down/up");
    add_guide_row(keys_exp, "Commands",
        "Edit mode on/off: live-chat-overlay edit-on / edit-off\nEdit mode all: live-chat-overlay edit-on-all / edit-off-all\nPer overlay edit: live-chat-alerts edit-on/off, live-chat-stats edit-on/off, live-chat-widget ID edit-on/off\nHide/show all: live-chat-overlay toggle-visibility-all\nHide/show one: live-chat-overlay toggle-visibility / live-chat-alerts toggle-visibility / live-chat-stats toggle-visibility\nChat opacity: live-chat-overlay opacity-down / opacity-up\nAlerts opacity: live-chat-alerts opacity-down / opacity-up\nStats opacity: live-chat-stats opacity-down / opacity-up\nIf the command is not on PATH, use its full path (for example ~/.nix-profile/bin/live-chat-overlay).");
    add_guide_row(keys_exp, "Niri",
        R"(In config.kdl:
binds {
    Mod+Alt+E       { spawn "live-chat-overlay" "edit-on-all"; }
    Mod+Alt+Shift+E { spawn "live-chat-overlay" "edit-off-all"; }
    Mod+Alt+Minus   { spawn "live-chat-overlay" "opacity-down"; }
    Mod+Alt+Equal   { spawn "live-chat-overlay" "opacity-up"; }
})");
    add_guide_row(keys_exp, "Hyprland",
        R"(In hyprland.conf:
bind = SUPER ALT, E, exec, live-chat-overlay edit-on-all
bind = SUPER ALT SHIFT, E, exec, live-chat-overlay edit-off-all
bind = SUPER ALT, minus, exec, live-chat-overlay opacity-down
bind = SUPER ALT, equal, exec, live-chat-overlay opacity-up)");
    add_guide_row(keys_exp, "Sway",
        R"(In ~/.config/sway/config:
bindsym $mod+Alt+e exec live-chat-overlay edit-on-all
bindsym $mod+Alt+Shift+e exec live-chat-overlay edit-off-all
bindsym $mod+Alt+minus exec live-chat-overlay opacity-down
bindsym $mod+Alt+equal exec live-chat-overlay opacity-up)");
    add_guide_row(keys_exp, "GNOME",
        "Settings → Keyboard → Custom Shortcuts → +. Set the command to live-chat-overlay opacity-down (repeat with opacity-up, edit-on-all, edit-off-all and toggle-visibility-all).");
    add_guide_row(keys_exp, "KDE Plasma",
        "System Settings → Shortcuts → Custom Shortcuts → New → Global Shortcut → Command/URL. Set the action to live-chat-overlay opacity-down (repeat for opacity-up).");
    add_guide_row(keys_exp, "Windows 10/11",
        "Create a shortcut to live-chat-overlay.exe edit-on-all (or use your keyboard software), then set Shortcut key in its Properties. Repeat for edit-off-all, opacity-up and opacity-down.");
    adw_expander_row_set_expanded(keys_exp, TRUE);
    adw_preferences_page_add(page, guide);

    AdwPreferencesGroup* services = ADW_PREFERENCES_GROUP(make_group("Streaming services"));
    adw_preferences_group_set_description(services,
        "Nothing is running yet. Switch on the services to connect; saved links stay while off.");
    auto add_service = [&](const char* service, const char* entry_title,
                           const std::string& url, bool enabled,
                           GtkSwitch** out_sw, AdwEntryRow** out_entry) {
        AdwEntryRow* entry = ADW_ENTRY_ROW(adw_entry_row_new());
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(entry), entry_title);
        gtk_editable_set_text(GTK_EDITABLE(entry), url.c_str());
        GtkWidget* sw = gtk_switch_new();
        gtk_widget_set_valign(sw, GTK_ALIGN_CENTER);
        gtk_switch_set_active(GTK_SWITCH(sw), enabled);
        std::string tip = std::string("Connect ") + service;
        gtk_widget_set_tooltip_text(sw, tip.c_str());
        adw_entry_row_add_suffix(entry, sw);
        *out_sw = GTK_SWITCH(sw);
        g_object_set_data(G_OBJECT(entry), "setup-switch", sw);
        g_signal_connect(entry, "changed", G_CALLBACK(+[](GtkEditable* ed, gpointer) {
            const char* text = gtk_editable_get_text(ed);
            GtkSwitch* enable_sw = GTK_SWITCH(g_object_get_data(G_OBJECT(ed), "setup-switch"));
            if (enable_sw && text && *text)
                gtk_switch_set_active(enable_sw, TRUE);
        }), nullptr);
        adw_preferences_group_add(services, GTK_WIDGET(entry));
        *out_entry = entry;
    };
    add_service("youtube", "YouTube — youtube.com/@your_handle or /live link",
                cfg_str(kv, "youtube_url", ""),
                service_enabled_in_config(kv, "youtube"), &ui->yt_sw, &ui->yt_entry);
    add_service("twitch", "Twitch — twitch.tv/your_username or /live link",
                cfg_str(kv, "twitch_url", ""),
                service_enabled_in_config(kv, "twitch"), &ui->tw_sw, &ui->tw_entry);
    add_service("kick", "Kick — kick.com/your_slug",
                cfg_str(kv, "kick_url", ""),
                service_enabled_in_config(kv, "kick"), &ui->kk_sw, &ui->kk_entry);
    adw_preferences_page_add(page, services);

    AdwPreferencesGroup* overlays = ADW_PREFERENCES_GROUP(make_group("Overlays"));
    adw_preferences_group_set_description(overlays,
        "Choose what runs. The header switch starts only these overlays; change them any time in Surfaces.");
    adw_preferences_group_add(overlays, GTK_WIDGET(make_switch_row(
        "Chat overlay", "Unified YouTube, Twitch and Kick chat on stream", sel.chat, &ui->chat_sw)));
    adw_preferences_group_add(overlays, GTK_WIDGET(make_switch_row(
        "Alerts overlay", "Animated Super Chats, subs, gifts, raids, bits and announcements",
        sel.alerts, &ui->alerts_sw)));
    adw_preferences_group_add(overlays, GTK_WIDGET(make_switch_row(
        "Statistics overlay", "Per-platform counters, goals and stream sessions",
        sel.stats, &ui->stats_sw)));
    adw_preferences_group_add(overlays, GTK_WIDGET(make_switch_row(
        "Widgets", "Counter, timer, text, media, goal and ticker widgets from the Widgets page",
        sel.widgets, &ui->widgets_sw)));
    adw_preferences_page_add(page, overlays);

    GtkWidget* actions = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_margin_top(actions, 6);
    gtk_widget_set_margin_bottom(actions, 12);
    gtk_widget_set_margin_start(actions, 12);
    gtk_widget_set_margin_end(actions, 12);
    GtkWidget* spacer = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_hexpand(spacer, TRUE);
    GtkWidget* save_btn = make_content_button(
        ui->first_run ? "Save without starting" : "Save & stop overlays",
        "document-save-symbolic");
    GtkWidget* start_btn = make_content_button(
        ui->first_run ? "Start selected overlays" : "Save & restart selected",
        "media-playback-start-symbolic", "suggested-action");
    g_signal_connect(save_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer data) {
        finish_setup_dialog(static_cast<SetupDialogUi*>(data), false);
    }), ui);
    g_signal_connect(start_btn, "clicked", G_CALLBACK(+[](GtkButton*, gpointer data) {
        finish_setup_dialog(static_cast<SetupDialogUi*>(data), true);
    }), ui);
    gtk_box_append(GTK_BOX(actions), spacer);
    gtk_box_append(GTK_BOX(actions), save_btn);
    gtk_box_append(GTK_BOX(actions), start_btn);

    GtkWidget* root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_hexpand(GTK_WIDGET(page), TRUE);
    gtk_widget_set_vexpand(GTK_WIDGET(page), TRUE);
    gtk_box_append(GTK_BOX(root), GTK_WIDGET(page));
    gtk_box_append(GTK_BOX(root), actions);
    adw_dialog_set_child(dialog, root);
    adw_dialog_set_default_widget(dialog, start_btn);
    g_object_set_data_full(G_OBJECT(dialog), "setup-ui", ui, g_free);
    g_setup_dialog = dialog;
    g_signal_connect(dialog, "closed", G_CALLBACK(+[](AdwDialog*, gpointer) {
        g_setup_dialog = nullptr;
    }), nullptr);
    adw_dialog_present(dialog, GTK_WIDGET(g_main_window));
}

void build_main_window(GApplication* app)
{
    clean_legacy_config_keys();
    auto kv = read_config();
    double chat_font_v = std::clamp(cfg_num(kv, "font_size", 13.0), 8.0, 64.0);
    double chat_scale_v = std::clamp(cfg_num(kv, "scale", 1.0), 0.5, 3.0);
    double chat_opacity_v = std::clamp(cfg_num(kv, "background_opacity", 0.0), 0.0, 1.0);
    double alerts_font_v = std::clamp(cfg_num(kv, "alerts_font_size", chat_font_v), 8.0, 64.0);
    double alerts_scale_v = std::clamp(cfg_num(kv, "alerts_scale", chat_scale_v), 0.5, 3.0);
    double alerts_opacity_v = std::clamp(cfg_num(kv, "alerts_background_opacity", 0.0), 0.0, 1.0);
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
    double stats_opacity_v = std::clamp(cfg_num(kv, "stats_background_opacity", 0.36), 0.0, 1.0);

    AdwApplicationWindow* win = ADW_APPLICATION_WINDOW(adw_application_window_new(GTK_APPLICATION(app)));
    gtk_window_set_default_size(GTK_WINDOW(win), 1120, 800);
    gtk_window_set_title(GTK_WINDOW(win), "Live Chat Studio");

    AdwToolbarView* toolbar = ADW_TOOLBAR_VIEW(adw_toolbar_view_new());
    AdwHeaderBar* header = ADW_HEADER_BAR(adw_header_bar_new());
    AdwWindowTitle* title_widget =
        ADW_WINDOW_TITLE(adw_window_title_new("Live Chat Studio", "Overlays stopped"));
    g_header_subtitle = GTK_WIDGET(title_widget);
    adw_header_bar_set_title_widget(header, GTK_WIDGET(title_widget));

    GtkWidget* all_sw = gtk_switch_new();
    gtk_widget_set_valign(all_sw, GTK_ALIGN_CENTER);
    gtk_widget_set_tooltip_text(all_sw,
        "Turn the whole overlay service on or off: chat, alerts, stats, widgets and shared broker");
    g_sw_all = GTK_SWITCH(all_sw);
    g_signal_connect(all_sw, "notify::active", G_CALLBACK(on_all_overlays_toggled), nullptr);
    adw_header_bar_pack_start(header, all_sw);

    GtkWidget* edit_both = make_content_button("Edit all", "document-edit-symbolic");
    gtk_widget_set_tooltip_text(edit_both, "Toggle placement/edit mode on all overlays and widgets");
    g_signal_connect(edit_both, "clicked", G_CALLBACK(on_edit_both), nullptr);
    adw_header_bar_pack_start(header, edit_both);

    GtkWidget* menu_btn = make_header_menu_button();
    adw_header_bar_pack_end(header, menu_btn);

    GtkWidget* apply_btn = make_content_button("Apply changes",
        "object-select-symbolic", "suggested-action");
    gtk_widget_set_tooltip_text(apply_btn,
        "Save config and apply styles live without reconnecting chat");
    g_signal_connect(apply_btn, "clicked", G_CALLBACK(on_apply), nullptr);
    g_apply_button = apply_btn;
    adw_header_bar_pack_end(header, apply_btn);
    adw_toolbar_view_add_top_bar(toolbar, GTK_WIDGET(header));

    // Sidebar + page stack.
    GtkWidget* root = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    GtkWidget* sidebar = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_add_css_class(sidebar, "studio-sidebar");
    gtk_widget_set_size_request(sidebar, 224, -1);

    GtkWidget* nav_list = gtk_list_box_new();
    gtk_widget_add_css_class(nav_list, "navigation-sidebar");
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(nav_list), GTK_SELECTION_SINGLE);
    g_nav_list = nav_list;
    add_nav_section(nav_list, "LIVE");
    add_nav_row(nav_list, "overview", "Overview", "view-grid-symbolic");
    add_nav_row(nav_list, "surfaces", "Surfaces", "video-display-symbolic");
    add_nav_row(nav_list, "channels", "Channels", "network-transmit-receive-symbolic");
    add_nav_section(nav_list, "CONFIGURE");
    add_nav_row(nav_list, "chat", "Chat style", "user-available-symbolic");
    add_nav_row(nav_list, "alerts", "Alerts", "preferences-system-notifications-symbolic");
    add_nav_row(nav_list, "stats", "Statistics", "power-profile-performance-symbolic");
    add_nav_row(nav_list, "widgets", "Widgets", "applications-graphics-symbolic");
    add_nav_section(nav_list, "DATA");
    add_nav_row(nav_list, "data", "History & files", "folder-saved-search-symbolic");

    GtkWidget* nav_scroll = gtk_scrolled_window_new();
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(nav_scroll),
                                   GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(nav_scroll, TRUE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(nav_scroll), nav_list);
    gtk_box_append(GTK_BOX(sidebar), nav_scroll);

    GtkWidget* sidebar_footer = gtk_label_new(version_text().c_str());
    gtk_widget_add_css_class(sidebar_footer, "caption");
    gtk_widget_add_css_class(sidebar_footer, "dim-label");
    gtk_label_set_xalign(GTK_LABEL(sidebar_footer), 0.0f);
    gtk_widget_set_margin_top(sidebar_footer, 8);
    gtk_widget_set_margin_bottom(sidebar_footer, 12);
    gtk_widget_set_margin_start(sidebar_footer, 16);
    gtk_widget_set_margin_end(sidebar_footer, 12);
    gtk_box_append(GTK_BOX(sidebar), sidebar_footer);
    gtk_box_append(GTK_BOX(root), sidebar);

    GtkWidget* stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(stack), GTK_STACK_TRANSITION_TYPE_NONE);
    gtk_widget_set_hexpand(stack, TRUE);
    gtk_widget_set_vexpand(stack, TRUE);
    g_page_stack = stack;
    gtk_box_append(GTK_BOX(root), stack);

    auto add_page = [&](const char* name, const char* title, const char* subtitle,
                        AdwPreferencesPage* prefs) {
        gtk_stack_add_named(GTK_STACK(stack), wrap_page(prefs, title, subtitle), name);
    };

    add_page("overview", "Control room",
             "Live status of your overlays, channels and recent chat.", build_overview_page());
    add_page("surfaces", "Surfaces",
             "Choose which overlays run, start or stop them, and manage placement and visibility.",
             build_surfaces_page());
    add_page("channels", "Channels",
             "Connect YouTube Live, Twitch and Kick, and choose the display output for overlays.",
             build_channels_page(kv));
    add_page("chat", "Chat style",
             "Tune the unified chat overlay for readability on stream.", build_chat_page());
    add_page("alerts", "Alerts",
             "Queue controls, alert filters, per-event media, sounds and speech.",
             build_alerts_page(kv, duration_v, yt_color, tw_color, kick_color));
    add_page("stats", "Statistics",
             "Per-platform counters, goals, counter scope and stream sessions.",
             build_stats_page(kv));
    add_page("widgets", "Widgets",
             "Build independent counter, timer, text, media, goal, ticker and embedded video overlays.",
             build_widgets_page());
    add_page("data", "History & files",
             "Browse chat and alert history, back up configuration and open local files.",
             build_data_page());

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

    // Link entry changes update channel descriptions and stats-group visibility.
    g_signal_connect(g_yt_entry, "changed", G_CALLBACK(+[](GtkEditable*, gpointer) {
        update_channels_ui();
        update_stats_platform_visibility();
    }), nullptr);
    g_signal_connect(g_tw_entry, "changed", G_CALLBACK(+[](GtkEditable*, gpointer) {
        update_channels_ui();
        update_stats_platform_visibility();
    }), nullptr);
    g_signal_connect(g_kick_entry, "changed", G_CALLBACK(+[](GtkEditable*, gpointer) {
        update_channels_ui();
        update_stats_platform_visibility();
    }), nullptr);
    auto on_service_switch = +[](GObject*, GParamSpec*, gpointer) {
        update_channels_ui();
        update_stats_platform_visibility();
    };
    g_signal_connect(g_yt_enabled, "notify::active", G_CALLBACK(on_service_switch), nullptr);
    g_signal_connect(g_tw_enabled, "notify::active", G_CALLBACK(on_service_switch), nullptr);
    g_signal_connect(g_kick_enabled, "notify::active", G_CALLBACK(on_service_switch), nullptr);
    update_channels_ui();
    update_stats_platform_visibility();
    connect_all_dirty_signals();

    g_signal_connect(nav_list, "row-selected", G_CALLBACK(+[](GtkListBox*, GtkListBoxRow* row, gpointer) {
        if (!row)
            return;
        const char* name = static_cast<const char*>(g_object_get_data(G_OBJECT(row), "page-name"));
        if (name && g_page_stack)
            gtk_stack_set_visible_child_name(GTK_STACK(g_page_stack), name);
    }), nullptr);

    adw_toolbar_view_set_content(toolbar, root);
    adw_application_window_set_content(win, GTK_WIDGET(toolbar));

    g_signal_connect(win, "close-request", G_CALLBACK(+[](GtkWindow* w, gpointer) -> gboolean {
        if (g_config_dirty) {
            if (g_close_dialog_open)
                return TRUE;
            g_close_dialog_open = true;
            AdwAlertDialog* dialog = ADW_ALERT_DIALOG(adw_alert_dialog_new(
                "Discard unsaved changes?",
                "The changes on the current page have not been applied yet. Closing Studio will lose them."));
            adw_alert_dialog_add_responses(dialog, "cancel", "Cancel", "discard", "Discard", nullptr);
            adw_alert_dialog_set_response_appearance(dialog, "discard", ADW_RESPONSE_DESTRUCTIVE);
            adw_alert_dialog_set_default_response(dialog, "cancel");
            adw_alert_dialog_set_close_response(dialog, "cancel");
            g_object_set_data(G_OBJECT(dialog), "studio-window", w);
            g_signal_connect(dialog, "response", G_CALLBACK(+[](AdwAlertDialog* d, const char* response, gpointer) {
                g_close_dialog_open = false;
                GtkWindow* target = GTK_WINDOW(g_object_get_data(G_OBJECT(d), "studio-window"));
                if (response && std::string(response) == "discard" && target) {
                    mark_config_dirty(false);
                    gtk_window_close(target);
                }
            }), nullptr);
            adw_dialog_present(ADW_DIALOG(dialog), GTK_WIDGET(w));
            return TRUE;
        }
        if (g_main_window == w)
            g_main_window = nullptr;
        g_status_label = nullptr;
        g_apply_button = nullptr;
        g_header_subtitle = nullptr;
        g_nav_list = nullptr;
        g_page_stack = nullptr;
        g_superchat_currency = nullptr;
        g_stats_yt_global_subs = nullptr;
        g_chat_state_label = nullptr;
        g_alerts_state_label = nullptr;
        g_stats_state_label = nullptr;
        g_broker_state_label = nullptr;
        g_ov_service_pill = nullptr;
        g_ov_detail_row = nullptr;
        g_ov_yt_row = nullptr;
        g_ov_tw_row = nullptr;
        g_ov_kk_row = nullptr;
        g_ov_yt_pill = nullptr;
        g_ov_tw_pill = nullptr;
        g_ov_kk_pill = nullptr;
        g_ov_recent_row = nullptr;
        g_sw_all = nullptr;
        g_sw_chat = nullptr;
        g_sw_alerts = nullptr;
        g_sw_stats = nullptr;
        g_sw_widgets = nullptr;
        g_widgets_state_label = nullptr;
        g_yt_enabled = nullptr;
        g_tw_enabled = nullptr;
        g_kick_enabled = nullptr;
        g_widget_placeholder = nullptr;
        g_widgets_group = nullptr;
        return FALSE;
    }), nullptr);

    g_main_window = GTK_WINDOW(win);
    gtk_window_present(GTK_WINDOW(win));
    show_page(g_initial_page.empty() ? "overview" : g_initial_page);
    gtk_widget_child_focus(stack, GTK_DIR_TAB_FORWARD);
    mark_config_dirty(false);
    refresh_states();
    if (g_auto_history >= 0) {
        extern void open_history_window(bool alerts);
        open_history_window(g_auto_history != 0);
        g_auto_history = -1;
    }
    if (needs_setup())
        open_setup_dialog();
    g_timeout_add_seconds(2, [](gpointer) -> gboolean {
        refresh_states();
        return G_SOURCE_CONTINUE;
    }, nullptr);
}
