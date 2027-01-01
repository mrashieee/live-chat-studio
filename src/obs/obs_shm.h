// Copyright (c) 2026 Muhammad Rashid K
#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

#ifdef __cplusplus
#include <cstdlib>
#include <string>
#endif

// Shared-memory frame mirror written by every overlay process and read by the
// optional OBS plugin source. Pixels are Cairo ARGB32 (BGRA byte order on
// little-endian) and premultiplied. The header uses a seqlock: even means a
// complete frame is available, odd means a frame is being written.
#define LIVE_CHAT_OBS_SHM_MAGIC 0x4c434f42u
#define LIVE_CHAT_OBS_SHM_VERSION 1u
#define LIVE_CHAT_OBS_MAX_DIM 4096u
// Value stored in header.reserved[1]: the overlay process is the authority
// for whether it is publishing. 0 is legacy/unknown (treat a valid frame as
// live), 1 is live, 2 is a clean offline signal sent before teardown. A
// missing file or a dead owner PID also means offline in the plugin.
#define LIVE_CHAT_OBS_STATE_UNKNOWN 0u
#define LIVE_CHAT_OBS_STATE_LIVE 1u
#define LIVE_CHAT_OBS_STATE_OFFLINE 2u

struct LiveChatObsShmHeader {
    uint32_t magic;
    uint32_t version;
    volatile uint32_t seq;
    uint32_t width;
    uint32_t height;
    uint32_t stride;
    uint64_t updated_ns;
    uint32_t reserved[6];
};

static inline size_t live_chat_obs_shm_size(void)
{
    return sizeof(struct LiveChatObsShmHeader) +
           (size_t)LIVE_CHAT_OBS_MAX_DIM * LIVE_CHAT_OBS_MAX_DIM * 4;
}

#ifdef __cplusplus
#ifdef _WIN32
inline std::wstring live_chat_obs_shm_name(const std::string& surface)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, surface.c_str(), -1, nullptr, 0);
    std::wstring w;
    if (n > 1) {
        w.resize(static_cast<size_t>(n - 1));
        MultiByteToWideChar(CP_UTF8, 0, surface.c_str(), -1, w.data(), n);
    }
    return L"Local\\live-chat-obs-" + w;
}
#else
inline std::string live_chat_obs_shm_path(const std::string& surface)
{
    const char* rtd = std::getenv("XDG_RUNTIME_DIR");
    if (rtd && *rtd)
        return std::string(rtd) + "/live-chat-obs-" + surface + ".shm";
    return "/tmp/live-chat-obs-" + surface + "-" + std::to_string(getuid()) + ".shm";
}
#endif
#endif
