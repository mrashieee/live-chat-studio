// Copyright (c) 2026 Muhammad Rashid K
#pragma once

#ifdef _WIN32

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cstdlib>
#include <filesystem>
#include <string>

// Prepare environment variables for a self-contained Windows package:
// FreeType/fontconfig text rendering, bundled gsettings schemas and
// gdk-pixbuf loaders are located relative to the executable.
inline void setup_windows_runtime_env()
{
    _putenv_s("PANGOCAIRO_BACKEND", "fc");

    wchar_t buf[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (n == 0 || n >= MAX_PATH)
        return;
    std::filesystem::path root =
        std::filesystem::path(std::wstring(buf, n)).parent_path();
    std::error_code ec;

    auto set_env_path = [&](const wchar_t* name, const std::filesystem::path& p) {
        if (std::filesystem::exists(p, ec)) {
            std::wstring value = p.wstring();
            _wputenv_s(name, value.c_str());
        }
    };
    if (!std::getenv("FONTCONFIG_FILE"))
        set_env_path(L"FONTCONFIG_FILE", root / "etc" / "fonts" / "fonts.conf");
    if (!std::getenv("GDK_PIXBUF_MODULE_FILE"))
        set_env_path(L"GDK_PIXBUF_MODULE_FILE",
                     root / "lib" / "gdk-pixbuf-2.0" / "2.10.0" / "loaders.cache");
}

#endif
