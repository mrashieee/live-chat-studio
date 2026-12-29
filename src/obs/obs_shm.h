#pragma once

#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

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

#ifdef __cplusplus
inline std::string live_chat_obs_shm_path(const std::string& surface)
{
    const char* rtd = std::getenv("XDG_RUNTIME_DIR");
    if (rtd && *rtd)
        return std::string(rtd) + "/live-chat-obs-" + surface + ".shm";
    return "/tmp/live-chat-obs-" + surface + "-" + std::to_string(getuid()) + ".shm";
}

inline size_t live_chat_obs_shm_size()
{
    return sizeof(LiveChatObsShmHeader) +
           static_cast<size_t>(LIVE_CHAT_OBS_MAX_DIM) * LIVE_CHAT_OBS_MAX_DIM * 4;
}
#endif
