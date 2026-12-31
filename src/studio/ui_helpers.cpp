// Copyright (c) 2026 Muhammad Rashid K
#include "studio.hpp"

AdwActionRow* make_spin_row(const char* title, const char* subtitle,
                                   double min, double max, double step,
                                   int digits, GtkSpinButton** out_spin)
{
    AdwActionRow* row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(row), title);
    if (subtitle)
        adw_action_row_set_subtitle(row, subtitle);
    GtkWidget* spin = gtk_spin_button_new_with_range(min, max, step);
    gtk_spin_button_set_digits(GTK_SPIN_BUTTON(spin), digits);
    gtk_spin_button_set_numeric(GTK_SPIN_BUTTON(spin), TRUE);
    gtk_editable_set_width_chars(GTK_EDITABLE(spin), 7);
    gtk_widget_set_valign(spin, GTK_ALIGN_CENTER);
    adw_action_row_add_suffix(row, spin);
    *out_spin = GTK_SPIN_BUTTON(spin);
    return row;
}

AdwActionRow* make_switch_row(const char* title, const char* subtitle,
                                     bool active, GtkSwitch** out_sw)
{
    AdwActionRow* row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(row), title);
    if (subtitle)
        adw_action_row_set_subtitle(row, subtitle);
    GtkWidget* sw = gtk_switch_new();
    gtk_switch_set_active(GTK_SWITCH(sw), active);
    gtk_widget_set_valign(sw, GTK_ALIGN_CENTER);
    adw_action_row_add_suffix(row, sw);
    adw_action_row_set_activatable_widget(row, sw);
    *out_sw = GTK_SWITCH(sw);
    return row;
}

AdwActionRow* make_counter_row(const char* title, bool active, double goal,
                                      GtkSwitch** out_sw, GtkSpinButton** out_goal)
{
    AdwActionRow* row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(row), title);
    adw_action_row_set_subtitle(row, "Goal (0 = no goal)");
    GtkWidget* spin = gtk_spin_button_new_with_range(0.0, 10000000.0, 1.0);
    gtk_spin_button_set_digits(GTK_SPIN_BUTTON(spin), 0);
    gtk_spin_button_set_numeric(GTK_SPIN_BUTTON(spin), TRUE);
    gtk_editable_set_width_chars(GTK_EDITABLE(spin), 8);
    gtk_widget_set_valign(spin, GTK_ALIGN_CENTER);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin), goal);
    adw_action_row_add_suffix(row, spin);
    GtkWidget* sw = gtk_switch_new();
    gtk_switch_set_active(GTK_SWITCH(sw), active);
    gtk_widget_set_valign(sw, GTK_ALIGN_CENTER);
    adw_action_row_add_suffix(row, sw);
    adw_action_row_set_activatable_widget(row, sw);
    *out_sw = GTK_SWITCH(sw);
    *out_goal = GTK_SPIN_BUTTON(spin);
    return row;
}

AdwActionRow* make_dropdown_row_options(const char* title, const char* subtitle,
                                               const char* const* items, GtkDropDown** out_dd)
{
    AdwActionRow* row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(row), title);
    if (subtitle)
        adw_action_row_set_subtitle(row, subtitle);
    GtkWidget* dd = gtk_drop_down_new_from_strings(items);
    gtk_widget_set_valign(dd, GTK_ALIGN_CENTER);
    adw_action_row_add_suffix(row, dd);
    *out_dd = GTK_DROP_DOWN(dd);
    return row;
}

AdwActionRow* make_dropdown_row(const char* title, const char* subtitle,
                                       GtkDropDown** out_dd)
{
    const char* const items[] = {"contain", "cover", "stretch", nullptr};
    return make_dropdown_row_options(title, subtitle, items, out_dd);
}

AdwActionRow* make_color_row(const char* title, const char* subtitle,
                                    const GdkRGBA& initial, GtkColorDialogButton** out_btn)
{
    AdwActionRow* row = ADW_ACTION_ROW(adw_action_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(row), title);
    if (subtitle)
        adw_action_row_set_subtitle(row, subtitle);
    GtkColorDialog* dialog = gtk_color_dialog_new();
    gtk_color_dialog_set_title(dialog, title);
    gtk_color_dialog_set_with_alpha(dialog, FALSE);
    GtkWidget* btn = gtk_color_dialog_button_new(dialog);
    GtkColorDialogButton* color_btn = GTK_COLOR_DIALOG_BUTTON(btn);
    gtk_color_dialog_button_set_rgba(color_btn, &initial);
    gtk_widget_set_valign(btn, GTK_ALIGN_CENTER);
    adw_action_row_add_suffix(row, btn);
    *out_btn = color_btn;
    return row;
}

GtkWidget* make_content_button(const char* label, const char* icon_name,
                               const char* css_class)
{
    GtkWidget* btn = gtk_button_new();
    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    GtkWidget* lbl = nullptr;
    if (icon_name && *icon_name) {
        GtkWidget* img = gtk_image_new_from_icon_name(icon_name);
        gtk_widget_set_valign(img, GTK_ALIGN_CENTER);
        gtk_box_append(GTK_BOX(box), img);
    }
    if (label && *label) {
        lbl = gtk_label_new(label);
        gtk_box_append(GTK_BOX(box), lbl);
    }
    gtk_button_set_child(GTK_BUTTON(btn), box);
    if (lbl)
        g_object_set_data(G_OBJECT(btn), "content-label", lbl);
    if (css_class && *css_class)
        gtk_widget_add_css_class(btn, css_class);
    gtk_widget_set_valign(btn, GTK_ALIGN_CENTER);
    return btn;
}

void set_content_button_label(GtkWidget* button, const char* label)
{
    if (!button || !label)
        return;
    GtkWidget* lbl = static_cast<GtkWidget*>(g_object_get_data(G_OBJECT(button), "content-label"));
    if (lbl)
        gtk_label_set_text(GTK_LABEL(lbl), label);
    else
        gtk_button_set_label(GTK_BUTTON(button), label);
}

static std::string label_lower(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

static const char* action_icon_for(const char* label, const char* cli_arg)
{
    std::string l = label_lower(label ? label : "");
    std::string c = cli_arg ? cli_arg : "";
    if (c.find("toggle-visibility") != std::string::npos || c.find("visibility") != std::string::npos)
        return "view-conceal-symbolic";
    if (c.find("edit-on") != std::string::npos || c.find("toggle-edit") != std::string::npos ||
        c.find("edit-off") != std::string::npos)
        return c.find("edit-off") != std::string::npos ? "object-select-symbolic"
                                                       : "document-edit-symbolic";
    if (c.find("alert-test") != std::string::npos || l.find("test") != std::string::npos)
        return "media-playback-start-symbolic";
    if (c.find("alert-clear") != std::string::npos || l == "clear" || l == "remove")
        return "edit-delete-symbolic";
    if (c.find("alert-skip") != std::string::npos || l == "skip")
        return "media-skip-forward-symbolic";
    if (c.find("broker-reload") != std::string::npos || l.find("reload") != std::string::npos)
        return "view-refresh-symbolic";
    if (c.find("reset") != std::string::npos || l.find("reset") != std::string::npos)
        return "edit-undo-symbolic";
    if (c.find("session-start") != std::string::npos || l == "start")
        return "media-playback-start-symbolic";
    if (c.find("session-end") != std::string::npos || l.find("end") != std::string::npos)
        return "media-playback-stop-symbolic";
    if (l == "open")
        return "folder-open-symbolic";
    if (l == "chats")
        return "text-x-generic-symbolic";
    if (l == "alerts")
        return "preferences-system-notifications-symbolic";
    if (l.find("export") != std::string::npos)
        return "document-save-symbolic";
    if (l.find("import") != std::string::npos)
        return "document-open-symbolic";
    if (l == "about")
        return "help-about-symbolic";
    if (l.find("add") != std::string::npos)
        return "list-add-symbolic";
    if (l.find("copy") != std::string::npos)
        return "edit-copy-symbolic";
    if (l.find("hide") != std::string::npos || l.find("show") != std::string::npos)
        return "view-conceal-symbolic";
    if (l.find("edit") != std::string::npos)
        return "document-edit-symbolic";
    return nullptr;
}

void add_action_button(AdwActionRow* row, const char* label, const char* cli_arg,
                              bool suggested, const char* ok_status)
{
    std::string l = label ? label : "";
    std::string ll = l;
    std::transform(ll.begin(), ll.end(), ll.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    bool destructive = ll == "clear" || ll == "reset all" || ll == "remove" ||
                       ll == "end + archive";
    const char* css = suggested ? "suggested-action"
                      : destructive ? "destructive-action" : nullptr;
    GtkWidget* btn = make_content_button(label, action_icon_for(label, cli_arg), css);
    gtk_widget_set_valign(btn, GTK_ALIGN_CENTER);
    g_object_set_data_full(G_OBJECT(btn), "cli-arg", g_strdup(cli_arg), g_free);
    g_object_set_data_full(G_OBJECT(btn), "ok-status", g_strdup(ok_status), g_free);
    g_signal_connect(btn, "clicked", G_CALLBACK(+[](GtkButton* button, gpointer) {
        const char* cli = static_cast<const char*>(g_object_get_data(G_OBJECT(button), "cli-arg"));
        std::vector<std::string> args = {tool_path("live-chat-overlay")};
        std::string cli_s = cli ? cli : "";
        auto split_rest = [&](size_t offset) {
            std::string rest = trim_copy(cli_s.substr(offset));
            size_t pos = 0;
            while (pos < rest.size()) {
                size_t sp = rest.find(' ', pos);
                std::string token = rest.substr(
                    pos, sp == std::string::npos ? std::string::npos : sp - pos);
                if (!token.empty())
                    args.push_back(token);
                if (sp == std::string::npos)
                    break;
                pos = sp + 1;
                while (pos < rest.size() && rest[pos] == ' ')
                    ++pos;
            }
        };
        if (cli_s.rfind("--alerts ", 0) == 0) {
            args.push_back("--alerts");
            split_rest(9);
        } else if (cli_s.rfind("--stats ", 0) == 0) {
            args.push_back("--stats");
            split_rest(8);
        } else if (cli_s.rfind("--media ", 0) == 0) {
            args.push_back("--media");
            split_rest(8);
        } else {
            args.push_back(cli_s);
        }
        std::string out;
        int rc = run_cmd(args, &out);
        if (rc == 0)
            set_status(static_cast<const char*>(g_object_get_data(G_OBJECT(button), "ok-status")));
        else
            set_status_from_error("Failed", out);
        refresh_states();
    }), nullptr);
    adw_action_row_add_suffix(row, btn);
}

std::string pretty_overlay_name(const std::string& wrapper)
{
    if (wrapper == "live-chat-alerts")
        return "event alerts overlay";
    if (wrapper == "live-chat-stats")
        return "stats overlay";
    if (wrapper == "live-chat-media")
        return "media overlay";
    return "chat overlay";
}

static void save_wrapper_selection(const std::string& wrapper, bool enabled)
{
    auto sel = read_overlay_selection();
    if (wrapper == "live-chat-overlay")
        sel.chat = enabled;
    else if (wrapper == "live-chat-alerts")
        sel.alerts = enabled;
    else if (wrapper == "live-chat-stats")
        sel.stats = enabled;
    else if (wrapper == "live-chat-widget")
        sel.widgets = enabled;
    else
        return;
    if (!save_overlay_selection(sel))
        set_status("Failed to save overlay selection to config.conf");
}

void add_process_switch(AdwActionRow* row, const char* wrapper, GtkSwitch** out_switch)
{
    GtkWidget* sw = gtk_switch_new();
    gtk_widget_set_valign(sw, GTK_ALIGN_CENTER);
    g_object_set_data_full(G_OBJECT(sw), "wrapper", g_strdup(wrapper), g_free);
    g_signal_connect(sw, "notify::active", G_CALLBACK(+[](GObject* obj, GParamSpec*, gpointer) {
        if (g_updating_process_switches)
            return;
        GtkSwitch* toggle = GTK_SWITCH(obj);
        const char* name = static_cast<const char*>(g_object_get_data(obj, "wrapper"));
        std::string wrapper = name ? name : "live-chat-overlay";
        bool want = gtk_switch_get_active(toggle);
        save_wrapper_selection(wrapper, want);
        // Keep the switch in the requested state until the process actually
        // starts/stops, so the periodic refresh cannot flip it back mid-toggle.
        g_switch_busy_until[toggle] = g_get_monotonic_time() + 3500000;
        if (want) {
            spawn_overlay(wrapper);
            set_status("Starting " + pretty_overlay_name(wrapper) + "...");
        } else {
            std::string out;
            int rc = run_cmd(tool_args(wrapper, {"quit"}), &out);
            if (rc == 0)
                set_status("Stopped " + pretty_overlay_name(wrapper));
            else
                set_status_from_error("Stop failed", out);
        }
        g_timeout_add(1500, [](gpointer) -> gboolean {
            refresh_states();
            return G_SOURCE_REMOVE;
        }, nullptr);
        g_timeout_add(3600, [](gpointer) -> gboolean {
            refresh_states();
            return G_SOURCE_REMOVE;
        }, nullptr);
    }), nullptr);
    adw_action_row_add_suffix(row, sw);
    adw_action_row_set_activatable_widget(row, sw);
    if (out_switch)
        *out_switch = GTK_SWITCH(sw);
}

void add_widgets_process_switch(AdwActionRow* row, GtkSwitch** out_switch)
{
    GtkWidget* sw = gtk_switch_new();
    gtk_widget_set_valign(sw, GTK_ALIGN_CENTER);
    g_signal_connect(sw, "notify::active", G_CALLBACK(+[](GObject* obj, GParamSpec*, gpointer) {
        if (g_updating_process_switches)
            return;
        GtkSwitch* toggle = GTK_SWITCH(obj);
        bool want = gtk_switch_get_active(toggle);
        save_wrapper_selection("live-chat-widget", want);
        g_switch_busy_until[toggle] = g_get_monotonic_time() + 3500000;
        auto defs = read_widgets();
        if (want) {
            if (defs.empty()) {
                set_status("Widgets selected; add one on the Widgets page");
            } else {
                for (const auto& def : defs)
                    spawn_widget_process(def.id);
                set_status("Starting widgets...");
            }
        } else {
            for (const auto& def : defs) {
                std::string out;
                run_cmd(tool_args("live-chat-widget", {def.id, "quit"}), &out);
            }
            set_status("Stopped widgets");
        }
        g_timeout_add(1500, [](gpointer) -> gboolean {
            refresh_states();
            return G_SOURCE_REMOVE;
        }, nullptr);
        g_timeout_add(3600, [](gpointer) -> gboolean {
            refresh_states();
            return G_SOURCE_REMOVE;
        }, nullptr);
    }), nullptr);
    adw_action_row_add_suffix(row, sw);
    adw_action_row_set_activatable_widget(row, sw);
    if (out_switch)
        *out_switch = GTK_SWITCH(sw);
}

GtkWidget* make_group(const char* title)
{
    AdwPreferencesGroup* group = ADW_PREFERENCES_GROUP(adw_preferences_group_new());
    adw_preferences_group_set_title(group, title);
    return GTK_WIDGET(group);
}

GtkWidget* make_status_pill(const char* text)
{
    GtkWidget* pill = gtk_label_new(text ? text : "");
    gtk_widget_add_css_class(pill, "pill");
    gtk_widget_add_css_class(pill, "pill-off");
    gtk_widget_set_valign(pill, GTK_ALIGN_CENTER);
    gtk_widget_set_halign(pill, GTK_ALIGN_CENTER);
    return pill;
}

void set_status_pill(GtkWidget* pill, const char* text, bool on)
{
    if (!pill)
        return;
    gtk_label_set_text(GTK_LABEL(pill), text ? text : "");
    gtk_widget_remove_css_class(pill, on ? "pill-off" : "pill-on");
    gtk_widget_add_css_class(pill, on ? "pill-on" : "pill-off");
}

void set_row_subtitle(GtkWidget* row, const std::string& subtitle)
{
    if (row)
        adw_action_row_set_subtitle(ADW_ACTION_ROW(row), subtitle.c_str());
}

AdwActionRow* make_entry_row(const char* title, const char* subtitle,
                             const std::string& value, AdwEntryRow** out_entry)
{
    AdwEntryRow* entry = ADW_ENTRY_ROW(adw_entry_row_new());
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(entry), title);
    if (subtitle)
        adw_entry_row_set_show_apply_button(entry, FALSE);
    gtk_editable_set_text(GTK_EDITABLE(entry), value.c_str());
    if (out_entry)
        *out_entry = entry;
    return ADW_ACTION_ROW(entry);
}

void add_button_to_row(AdwActionRow* row, GtkWidget* button)
{
    gtk_widget_set_valign(button, GTK_ALIGN_CENTER);
    adw_action_row_add_suffix(row, button);
}

static void on_picker_done(GObject* source, GAsyncResult* result, gpointer data)
{
    AdwEntryRow* entry = ADW_ENTRY_ROW(data);
    GError* err = nullptr;
    GFile* file = nullptr;
    bool folder = GPOINTER_TO_INT(g_object_get_data(source, "pick-folder")) != 0;
    if (folder)
        file = gtk_file_dialog_select_folder_finish(GTK_FILE_DIALOG(source), result, &err);
    else
        file = gtk_file_dialog_open_finish(GTK_FILE_DIALOG(source), result, &err);
    if (file) {
        char* path = g_file_get_path(file);
        if (path) {
            gtk_editable_set_text(GTK_EDITABLE(entry), path);
            set_status(std::string("Selected ") + path);
            g_free(path);
        }
        g_object_unref(file);
    } else if (err) {
        if (!(err->domain == GTK_DIALOG_ERROR && err->code == GTK_DIALOG_ERROR_DISMISSED))
            set_status_from_error("File picker failed", err->message);
        g_error_free(err);
    }
    if (entry)
        g_object_unref(entry);
}

static void on_pick_clicked(GtkButton* button, gpointer data)
{
    AdwEntryRow* entry = ADW_ENTRY_ROW(data);
    const char* title = static_cast<const char*>(g_object_get_data(G_OBJECT(button), "pick-title"));
    bool folder = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(button), "pick-folder")) != 0;
    GtkFileDialog* dialog = gtk_file_dialog_new();
    gtk_file_dialog_set_title(dialog, title ? title : "Choose file");
    g_object_set_data(G_OBJECT(dialog), "pick-folder", GINT_TO_POINTER(folder ? 1 : 0));
    if (folder) {
        gtk_file_dialog_select_folder(dialog, g_main_window, nullptr, on_picker_done,
                                      g_object_ref(entry));
    } else {
        GtkFileFilter* filter = gtk_file_filter_new();
        gtk_file_filter_set_name(filter, "Images, GIFs and media");
        gtk_file_filter_add_mime_type(filter, "image/*");
        gtk_file_filter_add_mime_type(filter, "video/*");
        gtk_file_filter_add_mime_type(filter, "audio/*");
        GListStore* filters = g_list_store_new(GTK_TYPE_FILE_FILTER);
        g_list_store_append(filters, filter);
        gtk_file_dialog_set_filters(dialog, G_LIST_MODEL(filters));
        gtk_file_dialog_set_default_filter(dialog, filter);
        gtk_file_dialog_open(dialog, g_main_window, nullptr, on_picker_done,
                             g_object_ref(entry));
        g_object_unref(filters);
        g_object_unref(filter);
    }
    g_object_unref(dialog);
}

void attach_file_picker(AdwEntryRow* entry, const char* title, bool folder)
{
    if (!entry)
        return;
    GtkWidget* button = make_content_button(folder ? "Folder..." : "Browse...",
                                            "folder-open-symbolic");
    gtk_widget_set_valign(button, GTK_ALIGN_CENTER);
    g_object_set_data_full(G_OBJECT(button), "pick-title", g_strdup(title), g_free);
    g_object_set_data(G_OBJECT(button), "pick-folder", GINT_TO_POINTER(folder ? 1 : 0));
    g_signal_connect(button, "clicked", G_CALLBACK(on_pick_clicked), entry);
    adw_entry_row_add_suffix(entry, button);
}
