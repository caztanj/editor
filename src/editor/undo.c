typedef enum {
    TOKEN_CLASS_WHITESPACE,
    TOKEN_CLASS_WORD,
    TOKEN_CLASS_DELIMITER,
    TOKEN_CLASS_OPERATOR,
} Token_Class;

bool is_delimiter_character(u8 byte) {
    return byte == '(' || byte == ')' ||
           byte == '[' || byte == ']' ||
           byte == '{' || byte == '}' ||
           byte == '"' || byte == '\'' || byte == '`' ||
           byte == ',' || byte == ';';
}

Token_Class classify_token_at(String line, int byte_index) {
    if (byte_index < 0 || byte_index >= line.count) return TOKEN_CLASS_WHITESPACE;

    u8 byte = line.data[byte_index];

    if (byte < 0x80) {
        if (is_ascii_space((char)byte))   return TOKEN_CLASS_WHITESPACE;
        if (is_word_character(byte))      return TOKEN_CLASS_WORD;
        if (is_delimiter_character(byte)) return TOKEN_CLASS_DELIMITER;

        return TOKEN_CLASS_OPERATOR;
    }

    int span      = utf8_character_byte_count(line, byte_index);
    u32 codepoint = utf8_decode_codepoint(line, byte_index, span);

    if (codepoint == 0x00A0u || codepoint == 0x200Bu || codepoint == 0x202Fu || codepoint == 0x3000u) {
        return TOKEN_CLASS_WHITESPACE;
    }

    if (is_word_codepoint(codepoint)) {
        return TOKEN_CLASS_WORD;
    }

    return TOKEN_CLASS_OPERATOR;
}

int find_previous_token_index(String line, int byte_index) {
    int index = clamp_utf8_byte_index(line, byte_index);

    if (index > 0) {
        int previous_start       = utf8_step_codepoint_backward(line, index);
        Token_Class target_class = classify_token_at(line, previous_start);

        if (target_class != TOKEN_CLASS_WHITESPACE) {
            if (target_class == TOKEN_CLASS_DELIMITER) {
                index = previous_start;
            } else {
                index = previous_start;

                while (index > 0) {
                    int candidate_start = utf8_step_codepoint_backward(line, index);

                    if (classify_token_at(line, candidate_start) != target_class) break;

                    index = candidate_start;
                }
            }

            int scan = index;

            while (scan > 0) {
                int candidate_start = utf8_step_codepoint_backward(line, scan);

                if (classify_token_at(line, candidate_start) != TOKEN_CLASS_WHITESPACE) break;

                scan = candidate_start;
            }

            if (scan > 0 && index - scan == 1 && line.data[scan] == ' ') {
                index = scan;
            }

            return index;
        }
    }

    while (index > 0) {
        int candidate_start = utf8_step_codepoint_backward(line, index);

        if (classify_token_at(line, candidate_start) != TOKEN_CLASS_WHITESPACE) break;

        index = candidate_start;
    }

    return index;
}

int find_next_token_index(String line, int byte_index) {
    int index = clamp_utf8_byte_index(line, byte_index);

    if (index < line.count) {
        Token_Class target_class = classify_token_at(line, index);

        if (target_class != TOKEN_CLASS_WHITESPACE) {
            if (target_class == TOKEN_CLASS_DELIMITER) {
                index += utf8_character_byte_count(line, index);
            } else {
                while (index < line.count && classify_token_at(line, index) == target_class) {
                    index += utf8_character_byte_count(line, index);
                }
            }

            int scan = index;

            while (scan < line.count && classify_token_at(line, scan) == TOKEN_CLASS_WHITESPACE) {
                scan += utf8_character_byte_count(line, scan);
            }

            if (scan < line.count && scan - index == 1 && line.data[index] == ' ') {
                index = scan;
            }

            return index;
        }
    }

    while (index < line.count && classify_token_at(line, index) == TOKEN_CLASS_WHITESPACE) {
        index += utf8_character_byte_count(line, index);
    }

    return index;
}

int line_byte_to_render_column_with_tab_width(String line, int byte_index, int tab_width);
int line_render_column_to_byte_with_tab_width(String line, int target_render_column, int tab_width);
void select_line_at(const Buffer *buffer, View_Buffer_State *view_state, int line_y);

typedef struct indexed_cursor {
    Cursor_State cursor;
    bool is_primary;
} Indexed_Cursor;

bool view_state_has_multiple_cursors(const View_Buffer_State *view_state) {
    return view_state->extra_cursors.count > 0;
}

bool view_state_has_cursor_on_line(const View_Buffer_State *view_state, int line_index) {
    if (view_state->cursor_y == line_index) return true;

    for (int i = 0; i < view_state->extra_cursors.count; i++) {
        if (view_state->extra_cursors.data[i].y == line_index) {
            return true;
        }
    }

    return false;
}

Array_Cursor_State clone_cursor_state_array(const Array_Cursor_State *source) {
    Array_Cursor_State clone = { 0 };

    if (!source || source->count <= 0) return clone;

    array_cursor_state_ensure_capacity(&clone, source->count);

    for (int i = 0; i < source->count; i++) {
        array_cursor_state_add(&clone, source->data[i]);
    }

    return clone;
}

void copy_cursor_state_array(Array_Cursor_State *destination, const Array_Cursor_State *source) {
    destination->count = 0;

    if (!source || source->count <= 0) return;

    array_cursor_state_ensure_capacity(destination, source->count);

    for (int i = 0; i < source->count; i++) {
        array_cursor_state_add(destination, source->data[i]);
    }
}

void reset_vertical_cursor_tracking(View_Buffer_State *view_state) {
    view_state->vertical_cursor_direction = 0;
    view_state->vertical_cursor_steps     = 0;
}

void clamp_vertical_cursor_tracking(View_Buffer_State *view_state) {
    if (view_state->vertical_cursor_steps <= 0 || view_state->extra_cursors.count == 0) {
        reset_vertical_cursor_tracking(view_state);
        return;
    }

    if (view_state->vertical_cursor_steps > view_state->extra_cursors.count) {
        view_state->vertical_cursor_steps = view_state->extra_cursors.count;
    }
}

void clear_extra_cursors(View_Buffer_State *view_state) {
    view_state->extra_cursors.count          = 0;
    view_state->occurrence_match_whole_word  = false;
    reset_vertical_cursor_tracking(view_state);
}

Cursor_State get_primary_cursor_state(const View_Buffer_State *view_state) {
    return (Cursor_State) {
        .x                    = view_state->cursor_x,
        .y                    = view_state->cursor_y,
        .has_selection        = view_state->has_selection,
        .selection_anchor_x   = view_state->selection_anchor_x,
        .selection_anchor_y   = view_state->selection_anchor_y,
        .preferred_column     = view_state->preferred_column,
        .has_preferred_column = view_state->has_preferred_column,
    };
}

void set_primary_cursor_state(View_Buffer_State *view_state, Cursor_State state) {
    view_state->cursor_x             = state.x;
    view_state->cursor_y             = state.y;
    view_state->has_selection        = state.has_selection;
    view_state->selection_anchor_x   = state.selection_anchor_x;
    view_state->selection_anchor_y   = state.selection_anchor_y;
    view_state->preferred_column     = state.preferred_column;
    view_state->has_preferred_column = state.has_preferred_column;
}

int compare_buffer_positions(int left_x, int left_y, int right_x, int right_y) {
    if (left_y != right_y) {
        return (left_y < right_y) ? -1 : 1;
    }

    if (left_x != right_x) {
        return (left_x < right_x) ? -1 : 1;
    }

    return 0;
}

void clamp_cursor_state(const Buffer *buffer, Cursor_State *cursor) {
    assert(buffer->lines.count > 0);

    cursor->y = MIN(MAX(0, cursor->y), buffer->lines.count - 1);
    cursor->x = clamp_utf8_byte_index(buffer->lines.data[cursor->y], cursor->x);

    if (cursor->has_selection) {
        cursor->selection_anchor_y = MIN(MAX(0, cursor->selection_anchor_y), buffer->lines.count - 1);
        cursor->selection_anchor_x = clamp_utf8_byte_index(buffer->lines.data[cursor->selection_anchor_y], cursor->selection_anchor_x);

        if (cursor->x == cursor->selection_anchor_x && cursor->y == cursor->selection_anchor_y) {
            cursor->has_selection = false;
        }
    }
}

void get_cursor_state_selection_range(const Buffer *buffer, const Cursor_State *cursor, int *start_x, int *start_y, int *end_x, int *end_y) {
    assert(buffer->lines.count > 0);

    int clamped_y = MIN(MAX(0, cursor->y), buffer->lines.count - 1);
    int clamped_x = MIN(MAX(0, cursor->x), buffer->lines.data[clamped_y].count);

    if (!cursor->has_selection) {
        *start_x = clamped_x;
        *start_y = clamped_y;
        *end_x   = clamped_x;
        *end_y   = clamped_y;

        return;
    }

    int anchor_y = MIN(MAX(0, cursor->selection_anchor_y), buffer->lines.count - 1);
    int anchor_x = MIN(MAX(0, cursor->selection_anchor_x), buffer->lines.data[anchor_y].count);

    if (compare_buffer_positions(anchor_x, anchor_y, clamped_x, clamped_y) <= 0) {
        *start_x = anchor_x;
        *start_y = anchor_y;
        *end_x   = clamped_x;
        *end_y   = clamped_y;
    } else {
        *start_x = clamped_x;
        *start_y = clamped_y;
        *end_x   = anchor_x;
        *end_y   = anchor_y;
    }
}

void get_cursor_ordered_bounds(const Cursor_State *cursor, int *start_x, int *start_y, int *end_x, int *end_y) {
    if (!cursor->has_selection ||
        compare_buffer_positions(cursor->selection_anchor_x, cursor->selection_anchor_y, cursor->x, cursor->y) <= 0) {
        *start_x = cursor->has_selection ? cursor->selection_anchor_x : cursor->x;
        *start_y = cursor->has_selection ? cursor->selection_anchor_y : cursor->y;
        *end_x   = cursor->x;
        *end_y   = cursor->y;
    } else {
        *start_x = cursor->x;
        *start_y = cursor->y;
        *end_x   = cursor->selection_anchor_x;
        *end_y   = cursor->selection_anchor_y;
    }
}

int compare_indexed_cursors(const void *left_pointer, const void *right_pointer) {
    const Indexed_Cursor *left  = (const Indexed_Cursor *)left_pointer;
    const Indexed_Cursor *right = (const Indexed_Cursor *)right_pointer;

    int left_start_x  = 0;
    int left_start_y  = 0;
    int left_end_x    = 0;
    int left_end_y    = 0;
    int right_start_x = 0;
    int right_start_y = 0;
    int right_end_x   = 0;
    int right_end_y   = 0;

    get_cursor_ordered_bounds(&left->cursor, &left_start_x, &left_start_y, &left_end_x, &left_end_y);
    get_cursor_ordered_bounds(&right->cursor, &right_start_x, &right_start_y, &right_end_x, &right_end_y);

    int start_comparison = compare_buffer_positions(left_start_x, left_start_y, right_start_x, right_start_y);

    if (start_comparison != 0) return start_comparison;

    int end_comparison = compare_buffer_positions(left_end_x, left_end_y, right_end_x, right_end_y);

    if (end_comparison != 0) return end_comparison;

    if (left->is_primary != right->is_primary) {
        return left->is_primary ? -1 : 1;
    }

    return 0;
}

int sort_and_merge_indexed_cursors(const Buffer *buffer, Indexed_Cursor *cursors, int count) {
    for (int i = 0; i < count; i++) {
        clamp_cursor_state(buffer, &cursors[i].cursor);
    }

    if (count > 1) {
        qsort(cursors, (size_t)count, sizeof(Indexed_Cursor), compare_indexed_cursors);
    }

    int write_index = 0;
    for (int i = 0; i < count; i++) {
        if (write_index == 0) {
            cursors[write_index++] = cursors[i];
            continue;
        }

        Indexed_Cursor *previous = &cursors[write_index - 1];
        Indexed_Cursor *current  = &cursors[i];

        int previous_start_x = 0;
        int previous_start_y = 0;
        int previous_end_x   = 0;
        int previous_end_y   = 0;
        int current_start_x  = 0;
        int current_start_y  = 0;
        int current_end_x    = 0;
        int current_end_y    = 0;

        get_cursor_ordered_bounds(&previous->cursor, &previous_start_x, &previous_start_y, &previous_end_x, &previous_end_y);
        get_cursor_ordered_bounds(&current->cursor, &current_start_x, &current_start_y, &current_end_x, &current_end_y);

        bool previous_has_range = previous->cursor.has_selection && compare_buffer_positions(previous_start_x, previous_start_y, previous_end_x, previous_end_y) < 0;
        bool current_has_range  = current->cursor.has_selection && compare_buffer_positions(current_start_x, current_start_y, current_end_x, current_end_y) < 0;

        bool overlaps = false;

        if (!previous_has_range && !current_has_range) {
            overlaps = (previous->cursor.x == current->cursor.x && previous->cursor.y == current->cursor.y);
        } else if (previous_has_range && current_has_range) {
            overlaps = compare_buffer_positions(current_start_x, current_start_y, previous_end_x, previous_end_y) < 0;
        } else {
            overlaps = compare_buffer_positions(current_start_x, current_start_y, previous_end_x, previous_end_y) <= 0;
        }

        if (!overlaps) {
            cursors[write_index++] = *current;
            continue;
        }

        int merged_end_x = previous_end_x;
        int merged_end_y = previous_end_y;

        if (compare_buffer_positions(current_end_x, current_end_y, previous_end_x, previous_end_y) > 0) {
            merged_end_x = current_end_x;
            merged_end_y = current_end_y;
        }

        bool backward_primary = false;

        if (previous->is_primary && previous_has_range) {
            backward_primary = compare_buffer_positions(previous->cursor.x, previous->cursor.y, previous->cursor.selection_anchor_x, previous->cursor.selection_anchor_y) < 0;
        } else if (current->is_primary && current_has_range) {
            backward_primary = compare_buffer_positions(current->cursor.x, current->cursor.y, current->cursor.selection_anchor_x, current->cursor.selection_anchor_y) < 0;
        }

        previous->is_primary = previous->is_primary || current->is_primary;
        if (compare_buffer_positions(previous_start_x, previous_start_y, merged_end_x, merged_end_y) < 0) {
            previous->cursor.has_selection = true;
            if (backward_primary) {
                previous->cursor.x                  = previous_start_x;
                previous->cursor.y                  = previous_start_y;
                previous->cursor.selection_anchor_x = merged_end_x;
                previous->cursor.selection_anchor_y = merged_end_y;
            } else {
                previous->cursor.selection_anchor_x = previous_start_x;
                previous->cursor.selection_anchor_y = previous_start_y;
                previous->cursor.x                  = merged_end_x;
                previous->cursor.y                  = merged_end_y;
            }
        } else {
            previous->cursor.has_selection = false;
            previous->cursor.x             = merged_end_x;
            previous->cursor.y             = merged_end_y;
        }

        if (current->is_primary && current->cursor.has_preferred_column) {
            previous->cursor.preferred_column     = current->cursor.preferred_column;
            previous->cursor.has_preferred_column = true;
        }
    }

    return write_index;
}

void write_back_indexed_cursors(View_Buffer_State *view_state, const Indexed_Cursor *cursors, int count) {
    assert(count >= 1);

    int primary_index = 0;

    for (int i = 0; i < count; i++) {
        if (cursors[i].is_primary) {
            primary_index = i;
            break;
        }
    }

    set_primary_cursor_state(view_state, cursors[primary_index].cursor);
    view_state->extra_cursors.count = 0;

    for (int i = 0; i < count; i++) {
        if (i == primary_index) continue;
        array_cursor_state_add(&view_state->extra_cursors, cursors[i].cursor);
    }
}

void write_back_sorted_merged_cursors(const Buffer *buffer, View_Buffer_State *view_state, Indexed_Cursor *cursors, int count) {
    int merged_count = sort_and_merge_indexed_cursors(buffer, cursors, count);
    write_back_indexed_cursors(view_state, cursors, merged_count);
}

int collect_buffer_cursors_sorted(const Buffer *buffer, const View_Buffer_State *view_state, Indexed_Cursor *output_cursors) {
    output_cursors[0] = (Indexed_Cursor) {
        .cursor     = get_primary_cursor_state(view_state),
        .is_primary = true,
    };

    int count = 1 + view_state->extra_cursors.count;

    for (int i = 0; i < view_state->extra_cursors.count; i++) {
        output_cursors[i + 1] = (Indexed_Cursor) {
            .cursor     = view_state->extra_cursors.data[i],
            .is_primary = false,
        };
    }

    return sort_and_merge_indexed_cursors(buffer, output_cursors, count);
}

void normalize_and_merge_cursors(const Buffer *buffer, View_Buffer_State *view_state) {
    int count = 1 + view_state->extra_cursors.count;

    if (count == 1) {
        Cursor_State primary = get_primary_cursor_state(view_state);
        clamp_cursor_state(buffer, &primary);
        set_primary_cursor_state(view_state, primary);
        return;
    }

    Indexed_Cursor *cursors = memory_allocate_uninitialized(temporary_allocator, sizeof(Indexed_Cursor) * (s64)count);
    int merged_count        = collect_buffer_cursors_sorted(buffer, view_state, cursors);

    write_back_indexed_cursors(view_state, cursors, merged_count);
}

void reset_cursor_preferred_columns(View_Buffer_State *view_state) {
    view_state->has_preferred_column = false;

    for (int i = 0; i < view_state->extra_cursors.count; i++) {
        view_state->extra_cursors.data[i].has_preferred_column = false;
    }
}

void compute_text_end_position(int start_x, int start_y, String text, int *output_end_x, int *output_end_y) {
    int newline_count = 0;
    int last_newline  = -1;
    int position      = 0;

    while (position < text.count) {
        u8 *match = memchr(text.data + position, '\n', (size_t)(text.count - position));

        if (!match) break;

        last_newline   = (int)(match - text.data);
        newline_count += 1;
        position       = last_newline + 1;
    }

    *output_end_y = start_y + newline_count;
    *output_end_x = (newline_count == 0) ? (start_x + text.count) : (text.count - (last_newline + 1));
}

void adjust_position_for_edit(int *x, int *y, int removed_end_x, int removed_end_y, int inserted_end_x, int inserted_end_y) {
    if (*y > removed_end_y) {
        *y += inserted_end_y - removed_end_y;
    } else if (*y == removed_end_y && *x >= removed_end_x) {
        *y = inserted_end_y;
        *x = inserted_end_x + (*x - removed_end_x);
    }
}

void adjust_cursor_state_for_edit(Cursor_State *cursor, int removed_end_x, int removed_end_y, int inserted_end_x, int inserted_end_y) {
    adjust_position_for_edit(&cursor->x, &cursor->y, removed_end_x, removed_end_y, inserted_end_x, inserted_end_y);

    if (cursor->has_selection) {
        adjust_position_for_edit(&cursor->selection_anchor_x, &cursor->selection_anchor_y, removed_end_x, removed_end_y, inserted_end_x, inserted_end_y);
    }
}

void record_cursor_state_operation(Buffer *buffer, View_Buffer_State *view_state, int cursor_x_before, int cursor_y_before, Array_Cursor_State extra_cursors_before, int vertical_direction_before, int vertical_steps_before);

void clear_selection(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();

    if (view_state->extra_cursors.count > 0) {
        int before_x                    = view_state->cursor_x;
        int before_y                    = view_state->cursor_y;
        Array_Cursor_State extra_before = clone_cursor_state_array(&view_state->extra_cursors);
        int vertical_direction_before   = view_state->vertical_cursor_direction;
        int vertical_steps_before       = view_state->vertical_cursor_steps;

        view_state->has_selection = false;
        clear_extra_cursors(view_state);
        reset_cursor_preferred_columns(view_state);
        record_cursor_state_operation(buffer, view_state, before_x, before_y, extra_before, vertical_direction_before, vertical_steps_before);

        return;
    }

    view_state->has_selection = false;
    reset_cursor_preferred_columns(view_state);
}

void get_selection_range(const Buffer *buffer, const View_Buffer_State *view_state, int *start_x, int *start_y, int *end_x, int *end_y) {
    Cursor_State primary = get_primary_cursor_state(view_state);

    if (!primary.has_selection) {
        int anchor_y = MIN(MAX(0, primary.selection_anchor_y), buffer->lines.count - 1);
        int anchor_x = MIN(MAX(0, primary.selection_anchor_x), buffer->lines.data[anchor_y].count);
        int cursor_y = MIN(MAX(0, primary.y), buffer->lines.count - 1);
        int cursor_x = MIN(MAX(0, primary.x), buffer->lines.data[cursor_y].count);

        if (compare_buffer_positions(anchor_x, anchor_y, cursor_x, cursor_y) <= 0) {
            *start_x = anchor_x;
            *start_y = anchor_y;
            *end_x   = cursor_x;
            *end_y   = cursor_y;
        } else {
            *start_x = cursor_x;
            *start_y = cursor_y;
            *end_x   = anchor_x;
            *end_y   = anchor_y;
        }

        return;
    }

    get_cursor_state_selection_range(buffer, &primary, start_x, start_y, end_x, end_y);
}

void free_edit_operation(Edit_Operation *operation) {
    string_free(&operation->old_text);
    string_free(&operation->new_text);
    array_cursor_state_free(&operation->extra_cursors_before);
    array_cursor_state_free(&operation->extra_cursors_after);
}

void free_edit_history(Buffer *buffer) {
    for (int i = 0; i < buffer->history.count; i++) {
        free_edit_operation(&buffer->history.data[i]);
    }

    array_edit_operation_free(&buffer->history);

    buffer->undo_count            = 0;
    buffer->text_undo_count       = 0;
    buffer->saved_text_undo_count = 0;
    buffer->history_byte_count    = 0;
}

void prune_buffer_edit_history(Buffer *buffer) {
    while (buffer->history.count > 0 && (buffer->history.count > UNDO_MAXIMUM_OPERATIONS || buffer->history_byte_count > UNDO_MAXIMUM_BYTES)) {
        u64 drop_group_id = buffer->history.data[0].group_id;
        int drop_count    = 0;
        int dropped_text  = 0;
        s64 dropped_bytes = 0;

        while (drop_count < buffer->history.count && buffer->history.data[drop_count].group_id == drop_group_id) {
            Edit_Operation *operation = &buffer->history.data[drop_count];

            if (operation->old_text.count > 0 || operation->new_text.count > 0) {
                dropped_text += 1;
            }

            dropped_bytes += (s64)operation->old_text.count + (s64)operation->new_text.count;
            free_edit_operation(operation);
            drop_count += 1;
        }

        if (drop_count <= 0) break;

        int remaining = buffer->history.count - drop_count;

        if (remaining > 0) {
            memmove(buffer->history.data, buffer->history.data + drop_count, sizeof(Edit_Operation) * (size_t)remaining);
        }

        buffer->history.count      = remaining;
        buffer->undo_count         = MAX(0, buffer->undo_count - drop_count);
        buffer->text_undo_count    = MAX(0, buffer->text_undo_count - dropped_text);
        buffer->history_byte_count = MAX(0, buffer->history_byte_count - dropped_bytes);

        if (buffer->saved_text_undo_count >= 0) {
            buffer->saved_text_undo_count -= dropped_text;
        }
    }
}

void release_buffer_line_if_owned(Buffer *buffer, String *line) {
    if (line->flags & STRING_BORROWED) {
        if (buffer->borrowed_line_count > 0) {
            buffer->borrowed_line_count -= 1;

            if (buffer->borrowed_line_count == 0 && buffer->raw_content.data != NULL) {
                string_free(&buffer->raw_content);
            }
        }
    }

    string_free(line);
}

void ensure_buffer_line_owned(Buffer *buffer, String *line) {
    if (line->flags & STRING_BORROWED) {
        ensure_line_owned(line);

        if (buffer->borrowed_line_count > 0) {
            buffer->borrowed_line_count -= 1;

            if (buffer->borrowed_line_count == 0 && buffer->raw_content.data != NULL) {
                string_free(&buffer->raw_content);
            }
        }
    } else {
        ensure_line_owned(line);
    }
}

String get_range_text(Buffer *buffer, int start_x, int start_y, int end_x, int end_y) {
    String output = string_new();

    if (start_y == end_y) {
        string_append(&output, slice(buffer->lines.data[start_y], start_x, end_x - start_x));
        return output;
    }

    String first = buffer->lines.data[start_y];

    string_append(&output, slice(first, start_x, first.count - start_x));
    string_append_byte(&output, '\n');

    for (int i = start_y + 1; i < end_y; i++) {
        string_append(&output, buffer->lines.data[i]);
        string_append_byte(&output, '\n');
    }

    string_append(&output, slice(buffer->lines.data[end_y], 0, end_x));

    return output;
}

void adjust_position_for_text_edit(int *x, int *y, int start_x, int start_y, int removed_end_x, int removed_end_y, int inserted_end_x, int inserted_end_y) {
    if (compare_buffer_positions(*x, *y, start_x, start_y) < 0) {
        return;
    }

    if (compare_buffer_positions(*x, *y, removed_end_x, removed_end_y) >= 0) {
        if (*y > removed_end_y) {
            *y += inserted_end_y - removed_end_y;
        } else {
            *y = inserted_end_y;
            *x = inserted_end_x + (*x - removed_end_x);
        }

        return;
    }

    *x = start_x;
    *y = start_y;
}

void adjust_cursor_state_for_text_edit(Cursor_State *cursor, int start_x, int start_y, int removed_end_x, int removed_end_y, int inserted_end_x, int inserted_end_y) {
    adjust_position_for_text_edit(&cursor->x, &cursor->y, start_x, start_y, removed_end_x, removed_end_y, inserted_end_x, inserted_end_y);

    if (cursor->has_selection) {
        adjust_position_for_text_edit(&cursor->selection_anchor_x, &cursor->selection_anchor_y, start_x, start_y, removed_end_x, removed_end_y, inserted_end_x, inserted_end_y);
    }
}

void adjust_other_views_for_text_edit(const Buffer *buffer, const View_Buffer_State *editing_view_state, int start_x, int start_y, int removed_end_x, int removed_end_y, int inserted_end_x, int inserted_end_y) {
    int buffer_index = get_buffer_index(buffer);

    if (buffer_index < 0) return;

    int line_delta = inserted_end_y - removed_end_y;

    for (int view_index = 0; view_index < views.count; view_index++) {
        View *view = &views.data[view_index];

        for (int entry_index = 0; entry_index < view->buffer_stack.count; entry_index++) {
            View_Buffer_State *other_state = &view->buffer_stack.data[entry_index];

            if (other_state == editing_view_state || other_state->buffer_index != buffer_index) {
                continue;
            }

            adjust_position_for_text_edit(&other_state->cursor_x, &other_state->cursor_y, start_x, start_y, removed_end_x, removed_end_y, inserted_end_x, inserted_end_y);

            if (other_state->has_selection) {
                adjust_position_for_text_edit(&other_state->selection_anchor_x, &other_state->selection_anchor_y, start_x, start_y, removed_end_x, removed_end_y, inserted_end_x, inserted_end_y);
            }

            for (int cursor_index = 0; cursor_index < other_state->extra_cursors.count; cursor_index++) {
                adjust_cursor_state_for_text_edit(&other_state->extra_cursors.data[cursor_index], start_x, start_y, removed_end_x, removed_end_y, inserted_end_x, inserted_end_y);
            }

            normalize_and_merge_cursors(buffer, other_state);
            clamp_vertical_cursor_tracking(other_state);

            if (line_delta != 0) {
                if (other_state->row_offset > removed_end_y) {
                    other_state->row_offset += line_delta;
                } else if (other_state->row_offset > start_y) {
                    other_state->row_offset  = start_y;
                    other_state->wrap_offset = 0;
                }
            }

            other_state->row_offset = MIN(MAX(0, other_state->row_offset), buffer->lines.count - 1);
        }
    }
}

void apply_text_edit(Buffer *buffer, const View_Buffer_State *editing_view_state, int start_x, int start_y, String remove_text, String insert_text) {
    assert(start_y >= 0 && start_y < buffer->lines.count);
    assert(start_x >= 0 && start_x <= buffer->lines.data[start_y].count);

    int removed_end_x  = start_x;
    int removed_end_y  = start_y;
    int inserted_end_x = start_x;
    int inserted_end_y = start_y;

    compute_text_end_position(start_x, start_y, remove_text, &removed_end_x, &removed_end_y);
    compute_text_end_position(start_x, start_y, insert_text, &inserted_end_x, &inserted_end_y);

    int line_delta = inserted_end_y - removed_end_y;

    if (start_y == 0) {
        buffer->syntax_detection_cached = false;
    }

    if (!buffer->syntax_has_dirty_range) {
        buffer->syntax_has_dirty_range  = true;
        buffer->syntax_dirty_start_line = start_y;
        buffer->syntax_dirty_end_line   = inserted_end_y;
    } else {
        if (buffer->syntax_dirty_start_line > start_y) {
            buffer->syntax_dirty_start_line = start_y;
        }

        if (buffer->syntax_dirty_end_line >= removed_end_y) {
            buffer->syntax_dirty_end_line = MAX(inserted_end_y, buffer->syntax_dirty_end_line + line_delta);
        } else if (buffer->syntax_dirty_end_line < inserted_end_y) {
            buffer->syntax_dirty_end_line = inserted_end_y;
        }
    }

    if (buffer->syntax_valid_line_count > start_y) {
        int old_valid = buffer->syntax_valid_line_count;

        if (line_delta > 0 && start_y < buffer->syntax_line_states.count) {
            array_syntax_line_state_ensure_capacity(&buffer->syntax_line_states, old_valid + line_delta);

            int tail_count = old_valid - (removed_end_y + 1);

            if (tail_count > 0 && removed_end_y + 1 < old_valid) {
                memmove(buffer->syntax_line_states.data + inserted_end_y + 1, buffer->syntax_line_states.data + removed_end_y + 1, sizeof(Syntax_Line_State) * (size_t)tail_count);
            }

            Syntax_Line_State fill_state = (start_y > 0 && start_y - 1 < old_valid) ? buffer->syntax_line_states.data[start_y - 1] : (Syntax_Line_State) { 0 };
            int fill_end                 = MIN(inserted_end_y + 1, old_valid + line_delta);

            for (int row = start_y; row < fill_end; row++) {
                buffer->syntax_line_states.data[row] = fill_state;
            }

            buffer->syntax_valid_line_count  = old_valid + line_delta;
            buffer->syntax_line_states.count = MAX(buffer->syntax_line_states.count, buffer->syntax_valid_line_count);
        } else if (line_delta < 0) {
            int tail_start = removed_end_y + 1;

            if (tail_start < old_valid) {
                int tail_count = old_valid - tail_start;
                memmove(buffer->syntax_line_states.data + inserted_end_y + 1, buffer->syntax_line_states.data + tail_start, sizeof(Syntax_Line_State) * (size_t)tail_count);
                buffer->syntax_valid_line_count = MAX(inserted_end_y + 1, old_valid + line_delta);
            } else {
                buffer->syntax_valid_line_count = start_y;
            }
        }
    }

    s64 newline_bytes = (buffer->line_ending == LINE_ENDING_CRLF) ? 2 : 1;
    s64 old_line_count = buffer->lines.count;

    mark_buffer_git_diff_dirty(buffer);

    if (remove_text.count > 0) {
        int end_y = removed_end_y;
        int end_x = removed_end_x;

        assert(end_y < buffer->lines.count);
        assert(end_x <= buffer->lines.data[end_y].count);

        if (start_y == end_y) {
            ensure_buffer_line_owned(buffer, &buffer->lines.data[start_y]);

            String *line = &buffer->lines.data[start_y];
            int count    = end_x - start_x;

            memmove(line->data + start_x, line->data + end_x, (size_t)(line->count - end_x));

            line->count               -= count;
            buffer->total_byte_length -= (s64)count;
        } else {
            ensure_buffer_line_owned(buffer, &buffer->lines.data[start_y]);

            String *first      = &buffer->lines.data[start_y];
            String *last       = &buffer->lines.data[end_y];
            s64 removed_bytes  = (s64)(first->count - start_x) + (s64)end_x;
            first->count       = start_x;

            string_append(first, slice(*last, end_x, last->count - end_x));

            for (int i = start_y + 1; i <= end_y; i++) {
                if (i < end_y) removed_bytes += (s64)buffer->lines.data[i].count;
                release_buffer_line_if_owned(buffer, &buffer->lines.data[i]);
            }

            int remove_count = end_y - start_y;
            int tail_count   = buffer->lines.count - (end_y + 1);

            if (tail_count > 0) {
                memmove(buffer->lines.data + start_y + 1, buffer->lines.data + end_y + 1, sizeof(String) * (size_t)tail_count);
            }

            buffer->lines.count       -= remove_count;
            buffer->total_byte_length -= removed_bytes;
        }
    }

    if (insert_text.count > 0) {
        Array_String parts = split_with_allocator(insert_text, '\n', temporary_allocator);

        ensure_buffer_line_owned(buffer, &buffer->lines.data[start_y]);

        String *current_line = &buffer->lines.data[start_y];

        if (parts.count == 1) {
            String part = parts.data[0];
            string_insert_bytes(current_line, part.data, part.count, start_x);
            buffer->total_byte_length += (s64)part.count;
        } else {
            String tail         = string_clone(slice(*current_line, start_x, current_line->count - start_x));
            current_line->count = start_x;

            string_append(current_line, parts.data[0]);
            s64 inserted_bytes = (s64)parts.data[0].count;

            int extra_line_count = parts.count - 1;
            int old_count        = buffer->lines.count;
            int insert_at        = start_y + 1;

            array_string_ensure_capacity(&buffer->lines, old_count + extra_line_count);

            if (insert_at < old_count) {
                memmove(buffer->lines.data + insert_at + extra_line_count, buffer->lines.data + insert_at, sizeof(String) * (size_t)(old_count - insert_at));
            }

            for (int i = 1; i < extra_line_count; i++) {
                buffer->lines.data[insert_at + i - 1] = string_clone(parts.data[i]);
                inserted_bytes += (s64)parts.data[i].count;
            }

            String last_line = string_clone(parts.data[extra_line_count]);
            inserted_bytes  += (s64)parts.data[extra_line_count].count;

            string_append(&last_line, tail);
            string_free(&tail);

            buffer->lines.data[insert_at + extra_line_count - 1] = last_line;
            buffer->lines.count += extra_line_count;
            buffer->total_byte_length += inserted_bytes;
        }
    }

    s64 line_count_delta       = (s64)buffer->lines.count - old_line_count;
    buffer->total_byte_length += line_count_delta * newline_bytes;
    buffer->edit_version      += 1;

    if (start_y == 0 && buffer->override_syntax_definition == NULL) {
        buffer->cached_syntax_definition = NULL;
    }

    adjust_other_views_for_text_edit(buffer, editing_view_state, start_x, start_y, removed_end_x, removed_end_y, inserted_end_x, inserted_end_y);
}

void record_and_apply_edit(Buffer *buffer, View_Buffer_State *view_state, int start_x, int start_y, String old_text, String new_text, int cursor_x_before, int cursor_y_before, int cursor_x_after, int cursor_y_after, Batch_Kind kind, int next_batch_x, int next_batch_y, bool join_previous_group) {
    bool is_text_edit = (old_text.count > 0 || new_text.count > 0);

    if (!is_text_edit && buffer->undo_count < buffer->history.count) {
        string_free(&old_text);
        string_free(&new_text);

        if (view_state != NULL) {
            view_state->cursor_x             = cursor_x_after;
            view_state->cursor_y             = cursor_y_after;
            view_state->has_selection        = false;
            view_state->has_preferred_column = false;
            view_state->manual_scroll        = false;
        }

        return;
    }

    if (is_text_edit && buffer->undo_count < buffer->history.count) {
        for (int i = buffer->undo_count; i < buffer->history.count; i++) {
            buffer->history_byte_count = MAX(0, buffer->history_byte_count - (s64)buffer->history.data[i].old_text.count - (s64)buffer->history.data[i].new_text.count);
            free_edit_operation(&buffer->history.data[i]);
        }

        buffer->history.count = buffer->undo_count;

        if (buffer->saved_text_undo_count > buffer->text_undo_count) {
            buffer->saved_text_undo_count = -1;
        }
    }

    u64 now      = get_time_milliseconds();
    u64 group_id = 0;

    if (join_previous_group && buffer->undo_count > 0) {
        group_id = buffer->history.data[buffer->undo_count - 1].group_id;
    } else if (kind != BATCH_NONE && kind == buffer->batch_kind && buffer->undo_count > 0 && start_y == buffer->batch_last_y && ((kind == BATCH_INSERT_WORD || kind == BATCH_INSERT_SPACE) ? (start_x == buffer->batch_last_x) : (cursor_x_before == buffer->batch_last_x)) && (now - buffer->batch_last_time_milliseconds) <= UNDO_BATCH_TIMEOUT_MILLISECONDS) {
        group_id = buffer->history.data[buffer->undo_count - 1].group_id;
    } else {
        buffer->next_group_id += 1;
        group_id = buffer->next_group_id;
    }

    if (is_text_edit) {
        apply_text_edit(buffer, view_state, start_x, start_y, old_text, new_text);
    }

    bool coalesced = false;

    if (!join_previous_group && (kind == BATCH_INSERT_WORD || kind == BATCH_INSERT_SPACE) && buffer->undo_count > 0) {
        Edit_Operation *last = &buffer->history.data[buffer->undo_count - 1];

        if (last->group_id == group_id && last->old_text.count == 0 && old_text.count == 0 && last->start_y == start_y && last->start_x + last->new_text.count == start_x) {
            string_append(&last->new_text, new_text);
            buffer->history_byte_count += (s64)new_text.count;

            last->cursor_x_after = cursor_x_after;
            last->cursor_y_after = cursor_y_after;

            string_free(&old_text);
            string_free(&new_text);

            coalesced = true;
        }
    }

    if (!coalesced) {
        Edit_Operation operation = {
            .start_x         = start_x,
            .start_y         = start_y,
            .old_text        = old_text,
            .new_text        = new_text,
            .cursor_x_before = cursor_x_before,
            .cursor_y_before = cursor_y_before,
            .cursor_x_after  = cursor_x_after,
            .cursor_y_after  = cursor_y_after,
            .group_id        = group_id,
        };

        buffer->history_byte_count += (s64)old_text.count + (s64)new_text.count;
        array_edit_operation_add(&buffer->history, operation);

        buffer->undo_count = buffer->history.count;

        if (is_text_edit) {
            buffer->text_undo_count += 1;
        }

        prune_buffer_edit_history(buffer);
    }

    if (view_state != NULL) {
        view_state->cursor_x             = cursor_x_after;
        view_state->cursor_y             = cursor_y_after;
        view_state->has_selection        = false;
        view_state->has_preferred_column = false;
        view_state->manual_scroll        = false;
    }

    update_buffer_dirty_state(buffer);

    buffer->batch_kind                   = kind;
    buffer->batch_last_x                 = next_batch_x;
    buffer->batch_last_y                 = next_batch_y;
    buffer->batch_last_time_milliseconds = now;
}

void record_cursor_state_operation(Buffer *buffer, View_Buffer_State *view_state, int cursor_x_before, int cursor_y_before, Array_Cursor_State extra_cursors_before, int vertical_direction_before, int vertical_steps_before) {
    if (buffer->undo_count < buffer->history.count) {
        array_cursor_state_free(&extra_cursors_before);
        return;
    }

    bool had_selection     = view_state->has_selection;
    int anchor_x           = view_state->selection_anchor_x;
    int anchor_y           = view_state->selection_anchor_y;
    int preferred_column   = view_state->preferred_column;
    bool has_preferred     = view_state->has_preferred_column;
    int vertical_direction = view_state->vertical_cursor_direction;
    int vertical_steps     = view_state->vertical_cursor_steps;

    record_and_apply_edit(buffer, view_state, view_state->cursor_x, view_state->cursor_y, (String) { 0 }, (String) { 0 }, cursor_x_before, cursor_y_before, view_state->cursor_x, view_state->cursor_y, BATCH_NONE, 0, 0, false);

    if (buffer->undo_count > 0) {
        Edit_Operation *operation = &buffer->history.data[buffer->undo_count - 1];

        operation->extra_cursors_before             = extra_cursors_before;
        operation->extra_cursors_after              = clone_cursor_state_array(&view_state->extra_cursors);
        operation->vertical_cursor_direction_before = vertical_direction_before;
        operation->vertical_cursor_steps_before     = vertical_steps_before;
        operation->vertical_cursor_direction_after  = vertical_direction;
        operation->vertical_cursor_steps_after      = vertical_steps;
    } else {
        array_cursor_state_free(&extra_cursors_before);
    }

    view_state->has_selection             = had_selection;
    view_state->selection_anchor_x        = anchor_x;
    view_state->selection_anchor_y        = anchor_y;
    view_state->preferred_column          = preferred_column;
    view_state->has_preferred_column      = has_preferred;
    view_state->vertical_cursor_direction = vertical_direction;
    view_state->vertical_cursor_steps     = vertical_steps;
}

void undo(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();

    if (buffer->undo_count == 0) return;

    u64 target_group                = buffer->history.data[buffer->undo_count - 1].group_id;
    Edit_Operation *first_operation = NULL;

    while (buffer->undo_count > 0 && buffer->history.data[buffer->undo_count - 1].group_id == target_group) {
        Edit_Operation *operation = &buffer->history.data[buffer->undo_count - 1];
        bool is_text_edit         = (operation->old_text.count > 0 || operation->new_text.count > 0);

        if (is_text_edit) {
            apply_text_edit(buffer, view_state, operation->start_x, operation->start_y, operation->new_text, operation->old_text);
            buffer->text_undo_count -= 1;
        }

        first_operation     = operation;
        buffer->undo_count -= 1;
    }

    if (first_operation != NULL) {
        view_state->cursor_x = first_operation->cursor_x_before;
        view_state->cursor_y = first_operation->cursor_y_before;

        copy_cursor_state_array(&view_state->extra_cursors, &first_operation->extra_cursors_before);

        view_state->vertical_cursor_direction = first_operation->vertical_cursor_direction_before;
        view_state->vertical_cursor_steps     = first_operation->vertical_cursor_steps_before;
    }

    view_state->has_selection = false;

    for (int i = 0; i < view_state->extra_cursors.count; i++) {
        view_state->extra_cursors.data[i].has_selection = false;
    }

    view_state->manual_scroll = false;
    buffer->batch_kind        = BATCH_NONE;

    reset_cursor_preferred_columns(view_state);
    normalize_and_merge_cursors(buffer, view_state);
    clamp_vertical_cursor_tracking(view_state);
    update_buffer_dirty_state(buffer);
}

void redo(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();

    if (buffer->undo_count >= buffer->history.count) return;

    u64 target_group               = buffer->history.data[buffer->undo_count].group_id;
    Edit_Operation *last_operation = NULL;

    while (buffer->undo_count < buffer->history.count && buffer->history.data[buffer->undo_count].group_id == target_group) {
        Edit_Operation *operation = &buffer->history.data[buffer->undo_count];
        bool is_text_edit         = (operation->old_text.count > 0 || operation->new_text.count > 0);

        if (is_text_edit) {
            apply_text_edit(buffer, view_state, operation->start_x, operation->start_y, operation->old_text, operation->new_text);
            buffer->text_undo_count += 1;
        }

        last_operation      = operation;
        buffer->undo_count += 1;
    }

    if (last_operation != NULL) {
        view_state->cursor_x = last_operation->cursor_x_after;
        view_state->cursor_y = last_operation->cursor_y_after;

        copy_cursor_state_array(&view_state->extra_cursors, &last_operation->extra_cursors_after);

        view_state->vertical_cursor_direction = last_operation->vertical_cursor_direction_after;
        view_state->vertical_cursor_steps     = last_operation->vertical_cursor_steps_after;
    }

    view_state->has_selection = false;

    for (int i = 0; i < view_state->extra_cursors.count; i++) {
        view_state->extra_cursors.data[i].has_selection = false;
    }

    view_state->manual_scroll = false;
    buffer->batch_kind        = BATCH_NONE;

    reset_cursor_preferred_columns(view_state);
    normalize_and_merge_cursors(buffer, view_state);
    clamp_vertical_cursor_tracking(view_state);
    update_buffer_dirty_state(buffer);
}

void delete_selection(Buffer *buffer, View_Buffer_State *view_state) {
    if (!view_state->has_selection) return;

    int start_x = 0;
    int start_y = 0;
    int end_x   = 0;
    int end_y   = 0;

    get_selection_range(buffer, view_state, &start_x, &start_y, &end_x, &end_y);

    String old_text = get_range_text(buffer, start_x, start_y, end_x, end_y);

    if (old_text.count == 0) {
        string_free(&old_text);

        view_state->cursor_y             = start_y;
        view_state->cursor_x             = start_x;
        view_state->has_selection        = false;
        view_state->has_preferred_column = false;

        return;
    }

    record_and_apply_edit(buffer, view_state, start_x, start_y, old_text, (String) { 0 }, view_state->cursor_x, view_state->cursor_y, start_x, start_y, BATCH_NONE, 0, 0, false);
}

