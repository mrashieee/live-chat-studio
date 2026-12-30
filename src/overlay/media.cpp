// Copyright (c) 2026 Muhammad Rashid K
#include "overlay.hpp"
#include "../common/winproc.hpp"

std::string expand_home_path(std::string p)
{
    if (!p.empty() && p[0] == '~') {
        p = home_dir().string() + p.substr(1);
    }
    return p;
}

static fs::path media_cache_dir()
{
    return cache_dir() / "media";
}

static fs::path media_cache_file(const std::string& url)
{
    size_t h = std::hash<std::string>{}(url);
    char name[64];
    std::snprintf(name, sizeof(name), "media-%016llx.bin",
                  static_cast<unsigned long long>(h));
    return media_cache_dir() / name;
}

std::string resolve_media_spec(const std::string& spec)
{
    std::string s = trim_copy(spec);
    if (s.empty())
        return "";
    if (s.rfind("file://", 0) == 0)
        s = s.substr(7);
    if (s.rfind("http://", 0) == 0 || s.rfind("https://", 0) == 0) {
        std::error_code ec;
        fs::create_directories(media_cache_dir(), ec);
        fs::path out = media_cache_file(s);
        if (fs::exists(out) && fs::file_size(out, ec) > 0)
            return out.string();
        fs::path tmp = out;
        tmp += ".tmp";
#ifdef _WIN32
        std::vector<std::string> args = {
            "curl", "-fsSL", "--max-time", "30", "-o", tmp.string(), s};
        if (win_run_command(args, nullptr) == 0) {
            fs::rename(tmp, out, ec);
            return out.string();
        }
        fs::remove(tmp, ec);
        std::fprintf(stderr, "[media] failed to download %s\n", s.c_str());
        return "";
#else
        pid_t pid = fork();
        if (pid == 0) {
            execlp("curl", "curl", "-fsSL", "--max-time", "30", "-o",
                   tmp.c_str(), s.c_str(), nullptr);
            _exit(127);
        }
        if (pid > 0) {
            int status = 0;
            while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
            if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
                fs::rename(tmp, out, ec);
                return out.string();
            }
            fs::remove(tmp, ec);
            std::fprintf(stderr, "[media] failed to download %s\n", s.c_str());
            return "";
        }
        return "";
#endif
    }
    return expand_home_path(s);
}

std::string cached_media_path(const std::string& spec)
{
    std::string s = trim_copy(spec);
    if (s.rfind("http://", 0) == 0 || s.rfind("https://", 0) == 0)
        return media_cache_file(s).string();
    if (s.rfind("file://", 0) == 0)
        s = s.substr(7);
    return expand_home_path(s);
}

bool clear_media_cache()
{
    std::error_code ec;
    fs::remove_all(media_cache_dir(), ec);
    return !ec;
}

cairo_surface_t* pixbuf_to_cairo_surface(GdkPixbuf* pb)
{
    int w = gdk_pixbuf_get_width(pb);
    int h = gdk_pixbuf_get_height(pb);
    int n = gdk_pixbuf_get_n_channels(pb);
    int stride = gdk_pixbuf_get_rowstride(pb);
    gboolean has_alpha = gdk_pixbuf_get_has_alpha(pb);
    const guint8* pixels = gdk_pixbuf_get_pixels(pb);
    cairo_surface_t* surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    if (cairo_surface_status(surf) != CAIRO_STATUS_SUCCESS) {
        cairo_surface_destroy(surf);
        return nullptr;
    }
    unsigned char* data = cairo_image_surface_get_data(surf);
    int cstride = cairo_image_surface_get_stride(surf);
    for (int y = 0; y < h; ++y) {
        const guint8* src = pixels + y * stride;
        unsigned char* dst = data + y * cstride;
        for (int x = 0; x < w; ++x) {
            guint8 r = src[0], g = src[1], b = src[2];
            guint8 a = has_alpha ? src[3] : 255;
            // Cairo ARGB32 is premultiplied and little-endian in memory.
            dst[0] = static_cast<unsigned char>((b * a) / 255);
            dst[1] = static_cast<unsigned char>((g * a) / 255);
            dst[2] = static_cast<unsigned char>((r * a) / 255);
            dst[3] = a;
            src += n;
            dst += 4;
        }
    }
    cairo_surface_mark_dirty(surf);
    return surf;
}

void free_media_state()
{
    if (media_iter) {
        g_object_unref(media_iter);
        media_iter = nullptr;
    }
    if (media_anim) {
        g_object_unref(media_anim);
        media_anim = nullptr;
    }
    if (media_surface) {
        cairo_surface_destroy(media_surface);
        media_surface = nullptr;
    }
    if (media_surface_pixbuf) {
        g_object_unref(media_surface_pixbuf);
        media_surface_pixbuf = nullptr;
    }
    media_loaded = false;
    media_is_static = true;
}

void load_media()
{
    free_media_state();
    media_loaded_path.clear();
    if (!media_mode)
        return;
    std::string path = resolve_media_spec(media_spec);
    if (path.empty()) {
        if (!trim_copy(media_spec).empty())
            std::fprintf(stderr, "[media] could not load media path: %s\n", media_spec.c_str());
        return;
    }
    GError* err = nullptr;
    GdkPixbufAnimation* anim = gdk_pixbuf_animation_new_from_file(path.c_str(), &err);
    if (!anim) {
        std::fprintf(stderr, "[media] failed to decode %s: %s\n", path.c_str(),
                     err ? err->message : "unknown error");
        if (err)
            g_error_free(err);
        return;
    }
    media_anim = anim;
    g_get_current_time(&media_anim_time);
    media_iter = gdk_pixbuf_animation_get_iter(anim, &media_anim_time);
    media_is_static = gdk_pixbuf_animation_is_static_image(anim);
    if (!media_is_static && media_iter) {
        int delay = gdk_pixbuf_animation_iter_get_delay_time(media_iter);
        if (delay <= 0)
            delay = 100;
        media_deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(delay);
    }
    media_loaded = true;
    media_loaded_path = path;
    std::fprintf(stderr, "[media] loaded %s (%s)\n", path.c_str(),
                 media_is_static ? "static" : "animated");
    request_render();
}

cairo_surface_t* current_media_surface()
{
    if (!media_loaded || !media_iter)
        return nullptr;
    GdkPixbuf* pb = gdk_pixbuf_animation_iter_get_pixbuf(media_iter);
    if (!pb)
        return nullptr;
    if (media_surface && media_surface_pixbuf == pb)
        return media_surface;
    if (media_surface) {
        cairo_surface_destroy(media_surface);
        media_surface = nullptr;
    }
    if (media_surface_pixbuf) {
        g_object_unref(media_surface_pixbuf);
        media_surface_pixbuf = nullptr;
    }
    media_surface_pixbuf = GDK_PIXBUF(g_object_ref(pb));
    media_surface = pixbuf_to_cairo_surface(pb);
    return media_surface;
}

int media_timeout_ms()
{
    if (!media_mode || !media_loaded || media_is_static || !media_iter)
        return -1;
    auto now = std::chrono::steady_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(media_deadline - now).count();
    if (ms <= 0)
        return 0;
    return static_cast<int>(std::min<long long>(ms + 5, 1000));
}

void advance_media_frame_if_due()
{
    if (!media_mode || !media_loaded || media_is_static || !media_iter)
        return;
    auto now = std::chrono::steady_clock::now();
    if (now < media_deadline)
        return;
    int old_delay = gdk_pixbuf_animation_iter_get_delay_time(media_iter);
    if (old_delay <= 0)
        old_delay = 100;
    media_anim_time.tv_usec += static_cast<glong>(old_delay) * 1000;
    while (media_anim_time.tv_usec >= 1000000) {
        media_anim_time.tv_usec -= 1000000;
        media_anim_time.tv_sec += 1;
    }
    gdk_pixbuf_animation_iter_advance(media_iter, &media_anim_time);
    if (media_surface) {
        cairo_surface_destroy(media_surface);
        media_surface = nullptr;
    }
    if (media_surface_pixbuf) {
        g_object_unref(media_surface_pixbuf);
        media_surface_pixbuf = nullptr;
    }
    int delay = gdk_pixbuf_animation_iter_get_delay_time(media_iter);
    if (delay <= 0)
        delay = 100;
    media_deadline = now + std::chrono::milliseconds(delay);
    request_render();
}

bool media_has_content()
{
    return media_loaded || !trim_copy(media_text).empty();
}

void draw_media_content(cairo_t* cr, int pad, int top, int bottom, int content_w,
                        int font_size, double scale)
{
    (void)bottom;
    if (media_loaded) {
        cairo_surface_t* ms = current_media_surface();
        if (ms) {
            int iw = cairo_image_surface_get_width(ms);
            int ih = cairo_image_surface_get_height(ms);
            double dw = geom.w;
            double dh = geom.h;
            if (media_fit == "contain" || media_fit == "cover") {
                double sx = static_cast<double>(geom.w) / std::max(1, iw);
                double sy = static_cast<double>(geom.h) / std::max(1, ih);
                double sc = media_fit == "contain" ? std::min(sx, sy) : std::max(sx, sy);
                dw = iw * sc;
                dh = ih * sc;
            }
            double dx = (geom.w - dw) / 2.0;
            double dy = (geom.h - dh) / 2.0;
            cairo_save(cr);
            if (media_radius * scale > 0.5)
                rounded_rect(cr, 0, 0, geom.w, geom.h, media_radius * scale);
            else
                cairo_rectangle(cr, 0, 0, geom.w, geom.h);
            cairo_clip(cr);
            cairo_translate(cr, dx, dy);
            cairo_scale(cr, dw / iw, dh / ih);
            cairo_set_source_surface(cr, ms, 0, 0);
            cairo_paint_with_alpha(cr, std::clamp(media_opacity, 0.0, 1.0));
            cairo_restore(cr);
        }
    } else if (interactive && trim_copy(media_text).empty()) {
        char font_small[32];
        std::snprintf(font_small, sizeof(font_small), "Sans %d", std::max(9, font_size - 2));
        draw_plain_text(cr,
                        "Media/text overlay - choose an image or GIF and/or add text in Live Chat Studio",
                        pad, top + 4, content_w, font_small, 0.90, 0.88, 0.82, 0.9);
    }
    std::string overlay_text = trim_copy(media_text);
    if (!overlay_text.empty()) {
        int text_px = std::max(8, static_cast<int>(std::lround(media_text_size * scale)));
        char tfont[32];
        std::snprintf(tfont, sizeof(tfont), "Sans %d", text_px);
        PangoLayout* tl = pango_cairo_create_layout(cr);
        PangoFontDescription* td = pango_font_description_from_string(tfont);
        pango_font_description_set_weight(td, PANGO_WEIGHT_BOLD);
        pango_layout_set_font_description(tl, td);
        pango_font_description_free(td);
        int tww = std::max(40, geom.w - pad * 2);
        pango_layout_set_width(tl, tww * PANGO_SCALE);
        pango_layout_set_alignment(tl, PANGO_ALIGN_CENTER);
        pango_layout_set_wrap(tl, PANGO_WRAP_WORD_CHAR);
        pango_layout_set_text(tl, overlay_text.c_str(), -1);
        int tlw = 0, tlh = 0;
        pango_layout_get_pixel_size(tl, &tlw, &tlh);
        double ty = pad;
        if (media_text_pos == "center")
            ty = std::max(static_cast<double>(pad), (geom.h - tlh) / 2.0);
        else if (media_text_pos == "bottom")
            ty = std::max(static_cast<double>(pad), static_cast<double>(geom.h - pad - tlh));
        double alpha = std::clamp(media_opacity, 0.0, 1.0);
        double shadow_off = std::max(1.0, 2.0 * scale);
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.75 * alpha);
        cairo_move_to(cr, pad + shadow_off, ty + shadow_off);
        pango_cairo_show_layout(cr, tl);
        cairo_move_to(cr, pad, ty);
        outline_pango_layout(cr, tl, std::max(1.2, 1.4 * scale));
        cairo_set_source_rgba(cr, media_text_r, media_text_g, media_text_b, alpha);
        cairo_move_to(cr, pad, ty);
        pango_cairo_show_layout(cr, tl);
        g_object_unref(tl);
    }
}

// ---------------------------------------------------------------------------
// Alert images (static or animated GIF, local path or URL).
// ---------------------------------------------------------------------------

static bool rebuild_alert_surface(AlertImage& img)
{
    if (!img.iter)
        return false;
    GdkPixbuf* pb = gdk_pixbuf_animation_iter_get_pixbuf(img.iter);
    if (!pb)
        return false;
    if (img.surface) {
        cairo_surface_destroy(img.surface);
        img.surface = nullptr;
    }
    if (img.surface_pixbuf) {
        g_object_unref(img.surface_pixbuf);
        img.surface_pixbuf = nullptr;
    }
    img.surface_pixbuf = GDK_PIXBUF(g_object_ref(pb));
    img.surface = pixbuf_to_cairo_surface(pb);
    if (!img.surface)
        return false;
    img.width = cairo_image_surface_get_width(img.surface);
    img.height = cairo_image_surface_get_height(img.surface);
    return img.width > 0 && img.height > 0;
}

static void free_alert_image(AlertImage& img)
{
    if (img.iter) { g_object_unref(img.iter); img.iter = nullptr; }
    if (img.anim) { g_object_unref(img.anim); img.anim = nullptr; }
    if (img.surface) { cairo_surface_destroy(img.surface); img.surface = nullptr; }
    if (img.surface_pixbuf) { g_object_unref(img.surface_pixbuf); img.surface_pixbuf = nullptr; }
    img.loaded = false;
    img.animated = false;
    img.width = 0;
    img.height = 0;
}

AlertImage* get_alert_image(const std::string& spec)
{
    std::string key = trim_copy(spec);
    if (key.empty())
        return nullptr;
    auto& slot = alert_image_cache[key];
    if (slot.loaded)
        return slot.width > 0 ? &slot : nullptr;
    slot.loaded = true;
    std::string path = resolve_media_spec(key);
    slot.resolved = path;
    if (path.empty())
        return nullptr;
    GError* err = nullptr;
    GdkPixbufAnimation* anim = gdk_pixbuf_animation_new_from_file(path.c_str(), &err);
    if (!anim) {
        if (err) g_error_free(err);
        std::fprintf(stderr, "[alerts] failed to decode image %s\n", path.c_str());
        return nullptr;
    }
    slot.anim = anim;
    g_get_current_time(&slot.time);
    slot.iter = gdk_pixbuf_animation_get_iter(anim, &slot.time);
    slot.animated = !gdk_pixbuf_animation_is_static_image(anim);
    if (!slot.iter || !rebuild_alert_surface(slot)) {
        free_alert_image(slot);
        return nullptr;
    }
    if (slot.animated) {
        int delay = gdk_pixbuf_animation_iter_get_delay_time(slot.iter);
        if (delay <= 0) delay = 100;
        slot.delay_ms = delay;
        slot.deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(delay);
    }
    return &slot;
}

bool advance_alert_images()
{
    auto now = std::chrono::steady_clock::now();
    bool changed = false;
    for (auto& entry : alert_image_cache) {
        AlertImage& img = entry.second;
        if (!img.animated || !img.iter || now < img.deadline)
            continue;
        int old_delay = img.delay_ms > 0 ? img.delay_ms : 100;
        img.time.tv_usec += static_cast<glong>(old_delay) * 1000;
        while (img.time.tv_usec >= 1000000) {
            img.time.tv_usec -= 1000000;
            img.time.tv_sec += 1;
        }
        gdk_pixbuf_animation_iter_advance(img.iter, &img.time);
        if (rebuild_alert_surface(img)) {
            int delay = gdk_pixbuf_animation_iter_get_delay_time(img.iter);
            if (delay <= 0) delay = 100;
            img.delay_ms = delay;
            img.deadline = now + std::chrono::milliseconds(delay);
            changed = true;
        }
    }
    return changed;
}

int alert_images_timeout_ms()
{
    auto now = std::chrono::steady_clock::now();
    int best = -1;
    for (const auto& entry : alert_image_cache) {
        const AlertImage& img = entry.second;
        if (!img.animated || !img.iter)
            continue;
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(img.deadline - now).count();
        int val = ms <= 0 ? 0 : static_cast<int>(std::min<long long>(ms + 5, 1000));
        if (best < 0 || val < best)
            best = val;
    }
    return best;
}

void clear_alert_images()
{
    for (auto& entry : alert_image_cache)
        free_alert_image(entry.second);
    alert_image_cache.clear();
}
