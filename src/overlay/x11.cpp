// Copyright (c) 2026 Muhammad Rashid K
#include "overlay.hpp"

#ifdef HAVE_X11

// <X11/Xdefs.h> declares a global typedef named "pointer", which conflicts
// with the overlay's wl_pointer variable in overlay.hpp. Rename it while the
// X11 headers are parsed.
#define pointer x11_void_pointer
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/Xresource.h>
#include <X11/extensions/Xfixes.h>
#include <X11/extensions/shape.h>
#ifdef HAVE_XRANDR
#include <X11/extensions/Xrandr.h>
#endif
#undef pointer

// X11 headers define None as a macro; the overlay's DragMode enum already has
// a None enumerator. Use literal 0 for Xlib's None inside this file.
#undef None

#include <cstdlib>
#include <cstring>

namespace {

Display* g_dpy = nullptr;
Window g_win = 0;
Visual* g_visual = nullptr;
int g_depth = 0;
Colormap g_cmap = 0;
GC g_gc = nullptr;
XImage* g_img = nullptr;
int g_img_w = 0;
int g_img_h = 0;
XserverRegion g_empty_region = 0;
bool g_mapped = false;
bool g_grab = false;
int g_out_x = 0;
int g_out_y = 0;
int g_scale = 1;

int parse_x11_scale(Display* dpy)
{
    auto parse_env = [](const char* name) -> int {
        const char* v = std::getenv(name);
        if (!v || !*v)
            return 0;
        char* end = nullptr;
        long n = std::strtol(v, &end, 10);
        if (end == v || *end != '\0')
            return 0;
        return static_cast<int>(std::clamp<long>(n, 1, 4));
    };
    if (int s = parse_env("LIVE_CHAT_OVERLAY_X11_SCALE"))
        return s;
    if (int s = parse_env("GDK_SCALE"))
        return s;
    char* res = XResourceManagerString(dpy);
    if (res && *res) {
        XrmDatabase db = XrmGetStringDatabase(res);
        if (db) {
            char* type = nullptr;
            XrmValue value{};
            int scale = 0;
            if (XrmGetResource(db, "Xft.dpi", "Xft.Dpi", &type, &value) && value.addr) {
                double dpi = std::atof(value.addr);
                if (dpi > 0.0)
                    scale = static_cast<int>(std::clamp<long>(std::lround(dpi / 96.0), 1, 4));
            }
            XrmDestroyDatabase(db);
            if (scale > 0)
                return scale;
        }
    }
    return 1;
}

bool has_x11_compositor(Display* dpy, int screen)
{
    char sel[64];
    std::snprintf(sel, sizeof(sel), "_NET_WM_CM_S%d", screen);
    Atom atom = XInternAtom(dpy, sel, True);
    if (atom == 0)
        return false;
    return XGetSelectionOwner(dpy, atom) != 0;
}

struct OutputRect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
    std::string name;
};

OutputRect pick_x11_output(Display* dpy, Window root, int screen)
{
    OutputRect rect;
    rect.w = DisplayWidth(dpy, screen);
    rect.h = DisplayHeight(dpy, screen);
    const std::string target_output = effective_output_name();
#ifdef HAVE_XRANDR
    int ev_base = 0, err_base = 0;
    if (XRRQueryExtension(dpy, &ev_base, &err_base)) {
        XRRScreenResources* res = XRRGetScreenResourcesCurrent(dpy, root);
        if (!res)
            res = XRRGetScreenResources(dpy, root);
        if (res) {
            RROutput primary = XRRGetOutputPrimary(dpy, root);
            RROutput matched = 0, first = 0, prim = 0;
            for (int i = 0; i < res->noutput; ++i) {
                RROutput o = res->outputs[i];
                XRROutputInfo* oi = XRRGetOutputInfo(dpy, res, o);
                if (!oi)
                    continue;
                bool active = oi->connection == RR_Connected && oi->crtc != 0;
                if (active) {
                    std::string name = oi->name ? oi->name : "";
                    if (!first)
                        first = o;
                    if (o == primary)
                        prim = o;
                    if (!target_output.empty() && name == target_output)
                        matched = o;
                }
                XRRFreeOutputInfo(oi);
            }
            RROutput chosen = matched ? matched : (prim ? prim : first);
            if (chosen) {
                XRROutputInfo* oi = XRRGetOutputInfo(dpy, res, chosen);
                if (oi && oi->crtc) {
                    XRRCrtcInfo* ci = XRRGetCrtcInfo(dpy, res, oi->crtc);
                    if (ci) {
                        int w = ci->width;
                        int h = ci->height;
                        if (ci->rotation == RR_Rotate_90 || ci->rotation == RR_Rotate_270)
                            std::swap(w, h);
                        if (w > 0 && h > 0) {
                            rect.x = ci->x;
                            rect.y = ci->y;
                            rect.w = w;
                            rect.h = h;
                            rect.name = oi->name ? oi->name : "";
                        }
                        XRRFreeCrtcInfo(ci);
                    }
                }
                if (oi)
                    XRRFreeOutputInfo(oi);
                if (!target_output.empty() && !matched) {
                    std::fprintf(stderr, "[%s] configured X11 output '%s' not found; using %s\n",
                                 mode_tag(), target_output.c_str(),
                                 rect.name.empty() ? "full X screen" : rect.name.c_str());
                }
            }
            XRRFreeScreenResources(res);
        }
    }
#endif
    return rect;
}

void release_image()
{
    if (g_img) {
        if (g_img->data) {
            std::free(g_img->data);
            g_img->data = nullptr;
        }
        XDestroyImage(g_img);
        g_img = nullptr;
    }
    g_img_w = g_img_h = 0;
}

bool ensure_image(int w, int h)
{
    if (g_img && g_img_w == w && g_img_h == h)
        return true;
    release_image();
    if (w <= 0 || h <= 0)
        return false;
    g_img = XCreateImage(g_dpy, g_visual, g_depth, ZPixmap, 0, nullptr, w, h, 32, w * 4);
    if (!g_img)
        return false;
    size_t bytes = static_cast<size_t>(w) * static_cast<size_t>(h) * 4u;
    g_img->data = static_cast<char*>(std::malloc(bytes));
    if (!g_img->data) {
        XDestroyImage(g_img);
        g_img = nullptr;
        return false;
    }
    g_img_w = w;
    g_img_h = h;
    return true;
}

void set_input_shape()
{
    if (!g_dpy || !g_win || !x11_backend)
        return;
    if (interactive) {
        // 0 (X11 None) removes the input shape: the whole window accepts pointer input.
        XFixesSetWindowShapeRegion(g_dpy, g_win, ShapeInput, 0, 0, 0);
    } else if (g_empty_region) {
        XFixesSetWindowShapeRegion(g_dpy, g_win, ShapeInput, 0, 0, g_empty_region);
    }
    XFlush(g_dpy);
}

void start_drag(DragMode mode, double x_root, double y_root)
{
    drag = mode;
    drag_start_geom = geom;
    if (mode == DragMode::Resize)
        drag_resize_corner = detect_resize_corner(geom, pointer_x, pointer_y);
    drag_start_px = x_root;
    drag_start_py = y_root;
    if (!g_grab) {
        int rc = XGrabPointer(g_dpy, g_win, True,
                              ButtonReleaseMask | PointerMotionMask,
                              GrabModeAsync, GrabModeAsync,
                              0, 0, CurrentTime);
        g_grab = (rc == GrabSuccess);
    }
    request_render();
}

void end_drag()
{
    bool pip_released = widget_mode && pip_pointer_release();
    if (drag == DragMode::None) {
        if (pip_released) {
            if (g_grab && g_dpy) {
                XUngrabPointer(g_dpy, CurrentTime);
                g_grab = false;
            }
            request_render();
        }
        return;
    }
    drag = DragMode::None;
    if (g_grab) {
        XUngrabPointer(g_dpy, CurrentTime);
        g_grab = false;
    }
    save_geometry();
    request_render();
}

void handle_button_press(const XButtonEvent& ev)
{
    if (!interactive)
        return;
    pointer_x = ev.x / g_scale;
    pointer_y = ev.y / g_scale;

    if (ev.button == Button4 || ev.button == Button5) {
        double delta = ev.button == Button4 ? 1.0 : -1.0;
        scroll_offset = std::max(0.0, scroll_offset - delta * 28.0);
        request_render();
        return;
    }

    if (ev.button == Button1 && point_in_rect(pointer_x, pointer_y, close_button_rect())) {
        g_running = 0;
        return;
    }
    if (ev.button == Button1 && point_in_rect(pointer_x, pointer_y, opacity_plus_rect())) {
        adjust_background_opacity(0.05);
        return;
    }
    if (ev.button == Button1 && point_in_rect(pointer_x, pointer_y, opacity_minus_rect())) {
        adjust_background_opacity(-0.05);
        return;
    }
    if (widget_mode && ev.button == Button1 && widget_has_primary_controls() &&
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
    if (widget_mode && ev.button == Button1 && widget_has_primary_controls() &&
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
    if (widget_mode && ev.button == Button1 && pip_is_video() &&
        pip_pointer_press(pointer_x, pointer_y)) {
        if (pip_seek_dragging() && g_dpy && g_win) {
            int rc = XGrabPointer(g_dpy, g_win, True,
                                  ButtonReleaseMask | PointerMotionMask,
                                  GrabModeAsync, GrabModeAsync,
                                  0, 0, CurrentTime);
            g_grab = (rc == GrabSuccess);
        }
        return;
    }
    double lx = static_cast<double>(ev.x_root - g_out_x) / g_scale;
    double ly = static_cast<double>(ev.y_root - g_out_y) / g_scale;
    if (ev.button == Button1 && drag == DragMode::None) {
        start_drag(DragMode::Move, lx, ly);
    } else if (ev.button == Button3 && drag == DragMode::None) {
        start_drag(DragMode::Resize, lx, ly);
    }
}

void handle_motion(const XMotionEvent& ev)
{
    pointer_x = ev.x / g_scale;
    pointer_y = ev.y / g_scale;
    if (widget_mode && interactive && pip_is_video() &&
        pip_pointer_motion(pointer_x, pointer_y))
        request_render();
    if (!interactive || drag == DragMode::None || !g_dpy || !g_win)
        return;
    double lx = static_cast<double>(ev.x_root - g_out_x) / g_scale;
    double ly = static_cast<double>(ev.y_root - g_out_y) / g_scale;
    if (drag == DragMode::Move) {
        int new_x = drag_start_geom.x + static_cast<int>(std::lround(lx - drag_start_px));
        int new_y = drag_start_geom.y + static_cast<int>(std::lround(ly - drag_start_py));
        new_x = std::clamp(new_x, 0, std::max(0, output_w - 60));
        new_y = std::clamp(new_y, 0, std::max(0, output_h - 40));
        if (new_x != geom.x || new_y != geom.y) {
            geom.x = new_x;
            geom.y = new_y;
            XMoveWindow(g_dpy, g_win, g_out_x + geom.x * g_scale, g_out_y + geom.y * g_scale);
            XFlush(g_dpy);
            request_render();
        }
    } else if (drag == DragMode::Resize) {
        Geometry ng;
        compute_resize_geometry(drag_start_geom, drag_resize_corner,
                                lx - drag_start_px, ly - drag_start_py,
                                pip_video_aspect(), ng);
        if (ng.x != geom.x || ng.y != geom.y || ng.w != geom.w || ng.h != geom.h) {
            geom = ng;
            x11_apply_geometry();
            request_render();
        }
    }
}

} // namespace

bool x11_backend_supported()
{
    return true;
}

bool setup_x11()
{
    g_dpy = XOpenDisplay(nullptr);
    if (!g_dpy) {
        std::fprintf(stderr, "[overlay] could not connect to X11 display\n");
        return false;
    }
    int screen = DefaultScreen(g_dpy);
    int ev_base = 0, err_base = 0;
    if (!XFixesQueryExtension(g_dpy, &ev_base, &err_base)) {
        std::fprintf(stderr, "[overlay] X11 server lacks XFixes (needed for click-through input shaping)\n");
        XCloseDisplay(g_dpy);
        g_dpy = nullptr;
        return false;
    }

    XVisualInfo vi{};
    if (!XMatchVisualInfo(g_dpy, screen, 32, TrueColor, &vi)) {
        std::fprintf(stderr, "[overlay] X11 server has no 32-bit ARGB visual (need a composited TrueColor X server)\n");
        XCloseDisplay(g_dpy);
        g_dpy = nullptr;
        return false;
    }
    if (vi.red_mask != 0xff0000ul || vi.green_mask != 0x00ff00ul || vi.blue_mask != 0x0000fful) {
        std::fprintf(stderr, "[overlay] unsupported 32-bit X11 visual channel masks\n");
        XCloseDisplay(g_dpy);
        g_dpy = nullptr;
        return false;
    }
    g_visual = vi.visual;
    g_depth = vi.depth;

    if (!has_x11_compositor(g_dpy, screen)) {
        std::fprintf(stderr,
                     "[overlay] warning: no X11 compositing manager (_NET_WM_CM_S%d) detected; "
                     "transparent overlay alpha may render opaque. Enable desktop compositing "
                     "(for example picom) or use Wayland.\n",
                     screen);
    }
    int root = RootWindow(g_dpy, screen);
    OutputRect out = pick_x11_output(g_dpy, root, screen);
    g_out_x = out.x;
    g_out_y = out.y;
    g_scale = parse_x11_scale(g_dpy);
    output_scale = g_scale;
    output_w = std::max(1, out.w / g_scale);
    output_h = std::max(1, out.h / g_scale);
    apply_geometry_defaults();

    g_cmap = XCreateColormap(g_dpy, root, g_visual, AllocNone);
    XSetWindowAttributes attrs{};
    attrs.colormap = g_cmap;
    attrs.background_pixel = 0;
    attrs.border_pixel = 0;
    attrs.override_redirect = True;
    attrs.event_mask = ExposureMask | StructureNotifyMask | ButtonPressMask |
                       ButtonReleaseMask | PointerMotionMask | EnterWindowMask |
                       LeaveWindowMask;
    g_win = XCreateWindow(g_dpy, root,
                          g_out_x + geom.x * g_scale, g_out_y + geom.y * g_scale,
                          geom.w * g_scale, geom.h * g_scale, 0,
                          g_depth, InputOutput, g_visual,
                          CWColormap | CWBackPixel | CWBorderPixel |
                          CWOverrideRedirect | CWEventMask, &attrs);
    if (!g_win) {
        std::fprintf(stderr, "[overlay] failed to create X11 window\n");
        XFreeColormap(g_dpy, g_cmap);
        XCloseDisplay(g_dpy);
        g_dpy = nullptr;
        g_cmap = 0;
        return false;
    }
    XStoreName(g_dpy, g_win, "live-chat-overlay");
    XClassHint class_hint{};
    char res_name[] = "live-chat-overlay";
    char res_class[] = "LiveChatOverlay";
    class_hint.res_name = res_name;
    class_hint.res_class = res_class;
    XSetClassHint(g_dpy, g_win, &class_hint);
    g_gc = XCreateGC(g_dpy, g_win, 0, nullptr);
    g_empty_region = XFixesCreateRegion(g_dpy, nullptr, 0);
    XFixesSetWindowShapeRegion(g_dpy, g_win, ShapeInput, 0, 0, g_empty_region);
    XMapRaised(g_dpy, g_win);
    XFlush(g_dpy);
    g_mapped = true;
    g_grab = false;
    configured = true;
    hidden_committed = false;
    x11_backend = true;
    std::fprintf(stderr,
                 "[%s] started X11 backend: output=%s geometry x=%d y=%d %dx%d scale=%d, click-through\n",
                 mode_tag(), out.name.empty() ? "X11-screen" : out.name.c_str(),
                 geom.x, geom.y, geom.w, geom.h, g_scale);
    return true;
}

void teardown_x11()
{
    if (!g_dpy)
        return;
    if (g_grab) {
        XUngrabPointer(g_dpy, CurrentTime);
        g_grab = false;
    }
    release_image();
    if (g_empty_region) {
        XFixesDestroyRegion(g_dpy, g_empty_region);
        g_empty_region = 0;
    }
    if (g_gc) { XFreeGC(g_dpy, g_gc); g_gc = nullptr; }
    if (g_win) { XDestroyWindow(g_dpy, g_win); g_win = 0; }
    if (g_cmap) { XFreeColormap(g_dpy, g_cmap); g_cmap = 0; }
    XCloseDisplay(g_dpy);
    g_dpy = nullptr;
    g_visual = nullptr;
    g_depth = 0;
    g_mapped = false;
    g_out_x = g_out_y = 0;
    g_scale = 1;
    x11_backend = false;
}

void x11_apply_widget_layer()
{
    if (!widget_mode || !g_dpy || !g_win)
        return;
    if (widget_layer == "bottom" || widget_layer == "background")
        XLowerWindow(g_dpy, g_win);
    else
        XRaiseWindow(g_dpy, g_win);
    XFlush(g_dpy);
}

void x11_apply_geometry()
{
    if (!g_dpy || !g_win || !x11_backend)
        return;
    XMoveResizeWindow(g_dpy, g_win, g_out_x + geom.x * g_scale, g_out_y + geom.y * g_scale,
                      geom.w * g_scale, geom.h * g_scale);
    XFlush(g_dpy);
}

void x11_update_input_region()
{
    set_input_shape();
}

void x11_present(const unsigned char* pixels, int width, int height, int stride, bool hidden)
{
    if (!g_dpy || !g_win || !pixels || width <= 0 || height <= 0)
        return;
    if (hidden) {
        if (g_mapped) {
            XUnmapWindow(g_dpy, g_win);
            XFlush(g_dpy);
            g_mapped = false;
        }
        return;
    }
    if (!g_mapped) {
        XMapRaised(g_dpy, g_win);
        XFlush(g_dpy);
        g_mapped = true;
    }
    if (!ensure_image(width, height))
        return;
    if (stride == width * 4) {
        std::memcpy(g_img->data, pixels, static_cast<size_t>(width) * height * 4u);
    } else {
        for (int y = 0; y < height; ++y)
            std::memcpy(g_img->data + static_cast<size_t>(y) * width * 4u,
                        pixels + static_cast<size_t>(y) * stride,
                        static_cast<size_t>(width) * 4u);
    }
    XPutImage(g_dpy, g_win, g_gc, g_img, 0, 0, 0, 0, width, height);
    XFlush(g_dpy);
}

void x11_handle_events()
{
    if (!g_dpy)
        return;
    while (XPending(g_dpy) > 0) {
        XEvent ev{};
        XNextEvent(g_dpy, &ev);
        switch (ev.type) {
        case Expose:
            request_render();
            break;
        case MapNotify:
            g_mapped = true;
            break;
        case UnmapNotify:
            g_mapped = false;
            break;
        case ButtonPress:
            handle_button_press(ev.xbutton);
            break;
        case ButtonRelease:
            end_drag();
            break;
        case MotionNotify:
            handle_motion(ev.xmotion);
            break;
        default:
            break;
        }
    }
}

int x11_fd()
{
    return g_dpy ? ConnectionNumber(g_dpy) : -1;
}

static void maybe_render_x11()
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

void run_event_loop_x11()
{
    while (g_running) {
        if (!media_mode && !widget_mode)
            ensure_broker_connected();
        maybe_render_x11();
        x11_handle_events();
        if (!g_running)
            break;

        std::vector<pollfd> fds;
        fds.reserve(3);
        int x11_idx = static_cast<int>(fds.size());
        fds.push_back({x11_fd(), POLLIN, 0});
        int listen_idx = -1, broker_idx = -1;
        if (listen_fd >= 0) {
            listen_idx = static_cast<int>(fds.size());
            fds.push_back({static_cast<int>(listen_fd), POLLIN, 0});
        }
        if (broker_fd >= 0) {
            broker_idx = static_cast<int>(fds.size());
            fds.push_back({static_cast<int>(broker_fd), POLLIN, 0});
        }

        int timeout_ms = -1;
        auto take_timeout = [&](int ms) {
            if (ms >= 0 && (timeout_ms < 0 || ms < timeout_ms))
                timeout_ms = ms;
        };
        if (render_requested) {
            auto now = std::chrono::steady_clock::now();
            bool first = last_render_time.time_since_epoch().count() == 0;
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_render_time);
            if (first || elapsed >= kFrameInterval)
                timeout_ms = 0;
            else
                timeout_ms = static_cast<int>(std::max<long long>(1, (kFrameInterval - elapsed).count()));
        }
        take_timeout(alert_timeout_ms());
        take_timeout(media_timeout_ms());
        take_timeout(widget_timeout_ms());
        take_timeout(emote_timeout_ms());
        take_timeout(alert_images_timeout_ms());
        if (!media_mode && !widget_mode && broker_fd < 0)
            take_timeout(250);

        int ret = poll(fds.data(), fds.size(), timeout_ms);
        if (ret < 0) {
            if (errno == EINTR)
                continue;
            break;
        }
        if (ret == 0) {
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
            maybe_render_x11();
            continue;
        }

        short xrev = fds[x11_idx].revents;
        if (xrev & POLLIN)
            x11_handle_events();
        if (xrev & (POLLERR | POLLHUP | POLLNVAL))
            break;
        if (listen_idx >= 0 && (fds[listen_idx].revents & POLLIN))
            handle_socket_event();
        if (broker_idx >= 0 && (fds[broker_idx].revents & (POLLIN | POLLHUP | POLLERR)))
            handle_broker_data();
        maybe_render_x11();
    }
}

#else // HAVE_X11

bool x11_backend_supported() { return false; }
bool setup_x11() { return false; }
void teardown_x11() {}
void run_event_loop_x11() {}
void x11_handle_events() {}
void x11_update_input_region() {}
void x11_apply_geometry() {}
void x11_present(const unsigned char*, int, int, int, bool) {}
int x11_fd() { return -1; }

#endif
