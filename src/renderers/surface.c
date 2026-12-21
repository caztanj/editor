typedef struct surface_clip_rect {
    int x;
    int y;
    int width;
    int height;
    bool active;
} Surface_Clip_Rect;

bool surface_clip_contains(const Surface_Clip_Rect *clip, int x, int y) {
    if (!clip || !clip->active) return true;

    return x >= clip->x && x < clip->x + clip->width &&
           y >= clip->y && y < clip->y + clip->height;
}

bool surface_clip_horizontal_bounds(const Surface_Clip_Rect *clip, int y, int surface_width, int *output_minimum_x, int *output_maximum_x) {
    int minimum_x = 0;
    int maximum_x = surface_width;

    if (clip && clip->active) {
        if (y < clip->y || y >= clip->y + clip->height) {
            return false;
        }

        minimum_x = MAX(minimum_x, clip->x);
        maximum_x = MIN(maximum_x, clip->x + clip->width);
    }

    if (minimum_x >= maximum_x) {
        return false;
    }

    if (output_minimum_x) *output_minimum_x = minimum_x;
    if (output_maximum_x) *output_maximum_x = maximum_x;

    return true;
}

bool surface_bytes_match_utf8_cstring(const u8 *bytes, int byte_count, const char *glyph) {
    int length = (int)strlen(glyph);

    if (byte_count != length) return false;

    for (int i = 0; i < length; i++) {
        if (bytes[i] != (u8)glyph[i]) return false;
    }

    return true;
}

bool surface_bytes_are_vertical_border(const u8 *bytes, int byte_count) {
    if (byte_count == 1 && (bytes[0] == '|' || bytes[0] == '+')) return true;

    return surface_bytes_match_utf8_cstring(bytes, byte_count, "\xe2\x94\x82") ||
           surface_bytes_match_utf8_cstring(bytes, byte_count, "\xe2\x94\x9c") ||
           surface_bytes_match_utf8_cstring(bytes, byte_count, "\xe2\x94\xa4") ||
           surface_bytes_match_utf8_cstring(bytes, byte_count, "\xe2\x95\xad") ||
           surface_bytes_match_utf8_cstring(bytes, byte_count, "\xe2\x95\xae") ||
           surface_bytes_match_utf8_cstring(bytes, byte_count, "\xe2\x95\xb0") ||
           surface_bytes_match_utf8_cstring(bytes, byte_count, "\xe2\x95\xaf");
}

const char *surface_box_border_glyph(int x, int y, int start_x, int start_y, int right_x, int bottom_y) {
    bool on_left   = (x == start_x);
    bool on_right  = (x == right_x);
    bool on_top    = (y == start_y);
    bool on_bottom = (y == bottom_y);

    if (on_top && on_left)     return "\xe2\x95\xad";
    if (on_top && on_right)    return "\xe2\x95\xae";
    if (on_bottom && on_left)  return "\xe2\x95\xb0";
    if (on_bottom && on_right) return "\xe2\x95\xaf";
    if (on_top || on_bottom)   return "\xe2\x94\x80";

    return "\xe2\x94\x82";
}

const char *surface_horizontal_line_glyph(int offset, int width, bool existing_is_vertical_border) {
    if (offset == 0 && existing_is_vertical_border) {
        return "\xe2\x94\x9c";
    }

    if (offset == width - 1 && width > 1 && existing_is_vertical_border) {
        return "\xe2\x94\xa4";
    }

    return "\xe2\x94\x80";
}

void surface_scrollbar_thumb_geometry(int track_height, float32 offset_y, float32 thumb_height_input, int *output_thumb_offset, int *output_thumb_height) {
    int thumb_height         = MIN(track_height, MAX(1, (int)(thumb_height_input + 0.5f)));
    int maximum_thumb_offset = MAX(0, track_height - thumb_height);
    int thumb_offset         = MIN(MAX(0, (int)(offset_y + 0.5f)), maximum_thumb_offset);

    if (output_thumb_offset) *output_thumb_offset = thumb_offset;
    if (output_thumb_height) *output_thumb_height = thumb_height;
}

bool surface_is_backdrop_empty_cell(u8 style, int byte_count, u8 first_byte) {
    return style == RENDER_STYLE_NORMAL && byte_count == 1 && first_byte == ' ';
}

bool surface_style_allows_line_highlight(u8 style) {
    return style != RENDER_STYLE_SELECTION &&
           style != RENDER_STYLE_SECONDARY_CURSOR &&
           style != RENDER_STYLE_MATCHING_BRACKET;
}
