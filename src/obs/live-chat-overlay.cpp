// Copyright (c) 2026 Muhammad Rashid K
// SPDX-License-Identifier: GPL-2.0-or-later
// Native OBS Studio source plugin for Live Chat Overlay.
#include <obs/obs-module.h>
#include <obs/graphics/graphics.h>

#include "obs_shm.h"

#ifndef _WIN32
#include <sys/stat.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>
#include <cerrno>
#endif

#include <chrono>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

OBS_DECLARE_MODULE()

struct LiveChatObsSource {
    obs_source_t* source = nullptr;
    std::mutex mutex;

    std::string mode = "chat";
    std::string widget_id = "counter-1";
#ifdef _WIN32
    std::wstring wpath;
    HANDLE mapping = nullptr;
#else
    std::string path;
    int fd = -1;
    dev_t dev = 0;
    ino_t ino = 0;
#endif
    void* map = nullptr;
    uint32_t last_seq = 0;

    uint32_t width = 400;
    uint32_t height = 200;
    std::vector<uint8_t> staging;
    bool frame_pending = false;
    bool needs_texture_reset = false;
    bool logged_waiting = false;

    gs_texture_t* texture = nullptr;
    uint32_t tex_width = 0;
    uint32_t tex_height = 0;

    std::chrono::steady_clock::time_point last_stat{};

    ~LiveChatObsSource()
    {
        if (texture) {
            obs_enter_graphics();
            gs_texture_destroy(texture);
            obs_leave_graphics();
            texture = nullptr;
        }
        close_mapping_locked();
    }

#ifdef _WIN32
    static std::wstring surface_path(const std::string& m, const std::string& wid)
    {
        std::string surface = m.empty() ? "chat" : m;
        if (surface == "widget")
            surface = "widget-" + (wid.empty() ? std::string("counter-1") : wid);
        return live_chat_obs_shm_name(surface);
    }
#else
    static std::string surface_path(const std::string& m, const std::string& wid)
    {
        std::string surface = m.empty() ? "chat" : m;
        if (surface == "widget")
            surface = "widget-" + (wid.empty() ? std::string("counter-1") : wid);
        return live_chat_obs_shm_path(surface);
    }
#endif

    void close_mapping_locked()
    {
#ifdef _WIN32
        if (map) {
            UnmapViewOfFile(map);
            map = nullptr;
        }
        if (mapping) {
            CloseHandle(mapping);
            mapping = nullptr;
        }
#else
        if (map) {
            munmap(map, live_chat_obs_shm_size());
            map = nullptr;
        }
        if (fd >= 0) {
            close(fd);
            fd = -1;
        }
        dev = 0;
        ino = 0;
#endif
        last_seq = 0;
        frame_pending = false;
        needs_texture_reset = true;
    }

    void update_settings_locked(obs_data_t* settings)
    {
        const char* mode_v = obs_data_get_string(settings, "mode");
        const char* wid_v = obs_data_get_string(settings, "widget_id");
        std::string new_mode = (mode_v && *mode_v) ? mode_v : "chat";
        std::string new_wid = (wid_v && *wid_v) ? wid_v : "counter-1";
#ifdef _WIN32
        std::wstring new_path = surface_path(new_mode, new_wid);
        bool changed = new_path != wpath;
#else
        std::string new_path = surface_path(new_mode, new_wid);
        bool changed = new_path != path;
#endif
        if (changed || new_mode != mode || new_wid != widget_id) {
#ifdef _WIN32
            wpath = new_path;
#else
            path = new_path;
#endif
            mode = new_mode;
            widget_id = new_wid;
            close_mapping_locked();
            staging.clear();
            logged_waiting = false;
            last_stat = {};
        }
    }

    void open_if_needed_locked()
    {
        auto now = std::chrono::steady_clock::now();
        if (last_stat.time_since_epoch().count() != 0 &&
            now - last_stat < std::chrono::milliseconds(300))
            return;
        last_stat = now;

#ifdef _WIN32
        if (map) {
            if (overlay_process_alive_locked())
                return;
            close_mapping_locked();
        }
        HANDLE h = OpenFileMappingW(FILE_MAP_READ, FALSE, wpath.c_str());
        if (!h) {
            if (!logged_waiting) {
                blog(LOG_INFO,
                     "[live-chat-overlay] waiting for overlay mirror %ls "
                     "(start the overlays in Live Chat Studio)",
                     wpath.c_str());
                logged_waiting = true;
            }
            return;
        }
        void* new_map = MapViewOfFile(h, FILE_MAP_READ, 0, 0, live_chat_obs_shm_size());
        if (!new_map) {
            CloseHandle(h);
            return;
        }
        auto* hdr = static_cast<const LiveChatObsShmHeader*>(new_map);
        if (hdr->magic != LIVE_CHAT_OBS_SHM_MAGIC || hdr->version != LIVE_CHAT_OBS_SHM_VERSION) {
            UnmapViewOfFile(new_map);
            CloseHandle(h);
            return;
        }
        mapping = h;
        map = new_map;
        last_seq = 0;
        logged_waiting = false;
        blog(LOG_INFO, "[live-chat-overlay] connected to %ls", wpath.c_str());
#else
        struct stat st {};
        if (::stat(path.c_str(), &st) != 0) {
            if (map || fd >= 0)
                close_mapping_locked();
            if (!logged_waiting) {
                blog(LOG_INFO,
                     "[live-chat-overlay] waiting for overlay mirror %s "
                     "(start the overlays in Live Chat Studio)",
                     path.c_str());
                logged_waiting = true;
            }
            return;
        }

        if (map && st.st_dev == dev && st.st_ino == ino)
            return;

        close_mapping_locked();
        int new_fd = ::open(path.c_str(), O_RDONLY | O_CLOEXEC);
        if (new_fd < 0)
            return;
        struct stat fst {};
        if (::fstat(new_fd, &fst) != 0 || fst.st_size < static_cast<off_t>(live_chat_obs_shm_size())) {
            ::close(new_fd);
            return;
        }
        void* new_map = mmap(nullptr, live_chat_obs_shm_size(), PROT_READ, MAP_SHARED, new_fd, 0);
        if (new_map == MAP_FAILED) {
            ::close(new_fd);
            return;
        }
        auto* hdr = static_cast<const LiveChatObsShmHeader*>(new_map);
        if (hdr->magic != LIVE_CHAT_OBS_SHM_MAGIC || hdr->version != LIVE_CHAT_OBS_SHM_VERSION) {
            munmap(new_map, live_chat_obs_shm_size());
            ::close(new_fd);
            return;
        }
        fd = new_fd;
        map = new_map;
        dev = fst.st_dev;
        ino = fst.st_ino;
        last_seq = 0;
        logged_waiting = false;
        blog(LOG_INFO, "[live-chat-overlay] connected to %s", path.c_str());
#endif
    }

    bool overlay_process_alive_locked()
    {
        if (!map)
            return false;
        auto* hdr = static_cast<const LiveChatObsShmHeader*>(map);
#ifdef _WIN32
        DWORD owner = static_cast<DWORD>(hdr->reserved[0]);
        if (owner == 0)
            return true;
        HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, owner);
        if (!proc)
            return GetLastError() == ERROR_ACCESS_DENIED;
        DWORD code = 0;
        bool alive = GetExitCodeProcess(proc, &code) && code == STILL_ACTIVE;
        CloseHandle(proc);
        return alive;
#else
        pid_t owner = static_cast<pid_t>(hdr->reserved[0]);
        if (owner <= 0)
            return true;
        if (::kill(owner, 0) == 0)
            return true;
        return errno == EPERM;
#endif
    }

    void read_frame_locked()
    {
        if (!map)
            return;
        if (!overlay_process_alive_locked()) {
            // Unlink stale files only if we are sure the owner is gone.
            close_mapping_locked();
            return;
        }
        auto* hdr = static_cast<const LiveChatObsShmHeader*>(map);
        uint32_t s1 = __atomic_load_n(&hdr->seq, __ATOMIC_ACQUIRE);
        if (s1 == 0 || (s1 & 1u) || s1 == last_seq)
            return;
        uint32_t w = __atomic_load_n(&hdr->width, __ATOMIC_RELAXED);
        uint32_t h = __atomic_load_n(&hdr->height, __ATOMIC_RELAXED);
        uint32_t stride = __atomic_load_n(&hdr->stride, __ATOMIC_RELAXED);
        if (w == 0 || h == 0 || w > LIVE_CHAT_OBS_MAX_DIM || h > LIVE_CHAT_OBS_MAX_DIM)
            return;
        if (stride != w * 4u)
            return;
        size_t bytes = static_cast<size_t>(w) * h * 4u;
        if (staging.size() < bytes)
            staging.resize(bytes);
        const auto* src = reinterpret_cast<const uint8_t*>(hdr + 1);
        std::memcpy(staging.data(), src, bytes);
        uint32_t s2 = __atomic_load_n(&hdr->seq, __ATOMIC_ACQUIRE);
        if (s2 != s1)
            return;
        last_seq = s1;
        width = w;
        height = h;
        frame_pending = true;
    }
};

static const char* source_get_name(void*)
{
    return "Live Chat Overlay";
}

static void* source_create(obs_data_t* settings, obs_source_t* source)
{
    auto* data = new LiveChatObsSource();
    data->source = source;
    {
        std::lock_guard<std::mutex> lock(data->mutex);
        data->update_settings_locked(settings);
    }
    return data;
}

static void source_destroy(void* priv)
{
    delete static_cast<LiveChatObsSource*>(priv);
}

static uint32_t source_get_width(void* priv)
{
    auto* data = static_cast<LiveChatObsSource*>(priv);
    std::lock_guard<std::mutex> lock(data->mutex);
    return data->width;
}

static uint32_t source_get_height(void* priv)
{
    auto* data = static_cast<LiveChatObsSource*>(priv);
    std::lock_guard<std::mutex> lock(data->mutex);
    return data->height;
}

static void source_update(void* priv, obs_data_t* settings)
{
    auto* data = static_cast<LiveChatObsSource*>(priv);
    std::lock_guard<std::mutex> lock(data->mutex);
    data->update_settings_locked(settings);
}

static void source_video_tick(void* priv, float)
{
    auto* data = static_cast<LiveChatObsSource*>(priv);
    std::lock_guard<std::mutex> lock(data->mutex);
    data->open_if_needed_locked();
    data->read_frame_locked();
}

static void source_video_render(void* priv, gs_effect_t* effect)
{
    auto* data = static_cast<LiveChatObsSource*>(priv);
    std::lock_guard<std::mutex> lock(data->mutex);

    if (data->needs_texture_reset) {
        if (data->texture) {
            gs_texture_destroy(data->texture);
            data->texture = nullptr;
        }
        data->tex_width = 0;
        data->tex_height = 0;
        data->needs_texture_reset = false;
    }

    if (data->frame_pending && data->width > 0 && data->height > 0 && !data->staging.empty()) {
        bool recreate = !data->texture || data->tex_width != data->width ||
                        data->tex_height != data->height;
        if (recreate) {
            if (data->texture) {
                gs_texture_destroy(data->texture);
                data->texture = nullptr;
            }
            data->texture = gs_texture_create(data->width, data->height, GS_BGRA, 1, nullptr, GS_DYNAMIC);
            data->tex_width = data->width;
            data->tex_height = data->height;
            if (!data->texture)
                blog(LOG_ERROR, "[live-chat-overlay] failed to create %ux%u texture",
                     data->width, data->height);
        }
        if (data->texture) {
            gs_texture_set_image(data->texture, data->staging.data(), data->width * 4u, false);
        }
        data->frame_pending = false;
    }

    if (data->texture && effect) {
        gs_effect_set_texture(gs_effect_get_param_by_name(effect, "image"), data->texture);
        gs_draw_sprite(data->texture, 0, data->tex_width, data->tex_height);
    }
}

static void source_get_defaults(obs_data_t* settings)
{
    obs_data_set_default_string(settings, "mode", "chat");
    obs_data_set_default_string(settings, "widget_id", "counter-1");
}

static obs_properties_t* source_get_properties(void*)
{
    obs_properties_t* props = obs_properties_create();
    obs_properties_add_text(props, "info",
        "Renders one Live Chat Overlay surface inside OBS without screen capture. "
        "Keep the overlay service running from Live Chat Studio; Hide/Show only "
        "hides a surface from the desktop and OBS keeps receiving it. Add one "
        "source per surface you want in the scene.",
        OBS_TEXT_INFO);

    obs_property_t* list = obs_properties_add_list(props, "mode", "Overlay",
        OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_STRING);
    obs_property_list_add_string(list, "Chat overlay", "chat");
    obs_property_list_add_string(list, "Alerts overlay", "alerts");
    obs_property_list_add_string(list, "Statistics overlay", "stats");
    obs_property_list_add_string(list, "Widget (Overlay Maker)", "widget");
    obs_property_list_add_string(list, "Media overlay (legacy)", "media");

    obs_property_t* wid = obs_properties_add_text(props, "widget_id",
        "Widget ID (used when Overlay is Widget)", OBS_TEXT_DEFAULT);
    obs_property_set_long_description(wid,
        "Widget ID from widgets.conf, for example counter-1. Open Widgets in "
        "Live Chat Studio to see configured widget IDs.");
    return props;
}

#ifdef HAVE_OBS_SOURCE_ICONS
static const char* source_get_icon(void*)
{
    static std::string path;
    if (path.empty()) {
        char* file = obs_module_file("icon.png");
        if (file) {
            path = file;
            bfree(file);
        }
    }
    return path.empty() ? nullptr : path.c_str();
}
#endif

static struct obs_source_info source_info = {};

bool obs_module_load(void)
{
    source_info.id = "live-chat-overlay-obs-source";
    source_info.type = OBS_SOURCE_TYPE_INPUT;
    source_info.output_flags = OBS_SOURCE_VIDEO;
    source_info.get_name = source_get_name;
    source_info.create = source_create;
    source_info.destroy = source_destroy;
    source_info.get_width = source_get_width;
    source_info.get_height = source_get_height;
    source_info.get_defaults2 = [](void*, obs_data_t* s) { source_get_defaults(s); };
    source_info.get_properties2 = [](void* data, void*) { return source_get_properties(data); };
    source_info.update = source_update;
    source_info.video_tick = source_video_tick;
    source_info.video_render = source_video_render;
#ifdef HAVE_OBS_SOURCE_ICONS
    source_info.icon_type = OBS_ICON_TYPE_CUSTOM;
    source_info.get_dark_icon = source_get_icon;
    source_info.get_light_icon = source_get_icon;
#endif
    obs_register_source(&source_info);
    blog(LOG_INFO, "[live-chat-overlay] OBS source plugin loaded");
    return true;
}

MODULE_EXPORT const char* obs_module_name(void)
{
    return "Live Chat Overlay";
}

MODULE_EXPORT const char* obs_module_description(void)
{
    return "Native Live Chat Overlay source for OBS Studio";
}
