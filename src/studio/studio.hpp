// Copyright (c) 2026 Muhammad Rashid K
#pragma once

#include <adwaita.h>
#include <gtk/gtk.h>
#ifndef _WIN32
#include <unistd.h>
#endif

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <ctime>
#include <deque>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace fs = std::filesystem;

struct WidgetDef {
    std::string id;
    std::string type = "counter";
    std::string title = "Counter";
    bool show_title = true;
    std::string title_pos = "above";
    std::string title_align = "left";
    std::string text;
    std::string image_path;
    std::string counter_source = "subs";
    std::string counter_platform = "all";
    std::string stat_source = "manual";
    std::string font_family = "Sans";
    std::string text_align = "left";
    std::string text_color = "#f5f5fa";
    bool text_shadow = true;
    double goal = 10.0;
    double opacity = 0.36;
    double corner_radius = 12.0;
    double font_size = 13.0;
    double scale = 1.0;
    double countdown_seconds = 300.0;
    std::string pip_source;
    double pip_opacity = 0.85;
    std::string pip_fit = "contain";
    bool pip_loop = true;
    std::string output_name;
    std::string layer = "overlay";
    bool privacy = false;
};

struct WidgetUi {
    WidgetDef def;
    bool removed = false;
    AdwEntryRow* title_entry = nullptr;
    GtkSwitch* show_switch = nullptr;
    AdwEntryRow* text_entry = nullptr;
    AdwEntryRow* image_entry = nullptr;
    GtkDropDown* source_dropdown = nullptr;
    GtkDropDown* platform_dropdown = nullptr;
    AdwEntryRow* font_family_entry = nullptr;
    GtkDropDown* align_dropdown = nullptr;
    GtkDropDown* title_pos_dropdown = nullptr;
    GtkDropDown* title_align_dropdown = nullptr;
    AdwActionRow* title_align_row = nullptr;
    AdwEntryRow* pip_entry = nullptr;
    GtkDropDown* pip_fit_dropdown = nullptr;
    GtkSpinButton* pip_opacity_spin = nullptr;
    GtkSwitch* pip_loop_switch = nullptr;
    GtkDropDown* output_dropdown = nullptr;
    GtkDropDown* layer_dropdown = nullptr;
    GtkSwitch* privacy_switch = nullptr;
    GtkColorDialogButton* text_color_button = nullptr;
    GtkSwitch* text_shadow_switch = nullptr;
    GtkSpinButton* goal_spin = nullptr;
    GtkSpinButton* countdown_spin = nullptr;
    GtkSpinButton* opacity_spin = nullptr;
    GtkSpinButton* corner_spin = nullptr;
    GtkSpinButton* font_spin = nullptr;
    GtkSpinButton* scale_spin = nullptr;
    AdwActionRow* action_row = nullptr;
    AdwExpanderRow* expander = nullptr;
    GtkWidget* value_label = nullptr;
    std::vector<GtkWidget*> rows;
};

inline GtkWindow* g_main_window = nullptr;
inline int g_auto_history = -1;
inline std::string g_initial_page = "overview";
inline GtkWidget* g_status_label = nullptr;
inline GtkWidget* g_apply_button = nullptr;
inline GtkWidget* g_header_subtitle = nullptr;
inline GtkWidget* g_nav_list = nullptr;
inline GtkWidget* g_page_stack = nullptr;
inline GtkWidget* g_chat_state_label = nullptr;
inline GtkWidget* g_alerts_state_label = nullptr;
inline GtkWidget* g_stats_state_label = nullptr;
inline GtkWidget* g_broker_state_label = nullptr;
inline GtkWidget* g_ov_service_pill = nullptr;
inline AdwActionRow* g_ov_detail_row = nullptr;
inline AdwActionRow* g_ov_yt_row = nullptr;
inline AdwActionRow* g_ov_tw_row = nullptr;
inline AdwActionRow* g_ov_kk_row = nullptr;
inline GtkWidget* g_ov_yt_pill = nullptr;
inline GtkWidget* g_ov_tw_pill = nullptr;
inline GtkWidget* g_ov_kk_pill = nullptr;
inline AdwActionRow* g_ov_recent_row = nullptr;
inline AdwPreferencesGroup* g_yt_group = nullptr;
inline AdwPreferencesGroup* g_tw_group = nullptr;
inline AdwPreferencesGroup* g_kk_group = nullptr;
inline GtkWidget* g_widget_placeholder = nullptr;
inline GtkSwitch* g_sw_all = nullptr;
inline GtkSwitch* g_sw_chat = nullptr;
inline GtkSwitch* g_sw_alerts = nullptr;
inline GtkSwitch* g_sw_stats = nullptr;
inline GtkSwitch* g_sw_widgets = nullptr;
inline GtkWidget* g_widgets_state_label = nullptr;
inline bool g_updating_process_switches = false;
inline bool g_updating_from_config = false;
inline bool g_config_dirty = false;
inline bool g_close_dialog_open = false;
inline std::map<GtkSwitch*, gint64> g_switch_busy_until;

inline AdwEntryRow* g_yt_entry = nullptr;
inline AdwEntryRow* g_tw_entry = nullptr;
inline AdwEntryRow* g_kick_entry = nullptr;
inline GtkSwitch* g_yt_enabled = nullptr;
inline GtkSwitch* g_tw_enabled = nullptr;
inline GtkSwitch* g_kick_enabled = nullptr;
inline GtkDropDown* g_output_dropdown = nullptr;
inline std::vector<std::string> g_output_names;
inline GtkSpinButton* g_chat_font = nullptr;
inline GtkSpinButton* g_chat_scale = nullptr;
inline GtkSpinButton* g_chat_opacity = nullptr;
inline GtkSpinButton* g_alerts_font = nullptr;
inline GtkSpinButton* g_alerts_scale = nullptr;
inline GtkSpinButton* g_alerts_opacity = nullptr;
inline GtkSpinButton* g_alerts_duration = nullptr;
inline GtkColorDialogButton* g_yt_color = nullptr;
inline GtkColorDialogButton* g_tw_color = nullptr;
inline GtkColorDialogButton* g_kick_color = nullptr;
inline GtkSwitch* g_show_superchat = nullptr;
inline GtkSwitch* g_show_memberships = nullptr;
inline GtkSwitch* g_show_subs = nullptr;
inline GtkSwitch* g_show_gifts = nullptr;
inline GtkSwitch* g_show_raids = nullptr;
inline GtkSwitch* g_show_bits = nullptr;
inline GtkSwitch* g_show_announcements = nullptr;

// Alert presentation: images, sound and TTS.
inline AdwEntryRow* g_alert_image_superchat = nullptr;
inline AdwEntryRow* g_alert_image_sub = nullptr;
inline AdwEntryRow* g_alert_image_gift = nullptr;
inline AdwEntryRow* g_alert_image_raid = nullptr;
inline AdwEntryRow* g_alert_image_bits = nullptr;
inline GtkSwitch* g_alert_sound_enabled = nullptr;
inline AdwEntryRow* g_alert_sound_file = nullptr;
inline AdwEntryRow* g_alert_sound_superchat = nullptr;
inline AdwEntryRow* g_alert_sound_sub = nullptr;
inline AdwEntryRow* g_alert_sound_gift = nullptr;
inline AdwEntryRow* g_alert_sound_raid = nullptr;
inline AdwEntryRow* g_alert_sound_bits = nullptr;
inline GtkSwitch* g_alert_tts_enabled = nullptr;
inline AdwEntryRow* g_alert_tts_template = nullptr;
inline GtkDropDown* g_alert_test_kind = nullptr;

// Media overlay.
inline AdwEntryRow* g_media_path_entry = nullptr;
inline AdwEntryRow* g_media_text_entry = nullptr;
inline GtkDropDown* g_media_fit = nullptr;
inline GtkDropDown* g_media_text_pos = nullptr;
inline GtkSpinButton* g_media_opacity = nullptr;
inline GtkSpinButton* g_media_radius = nullptr;
inline GtkSpinButton* g_media_text_size = nullptr;
inline GtkColorDialogButton* g_media_text_color = nullptr;

// Per-platform statistics controls.
struct StatMetricUi {
    std::string metric;
    std::string goal_key;
    GtkSwitch* show = nullptr;
    GtkSpinButton* goal = nullptr;
    AdwActionRow* row = nullptr;
};
inline std::map<std::string, std::vector<StatMetricUi>> g_stat_metric_uis;
inline AdwPreferencesGroup* g_stat_group_yt = nullptr;
inline AdwPreferencesGroup* g_stat_group_tw = nullptr;
inline AdwPreferencesGroup* g_stat_group_kk = nullptr;

// Statistics.
inline GtkSpinButton* g_stats_font = nullptr;
inline GtkSpinButton* g_stats_scale = nullptr;
inline GtkSpinButton* g_stats_opacity = nullptr;
inline GtkDropDown* g_stats_scope = nullptr;
inline AdwEntryRow* g_superchat_currency = nullptr;
inline GtkSwitch* g_stats_yt_global_subs = nullptr;
inline GtkSwitch* g_stats_show_comments = nullptr;
inline GtkSwitch* g_stats_show_subs = nullptr;
inline GtkSwitch* g_stats_show_gifts = nullptr;
inline GtkSwitch* g_stats_show_raids = nullptr;
inline GtkSwitch* g_stats_show_superchat = nullptr;
inline GtkSwitch* g_stats_show_likes = nullptr;
inline GtkSpinButton* g_stats_likes_goal = nullptr;
inline GtkSpinButton* g_stats_comments_goal = nullptr;
inline GtkSpinButton* g_stats_sub_goal = nullptr;
inline GtkSpinButton* g_stats_gift_goal = nullptr;
inline GtkSpinButton* g_stats_raid_goal = nullptr;
inline GtkSpinButton* g_stats_superchat_goal = nullptr;

// Overlay maker.
inline std::vector<WidgetUi*> g_widget_uis;
inline AdwPreferencesGroup* g_widgets_group = nullptr;
inline GtkDropDown* g_new_widget_type = nullptr;

// ---------------------------------------------------------------------------
// config.cpp
// ---------------------------------------------------------------------------
std::string project_root();
// Path to a bundled tool (live-chat-overlay, live-chat-alerts, ...), with the
// platform-appropriate directory and .exe suffix.
std::string tool_path(const std::string& name);
// Command vector for a bundled tool, adding the mode flags on Windows where
// every launcher is handled by live-chat-overlay.exe.
std::vector<std::string> tool_args(const std::string& name,
                                   std::vector<std::string> extra = {});
fs::path config_path();
fs::path widgets_file_path();
fs::path history_state_dir();
fs::path history_file_path(bool alerts);
std::string trim_copy(const std::string& s);
std::vector<WidgetDef> read_widgets();
bool write_widgets(const std::vector<WidgetDef>& defs);
std::map<std::string, std::string> read_config();
bool write_config_values(const std::map<std::string, std::string>& updates);
bool config_file_exists();
bool needs_setup();
struct OverlaySelection {
    bool chat = false;
    bool alerts = false;
    bool stats = false;
    bool widgets = false;
};
OverlaySelection read_overlay_selection();
OverlaySelection read_overlay_selection(const std::map<std::string, std::string>& kv);
bool save_overlay_selection(const OverlaySelection& sel);
bool any_overlay_selected(const OverlaySelection& sel);
bool service_enabled_in_config(const std::map<std::string, std::string>& kv,
                               const std::string& service);
bool clean_legacy_config_keys();
std::string cfg_str(const std::map<std::string, std::string>& kv,
                    const std::string& key, const std::string& fallback);
double cfg_num(const std::map<std::string, std::string>& kv,
               const std::string& key, double fallback);
bool cfg_bool(const std::map<std::string, std::string>& kv,
              const std::string& key, bool fallback);
bool parse_hex_color(const std::string& text, GdkRGBA& out);
std::string rgba_to_hex(const GdkRGBA* c);
std::string fmt_num(double v, int digits = 2);
int run_cmd(const std::vector<std::string>& args, std::string* output = nullptr);
void spawn_overlay(const std::string& wrapper);
void spawn_widget_process(const std::string& id);
void start_all_overlays();
void stop_all_overlays();
std::string overlay_cli(const std::string& args);
void set_status(const std::string& text);
void set_status_from_error(const std::string& prefix, const std::string& output);
void mark_config_dirty(bool dirty);
void show_page(const std::string& name);
std::string format_sw_value(double sec);
bool process_running(const std::string& list, int kind);
void refresh_states();
std::vector<std::string> fetch_output_names();
void cleanup_widget_files(const std::string& id);

// ---------------------------------------------------------------------------
// ui_helpers.cpp
// ---------------------------------------------------------------------------
AdwActionRow* make_spin_row(const char* title, const char* subtitle,
                            double min, double max, double step,
                            int digits, GtkSpinButton** out_spin);
AdwActionRow* make_switch_row(const char* title, const char* subtitle,
                              bool active, GtkSwitch** out_sw);
AdwActionRow* make_counter_row(const char* title, bool active, double goal,
                               GtkSwitch** out_sw, GtkSpinButton** out_goal);
AdwActionRow* make_dropdown_row_options(const char* title, const char* subtitle,
                                        const char* const* items, GtkDropDown** out_dd);
AdwActionRow* make_dropdown_row(const char* title, const char* subtitle,
                                GtkDropDown** out_dd);
AdwActionRow* make_color_row(const char* title, const char* subtitle,
                             const GdkRGBA& initial, GtkColorDialogButton** out_btn);
AdwActionRow* make_entry_row(const char* title, const char* subtitle,
                             const std::string& value, AdwEntryRow** out_entry);
void add_action_button(AdwActionRow* row, const char* label, const char* cli_arg,
                       bool suggested, const char* ok_status);
GtkWidget* make_content_button(const char* label, const char* icon_name,
                               const char* css_class = nullptr);
void set_content_button_label(GtkWidget* button, const char* label);
void register_state_button(GtkWidget* button, const std::string& key,
                           const std::string& field, bool invert = false);
void refresh_state_buttons();
std::string pretty_overlay_name(const std::string& wrapper);
void add_process_switch(AdwActionRow* row, const char* wrapper, GtkSwitch** out_switch);
void add_widgets_process_switch(AdwActionRow* row, GtkSwitch** out_switch);
void add_button_to_row(AdwActionRow* row, GtkWidget* button);
GtkWidget* make_group(const char* title);
void attach_file_picker(AdwEntryRow* entry, const char* title, bool folder);
GtkWidget* make_status_pill(const char* text);
void set_status_pill(GtkWidget* pill, const char* text, bool on);
void set_row_subtitle(GtkWidget* row, const std::string& subtitle);

// ---------------------------------------------------------------------------
// history.cpp
// ---------------------------------------------------------------------------
void add_history_button(AdwActionRow* row, bool alerts);
void open_history_window(bool alerts);
std::vector<std::string> recent_history_lines(bool alerts, size_t count);

// ---------------------------------------------------------------------------
// widgets.cpp
// ---------------------------------------------------------------------------
void update_widget_def(WidgetUi* ui);
void persist_widget_defs();
void create_widget_ui(const WidgetDef& def);
void add_new_widget(const std::string& type);
void on_add_widget(GtkButton*, gpointer);
void on_widget_button(GtkButton* button, gpointer data);

// ---------------------------------------------------------------------------
// window.cpp
// ---------------------------------------------------------------------------
void on_apply(GtkButton*, gpointer);
void on_edit_both(GtkButton*, gpointer);
void build_main_window(GApplication* app);
void open_about_window();
void open_setup_dialog();
