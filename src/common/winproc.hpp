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

#include <string>
#include <utility>
#include <vector>

// Small Win32 process helpers used instead of GLib spawn on Windows so
// background overlays, the Python broker and PowerShell helpers never open
// visible console (conhost) windows.

inline std::wstring win_utf8_to_wide(const std::string& s)
{
    if (s.empty())
        return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()),
                                nullptr, 0);
    if (n <= 0)
        return {};
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()),
                        w.data(), n);
    return w;
}

inline std::string win_wide_to_utf8(const std::wstring& w)
{
    if (w.empty())
        return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()),
                                nullptr, 0, nullptr, nullptr);
    if (n <= 0)
        return {};
    std::string s(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()),
                        s.data(), n, nullptr, nullptr);
    return s;
}

inline void win_append_quoted(std::wstring& cmd, const std::wstring& arg)
{
    if (!cmd.empty())
        cmd.push_back(L' ');
    if (arg.empty()) {
        cmd += L"\"\"";
        return;
    }
    if (arg.find_first_of(L" \t\n\v\"") == std::wstring::npos) {
        cmd += arg;
        return;
    }
    cmd.push_back(L'"');
    size_t backslashes = 0;
    for (wchar_t c : arg) {
        if (c == L'\\') {
            ++backslashes;
        } else if (c == L'"') {
            cmd.append(backslashes * 2 + 1, L'\\');
            cmd.push_back(L'"');
            backslashes = 0;
        } else {
            cmd.append(backslashes, L'\\');
            backslashes = 0;
            cmd.push_back(c);
        }
    }
    cmd.append(backslashes * 2, L'\\');
    cmd.push_back(L'"');
}

inline std::wstring win_build_command_line(const std::vector<std::string>& args)
{
    std::wstring cmd;
    for (const auto& a : args)
        win_append_quoted(cmd, win_utf8_to_wide(a));
    return cmd;
}

inline HANDLE win_open_nul(DWORD access)
{
    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;
    return CreateFileW(L"NUL", access, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                       OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
}

// Spawn a detached process with no console window. Output goes to NUL, or to
// log_path (append) when given. Returns true on success.
inline bool win_spawn_detached(const std::vector<std::string>& args,
                               const std::string& log_path = {})
{
    if (args.empty())
        return false;
    std::wstring cmd = win_build_command_line(args);
    if (cmd.empty())
        return false;

    HANDLE nul_in = win_open_nul(GENERIC_READ);
    HANDLE out = INVALID_HANDLE_VALUE;
    if (!log_path.empty()) {
        SECURITY_ATTRIBUTES sa{};
        sa.nLength = sizeof(sa);
        sa.bInheritHandle = TRUE;
        std::wstring wlog = win_utf8_to_wide(log_path);
        out = CreateFileW(wlog.c_str(), FILE_APPEND_DATA,
                          FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_ALWAYS,
                          FILE_ATTRIBUTE_NORMAL, nullptr);
    }
    if (out == INVALID_HANDLE_VALUE)
        out = win_open_nul(GENERIC_WRITE);

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdInput = nul_in;
    si.hStdOutput = out;
    si.hStdError = out;
    PROCESS_INFORMATION pi{};
    BOOL ok = CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, TRUE,
                             CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    if (ok) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    if (nul_in != INVALID_HANDLE_VALUE)
        CloseHandle(nul_in);
    if (out != INVALID_HANDLE_VALUE)
        CloseHandle(out);
    return ok == TRUE;
}

// Run a process hidden and wait for it. Captures stdout+stderr when output is
// non-null. Returns 0 on exit code 0, 1 for a non-zero exit, -1 if it could not
// be started.
inline int win_run_command(const std::vector<std::string>& args,
                           std::string* output = nullptr)
{
    if (args.empty()) {
        if (output)
            *output = "empty command";
        return -1;
    }
    std::wstring cmd = win_build_command_line(args);
    if (cmd.empty()) {
        if (output)
            *output = "empty command line";
        return -1;
    }

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE nul_in = win_open_nul(GENERIC_READ);
    HANDLE nul_out = INVALID_HANDLE_VALUE;
    HANDLE read_pipe = INVALID_HANDLE_VALUE;
    HANDLE write_pipe = INVALID_HANDLE_VALUE;

    if (output) {
        if (!CreatePipe(&read_pipe, &write_pipe, &sa, 0)) {
            if (nul_in != INVALID_HANDLE_VALUE)
                CloseHandle(nul_in);
            *output = "CreatePipe failed";
            return -1;
        }
        SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0);
    } else {
        nul_out = win_open_nul(GENERIC_WRITE);
    }

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdInput = nul_in;
    si.hStdOutput = output ? write_pipe : nul_out;
    si.hStdError = output ? write_pipe : nul_out;

    PROCESS_INFORMATION pi{};
    BOOL ok = CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, TRUE,
                             CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    DWORD create_error = ok ? 0 : GetLastError();
    if (nul_in != INVALID_HANDLE_VALUE)
        CloseHandle(nul_in);
    if (nul_out != INVALID_HANDLE_VALUE)
        CloseHandle(nul_out);
    if (write_pipe != INVALID_HANDLE_VALUE)
        CloseHandle(write_pipe);

    if (!ok) {
        if (read_pipe != INVALID_HANDLE_VALUE)
            CloseHandle(read_pipe);
        if (output)
            *output = "CreateProcess failed (error " + std::to_string(create_error) + ")";
        return -1;
    }

    if (output) {
        std::string captured;
        char buf[4096];
        DWORD n = 0;
        while (ReadFile(read_pipe, buf, sizeof(buf), &n, nullptr) && n > 0)
            captured.append(buf, n);
        CloseHandle(read_pipe);
        *output = std::move(captured);
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return code == 0 ? 0 : 1;
}

#endif
