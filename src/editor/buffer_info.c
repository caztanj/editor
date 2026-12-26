typedef struct buffer_info_snapshot {
    char display_name[256];
    char full_path[1024];
    char symlink_target[1024];
    char status_text[128];
    char git_text[160];
    char size_text[128];
    char modified_time_text[64];
    char indentation_text[64];
    char line_ending_text[64];
    char encoding_text[64];
    char statistics_text[128];
    char selection_text[128];
    char cursor_text[128];
    char character_text[128];
    char history_text[64];
    const char *language_name;
    int line_count;
    s64 word_count;
    s64 character_count;
    s64 buffer_byte_size;
    int cursor_line;
    int cursor_column;
    int cursor_count;
    int selected_line_count;
    s64 selected_word_count;
    s64 selected_character_count;
    int undo_step_count;
    int redo_step_count;
    bool has_path;
    bool has_symlink_target;
    bool has_modified_time;
    bool has_git;
    bool has_selection;
    bool copied_feedback;
} Buffer_Info_Snapshot;

struct buffer_info_state {
    String goto_line_query;
    Text_Input goto_line_text_input;
    int goto_line_saved_cursor_x;
    int goto_line_saved_cursor_y;
    bool goto_line_saved_has_selection;
    int goto_line_saved_selection_anchor_x;
    int goto_line_saved_selection_anchor_y;
    int goto_line_saved_row_offset;
    int goto_line_saved_wrap_offset;
    int goto_line_saved_column_offset;
    bool goto_line_saved_manual_scroll;
    int goto_line_saved_vertical_cursor_direction;
    int goto_line_saved_vertical_cursor_steps;
    Array_Cursor_State goto_line_saved_extra_cursors;

    Buffer_Info_Snapshot buffer_info_snapshot;

    String set_syntax_dialog_query;
    Text_Input set_syntax_dialog_text_input;
    Array_Int set_syntax_dialog_entries;
    int set_syntax_dialog_index;
    Dialog_Scroll_State set_syntax_dialog_scroll;
};

#define goto_line_query                         (active_editor_context->buffer_info_state->goto_line_query)
#define goto_line_text_input                    (active_editor_context->buffer_info_state->goto_line_text_input)
#define goto_line_saved_cursor_x                (active_editor_context->buffer_info_state->goto_line_saved_cursor_x)
#define goto_line_saved_cursor_y                (active_editor_context->buffer_info_state->goto_line_saved_cursor_y)
#define goto_line_saved_has_selection           (active_editor_context->buffer_info_state->goto_line_saved_has_selection)
#define goto_line_saved_selection_anchor_x      (active_editor_context->buffer_info_state->goto_line_saved_selection_anchor_x)
#define goto_line_saved_selection_anchor_y      (active_editor_context->buffer_info_state->goto_line_saved_selection_anchor_y)
#define goto_line_saved_row_offset              (active_editor_context->buffer_info_state->goto_line_saved_row_offset)
#define goto_line_saved_wrap_offset             (active_editor_context->buffer_info_state->goto_line_saved_wrap_offset)
#define goto_line_saved_column_offset           (active_editor_context->buffer_info_state->goto_line_saved_column_offset)
#define goto_line_saved_manual_scroll           (active_editor_context->buffer_info_state->goto_line_saved_manual_scroll)
#define goto_line_saved_vertical_cursor_direction (active_editor_context->buffer_info_state->goto_line_saved_vertical_cursor_direction)
#define goto_line_saved_vertical_cursor_steps   (active_editor_context->buffer_info_state->goto_line_saved_vertical_cursor_steps)
#define goto_line_saved_extra_cursors           (active_editor_context->buffer_info_state->goto_line_saved_extra_cursors)
#define buffer_info_snapshot                    (active_editor_context->buffer_info_state->buffer_info_snapshot)
#define set_syntax_dialog_query                 (active_editor_context->buffer_info_state->set_syntax_dialog_query)
#define set_syntax_dialog_text_input            (active_editor_context->buffer_info_state->set_syntax_dialog_text_input)
#define set_syntax_dialog_entries               (active_editor_context->buffer_info_state->set_syntax_dialog_entries)
#define set_syntax_dialog_index                 (active_editor_context->buffer_info_state->set_syntax_dialog_index)
#define set_syntax_dialog_scroll                (active_editor_context->buffer_info_state->set_syntax_dialog_scroll)

bool parse_goto_line_query(String query, int current_line_number, int *output_line_number, int *output_column_number) {
    int start = 0;
    int end   = query.count;

    while (start < end && (query.data[start] == ' ' || query.data[start] == '\t')) {
        start += 1;
    }

    while (end > start && (query.data[end - 1] == ' ' || query.data[end - 1] == '\t')) {
        end -= 1;
    }

    if (start >= end) return false;

    const int maximum_parsed_value = 1000000000;
    int index                      = start;
    bool has_line_digits           = false;
    int line_number                = 0;

    while (index < end && query.data[index] >= '0' && query.data[index] <= '9') {
        has_line_digits = true;
        int digit       = (int)(query.data[index] - '0');

        if (line_number <= (maximum_parsed_value - digit) / 10) {
            line_number = line_number * 10 + digit;
        } else {
            line_number = maximum_parsed_value;
        }

        index += 1;
    }

    bool has_colon          = false;
    bool has_column_digits  = false;
    int column_number       = 1;

    if (index < end && query.data[index] == ':') {
        has_colon     = true;
        index        += 1;
        column_number = 0;

        while (index < end && query.data[index] >= '0' && query.data[index] <= '9') {
            has_column_digits = true;
            int digit         = (int)(query.data[index] - '0');

            if (column_number <= (maximum_parsed_value - digit) / 10) {
                column_number = column_number * 10 + digit;
            } else {
                column_number = maximum_parsed_value;
            }

            index += 1;
        }
    }

    if (index != end) return false;
    if (!has_line_digits && !has_column_digits) return false;

    if (!has_line_digits) {
        line_number = current_line_number;
    }

    if (!has_colon || !has_column_digits) {
        column_number = 1;
    }

    if (output_line_number) {
        *output_line_number = MAX(1, line_number);
    }

    if (output_column_number) {
        *output_column_number = MAX(1, column_number);
    }

    return true;
}

void restore_goto_line_saved_state(Buffer *buffer, View_Buffer_State *view_state) {
    int clamped_y = MIN(MAX(0, goto_line_saved_cursor_y), buffer->lines.count - 1);

    view_state->cursor_y                  = clamped_y;
    view_state->cursor_x                  = MIN(MAX(0, goto_line_saved_cursor_x), buffer->lines.data[clamped_y].count);
    view_state->has_selection             = goto_line_saved_has_selection;

    int anchor_y = MIN(MAX(0, goto_line_saved_selection_anchor_y), buffer->lines.count - 1);

    view_state->selection_anchor_y        = anchor_y;
    view_state->selection_anchor_x        = MIN(MAX(0, goto_line_saved_selection_anchor_x), buffer->lines.data[anchor_y].count);
    view_state->row_offset                = goto_line_saved_row_offset;
    view_state->wrap_offset               = goto_line_saved_wrap_offset;
    view_state->column_offset             = goto_line_saved_column_offset;
    view_state->manual_scroll             = goto_line_saved_manual_scroll;
    view_state->vertical_cursor_direction = goto_line_saved_vertical_cursor_direction;
    view_state->vertical_cursor_steps     = goto_line_saved_vertical_cursor_steps;
    view_state->visual_row_fraction       = 0.0;
    view_state->pending_scroll_rows       = 0.0;
    view_state->scroll_animating          = false;

    copy_cursor_state_array(&view_state->extra_cursors, &goto_line_saved_extra_cursors);
    reset_cursor_preferred_columns(view_state);
    normalize_and_merge_cursors(buffer, view_state);
}

void open_goto_line(void) {
    if (buffers.count == 0) return;

    View_Buffer_State *view_state = get_current_view_state();

    goto_line_saved_cursor_x                  = view_state->cursor_x;
    goto_line_saved_cursor_y                  = view_state->cursor_y;
    goto_line_saved_has_selection             = view_state->has_selection;
    goto_line_saved_selection_anchor_x        = view_state->selection_anchor_x;
    goto_line_saved_selection_anchor_y        = view_state->selection_anchor_y;
    goto_line_saved_row_offset                = view_state->row_offset;
    goto_line_saved_wrap_offset               = view_state->wrap_offset;
    goto_line_saved_column_offset             = view_state->column_offset;
    goto_line_saved_manual_scroll             = view_state->manual_scroll;
    goto_line_saved_vertical_cursor_direction = view_state->vertical_cursor_direction;
    goto_line_saved_vertical_cursor_steps     = view_state->vertical_cursor_steps;

    array_cursor_state_free(&goto_line_saved_extra_cursors);
    goto_line_saved_extra_cursors = clone_cursor_state_array(&view_state->extra_cursors);

    goto_line_query.count = 0;

    text_input_reset_keeping_text(&goto_line_text_input);

    editor_mode = MODE_GOTO_LINE;
}

void update_goto_line_preview(void) {
    if (buffers.count == 0) return;

    int line_number   = 1;
    int column_number = 1;

    if (parse_goto_line_query(goto_line_query, goto_line_saved_cursor_y + 1, &line_number, &column_number)) {
        move_current_cursor_to_line_and_column(line_number, column_number);
    } else {
        restore_goto_line_saved_state(get_current_buffer(), get_current_view_state());
    }
}

void cancel_goto_line(void) {
    editor_mode = MODE_NORMAL;

    if (buffers.count > 0) {
        restore_goto_line_saved_state(get_current_buffer(), get_current_view_state());
    }

    array_cursor_state_free(&goto_line_saved_extra_cursors);
}

void confirm_goto_line(void) {
    editor_mode = MODE_NORMAL;

    if (buffers.count == 0) {
        array_cursor_state_free(&goto_line_saved_extra_cursors);
        return;
    }

    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    int line_number               = 1;
    int column_number             = 1;

    if (!parse_goto_line_query(goto_line_query, goto_line_saved_cursor_y + 1, &line_number, &column_number)) {
        restore_goto_line_saved_state(buffer, view_state);
        array_cursor_state_free(&goto_line_saved_extra_cursors);
        return;
    }

    move_current_cursor_to_line_and_column(line_number, column_number);

    if (view_state->cursor_x != goto_line_saved_cursor_x || view_state->cursor_y != goto_line_saved_cursor_y || goto_line_saved_extra_cursors.count > 0) {
        record_cursor_state_operation(buffer, view_state, goto_line_saved_cursor_x, goto_line_saved_cursor_y, goto_line_saved_extra_cursors, goto_line_saved_vertical_cursor_direction, goto_line_saved_vertical_cursor_steps);
        goto_line_saved_extra_cursors = (Array_Cursor_State) { 0 };
    } else {
        array_cursor_state_free(&goto_line_saved_extra_cursors);
    }
}

bool find_matching_bracket_for_position(Buffer *buffer, int cursor_x, int cursor_y, int maximum_lines_scanned, int *output_source_x, int *output_source_y, int *output_match_x, int *output_match_y);

void jump_to_matching_bracket(void) {
    if (buffers.count == 0) return;

    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    int source_x                  = 0;
    int source_y                  = 0;
    int match_x                   = 0;
    int match_y                   = 0;

    if (!find_matching_bracket_for_position(buffer, view_state->cursor_x, view_state->cursor_y, 0, &source_x, &source_y, &match_x, &match_y)) {
        return;
    }

    int before_x                    = view_state->cursor_x;
    int before_y                    = view_state->cursor_y;
    Array_Cursor_State extra_before = clone_cursor_state_array(&view_state->extra_cursors);
    int vertical_direction_before   = view_state->vertical_cursor_direction;
    int vertical_steps_before       = view_state->vertical_cursor_steps;

    clear_extra_cursors(view_state);
    reset_cursor_preferred_columns(view_state);

    view_state->has_selection = false;
    view_state->cursor_x      = match_x;
    view_state->cursor_y      = match_y;
    view_state->manual_scroll = false;

    int content_height = get_view_content_height();
    bool is_visible    = false;

    if (!settings.line_wrap) {
        is_visible = (match_y >= view_state->row_offset && match_y < view_state->row_offset + content_height);
    } else {
        int active_start_x = 0;
        int active_width   = window_width;

        if (views.count >= 2 && window_width >= 3) {
            get_view_bounds(current_view, &active_start_x, &active_width);
        }

        int tab_width       = get_buffer_tab_width(buffer);
        int gutter_width    = get_gutter_width_for_width(buffer, active_width);
        int text_width      = MAX(1, active_width - gutter_width);
        String match_line   = buffer->lines.data[match_y];
        int render_column   = line_byte_to_render_column_with_tab_width(match_line, match_x, tab_width);
        int line_rows       = get_line_visual_rows_with_tab_width(match_line, text_width, tab_width);
        int cursor_wrap_row = MIN(line_rows - 1, render_column / text_width);
        int visual_y        = compute_wrapped_cursor_visual_y(buffer, view_state, cursor_wrap_row, text_width, content_height);

        is_visible = (visual_y >= 0 && visual_y < content_height);
    }

    if (!is_visible) {
        center_cursor_in_viewport(buffer, view_state);
    }

    record_cursor_state_operation(buffer, view_state, before_x, before_y, extra_before, vertical_direction_before, vertical_steps_before);
}

const char *get_buffer_syntax_name(Buffer *buffer);

void format_byte_size_human(s64 byte_count, char *output, int output_capacity) {
    if (!output || output_capacity <= 0) return;

    if (byte_count < 1024) {
        snprintf(output, (size_t)output_capacity, "%lld %s", (long long)byte_count, (byte_count == 1) ? "byte" : "bytes");
    } else if (byte_count < 1024 * 1024) {
        snprintf(output, (size_t)output_capacity, "%.1f KB", (double)byte_count / 1024.0);
    } else if (byte_count < 1024LL * 1024LL * 1024LL) {
        snprintf(output, (size_t)output_capacity, "%.1f MB", (double)byte_count / (1024.0 * 1024.0));
    } else {
        snprintf(output, (size_t)output_capacity, "%.2f GB", (double)byte_count / (1024.0 * 1024.0 * 1024.0));
    }
}

void count_text_words_and_characters(String text, s64 *output_words, s64 *output_characters, bool *output_has_non_ascii, bool *output_has_invalid_utf8) {
    s64 word_count      = 0;
    s64 character_count = 0;
    bool in_word        = false;
    int byte_index      = 0;

    while (byte_index < text.count) {
        u8 byte = text.data[byte_index];

        if (byte == '\n') {
            in_word          = false;
            character_count += 1;
            byte_index      += 1;
        } else if (byte < 0x80) {
            if (is_ascii_space((char)byte)) {
                in_word = false;
            } else if (!in_word) {
                in_word     = true;
                word_count += 1;
            }

            character_count += 1;
            byte_index      += 1;
        } else {
            if (output_has_non_ascii) *output_has_non_ascii = true;

            int sequence_length = 1;

            if (!validate_utf8_sequence(text, byte_index, &sequence_length)) {
                if (output_has_invalid_utf8) *output_has_invalid_utf8 = true;
            }

            if (!in_word) {
                in_word     = true;
                word_count += 1;
            }

            character_count += 1;
            byte_index      += MAX(1, sequence_length);
        }
    }

    if (output_words)      *output_words      += word_count;
    if (output_characters) *output_characters += character_count;
}

int count_distinct_history_groups(const Array_Edit_Operation *history, int start_index, int end_index) {
    int count            = 0;
    bool has_previous_id = false;
    u64 previous_id      = 0;

    for (int i = start_index; i < end_index; i++) {
        u64 group_id = history->data[i].group_id;

        if (!has_previous_id || group_id != previous_id) {
            count          += 1;
            has_previous_id = true;
            previous_id     = group_id;
        }
    }

    return count;
}

void format_character_under_cursor(const Buffer *buffer, const View_Buffer_State *view_state, char *output, int output_capacity) {
    if (!output || output_capacity <= 0) return;

    int clamped_y = MIN(MAX(0, view_state->cursor_y), buffer->lines.count - 1);
    String line   = buffer->lines.data[clamped_y];
    int clamped_x = MIN(MAX(0, view_state->cursor_x), line.count);

    if (clamped_x >= line.count) {
        if (clamped_y + 1 < buffer->lines.count) {
            if (buffer->line_ending == LINE_ENDING_CRLF) {
                snprintf(output, (size_t)output_capacity, "End of line (CRLF, U+000D U+000A)");
            } else {
                snprintf(output, (size_t)output_capacity, "End of line (LF, U+000A)");
            }
        } else {
            snprintf(output, (size_t)output_capacity, "End of file");
        }

        return;
    }

    u8 first_byte = line.data[clamped_x];

    if (first_byte == '\t') {
        snprintf(output, (size_t)output_capacity, "Tab (U+0009)");
    } else if (first_byte == ' ') {
        snprintf(output, (size_t)output_capacity, "Space (U+0020)");
    } else if (first_byte < 0x20 || first_byte == 0x7F) {
        snprintf(output, (size_t)output_capacity, "Control (U+%04X)", (unsigned int)first_byte);
    } else if (first_byte < 0x80) {
        snprintf(output, (size_t)output_capacity, "'%c' (U+%04X)", (char)first_byte, (unsigned int)first_byte);
    } else {
        int sequence_length = 1;

        if (!validate_utf8_sequence(line, clamped_x, &sequence_length)) {
            snprintf(output, (size_t)output_capacity, "Invalid byte (0x%02X)", (unsigned int)first_byte);
            return;
        }

        u32 codepoint  = utf8_decode_codepoint(line, clamped_x, sequence_length);
        char glyph[16] = { 0 };
        int copy_bytes = MIN(sequence_length, (int)sizeof(glyph) - 1);

        memcpy(glyph, line.data + clamped_x, (size_t)copy_bytes);
        glyph[copy_bytes] = '\0';

        char bytes_text[32] = { 0 };
        int bytes_written   = 0;

        for (int i = 0; i < sequence_length && bytes_written + 4 < (int)sizeof(bytes_text); i++) {
            int added = snprintf(bytes_text + bytes_written, (size_t)((int)sizeof(bytes_text) - bytes_written), "%s%02X", (i > 0) ? " " : "", (unsigned int)line.data[clamped_x + i]);

            if (added > 0) {
                bytes_written += added;
            }
        }

        if (codepoint < 0x20 || (codepoint >= 0x7F && codepoint <= 0x9F)) {
            snprintf(output, (size_t)output_capacity, "Control (U+%04X, UTF-8: %s)", (unsigned int)codepoint, bytes_text);
        } else {
            snprintf(output, (size_t)output_capacity, "'%s' (U+%04X, UTF-8: %s)", glyph, (unsigned int)codepoint, bytes_text);
        }
    }
}

void collect_buffer_info(Buffer *buffer, View_Buffer_State *view_state, Buffer_Info_Snapshot *output_info) {
    assert(buffer != NULL && view_state != NULL && output_info != NULL);

    memset(output_info, 0, sizeof(*output_info));

    format_buffer_display_name(buffer, output_info->display_name, (int)sizeof(output_info->display_name));

    if (buffer->filename.count > 0) {
        output_info->has_path = true;

        if (platform_is_absolute_path(buffer->filename)) {
            int copy_length = MIN(buffer->filename.count, (int)sizeof(output_info->full_path) - 1);
            memcpy(output_info->full_path, buffer->filename.data, (size_t)copy_length);
            output_info->full_path[copy_length] = '\0';
        } else {
            String working_directory = platform_get_current_working_directory(temporary_allocator);

            if (working_directory.count > 0) {
                bool ends_with_separator = platform_is_path_separator(working_directory.data[working_directory.count - 1]);
                snprintf(output_info->full_path, sizeof(output_info->full_path), "%.*s%s%.*s", working_directory.count, (const char *)working_directory.data, ends_with_separator ? "" : "/", buffer->filename.count, (const char *)buffer->filename.data);
            } else {
                snprintf(output_info->full_path, sizeof(output_info->full_path), "%.*s", buffer->filename.count, (const char *)buffer->filename.data);
            }
        }

        if (platform_is_symbolic_link(output_info->full_path)) {
            String resolved = platform_resolve_canonical_path(string_from_constant_cstring(output_info->full_path), temporary_allocator);

            if (resolved.count > 0 && !string_equals_cstring(resolved, output_info->full_path)) {
                int copy_length = MIN(resolved.count, (int)sizeof(output_info->symlink_target) - 1);
                memcpy(output_info->symlink_target, resolved.data, (size_t)copy_length);
                output_info->symlink_target[copy_length] = '\0';
                output_info->has_symlink_target          = true;
            }
        }
    } else {
        snprintf(output_info->full_path, sizeof(output_info->full_path), "%s", output_info->display_name);
    }

    if (!output_info->has_path) {
        snprintf(output_info->status_text, sizeof(output_info->status_text), "Unsaved (new buffer)");
    } else if (buffer->deleted_on_disk) {
        snprintf(output_info->status_text, sizeof(output_info->status_text), "%s", buffer->dirty ? "Modified, deleted on disk" : "Deleted on disk");
    } else if (buffer->externally_modified) {
        snprintf(output_info->status_text, sizeof(output_info->status_text), "%s", buffer->dirty ? "Modified, also modified on disk" : "Saved, modified on disk");
    } else if (!buffer->has_disk_state) {
        snprintf(output_info->status_text, sizeof(output_info->status_text), "%s", buffer->dirty ? "Modified (new file)" : "Unsaved (new file)");
    } else {
        snprintf(output_info->status_text, sizeof(output_info->status_text), "%s", buffer->dirty ? "Modified" : "Saved");
    }

    if (settings.git_indicators) {
        output_info->has_git = format_buffer_git_info(buffer, output_info->git_text, (int)sizeof(output_info->git_text));
    }

    int newline_bytes    = (buffer->line_ending == LINE_ENDING_CRLF) ? 2 : 1;
    s64 total_line_bytes = 0;
    bool has_utf8_bom    = false;
    bool has_non_ascii   = false;
    bool has_invalid_utf8 = false;

    if (buffer->lines.count > 0) {
        String first_line = buffer->lines.data[0];

        if (first_line.count >= 3 && first_line.data[0] == 0xEF && first_line.data[1] == 0xBB && first_line.data[2] == 0xBF) {
            has_utf8_bom  = true;
            has_non_ascii = true;
        }
    }

    for (int row = 0; row < buffer->lines.count; row++) {
        String line        = buffer->lines.data[row];
        total_line_bytes  += (s64)line.count;
        String text_slice  = (row == 0 && has_utf8_bom) ? slice(line, 3, line.count - 3) : line;

        count_text_words_and_characters(text_slice, &output_info->word_count, &output_info->character_count, &has_non_ascii, &has_invalid_utf8);

        if (row + 1 < buffer->lines.count) {
            output_info->character_count += 1;
        }
    }

    output_info->line_count       = buffer->lines.count;
    output_info->buffer_byte_size = total_line_bytes + (s64)MAX(0, buffer->lines.count - 1) * (s64)newline_bytes;

    if (has_invalid_utf8) {
        snprintf(output_info->encoding_text, sizeof(output_info->encoding_text), "UTF-8 (invalid bytes)");
    } else if (has_utf8_bom) {
        snprintf(output_info->encoding_text, sizeof(output_info->encoding_text), "UTF-8 with BOM");
    } else if (has_non_ascii) {
        snprintf(output_info->encoding_text, sizeof(output_info->encoding_text), "UTF-8");
    } else {
        snprintf(output_info->encoding_text, sizeof(output_info->encoding_text), "ASCII");
    }

    char human_buffer_size[32];
    char base_size_text[64];

    format_byte_size_human(output_info->buffer_byte_size, human_buffer_size, (int)sizeof(human_buffer_size));

    if (output_info->buffer_byte_size >= 1024) {
        snprintf(base_size_text, sizeof(base_size_text), "%s (%lld bytes)", human_buffer_size, (long long)output_info->buffer_byte_size);
    } else {
        snprintf(base_size_text, sizeof(base_size_text), "%s", human_buffer_size);
    }

    if (buffer->dirty && buffer->has_disk_state && buffer->disk_byte_size != output_info->buffer_byte_size) {
        char human_disk_size[32];

        format_byte_size_human(buffer->disk_byte_size, human_disk_size, (int)sizeof(human_disk_size));
        snprintf(output_info->size_text, sizeof(output_info->size_text), "%s (disk: %s)", base_size_text, human_disk_size);
    } else {
        snprintf(output_info->size_text, sizeof(output_info->size_text), "%s", base_size_text);
    }

    snprintf(output_info->statistics_text, sizeof(output_info->statistics_text), "%d lines, %lld words, %lld chars, %lld bytes", output_info->line_count, (long long)output_info->word_count, (long long)output_info->character_count, (long long)output_info->buffer_byte_size);

    if (buffer->has_disk_state && !buffer->deleted_on_disk) {
        output_info->has_modified_time = platform_format_local_timestamp(buffer->disk_modified_time_seconds, output_info->modified_time_text, (int)sizeof(output_info->modified_time_text));
    }

    output_info->language_name = get_buffer_syntax_name(buffer);

    bool insert_spaces = get_buffer_insert_spaces(buffer);
    int tab_width      = get_buffer_tab_width(buffer);

    snprintf(output_info->indentation_text, sizeof(output_info->indentation_text), "%s (%d) (%s)", insert_spaces ? "Spaces" : "Tabs", tab_width, buffer->has_detected_indentation ? "detected" : "default");

    const char *line_ending_label = (buffer->line_ending == LINE_ENDING_CRLF) ? "CRLF (\\r\\n)" : "LF (\\n)";

    if (buffer->has_disk_state && buffer->line_ending != buffer->saved_line_ending) {
        snprintf(output_info->line_ending_text, sizeof(output_info->line_ending_text), "%s (was %s)", line_ending_label, (buffer->saved_line_ending == LINE_ENDING_CRLF) ? "CRLF" : "LF");
    } else {
        snprintf(output_info->line_ending_text, sizeof(output_info->line_ending_text), "%s", line_ending_label);
    }

    typedef struct selected_line_span {
        int first_line;
        int last_line;
    } Selected_Line_Span;

    int maximum_cursors  = 1 + view_state->extra_cursors.count;
    Cursor_State primary = get_primary_cursor_state(view_state);
    Selected_Line_Span *line_spans = memory_allocate_uninitialized(temporary_allocator, (s64)maximum_cursors * (s64)sizeof(Selected_Line_Span));
    int line_span_count            = 0;

    for (int i = 0; i < maximum_cursors; i++) {
        Cursor_State cursor = (i == 0) ? primary : view_state->extra_cursors.data[i - 1];

        if (!cursor_has_non_empty_selection(cursor)) continue;

        int start_x = 0;
        int start_y = 0;
        int end_x   = 0;
        int end_y   = 0;

        cursor_get_ordered_selection(cursor, &start_x, &start_y, &end_x, &end_y);

        output_info->has_selection = true;

        int last_selected_line = (end_y > start_y && end_x == 0) ? (end_y - 1) : end_y;

        line_spans[line_span_count++] = (Selected_Line_Span) {
            .first_line = start_y,
            .last_line  = last_selected_line,
        };

        String selected_text = get_range_text(buffer, start_x, start_y, end_x, end_y);

        count_text_words_and_characters(selected_text, &output_info->selected_word_count, &output_info->selected_character_count, NULL, NULL);
        string_free(&selected_text);
    }

    if (line_span_count > 0) {
        for (int i = 0; i < line_span_count - 1; i++) {
            for (int j = i + 1; j < line_span_count; j++) {
                if (line_spans[j].first_line < line_spans[i].first_line ||
                    (line_spans[j].first_line == line_spans[i].first_line && line_spans[j].last_line < line_spans[i].last_line)) {
                    Selected_Line_Span temporary = line_spans[i];
                    line_spans[i]                = line_spans[j];
                    line_spans[j]                = temporary;
                }
            }
        }

        int current_first = line_spans[0].first_line;
        int current_last  = line_spans[0].last_line;

        for (int i = 1; i < line_span_count; i++) {
            if (line_spans[i].first_line <= current_last + 1) {
                current_last = MAX(current_last, line_spans[i].last_line);
            } else {
                output_info->selected_line_count += current_last - current_first + 1;
                current_first = line_spans[i].first_line;
                current_last  = line_spans[i].last_line;
            }
        }

        output_info->selected_line_count += current_last - current_first + 1;
    }

    if (output_info->has_selection) {
        snprintf(output_info->selection_text, sizeof(output_info->selection_text), "%d lines, %lld words, %lld chars", output_info->selected_line_count, (long long)output_info->selected_word_count, (long long)output_info->selected_character_count);
    }

    int clamped_cursor_y  = MIN(MAX(0, view_state->cursor_y), buffer->lines.count - 1);
    int cursor_line       = clamped_cursor_y + 1;
    int cursor_column     = line_byte_to_render_column_with_tab_width(buffer->lines.data[clamped_cursor_y], view_state->cursor_x, tab_width) + 1;
    int cursor_percentage = (int)(((s64)cursor_line * 100) / (s64)MAX(1, buffer->lines.count));
    int cursor_count      = 1 + view_state->extra_cursors.count;

    output_info->cursor_line   = cursor_line;
    output_info->cursor_column = cursor_column;
    output_info->cursor_count  = cursor_count;

    snprintf(output_info->cursor_text, sizeof(output_info->cursor_text), "Line %d / %d (%d%%), Column %d (%d %s)", cursor_line, buffer->lines.count, cursor_percentage, cursor_column, cursor_count, (cursor_count == 1) ? "cursor" : "cursors");

    format_character_under_cursor(buffer, view_state, output_info->character_text, (int)sizeof(output_info->character_text));

    output_info->undo_step_count = count_distinct_history_groups(&buffer->history, 0, buffer->undo_count);
    output_info->redo_step_count = count_distinct_history_groups(&buffer->history, buffer->undo_count, buffer->history.count);

    snprintf(output_info->history_text, sizeof(output_info->history_text), "%d undo, %d redo", output_info->undo_step_count, output_info->redo_step_count);
}

bool read_git_branch_name(String git_directory, Allocator allocator, String *output_branch_name);

void open_buffer_info(void) {
    if (buffers.count == 0) return;

    Buffer *buffer = get_current_buffer();

    if (settings.git_indicators && buffer->git.in_repository && buffer->git.git_directory.count > 0) {
        String fresh_branch = { 0 };

        if (read_git_branch_name(buffer->git.git_directory, default_allocator, &fresh_branch)) {
            string_free(&buffer->git.branch_name);
            buffer->git.branch_name = fresh_branch;
        }
    }

    collect_buffer_info(buffer, get_current_view_state(), &buffer_info_snapshot);

    editor_mode = MODE_BUFFER_INFO;
}

void close_buffer_info(void) {
    editor_mode = MODE_NORMAL;
}

bool copy_buffer_info_path(void) {
    if (!buffer_info_snapshot.has_path) return false;

    set_clipboard_text(string_from_constant_cstring(buffer_info_snapshot.full_path));
    buffer_info_snapshot.copied_feedback = true;

    return true;
}

int get_syntax_definition_count(void);
const char *get_syntax_definition_name(int syntax_index);
void set_buffer_syntax_override(Buffer *buffer, int syntax_index);

typedef struct syntax_match_candidate {
    int syntax_index;
    int score;
} Syntax_Match_Candidate;

int compare_syntax_match_candidates(const void *left_pointer, const void *right_pointer) {
    const Syntax_Match_Candidate *left  = (const Syntax_Match_Candidate *)left_pointer;
    const Syntax_Match_Candidate *right = (const Syntax_Match_Candidate *)right_pointer;

    if (left->score != right->score) {
        return (left->score > right->score) ? -1 : 1;
    }

    return (left->syntax_index < right->syntax_index) ? -1 : ((left->syntax_index > right->syntax_index) ? 1 : 0);
}

void rebuild_set_syntax_dialog_entries(void) {
    set_syntax_dialog_entries.count = 0;

    int total_syntaxes = get_syntax_definition_count();
    int total_entries  = total_syntaxes + 2;

    if (set_syntax_dialog_query.count == 0) {
        array_int_add(&set_syntax_dialog_entries, -1);
        array_int_add(&set_syntax_dialog_entries, -2);

        for (int i = 0; i < total_syntaxes; i++) {
            array_int_add(&set_syntax_dialog_entries, i);
        }
    } else {
        Syntax_Match_Candidate *candidates = memory_allocate_uninitialized(temporary_allocator, (s64)total_entries * (s64)sizeof(Syntax_Match_Candidate));
        int candidate_count                = 0;

        const char *auto_label  = "Auto-detect";
        const char *plain_label = "Plain Text";

        Fuzzy_Match_Result auto_match = fuzzy_match_cstring(auto_label, set_syntax_dialog_query);
        if (auto_match.matched) {
            candidates[candidate_count++] = (Syntax_Match_Candidate) { .syntax_index = -1, .score = auto_match.score };
        }

        Fuzzy_Match_Result plain_match = fuzzy_match_cstring(plain_label, set_syntax_dialog_query);
        if (plain_match.matched) {
            candidates[candidate_count++] = (Syntax_Match_Candidate) { .syntax_index = -2, .score = plain_match.score };
        }

        for (int i = 0; i < total_syntaxes; i++) {
            Fuzzy_Match_Result match = fuzzy_match_cstring(get_syntax_definition_name(i), set_syntax_dialog_query);

            if (match.matched) {
                candidates[candidate_count++] = (Syntax_Match_Candidate) { .syntax_index = i, .score = match.score };
            }
        }

        if (candidate_count > 1) {
            qsort(candidates, (size_t)candidate_count, sizeof(Syntax_Match_Candidate), compare_syntax_match_candidates);
        }

        for (int i = 0; i < candidate_count; i++) {
            array_int_add(&set_syntax_dialog_entries, candidates[i].syntax_index);
        }
    }

    set_syntax_dialog_index = 0;
    dialog_scroll_reset(&set_syntax_dialog_scroll);
}

void open_set_syntax_dialog(void) {
    if (buffers.count == 0) return;

    set_syntax_dialog_query.count = 0;
    text_input_reset_keeping_text(&set_syntax_dialog_text_input);

    editor_mode = MODE_SET_SYNTAX;
    rebuild_set_syntax_dialog_entries();
}

void close_set_syntax_dialog(void) {
    editor_mode = MODE_NORMAL;
}

void move_set_syntax_dialog_selection(int delta) {
    wrap_list_selection_index(&set_syntax_dialog_index, set_syntax_dialog_entries.count, delta);
    dialog_scroll_follow_selection(&set_syntax_dialog_scroll);
}

void confirm_set_syntax_dialog(void) {
    if (buffers.count == 0 || set_syntax_dialog_entries.count == 0) {
        editor_mode = MODE_NORMAL;
        return;
    }

    set_syntax_dialog_index = MIN(MAX(0, set_syntax_dialog_index), set_syntax_dialog_entries.count - 1);

    int entry_value = set_syntax_dialog_entries.data[set_syntax_dialog_index];
    set_buffer_syntax_override(get_current_buffer(), entry_value);

    editor_mode = MODE_NORMAL;
}

void free_buffer_info_module_resources(void) {
    string_free(&goto_line_query);
    string_free(&set_syntax_dialog_query);
    array_int_free(&set_syntax_dialog_entries);
}

