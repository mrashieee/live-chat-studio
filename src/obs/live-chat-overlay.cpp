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
    std::vector<uint8_t> offline_staging;
    uint32_t offline_width = 0;
    uint32_t offline_height = 0;
    bool frame_pending = false;
    bool needs_texture_reset = false;
    bool texture_is_offline = false;
    // True only after a valid live frame has been read recently. While false
    // the source renders an OFFLINE placeholder instead of nothing (and must
    // never disturb OBS).
    bool connected = false;
    bool logged_offline = false;
    bool logged_connected = false;
    std::chrono::steady_clock::time_point last_live_frame{};
    std::chrono::steady_clock::time_point last_texture_fail{};

    gs_texture_t* texture = nullptr;
    uint32_t tex_width = 0;
    uint32_t tex_height = 0;

    std::chrono::steady_clock::time_point last_stat{};

    ~LiveChatObsSource()
    {
        try {
            if (texture) {
                obs_enter_graphics();
                gs_texture_destroy(texture);
                obs_leave_graphics();
                texture = nullptr;
            }
        } catch (...) {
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
        connected = false;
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
            offline_staging.clear();
            offline_width = 0;
            offline_height = 0;
            texture_is_offline = false;
            connected = false;
            logged_offline = false;
            logged_connected = false;
            last_live_frame = {};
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
        if (!h)
            return;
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
#else
        struct stat st {};
        if (::stat(path.c_str(), &st) != 0) {
            if (map || fd >= 0)
                close_mapping_locked();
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

    // Transition helpers: log once per change so a missing overlay is a
    // calm "offline" state (placeholder in OBS), never an error path.
    void set_connected_locked(bool live)
    {
        if (live && !connected) {
            connected = true;
            logged_offline = false;
            if (!logged_connected) {
                logged_connected = true;
#ifdef _WIN32
                blog(LOG_INFO, "[live-chat-overlay] connected to %ls", wpath.c_str());
#else
                blog(LOG_INFO, "[live-chat-overlay] connected to %s", path.c_str());
#endif
            }
        } else if (!live) {
            connected = false;
            logged_connected = false;
            frame_pending = false;
            if (!logged_offline) {
                logged_offline = true;
#ifdef _WIN32
                blog(LOG_INFO,
                     "[live-chat-overlay] overlay offline (%ls not publishing); "
                     "showing OFFLINE placeholder",
                     wpath.c_str());
#else
                blog(LOG_INFO,
                     "[live-chat-overlay] overlay offline (%s not publishing); "
                     "showing OFFLINE placeholder",
                     path.c_str());
#endif
            }
        }
    }

    bool read_frame_locked()
    {
        if (!map) {
            set_connected_locked(false);
            return false;
        }
        if (!overlay_process_alive_locked()) {
            close_mapping_locked();
            set_connected_locked(false);
            return false;
        }
        auto* hdr = static_cast<const LiveChatObsShmHeader*>(map);
        if (hdr->magic != LIVE_CHAT_OBS_SHM_MAGIC || hdr->version != LIVE_CHAT_OBS_SHM_VERSION) {
            set_connected_locked(false);
            return false;
        }
        // Explicit clean-shutdown signal from the overlay process.
        uint32_t state = __atomic_load_n(&hdr->reserved[1], __ATOMIC_RELAXED);
        if (state == LIVE_CHAT_OBS_STATE_OFFLINE) {
            close_mapping_locked();
            set_connected_locked(false);
            return false;
        }
        uint32_t s1 = __atomic_load_n(&hdr->seq, __ATOMIC_ACQUIRE);
        if (s1 == 0) {
            // Mirror created but no complete frame yet: still offline.
            set_connected_locked(false);
            return false;
        }
        if (s1 & 1u) {
            // Writer is mid-frame; keep the current state and retry next tick
            // instead of flapping to OFFLINE.
            return connected;
        }
        if (s1 == last_seq) {
            // No new frame since last read, but the owner process is alive
            // (checked above) and has not signalled OFFLINE: stay connected.
            // Static widgets publish only on change, so frame advancement
            // must never be used as the liveness signal.
            return connected;
        }
        uint32_t w = __atomic_load_n(&hdr->width, __ATOMIC_RELAXED);
        uint32_t h = __atomic_load_n(&hdr->height, __ATOMIC_RELAXED);
        uint32_t stride = __atomic_load_n(&hdr->stride, __ATOMIC_RELAXED);
        if (w == 0 || h == 0 || w > LIVE_CHAT_OBS_MAX_DIM || h > LIVE_CHAT_OBS_MAX_DIM)
            return connected;
        if (stride != w * 4u)
            return connected;
        // Payload must fit inside the mapping we actually have.
        uint64_t bytes64 = static_cast<uint64_t>(w) * h * 4u;
        uint64_t capacity = static_cast<uint64_t>(live_chat_obs_shm_size()) -
                            sizeof(LiveChatObsShmHeader);
        if (bytes64 == 0 || bytes64 > capacity)
            return connected;
        size_t bytes = static_cast<size_t>(bytes64);
        try {
            if (staging.size() < bytes)
                staging.resize(bytes);
        } catch (...) {
            return connected;
        }
        const auto* src = reinterpret_cast<const uint8_t*>(hdr + 1);
        std::memcpy(staging.data(), src, bytes);
        uint32_t s2 = __atomic_load_n(&hdr->seq, __ATOMIC_ACQUIRE);
        if (s2 != s1)
            return connected; // torn read; a later tick will retry
        last_seq = s1;
        width = w;
        height = h;
        frame_pending = true;
        last_live_frame = std::chrono::steady_clock::now();
        set_connected_locked(true);
        return true;
    }

    // Tiny 5x7 bitmap font (only the glyphs the placeholder needs) so the
    // OFFLINE screen can be drawn into a CPU texture with no fontconfig or
    // graphics-font dependency inside OBS.
    static const uint32_t* glyph_for(char c)
    {
        static const uint32_t kA[7] = {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
        static const uint32_t kC[7] = {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E};
        static const uint32_t kD[7] = {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C};
        static const uint32_t kE[7] = {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F};
        static const uint32_t kF[7] = {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10};
        static const uint32_t kH[7] = {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
        static const uint32_t kI[7] = {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E};
        static const uint32_t kL[7] = {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F};
        static const uint32_t kN[7] = {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11};
        static const uint32_t kO[7] = {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E};
        static const uint32_t kR[7] = {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11};
        static const uint32_t kS[7] = {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E};
        static const uint32_t kT[7] = {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04};
        static const uint32_t kV[7] = {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04};
        static const uint32_t kY[7] = {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04};
        static const uint32_t kSpace[7] = {0, 0, 0, 0, 0, 0, 0};
        switch (c) {
        case 'A': return kA;
        case 'C': return kC;
        case 'D': return kD;
        case 'E': return kE;
        case 'F': return kF;
        case 'H': return kH;
        case 'I': return kI;
        case 'L': return kL;
        case 'N': return kN;
        case 'O': return kO;
        case 'R': return kR;
        case 'S': return kS;
        case 'T': return kT;
        case 'V': return kV;
        case 'Y': return kY;
        default: return kSpace;
        }
    }

    static void put_pixel(std::vector<uint8_t>&px, uint32_t w, uint32_t h,
                          int x, int y, uint8_t b, uint8_t g, uint8_t r, uint8_t a)
    {
        if (x < 0 || y < 0 || static_cast<uint32_t>(x) >= w ||
            static_cast<uint32_t>(y) >= h)
            return;
        size_t i = (static_cast<size_t>(y) * w + static_cast<uint32_t>(x)) * 4u;
        if (i + 3 >= px.size())
            return;
        px[i] = b;
        px[i + 1] = g;
        px[i + 2] = r;
        px[i + 3] = a;
    }

    static void draw_text(std::vector<uint8_t>&px, uint32_t w, uint32_t h,
                          const char* text, int cx, int y, int scale,
                          uint8_t b, uint8_t g, uint8_t r, uint8_t a)
    {
        if (!text || scale < 1)
            return;
        int len = 0;
        for (const char* p = text; *p; ++p)
            ++len;
        int tw = len * 6 * scale - scale;
        int x0 = cx - tw / 2;
        for (int i = 0; text[i]; ++i) {
            const uint32_t* gl = glyph_for(text[i]);
            for (int row = 0; row < 7; ++row) {
                for (int col = 0; col < 5; ++col) {
                    if (!(gl[row] & (1u << (4 - col))))
                        continue;
                    for (int dy = 0; dy < scale; ++dy)
                        for (int dx = 0; dx < scale; ++dx)
                            put_pixel(px, w, h, x0 + (i * 6 + col) * scale + dx,
                                      y + row * scale + dy, b, g, r, a);
                }
            }
        }
    }

    // Dark placeholder with OFFLINE / NOT CONNECTED text at the current
    // source size (BGRA bytes, matching GS_BGRA live frames).
    void build_offline_pixels_locked()
    {
        uint32_t w = width ? width : 400;
        uint32_t h = height ? height : 200;
        if (offline_width == w && offline_height == h && !offline_staging.empty())
            return;
        offline_staging.assign(static_cast<size_t>(w) * h * 4u, 0);
        for (uint32_t y = 0; y < h; ++y) {
            for (uint32_t x = 0; x < w; ++x)
                put_pixel(offline_staging, w, h, static_cast<int>(x), static_cast<int>(y),
                          0, 0, 0, 120); // B,G,R,A translucent black
        }
        int cx = static_cast<int>(w) / 2;
        auto fit_scale = [&](const char* t, int cap) {
            int len = 0;
            for (const char* p = t; *p; ++p)
                ++len;
            int units = len * 6 - 1;
            int margin = static_cast<int>(w) / 16;
            if (margin < 8)
                margin = 8;
            int s = units > 0 ? (static_cast<int>(w) - 2 * margin) / units : cap;
            if (s < 1)
                s = 1;
            if (s > cap)
                s = cap;
            return s;
        };
        int title_cap = static_cast<int>(h) / 30;
        if (title_cap < 2)
            title_cap = 2;
        int title_scale = fit_scale("OFFLINE", title_cap);
        int sub_cap = title_scale / 2;
        if (sub_cap < 1)
            sub_cap = 1;
        int sub_scale = fit_scale("LIVE CHAT OVERLAY", sub_cap);
        int title_h = 7 * title_scale;
        int sub_h = 7 * sub_scale;
        int gap = sub_scale * 3;
        int total = title_h + gap + sub_h + gap + sub_h;
        int y = (static_cast<int>(h) - total) / 2;
        if (y < 2)
            y = 2;
        draw_text(offline_staging, w, h, "OFFLINE", cx, y, title_scale, 245, 245, 245, 255);
        y += title_h + gap;
        draw_text(offline_staging, w, h, "LIVE CHAT OVERLAY", cx, y, sub_scale, 170, 170, 170, 255);
        y += sub_h + gap;
        draw_text(offline_staging, w, h, "NOT CONNECTED", cx, y, sub_scale, 160, 160, 160, 255);
        offline_width = w;
        offline_height = h;
    }
};

static const char* source_get_name(void*)
{
    return "Live Chat Overlay";
}

static void* source_create(obs_data_t* settings, obs_source_t* source)
{
    LiveChatObsSource* data = nullptr;
    try {
        data = new LiveChatObsSource();
        data->source = source;
        std::lock_guard<std::mutex> lock(data->mutex);
        data->update_settings_locked(settings);
    } catch (...) {
        delete data;
        return nullptr;
    }
    return data;
}

static void source_destroy(void* priv)
{
    try {
        delete static_cast<LiveChatObsSource*>(priv);
    } catch (...) {
    }
}

static uint32_t source_get_width(void* priv)
{
    auto* data = static_cast<LiveChatObsSource*>(priv);
    if (!data)
        return 400;
    try {
        std::lock_guard<std::mutex> lock(data->mutex);
        return data->width ? data->width : 400;
    } catch (...) {
        return 400;
    }
}

static uint32_t source_get_height(void* priv)
{
    auto* data = static_cast<LiveChatObsSource*>(priv);
    if (!data)
        return 200;
    try {
        std::lock_guard<std::mutex> lock(data->mutex);
        return data->height ? data->height : 200;
    } catch (...) {
        return 200;
    }
}

static void source_update(void* priv, obs_data_t* settings)
{
    auto* data = static_cast<LiveChatObsSource*>(priv);
    if (!data)
        return;
    try {
        std::lock_guard<std::mutex> lock(data->mutex);
        data->update_settings_locked(settings);
    } catch (...) {
    }
}

static void source_video_tick(void* priv, float)
{
    auto* data = static_cast<LiveChatObsSource*>(priv);
    if (!data)
        return;
    try {
        std::lock_guard<std::mutex> lock(data->mutex);
        data->open_if_needed_locked();
        data->read_frame_locked();
    } catch (...) {
        // Never let an overlay/mirror problem abort OBS.
    }
}

static void source_video_render(void* priv, gs_effect_t* effect)
{
    auto* data = static_cast<LiveChatObsSource*>(priv);
    if (!data)
        return;
    try {
        std::lock_guard<std::mutex> lock(data->mutex);

        if (data->needs_texture_reset) {
            if (data->texture) {
                gs_texture_destroy(data->texture);
                data->texture = nullptr;
            }
            data->tex_width = 0;
            data->tex_height = 0;
            data->texture_is_offline = false;
            data->needs_texture_reset = false;
        }

        uint32_t w = data->width ? data->width : 400;
        uint32_t h = data->height ? data->height : 200;
        if (w > LIVE_CHAT_OBS_MAX_DIM || h > LIVE_CHAT_OBS_MAX_DIM)
            return;

        auto recreate_texture = [&]() -> bool {
            if (data->texture) {
                gs_texture_destroy(data->texture);
                data->texture = nullptr;
            }
            data->tex_width = 0;
            data->tex_height = 0;
            data->texture = gs_texture_create(w, h, GS_BGRA, 1, nullptr, GS_DYNAMIC);
            if (!data->texture) {
                data->last_texture_fail = std::chrono::steady_clock::now();
                return false;
            }
            data->tex_width = w;
            data->tex_height = h;
            return true;
        };

        bool texture_backoff = data->last_texture_fail.time_since_epoch().count() != 0 &&
                               std::chrono::steady_clock::now() - data->last_texture_fail <
                                   std::chrono::milliseconds(1000);

        if (data->connected && data->frame_pending && !data->staging.empty() &&
            data->staging.size() >= static_cast<size_t>(w) * h * 4u) {
            bool recreate = !data->texture || data->texture_is_offline ||
                            data->tex_width != w || data->tex_height != h;
            if (recreate && !texture_backoff) {
                if (recreate_texture()) {
                    data->texture_is_offline = false;
                    gs_texture_set_image(data->texture, data->staging.data(), w * 4u, false);
                }
            } else if (data->texture && !data->texture_is_offline) {
                gs_texture_set_image(data->texture, data->staging.data(), w * 4u, false);
            }
            data->frame_pending = false;
        } else if (!data->connected) {
            // Offline placeholder: drawn once per size/transition, then just
            // re-drawn by OBS each frame. Creating it can never fail OBS.
            bool recreate = !data->texture || !data->texture_is_offline ||
                            data->tex_width != w || data->tex_height != h;
            if (recreate && !texture_backoff) {
                if (recreate_texture()) {
                    data->build_offline_pixels_locked();
                    if (!data->offline_staging.empty())
                        gs_texture_set_image(data->texture, data->offline_staging.data(),
                                             w * 4u, false);
                    data->texture_is_offline = true;
                }
            }
        }

        if (data->texture && effect && data->tex_width > 0 && data->tex_height > 0) {
            gs_effect_set_texture(gs_effect_get_param_by_name(effect, "image"), data->texture);
            gs_draw_sprite(data->texture, 0, data->tex_width, data->tex_height);
        }
    } catch (...) {
        // A missing/broken overlay must show OFFLINE next frame, not abort OBS.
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
        "hides a surface from the desktop and OBS keeps receiving it. If the "
        "overlay is not running this source shows an OFFLINE placeholder "
        "instead of failing. Add one source per surface you want in the scene.",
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
    // OBS frees the returned path with bfree() (OBSBasic::GetCustomIcon),
    // so hand over the bmalloc-owned obs_module_file result directly.
    // Returning storage owned by a std::string/static here corrupts the
    // heap (double free) and aborts OBS.
    return obs_module_file("icon.png");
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
