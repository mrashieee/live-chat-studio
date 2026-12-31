// Copyright (c) 2026 Muhammad Rashid K
#include "overlay.hpp"

#ifndef _WIN32
#ifdef HAVE_X11
#define pointer x11_void_pointer
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#ifdef HAVE_XCOMPOSITE
#include <X11/extensions/Xcomposite.h>
#endif
#undef pointer
#undef None
#endif
#endif

namespace {

struct PipFrame {
    int w = 0;
    int h = 0;
    std::vector<uint32_t> pixels;
};

PipFrame g_frame;
std::string g_error;
std::string g_source_seen;
bool g_capture_ok = false;
bool g_paused = false;
std::chrono::steady_clock::time_point g_last_capture{};
constexpr auto kCaptureInterval = std::chrono::milliseconds(110);

std::string lower_copy(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

bool parse_int_arg(const std::string& text, int& out, size_t& pos)
{
    while (pos < text.size() && (text[pos] == ' ' || text[pos] == ',' || text[pos] == '\t'))
        ++pos;
    if (pos >= text.size())
        return false;
    char* end = nullptr;
    long value = std::strtol(text.c_str() + pos, &end, 10);
    if (end == text.c_str() + pos)
        return false;
    out = static_cast<int>(value);
    pos = static_cast<size_t>(end - text.c_str());
    return true;
}

bool parse_region(const std::string& spec, int& x, int& y, int& w, int& h)
{
    size_t pos = 7; // after "region:"
    if (!parse_int_arg(spec, x, pos) || !parse_int_arg(spec, y, pos) ||
        !parse_int_arg(spec, w, pos) || !parse_int_arg(spec, h, pos))
        return false;
    return w > 0 && h > 0;
}

void set_error(const std::string& msg)
{
    if (g_error != msg) {
        g_error = msg;
        request_render();
    }
}

void commit_frame(const uint32_t* pixels, int w, int h, int stride_px)
{
    if (!pixels || w <= 0 || h <= 0)
        return;
    g_frame.w = w;
    g_frame.h = h;
    g_frame.pixels.resize(static_cast<size_t>(w) * static_cast<size_t>(h));
    for (int row = 0; row < h; ++row)
        std::memcpy(g_frame.pixels.data() + static_cast<size_t>(row) * w,
                    pixels + static_cast<size_t>(row) * stride_px,
                    static_cast<size_t>(w) * sizeof(uint32_t));
    g_capture_ok = true;
    g_error.clear();
    request_render();
}

// ---------------------------------------------------------------------------
// Local/URL video playback through an external ffmpeg process (video only)
// ---------------------------------------------------------------------------
GPid g_video_pid = 0;
int g_video_fd = -1;
bool g_video_started = false;
bool g_video_eof = false;
bool g_is_video = false;
int g_video_w = 0;
int g_video_h = 0;
size_t g_video_frame_bytes = 0;
std::vector<unsigned char> g_video_buf;
double g_video_duration = 0.0;
double g_video_position = 0.0;
bool g_video_clock_running = false;
std::chrono::steady_clock::time_point g_video_clock_start{};
double g_video_pending_seek = 0.0;
bool g_video_has_pending_seek = false;
bool g_video_loop = true;
int g_video_frames_decoded = 0;
double g_video_aspect = 0.0;
bool g_video_aspect_applied = false;
bool g_video_seek_preview = false;
bool g_pip_seeking = false;
double g_pip_seek_fraction = 0.0;

double current_video_position()
{
    double pos = g_video_position;
    if (g_video_clock_running) {
        pos += std::chrono::duration<double>(
                   std::chrono::steady_clock::now() - g_video_clock_start).count();
    }
    if (g_video_duration > 0.0) {
        if (g_video_loop) {
            pos = std::fmod(pos, g_video_duration);
            if (pos < 0.0)
                pos += g_video_duration;
        } else {
            pos = std::clamp(pos, 0.0, g_video_duration);
        }
    } else {
        pos = std::max(0.0, pos);
    }
    return pos;
}

void stop_video_process()
{
    g_video_clock_running = false;
    if (g_video_fd >= 0) {
#ifdef _WIN32
        _close(g_video_fd);
#else
        ::close(g_video_fd);
#endif
        g_video_fd = -1;
    }
    if (g_video_pid) {
#ifdef _WIN32
        TerminateProcess(g_video_pid, 1);
        WaitForSingleObject(g_video_pid, 1000);
        CloseHandle(g_video_pid);
#else
        kill(g_video_pid, SIGTERM);
        waitpid(g_video_pid, nullptr, 0);
#endif
        g_video_pid = 0;
    }
    g_video_started = false;
    g_video_eof = false;
    g_video_w = 0;
    g_video_h = 0;
    g_video_frame_bytes = 0;
    g_video_buf.clear();
}

double probe_video_duration(const std::string& path)
{
    const gchar* argv[] = {
        "ffprobe", "-v", "error", "-show_entries", "format=duration",
        "-of", "default=noprint_wrappers=1:nokey=1", path.c_str(), nullptr
    };
    gchar* out = nullptr;
    gint status = 0;
    GError* error = nullptr;
    gboolean ok = g_spawn_sync(nullptr, const_cast<gchar**>(argv), nullptr,
                               static_cast<GSpawnFlags>(G_SPAWN_SEARCH_PATH |
                                                        G_SPAWN_STDERR_TO_DEV_NULL),
                               nullptr, nullptr, &out, nullptr, &status, &error);
    if (error)
        g_error_free(error);
    if (!ok || !out) {
        if (out)
            g_free(out);
        return 0.0;
    }
    std::string text = trim_copy(out);
    g_free(out);
    char* end = nullptr;
    double duration = std::strtod(text.c_str(), &end);
    if (end == text.c_str() || !std::isfinite(duration) || duration <= 0.0)
        return 0.0;
    return duration;
}

bool probe_video_stream(const std::string& path, int& width, int& height)
{
    const gchar* argv[] = {
        "ffprobe", "-v", "error", "-select_streams", "v:0",
        "-show_entries", "stream=width,height",
        "-of", "csv=s=x:p=0", path.c_str(), nullptr
    };
    gchar* out = nullptr;
    gint status = 0;
    GError* error = nullptr;
    gboolean ok = g_spawn_sync(nullptr, const_cast<gchar**>(argv), nullptr,
                               static_cast<GSpawnFlags>(G_SPAWN_SEARCH_PATH |
                                                        G_SPAWN_STDERR_TO_DEV_NULL),
                               nullptr, nullptr, &out, nullptr, &status, &error);
    if (error)
        g_error_free(error);
    if (!ok || !out) {
        if (out)
            g_free(out);
        return false;
    }
    std::string text = trim_copy(out);
    g_free(out);
    int w = 0, h = 0;
    if (std::sscanf(text.c_str(), "%dx%d", &w, &h) != 2 || w <= 0 || h <= 0)
        return false;
    width = w;
    height = h;
    return true;
}

void start_video_process()
{
    if (g_video_started || g_video_eof)
        return;
    std::string raw_source = trim_copy(widget_pip_source);
    if (raw_source.rfind("video:", 0) == 0)
        raw_source = trim_copy(raw_source.substr(6));
    if (raw_source.empty()) {
        g_video_eof = true;
        set_error("Set a video file path or URL in Studio");
        return;
    }
    if (raw_source.rfind("region:", 0) == 0 || raw_source.rfind("window:", 0) == 0 ||
        raw_source.rfind("x11:", 0) == 0 || raw_source.rfind("hwnd:", 0) == 0 ||
        raw_source == "screen" || raw_source == "output") {
        g_video_eof = true;
        set_error("Embedded video needs a file path or direct video URL (window/region capture was removed)");
        return;
    }
    std::string spec = raw_source;
    bool is_url = spec.rfind("http://", 0) == 0 || spec.rfind("https://", 0) == 0 ||
                  spec.rfind("rtsp://", 0) == 0 || spec.rfind("rtmp://", 0) == 0;
    std::string path = spec;
    if (!is_url) {
        if (path.rfind("file://", 0) == 0)
            path = path.substr(7);
        path = expand_home_path(path);
    }
    if (!g_find_program_in_path("ffmpeg") || !g_find_program_in_path("ffprobe")) {
        g_video_eof = true;
        set_error("Video playback requires ffmpeg and ffprobe on PATH");
        return;
    }
    int src_w = 0, src_h = 0;
    if (!probe_video_stream(path, src_w, src_h)) {
        g_video_eof = true;
        set_error("Could not open video: " + spec);
        return;
    }
    g_video_aspect = static_cast<double>(src_w) / static_cast<double>(src_h);
    if (!g_video_aspect_applied) {
        g_video_aspect_applied = true;
        apply_widget_aspect_ratio(g_video_aspect);
    }
    double factor = 1.0;
    factor = std::min(factor, 1280.0 / src_w);
    factor = std::min(factor, 720.0 / src_h);
    int out_w = std::max(2, static_cast<int>(std::lround(src_w * factor)));
    int out_h = std::max(2, static_cast<int>(std::lround(src_h * factor)));
    out_w &= ~1;
    out_h &= ~1;
    if (out_w < 2) out_w = 2;
    if (out_h < 2) out_h = 2;

    std::vector<std::string> args = {
        "ffmpeg", "-hide_banner", "-loglevel", "error", "-nostdin"};
    if (!is_url) {
        if (widget_pip_loop) {
            args.push_back("-stream_loop");
            args.push_back("-1");
        }
        args.push_back("-re");
    }
    if (g_video_has_pending_seek && g_video_pending_seek > 0.01) {
        char seek_buf[64];
        std::snprintf(seek_buf, sizeof(seek_buf), "%.3f", g_video_pending_seek);
        args.push_back("-ss");
        args.push_back(seek_buf);
    }
    args.push_back("-i");
    args.push_back(path);
    if (out_w != src_w || out_h != src_h) {
        args.push_back("-vf");
        args.push_back("scale=" + std::to_string(out_w) + ":" + std::to_string(out_h));
    }
    args.push_back("-an");
    args.push_back("-pix_fmt");
    args.push_back("bgra");
    args.push_back("-f");
    args.push_back("rawvideo");
    args.push_back("-");
    std::vector<gchar*> argv;
    argv.reserve(args.size() + 1);
    for (auto& a : args)
        argv.push_back(const_cast<gchar*>(a.c_str()));
    argv.push_back(nullptr);

    gint out_fd = -1;
    gint err_fd = -1;
    GError* error = nullptr;
    gboolean ok = g_spawn_async_with_pipes(
        nullptr, argv.data(), nullptr,
        static_cast<GSpawnFlags>(G_SPAWN_SEARCH_PATH | G_SPAWN_DO_NOT_REAP_CHILD),
        nullptr, nullptr, &g_video_pid, nullptr, &out_fd, &err_fd, &error);
    if (error)
        g_error_free(error);
    if (err_fd >= 0) {
#ifdef _WIN32
        _close(err_fd);
#else
        ::close(err_fd);
#endif
    }
    if (!ok || out_fd < 0) {
        g_video_pid = 0;
        g_video_eof = true;
        set_error("Could not start ffmpeg video playback");
        return;
    }
    g_video_fd = out_fd;
    g_video_w = out_w;
    g_video_h = out_h;
    g_video_frame_bytes = static_cast<size_t>(out_w) * static_cast<size_t>(out_h) * 4u;
    g_video_buf.clear();
#ifdef _WIN32
    _setmode(g_video_fd, _O_BINARY);
#else
    int flags = fcntl(g_video_fd, F_GETFL, 0);
    if (flags >= 0)
        fcntl(g_video_fd, F_SETFL, flags | O_NONBLOCK);
#endif
    g_video_started = true;
    g_video_eof = false;
    g_video_loop = widget_pip_loop && !is_url;
    if (g_video_duration <= 0.0)
        g_video_duration = probe_video_duration(path);
    g_video_position = g_video_has_pending_seek ? g_video_pending_seek : 0.0;
    if (g_video_duration > 0.0)
        g_video_position = std::clamp(g_video_position, 0.0, std::max(0.0, g_video_duration - 0.05));
    g_video_has_pending_seek = false;
    g_video_frames_decoded = 0;
    g_video_clock_start = std::chrono::steady_clock::now();
    g_video_clock_running = !g_paused;
    g_error.clear();
}

void consume_video_bytes(const unsigned char* data, size_t len)
{
    if (!data || len == 0)
        return;
    g_video_buf.insert(g_video_buf.end(), data, data + len);
    size_t fb = g_video_frame_bytes;
    if (fb == 0 || g_video_buf.size() < fb)
        return;
    size_t frames = g_video_buf.size() / fb;
    const unsigned char* latest = g_video_buf.data() + (frames - 1) * fb;
    g_frame.w = g_video_w;
    g_frame.h = g_video_h;
    g_frame.pixels.resize(static_cast<size_t>(g_video_w) * static_cast<size_t>(g_video_h));
    auto* src = reinterpret_cast<const uint32_t*>(latest);
    auto* dst = g_frame.pixels.data();
    size_t count = static_cast<size_t>(g_video_w) * static_cast<size_t>(g_video_h);
    for (size_t i = 0; i < count; ++i)
        dst[i] = 0xff000000u | (src[i] & 0x00ffffffu);
    size_t consumed = frames * fb;
    size_t remain = g_video_buf.size() - consumed;
    if (remain)
        std::memmove(g_video_buf.data(), g_video_buf.data() + consumed, remain);
    g_video_buf.resize(remain);
    g_video_frames_decoded += static_cast<int>(frames);
    g_capture_ok = true;
    g_error.clear();
    request_render();
}

void read_video_process()
{
    if (!g_video_started || g_video_fd < 0 || g_video_eof)
        return;
    unsigned char tmp[65536];
#ifdef _WIN32
    HANDLE handle = reinterpret_cast<HANDLE>(_get_osfhandle(g_video_fd));
    if (!handle || handle == INVALID_HANDLE_VALUE) {
        g_video_eof = true;
        return;
    }
    for (;;) {
        DWORD available = 0;
        if (!PeekNamedPipe(handle, nullptr, 0, nullptr, &available, nullptr)) {
            g_video_eof = true;
            break;
        }
        if (available == 0)
            break;
        DWORD want = std::min<DWORD>(available, sizeof(tmp));
        DWORD got = 0;
        if (!ReadFile(handle, tmp, want, &got, nullptr) || got == 0) {
            g_video_eof = true;
            break;
        }
        consume_video_bytes(tmp, got);
    }
#else
    for (;;) {
        ssize_t n = ::read(g_video_fd, tmp, sizeof(tmp));
        if (n > 0) {
            consume_video_bytes(tmp, static_cast<size_t>(n));
            continue;
        }
        if (n == 0) {
            g_video_eof = true;
            break;
        }
        if (errno == EINTR)
            continue;
        if (errno == EAGAIN || errno == EWOULDBLOCK)
            break;
        g_video_eof = true;
        break;
    }
#endif
    if (g_video_eof) {
        g_video_position = current_video_position();
        g_video_clock_running = false;
        if (g_video_fd >= 0) {
#ifdef _WIN32
            _close(g_video_fd);
#else
            ::close(g_video_fd);
#endif
            g_video_fd = -1;
        }
    }
}

// ---------------------------------------------------------------------------
// Windows capture (GDI: PrintWindow / BitBlt)
// ---------------------------------------------------------------------------
#ifdef _WIN32

struct WinPipState {
    HWND hwnd = nullptr;
    std::string query;
    std::wstring wquery;
};

WinPipState g_win;

std::wstring utf8_to_wide(const std::string& text)
{
    if (text.empty())
        return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
    if (n <= 1)
        return L"";
    std::wstring out(static_cast<size_t>(n - 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, out.data(), n);
    return out;
}

std::wstring lower_wide(std::wstring text)
{
    std::transform(text.begin(), text.end(), text.begin(),
                   [](wchar_t c) { return static_cast<wchar_t>(towlower(c)); });
    return text;
}

struct FindWindowCtx {
    std::wstring query;
    HWND found = nullptr;
};

BOOL CALLBACK find_window_proc(HWND hwnd, LPARAM lparam)
{
    auto* ctx = reinterpret_cast<FindWindowCtx*>(lparam);
    if (!ctx || !IsWindowVisible(hwnd))
        return TRUE;
    wchar_t cls[128]{};
    if (GetClassNameW(hwnd, cls, 128) &&
        std::wstring(cls) == L"LiveChatOverlayWindow")
        return TRUE;
    wchar_t title[512]{};
    int len = GetWindowTextW(hwnd, title, 512);
    if (len <= 0)
        return TRUE;
    std::wstring lower = lower_wide(title);
    if (lower.find(ctx->query) != std::wstring::npos) {
        ctx->found = hwnd;
        return FALSE;
    }
    return TRUE;
}

HWND resolve_window(const std::string& query)
{
    if (query.empty())
        return nullptr;
    if (query.rfind("0x", 0) == 0 || query.rfind("0X", 0) == 0) {
        wchar_t* end = nullptr;
        unsigned long long id = std::wcstoull(std::wstring(query.begin(), query.end()).c_str(),
                                              &end, 16);
        HWND hwnd = reinterpret_cast<HWND>(static_cast<uintptr_t>(id));
        if (hwnd && IsWindow(hwnd))
            return hwnd;
        return nullptr;
    }
    FindWindowCtx ctx;
    ctx.query = lower_wide(utf8_to_wide(query));
    EnumWindows(find_window_proc, reinterpret_cast<LPARAM>(&ctx));
    return ctx.found;
}

struct GdiSurface {
    HDC mem = nullptr;
    HBITMAP bmp = nullptr;
    HGDIOBJ old = nullptr;
    void* bits = nullptr;
    int w = 0;
    int h = 0;

    bool create(int width, int height)
    {
        w = width;
        h = height;
        HDC screen = GetDC(nullptr);
        if (!screen)
            return false;
        mem = CreateCompatibleDC(screen);
        ReleaseDC(nullptr, screen);
        if (!mem)
            return false;
        BITMAPINFO bmi{};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = w;
        bmi.bmiHeader.biHeight = -h;
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;
        bmp = CreateDIBSection(mem, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (!bmp || !bits)
            return false;
        old = SelectObject(mem, bmp);
        return true;
    }

    void destroy()
    {
        if (mem && old) {
            SelectObject(mem, old);
            old = nullptr;
        }
        if (bmp) {
            DeleteObject(bmp);
            bmp = nullptr;
        }
        if (mem) {
            DeleteDC(mem);
            mem = nullptr;
        }
        bits = nullptr;
    }

    ~GdiSurface() { destroy(); }
};

bool copy_bits_to_frame(const GdiSurface& s)
{
    if (!s.bits || s.w <= 0 || s.h <= 0)
        return false;
    auto* src = static_cast<const uint32_t*>(s.bits);
    g_frame.w = s.w;
    g_frame.h = s.h;
    g_frame.pixels.resize(static_cast<size_t>(s.w) * static_cast<size_t>(s.h));
    bool all_zero = true;
    for (int y = 0; y < s.h; ++y) {
        const uint32_t* row = src + static_cast<size_t>(y) * s.w;
        uint32_t* dst = g_frame.pixels.data() + static_cast<size_t>(y) * s.w;
        for (int x = 0; x < s.w; ++x) {
            uint32_t v = row[x] & 0x00ffffffu;
            if (v)
                all_zero = false;
            dst[x] = 0xff000000u | v;
        }
    }
    return !all_zero;
}

bool capture_windows_region(int x, int y, int w, int h)
{
    GdiSurface s;
    if (!s.create(w, h))
        return false;
    HDC screen = GetDC(nullptr);
    if (!screen)
        return false;
    BOOL ok = BitBlt(s.mem, 0, 0, w, h, screen, x, y, SRCCOPY | CAPTUREBLT);
    ReleaseDC(nullptr, screen);
    if (!ok)
        return false;
    return copy_bits_to_frame(s);
}

bool capture_windows_window(HWND hwnd)
{
    if (!hwnd || !IsWindow(hwnd))
        return false;
    if (IsIconic(hwnd)) {
        set_error("Capture window is minimized");
        return false;
    }
    RECT rect{};
    if (!GetWindowRect(hwnd, &rect))
        return false;
    int w = rect.right - rect.left;
    int h = rect.bottom - rect.top;
    if (w <= 0 || h <= 0 || w > 8192 || h > 8192)
        return false;
    GdiSurface s;
    if (!s.create(w, h))
        return false;
    BOOL ok = PrintWindow(hwnd, s.mem, 2 /* PW_RENDERFULLCONTENT */);
    if (ok && copy_bits_to_frame(s)) {
        g_capture_ok = true;
        g_error.clear();
        request_render();
        return true;
    }
    // Some GPU-accelerated windows return black from PrintWindow. Fall back to
    // the visible window DC, then to the desktop rectangle.
    HDC wdc = GetWindowDC(hwnd);
    if (wdc) {
        ok = BitBlt(s.mem, 0, 0, w, h, wdc, 0, 0, SRCCOPY);
        ReleaseDC(hwnd, wdc);
        if (ok && copy_bits_to_frame(s)) {
            g_capture_ok = true;
            g_error.clear();
            request_render();
            return true;
        }
    }
    HDC screen = GetDC(nullptr);
    if (screen) {
        ok = BitBlt(s.mem, 0, 0, w, h, screen, rect.left, rect.top, SRCCOPY | CAPTUREBLT);
        ReleaseDC(nullptr, screen);
        if (ok && copy_bits_to_frame(s)) {
            g_capture_ok = true;
            g_error.clear();
            request_render();
            return true;
        }
    }
    set_error("Could not capture window");
    return false;
}

bool tick_windows()
{
    const std::string& spec = widget_pip_source;
    std::string trimmed = trim_copy(spec);
    if (trimmed.rfind("region:", 0) == 0) {
        int x = 0, y = 0, w = 0, h = 0;
        if (!parse_region(trimmed, x, y, w, h)) {
            set_error("Invalid region (use region:x,y,w,h)");
            return false;
        }
        if (!capture_windows_region(x, y, w, h)) {
            set_error("Could not capture screen region");
            return false;
        }
        return true;
    }
    if (trimmed == "screen" || trimmed == "output") {
        int w = GetSystemMetrics(SM_CXVIRTUALSCREEN);
        int h = GetSystemMetrics(SM_CYVIRTUALSCREEN);
        int x = GetSystemMetrics(SM_XVIRTUALSCREEN);
        int y = GetSystemMetrics(SM_YVIRTUALSCREEN);
        if (!capture_windows_region(x, y, w, h)) {
            set_error("Could not capture screen");
            return false;
        }
        return true;
    }
    if (trimmed == "portal") {
        set_error("Wayland portal capture is not used on Windows; use window:Title or region:x,y,w,h");
        return false;
    }
    if (trimmed.rfind("window:", 0) == 0 || trimmed.rfind("hwnd:", 0) == 0 ||
        trimmed.rfind("0x", 0) == 0) {
        std::string query;
        if (trimmed.rfind("window:", 0) == 0)
            query = trim_copy(trimmed.substr(7));
        else if (trimmed.rfind("hwnd:", 0) == 0)
            query = trim_copy(trimmed.substr(5));
        else
            query = trimmed;
        if (query.empty()) {
            set_error("Set a window title after window:");
            return false;
        }
        if (g_win.query != query || !IsWindow(g_win.hwnd)) {
            g_win.query = query;
            g_win.hwnd = resolve_window(query);
        }
        if (!g_win.hwnd) {
            set_error("Window not found: " + query);
            return false;
        }
        if (!capture_windows_window(g_win.hwnd)) {
            if (!g_error.empty())
                return false;
            set_error("Could not capture window: " + query);
            return false;
        }
        return true;
    }
    set_error("Set a capture source (window:Title or region:x,y,w,h)");
    return false;
}

void load_windows_state()
{
    g_win.hwnd = nullptr;
    g_win.query.clear();
}

#else // --------------------------------------------------------------------
// X11 and Wayland capture
// ---------------------------------------------------------------------------

#ifdef HAVE_X11
struct X11PipState {
    Display* dpy = nullptr;
    bool composite_checked = false;
    bool has_composite = false;
};
X11PipState g_x11;
bool g_x11_error = false;

int x11_pip_error_handler(Display*, XErrorEvent*)
{
    g_x11_error = true;
    return 0;
}

Display* x11_pip_display()
{
    if (g_x11.dpy)
        return g_x11.dpy;
    g_x11.dpy = XOpenDisplay(nullptr);
    if (!g_x11.dpy)
        return nullptr;
    XSetErrorHandler(x11_pip_error_handler);
#ifdef HAVE_XCOMPOSITE
    int ev = 0, err = 0;
    g_x11.has_composite = XCompositeQueryExtension(g_x11.dpy, &ev, &err);
#endif
    g_x11.composite_checked = true;
    return g_x11.dpy;
}

std::string x11_window_title(Display* dpy, Window win)
{
    Atom net_name = XInternAtom(dpy, "_NET_WM_NAME", True);
    Atom utf8 = XInternAtom(dpy, "UTF8_STRING", True);
    if (net_name != 0) {
        Atom actual = 0;
        int format = 0;
        unsigned long n = 0, after = 0;
        unsigned char* data = nullptr;
        if (XGetWindowProperty(dpy, win, net_name, 0, 1024, False, utf8,
                               &actual, &format, &n, &after, &data) == Success && data) {
            std::string title(reinterpret_cast<char*>(data), n);
            XFree(data);
            if (!title.empty())
                return title;
        }
    }
    char* name = nullptr;
    if (XFetchName(dpy, win, &name) && name) {
        std::string title(name);
        XFree(name);
        return title;
    }
    return "";
}

Window resolve_x11_window(Display* dpy, const std::string& query)
{
    if (query.empty())
        return 0;
    bool hex = query.rfind("0x", 0) == 0 || query.rfind("0X", 0) == 0;
    if (hex) {
        unsigned long id = std::strtoul(query.c_str(), nullptr, 16);
        return static_cast<Window>(id);
    }
    std::string needle = lower_copy(query);
    Window root = DefaultRootWindow(dpy);
    Atom client_list = XInternAtom(dpy, "_NET_CLIENT_LIST", True);
    std::vector<Window> candidates;
    if (client_list != 0) {
        Atom actual = 0;
        int format = 0;
        unsigned long n = 0, after = 0;
        unsigned char* data = nullptr;
        if (XGetWindowProperty(dpy, root, client_list, 0, 4096, False, XA_WINDOW,
                               &actual, &format, &n, &after, &data) == Success && data) {
            auto* wins = reinterpret_cast<Window*>(data);
            candidates.assign(wins, wins + n);
            XFree(data);
        }
    }
    if (candidates.empty()) {
        Window root_ret = 0, parent_ret = 0;
        Window* children = nullptr;
        unsigned int count = 0;
        if (XQueryTree(dpy, root, &root_ret, &parent_ret, &children, &count) && children) {
            candidates.assign(children, children + count);
            XFree(children);
        }
    }
    for (Window win : candidates) {
        XWindowAttributes attr{};
        if (!XGetWindowAttributes(dpy, win, &attr))
            continue;
        if (attr.map_state != IsViewable)
            continue;
        std::string title = x11_window_title(dpy, win);
        if (title.empty())
            continue;
        std::string lower = lower_copy(title);
        if (lower == "live-chat-overlay" || lower == "live chat studio")
            continue;
        if (lower.find(needle) != std::string::npos)
            return win;
    }
    return 0;
}

uint32_t x11_pixel_to_argb(XImage* img, int x, int y)
{
    unsigned long pixel = 0;
    if (img->bits_per_pixel == 32 && img->byte_order == LSBFirst) {
        auto* row = reinterpret_cast<uint32_t*>(img->data + y * img->bytes_per_line);
        pixel = row[x];
    } else {
        pixel = XGetPixel(img, x, y);
    }
    auto channel = [&](unsigned long mask) -> uint32_t {
        if (!mask)
            return 0;
        int shift = __builtin_ctzll(mask);
        unsigned long m = mask >> shift;
        int bits = 64 - __builtin_clzll(m);
        unsigned long v = (pixel & mask) >> shift;
        if (bits < 8)
            v = (v * 255ul) / ((1ul << bits) - 1ul);
        else if (bits > 8)
            v >>= (bits - 8);
        return static_cast<uint32_t>(v & 0xffu);
    };
    uint32_t r = channel(img->red_mask);
    uint32_t g = channel(img->green_mask);
    uint32_t b = channel(img->blue_mask);
    return 0xff000000u | (r << 16) | (g << 8) | b;
}

bool x11_image_to_frame(XImage* img)
{
    if (!img || img->width <= 0 || img->height <= 0)
        return false;
    g_frame.w = img->width;
    g_frame.h = img->height;
    g_frame.pixels.resize(static_cast<size_t>(img->width) * static_cast<size_t>(img->height));
    for (int y = 0; y < img->height; ++y) {
        uint32_t* dst = g_frame.pixels.data() + static_cast<size_t>(y) * img->width;
        for (int x = 0; x < img->width; ++x)
            dst[x] = x11_pixel_to_argb(img, x, y);
    }
    g_capture_ok = true;
    g_error.clear();
    request_render();
    return true;
}

bool capture_x11_region(Display* dpy, int x, int y, int w, int h)
{
    Window root = DefaultRootWindow(dpy);
    Window root_ret = 0, child = 0;
    int rx = 0, ry = 0;
    if (!XTranslateCoordinates(dpy, root, root, x, y, &rx, &ry, &child))
        return false;
    g_x11_error = false;
    XImage* img = XGetImage(dpy, root, x, y, static_cast<unsigned int>(w),
                            static_cast<unsigned int>(h), AllPlanes, ZPixmap);
    XSync(dpy, False);
    if (!img || g_x11_error) {
        if (img)
            XDestroyImage(img);
        return false;
    }
    bool ok = x11_image_to_frame(img);
    XDestroyImage(img);
    return ok;
}

bool capture_x11_window(Display* dpy, Window win)
{
    XWindowAttributes attr{};
    g_x11_error = false;
    if (!XGetWindowAttributes(dpy, win, &attr))
        return false;
    int w = attr.width;
    int h = attr.height;
    if (w <= 0 || h <= 0 || w > 8192 || h > 8192)
        return false;
    XImage* img = nullptr;
#ifdef HAVE_XCOMPOSITE
    if (g_x11.has_composite) {
        g_x11_error = false;
        Pixmap pm = XCompositeNameWindowPixmap(dpy, win);
        XSync(dpy, False);
        if (pm && !g_x11_error) {
            img = XGetImage(dpy, pm, 0, 0, static_cast<unsigned int>(w),
                            static_cast<unsigned int>(h), AllPlanes, ZPixmap);
            XSync(dpy, False);
            if (g_x11_error) {
                if (img)
                    XDestroyImage(img);
                img = nullptr;
            }
            XFreePixmap(dpy, pm);
        } else if (pm) {
            XFreePixmap(dpy, pm);
        }
    }
#endif
    if (!img) {
        g_x11_error = false;
        img = XGetImage(dpy, win, 0, 0, static_cast<unsigned int>(w),
                        static_cast<unsigned int>(h), AllPlanes, ZPixmap);
        XSync(dpy, False);
        if (g_x11_error) {
            if (img)
                XDestroyImage(img);
            img = nullptr;
        }
    }
    if (!img && attr.map_state == IsViewable) {
        // Last resort: capture the visible desktop rectangle at the window's
        // position (works when no compositor/redirect is active).
        int rx = 0, ry = 0;
        Window child = 0;
        if (XTranslateCoordinates(dpy, win, DefaultRootWindow(dpy), 0, 0, &rx, &ry, &child)) {
            g_x11_error = false;
            img = XGetImage(dpy, DefaultRootWindow(dpy), rx, ry,
                            static_cast<unsigned int>(w), static_cast<unsigned int>(h),
                            AllPlanes, ZPixmap);
            XSync(dpy, False);
            if (g_x11_error) {
                if (img)
                    XDestroyImage(img);
                img = nullptr;
            }
        }
    }
    if (!img)
        return false;
    bool ok = x11_image_to_frame(img);
    XDestroyImage(img);
    return ok;
}

bool tick_x11_capture(bool allow_window_on_wayland)
{
    Display* dpy = x11_pip_display();
    if (!dpy) {
        set_error("X11 display unavailable");
        return false;
    }
    const std::string trimmed = trim_copy(widget_pip_source);
    if (trimmed.rfind("region:", 0) == 0) {
        int x = 0, y = 0, w = 0, h = 0;
        if (!parse_region(trimmed, x, y, w, h)) {
            set_error("Invalid region (use region:x,y,w,h)");
            return false;
        }
        if (!capture_x11_region(dpy, x, y, w, h)) {
            set_error("Could not capture X11 region");
            return false;
        }
        return true;
    }
    if (trimmed == "screen" || trimmed == "output") {
        int w = DisplayWidth(dpy, DefaultScreen(dpy));
        int h = DisplayHeight(dpy, DefaultScreen(dpy));
        if (!capture_x11_region(dpy, 0, 0, w, h)) {
            set_error("Could not capture X11 screen");
            return false;
        }
        return true;
    }
    if (trimmed.rfind("window:", 0) == 0 || trimmed.rfind("x11:", 0) == 0 ||
        trimmed.rfind("hwnd:", 0) == 0 || trimmed.rfind("0x", 0) == 0) {
        if (!allow_window_on_wayland && x11_backend) {
            // fine
        }
        std::string query;
        if (trimmed.rfind("window:", 0) == 0)
            query = trim_copy(trimmed.substr(7));
        else if (trimmed.rfind("x11:", 0) == 0)
            query = trim_copy(trimmed.substr(4));
        else if (trimmed.rfind("hwnd:", 0) == 0)
            query = trim_copy(trimmed.substr(5));
        else
            query = trimmed;
        if (query.empty()) {
            set_error("Set a window title after window:");
            return false;
        }
        Window win = resolve_x11_window(dpy, query);
        if (!win) {
            set_error("Window not found: " + query);
            return false;
        }
        if (!capture_x11_window(dpy, win)) {
            set_error("Could not capture window: " + query);
            return false;
        }
        return true;
    }
    if (trimmed == "portal") {
        set_error("Use region:x,y,w,h on Wayland (portal capture is not enabled)");
        return false;
    }
    set_error("Set a capture source (region:x,y,w,h or window:Title)");
    return false;
}
#else
typedef void Display;
Display* x11_pip_display() { return nullptr; }
bool tick_x11_capture(bool) { set_error("X11 backend is not available"); return false; }
#endif // HAVE_X11

// Wayland wlr-screencopy output/region capture.
struct WlPipBuffer {
    wl_buffer* buffer = nullptr;
    void* map = nullptr;
    size_t size = 0;
    int w = 0;
    int h = 0;
    int stride = 0;
    uint32_t format = 0;
};

WlPipBuffer g_wl_buf;

void destroy_wl_buffer()
{
    if (g_wl_buf.buffer) {
        wl_buffer_destroy(g_wl_buf.buffer);
        g_wl_buf.buffer = nullptr;
    }
    if (g_wl_buf.map && g_wl_buf.map != MAP_FAILED)
        munmap(g_wl_buf.map, g_wl_buf.size);
    g_wl_buf.map = nullptr;
    g_wl_buf.size = 0;
    g_wl_buf.w = g_wl_buf.h = g_wl_buf.stride = 0;
}

bool ensure_wl_buffer(int w, int h, int stride, uint32_t format)
{
    if (g_wl_buf.buffer && g_wl_buf.w == w && g_wl_buf.h == h &&
        g_wl_buf.stride == stride && g_wl_buf.format == format)
        return true;
    destroy_wl_buffer();
    if (!shm || w <= 0 || h <= 0 || stride <= 0)
        return false;
    size_t size = static_cast<size_t>(stride) * static_cast<size_t>(h);
    int fd = memfd_create("live-chat-pip", MFD_CLOEXEC);
    if (fd < 0)
        return false;
    if (ftruncate(fd, static_cast<off_t>(size)) < 0) {
        close(fd);
        return false;
    }
    void* map = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (map == MAP_FAILED) {
        close(fd);
        return false;
    }
    wl_shm_pool* pool = wl_shm_create_pool(shm, fd, static_cast<int>(size));
    wl_buffer* buffer = wl_shm_pool_create_buffer(
        pool, 0, w, h, stride, static_cast<wl_shm_format>(format));
    wl_shm_pool_destroy(pool);
    close(fd);
    if (!buffer) {
        munmap(map, size);
        return false;
    }
    g_wl_buf = WlPipBuffer{buffer, map, size, w, h, stride, format};
    return true;
}

struct WlCopyCtx {
    bool have_fmt = false;
    uint32_t format = 0;
    int w = 0;
    int h = 0;
    int stride = 0;
    bool y_invert = false;
    bool ready = false;
    bool failed = false;
};

void sc_buffer(void* data, zwlr_screencopy_frame_v1*, uint32_t format,
               uint32_t width, uint32_t height, uint32_t stride)
{
    auto* ctx = static_cast<WlCopyCtx*>(data);
    if (!ctx || ctx->have_fmt)
        return;
    if (format != WL_SHM_FORMAT_XRGB8888 && format != WL_SHM_FORMAT_ARGB8888)
        return;
    ctx->have_fmt = true;
    ctx->format = format;
    ctx->w = static_cast<int>(width);
    ctx->h = static_cast<int>(height);
    ctx->stride = static_cast<int>(stride);
}

void sc_flags(void* data, zwlr_screencopy_frame_v1*, uint32_t flags)
{
    auto* ctx = static_cast<WlCopyCtx*>(data);
    if (ctx)
        ctx->y_invert = (flags & ZWLR_SCREENCOPY_FRAME_V1_FLAGS_Y_INVERT) != 0;
}

void sc_ready(void* data, zwlr_screencopy_frame_v1*, uint32_t, uint32_t, uint32_t)
{
    auto* ctx = static_cast<WlCopyCtx*>(data);
    if (ctx)
        ctx->ready = true;
}

void sc_failed(void* data, zwlr_screencopy_frame_v1*)
{
    auto* ctx = static_cast<WlCopyCtx*>(data);
    if (ctx)
        ctx->failed = true;
}

void sc_damage(void*, zwlr_screencopy_frame_v1*, uint32_t, uint32_t, uint32_t, uint32_t) {}
void sc_linux_dmabuf(void*, zwlr_screencopy_frame_v1*, uint32_t, uint32_t, uint32_t) {}
void sc_buffer_done(void*, zwlr_screencopy_frame_v1*) {}

const zwlr_screencopy_frame_v1_listener kFrameListener = {
    sc_buffer,
    sc_flags,
    sc_ready,
    sc_failed,
    sc_damage,
    sc_linux_dmabuf,
    sc_buffer_done,
};

bool tick_wayland_capture()
{
    if (!display || !shm || !screencopy_manager) {
        set_error("Wayland capture unavailable: compositor lacks wlr-screencopy");
        return false;
    }
    wl_output* target = output;
    if (!target) {
        for (auto& info : outputs) {
            if (info && info->output) {
                target = info->output;
                break;
            }
        }
    }
    if (!target) {
        set_error("Wayland capture unavailable: no output");
        return false;
    }
    const std::string trimmed = trim_copy(widget_pip_source);
    int x = 0, y = 0, w = output_w, h = output_h;
    if (trimmed == "screen" || trimmed == "output") {
        // full selected output
    } else if (trimmed.rfind("region:", 0) == 0) {
        if (!parse_region(trimmed, x, y, w, h)) {
            set_error("Invalid region (use region:x,y,w,h)");
            return false;
        }
    } else if (trimmed.rfind("window:", 0) == 0 || trimmed.rfind("x11:", 0) == 0) {
        // Best-effort: capture an XWayland window with the X11 backend if a
        // DISPLAY is available; native Wayland windows need region capture.
        if (tick_x11_capture(true)) {
            set_error("");
            return true;
        }
        return false;
    } else {
        set_error("Wayland: use region:x,y,w,h or window:Title (XWayland)");
        return false;
    }
    WlCopyCtx ctx;
    zwlr_screencopy_frame_v1* frame =
        zwlr_screencopy_manager_v1_capture_output_region(
            screencopy_manager, 0, target, x, y, w, h);
    if (!frame) {
        set_error("Could not start Wayland capture");
        return false;
    }
    zwlr_screencopy_frame_v1_add_listener(frame, &kFrameListener, &ctx);
    if (wl_display_roundtrip(display) < 0) {
        zwlr_screencopy_frame_v1_destroy(frame);
        set_error("Wayland display disconnected");
        return false;
    }
    if (!ctx.have_fmt) {
        zwlr_screencopy_frame_v1_destroy(frame);
        set_error("Wayland capture: no supported shm buffer format");
        return false;
    }
    if (!ensure_wl_buffer(ctx.w, ctx.h, ctx.stride, ctx.format)) {
        zwlr_screencopy_frame_v1_destroy(frame);
        set_error("Could not allocate Wayland capture buffer");
        return false;
    }
    zwlr_screencopy_frame_v1_copy(frame, g_wl_buf.buffer);
    for (int guard = 0; guard < 16 && !ctx.ready && !ctx.failed; ++guard) {
        if (wl_display_roundtrip(display) < 0) {
            ctx.failed = true;
            break;
        }
    }
    zwlr_screencopy_frame_v1_destroy(frame);
    if (!ctx.ready || ctx.failed) {
        set_error("Wayland capture failed");
        return false;
    }
    auto* src = static_cast<const uint32_t*>(g_wl_buf.map);
    if (!src) {
        set_error("Wayland capture buffer is empty");
        return false;
    }
    g_frame.w = ctx.w;
    g_frame.h = ctx.h;
    g_frame.pixels.resize(static_cast<size_t>(ctx.w) * static_cast<size_t>(ctx.h));
    int stride_px = ctx.stride / 4;
    for (int row = 0; row < ctx.h; ++row) {
        int src_row = ctx.y_invert ? (ctx.h - 1 - row) : row;
        const uint32_t* s = src + static_cast<size_t>(src_row) * stride_px;
        uint32_t* d = g_frame.pixels.data() + static_cast<size_t>(row) * ctx.w;
        for (int col = 0; col < ctx.w; ++col)
            d[col] = 0xff000000u | (s[col] & 0x00ffffffu);
    }
    g_capture_ok = true;
    g_error.clear();
    request_render();
    return true;
}

void load_wayland_state()
{
    destroy_wl_buffer();
}

bool tick_linux()
{
    if (x11_backend)
        return tick_x11_capture(false);
    std::string trimmed = trim_copy(widget_pip_source);
    if (trimmed.rfind("window:", 0) == 0 || trimmed.rfind("x11:", 0) == 0 ||
        trimmed.rfind("hwnd:", 0) == 0) {
        bool ok = tick_x11_capture(true);
        if (!ok && trimmed.rfind("window:", 0) == 0) {
            set_error("Wayland: window capture by title needs an XWayland/X11 window. "
                      "Native Wayland windows cannot be selected; use region:x,y,w,h "
                      "while the window is visible, or video:path.");
        }
        return ok;
    }
    return tick_wayland_capture();
}

#endif // _WIN32

struct PipControlsLayout {
    ButtonRect play;
    ButtonRect back;
    ButtonRect fwd;
    double bar_x = 0.0;
    double bar_y = 0.0;
    double bar_w = 0.0;
    double bar_h = 0.0;
    double seek_x = 0.0;
    double seek_y = 0.0;
    double seek_w = 0.0;
    double time_x = 0.0;
    double dur_x = 0.0;
    double time_w = 0.0;
    double cy = 0.0;
    bool show_seek = false;
};

PipControlsLayout pip_controls_layout(double pad, double scale)
{
    PipControlsLayout l;
    l.bar_x = pad;
    l.bar_h = std::max(30.0, 42.0 * scale);
    l.bar_y = std::max(pad, static_cast<double>(geom.h) - pad - l.bar_h);
    l.bar_w = std::max(80.0, static_cast<double>(geom.w) - pad * 2.0);
    l.cy = l.bar_y + l.bar_h * 0.5;
    double btn = std::clamp(l.bar_h - 8.0 * scale, 20.0, 30.0 * scale);
    double x = l.bar_x + 8.0 * scale;
    l.play = {x, l.cy - btn * 0.5, btn, btn};
    x += btn + 4.0 * scale;
    l.back = {x, l.cy - btn * 0.5, btn, btn};
    x += btn + 4.0 * scale;
    l.fwd = {x, l.cy - btn * 0.5, btn, btn};
    x += btn + 8.0 * scale;
    l.time_w = std::max(32.0, 48.0 * scale);
    l.time_x = x;
    x += l.time_w;
    l.show_seek = g_video_duration > 0.1;
    double dur_w = l.show_seek ? l.time_w : 0.0;
    l.seek_x = x;
    l.seek_w = std::max(0.0, l.bar_x + l.bar_w - 8.0 * scale - dur_w - x);
    l.dur_x = l.bar_x + l.bar_w - 8.0 * scale - l.time_w;
    l.seek_y = l.cy;
    if (l.seek_w < 12.0)
        l.show_seek = false;
    return l;
}

std::string format_media_time(double seconds)
{
    int total = std::max(0, static_cast<int>(std::floor(seconds + 0.001)));
    int h = total / 3600;
    int m = (total % 3600) / 60;
    int s = total % 60;
    char buf[32];
    if (h > 0)
        std::snprintf(buf, sizeof(buf), "%d:%02d:%02d", h, m, s);
    else
        std::snprintf(buf, sizeof(buf), "%d:%02d", m, s);
    return buf;
}

bool pip_point_in(double x, double y, const ButtonRect& r)
{
    return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h;
}

void draw_centered_media_label(cairo_t* cr, const std::string& text,
                               const ButtonRect& r, double px, double alpha)
{
    double scale = overlay_cfg.scale;
    double max_w = std::max(8.0, r.w - 9.0 * scale);
    double max_h = std::max(8.0, r.h - 9.0 * scale);
    int font_pt = std::max(6, static_cast<int>(std::lround(px)));
    PangoLayout* layout = pango_cairo_create_layout(cr);
    PangoFontDescription* desc = pango_font_description_new();
    pango_font_description_set_family(desc, "Sans");
    pango_font_description_set_weight(desc, PANGO_WEIGHT_BOLD);
    pango_layout_set_text(layout, text.c_str(), -1);
    int tw = 0, th = 0;
    for (; font_pt >= 5; --font_pt) {
        pango_font_description_set_size(desc, font_pt * PANGO_SCALE);
        pango_layout_set_font_description(layout, desc);
        pango_layout_get_pixel_size(layout, &tw, &th);
        if (tw <= max_w && th <= max_h)
            break;
    }
    pango_font_description_free(desc);
    double cx = r.x + r.w * 0.5;
    double cy = r.y + r.h * 0.5;
    double tx = cx - tw * 0.5;
    double ty = cy - th * 0.5;
    cairo_set_source_rgba(cr, 0.97, 0.97, 0.99, alpha);
    cairo_move_to(cr, tx, ty);
    pango_cairo_show_layout(cr, layout);
    g_object_unref(layout);
}

void seek_video_to(double target)
{
    if (!g_is_video)
        return;
    double duration = g_video_duration;
    if (duration > 0.0)
        target = std::clamp(target, 0.0, std::max(0.0, duration - 0.05));
    else
        target = std::max(0.0, target);
    std::fprintf(stderr, "[widget] video seek -> %.2fs\n", target);
    bool was_paused = g_paused;
    stop_video_process();
    g_video_eof = false;
    g_video_pending_seek = target;
    g_video_has_pending_seek = true;
    g_video_position = target;
    g_video_frames_decoded = 0;
    g_video_seek_preview = was_paused;
    g_last_capture = {};
    start_video_process();
    if (was_paused && g_video_started)
        g_video_seek_preview = true;
    request_render();
}

void seek_video_relative(double delta)
{
    if (!g_is_video)
        return;
    double cur = current_video_position();
    double target = cur + delta;
    if (g_video_duration > 0.0) {
        if (target >= g_video_duration)
            target = g_video_loop ? 0.0 : std::max(0.0, g_video_duration - 0.05);
        if (target < 0.0)
            target = 0.0;
    } else {
        target = std::max(0.0, target);
    }
    g_pip_seeking = false;
    seek_video_to(target);
}

} // namespace

// ---------------------------------------------------------------------------
// Embedded video API
// ---------------------------------------------------------------------------

void pip_shutdown()
{
    stop_video_process();
}

void pip_load_config()
{
    stop_video_process();
    g_paused = false;
    widget_pip_paused = false;
    g_frame = PipFrame{};
    g_error.clear();
    g_capture_ok = false;
    g_source_seen = widget_pip_source;
    g_is_video = widget_mode && widget_type == "video" &&
                 !trim_copy(widget_pip_source).empty();
    g_video_duration = 0.0;
    g_video_position = 0.0;
    g_video_pending_seek = 0.0;
    g_video_has_pending_seek = false;
    g_video_loop = true;
    g_video_frames_decoded = 0;
    g_video_aspect = 0.0;
    g_video_aspect_applied = false;
    g_video_seek_preview = false;
    g_pip_seeking = false;
    g_pip_seek_fraction = 0.0;
    g_last_capture = {};
#ifdef _WIN32
    load_windows_state();
#else
    load_wayland_state();
#endif
}

void pip_tick()
{
    if (!widget_mode || widget_type != "video")
        return;
    bool preview_while_paused = g_is_video && g_paused && g_video_seek_preview;
    if (g_paused && !preview_while_paused)
        return;
    auto now = std::chrono::steady_clock::now();
    auto interval = g_is_video ? std::chrono::milliseconds(35) : kCaptureInterval;
    if (g_last_capture.time_since_epoch().count() != 0 &&
        now - g_last_capture < interval)
        return;
    g_last_capture = now;
    if (widget_pip_source != g_source_seen) {
        pip_load_config();
        if (!g_is_video)
            g_source_seen = widget_pip_source;
    }
    if (!g_is_video) {
        set_error("Embedded video: set a local video path or direct URL in Studio");
        return;
    }
    if (g_is_video) {
        if (!g_video_started && !g_video_eof)
            start_video_process();
        if (!g_paused || preview_while_paused) {
            read_video_process();
            if (g_paused && g_video_frames_decoded > 0)
                g_video_seek_preview = false;
        }
        return;
    }
#ifdef _WIN32
    tick_windows();
#else
    tick_linux();
#endif
}

int pip_timeout_ms()
{
    if (!widget_mode || widget_type != "video")
        return -1;
    if (g_paused)
        return (g_is_video && g_video_seek_preview) ? 40 : 500;
    return g_is_video ? 40 : 110;
}

void pip_draw_frame(cairo_t* cr, int x, int y, int w, int h, double opacity,
                    const std::string& fit)
{
    if (w <= 0 || h <= 0)
        return;
    cairo_save(cr);
    rounded_rect(cr, x, y, w, h, std::max(0.0, widget_corner_radius * overlay_cfg.scale));
    cairo_clip(cr);
    if (g_frame.w > 0 && g_frame.h > 0 && !g_frame.pixels.empty()) {
        double sx = static_cast<double>(w) / g_frame.w;
        double sy = static_cast<double>(h) / g_frame.h;
        double s = fit == "contain" ? std::min(sx, sy) : std::max(sx, sy);
        double dw = g_frame.w * s;
        double dh = g_frame.h * s;
        double dx = x + (w - dw) * 0.5;
        double dy = y + (h - dh) * 0.5;
        cairo_surface_t* surf = cairo_image_surface_create_for_data(
            reinterpret_cast<unsigned char*>(g_frame.pixels.data()),
            CAIRO_FORMAT_ARGB32, g_frame.w, g_frame.h, g_frame.w * 4);
        cairo_pattern_t* pat = cairo_pattern_create_for_surface(surf);
        cairo_pattern_set_filter(pat, CAIRO_FILTER_BILINEAR);
        cairo_pattern_set_extend(pat, CAIRO_EXTEND_PAD);
        cairo_translate(cr, dx, dy);
        cairo_scale(cr, dw / g_frame.w, dh / g_frame.h);
        cairo_set_source(cr, pat);
        cairo_paint_with_alpha(cr, std::clamp(opacity, 0.0, 1.0));
        cairo_pattern_destroy(pat);
        cairo_surface_destroy(surf);
    } else {
        std::string msg;
        if (widget_pip_source.empty())
            msg = "Embedded video: set a local video path or direct URL in Studio";
        else if (!g_error.empty())
            msg = g_error;
        else
            msg = "Starting video...";
        draw_plain_text(cr, msg, x + 8, y + 8, std::max(10, w - 16), "Sans 10",
                        0.90, 0.92, 0.97, 0.88);
    }
    cairo_restore(cr);
}

void widget_toggle_pip_pause()
{
    if (!widget_mode || widget_type != "video")
        return;
    if (g_is_video) {
        if (g_video_eof) {
            pip_load_config();
            g_paused = false;
            widget_pip_paused = false;
            g_last_capture = {};
            request_render();
            return;
        }
        if (!g_paused) {
            g_video_position = current_video_position();
            g_video_clock_running = false;
            g_paused = true;
        } else {
            g_paused = false;
            g_video_clock_start = std::chrono::steady_clock::now();
            g_video_clock_running = g_video_started && !g_video_eof;
            g_video_seek_preview = false;
            g_last_capture = {};
        }
    } else {
        g_paused = !g_paused;
        if (!g_paused)
            g_last_capture = {};
    }
    widget_pip_paused = g_paused;
    request_render();
}

void widget_toggle_pip_loop()
{
    if (!widget_mode)
        return;
    widget_pip_loop = !widget_pip_loop;
    set_widget_field("video_loop", widget_pip_loop ? "true" : "false");
    if (pip_is_video()) {
        g_paused = false;
        widget_pip_paused = false;
        pip_load_config();
    }
    request_render();
}

void widget_pip_reload()
{
    g_paused = false;
    widget_pip_paused = false;
    pip_load_config();
    request_render();
}

bool pip_is_video()
{
    return widget_mode && widget_type == "video" && g_is_video;
}

double pip_video_aspect()
{
    if (!pip_is_video())
        return 0.0;
    return g_video_aspect;
}

void pip_draw_media_controls(cairo_t* cr, int pad, double scale)
{
    if (!pip_is_video() || !interactive)
        return;
    PipControlsLayout l = pip_controls_layout(pad, scale);
    rounded_rect(cr, l.bar_x, l.bar_y, l.bar_w, l.bar_h, 10.0 * scale);
    cairo_set_source_rgba(cr, 0.04, 0.05, 0.08, 0.78);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.16);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);

    auto draw_button_bg = [&](const ButtonRect& r) {
        rounded_rect(cr, r.x, r.y, r.w, r.h, r.w * 0.28);
        cairo_set_source_rgba(cr, 0.20, 0.21, 0.27, 0.94);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.24);
        cairo_set_line_width(cr, 1.0);
        cairo_stroke(cr);
    };
    draw_button_bg(l.play);
    draw_button_bg(l.back);
    draw_button_bg(l.fwd);
    cairo_set_source_rgba(cr, 0.97, 0.97, 0.99, 0.98);
    double pcx = l.play.x + l.play.w * 0.5;
    double pcy = l.play.y + l.play.h * 0.5;
    double arm = l.play.w * 0.20;
    if (g_paused || g_video_eof) {
        cairo_move_to(cr, pcx - arm * 0.7, pcy - arm);
        cairo_line_to(cr, pcx + arm, pcy);
        cairo_line_to(cr, pcx - arm * 0.7, pcy + arm);
        cairo_close_path(cr);
        cairo_fill(cr);
    } else {
        double bw = arm * 0.75;
        cairo_rectangle(cr, pcx - arm, pcy - arm, bw, arm * 2.0);
        cairo_rectangle(cr, pcx + arm - bw, pcy - arm, bw, arm * 2.0);
        cairo_fill(cr);
    }
    double label_pt = std::clamp(7.0 * scale, 5.5, 9.0);
    draw_centered_media_label(cr, "-10", l.back, label_pt, 0.98);
    draw_centered_media_label(cr, "+10", l.fwd, label_pt, 0.98);

    double shown_pos = g_pip_seeking
                           ? g_pip_seek_fraction * g_video_duration
                           : current_video_position();
    char font[32];
    std::snprintf(font, sizeof(font), "Sans %d",
                  std::max(8, static_cast<int>(std::lround(9.0 * scale))));
    draw_plain_text(cr, format_media_time(shown_pos),
                    static_cast<int>(std::lround(l.time_x)),
                    static_cast<int>(std::lround(l.cy - 7.0 * scale)), 0,
                    font, 0.95, 0.96, 0.99, 0.94);
    if (l.show_seek) {
        double fraction = g_video_duration > 0.1
                              ? std::clamp(shown_pos / g_video_duration, 0.0, 1.0)
                              : 0.0;
        if (g_pip_seeking)
            fraction = g_pip_seek_fraction;
        double track_h = std::max(3.0, 4.0 * scale);
        rounded_rect(cr, l.seek_x, l.seek_y - track_h * 0.5, l.seek_w, track_h,
                     track_h * 0.5);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.28);
        cairo_fill(cr);
        double fill_w = l.seek_w * fraction;
        if (fill_w > 0.5) {
            rounded_rect(cr, l.seek_x, l.seek_y - track_h * 0.5,
                         std::max(track_h, fill_w), track_h, track_h * 0.5);
            cairo_set_source_rgba(cr, 1.0, 0.20, 0.26, 0.98);
            cairo_fill(cr);
        }
        double thumb_r = (g_pip_seeking ? 7.5 : 5.5) * scale;
        cairo_arc(cr, l.seek_x + fill_w, l.seek_y, thumb_r, 0.0, 2.0 * M_PI);
        cairo_set_source_rgba(cr, 0.98, 0.98, 1.0, 1.0);
        cairo_fill(cr);
        draw_plain_text_right(cr, format_media_time(g_video_duration),
                              static_cast<int>(std::lround(l.dur_x)),
                              static_cast<int>(std::lround(l.cy - 7.0 * scale)),
                              static_cast<int>(std::lround(l.time_w)), font,
                              0.95, 0.96, 0.99, 0.94);
    }
}

bool pip_pointer_press(double x, double y)
{
    if (!pip_is_video() || !interactive)
        return false;
    double scale = overlay_cfg.scale;
    double pad = std::max(8.0, static_cast<double>(std::lround(14.0 * scale)));
    PipControlsLayout l = pip_controls_layout(pad, scale);
    if (pip_point_in(x, y, l.play)) {
        widget_toggle_pip_pause();
        return true;
    }
    if (pip_point_in(x, y, l.back)) {
        seek_video_relative(-10.0);
        return true;
    }
    if (pip_point_in(x, y, l.fwd)) {
        seek_video_relative(10.0);
        return true;
    }
    if (l.show_seek && l.seek_w > 0.0 &&
        x >= l.seek_x - 6.0 * scale && x <= l.seek_x + l.seek_w + 6.0 * scale &&
        y >= l.seek_y - 14.0 * scale && y <= l.seek_y + 14.0 * scale) {
        g_pip_seeking = true;
        g_pip_seek_fraction = std::clamp((x - l.seek_x) / l.seek_w, 0.0, 1.0);
        request_render();
        return true;
    }
    return false;
}

bool pip_pointer_motion(double x, double y)
{
    (void)y;
    if (!g_pip_seeking || !pip_is_video())
        return false;
    double scale = overlay_cfg.scale;
    double pad = std::max(8.0, static_cast<double>(std::lround(14.0 * scale)));
    PipControlsLayout l = pip_controls_layout(pad, scale);
    if (l.seek_w <= 0.0)
        return false;
    g_pip_seek_fraction = std::clamp((x - l.seek_x) / l.seek_w, 0.0, 1.0);
    request_render();
    return true;
}

bool pip_pointer_release()
{
    if (!g_pip_seeking)
        return false;
    g_pip_seeking = false;
    double duration = g_video_duration;
    double target = duration > 0.0 ? g_pip_seek_fraction * duration : 0.0;
    request_render();
    seek_video_to(target);
    return true;
}

bool pip_seek_dragging()
{
    return g_pip_seeking;
}

void widget_toggle_privacy()
{
    if (!widget_mode)
        return;
    widget_privacy = !widget_privacy;
    set_widget_field("privacy", widget_privacy ? "true" : "false");
    apply_widget_layer();
    request_render();
}

void widget_set_layer(const std::string& layer)
{
    if (!widget_mode)
        return;
    std::string v = lower_copy(trim_copy(layer));
    if (v != "overlay" && v != "top" && v != "bottom" && v != "background")
        return;
    widget_layer = v;
    set_widget_field("layer", widget_layer);
    apply_widget_layer();
    request_render();
}

void apply_widget_layer()
{
#ifdef _WIN32
    win32_apply_widget_layer();
#else
    if (x11_backend) {
#ifdef HAVE_X11
        x11_apply_widget_layer();
#endif
    } else {
        wayland_apply_widget_layer();
    }
#endif
}
