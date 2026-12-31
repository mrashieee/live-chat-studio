// Copyright (c) 2026 Muhammad Rashid K
#include "overlay.hpp"

#ifdef _WIN32

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <vector>

namespace {

constexpr wchar_t kWindowClass[] = L"LiveChatOverlayWindow";

struct WinOutput {
    HMONITOR monitor = nullptr;
    RECT rect{};
    std::string name;
    bool primary = false;
};

HWND g_hwnd = nullptr;
HDC g_memdc = nullptr;
HBITMAP g_dib = nullptr;
HGDIOBJ g_old_dib = nullptr;
void* g_dib_bits = nullptr;
int g_dib_w = 0;
int g_dib_h = 0;
int g_out_x = 0;
int g_out_y = 0;
int g_scale = 1;
bool g_mapped = false;

static int env_scale(const char* name)
{
    const char* value = std::getenv(name);
    if (!value || !*value)
        return 0;
    char* end = nullptr;
    long n = std::strtol(value, &end, 10);
    if (end == value || *end != '\0')
        return 0;
    return static_cast<int>(std::clamp<long>(n, 1, 4));
}

static void enable_dpi_awareness()
{
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32) {
        using SetContextFn = BOOL(WINAPI*)(void*);
        auto fn = reinterpret_cast<SetContextFn>(
            GetProcAddress(user32, "SetProcessDpiAwarenessContext"));
        if (fn) {
            // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 == (HANDLE)-4
            if (fn(reinterpret_cast<void*>(-4)))
                return;
        }
    }
    SetProcessDPIAware();
}

static int detect_scale(HMONITOR monitor)
{
    if (int s = env_scale("LIVE_CHAT_OVERLAY_WIN_SCALE"))
        return s;
    if (int s = env_scale("GDK_SCALE"))
        return s;
    UINT dpi = 96;
    HMODULE shcore = LoadLibraryW(L"shcore.dll");
    if (shcore) {
        using GetDpiForMonitorFn = HRESULT(WINAPI*)(HMONITOR, int, UINT*, UINT*);
        auto fn = reinterpret_cast<GetDpiForMonitorFn>(
            GetProcAddress(shcore, "GetDpiForMonitor"));
        if (fn) {
            UINT dx = 96, dy = 96;
            if (SUCCEEDED(fn(monitor, 0, &dx, &dy)) && dx > 0)
                dpi = dx;
        }
        FreeLibrary(shcore);
    }
    if (dpi == 96) {
        HDC dc = GetDC(nullptr);
        if (dc) {
            int d = GetDeviceCaps(dc, LOGPIXELSX);
            if (d > 0)
                dpi = static_cast<UINT>(d);
            ReleaseDC(nullptr, dc);
        }
    }
    int s = static_cast<int>(std::lround(static_cast<double>(dpi) / 96.0));
    return std::clamp(s, 1, 4);
}

static BOOL CALLBACK enum_monitor_proc(HMONITOR monitor, HDC, LPRECT, LPARAM lparam)
{
    auto* outputs = reinterpret_cast<std::vector<WinOutput>*>(lparam);
    MONITORINFOEXA info{};
    info.cbSize = sizeof(info);
    if (GetMonitorInfoA(monitor, &info)) {
        WinOutput out;
        out.monitor = monitor;
        out.rect = info.rcMonitor;
        out.name = info.szDevice;
        out.primary = (info.dwFlags & MONITORINFOF_PRIMARY) != 0;
        outputs->push_back(std::move(out));
    }
    return TRUE;
}

static void release_dib()
{
    if (g_memdc && g_old_dib) {
        SelectObject(g_memdc, g_old_dib);
        g_old_dib = nullptr;
    }
    if (g_dib) {
        DeleteObject(g_dib);
        g_dib = nullptr;
    }
    if (g_memdc) {
        DeleteDC(g_memdc);
        g_memdc = nullptr;
    }
    g_dib_bits = nullptr;
    g_dib_w = g_dib_h = 0;
}

static bool ensure_dib(int w, int h)
{
    if (g_memdc && g_dib_bits && g_dib_w == w && g_dib_h == h)
        return true;
    release_dib();
    if (w <= 0 || h <= 0)
        return false;
    g_memdc = CreateCompatibleDC(nullptr);
    if (!g_memdc)
        return false;
    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h; // top-down DIB
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    g_dib = CreateDIBSection(g_memdc, &bmi, DIB_RGB_COLORS, &g_dib_bits, nullptr, 0);
    if (!g_dib || !g_dib_bits) {
        release_dib();
        return false;
    }
    g_old_dib = SelectObject(g_memdc, g_dib);
    g_dib_w = w;
    g_dib_h = h;
    return true;
}

static void apply_click_through_style()
{
    if (!g_hwnd)
        return;
    LONG_PTR ex = GetWindowLongPtrW(g_hwnd, GWL_EXSTYLE);
    if (interactive)
        ex &= ~static_cast<LONG_PTR>(WS_EX_TRANSPARENT);
    else
        ex |= static_cast<LONG_PTR>(WS_EX_TRANSPARENT);
    SetWindowLongPtrW(g_hwnd, GWL_EXSTYLE, ex);
    SetWindowPos(g_hwnd, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

static void apply_window_bounds()
{
    if (!g_hwnd)
        return;
    int x = g_out_x + geom.x * g_scale;
    int y = g_out_y + geom.y * g_scale;
    int w = std::max(1, geom.w * g_scale);
    int h = std::max(1, geom.h * g_scale);
    SetWindowPos(g_hwnd, HWND_TOPMOST, x, y, w, h,
                 SWP_NOACTIVATE | SWP_NOOWNERZORDER);
}

static void start_drag(DragMode mode)
{
    drag = mode;
    drag_start_geom = geom;
    if (mode == DragMode::Resize)
        drag_resize_corner = detect_resize_corner(geom, pointer_x, pointer_y);
    POINT pt{};
    GetCursorPos(&pt);
    drag_start_px = static_cast<double>(pt.x - g_out_x) / g_scale;
    drag_start_py = static_cast<double>(pt.y - g_out_y) / g_scale;
    if (g_hwnd)
        SetCapture(g_hwnd);
    request_render();
}

static void end_drag()
{
    if (drag == DragMode::None)
        return;
    drag = DragMode::None;
    if (g_hwnd)
        ReleaseCapture();
    save_geometry();
    request_render();
}

static void handle_button_press(bool left, int x_phys, int y_phys)
{
    if (!interactive)
        return;
    pointer_x = x_phys / g_scale;
    pointer_y = y_phys / g_scale;
    if (left && point_in_rect(pointer_x, pointer_y, close_button_rect())) {
        g_running = 0;
        return;
    }
    if (left && point_in_rect(pointer_x, pointer_y, opacity_plus_rect())) {
        adjust_background_opacity(0.05);
        return;
    }
    if (left && point_in_rect(pointer_x, pointer_y, opacity_minus_rect())) {
        adjust_background_opacity(-0.05);
        return;
    }
    if (widget_mode && left && widget_has_primary_controls() &&
        point_in_rect(pointer_x, pointer_y, widget_btn1_rect())) {
        if (widget_type == "counter")
            widget_decrement();
        else if (widget_type == "stopwatch")
            widget_toggle_stopwatch();
        else if (widget_type == "countdown")
            widget_toggle_countdown();
        else if (widget_type == "video")
            widget_toggle_pip_pause();
        return;
    }
    if (widget_mode && left && widget_has_primary_controls() &&
        point_in_rect(pointer_x, pointer_y, widget_btn2_rect())) {
        if (widget_type == "counter")
            widget_increment();
        else if (widget_type == "stopwatch")
            widget_reset_stopwatch();
        else if (widget_type == "countdown")
            widget_reset_countdown();
        else if (widget_type == "video")
            widget_toggle_privacy();
        return;
    }
    if (widget_mode && left && pip_is_video() &&
        pip_pointer_press(pointer_x, pointer_y)) {
        if (pip_seek_dragging() && g_hwnd)
            SetCapture(g_hwnd);
        return;
    }
    if (drag != DragMode::None)
        return;
    if (left) {
        start_drag(DragMode::Move);
    } else {
        start_drag(DragMode::Resize);
    }
}

static void handle_motion(int x_phys, int y_phys)
{
    pointer_x = x_phys / g_scale;
    pointer_y = y_phys / g_scale;
    if (widget_mode && interactive && pip_is_video() &&
        pip_pointer_motion(pointer_x, pointer_y))
        request_render();
    if (!interactive || drag == DragMode::None || !g_hwnd)
        return;
    POINT pt{};
    GetCursorPos(&pt);
    double lx = static_cast<double>(pt.x - g_out_x) / g_scale;
    double ly = static_cast<double>(pt.y - g_out_y) / g_scale;
    if (drag == DragMode::Move) {
        int new_x = drag_start_geom.x + static_cast<int>(std::lround(lx - drag_start_px));
        int new_y = drag_start_geom.y + static_cast<int>(std::lround(ly - drag_start_py));
        new_x = std::clamp(new_x, 0, std::max(0, output_w - 60));
        new_y = std::clamp(new_y, 0, std::max(0, output_h - 40));
        if (new_x != geom.x || new_y != geom.y) {
            geom.x = new_x;
            geom.y = new_y;
            apply_window_bounds();
            request_render();
        }
    } else if (drag == DragMode::Resize) {
        Geometry ng;
        compute_resize_geometry(drag_start_geom, drag_resize_corner,
                                lx - drag_start_px, ly - drag_start_py,
                                pip_video_aspect(), ng);
        if (ng.x != geom.x || ng.y != geom.y || ng.w != geom.w || ng.h != geom.h) {
            geom = ng;
            apply_window_bounds();
            request_render();
        }
    }
}

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_LBUTTONDOWN:
        handle_button_press(true, static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp)));
        return 0;
    case WM_RBUTTONDOWN:
        handle_button_press(false, static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp)));
        return 0;
    case WM_LBUTTONUP: {
        bool pip_released = widget_mode && pip_pointer_release();
        end_drag();
        if (pip_released) {
            if (g_hwnd)
                ReleaseCapture();
            request_render();
        }
        return 0;
    }
    case WM_RBUTTONUP:
        end_drag();
        return 0;
    case WM_MOUSEMOVE:
        handle_motion(static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp)));
        return 0;
    case WM_MOUSEWHEEL:
        if (interactive) {
            short delta = static_cast<short>(HIWORD(wp));
            double notches = static_cast<double>(delta) / WHEEL_DELTA;
            scroll_offset = std::max(0.0, scroll_offset - notches * 28.0);
            request_render();
        }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_CLOSE:
    case WM_DESTROY:
        g_running = 0;
        return 0;
    default:
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

static void pump_messages()
{
    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

static void maybe_render_win32()
{
    if (!render_requested)
        return;
    auto now = std::chrono::steady_clock::now();
    bool first = last_render_time.time_since_epoch().count() == 0;
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_render_time);
    if (!first && elapsed < kFrameInterval)
        return;
    render_requested = false;
    last_render_time = now;
    render();
}

} // namespace

void update_interactive()
{
    bool want = edit_toggled;
    if (interactive == want)
        return;
    interactive = want;
    std::fprintf(stderr, "[%s] mode: %s\n", mode_tag(),
                 interactive ? "INTERACTIVE" : "CLICK-THROUGH");
    if (!interactive) {
        scroll_offset = 0.0;
        if (drag != DragMode::None) {
            drag = DragMode::None;
            if (g_hwnd)
                ReleaseCapture();
            save_geometry();
        }
    }
    apply_click_through_style();
    request_render();
}

bool setup_win32()
{
    enable_dpi_awareness();
    std::vector<WinOutput> outputs;
    EnumDisplayMonitors(nullptr, nullptr, enum_monitor_proc, reinterpret_cast<LPARAM>(&outputs));
    if (outputs.empty()) {
        std::fprintf(stderr, "[overlay] no Windows monitors found\n");
        return false;
    }
    const WinOutput* chosen = nullptr;
    const WinOutput* primary = nullptr;
    const WinOutput* matched = nullptr;
    const std::string target_output = effective_output_name();
    for (const auto& out : outputs) {
        if (!primary && out.primary)
            primary = &out;
        if (!target_output.empty() && out.name == target_output)
            matched = &out;
    }
    chosen = matched ? matched : (primary ? primary : &outputs.front());
    if (!target_output.empty() && !matched) {
        std::fprintf(stderr, "[%s] configured Windows output '%s' not found; using %s\n",
                     mode_tag(), target_output.c_str(), chosen->name.c_str());
    }
    g_out_x = chosen->rect.left;
    g_out_y = chosen->rect.top;
    g_scale = detect_scale(chosen->monitor);
    output_scale = g_scale;
    int phys_w = chosen->rect.right - chosen->rect.left;
    int phys_h = chosen->rect.bottom - chosen->rect.top;
    output_w = std::max(1, phys_w / g_scale);
    output_h = std::max(1, phys_h / g_scale);
    apply_geometry_defaults();
    request_render();

    HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = instance;
    wc.lpszClassName = kWindowClass;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    RegisterClassExW(&wc);

    DWORD ex_style = WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    if (!widget_mode || (widget_layer != "bottom" && widget_layer != "background"))
        ex_style |= WS_EX_TOPMOST;
    if (!interactive)
        ex_style |= WS_EX_TRANSPARENT;
    int px = g_out_x + geom.x * g_scale;
    int py = g_out_y + geom.y * g_scale;
    int pw = std::max(1, geom.w * g_scale);
    int ph = std::max(1, geom.h * g_scale);
    g_hwnd = CreateWindowExW(ex_style, kWindowClass, L"Live Chat Overlay",
                             WS_POPUP, px, py, pw, ph, nullptr, nullptr, instance, nullptr);
    if (!g_hwnd) {
        std::fprintf(stderr, "[overlay] failed to create Windows layered window (error %lu)\n",
                     static_cast<unsigned long>(GetLastError()));
        return false;
    }
    PostMessageW(g_hwnd, WM_NULL, 0, 0);
    ShowWindow(g_hwnd, SW_SHOWNOACTIVATE);
    g_mapped = true;
    configured = true;
    hidden_committed = false;
    win32_backend = true;
    std::fprintf(stderr,
                 "[%s] started Windows backend: output=%s geometry x=%d y=%d %dx%d scale=%d, click-through\n",
                 mode_tag(), chosen->name.c_str(), geom.x, geom.y, geom.w, geom.h, g_scale);
    return true;
}

void teardown_win32()
{
    if (drag != DragMode::None) {
        drag = DragMode::None;
        if (g_hwnd)
            ReleaseCapture();
    }
    release_dib();
    if (g_hwnd) {
        DestroyWindow(g_hwnd);
        g_hwnd = nullptr;
    }
    UnregisterClassW(kWindowClass, GetModuleHandleW(nullptr));
    g_mapped = false;
    win32_backend = false;
}

void win32_apply_widget_layer()
{
    if (!widget_mode || !g_hwnd)
        return;
    bool on_top = widget_layer != "bottom" && widget_layer != "background";
    LONG_PTR ex = GetWindowLongPtrW(g_hwnd, GWL_EXSTYLE);
    if (on_top)
        ex |= WS_EX_TOPMOST;
    else
        ex &= ~static_cast<LONG_PTR>(WS_EX_TOPMOST);
    SetWindowLongPtrW(g_hwnd, GWL_EXSTYLE, ex);
    SetWindowPos(g_hwnd, on_top ? HWND_TOPMOST : HWND_BOTTOM, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    UINT affinity = WDA_NONE;
    if (widget_privacy) {
#ifdef WDA_EXCLUDEFROMCAPTURE
        affinity = WDA_EXCLUDEFROMCAPTURE;
#else
        affinity = 0x00000011;
#endif
    }
    SetWindowDisplayAffinity(g_hwnd, affinity);
}

void win32_apply_geometry()
{
    apply_window_bounds();
}

void win32_present(const unsigned char* pixels, int width, int height, int stride, bool hidden)
{
    if (!g_hwnd || !pixels || width <= 0 || height <= 0)
        return;
    if (hidden) {
        if (g_mapped) {
            ShowWindow(g_hwnd, SW_HIDE);
            g_mapped = false;
        }
        return;
    }
    if (!ensure_dib(width, height))
        return;
    if (stride == width * 4) {
        std::memcpy(g_dib_bits, pixels, static_cast<size_t>(width) * height * 4u);
    } else {
        for (int y = 0; y < height; ++y)
            std::memcpy(static_cast<unsigned char*>(g_dib_bits) +
                            static_cast<size_t>(y) * width * 4u,
                        pixels + static_cast<size_t>(y) * stride,
                        static_cast<size_t>(width) * 4u);
    }
    if (!g_mapped) {
        ShowWindow(g_hwnd, SW_SHOWNOACTIVATE);
        g_mapped = true;
    }
    POINT dst{g_out_x + geom.x * g_scale, g_out_y + geom.y * g_scale};
    SIZE size{width, height};
    POINT src{0, 0};
    BLENDFUNCTION blend{};
    blend.BlendOp = AC_SRC_OVER;
    blend.BlendFlags = 0;
    blend.SourceConstantAlpha = 255;
    blend.AlphaFormat = AC_SRC_ALPHA;
    HDC screen = GetDC(nullptr);
    UpdateLayeredWindow(g_hwnd, screen, &dst, &size, g_memdc, &src, 0, &blend, ULW_ALPHA);
    ReleaseDC(nullptr, screen);
}

void run_event_loop_win32()
{
    while (g_running) {
        if (!media_mode && !widget_mode)
            ensure_broker_connected();
        maybe_render_win32();
        pump_messages();
        if (!g_running)
            break;

        WSAPOLLFD fds[2]{};
        int nfds = 0;
        int listen_idx = -1, broker_idx = -1;
        if (listen_fd >= 0) {
            listen_idx = nfds;
            fds[nfds].fd = static_cast<SOCKET>(listen_fd);
            fds[nfds].events = POLLRDNORM;
            ++nfds;
        }
        if (broker_fd >= 0) {
            broker_idx = nfds;
            fds[nfds].fd = static_cast<SOCKET>(broker_fd);
            fds[nfds].events = POLLRDNORM;
            ++nfds;
        }

        int timeout_ms = 10;
        auto take_timeout = [&](int ms) {
            if (ms >= 0 && ms < timeout_ms)
                timeout_ms = ms;
        };
        if (render_requested) {
            auto now = std::chrono::steady_clock::now();
            bool first = last_render_time.time_since_epoch().count() == 0;
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_render_time);
            if (first || elapsed >= kFrameInterval)
                timeout_ms = 0;
            else
                take_timeout(static_cast<int>(std::max<long long>(1, (kFrameInterval - elapsed).count())));
        }
        take_timeout(alert_timeout_ms());
        take_timeout(media_timeout_ms());
        take_timeout(widget_timeout_ms());
        take_timeout(emote_timeout_ms());
        take_timeout(alert_images_timeout_ms());
        if (!media_mode && !widget_mode && broker_fd < 0)
            take_timeout(100);

        int ret = 0;
        if (nfds > 0)
            ret = WSAPoll(fds, nfds, timeout_ms);
        else
            Sleep(static_cast<DWORD>(std::max(1, timeout_ms)));
        if (ret < 0) {
            pump_messages();
            continue;
        }
        pump_messages();
        if (ret == 0) {
            // Fall through to periodic timer handling below.
        }
        if (listen_idx >= 0 && (fds[listen_idx].revents & POLLRDNORM))
            handle_socket_event();
        if (broker_idx >= 0 && (fds[broker_idx].revents & (POLLRDNORM | POLLHUP | POLLERR)))
            handle_broker_data();

        bool timer_tick = (ret == 0 || ret < 0);
        if (timer_tick) {
            if (alerts_mode) {
                prune_expired_alerts();
                request_render();
            }
            if (media_mode)
                advance_media_frame_if_due();
            if (widget_mode) {
                widget_advance_timers();
                if (widget_image_path.size() || widget_type == "image")
                    advance_alert_images();
            }
            advance_emote_animations();
            advance_alert_images();
            if (render_requested || alerts_mode || stats_mode || widget_mode || media_mode)
                request_render();
        }
        maybe_render_win32();
    }
    pump_messages();
}

#endif
