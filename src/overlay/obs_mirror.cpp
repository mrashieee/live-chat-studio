// Copyright (c) 2026 Muhammad Rashid K
#include "overlay.hpp"

#include "../obs/obs_shm.h"

#ifdef _WIN32
static HANDLE g_mirror_mapping = nullptr;
static void* g_mirror_map = nullptr;
static LiveChatObsShmHeader* g_mirror_hdr = nullptr;
static std::wstring g_mirror_name;

static std::string obs_surface_slug()
{
    if (widget_mode)
        return "widget-" + widget_id;
    if (alerts_mode)
        return "alerts";
    if (stats_mode)
        return "stats";
    if (media_mode)
        return "media";
    return "chat";
}

bool setup_obs_mirror()
{
    g_mirror_name = live_chat_obs_shm_name(obs_surface_slug());
    size_t size = live_chat_obs_shm_size();
    g_mirror_mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE,
                                          0, static_cast<DWORD>(size), g_mirror_name.c_str());
    if (!g_mirror_mapping) {
        std::fprintf(stderr, "[%s] could not create OBS shared memory mapping\n", mode_tag());
        return false;
    }
    g_mirror_map = MapViewOfFile(g_mirror_mapping, FILE_MAP_ALL_ACCESS, 0, 0, size);
    if (!g_mirror_map) {
        std::fprintf(stderr, "[%s] could not map OBS shared memory\n", mode_tag());
        CloseHandle(g_mirror_mapping);
        g_mirror_mapping = nullptr;
        return false;
    }
    auto* hdr = static_cast<LiveChatObsShmHeader*>(g_mirror_map);
    std::memset(hdr, 0, sizeof(*hdr));
    hdr->magic = LIVE_CHAT_OBS_SHM_MAGIC;
    hdr->version = LIVE_CHAT_OBS_SHM_VERSION;
    hdr->reserved[0] = static_cast<uint32_t>(GetCurrentProcessId());
    hdr->reserved[1] = LIVE_CHAT_OBS_STATE_LIVE;
    __atomic_store_n(&hdr->seq, 0u, __ATOMIC_RELEASE);
    g_mirror_hdr = hdr;
    return true;
}

void teardown_obs_mirror()
{
    if (g_mirror_hdr)
        __atomic_store_n(&g_mirror_hdr->reserved[1], LIVE_CHAT_OBS_STATE_OFFLINE, __ATOMIC_RELEASE);
    if (g_mirror_map) {
        UnmapViewOfFile(g_mirror_map);
        g_mirror_map = nullptr;
    }
    g_mirror_hdr = nullptr;
    if (g_mirror_mapping) {
        CloseHandle(g_mirror_mapping);
        g_mirror_mapping = nullptr;
    }
    g_mirror_name.clear();
}
#else
#include <sys/stat.h>

static int g_mirror_fd = -1;
static void* g_mirror_map = nullptr;
static LiveChatObsShmHeader* g_mirror_hdr = nullptr;
static std::string g_mirror_path;

static std::string obs_surface_slug()
{
    if (widget_mode)
        return "widget-" + widget_id;
    if (alerts_mode)
        return "alerts";
    if (stats_mode)
        return "stats";
    if (media_mode)
        return "media";
    return "chat";
}

bool setup_obs_mirror()
{
    g_mirror_path = live_chat_obs_shm_path(obs_surface_slug());
    ::unlink(g_mirror_path.c_str());

    int fd = ::open(g_mirror_path.c_str(), O_RDWR | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
    if (fd < 0) {
        std::fprintf(stderr, "[%s] could not create OBS mirror %s: %s\n",
                     mode_tag(), g_mirror_path.c_str(), std::strerror(errno));
        return false;
    }
    size_t size = live_chat_obs_shm_size();
    if (::ftruncate(fd, static_cast<off_t>(size)) < 0) {
        std::fprintf(stderr, "[%s] could not size OBS mirror: %s\n",
                     mode_tag(), std::strerror(errno));
        ::close(fd);
        ::unlink(g_mirror_path.c_str());
        return false;
    }
    void* map = ::mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (map == MAP_FAILED) {
        std::fprintf(stderr, "[%s] could not map OBS mirror: %s\n",
                     mode_tag(), std::strerror(errno));
        ::close(fd);
        ::unlink(g_mirror_path.c_str());
        return false;
    }

    auto* hdr = static_cast<LiveChatObsShmHeader*>(map);
    std::memset(hdr, 0, sizeof(*hdr));
    hdr->magic = LIVE_CHAT_OBS_SHM_MAGIC;
    hdr->version = LIVE_CHAT_OBS_SHM_VERSION;
    hdr->reserved[0] = static_cast<uint32_t>(::getpid());
    hdr->reserved[1] = LIVE_CHAT_OBS_STATE_LIVE;
    __atomic_store_n(&hdr->seq, 0u, __ATOMIC_RELEASE);

    g_mirror_fd = fd;
    g_mirror_map = map;
    g_mirror_hdr = hdr;
    return true;
}

void teardown_obs_mirror()
{
    if (g_mirror_hdr)
        __atomic_store_n(&g_mirror_hdr->reserved[1], LIVE_CHAT_OBS_STATE_OFFLINE, __ATOMIC_RELEASE);
    if (g_mirror_map) {
        ::munmap(g_mirror_map, live_chat_obs_shm_size());
        g_mirror_map = nullptr;
    }
    g_mirror_hdr = nullptr;
    if (g_mirror_fd >= 0) {
        ::close(g_mirror_fd);
        g_mirror_fd = -1;
    }
    if (!g_mirror_path.empty()) {
        ::unlink(g_mirror_path.c_str());
        g_mirror_path.clear();
    }
}
#endif

void clear_obs_mirror(int width, int height)
{
    if (!g_mirror_hdr || width <= 0 || height <= 0)
        return;
    if (static_cast<uint32_t>(width) > LIVE_CHAT_OBS_MAX_DIM ||
        static_cast<uint32_t>(height) > LIVE_CHAT_OBS_MAX_DIM)
        return;
    auto* hdr = g_mirror_hdr;
    uint32_t seq = __atomic_load_n(&hdr->seq, __ATOMIC_RELAXED);
    __atomic_store_n(&hdr->seq, seq + 1u, __ATOMIC_RELEASE);
    const size_t row_bytes = static_cast<size_t>(width) * 4u;
    hdr->width = static_cast<uint32_t>(width);
    hdr->height = static_cast<uint32_t>(height);
    hdr->stride = static_cast<uint32_t>(row_bytes);
    std::memset(hdr + 1, 0, row_bytes * static_cast<size_t>(height));
    auto now = std::chrono::steady_clock::now().time_since_epoch();
    hdr->updated_ns = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(now).count());
    __atomic_store_n(&hdr->reserved[1], LIVE_CHAT_OBS_STATE_LIVE, __ATOMIC_RELEASE);
    __atomic_store_n(&hdr->seq, seq + 2u, __ATOMIC_RELEASE);
}

void publish_obs_mirror(const void* pixels, int width, int height, int stride)
{
    if (!g_mirror_hdr || !pixels || width <= 0 || height <= 0 || stride <= 0)
        return;
    if (static_cast<uint32_t>(width) > LIVE_CHAT_OBS_MAX_DIM ||
        static_cast<uint32_t>(height) > LIVE_CHAT_OBS_MAX_DIM)
        return;

    auto* hdr = g_mirror_hdr;
    uint32_t seq = __atomic_load_n(&hdr->seq, __ATOMIC_RELAXED);
    __atomic_store_n(&hdr->seq, seq + 1u, __ATOMIC_RELEASE);

    const size_t row_bytes = static_cast<size_t>(width) * 4u;
    hdr->width = static_cast<uint32_t>(width);
    hdr->height = static_cast<uint32_t>(height);
    hdr->stride = static_cast<uint32_t>(row_bytes);
    auto* dst = reinterpret_cast<uint8_t*>(hdr + 1);
    const auto* src = static_cast<const uint8_t*>(pixels);
    for (int y = 0; y < height; ++y)
        std::memcpy(dst + static_cast<size_t>(y) * row_bytes,
                    src + static_cast<size_t>(y) * static_cast<size_t>(stride), row_bytes);

    auto now = std::chrono::steady_clock::now().time_since_epoch();
    hdr->updated_ns = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(now).count());
    __atomic_store_n(&hdr->reserved[1], LIVE_CHAT_OBS_STATE_LIVE, __ATOMIC_RELEASE);
    __atomic_store_n(&hdr->seq, seq + 2u, __ATOMIC_RELEASE);
}
