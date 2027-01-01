// Copyright (c) 2026 Muhammad Rashid K
#pragma once

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <io.h>
#include <process.h>
#include <sys/stat.h>
#include <sys/types.h>
#else
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <wayland-client.h>
#include <wlr-layer-shell-unstable-v1-client-protocol.h>
#include <wlr-screencopy-unstable-v1-client-protocol.h>
#include <relative-pointer-unstable-v1-client-protocol.h>
#include <linux/input-event-codes.h>
#include <poll.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#endif
#include <fcntl.h>
#include <signal.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#include <cairo.h>
#include <pango/pangocairo.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <cstdlib>
#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <functional>
#include <deque>
#include <unordered_map>
#include <cstdint>
#include <climits>
#include <fstream>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// ---------------------------------------------------------------------------
// Shared runtime state. The overlay is one process per surface; all modules
// below operate on this state through the declarations in this header.
// ---------------------------------------------------------------------------

inline volatile sig_atomic_t g_running = 1;

struct Geometry {
    int x = 1200;
    int y = 80;
    int w = 420;
    int h = 560;
};

enum class ResizeCorner { TopLeft, TopRight, BottomLeft, BottomRight };
inline ResizeCorner drag_resize_corner = ResizeCorner::BottomRight;

struct OverlayConfig {
    double font_size = 13.0;
    double scale = 1.0;
    double background_opacity = 0.0;
};

struct ChatMessage {
    std::string platform; // yt | tw | kk | info
    std::string kind;     // chat | superchat | sub | bits | system
    std::string author;
    std::string text;
    std::string badge;
};

struct AlertEvent {
    ChatMessage msg;
    std::chrono::steady_clock::time_point expires_at;
};

struct PlatformStatsConfig {
    bool show_subs = true;
    bool show_gifts = true;
    bool show_raids = true;
    bool show_superchat = true;
    bool show_likes = true;
    bool show_views = true;
    bool show_comments = true;
    double sub_goal = 0.0;
    double gift_goal = 0.0;
    double raid_goal = 0.0;
    double superchat_goal = 0.0;
    double likes_goal = 0.0;
    double views_goal = 0.0;
    double comments_goal = 0.0;
};

struct StreamCounters {
    long long comments = 0;
    long long subs = 0;
    long long global_subs = 0;
    long long gifts = 0;
    long long raids = 0;
    long long likes = 0;
    long long views = 0;
    long long superchat_count = 0;
    double superchat_total = 0.0;
    std::string superchat_currency = "$";
};

#ifndef _WIN32
struct OutputInfo {
    wl_output* output = nullptr;
    std::string name;
    int width = 0;
    int height = 0;
    int scale = 1;
    uint32_t global_name = 0;
    bool has_mode = false;
};

struct Buffer {
    wl_buffer* wl = nullptr;
    void* data = nullptr;
    size_t size = 0;
};
#endif

enum class DragMode { None, Move, Resize };

inline Geometry geom;
inline bool alerts_mode = false;
inline bool stats_mode = false;
inline bool media_mode = false;
inline bool widget_mode = false;
inline std::string widget_id;
inline double alert_duration_seconds = 8.0;

inline OverlayConfig overlay_cfg;
inline double chat_font_size = 13.0;
inline double chat_scale = 1.0;
inline double chat_background_opacity = 0.0;

// Alerts-specific style and filter settings.
inline double alerts_font_size = 13.0;
inline double alerts_scale = 1.0;
inline double alerts_background_opacity = 0.0;
inline double alert_youtube_r = 1.0, alert_youtube_g = 0.82, alert_youtube_b = 0.36;
inline double alert_twitch_r = 0.80, alert_twitch_g = 0.62, alert_twitch_b = 1.0;
inline double alert_kick_r = 0.33, alert_kick_g = 0.99, alert_kick_b = 0.10;
inline bool alert_show_superchat = true;
inline bool alert_show_memberships = true;
inline bool alert_show_subs = true;
inline bool alert_show_gifts = true;
inline bool alert_show_raids = true;
inline bool alert_show_bits = true;
inline bool alert_show_announcements = true;
inline double alert_duration_config = 8.0;
inline std::string alert_image_superchat;
inline std::string alert_image_sub;
inline std::string alert_image_gift;
inline std::string alert_image_raid;
inline std::string alert_image_bits;
inline bool alert_sound_enabled = false;
inline std::string alert_sound_file;
inline std::string alert_sound_superchat;
inline std::string alert_sound_sub;
inline std::string alert_sound_gift;
inline std::string alert_sound_raid;
inline std::string alert_sound_bits;
inline bool alert_tts_enabled = false;
inline std::string alert_tts_template = "{platform} {badge} {author}: {text}";

// Statistics overlay settings.
inline double stats_font_size = 13.0;
inline double stats_scale = 1.0;
inline double stats_background_opacity = 0.36;
inline bool stats_show_comments = true;
inline bool stats_show_subs = true;
inline bool stats_show_gifts = true;
inline bool stats_show_raids = true;
inline bool stats_show_superchat = true;
inline bool stats_show_likes = true;
inline bool stats_show_views = true;
inline double stats_comments_goal = 0.0;
inline double stats_sub_goal = 0.0;
inline double stats_gift_goal = 0.0;
inline double stats_raid_goal = 0.0;
inline double stats_superchat_goal = 0.0;
inline double stats_likes_goal = 0.0;
inline double stats_views_goal = 0.0;
inline PlatformStatsConfig platform_stats_cfg[3]; // 0=YouTube, 1=Twitch, 2=Kick
inline std::string stats_counter_scope = "all"; // all | session | both
inline bool stats_yt_global_subs = false;
inline std::string superchat_currency_config; // empty = auto-detect from badges
std::string superchat_display_currency(const std::string& detected);

// Media overlay settings.
inline std::string media_spec;
inline std::string media_fit = "contain";
inline double media_opacity = 1.0;
inline double media_radius = 0.0;
inline std::string media_text;
inline double media_text_size = 28.0;
inline double media_text_r = 1.0, media_text_g = 1.0, media_text_b = 1.0;
inline std::string media_text_pos = "bottom";
inline std::string output_name_config;

// Stream session state (session-scoped counters and archive).
inline StreamCounters counters;
inline StreamCounters session_counters;
inline StreamCounters platform_counters[3];        // 0=YouTube, 1=Twitch, 2=Kick
inline StreamCounters session_platform_counters[3];
inline std::string youtube_url;
inline std::string twitch_url;
inline std::string kick_url;
inline bool youtube_enabled = false;
inline bool twitch_enabled = false;
inline bool kick_enabled = false;
inline bool counters_loaded = false;
inline bool session_loaded = false;
inline bool session_active = false;
inline bool counters_dirty = false;
inline long long counters_chat_since_save = 0;
inline bool stats_session_dirty = false;

// Standalone widget overlay definition and state.
inline std::string widget_type = "counter";
inline std::string widget_title;
inline bool widget_show_title = true;
inline std::string widget_text;
inline std::string widget_image_path;
inline std::string widget_counter_source = "subs";
inline std::string widget_counter_platform = "all";
inline std::string widget_stat_source = "manual";
inline double widget_goal = 10.0;
inline double widget_opacity = 0.36;
inline double widget_corner_radius = 12.0;
inline double widget_font_size = 13.0;
inline double widget_scale = 1.0;
inline std::string widget_font_family = "Sans";
inline std::string widget_text_align = "left";
inline double widget_text_r = 0.96, widget_text_g = 0.96, widget_text_b = 0.98;
inline bool widget_text_shadow = true;
inline std::string widget_title_pos = "above";   // above|below|before|after
inline std::string widget_title_align = "left";  // left|center|right
inline double widget_countdown_seconds = 300.0;
inline long long widget_count = 0;
inline double widget_sw_elapsed = 0.0;
inline bool widget_sw_running = false;
inline bool widget_state_loaded = false;
inline std::chrono::steady_clock::time_point widget_sw_started{};
inline std::chrono::steady_clock::time_point widget_sw_last_save{};
inline double widget_countdown_remaining = 300.0;
inline bool widget_countdown_running = false;
inline std::chrono::steady_clock::time_point widget_countdown_started{};
inline std::chrono::steady_clock::time_point widget_countdown_last_save{};
inline std::vector<std::string> widget_ticker_lines;
inline std::chrono::steady_clock::time_point widget_ticker_last_read{};
inline std::vector<std::string> widget_ticker_source_lines;
inline std::chrono::steady_clock::time_point widget_clock_last{};

// Embedded video, per-widget privacy and layer selection.
inline std::string widget_pip_source;
inline double widget_pip_opacity = 0.85;
inline std::string widget_pip_fit = "contain";
inline bool widget_pip_loop = true;
inline bool widget_pip_paused = false;
inline std::string widget_layer = "overlay";
inline bool widget_privacy = false;
inline std::string widget_output_name;

inline std::string effective_output_name()
{
    if (widget_mode && !widget_output_name.empty())
        return widget_output_name;
    return output_name_config;
}

// Media/image animation state.
inline GdkPixbufAnimation* media_anim = nullptr;
inline GdkPixbufAnimationIter* media_iter = nullptr;
inline bool media_loaded = false;
inline bool media_is_static = true;
inline std::chrono::steady_clock::time_point media_deadline{};
inline cairo_surface_t* media_surface = nullptr;
inline GdkPixbuf* media_surface_pixbuf = nullptr;
inline GTimeVal media_anim_time{};
inline std::string media_loaded_path;

inline std::deque<ChatMessage> chat_messages;
inline std::deque<AlertEvent> alert_events;
inline bool alert_feedback_played = false;
inline std::chrono::steady_clock::time_point current_alert_started{};
inline constexpr size_t kChatMessagesMax = 1000;
inline constexpr size_t kAlertQueueMax = 24;

// Shared backend broker connection.
inline std::intptr_t broker_fd = -1;
inline std::string broker_buffer;
inline bool broker_spawn_attempted = false;
inline bool x11_backend = false;
#ifdef _WIN32
inline bool win32_backend = false;
#endif

#ifndef _WIN32
// Wayland state.
inline wl_display* display = nullptr;
inline wl_registry* registry = nullptr;
inline wl_compositor* compositor = nullptr;
inline wl_shm* shm = nullptr;
inline zwlr_screencopy_manager_v1* screencopy_manager = nullptr;
inline zwp_relative_pointer_manager_v1* relative_pointer_manager = nullptr;
inline zwp_relative_pointer_v1* relative_pointer = nullptr;
inline bool pointer_has_relative = false;
inline wl_seat* seat = nullptr;
inline wl_pointer* pointer = nullptr;
inline wl_output* output = nullptr;
inline zwlr_layer_shell_v1* layer_shell = nullptr;
inline zwlr_layer_surface_v1* layer_surface = nullptr;
inline wl_surface* surface = nullptr;
inline std::vector<std::unique_ptr<OutputInfo>> outputs;
#endif
inline int output_w = 1920;
inline int output_h = 1080;
inline int output_scale = 1;
inline bool configured = false;
inline bool interactive = false;
inline bool hidden = false;
inline bool hidden_committed = false;
inline bool edit_toggled = false;
inline bool render_requested = false;
inline std::chrono::steady_clock::time_point last_render_time{};
inline constexpr auto kFrameInterval = std::chrono::milliseconds(12);
inline std::intptr_t listen_fd = -1;
inline int pointer_x = 0;
inline int pointer_y = 0;
inline double scroll_offset = 0.0;
inline DragMode drag = DragMode::None;
inline Geometry drag_start_geom;
inline double drag_start_px = 0.0;
inline double drag_start_py = 0.0;
inline double drag_accum_dx = 0.0;
inline double drag_accum_dy = 0.0;

// Alert image animation cache.
struct AlertImage {
    GdkPixbufAnimation* anim = nullptr;
    GdkPixbufAnimationIter* iter = nullptr;
    GTimeVal time{};
    bool loaded = false;
    bool animated = false;
    int delay_ms = 0;
    std::chrono::steady_clock::time_point deadline{};
    cairo_surface_t* surface = nullptr;
    GdkPixbuf* surface_pixbuf = nullptr;
    int width = 0;
    int height = 0;
    std::string resolved;
};
inline std::unordered_map<std::string, AlertImage> alert_image_cache;

// ---------------------------------------------------------------------------
// config.cpp
// ---------------------------------------------------------------------------
const char* mode_tag();
std::string geometry_filename();
int min_geom_w();
int min_geom_h();
fs::path home_dir();
fs::path config_dir();
fs::path config_file();
fs::path widgets_file();
fs::path state_dir();
fs::path cache_dir();
fs::path counters_file();
fs::path session_file();
fs::path sessions_archive_file();
fs::path widget_state_file();
void write_overlay_state_file();
std::vector<std::string> list_widget_ids();
bool load_geometry();
void save_geometry();
void reset_geometry();
void apply_geometry_defaults();
ResizeCorner detect_resize_corner(const Geometry& start, double local_x, double local_y);
void compute_resize_geometry(const Geometry& start, ResizeCorner corner, double dx, double dy,
                             double aspect, Geometry& out);
void apply_geometry_to_backend();
void apply_widget_aspect_ratio(double aspect);
void ensure_config_exists();
bool parse_bool_value(const std::string& value, bool fallback);
bool parse_hex_color_value(const std::string& value, double& r, double& g, double& b);
void load_overlay_config();
void set_config_value(const std::string& key, const std::string& value);
double get_config_value_double(const std::string& key, double fallback);
void apply_style_from_config();
std::string trim_copy(const std::string& input);
std::string fmt_num_plain(double v);
std::string read_text_file(const fs::path& path);
fs::path project_root();

struct ButtonRect {
    double x = 0.0;
    double y = 0.0;
    double w = 0.0;
    double h = 0.0;
};
int close_button_size();
int close_button_margin();
double button_gap();
ButtonRect close_button_rect();
ButtonRect opacity_plus_rect();
ButtonRect opacity_minus_rect();
bool point_in_rect(int x, int y, const ButtonRect& r);
void adjust_background_opacity(double delta);

// ---------------------------------------------------------------------------
// widgets.cpp
// ---------------------------------------------------------------------------
void load_widget_config();
void set_widget_field(const std::string& field, const std::string& value);
void load_widget_state();
void save_widget_state();
void apply_widget_style();
double widget_stopwatch_total();
double widget_countdown_total();
void widget_start_stopwatch();
void widget_toggle_stopwatch();
void widget_reset_stopwatch();
void widget_toggle_countdown();
void widget_reset_countdown();
void widget_increment();
void widget_decrement();
void widget_reset_counter();
void widget_set_opacity(double value);
void widget_set_corner_radius(double value);
void widget_advance_timers();
void render_widget_content(cairo_t* cr, int pad, int top, int content_w, int bottom,
                           int font_size, double scale);
int widget_timeout_ms();
bool widget_has_primary_controls();
ButtonRect widget_btn1_rect();
ButtonRect widget_btn2_rect();
void widget_refresh_content_caches(bool force = false);

// ---------------------------------------------------------------------------
// storage.cpp (counters, session, history, base64 helpers)
// ---------------------------------------------------------------------------
std::string base64_encode(const std::string& input);
std::string base64_decode(const std::string& input);
bool load_counters();
void save_counters();
void save_session();
void load_session();
void archive_session();
void start_session();
void end_session();
void reset_session_counters();
void reset_all_counters();
void update_counter_set(StreamCounters& c, const ChatMessage& msg);
void update_counters(const ChatMessage& msg);

// ---------------------------------------------------------------------------
// broker.cpp
// ---------------------------------------------------------------------------
std::string runtime_socket_path(const std::string& name);
std::string socket_path_for_kind(int kind);
std::string socket_path_for_widget(const std::string& id);
std::string socket_path();
int send_ipc_to(const std::string& path, const char* command, bool quiet);
int send_ipc_command(const char* command);
int send_to_all_overlays(const char* command, bool quiet_if_none = false);
bool setup_socket();
void handle_socket_event();
int ensure_broker_connected();
void handle_broker_data();
void broker_request_reload();
bool parse_chat_line(const std::string& line);
void inject_demo_alerts();
void handle_alert_command(const std::string& cmd);
void handle_widget_command(const std::string& cmd);
void handle_stats_command(const std::string& cmd);
void request_style_reload(bool include_media, bool include_widget);

// ---------------------------------------------------------------------------
// alerts.cpp
// ---------------------------------------------------------------------------
bool is_alert_event(const ChatMessage& msg);
void prune_expired_alerts();
int alert_timeout_ms();
bool alerts_need_animation_frame();
std::string alert_kind_for(const ChatMessage& msg);
void play_alert_feedback(const ChatMessage& msg);
void draw_alerts_content(cairo_t* cr, int pad, int top, int bottom, int content_w,
                         int font_size, double scale);
std::string format_stopwatch(double seconds);
AlertImage* get_alert_image(const std::string& spec);
bool advance_alert_images();
int alert_images_timeout_ms();
void clear_alert_images();

// ---------------------------------------------------------------------------
// stats.cpp
// ---------------------------------------------------------------------------
bool stats_any_visible();
int stats_min_height();
void draw_stats_content(cairo_t* cr, int pad, int top, int content_w, int bottom,
                        int font_size, double scale);
bool stats_need_animation_frame();

// ---------------------------------------------------------------------------
// emojis.cpp
// ---------------------------------------------------------------------------
void advance_emote_animations();
int emote_timeout_ms();
void clear_emote_cache();
struct MessageLayout {
    PangoLayout* layout = nullptr;
    int height = 0;
    int icon = 16;
    double tx = 0.0;
};
struct EmoteImage {
    cairo_surface_t* surface = nullptr;
    int width = 0;
    int height = 0;
    GdkPixbufAnimation* anim = nullptr;
    GdkPixbufAnimationIter* iter = nullptr;
    GTimeVal anim_time{};
    bool animated = false;
    int delay_ms = 0;
    std::chrono::steady_clock::time_point deadline{};
};
struct EmoteShapeData {
    EmoteImage* image = nullptr;
};
EmoteImage* load_emote_image(const std::string& id);
void emote_shape_renderer(cairo_t* cr, PangoAttrShape* attr, gboolean do_path, gpointer data);
gpointer emote_shape_data_copy(gconstpointer data);
void emote_shape_data_destroy(gpointer data);

// ---------------------------------------------------------------------------
// chat.cpp
// ---------------------------------------------------------------------------
MessageLayout build_message_layout(cairo_t* cr, const ChatMessage& msg, int x, int width,
                                   int font_size, double scale);
void draw_message_at(cairo_t* cr, int x, double y, int width, const ChatMessage& msg,
                     MessageLayout& ml, double scale);
void draw_chat_content(cairo_t* cr, int pad, int top, int bottom, int content_w,
                       int font_size, double scale);

// ---------------------------------------------------------------------------
// media.cpp
// ---------------------------------------------------------------------------
std::string expand_home_path(std::string p);
std::string resolve_media_spec(const std::string& spec);
std::string cached_media_path(const std::string& spec);
bool clear_media_cache();
cairo_surface_t* pixbuf_to_cairo_surface(GdkPixbuf* pb);
void free_media_state();
void load_media();
cairo_surface_t* current_media_surface();
int media_timeout_ms();
void advance_media_frame_if_due();
void draw_media_content(cairo_t* cr, int pad, int top, int bottom, int content_w,
                        int font_size, double scale);
bool media_has_content();

// ---------------------------------------------------------------------------
// Embedded video (video playback and media controls).
// ---------------------------------------------------------------------------
void pip_load_config();
void pip_shutdown();
void pip_tick();
void pip_draw_frame(cairo_t* cr, int x, int y, int w, int h, double opacity,
                    const std::string& fit);
int pip_timeout_ms();
bool pip_is_video();
double pip_video_aspect();
void pip_draw_media_controls(cairo_t* cr, int pad, double scale);
bool pip_pointer_press(double x, double y);
bool pip_pointer_motion(double x, double y);
bool pip_pointer_release();
bool pip_seek_dragging();
void widget_toggle_pip_pause();
void widget_toggle_pip_loop();
void widget_pip_reload();
void widget_toggle_privacy();
void widget_set_layer(const std::string& layer);
void apply_widget_layer();

// ---------------------------------------------------------------------------
// obs_mirror.cpp
// ---------------------------------------------------------------------------
bool setup_obs_mirror();
void publish_obs_mirror(const void* pixels, int width, int height, int stride);
void clear_obs_mirror(int width, int height);
void teardown_obs_mirror();

// ---------------------------------------------------------------------------
// render.cpp
// ---------------------------------------------------------------------------
void request_render();
void update_interactive();
void render();
void render_controls(cairo_t* cr, int pad, double scale);
void rounded_rect(cairo_t* cr, double x, double y, double w, double h, double r);
void draw_platform_icon(cairo_t* cr, double x, double y, double s, bool youtube);
void outline_pango_layout(cairo_t* cr, PangoLayout* layout, double width);
int draw_plain_text(cairo_t* cr, const std::string& text, int x, int y, int width,
                    const char* font, double r, double g, double b, double a,
                    bool bold = false);
void draw_plain_text_right(cairo_t* cr, const std::string& text, int x, int y,
                           int width, const char* font, double r, double g,
                           double b, double a, bool bold = false);

// ---------------------------------------------------------------------------
// x11.cpp
// ---------------------------------------------------------------------------
bool x11_backend_supported();
bool setup_x11();
void teardown_x11();
void run_event_loop_x11();
void x11_handle_events();
void x11_update_input_region();
void x11_apply_geometry();
void x11_present(const unsigned char* pixels, int width, int height, int stride, bool hidden);
int x11_fd();
#ifdef HAVE_X11
void x11_apply_widget_layer();
#endif

// ---------------------------------------------------------------------------
// broker.cpp helpers
// ---------------------------------------------------------------------------
void ipc_close_handle(std::intptr_t& fd);

// ---------------------------------------------------------------------------
// win32.cpp (Windows display backend)
// ---------------------------------------------------------------------------
#ifdef _WIN32
bool setup_win32();
void teardown_win32();
void run_event_loop_win32();
void win32_apply_geometry();
void win32_present(const unsigned char* pixels, int width, int height, int stride, bool hidden);
void win32_apply_widget_layer();
#endif

#ifndef _WIN32
// ---------------------------------------------------------------------------
// wayland.cpp
// ---------------------------------------------------------------------------
bool setup_wayland();
void teardown_wayland();
void run_event_loop();
void layer_configure(void*, zwlr_layer_surface_v1* layer, uint32_t serial,
                     uint32_t width, uint32_t height);
void layer_closed(void*, zwlr_layer_surface_v1*);
void wayland_apply_widget_layer();
#endif
