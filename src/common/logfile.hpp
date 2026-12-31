// Copyright (c) 2026 Muhammad Rashid K
#pragma once

// Shared log-file redirection for Studio, overlays and widgets.
// Every process appends its stderr diagnostics to one versioned log file in
// the user's state directory so users can attach or paste it in an issue.

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <string>

#ifndef LIVE_CHAT_OVERLAY_VERSION
#define LIVE_CHAT_OVERLAY_VERSION "0.5.0"
#endif

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <io.h>
#include <process.h>
#else
#include <unistd.h>
#endif

namespace lc_log {

inline std::filesystem::path state_dir()
{
    const char* xdg = std::getenv("XDG_STATE_HOME");
    std::filesystem::path base;
    if (xdg && *xdg) {
        base = std::filesystem::path(xdg);
    } else {
        const char* home = std::getenv("HOME");
        std::filesystem::path home_path;
#ifdef _WIN32
        if (!home || !*home) {
            const char* profile = std::getenv("USERPROFILE");
            if (profile && *profile) {
                home_path = std::filesystem::path(profile);
            } else {
                const char* drive = std::getenv("HOMEDRIVE");
                const char* rest = std::getenv("HOMEPATH");
                if (drive && rest && *drive && *rest)
                    home_path = std::filesystem::path(std::string(drive) + rest);
            }
        }
#endif
        if ((!home || !*home) && home_path.empty()) {
            std::error_code ec;
            home_path = std::filesystem::temp_directory_path(ec);
        }
        if (!home_path.empty())
            base = home_path / ".local" / "state";
        else
            base = std::filesystem::path(home) / ".local" / "state";
    }
    return base / "live-chat-overlay";
}

inline std::filesystem::path file_path()
{
    return state_dir() / "live-chat-studio.log";
}

inline std::string timestamp()
{
    std::time_t now = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &now);
#else
    localtime_r(&now, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm);
    return buf;
}

inline long process_id()
{
#ifdef _WIN32
    return static_cast<long>(_getpid());
#else
    return static_cast<long>(getpid());
#endif
}

// Append a versioned session header and redirect stderr to the shared log.
// Safe to call once per long-running process; subsequent calls are ignored.
inline void redirect_stderr(const std::string& component)
{
    static bool done = false;
    if (done)
        return;
    done = true;

    std::error_code ec;
    std::filesystem::path path = file_path();
    std::filesystem::create_directories(path.parent_path(), ec);
    FILE* file = std::fopen(path.string().c_str(), "a");
    if (!file)
        return;

    std::fprintf(file,
                 "\n===== Live Chat Studio %s | %s | %s | pid %ld =====\n",
                 LIVE_CHAT_OVERLAY_VERSION, timestamp().c_str(),
                 component.c_str(), process_id());
    std::fflush(file);

#ifdef _WIN32
    int fd = _dup(_fileno(file));
    if (fd >= 0) {
        _dup2(fd, 2);
        _close(fd);
    }
#else
    int fd = ::dup(fileno(file));
    if (fd >= 0) {
        ::dup2(fd, STDERR_FILENO);
        ::close(fd);
    }
#endif
    std::fclose(file);
    std::setvbuf(stderr, nullptr, _IONBF, 0);
}

} // namespace lc_log
