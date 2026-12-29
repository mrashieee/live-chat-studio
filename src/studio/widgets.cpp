#include "studio.hpp"

static const char* const kGoalSources[] = {"subs", "gifts", "raids", "superchat", "likes", "comments", nullptr};
static const char* const kTickerSources[] = {"comments", "alerts", nullptr};
static const char* const kWidgetTypes[] = {"counter", "stopwatch", "text", "image", "countdown",
                                           "clock", "goal", "ticker", nullptr};

static std::string widget_type_label(const std::string& type)
{
    if (type == "counter") return "Counter";
    if (type == "stopwatch") return "Stopwatch";
    if (type == "text") return "Text";
    if (type == "image") return "Image";
    if (type == "countdown") return "Countdown";
    if (type == "clock") return "Clock";
    if (type == "goal") return "Goal";
    if (type == "ticker") return "Ticker";
    return type;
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
            std::string value = items[idx <= 1 ? idx : 0];
            ui->def.counter_source = value;
        } else {
            const char* const* items = kGoalSources;
            std::string value = items[idx <= 5 ? idx : 0];
            ui->def.counter_source = value;
        }
    }
    if (ui->goal_spin)
        ui->def.goal = gtk_spin_button_get_value(ui->goal_spin);
    if (ui->countdown_spin)
        ui->def.countdown_seconds = gtk_spin_button_get_value(ui->countdown_spin);
    if (ui->opacity_spin)
        ui->def.opacity = gtk_spin_button_get_value(ui->opacity_spin) / 100.0;
    if (ui->font_spin)
        ui->def.font_size = gtk_spin_button_get_value(ui->font_spin);
    if (ui->scale_spin)
        ui->def.scale = gtk_spin_button_get_value(ui->scale_spin);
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
    run_cmd({project_root() + "/bin/live-chat-widget", id, "reload-widget"}, &out);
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

static void on_widget_field_changed(GtkWidget*, gpointer data)
{
    auto* ui = static_cast<WidgetUi*>(data);
    if (!ui || ui->removed)
        return;
    update_widget_def(ui);
    update_title_align_sensitivity(ui);
    persist_widget_defs();
    reload_widget_process(ui->def.id);
    set_status("Updated widget " + ui->def.id);
    refresh_states();
}

static void connect_widget_signals(WidgetUi* ui)
{
    auto connect_entry = [&](GtkWidget* w) {
        if (w)
            g_signal_connect(w, "changed", G_CALLBACK(on_widget_field_changed), ui);
    };
    auto connect_switch = [&](GtkWidget* w) {
        if (w)
            g_signal_connect(w, "notify::active", G_CALLBACK(on_widget_field_changed), ui);
    };
    auto connect_spin = [&](GtkWidget* w) {
        if (w)
            g_signal_connect(w, "value-changed", G_CALLBACK(on_widget_field_changed), ui);
    };
    auto connect_dropdown = [&](GtkWidget* w) {
        if (w)
            g_signal_connect(w, "notify::selected", G_CALLBACK(on_widget_field_changed), ui);
    };
    connect_entry(GTK_WIDGET(ui->title_entry));
    connect_entry(GTK_WIDGET(ui->text_entry));
    connect_entry(GTK_WIDGET(ui->image_entry));
    connect_entry(GTK_WIDGET(ui->font_family_entry));
    connect_switch(GTK_WIDGET(ui->show_switch));
    connect_switch(GTK_WIDGET(ui->text_shadow_switch));
    if (ui->text_color_button)
        g_signal_connect(ui->text_color_button, "notify::rgba", G_CALLBACK(on_widget_field_changed), ui);
    connect_dropdown(GTK_WIDGET(ui->align_dropdown));
    connect_spin(GTK_WIDGET(ui->goal_spin));
    connect_spin(GTK_WIDGET(ui->countdown_spin));
    connect_spin(GTK_WIDGET(ui->opacity_spin));
    connect_spin(GTK_WIDGET(ui->font_spin));
    connect_spin(GTK_WIDGET(ui->scale_spin));
    connect_dropdown(GTK_WIDGET(ui->source_dropdown));
    connect_dropdown(GTK_WIDGET(ui->title_pos_dropdown));
    connect_dropdown(GTK_WIDGET(ui->title_align_dropdown));
}

static void on_widget_remove(WidgetUi* ui)
{
    std::string out;
    run_cmd({project_root() + "/bin/live-chat-widget", ui->def.id, "quit"}, &out);
    ui->removed = true;
    persist_widget_defs();
    cleanup_widget_files(ui->def.id);
    for (GtkWidget* row : ui->rows) {
        if (row)
            gtk_widget_set_visible(row, FALSE);
    }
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
    int rc = run_cmd({project_root() + "/bin/live-chat-widget", ui->def.id, action}, &out);
    if (rc == 0)
        set_status(std::string(ui->def.id) + ": " + action);
    else
        set_status_from_error("Widget action failed", out);
    refresh_states();
}

static GtkWidget* add_widget_button(AdwActionRow* row, WidgetUi* ui, const char* label,
                                    const char* action, bool suggested)
{
    GtkWidget* btn = gtk_button_new_with_label(label);
    if (suggested)
        gtk_widget_add_css_class(btn, "suggested-action");
    gtk_widget_set_valign(btn, GTK_ALIGN_CENTER);
    g_object_set_data_full(G_OBJECT(btn), "action", g_strdup(action), g_free);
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
    ui->rows.push_back(GTK_WIDGET(entry));
    if (g_widgets_group)
        adw_preferences_group_add(g_widgets_group, GTK_WIDGET(entry));
}

static GtkSpinButton* add_widget_spin(WidgetUi* ui, const char* title, const char* subtitle,
                                      double min, double max, double step, int digits,
                                      double value)
{
    GtkSpinButton* spin = nullptr;
    AdwActionRow* row = make_spin_row(title, subtitle, min, max, step, digits, &spin);
    gtk_spin_button_set_value(spin, value);
    ui->rows.push_back(GTK_WIDGET(row));
    if (g_widgets_group)
        adw_preferences_group_add(g_widgets_group, GTK_WIDGET(row));
    return spin;
}

void create_widget_ui(const WidgetDef& def)
{
    auto* ui = new WidgetUi;
    ui->def = def;
    std::string prefix = "Widget " + def.id;

    add_widget_entry(ui, (prefix + " - title").c_str(), def.title, &ui->title_entry);

    AdwActionRow* show_row = make_switch_row(
        ("Show title (" + def.id + ")").c_str(), "Turn this widget's title text on or off",
        def.show_title, &ui->show_switch);
    ui->rows.push_back(GTK_WIDGET(show_row));
    if (g_widgets_group)
        adw_preferences_group_add(g_widgets_group, GTK_WIDGET(show_row));

    const char* title_positions[] = {"Above text", "Below text", "Before text", "After text", nullptr};
    const char* title_aligns[] = {"Left", "Center", "Right", nullptr};
    AdwActionRow* pos_row = make_dropdown_row_options(
        ("Title position (" + def.id + ")").c_str(),
        "Above/below the value, or before/after it on the same row", title_positions,
        &ui->title_pos_dropdown);
    int pos_idx = def.title_pos == "below" ? 1 : def.title_pos == "before" ? 2
                  : def.title_pos == "after" ? 3 : 0;
    gtk_drop_down_set_selected(ui->title_pos_dropdown, pos_idx);
    ui->rows.push_back(GTK_WIDGET(pos_row));
    if (g_widgets_group)
        adw_preferences_group_add(g_widgets_group, GTK_WIDGET(pos_row));

    AdwActionRow* talign_row = make_dropdown_row_options(
        ("Title alignment (" + def.id + ")").c_str(),
        "Horizontal alignment for titles above or below the value", title_aligns,
        &ui->title_align_dropdown);
    int talign_idx = def.title_align == "center" ? 1 : def.title_align == "right" ? 2 : 0;
    gtk_drop_down_set_selected(ui->title_align_dropdown, talign_idx);
    ui->title_align_row = talign_row;
    ui->rows.push_back(GTK_WIDGET(talign_row));
    if (g_widgets_group)
        adw_preferences_group_add(g_widgets_group, GTK_WIDGET(talign_row));
    update_title_align_sensitivity(ui);

    if (def.type == "text") {
        add_widget_entry(ui, (prefix + " - text").c_str(), def.text, &ui->text_entry);
        add_widget_entry(ui, (prefix + " - font family").c_str(), def.font_family,
                         &ui->font_family_entry);
        const char* aligns[] = {"left", "center", "right", nullptr};
        AdwActionRow* align_row = make_dropdown_row_options(
            (prefix + " - text alignment").c_str(), "Horizontal text alignment", aligns,
            &ui->align_dropdown);
        gtk_drop_down_set_selected(ui->align_dropdown, index_of(aligns, def.text_align, 0));
        ui->rows.push_back(GTK_WIDGET(align_row));
        if (g_widgets_group)
            adw_preferences_group_add(g_widgets_group, GTK_WIDGET(align_row));
        GdkRGBA text_color{};
        if (!parse_hex_color(def.text_color, text_color))
            text_color = {0.96f, 0.96f, 0.98f, 1.0f};
        AdwActionRow* color_row = make_color_row(
            (prefix + " - text color").c_str(), "Text color (shadow is optional)",
            text_color, &ui->text_color_button);
        ui->rows.push_back(GTK_WIDGET(color_row));
        if (g_widgets_group)
            adw_preferences_group_add(g_widgets_group, GTK_WIDGET(color_row));
        AdwActionRow* shadow_row = make_switch_row(
            (prefix + " - text shadow").c_str(), "Draw a dark drop shadow/outline behind text",
            def.text_shadow, &ui->text_shadow_switch);
        ui->rows.push_back(GTK_WIDGET(shadow_row));
        if (g_widgets_group)
            adw_preferences_group_add(g_widgets_group, GTK_WIDGET(shadow_row));
    } else if (def.type == "image") {
        add_widget_entry(ui, (prefix + " - image/GIF path or URL").c_str(), def.image_path,
                         &ui->image_entry);
        attach_file_picker(ui->image_entry, "Choose image or GIF for widget", false);
    } else if (def.type == "goal") {
        AdwActionRow* source_row = ADW_ACTION_ROW(adw_action_row_new());
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(source_row), "Goal counter source");
        GtkWidget* dd = gtk_drop_down_new_from_strings(kGoalSources);
        gtk_drop_down_set_selected(GTK_DROP_DOWN(dd),
                                   index_of(kGoalSources, def.counter_source, 0));
        gtk_widget_set_valign(dd, GTK_ALIGN_CENTER);
        adw_action_row_add_suffix(source_row, dd);
        ui->source_dropdown = GTK_DROP_DOWN(dd);
        ui->rows.push_back(GTK_WIDGET(source_row));
        if (g_widgets_group)
            adw_preferences_group_add(g_widgets_group, GTK_WIDGET(source_row));
        ui->goal_spin = add_widget_spin(ui, (prefix + " - goal target").c_str(),
                                        "Counter value that fills the progress bar",
                                        1.0, 10000000.0, 1.0, 0, def.goal);
    } else if (def.type == "ticker") {
        AdwActionRow* source_row = ADW_ACTION_ROW(adw_action_row_new());
        adw_preferences_row_set_title(ADW_PREFERENCES_ROW(source_row), "Ticker history source");
        GtkWidget* dd = gtk_drop_down_new_from_strings(kTickerSources);
        gtk_drop_down_set_selected(GTK_DROP_DOWN(dd),
                                   index_of(kTickerSources, def.counter_source, 0));
        gtk_widget_set_valign(dd, GTK_ALIGN_CENTER);
        adw_action_row_add_suffix(source_row, dd);
        ui->source_dropdown = GTK_DROP_DOWN(dd);
        ui->rows.push_back(GTK_WIDGET(source_row));
        if (g_widgets_group)
            adw_preferences_group_add(g_widgets_group, GTK_WIDGET(source_row));
    } else if (def.type == "countdown") {
        ui->countdown_spin = add_widget_spin(ui, (prefix + " - countdown seconds").c_str(),
                                             "Duration in seconds; reset restores this value",
                                             1.0, 86400.0, 1.0, 0, def.countdown_seconds);
    }

    ui->opacity_spin = add_widget_spin(ui, (prefix + " - background opacity (%)").c_str(),
                                       "Per-widget feathered panel opacity", 5.0, 100.0, 5.0, 0,
                                       std::round(def.opacity * 100.0));
    ui->font_spin = add_widget_spin(ui, (prefix + " - font size").c_str(),
                                    "Widget text size before UI scale", 8.0, 64.0, 1.0, 0,
                                    def.font_size);
    ui->scale_spin = add_widget_spin(ui, (prefix + " - UI scale").c_str(),
                                     "Widget padding, controls and value scale", 0.5, 3.0, 0.05, 2,
                                     def.scale);

    AdwActionRow* action_row = ADW_ACTION_ROW(adw_action_row_new());
    std::string row_title = widget_type_label(def.type) + " " + def.id;
    adw_preferences_row_set_title(ADW_PREFERENCES_ROW(action_row), row_title.c_str());
    adw_action_row_set_subtitle(action_row, "Current: -");
    ui->action_row = action_row;
    if (def.type == "counter") {
        add_widget_button(action_row, ui, "+1", "increment", true);
        add_widget_button(action_row, ui, "-1", "decrement", false);
        add_widget_button(action_row, ui, "Reset", "reset", false);
    } else if (def.type == "stopwatch") {
        add_widget_button(action_row, ui, "Start / Pause", "toggle-stopwatch", true);
        add_widget_button(action_row, ui, "Reset", "reset-stopwatch", false);
    } else if (def.type == "countdown") {
        add_widget_button(action_row, ui, "Start / Pause", "toggle-countdown", true);
        add_widget_button(action_row, ui, "Reset", "reset-countdown", false);
    }
    add_widget_button(action_row, ui, "Edit", "toggle-edit", false);
    add_widget_button(action_row, ui, "Remove", "remove", false);
    ui->rows.push_back(GTK_WIDGET(action_row));
    if (g_widgets_group)
        adw_preferences_group_add(g_widgets_group, GTK_WIDGET(action_row));

    connect_widget_signals(ui);
    g_widget_uis.push_back(ui);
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
        def.opacity = 0.0;
    }
    if (type == "image") {
        // Images are drawn without a panel unless the widget is in edit mode;
        // keep opacity modest so edit mode remains readable.
        def.opacity = 0.25;
    }
    defs.push_back(def);
    if (!write_widgets(defs)) {
        set_status("Failed to write widgets.conf");
        return;
    }
    spawn_widget_process(id);
    create_widget_ui(def);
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
