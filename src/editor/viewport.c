int line_byte_to_render_column_capped_with_tab_width(String line, int byte_index, int maximum_render_column, int tab_width) {
    int effective_tab_width = MAX(1, tab_width);
    int render_column       = 0;
    int limit               = MIN(byte_index, line.count);

    int i = 0;

    while (i < limit && render_column < maximum_render_column) {
        u8 byte = line.data[i];

        if (byte == '\r') {
            i += 1;
            continue;
        }

        if (byte == '\t') {
            render_column += effective_tab_width - (render_column % effective_tab_width);
            i += 1;
        } else {
            int span = utf8_character_byte_count(line, i);

            if (span <= 0) break;

            render_column += utf8_character_display_width(line, i, span);
            i             += span;
        }
    }

    return render_column;
}

int line_byte_to_render_column_capped(String line, int byte_index, int maximum_render_column) {
    return line_byte_to_render_column_capped_with_tab_width(line, byte_index, maximum_render_column, get_tab_width());
}

int line_byte_to_render_column_with_tab_width(String line, int byte_index, int tab_width) {
    return line_byte_to_render_column_capped_with_tab_width(line, byte_index, INT32_MAX, tab_width);
}

int line_byte_to_render_column(String line, int byte_index) {
    return line_byte_to_render_column_capped_with_tab_width(line, byte_index, INT32_MAX, get_tab_width());
}

int line_render_column_to_byte_with_tab_width(String line, int target_render_column, int tab_width) {
    if (target_render_column <= 0) return 0;

    int effective_tab_width = MAX(1, tab_width);
    int render_column       = 0;
    int i                   = 0;

    while (i < line.count) {
        u8 byte = line.data[i];

        if (byte == '\r') {
            i += 1;
            continue;
        }

        int span = (byte == '\t') ? 1 : utf8_character_byte_count(line, i);

        if (span <= 0) break;

        int char_width         = (byte == '\t') ? (effective_tab_width - (render_column % effective_tab_width)) : utf8_character_display_width(line, i, span);
        int next_render_column = render_column + char_width;

        if (char_width > 0 && target_render_column < next_render_column) {
            return i;
        }

        render_column = next_render_column;

        i += span;
    }

    return line.count;
}

int line_render_column_to_byte(String line, int target_render_column) {
    return line_render_column_to_byte_with_tab_width(line, target_render_column, get_tab_width());
}

bool buffer_shows_git_gutter(const Buffer *buffer) {
    if (!settings.line_numbers || !settings.git_indicators || !buffer) return false;

    return buffer->git.status == GIT_FILE_STATUS_TRACKED || buffer->git.status == GIT_FILE_STATUS_UNTRACKED;
}

int get_gutter_width_for_width(const Buffer *buffer, int view_width) {
    if (!settings.line_numbers) return 0;

    int digits = 1;
    int lines  = buffer->lines.count;

    while (lines >= 10) {
        lines  /= 10;
        digits += 1;
    }

    int width = MAX(2, digits) + (buffer_shows_git_gutter(buffer) ? 2 : 1);

    if (width >= view_width) return 0;

    return width;
}

int get_gutter_width(Buffer *buffer) {
    return get_gutter_width_for_width(buffer, get_current_view_width());
}

int get_line_visual_rows_with_tab_width(String line, int text_width, int tab_width) {
    if (!settings.line_wrap || text_width <= 0 || line.count <= 0) return 1;
    if (tab_width > 0 && (s64)line.count * (s64)tab_width <= (s64)text_width) return 1;

    int render_column = line_byte_to_render_column_with_tab_width(line, line.count, tab_width);

    if (render_column == 0) return 1;

    return (render_column + text_width - 1) / text_width;
}

int get_line_visual_rows(String line, int text_width) {
    return get_line_visual_rows_with_tab_width(line, text_width, get_tab_width());
}

const Wrap_Row_Cache *ensure_wrap_row_cache(const Buffer *buffer, const View_Buffer_State *view_state, int text_width, int tab_width) {
    if (!buffer || !view_state || !settings.line_wrap || text_width <= 0 || buffer->lines.count <= 0) {
        return NULL;
    }

    Wrap_Row_Cache *cache = (Wrap_Row_Cache *)&view_state->wrap_row_cache;

    if (cache->valid &&
        cache->cached_edit_version == buffer->edit_version &&
        cache->cached_text_width == text_width &&
        cache->cached_tab_width == tab_width &&
        cache->cached_line_count == buffer->lines.count) {
        return cache;
    }

    int required_entries = buffer->lines.count + 1;

    if (required_entries > cache->capacity) {
        int new_capacity = MAX(required_entries, MAX(64, cache->capacity * 2));
        int *resized     = memory_resize(default_allocator, cache->prefix_visual_rows, (s64)cache->capacity * (s64)sizeof(int), (s64)new_capacity * (s64)sizeof(int));

        cache->prefix_visual_rows = resized;
        cache->capacity           = new_capacity;
    }

    int total_visual_rows         = 0;
    cache->prefix_visual_rows[0]  = 0;

    for (int row = 0; row < buffer->lines.count; row++) {
        total_visual_rows += get_line_visual_rows_with_tab_width(buffer->lines.data[row], text_width, tab_width);
        cache->prefix_visual_rows[row + 1] = total_visual_rows;
    }

    cache->cached_edit_version = buffer->edit_version;
    cache->cached_text_width   = text_width;
    cache->cached_tab_width    = tab_width;
    cache->cached_line_count   = buffer->lines.count;
    cache->valid               = true;

    return cache;
}

int wrap_row_cache_find_line_for_visual_row(const Wrap_Row_Cache *cache, int target_visual_row, int *output_wrap_offset) {
    if (!cache || !cache->valid || cache->cached_line_count <= 0) {
        if (output_wrap_offset) *output_wrap_offset = 0;
        return 0;
    }

    int total_visual_rows = cache->prefix_visual_rows[cache->cached_line_count];

    if (target_visual_row <= 0) {
        if (output_wrap_offset) *output_wrap_offset = 0;
        return 0;
    }

    if (target_visual_row >= total_visual_rows) {
        int last_line       = cache->cached_line_count - 1;
        int last_line_rows  = cache->prefix_visual_rows[cache->cached_line_count] - cache->prefix_visual_rows[last_line];

        if (output_wrap_offset) *output_wrap_offset = MAX(0, last_line_rows - 1);
        return last_line;
    }

    int low  = 0;
    int high = cache->cached_line_count - 1;

    while (low < high) {
        int middle = low + (high - low + 1) / 2;

        if (cache->prefix_visual_rows[middle] <= target_visual_row) {
            low = middle;
        } else {
            high = middle - 1;
        }
    }

    if (output_wrap_offset) {
        *output_wrap_offset = target_visual_row - cache->prefix_visual_rows[low];
    }

    return low;
}

bool active_renderer_supports_smooth_scroll(void);

int floor_float64_to_int(float64 value) {
    int integer = (int)value;

    if ((float64)integer > value) {
        integer -= 1;
    }

    return integer;
}

float64 absolute_float64(float64 value) {
    return (value < 0.0) ? -value : value;
}

void stop_view_smooth_scroll_animation(View_Buffer_State *view_state) {
    if (!view_state) return;

    view_state->pending_scroll_rows             = 0.0;
    view_state->scroll_animating                = false;
    view_state->scroll_last_update_milliseconds = 0;
}

void reset_view_smooth_scroll(View_Buffer_State *view_state) {
    if (!view_state) return;

    view_state->visual_row_fraction = 0.0;
    stop_view_smooth_scroll_animation(view_state);
}

void screen_position_to_buffer_position_precise(int view_index, int screen_x, float32 precise_y, int *output_x, int *output_y) {
    int view_start_x = 0;
    int view_width   = window_width;

    get_view_bounds(view_index, &view_start_x, &view_width);

    Buffer *buffer                = get_view_buffer(view_index);
    View_Buffer_State *view_state = get_view_buffer_state(view_index);
    int tab_width                 = get_buffer_tab_width(buffer);
    int gutter_width              = get_gutter_width_for_width(buffer, view_width);
    int text_width                = MAX(1, view_width - gutter_width);
    int content_height   = get_view_content_height();
    int maximum_screen_y = (view_state->visual_row_fraction > 0.0001) ? content_height : MAX(0, content_height - 1);
    int clamped_screen_y = MIN(MAX(0, floor_float64_to_int((float64)precise_y + view_state->visual_row_fraction)), maximum_screen_y);
    int local_x                   = MAX(0, screen_x - view_start_x - gutter_width);

    if (!settings.line_wrap) {
        int target_y = view_state->row_offset + clamped_screen_y;

        if (target_y >= buffer->lines.count) {
            target_y  = buffer->lines.count - 1;
            *output_y = target_y;
            *output_x = buffer->lines.data[target_y].count;

            return;
        }

        *output_y = target_y;
        *output_x = line_render_column_to_byte_with_tab_width(buffer->lines.data[target_y], view_state->column_offset + local_x, tab_width);

        return;
    }

    int file_row   = MIN(MAX(0, view_state->row_offset), buffer->lines.count - 1);
    int line_rows  = get_line_visual_rows_with_tab_width(buffer->lines.data[file_row], text_width, tab_width);
    int wrap_row   = MIN(MAX(0, view_state->wrap_offset), line_rows - 1);

    for (int row = 0; row < clamped_screen_y && file_row < buffer->lines.count; row++) {
        wrap_row += 1;

        if (wrap_row >= line_rows) {
            file_row += 1;
            wrap_row  = 0;

            if (file_row < buffer->lines.count) {
                line_rows = get_line_visual_rows_with_tab_width(buffer->lines.data[file_row], text_width, tab_width);
            }
        }
    }

    if (file_row >= buffer->lines.count) {
        int last_y = buffer->lines.count - 1;

        *output_y  = last_y;
        *output_x  = buffer->lines.data[last_y].count;

        return;
    }

    int clamped_local_x = (wrap_row + 1 < line_rows) ? MIN(local_x, text_width - 1) : MIN(local_x, text_width);

    *output_y           = file_row;
    *output_x           = line_render_column_to_byte_with_tab_width(buffer->lines.data[file_row], wrap_row * text_width + clamped_local_x, tab_width);
}

void screen_position_to_buffer_position(int view_index, int screen_x, int screen_y, int *output_x, int *output_y) {
    screen_position_to_buffer_position_precise(view_index, screen_x, (float32)screen_y, output_x, output_y);
}

bool can_scroll_wrapped_down(const Buffer *buffer, const View_Buffer_State *view_state, int text_width, int view_height) {
    int tab_width = get_buffer_tab_width(buffer);
    int row       = MIN(MAX(0, view_state->row_offset), buffer->lines.count - 1);

    if (buffer->lines.count - row - 1 > view_height) return true;

    int first_rows     = get_line_visual_rows_with_tab_width(buffer->lines.data[row], text_width, tab_width);
    int wrap_row       = MIN(MAX(0, view_state->wrap_offset), first_rows - 1);
    int remaining_rows = first_rows - wrap_row;

    if (remaining_rows > view_height) return true;

    for (int index = row + 1; index < buffer->lines.count; index++) {
        remaining_rows += get_line_visual_rows_with_tab_width(buffer->lines.data[index], text_width, tab_width);
        if (remaining_rows > view_height) return true;
    }

    return false;
}

void scroll_buffer_viewport_vertical(Buffer *buffer, View_Buffer_State *view_state, int delta_visual_rows, int view_width) {
    assert(buffer->lines.count > 0);

    int view_height           = get_view_content_height();
    view_state->manual_scroll = true;

    if (!settings.line_wrap) {
        view_state->wrap_offset    = 0;
        int maximum_row_offset     = MAX(0, buffer->lines.count - view_height);
        view_state->row_offset     = MIN(maximum_row_offset, MAX(0, view_state->row_offset + delta_visual_rows));
        return;
    }

    int tab_width    = get_buffer_tab_width(buffer);
    int gutter_width = get_gutter_width_for_width(buffer, view_width);
    int text_width   = MAX(1, view_width - gutter_width);
    const Wrap_Row_Cache *cache = ensure_wrap_row_cache(buffer, view_state, text_width, tab_width);

    if (cache != NULL) {
        int total_rows        = cache->prefix_visual_rows[cache->cached_line_count];
        int clamped_row       = MIN(MAX(0, view_state->row_offset), buffer->lines.count - 1);
        int line_rows         = cache->prefix_visual_rows[clamped_row + 1] - cache->prefix_visual_rows[clamped_row];
        int clamped_wrap      = MIN(MAX(0, view_state->wrap_offset), MAX(0, line_rows - 1));
        int current_visual    = cache->prefix_visual_rows[clamped_row] + clamped_wrap;
        int maximum_visual    = MAX(0, total_rows - view_height);
        int target_visual     = MIN(maximum_visual, MAX(0, current_visual + delta_visual_rows));
        int target_wrap       = 0;
        int target_row        = wrap_row_cache_find_line_for_visual_row(cache, target_visual, &target_wrap);

        view_state->row_offset  = target_row;
        view_state->wrap_offset = target_wrap;

        return;
    }

    int row          = MIN(MAX(0, view_state->row_offset), buffer->lines.count - 1);
    int first_rows   = get_line_visual_rows_with_tab_width(buffer->lines.data[row], text_width, tab_width);
    int wrap_row     = MIN(MAX(0, view_state->wrap_offset), first_rows - 1);

    if (delta_visual_rows < 0) {
        int steps = -delta_visual_rows;

        while (steps > 0) {
            if (wrap_row > 0) {
                wrap_row -= 1;
                steps    -= 1;
            } else if (row > 0) {
                row      -= 1;
                wrap_row  = get_line_visual_rows_with_tab_width(buffer->lines.data[row], text_width, tab_width) - 1;
                steps    -= 1;
            } else {
                break;
            }
        }
    } else if (delta_visual_rows > 0) {
        int steps = delta_visual_rows;

        view_state->row_offset  = row;
        view_state->wrap_offset = wrap_row;

        while (steps > 0 && can_scroll_wrapped_down(buffer, view_state, text_width, view_height)) {
            int line_rows = get_line_visual_rows_with_tab_width(buffer->lines.data[row], text_width, tab_width);

            if (wrap_row + 1 < line_rows) {
                wrap_row += 1;
            } else if (row + 1 < buffer->lines.count) {
                row      += 1;
                wrap_row  = 0;
            } else {
                break;
            }

            view_state->row_offset  = row;
            view_state->wrap_offset = wrap_row;
            steps                  -= 1;
        }
    }

    view_state->row_offset  = row;
    view_state->wrap_offset = wrap_row;
}

void scroll_buffer_viewport_horizontal(View_Buffer_State *view_state, int delta_columns) {
    if (settings.line_wrap) return;

    view_state->manual_scroll = true;
    view_state->column_offset = MAX(0, view_state->column_offset + delta_columns);
}

void get_view_vertical_scroll_bounds(const Buffer *buffer, const View_Buffer_State *view_state, int view_width, float64 *output_current_row, int *output_total_rows) {
    if (!buffer || !view_state || buffer->lines.count <= 0) {
        if (output_current_row != NULL) *output_current_row = 0.0;
        if (output_total_rows != NULL)  *output_total_rows  = 0;

        return;
    }

    if (!settings.line_wrap) {
        if (output_current_row != NULL) *output_current_row = (float64)view_state->row_offset + view_state->visual_row_fraction;
        if (output_total_rows != NULL)  *output_total_rows  = buffer->lines.count;

        return;
    }

    int tab_width               = get_buffer_tab_width(buffer);
    int gutter_width            = get_gutter_width_for_width(buffer, view_width);
    int text_width              = MAX(1, view_width - gutter_width);
    const Wrap_Row_Cache *cache = ensure_wrap_row_cache(buffer, view_state, text_width, tab_width);

    if (cache != NULL) {
        int clamped_row  = MIN(MAX(0, view_state->row_offset), buffer->lines.count - 1);
        int line_rows    = cache->prefix_visual_rows[clamped_row + 1] - cache->prefix_visual_rows[clamped_row];
        int clamped_wrap = MIN(MAX(0, view_state->wrap_offset), MAX(0, line_rows - 1));
        int total_rows   = cache->prefix_visual_rows[cache->cached_line_count];
        int current_row  = cache->prefix_visual_rows[clamped_row] + clamped_wrap;

        if (output_current_row != NULL) *output_current_row = (float64)current_row + view_state->visual_row_fraction;
        if (output_total_rows != NULL)  *output_total_rows  = total_rows;

        return;
    }

    if (output_current_row != NULL) *output_current_row = (float64)view_state->row_offset + view_state->visual_row_fraction;
    if (output_total_rows != NULL)  *output_total_rows  = buffer->lines.count;
}

bool step_view_viewport_by_visual_rows(Buffer *buffer, View_Buffer_State *view_state, int delta_visual_rows, int view_width) {
    int previous_row_offset  = view_state->row_offset;
    int previous_wrap_offset = view_state->wrap_offset;

    scroll_buffer_viewport_vertical(buffer, view_state, delta_visual_rows, view_width);

    return view_state->row_offset != previous_row_offset || view_state->wrap_offset != previous_wrap_offset;
}

void scroll_buffer_viewport_smooth(Buffer *buffer, View_Buffer_State *view_state, float64 delta_rows, int view_width) {
    if (!buffer || !view_state || buffer->lines.count <= 0) return;

    view_state->manual_scroll = true;

    if (!active_renderer_supports_smooth_scroll()) {
        int quantized_rows = (delta_rows < 0.0) ? floor_float64_to_int(delta_rows - 0.5) : (int)(delta_rows + 0.5);

        reset_view_smooth_scroll(view_state);
        scroll_buffer_viewport_vertical(buffer, view_state, quantized_rows, view_width);

        return;
    }

    u64 now = get_time_milliseconds();

    if (!view_state->scroll_animating) {
        view_state->scroll_last_update_milliseconds = (now > 16) ? (now - 16) : 0;
    }

    view_state->pending_scroll_rows += delta_rows;
    view_state->scroll_animating     = (absolute_float64(view_state->pending_scroll_rows) >= 0.005);
}

void set_buffer_viewport_scroll_position(Buffer *buffer, View_Buffer_State *view_state, float64 row_position, int view_width) {
    if (!buffer || !view_state || buffer->lines.count <= 0) return;

    int view_height = get_view_content_height();

    view_state->manual_scroll = true;
    reset_view_smooth_scroll(view_state);

    if (!settings.line_wrap) {
        float64 maximum_scroll = (float64)MAX(0, buffer->lines.count - view_height);
        float64 clamped        = MIN(MAX(0.0, row_position), maximum_scroll);
        int target_row         = floor_float64_to_int(clamped);

        view_state->row_offset          = MIN(MAX(0, target_row), buffer->lines.count - 1);
        view_state->wrap_offset         = 0;
        view_state->visual_row_fraction = (clamped >= maximum_scroll - 0.0001) ? 0.0 : (clamped - (float64)target_row);

        return;
    }

    int tab_width               = get_buffer_tab_width(buffer);
    int gutter_width            = get_gutter_width_for_width(buffer, view_width);
    int text_width              = MAX(1, view_width - gutter_width);
    const Wrap_Row_Cache *cache = ensure_wrap_row_cache(buffer, view_state, text_width, tab_width);

    if (cache != NULL) {
        int total_visual_rows  = cache->prefix_visual_rows[cache->cached_line_count];
        float64 maximum_scroll = (float64)MAX(0, total_visual_rows - view_height);
        float64 clamped        = MIN(MAX(0.0, row_position), maximum_scroll);
        int target_visual_row  = floor_float64_to_int(clamped);
        int target_wrap_offset = 0;
        int target_row         = wrap_row_cache_find_line_for_visual_row(cache, target_visual_row, &target_wrap_offset);

        view_state->row_offset          = target_row;
        view_state->wrap_offset         = target_wrap_offset;
        view_state->visual_row_fraction = (clamped >= maximum_scroll - 0.0001) ? 0.0 : (clamped - (float64)target_visual_row);

        return;
    }
}

bool view_state_has_active_scroll_animation(const View_Buffer_State *view_state) {
    return view_state != NULL && view_state->manual_scroll && view_state->scroll_animating;
}

bool has_active_editor_scroll_animation(void) {
    if (!active_renderer_supports_smooth_scroll() || editor_mode != MODE_NORMAL || views.count <= 0) {
        return false;
    }

    if (views.count >= 2 && window_width >= 3) {
        return view_state_has_active_scroll_animation(get_view_buffer_state(0)) || view_state_has_active_scroll_animation(get_view_buffer_state(1));
    }

    return view_state_has_active_scroll_animation(get_current_view_state());
}

bool update_view_smooth_scroll_animation(Buffer *buffer, View_Buffer_State *view_state, int view_width, u64 now) {
    if (!buffer || !view_state || !view_state->scroll_animating) return false;

    if (!view_state->manual_scroll) {
        stop_view_smooth_scroll_animation(view_state);
        return false;
    }

    if (!active_renderer_supports_smooth_scroll()) {
        int quantized_rows = (view_state->pending_scroll_rows < 0.0)
            ? floor_float64_to_int(view_state->pending_scroll_rows - 0.5)
            : (int)(view_state->pending_scroll_rows + 0.5);

        reset_view_smooth_scroll(view_state);

        if (quantized_rows != 0) {
            scroll_buffer_viewport_vertical(buffer, view_state, quantized_rows, view_width);
        }

        return true;
    }

    float64 delta_seconds = 0.016;

    if (view_state->scroll_last_update_milliseconds > 0 && now > view_state->scroll_last_update_milliseconds) {
        delta_seconds = (float64)(now - view_state->scroll_last_update_milliseconds) / 1000.0;
        delta_seconds = MIN(MAX(0.001, delta_seconds), 0.05);
    }

    view_state->scroll_last_update_milliseconds = now;

    float64 remaining = view_state->pending_scroll_rows;
    float64 step      = remaining;

    if (absolute_float64(remaining) >= 0.01) {
        float64 decay_argument = delta_seconds * 28.0;
        float64 step_factor    = 1.0 - 1.0 / (1.0 + decay_argument + 0.5 * decay_argument * decay_argument);

        step = remaining * step_factor;

        if (absolute_float64(remaining - step) < 0.01) {
            step = remaining;
        }
    }

    view_state->pending_scroll_rows -= step;
    view_state->visual_row_fraction += step;

    while (view_state->visual_row_fraction >= 1.0) {
        if (!step_view_viewport_by_visual_rows(buffer, view_state, 1, view_width)) {
            view_state->visual_row_fraction = 0.0;
            view_state->pending_scroll_rows = 0.0;
            view_state->scroll_animating    = false;

            return true;
        }

        view_state->visual_row_fraction -= 1.0;
    }

    while (view_state->visual_row_fraction < 0.0) {
        if (!step_view_viewport_by_visual_rows(buffer, view_state, -1, view_width)) {
            view_state->visual_row_fraction = 0.0;
            view_state->pending_scroll_rows = 0.0;
            view_state->scroll_animating    = false;

            return true;
        }

        view_state->visual_row_fraction += 1.0;
    }

    int view_height = get_view_content_height();

    if (!settings.line_wrap && view_state->row_offset >= MAX(0, buffer->lines.count - view_height)) {
        view_state->visual_row_fraction = 0.0;

        if (view_state->pending_scroll_rows > 0.0) {
            view_state->pending_scroll_rows = 0.0;
        }
    }

    if (absolute_float64(view_state->pending_scroll_rows) < 0.005) {
        view_state->pending_scroll_rows = 0.0;
        view_state->scroll_animating    = false;
    }

    return true;
}

bool update_editor_scroll_animations(void) {
    if (editor_mode != MODE_NORMAL || views.count <= 0) return false;

    u64 now      = get_time_milliseconds();
    bool updated = false;

    if (views.count >= 2 && window_width >= 3) {
        for (int view_index = 0; view_index < 2; view_index++) {
            int start_x = 0;
            int width   = window_width;

            get_view_bounds(view_index, &start_x, &width);

            if (update_view_smooth_scroll_animation(get_view_buffer(view_index), get_view_buffer_state(view_index), width, now)) {
                updated = true;
            }
        }
    } else {
        updated = update_view_smooth_scroll_animation(get_current_buffer(), get_current_view_state(), window_width, now);
    }

    return updated;
}

void scroll_unwrapped(Buffer *buffer, View_Buffer_State *view_state, String line, int text_width) {
    int view_height         = get_view_content_height();
    view_state->wrap_offset = 0;

    if (view_state->manual_scroll) {
        int maximum_row_offset = MAX(0, buffer->lines.count - view_height);

        if (view_state->row_offset < 0) {
            view_state->row_offset          = 0;
            view_state->visual_row_fraction = 0.0;
        } else if (view_state->row_offset >= maximum_row_offset) {
            view_state->row_offset          = maximum_row_offset;
            view_state->visual_row_fraction = 0.0;
        }

        if (view_state->column_offset < 0) view_state->column_offset = 0;

        view_state->screen_y = view_state->cursor_y - view_state->row_offset;
        view_state->screen_x = view_state->render_column - view_state->column_offset;

        return;
    }

    if (view_state->row_offset < 0) {
        view_state->row_offset          = 0;
        view_state->visual_row_fraction = 0.0;
    }

    if (view_state->cursor_y < view_state->row_offset ||
        (view_state->cursor_y == view_state->row_offset && view_state->visual_row_fraction > 0.0001)) {
        view_state->row_offset          = view_state->cursor_y;
        view_state->visual_row_fraction = 0.0;
    }

    if (view_state->cursor_y >= view_state->row_offset + view_height) {
        view_state->row_offset          = view_state->cursor_y - view_height + 1;
        view_state->visual_row_fraction = 0.0;
    }

    if (view_state->render_column >= view_state->column_offset + text_width) {
        view_state->column_offset = view_state->render_column - text_width + 1;
    }

    int margin_x = MIN(8, text_width / 4);

    if (view_state->render_column < view_state->column_offset + margin_x) {
        view_state->column_offset = MAX(0, view_state->render_column - margin_x);
    }

    if (view_state->column_offset > 0) {
        int needed_render_column  = view_state->column_offset + text_width - 1;
        int line_render_width     = line_byte_to_render_column_capped_with_tab_width(line, line.count, needed_render_column, get_buffer_tab_width(buffer));
        int maximum_column_offset = MAX(0, line_render_width - text_width + 1);

        if (view_state->column_offset > maximum_column_offset) {
            view_state->column_offset = maximum_column_offset;
        }
    }

    view_state->screen_y = view_state->cursor_y - view_state->row_offset;
    view_state->screen_x = view_state->render_column - view_state->column_offset;
}

int compute_wrapped_cursor_visual_y(const Buffer *buffer, const View_Buffer_State *view_state, int cursor_wrap_row, int text_width, int view_height) {
    if (view_state->cursor_y < view_state->row_offset ||
        (view_state->cursor_y == view_state->row_offset && cursor_wrap_row < view_state->wrap_offset)) {
        return -1;
    }

    if (view_state->cursor_y == view_state->row_offset) {
        return cursor_wrap_row - view_state->wrap_offset;
    }

    int tab_width = get_buffer_tab_width(buffer);
    int top_rows  = get_line_visual_rows_with_tab_width(buffer->lines.data[view_state->row_offset], text_width, tab_width);
    int visual_y  = top_rows - view_state->wrap_offset;

    for (int row = view_state->row_offset + 1; row < view_state->cursor_y && visual_y <= view_height; row++) {
        visual_y += get_line_visual_rows_with_tab_width(buffer->lines.data[row], text_width, tab_width);
    }

    return visual_y + cursor_wrap_row;
}

void step_wrapped_viewport_backward(Buffer *buffer, int start_row, int start_wrap_row, int visual_rows_back, int text_width, int *output_row, int *output_wrap_row) {
    int tab_width = get_buffer_tab_width(buffer);
    int remaining = MAX(0, visual_rows_back);
    int row       = start_row;
    int wrap_row  = start_wrap_row;

    while (remaining > 0) {
        if (wrap_row > 0) {
            int take   = MIN(remaining, wrap_row);
            wrap_row  -= take;
            remaining -= take;
        } else if (row > 0) {
            row       -= 1;
            wrap_row   = get_line_visual_rows_with_tab_width(buffer->lines.data[row], text_width, tab_width) - 1;
            remaining -= 1;
        } else {
            break;
        }
    }

    *output_row      = row;
    *output_wrap_row = wrap_row;
}

void scroll_wrapped(Buffer *buffer, View_Buffer_State *view_state, String line, int text_width) {
    int tab_width   = get_buffer_tab_width(buffer);
    int view_height = get_view_content_height();

    view_state->column_offset = 0;

    int total_rows      = get_line_visual_rows_with_tab_width(line, text_width, tab_width);
    int cursor_wrap_row = MIN(total_rows - 1, view_state->render_column / text_width);

    if (view_state->manual_scroll) {
        view_state->row_offset  = MIN(MAX(0, view_state->row_offset), buffer->lines.count - 1);
        int top_rows            = get_line_visual_rows_with_tab_width(buffer->lines.data[view_state->row_offset], text_width, tab_width);
        view_state->wrap_offset = MIN(MAX(0, view_state->wrap_offset), top_rows - 1);

        int visual_y    = compute_wrapped_cursor_visual_y(buffer, view_state, cursor_wrap_row, text_width, view_height);
        int wrap_column = view_state->render_column - cursor_wrap_row * text_width;

        if (wrap_column >= text_width) wrap_column = text_width - 1;

        view_state->screen_y = visual_y;
        view_state->screen_x = wrap_column;

        return;
    }

    int clamped_row_offset = MIN(MAX(0, view_state->row_offset), buffer->lines.count - 1);

    if (clamped_row_offset != view_state->row_offset) {
        view_state->row_offset          = clamped_row_offset;
        view_state->wrap_offset         = 0;
        view_state->visual_row_fraction = 0.0;
    }

    int top_rows            = get_line_visual_rows_with_tab_width(buffer->lines.data[view_state->row_offset], text_width, tab_width);
    int clamped_wrap_offset = MIN(MAX(0, view_state->wrap_offset), top_rows - 1);

    if (clamped_wrap_offset != view_state->wrap_offset) {
        view_state->wrap_offset         = clamped_wrap_offset;
        view_state->visual_row_fraction = 0.0;
    }

    if (view_state->cursor_y < view_state->row_offset ||
        (view_state->cursor_y == view_state->row_offset &&
         (cursor_wrap_row < view_state->wrap_offset ||
          (cursor_wrap_row == view_state->wrap_offset && view_state->visual_row_fraction > 0.0001)))) {
        view_state->row_offset          = view_state->cursor_y;
        view_state->wrap_offset         = cursor_wrap_row;
        view_state->visual_row_fraction = 0.0;
    }

    int visual_y = compute_wrapped_cursor_visual_y(buffer, view_state, cursor_wrap_row, text_width, view_height);

    if (visual_y >= view_height) {
        step_wrapped_viewport_backward(buffer, view_state->cursor_y, cursor_wrap_row, view_height - 1, text_width, &view_state->row_offset, &view_state->wrap_offset);
        view_state->visual_row_fraction = 0.0;
        visual_y                        = MAX(0, view_height - 1);
    }

    int wrap_column = view_state->render_column - cursor_wrap_row * text_width;

    if (wrap_column >= text_width) wrap_column = text_width - 1;

    view_state->screen_y = visual_y;
    view_state->screen_x = wrap_column;
}

void scroll_buffer_for_width(Buffer *buffer, View_Buffer_State *view_state, int view_width) {
    assert(view_state->cursor_y >= 0 && view_state->cursor_y < buffer->lines.count);

    if (!active_renderer_supports_smooth_scroll()) {
        reset_view_smooth_scroll(view_state);
    } else if (!view_state->manual_scroll) {
        stop_view_smooth_scroll_animation(view_state);
    }

    String line               = buffer->lines.data[view_state->cursor_y];
    view_state->render_column = line_byte_to_render_column_with_tab_width(line, view_state->cursor_x, get_buffer_tab_width(buffer));

    int gutter_width = get_gutter_width_for_width(buffer, view_width);
    int text_width   = MAX(1, view_width - gutter_width);

    if (settings.line_wrap) {
        scroll_wrapped(buffer, view_state, line, text_width);
    } else {
        scroll_unwrapped(buffer, view_state, line, text_width);
    }
}

void center_cursor_in_viewport(Buffer *buffer, View_Buffer_State *view_state) {
    if (!buffer || !view_state || buffer->lines.count == 0) return;
    assert(view_state->cursor_y >= 0 && view_state->cursor_y < buffer->lines.count);

    int active_start_x = 0;
    int active_width   = window_width;

    if (views.count >= 2 && window_width >= 3) {
        get_view_bounds(current_view, &active_start_x, &active_width);
    }

    int view_height           = get_view_content_height();
    view_state->manual_scroll = false;

    reset_view_smooth_scroll(view_state);

    if (!settings.line_wrap) {
        int maximum_row_offset = MAX(0, buffer->lines.count - view_height);
        view_state->row_offset = MIN(maximum_row_offset, MAX(0, view_state->cursor_y - view_height / 2));
        view_state->wrap_offset = 0;
    } else {
        int tab_width             = get_buffer_tab_width(buffer);
        String line               = buffer->lines.data[view_state->cursor_y];
        view_state->render_column = line_byte_to_render_column_with_tab_width(line, view_state->cursor_x, tab_width);

        int gutter_width    = get_gutter_width_for_width(buffer, active_width);
        int text_width      = MAX(1, active_width - gutter_width);
        int total_rows      = get_line_visual_rows_with_tab_width(line, text_width, tab_width);
        int cursor_wrap_row = MIN(total_rows - 1, view_state->render_column / text_width);

        int rows_below_cursor = (total_rows - 1) - cursor_wrap_row;

        for (int row = view_state->cursor_y + 1; row < buffer->lines.count && rows_below_cursor < view_height; row++) {
            rows_below_cursor += get_line_visual_rows_with_tab_width(buffer->lines.data[row], text_width, tab_width);
        }

        int desired_rows_above = view_height / 2;
        int minimum_rows_above = MAX(0, view_height - 1 - rows_below_cursor);
        int visual_rows_above  = MAX(desired_rows_above, minimum_rows_above);

        step_wrapped_viewport_backward(buffer, view_state->cursor_y, cursor_wrap_row, visual_rows_above, text_width, &view_state->row_offset, &view_state->wrap_offset);

        view_state->column_offset = 0;
    }

    scroll_buffer_for_width(buffer, view_state, active_width);
}

void move_current_cursor_to_line_and_column(int line_number, int column_number) {
    if (buffers.count == 0) return;

    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();

    if (buffer->lines.count <= 0) return;

    int target_y = MIN(MAX(0, line_number - 1), buffer->lines.count - 1);
    String line  = buffer->lines.data[target_y];

    int target_column = MAX(0, column_number - 1);
    int target_x      = 0;

    for (int character_index = 0; character_index < target_column && target_x < line.count; character_index++) {
        int next_x = next_utf8_character_index(line, target_x);

        if (next_x <= target_x) break;

        target_x = next_x;
    }

    clear_extra_cursors(view_state);
    reset_cursor_preferred_columns(view_state);

    view_state->has_selection = false;
    view_state->cursor_y      = target_y;
    view_state->cursor_x      = target_x;

    center_cursor_in_viewport(buffer, view_state);
}

void scroll(void) {
    if (views.count >= 2 && window_width >= 3) {
        int other_view    = (current_view + 1) % 2;
        int other_start_x = 0;
        int other_width   = window_width;

        get_view_bounds(other_view, &other_start_x, &other_width);
        scroll_buffer_for_width(get_view_buffer(other_view), get_view_buffer_state(other_view), other_width);

        int active_start_x = 0;
        int active_width   = window_width;

        get_view_bounds(current_view, &active_start_x, &active_width);
        scroll_buffer_for_width(get_current_buffer(), get_current_view_state(), active_width);

        return;
    }

    scroll_buffer_for_width(get_current_buffer(), get_current_view_state(), window_width);
}
