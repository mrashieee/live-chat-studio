// Copyright (c) 2026 Muhammad Rashid K
#include "overlay.hpp"

static std::unordered_map<std::string, EmoteImage> emote_cache;

static bool rebuild_emote_surface(EmoteImage* image)
{
    if (!image || !image->iter)
        return false;
    GdkPixbuf* pb = gdk_pixbuf_animation_iter_get_pixbuf(image->iter);
    if (!pb)
        return false;
    if (image->surface) {
        cairo_surface_destroy(image->surface);
        image->surface = nullptr;
    }
    image->surface = pixbuf_to_cairo_surface(pb);
    if (!image->surface)
        return false;
    image->width = cairo_image_surface_get_width(image->surface);
    image->height = cairo_image_surface_get_height(image->surface);
    return image->width > 0 && image->height > 0;
}

static fs::path emote_cache_dir()
{
    return cache_dir() / "emotes";
}

static bool valid_emote_id(const std::string& id)
{
    if (id.empty() || id.size() > 64)
        return false;
    for (unsigned char c : id) {
        bool ok = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') ||
                  (c >= 'a' && c <= 'z') || c == '_' || c == '-';
        if (!ok)
            return false;
    }
    return true;
}

EmoteImage* load_emote_image(const std::string& id)
{
    if (!valid_emote_id(id))
        return nullptr;
    auto found = emote_cache.find(id);
    if (found != emote_cache.end())
        return found->second.surface ? &found->second : nullptr;

    EmoteImage image;
    fs::path path = emote_cache_dir() / (id + ".png");
    if (fs::exists(path)) {
        GError* err = nullptr;
#ifdef _WIN32
        std::string utf8_path = path.string();
        GdkPixbufAnimation* anim = gdk_pixbuf_animation_new_from_file(utf8_path.c_str(), &err);
#else
        GdkPixbufAnimation* anim = gdk_pixbuf_animation_new_from_file(path.c_str(), &err);
#endif
        if (anim) {
            image.anim = anim;
            g_get_current_time(&image.anim_time);
            image.iter = gdk_pixbuf_animation_get_iter(anim, &image.anim_time);
            image.animated = !gdk_pixbuf_animation_is_static_image(anim);
            if (image.iter && rebuild_emote_surface(&image)) {
                if (image.animated) {
                    int delay = gdk_pixbuf_animation_iter_get_delay_time(image.iter);
                    if (delay <= 0)
                        delay = 100;
                    image.delay_ms = delay;
                    image.deadline = std::chrono::steady_clock::now() +
                                     std::chrono::milliseconds(delay);
                }
            } else {
                image.surface = nullptr;
            }
        } else {
            if (err)
                g_error_free(err);
#ifdef _WIN32
            cairo_surface_t* surf = cairo_image_surface_create_from_png(utf8_path.c_str());
#else
            cairo_surface_t* surf = cairo_image_surface_create_from_png(path.c_str());
#endif
            if (cairo_surface_status(surf) == CAIRO_STATUS_SUCCESS) {
                image.surface = surf;
                image.width = cairo_image_surface_get_width(surf);
                image.height = cairo_image_surface_get_height(surf);
            } else {
                cairo_surface_destroy(surf);
            }
        }
    }
    auto inserted = emote_cache.emplace(id, image);
    return inserted.first->second.surface ? &inserted.first->second : nullptr;
}

void advance_emote_animations()
{
    auto now = std::chrono::steady_clock::now();
    for (auto& entry : emote_cache) {
        EmoteImage& img = entry.second;
        if (!img.animated || !img.iter || now < img.deadline)
            continue;
        int old_delay = img.delay_ms > 0 ? img.delay_ms : 100;
        img.anim_time.tv_usec += static_cast<glong>(old_delay) * 1000;
        while (img.anim_time.tv_usec >= 1000000) {
            img.anim_time.tv_usec -= 1000000;
            img.anim_time.tv_sec += 1;
        }
        gdk_pixbuf_animation_iter_advance(img.iter, &img.anim_time);
        if (rebuild_emote_surface(&img)) {
            int delay = gdk_pixbuf_animation_iter_get_delay_time(img.iter);
            if (delay <= 0)
                delay = 100;
            img.delay_ms = delay;
            img.deadline = now + std::chrono::milliseconds(delay);
        }
    }
}

int emote_timeout_ms()
{
    if (emote_cache.empty())
        return -1;
    auto now = std::chrono::steady_clock::now();
    int best = -1;
    for (const auto& entry : emote_cache) {
        const EmoteImage& img = entry.second;
        if (!img.animated || !img.iter)
            continue;
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(img.deadline - now).count();
        int val = ms <= 0 ? 0 : static_cast<int>(std::min<long long>(ms + 5, 1000));
        if (best < 0 || val < best)
            best = val;
    }
    return best;
}

void clear_emote_cache()
{
    for (auto& entry : emote_cache) {
        EmoteImage& img = entry.second;
        if (img.surface) cairo_surface_destroy(img.surface);
        if (img.iter) g_object_unref(img.iter);
        if (img.anim) g_object_unref(img.anim);
    }
    emote_cache.clear();
}

gpointer emote_shape_data_copy(gconstpointer data)
{
    auto* src = static_cast<const EmoteShapeData*>(data);
    return new EmoteShapeData{src ? src->image : nullptr};
}

void emote_shape_data_destroy(gpointer data)
{
    delete static_cast<EmoteShapeData*>(data);
}

void emote_shape_renderer(cairo_t* cr, PangoAttrShape* attr, gboolean do_path, gpointer)
{
    if (!attr || !attr->data)
        return;
    auto* shape = static_cast<EmoteShapeData*>(attr->data);
    if (!shape->image || !shape->image->surface || shape->image->width <= 0 ||
        shape->image->height <= 0)
        return;
    double x = static_cast<double>(attr->logical_rect.x) / PANGO_SCALE;
    double y = static_cast<double>(attr->logical_rect.y) / PANGO_SCALE;
    double w = static_cast<double>(attr->logical_rect.width) / PANGO_SCALE;
    double h = static_cast<double>(attr->logical_rect.height) / PANGO_SCALE;
    if (w <= 0.0 || h <= 0.0)
        return;
    double cur_x = 0.0;
    double cur_y = 0.0;
    cairo_get_current_point(cr, &cur_x, &cur_y);
    if (do_path) {
        cairo_rectangle(cr, cur_x + x, cur_y + y, w, h);
        return;
    }
    cairo_save(cr);
    cairo_translate(cr, cur_x + x, cur_y + y);
    cairo_scale(cr, w / shape->image->width, h / shape->image->height);
    cairo_set_source_surface(cr, shape->image->surface, 0, 0);
    cairo_paint(cr);
    cairo_restore(cr);
}
