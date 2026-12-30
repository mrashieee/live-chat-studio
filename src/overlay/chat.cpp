// Copyright (c) 2026 Muhammad Rashid K
#include "overlay.hpp"

MessageLayout build_message_layout(cairo_t* cr, const ChatMessage& msg, int x, int width,
                                   int font_size, double scale)
{
    MessageLayout ml;
    ml.icon = std::max(16, static_cast<int>(std::lround(font_size * 1.55)));
    double icon_gap = std::max(6.0, static_cast<double>(std::lround(9.0 * scale)));
    ml.tx = x + ml.icon + icon_gap;
    int tw = std::max(40, width - ml.icon - static_cast<int>(icon_gap));

    PangoLayout* layout = pango_cairo_create_layout(cr);
    PangoFontDescription* desc =
        pango_font_description_from_string(("Sans " + std::to_string(font_size)).c_str());
    pango_layout_set_font_description(layout, desc);
    pango_font_description_free(desc);
    pango_layout_set_width(layout, tw * PANGO_SCALE);
    pango_layout_set_wrap(layout, PANGO_WRAP_WORD_CHAR);

    PangoContext* pctx = pango_layout_get_context(layout);
    pango_cairo_context_set_shape_renderer(pctx, emote_shape_renderer, nullptr, nullptr);

    PangoAttrList* attrs = pango_attr_list_new();
    std::string plain;
    plain.reserve(msg.author.size() + msg.text.size() + 24);

    auto add_attr_range = [&](PangoAttribute* attr, size_t start, size_t end) {
        if (!attr)
            return;
        if (end <= start) {
            pango_attribute_destroy(attr);
            return;
        }
        attr->start_index = static_cast<guint>(start);
        attr->end_index = static_cast<guint>(end);
        pango_attr_list_insert(attrs, attr);
    };

    auto append_styled = [&](const std::string& text, bool bold, bool italic,
                             int fg_r, int fg_g, int fg_b) {
        if (text.empty())
            return;
        size_t start = plain.size();
        plain += text;
        size_t end = plain.size();
        if (bold)
            add_attr_range(pango_attr_weight_new(PANGO_WEIGHT_BOLD), start, end);
        if (italic)
            add_attr_range(pango_attr_style_new(PANGO_STYLE_ITALIC), start, end);
        if (fg_r >= 0)
            add_attr_range(pango_attr_foreground_new(static_cast<guint16>(fg_r),
                                                     static_cast<guint16>(fg_g),
                                                     static_cast<guint16>(fg_b)),
                           start, end);
    };

    if (!msg.badge.empty()) {
        if (msg.kind == "superchat")
            append_styled(msg.badge, true, false, 0xffff, 0xd166, 0x6666);
        else
            append_styled(msg.badge, true, false, 0xc9c9, 0xa6a6, 0xffff);
        plain += "  ";
    }
    if (msg.kind == "system")
        append_styled(msg.author + "  ", false, true, -1, -1, -1);
    else
        append_styled(msg.author + "  ", true, false, -1, -1, -1);

    size_t msg_start = plain.size();
    int emote_size = std::max(14, static_cast<int>(std::lround(font_size * 1.55)));
    size_t i = 0;
    while (i < msg.text.size()) {
        if (msg.text[i] == '\x01') {
            size_t close = msg.text.find('\x02', i + 1);
            if (close != std::string::npos) {
                std::string id = msg.text.substr(i + 1, close - i - 1);
                EmoteImage* image = load_emote_image(id);
                if (image) {
                    size_t start_byte = plain.size();
                    plain += "\xEF\xBF\xBC";
                    size_t end_byte = plain.size();
                    int units_h = emote_size * PANGO_SCALE;
                    int px_w = emote_size;
                    if (image->height > 0)
                        px_w = static_cast<int>(std::lround(
                            static_cast<double>(emote_size) * image->width / image->height));
                    px_w = std::clamp(px_w, emote_size / 2, emote_size * 3);
                    int units_w = px_w * PANGO_SCALE;
                    PangoRectangle logical{0, -units_h, units_w, units_h};
                    PangoRectangle ink = logical;
                    auto* data = new EmoteShapeData{image};
                    PangoAttribute* attr = pango_attr_shape_new_with_data(
                        &ink, &logical, data, emote_shape_data_copy,
                        emote_shape_data_destroy);
                    add_attr_range(attr, start_byte, end_byte);
                } else {
                    plain += "[emote]";
                }
                i = close + 1;
                continue;
            }
        }
        plain += msg.text[i++];
    }
    size_t msg_end = plain.size();
    if (msg_end > msg_start) {
        guint16 alpha = (msg.kind == "system") ? 0xbfbf : 0xd1d1;
        add_attr_range(pango_attr_foreground_alpha_new(alpha), msg_start, msg_end);
    }

    pango_layout_set_text(layout, plain.c_str(), -1);
    pango_layout_set_attributes(layout, attrs);
    pango_attr_list_unref(attrs);

    int lw = 0, lh = 0;
    pango_layout_get_pixel_size(layout, &lw, &lh);
    ml.layout = layout;
    ml.height = std::max(ml.icon, lh);
    return ml;
}

static void draw_info_icon(cairo_t* cr, double x, double y, double size)
{
    rounded_rect(cr, x, y, size, size, size / 2.0);
    cairo_set_source_rgba(cr, 0.45, 0.47, 0.55, 0.85);
    cairo_fill(cr);
    double cx = x + size * 0.5;
    double cy = y + size * 0.5;
    cairo_set_source_rgba(cr, 0.95, 0.95, 0.98, 0.9);
    cairo_rectangle(cr, cx - 1.0, cy - size * 0.18, 2.0, 2.0);
    cairo_fill(cr);
    cairo_rectangle(cr, cx - 1.0, cy - 0.5, 2.0, size * 0.30);
    cairo_fill(cr);
}

void draw_message_at(cairo_t* cr, int x, double y, int width,
                     const ChatMessage& msg, MessageLayout& ml, double scale)
{
    bool highlight = (msg.kind == "superchat" || msg.kind == "sub" || msg.kind == "bits");
    if (highlight) {
        double px = std::max(3.0, 4.0 * scale);
        double py = std::max(2.0, 4.0 * scale);
        double bx = x - px;
        double by = y - py;
        double bw = width + px * 2.0;
        double bh = ml.height + py * 2.0;
        double radius = std::max(5.0, 9.0 * scale);
        bool yt_card = (msg.platform == "yt");
        bool kick_card = (msg.platform == "kk");
        double ar = yt_card ? (alerts_mode ? alert_youtube_r : 1.0)
                            : kick_card ? (alerts_mode ? alert_kick_r : 0.33)
                                        : (alerts_mode ? alert_twitch_r : 0.75);
        double ag = yt_card ? (alerts_mode ? alert_youtube_g : 0.80)
                            : kick_card ? (alerts_mode ? alert_kick_g : 0.99)
                                        : (alerts_mode ? alert_twitch_g : 0.58);
        double ab = yt_card ? (alerts_mode ? alert_youtube_b : 0.35)
                            : kick_card ? (alerts_mode ? alert_kick_b : 0.10)
                                        : (alerts_mode ? alert_twitch_b : 1.0);
        cairo_set_source_rgba(cr, ar, ag, ab, 0.24);
        rounded_rect(cr, bx, by, bw, bh, radius);
        cairo_fill(cr);

        rounded_rect(cr, bx, by, bw, bh, radius);
        cairo_set_source_rgba(cr, ar, ag, ab, 0.55);
        cairo_set_line_width(cr, 1.0);
        cairo_stroke(cr);

        double edge_inset = radius;
        double edge_x1 = bx + edge_inset;
        double edge_x2 = bx + bw - edge_inset;
        if (edge_x2 > edge_x1) {
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
            cairo_set_source_rgba(cr, ar, ag, ab, 0.95);
            cairo_set_line_width(cr, std::max(1.6, 2.0 * scale));
            cairo_move_to(cr, edge_x1, by + 0.75);
            cairo_line_to(cr, edge_x2, by + 0.75);
            cairo_move_to(cr, edge_x1, by + bh - 0.75);
            cairo_line_to(cr, edge_x2, by + bh - 0.75);
            cairo_stroke(cr);
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
        }
    }

    if (msg.platform == "yt") {
        draw_platform_icon(cr, x, y + 1.0, ml.icon, true);
    } else if (msg.platform == "tw") {
        draw_platform_icon(cr, x, y + 1.0, ml.icon, false);
    } else if (msg.platform == "kk") {
        double s = ml.icon;
        double ix = x;
        double iy = y + 1.0;
        rounded_rect(cr, ix, iy, s, s, s * 0.24);
        cairo_set_source_rgb(cr, 0.33, 0.99, 0.10);
        cairo_fill(cr);
        cairo_set_source_rgb(cr, 0.03, 0.03, 0.04);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_set_line_width(cr, std::max(1.5, s * 0.13));
        cairo_move_to(cr, ix + s * 0.32, iy + s * 0.25);
        cairo_line_to(cr, ix + s * 0.32, iy + s * 0.75);
        cairo_move_to(cr, ix + s * 0.68, iy + s * 0.25);
        cairo_line_to(cr, ix + s * 0.37, iy + s * 0.50);
        cairo_line_to(cr, ix + s * 0.70, iy + s * 0.75);
        cairo_stroke(cr);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
    } else {
        draw_info_icon(cr, x, y + 1.0, ml.icon);
    }

    double r = 0.94, g = 0.93, b = 0.90, a = 0.96;
    if (msg.kind == "system") {
        r = 0.78;
        g = 0.78;
        b = 0.82;
        a = 0.82;
    }
    cairo_move_to(cr, ml.tx, y);
    outline_pango_layout(cr, ml.layout, std::max(1.2, 1.35 * scale));
    cairo_set_source_rgba(cr, r, g, b, a);
    cairo_move_to(cr, ml.tx, y);
    pango_cairo_show_layout(cr, ml.layout);
    if (ml.layout) {
        g_object_unref(ml.layout);
        ml.layout = nullptr;
    }
}

void draw_chat_content(cairo_t* cr, int pad, int top, int bottom, int content_w,
                       int font_size, double scale)
{
    const double gap = std::max(6.0, static_cast<double>(std::lround(12.0 * scale)));
    const double available = std::max(0.0, static_cast<double>(bottom - top));
    struct PlacedMessage {
        const ChatMessage* msg = nullptr;
        MessageLayout ml;
    };
    std::vector<PlacedMessage> traversed;
    double cursor_bottom = bottom + scroll_offset;
    bool exhausted = true;
    for (auto it = chat_messages.rbegin(); it != chat_messages.rend(); ++it) {
        MessageLayout ml = build_message_layout(cr, *it, pad, content_w, font_size, scale);
        traversed.push_back({&*it, ml});
        cursor_bottom -= ml.height;
        if (cursor_bottom <= top) {
            exhausted = false;
            break;
        }
        cursor_bottom -= gap;
    }
    if (exhausted && !traversed.empty()) {
        double total = -gap;
        for (const auto& item : traversed)
            total += item.ml.height + gap;
        double max_scroll = std::max(0.0, total - available);
        if (scroll_offset > max_scroll)
            scroll_offset = max_scroll;
    }
    if (!traversed.empty()) {
        cairo_save(cr);
        cairo_rectangle(cr, pad, top, content_w, std::max(0, bottom - top));
        cairo_clip(cr);
        double y_bottom = bottom + scroll_offset;
        for (auto& item : traversed) {
            double y = y_bottom - item.ml.height;
            if (y < bottom && y_bottom > top && item.ml.layout) {
                draw_message_at(cr, pad, y, content_w, *item.msg, item.ml, scale);
            } else if (item.ml.layout) {
                g_object_unref(item.ml.layout);
                item.ml.layout = nullptr;
            }
            y_bottom = y - gap;
        }
        cairo_restore(cr);
    }
}
