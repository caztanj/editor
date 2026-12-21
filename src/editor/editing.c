typedef struct multi_cursor_edit_session {
    Buffer *buffer;
    View_Buffer_State *view_state;
    Indexed_Cursor *cursors;
    Array_Cursor_State extra_cursors_before;
    u64 now_milliseconds;
    int cursor_count;
    int primary_before_x;
    int primary_before_y;
    int vertical_direction_before;
    int vertical_steps_before;
    int first_operation_index;
    u8 kind;
    bool join_next;
    bool joined_existing_group;
    bool recorded_any;
} Multi_Cursor_Edit_Session;

Multi_Cursor_Edit_Session begin_multi_cursor_edit(Buffer *buffer, View_Buffer_State *view_state, Batch_Kind kind) {
    u64 now          = get_time_milliseconds();
    bool should_join = (kind != BATCH_NONE && kind == buffer->batch_kind && buffer->undo_count > 0 && buffer->batch_last_y == -1 && (now - buffer->batch_last_time_milliseconds) <= UNDO_BATCH_TIMEOUT_MILLISECONDS);

    int maximum_count       = 1 + view_state->extra_cursors.count;
    Indexed_Cursor *cursors = memory_allocate_uninitialized(temporary_allocator, sizeof(Indexed_Cursor) * (s64)maximum_count);
    int cursor_count        = collect_buffer_cursors_sorted(buffer, view_state, cursors);

    begin_buffer_edit_batch(buffer);

    return (Multi_Cursor_Edit_Session) {
        .buffer                    = buffer,
        .view_state                = view_state,
        .cursors                   = cursors,
        .cursor_count              = cursor_count,
        .primary_before_x          = view_state->cursor_x,
        .primary_before_y          = view_state->cursor_y,
        .extra_cursors_before      = should_join ? (Array_Cursor_State) { 0 } : clone_cursor_state_array(&view_state->extra_cursors),
        .vertical_direction_before = view_state->vertical_cursor_direction,
        .vertical_steps_before     = view_state->vertical_cursor_steps,
        .kind                      = kind,
        .now_milliseconds          = now,
        .join_next                 = should_join,
        .joined_existing_group     = should_join,
        .recorded_any              = false,
        .first_operation_index     = -1,
    };
}

void record_multi_cursor_operation(Multi_Cursor_Edit_Session *session, int start_x, int start_y, String old_text, String new_text, int cursor_x_after, int cursor_y_after) {
    record_and_apply_edit(session->buffer, session->view_state, start_x, start_y, old_text, new_text, session->primary_before_x, session->primary_before_y, cursor_x_after, cursor_y_after, BATCH_NONE, 0, -1, session->join_next);

    if (!session->recorded_any && session->buffer->undo_count > 0) {
        session->first_operation_index = session->buffer->undo_count - 1;
    }

    session->join_next    = true;
    session->recorded_any = true;
}

void apply_multi_cursor_step(Multi_Cursor_Edit_Session *session, int cursor_index, int start_x, int start_y, String old_text, String new_text, int new_x, int new_y) {
    int removed_end_x  = 0;
    int removed_end_y  = 0;
    int inserted_end_x = 0;
    int inserted_end_y = 0;

    compute_text_end_position(start_x, start_y, old_text, &removed_end_x, &removed_end_y);
    compute_text_end_position(start_x, start_y, new_text, &inserted_end_x, &inserted_end_y);

    record_multi_cursor_operation(session, start_x, start_y, old_text, new_text, new_x, new_y);

    session->cursors[cursor_index].cursor.x                    = new_x;
    session->cursors[cursor_index].cursor.y                    = new_y;
    session->cursors[cursor_index].cursor.has_selection        = false;
    session->cursors[cursor_index].cursor.has_preferred_column = false;

    for (int j = cursor_index + 1; j < session->cursor_count; j++) {
        adjust_cursor_state_for_edit(&session->cursors[j].cursor, removed_end_x, removed_end_y, inserted_end_x, inserted_end_y);
    }
}

void finish_multi_cursor_edit(Multi_Cursor_Edit_Session *session) {
    Buffer *buffer                = session->buffer;
    View_Buffer_State *view_state = session->view_state;

    write_back_sorted_merged_cursors(buffer, view_state, session->cursors, session->cursor_count);
    reset_cursor_preferred_columns(view_state);
    clamp_vertical_cursor_tracking(view_state);

    buffer->batch_kind                   = session->kind;
    buffer->batch_last_x                 = 0;
    buffer->batch_last_y                 = -1;
    buffer->batch_last_time_milliseconds = session->now_milliseconds;

    if (session->recorded_any && buffer->undo_count > 0) {
        if (!session->joined_existing_group && session->first_operation_index >= 0) {
            Edit_Operation *first = &buffer->history.data[session->first_operation_index];

            first->extra_cursors_before             = session->extra_cursors_before;
            first->vertical_cursor_direction_before = session->vertical_direction_before;
            first->vertical_cursor_steps_before     = session->vertical_steps_before;
            session->extra_cursors_before           = (Array_Cursor_State) { 0 };
        } else {
            array_cursor_state_free(&session->extra_cursors_before);
        }

        Edit_Operation *last = &buffer->history.data[buffer->undo_count - 1];

        last->cursor_x_after = view_state->cursor_x;
        last->cursor_y_after = view_state->cursor_y;

        array_cursor_state_free(&last->extra_cursors_after);

        last->extra_cursors_after             = clone_cursor_state_array(&view_state->extra_cursors);
        last->vertical_cursor_direction_after = view_state->vertical_cursor_direction;
        last->vertical_cursor_steps_after     = view_state->vertical_cursor_steps;
    } else {
        array_cursor_state_free(&session->extra_cursors_before);
    }

    end_buffer_edit_batch(buffer);
}

int compare_integers_ascending(const void *left_pointer, const void *right_pointer) {
    int left  = *(const int *)left_pointer;
    int right = *(const int *)right_pointer;

    return (left < right) ? -1 : ((left > right) ? 1 : 0);
}

void get_cursor_state_spanned_line_range(const Buffer *buffer, const Cursor_State *cursor, int *output_first_line, int *output_last_line) {
    if (cursor->has_selection) {
        int start_x = 0;
        int start_y = 0;
        int end_x   = 0;
        int end_y   = 0;

        get_cursor_state_selection_range(buffer, cursor, &start_x, &start_y, &end_x, &end_y);

        *output_first_line = start_y;
        *output_last_line  = (end_y > start_y && end_x == 0) ? (end_y - 1) : end_y;

        return;
    }

    int clamped_y      = MIN(MAX(0, cursor->y), buffer->lines.count - 1);

    *output_first_line = clamped_y;
    *output_last_line  = clamped_y;
}

int *collect_unique_cursor_lines(const Buffer *buffer, const Indexed_Cursor *cursors, int cursor_count, bool include_selections, int *output_line_count) {
    int capacity = 0;

    for (int i = 0; i < cursor_count; i++) {
        if (include_selections && cursors[i].cursor.has_selection) {
            int first_line = 0;
            int last_line  = 0;

            get_cursor_state_spanned_line_range(buffer, &cursors[i].cursor, &first_line, &last_line);

            capacity += (last_line - first_line + 1);
        } else {
            capacity += 1;
        }
    }

    int *lines = memory_allocate_uninitialized(temporary_allocator, sizeof(int) * (s64)MAX(1, capacity));
    int count  = 0;

    for (int i = 0; i < cursor_count; i++) {
        if (include_selections && cursors[i].cursor.has_selection) {
            int first_line = 0;
            int last_line  = 0;

            get_cursor_state_spanned_line_range(buffer, &cursors[i].cursor, &first_line, &last_line);

            for (int line_index = first_line; line_index <= last_line; line_index++) {
                lines[count++] = line_index;
            }
        } else {
            lines[count++] = MIN(MAX(0, cursors[i].cursor.y), buffer->lines.count - 1);
        }
    }

    if (count > 1) {
        qsort(lines, (size_t)count, sizeof(int), compare_integers_ascending);
    }

    int unique_count = 0;

    for (int i = 0; i < count; i++) {
        if (unique_count == 0 || lines[i] != lines[unique_count - 1]) {
            lines[unique_count++] = lines[i];
        }
    }

    *output_line_count = unique_count;

    return lines;
}

void cursor_delete_selection_in_session(Multi_Cursor_Edit_Session *session, int cursor_index) {
    Cursor_State *cursor = &session->cursors[cursor_index].cursor;
    int start_x          = 0;
    int start_y          = 0;
    int end_x            = 0;
    int end_y            = 0;

    get_cursor_state_selection_range(session->buffer, cursor, &start_x, &start_y, &end_x, &end_y);

    String old_text = get_range_text(session->buffer, start_x, start_y, end_x, end_y);

    if (old_text.count == 0) {
        string_free(&old_text);
        cursor->x             = start_x;
        cursor->y             = start_y;
        cursor->has_selection = false;

        return;
    }

    apply_multi_cursor_step(session, cursor_index, start_x, start_y, old_text, string_new(), start_x, start_y);
}

void copy_selection(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();

    if (!view_state_has_multiple_cursors(view_state)) {
        if (!view_state->has_selection) return;

        int start_x = 0;
        int start_y = 0;
        int end_x   = 0;
        int end_y   = 0;

        get_selection_range(buffer, view_state, &start_x, &start_y, &end_x, &end_y);

        String selected_text = get_range_text(buffer, start_x, start_y, end_x, end_y);

        set_clipboard_text(selected_text);
        string_free(&selected_text);

        return;
    }

    Indexed_Cursor *cursors = memory_allocate_uninitialized(temporary_allocator, sizeof(Indexed_Cursor) * (s64)(1 + view_state->extra_cursors.count));
    int cursor_count        = collect_buffer_cursors_sorted(buffer, view_state, cursors);
    String combined         = string_new();
    bool copied_any         = false;

    for (int i = 0; i < cursor_count; i++) {
        if (!cursors[i].cursor.has_selection) continue;

        int start_x = 0;
        int start_y = 0;
        int end_x   = 0;
        int end_y   = 0;

        get_cursor_state_selection_range(buffer, &cursors[i].cursor, &start_x, &start_y, &end_x, &end_y);

        if (compare_buffer_positions(start_x, start_y, end_x, end_y) >= 0) continue;

        if (copied_any) {
            string_append_byte(&combined, '\n');
        }

        String piece = get_range_text(buffer, start_x, start_y, end_x, end_y);

        string_append(&combined, piece);
        string_free(&piece);

        copied_any = true;
    }

    if (!copied_any) {
        string_free(&combined);
        return;
    }

    set_clipboard_text(combined);
    string_free(&combined);
}

void paste_text(String text) {
    String normalized = normalize_pasted_line_endings_temporary(text);

    if (normalized.count == 0) return;

    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    assert(view_state->cursor_y >= 0 && view_state->cursor_y < buffer->lines.count);

    if (!view_state_has_multiple_cursors(view_state)) {
        int cursor_x_before     = view_state->cursor_x;
        int cursor_y_before     = view_state->cursor_y;
        bool replaced_selection = view_state->has_selection;

        if (replaced_selection) {
            delete_selection(buffer, view_state);
        }

        String *current_line = &buffer->lines.data[view_state->cursor_y];
        int split_at         = MIN(view_state->cursor_x, current_line->count);

        Array_String paste_lines = split_with_allocator(normalized, '\n', temporary_allocator);

        int after_y = view_state->cursor_y + (paste_lines.count - 1);
        int after_x = (paste_lines.count == 1) ? (split_at + paste_lines.data[0].count) : paste_lines.data[paste_lines.count - 1].count;

        record_and_apply_edit(buffer, view_state, split_at, view_state->cursor_y, string_new(), string_clone(normalized), replaced_selection ? view_state->cursor_x : cursor_x_before, replaced_selection ? view_state->cursor_y : cursor_y_before, after_x, after_y, BATCH_NONE, 0, 0, replaced_selection);
        return;
    }

    Array_String paste_lines          = split_with_allocator(normalized, '\n', temporary_allocator);
    Multi_Cursor_Edit_Session session = begin_multi_cursor_edit(buffer, view_state, BATCH_NONE);
    bool paste_per_cursor             = (paste_lines.count == session.cursor_count);

    for (int i = session.cursor_count - 1; i >= 0; i--) {
        Cursor_State *cursor = &session.cursors[i].cursor;
        String old_text      = string_new();
        int start_x          = MIN(cursor->x, buffer->lines.data[cursor->y].count);
        int start_y          = cursor->y;

        if (cursor->has_selection) {
            int end_x = 0;
            int end_y = 0;

            get_cursor_state_selection_range(buffer, cursor, &start_x, &start_y, &end_x, &end_y);
            string_free(&old_text);

            old_text = get_range_text(buffer, start_x, start_y, end_x, end_y);
        }

        String new_text = paste_per_cursor ? string_clone(paste_lines.data[i]) : string_clone(normalized);
        int after_x     = 0;
        int after_y     = 0;

        compute_text_end_position(start_x, start_y, new_text, &after_x, &after_y);
        apply_multi_cursor_step(&session, i, start_x, start_y, old_text, new_text, after_x, after_y);
    }

    finish_multi_cursor_edit(&session);
}

void paste(void) {
    paste_text(get_clipboard_text_temporary());
}

int count_line_indentation_before_column(String line, int limit_x) {
    int count = 0;
    int limit = MIN(limit_x, line.count);

    while (count < limit && (line.data[count] == ' ' || line.data[count] == '\t')) {
        count += 1;
    }

    return count;
}

String build_newline_with_indentation(String line, int indentation_length) {
    String text = string_new_with_capacity(1 + indentation_length);
    string_append_byte(&text, '\n');

    if (indentation_length > 0) {
        string_append_bytes(&text, line.data, indentation_length);
    }

    return text;
}

void insert_new_line(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    assert(view_state->cursor_y >= 0 && view_state->cursor_y < buffer->lines.count);

    if (!view_state_has_multiple_cursors(view_state)) {
        bool replaced_selection = view_state->has_selection;

        if (replaced_selection) {
            delete_selection(buffer, view_state);
        }

        String *line           = &buffer->lines.data[view_state->cursor_y];
        int split_at           = MIN(view_state->cursor_x, line->count);
        int indentation_length = (split_at == line->count) ? count_line_indentation_before_column(*line, split_at) : 0;
        String new_text        = build_newline_with_indentation(*line, indentation_length);

        record_and_apply_edit(buffer, view_state, split_at, view_state->cursor_y, string_new(), new_text, view_state->cursor_x, view_state->cursor_y, indentation_length, view_state->cursor_y + 1, BATCH_NONE, 0, 0, replaced_selection);

        return;
    }

    Multi_Cursor_Edit_Session session = begin_multi_cursor_edit(buffer, view_state, BATCH_NONE);

    for (int i = session.cursor_count - 1; i >= 0; i--) {
        Cursor_State *cursor = &session.cursors[i].cursor;
        String old_text      = string_new();
        int start_x          = MIN(cursor->x, buffer->lines.data[cursor->y].count);
        int start_y          = cursor->y;
        int end_x            = start_x;
        int end_y            = start_y;

        if (cursor->has_selection) {
            get_cursor_state_selection_range(buffer, cursor, &start_x, &start_y, &end_x, &end_y);
            string_free(&old_text);

            old_text = get_range_text(buffer, start_x, start_y, end_x, end_y);
        }

        bool at_end_of_line    = (end_x == buffer->lines.data[end_y].count);
        int indentation_length = at_end_of_line ? count_line_indentation_before_column(buffer->lines.data[start_y], start_x) : 0;
        String new_text        = build_newline_with_indentation(buffer->lines.data[start_y], indentation_length);

        apply_multi_cursor_step(&session, i, start_x, start_y, old_text, new_text, indentation_length, start_y + 1);
    }

    finish_multi_cursor_edit(&session);
}

void insert_line_below(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    assert(view_state->cursor_y >= 0 && view_state->cursor_y < buffer->lines.count);

    if (!view_state_has_multiple_cursors(view_state)) {
        String line            = buffer->lines.data[view_state->cursor_y];
        int indentation_length = count_line_indentation_before_column(line, line.count);
        String new_text        = build_newline_with_indentation(line, indentation_length);

        record_and_apply_edit(buffer, view_state, line.count, view_state->cursor_y, string_new(), new_text, view_state->cursor_x, view_state->cursor_y, indentation_length, view_state->cursor_y + 1, BATCH_NONE, 0, 0, false);

        return;
    }

    Multi_Cursor_Edit_Session session = begin_multi_cursor_edit(buffer, view_state, BATCH_NONE);

    for (int i = session.cursor_count - 1; i >= 0; i--) {
        Cursor_State *cursor   = &session.cursors[i].cursor;
        int target_y           = cursor->y;
        String line            = buffer->lines.data[target_y];
        int indentation_length = count_line_indentation_before_column(line, line.count);
        String new_text        = build_newline_with_indentation(line, indentation_length);

        apply_multi_cursor_step(&session, i, line.count, target_y, string_new(), new_text, indentation_length, target_y + 1);
    }

    finish_multi_cursor_edit(&session);
}

void delete_line(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();

    if (!view_state_has_multiple_cursors(view_state) && !view_state->has_selection) {
        if (buffer->lines.count <= 1) {
            if (buffer->lines.data[0].count > 0) {
                record_and_apply_edit(buffer, view_state, 0, 0, string_clone(buffer->lines.data[0]), (String) { 0 }, view_state->cursor_x, view_state->cursor_y, 0, 0, BATCH_NONE, 0, 0, false);
            }

            return;
        }

        assert(view_state->cursor_y >= 0 && view_state->cursor_y < buffer->lines.count);

        int delete_y = view_state->cursor_y;

        if (delete_y < buffer->lines.count - 1) {
            String old_text = string_clone(buffer->lines.data[delete_y]);
            string_append_byte(&old_text, '\n');

            int after_y = delete_y;
            int after_x = clamp_utf8_byte_index(buffer->lines.data[delete_y + 1], view_state->cursor_x);

            record_and_apply_edit(buffer, view_state, 0, delete_y, old_text, (String) { 0 }, view_state->cursor_x, view_state->cursor_y, after_x, after_y, BATCH_NONE, 0, 0, false);
        } else {
            int previous_length = buffer->lines.data[delete_y - 1].count;
            String old_text     = string_from_cstring("\n");

            string_append(&old_text, buffer->lines.data[delete_y]);

            int after_y = delete_y - 1;
            int after_x = clamp_utf8_byte_index(buffer->lines.data[delete_y - 1], view_state->cursor_x);

            record_and_apply_edit(buffer, view_state, previous_length, delete_y - 1, old_text, (String) { 0 }, view_state->cursor_x, view_state->cursor_y, after_x, after_y, BATCH_NONE, 0, 0, false);
        }

        return;
    }

    Multi_Cursor_Edit_Session session = begin_multi_cursor_edit(buffer, view_state, BATCH_NONE);
    int target_line_count             = 0;
    int *target_lines                 = collect_unique_cursor_lines(buffer, session.cursors, session.cursor_count, true, &target_line_count);

    int run_end_index = target_line_count - 1;

    while (run_end_index >= 0) {
        int run_start_index = run_end_index;

        while (run_start_index > 0 && target_lines[run_start_index - 1] == target_lines[run_start_index] - 1) {
            run_start_index -= 1;
        }

        int run_first_line = target_lines[run_start_index];
        int run_last_line  = target_lines[run_end_index];
        int remove_count   = run_last_line - run_first_line + 1;

        if (run_first_line >= buffer->lines.count) {
            run_end_index = run_start_index - 1;
            continue;
        }

        if (run_last_line >= buffer->lines.count) {
            run_last_line = buffer->lines.count - 1;
            remove_count  = run_last_line - run_first_line + 1;
        }

        if (remove_count >= buffer->lines.count) {
            String old_text = get_range_text(buffer, 0, 0, buffer->lines.data[buffer->lines.count - 1].count, buffer->lines.count - 1);

            if (old_text.count > 0) {
                record_multi_cursor_operation(&session, 0, 0, old_text, (String) { 0 }, 0, 0);
            } else {
                string_free(&old_text);
            }

            for (int j = 0; j < session.cursor_count; j++) {
                session.cursors[j].cursor.x             = 0;
                session.cursors[j].cursor.y             = 0;
                session.cursors[j].cursor.has_selection = false;
            }
        } else if (run_last_line < buffer->lines.count - 1) {
            String old_text = get_range_text(buffer, 0, run_first_line, buffer->lines.data[run_last_line].count, run_last_line);
            string_append_byte(&old_text, '\n');

            record_multi_cursor_operation(&session, 0, run_first_line, old_text, (String) { 0 }, 0, run_first_line);

            for (int j = 0; j < session.cursor_count; j++) {
                Cursor_State *cursor = &session.cursors[j].cursor;

                if (cursor->y > run_last_line) {
                    cursor->y -= remove_count;
                } else if (cursor->y >= run_first_line) {
                    cursor->y             = run_first_line;
                    cursor->x             = clamp_utf8_byte_index(buffer->lines.data[run_first_line], cursor->x);
                    cursor->has_selection = false;
                }
            }
        } else {
            int previous_length = buffer->lines.data[run_first_line - 1].count;
            String old_text     = string_from_cstring("\n");
            String block_text   = get_range_text(buffer, 0, run_first_line, buffer->lines.data[run_last_line].count, run_last_line);

            string_append(&old_text, block_text);
            string_free(&block_text);

            record_multi_cursor_operation(&session, previous_length, run_first_line - 1, old_text, (String) { 0 }, previous_length, run_first_line - 1);

            for (int j = 0; j < session.cursor_count; j++) {
                Cursor_State *cursor = &session.cursors[j].cursor;

                if (cursor->y >= run_first_line) {
                    cursor->y             = run_first_line - 1;
                    cursor->x             = clamp_utf8_byte_index(buffer->lines.data[run_first_line - 1], cursor->x);
                    cursor->has_selection = false;
                }
            }
        }

        run_end_index = run_start_index - 1;
    }

    for (int j = 0; j < session.cursor_count; j++) {
        session.cursors[j].cursor.has_selection = false;
    }

    finish_multi_cursor_edit(&session);
}

void cut(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    assert(view_state->cursor_y >= 0 && view_state->cursor_y < buffer->lines.count);

    if (!view_state_has_multiple_cursors(view_state)) {
        if (view_state->has_selection) {
            copy_selection();
            delete_selection(buffer, view_state);

            return;
        }

        String line     = buffer->lines.data[view_state->cursor_y];
        String cut_text = string_clone(line);

        if (buffer->lines.count > 1) {
            string_append_byte(&cut_text, '\n');
        }

        set_clipboard_text(cut_text);
        string_free(&cut_text);

        delete_line();

        return;
    }

    bool any_selection = view_state->has_selection;
    for (int i = 0; !any_selection && i < view_state->extra_cursors.count; i++) {
        if (view_state->extra_cursors.data[i].has_selection) {
            any_selection = true;
        }
    }

    if (any_selection) {
        copy_selection();

        Multi_Cursor_Edit_Session session = begin_multi_cursor_edit(buffer, view_state, BATCH_NONE);

        for (int i = session.cursor_count - 1; i >= 0; i--) {
            if (session.cursors[i].cursor.has_selection) {
                cursor_delete_selection_in_session(&session, i);
            }
        }

        finish_multi_cursor_edit(&session);

        return;
    }

    Indexed_Cursor *cursors = memory_allocate_uninitialized(temporary_allocator, sizeof(Indexed_Cursor) * (s64)(1 + view_state->extra_cursors.count));
    int cursor_count        = collect_buffer_cursors_sorted(buffer, view_state, cursors);
    int line_count          = 0;
    int *lines              = collect_unique_cursor_lines(buffer, cursors, cursor_count, false, &line_count);

    String combined = string_new();

    for (int i = 0; i < line_count; i++) {
        if (i > 0) {
            string_append_byte(&combined, '\n');
        }

        string_append(&combined, buffer->lines.data[lines[i]]);
    }

    set_clipboard_text(combined);
    string_free(&combined);

    delete_line();
}

typedef struct deletion_range {
    int start_x;
    int start_y;
    int end_x;
    int end_y;
} Deletion_Range;

int compare_deletion_ranges(const void *left_pointer, const void *right_pointer) {
    const Deletion_Range *left  = (const Deletion_Range *)left_pointer;
    const Deletion_Range *right = (const Deletion_Range *)right_pointer;
    int start_order             = compare_buffer_positions(left->start_x, left->start_y, right->start_x, right->start_y);

    if (start_order != 0) return start_order;

    return compare_buffer_positions(left->end_x, left->end_y, right->end_x, right->end_y);
}

void apply_merged_deletion_ranges(Multi_Cursor_Edit_Session *session, Deletion_Range *ranges, int range_count) {
    if (range_count <= 0) return;

    Buffer *buffer = session->buffer;

    if (range_count > 1) {
        qsort(ranges, (size_t)range_count, sizeof(Deletion_Range), compare_deletion_ranges);
    }

    int merged_count = 0;

    for (int i = 0; i < range_count; i++) {
        if (compare_buffer_positions(ranges[i].start_x, ranges[i].start_y, ranges[i].end_x, ranges[i].end_y) >= 0) {
            continue;
        }

        if (merged_count > 0 && compare_buffer_positions(ranges[i].start_x, ranges[i].start_y, ranges[merged_count - 1].end_x, ranges[merged_count - 1].end_y) <= 0) {
            if (compare_buffer_positions(ranges[i].end_x, ranges[i].end_y, ranges[merged_count - 1].end_x, ranges[merged_count - 1].end_y) > 0) {
                ranges[merged_count - 1].end_x = ranges[i].end_x;
                ranges[merged_count - 1].end_y = ranges[i].end_y;
            }
        } else {
            ranges[merged_count++] = ranges[i];
        }
    }

    for (int i = merged_count - 1; i >= 0; i--) {
        Deletion_Range range = ranges[i];
        String old_text      = get_range_text(buffer, range.start_x, range.start_y, range.end_x, range.end_y);

        record_multi_cursor_operation(session, range.start_x, range.start_y, old_text, (String) { 0 }, range.start_x, range.start_y);

        for (int cursor_index = 0; cursor_index < session->cursor_count; cursor_index++) {
            Cursor_State *cursor = &session->cursors[cursor_index].cursor;

            adjust_position_for_text_edit(&cursor->x, &cursor->y, range.start_x, range.start_y, range.end_x, range.end_y, range.start_x, range.start_y);
            cursor->has_selection        = false;
            cursor->has_preferred_column = false;
        }
    }
}

void delete_left_with_step(bool by_token) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    assert(view_state->cursor_y >= 0 && view_state->cursor_y < buffer->lines.count);

    Batch_Kind batch_kind = by_token ? BATCH_NONE : BATCH_DELETE_LEFT;

    if (!view_state_has_multiple_cursors(view_state)) {
        if (view_state->has_selection) {
            delete_selection(buffer, view_state);
            return;
        }

        String *line    = &buffer->lines.data[view_state->cursor_y];
        int effective_x = clamp_utf8_byte_index(*line, view_state->cursor_x);

        if (effective_x == 0) {
            if (view_state->cursor_y == 0) {
                view_state->cursor_x = 0;
                return;
            }

            int new_cursor_x = buffer->lines.data[view_state->cursor_y - 1].count;

            record_and_apply_edit(buffer, view_state, new_cursor_x, view_state->cursor_y - 1, string_from_cstring("\n"), (String) { 0 }, view_state->cursor_x, view_state->cursor_y, new_cursor_x, view_state->cursor_y - 1, BATCH_NONE, 0, 0, false);

            return;
        }

        int delete_index = by_token ? find_previous_token_index(*line, effective_x) : previous_utf8_character_index(*line, effective_x);
        String old_text  = string_clone(slice(*line, delete_index, effective_x - delete_index));

        record_and_apply_edit(buffer, view_state, delete_index, view_state->cursor_y, old_text, (String) { 0 }, effective_x, view_state->cursor_y, delete_index, view_state->cursor_y, batch_kind, delete_index, view_state->cursor_y, false);

        return;
    }

    Multi_Cursor_Edit_Session session = begin_multi_cursor_edit(buffer, view_state, batch_kind);
    Deletion_Range *ranges            = memory_allocate_uninitialized(temporary_allocator, (s64)session.cursor_count * (s64)sizeof(Deletion_Range));
    int range_count                   = 0;

    for (int i = 0; i < session.cursor_count; i++) {
        Cursor_State *cursor = &session.cursors[i].cursor;

        if (cursor->has_selection) {
            int start_x = 0;
            int start_y = 0;
            int end_x   = 0;
            int end_y   = 0;

            get_cursor_state_selection_range(buffer, cursor, &start_x, &start_y, &end_x, &end_y);
            ranges[range_count++] = (Deletion_Range) { start_x, start_y, end_x, end_y };
            continue;
        }

        String *line    = &buffer->lines.data[cursor->y];
        int effective_x = clamp_utf8_byte_index(*line, cursor->x);

        if (effective_x == 0) {
            if (cursor->y > 0) {
                int previous_end      = buffer->lines.data[cursor->y - 1].count;
                ranges[range_count++] = (Deletion_Range) { previous_end, cursor->y - 1, 0, cursor->y };
            } else {
                cursor->x = 0;
            }
        } else {
            int delete_index      = by_token ? find_previous_token_index(*line, effective_x) : previous_utf8_character_index(*line, effective_x);
            ranges[range_count++] = (Deletion_Range) { delete_index, cursor->y, effective_x, cursor->y };
        }
    }

    apply_merged_deletion_ranges(&session, ranges, range_count);
    finish_multi_cursor_edit(&session);
}

void delete_left(void) {
    delete_left_with_step(false);
}

void delete_token_left(void) {
    delete_left_with_step(true);
}

void delete_token_right(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    assert(view_state->cursor_y >= 0 && view_state->cursor_y < buffer->lines.count);

    if (!view_state_has_multiple_cursors(view_state)) {
        if (view_state->has_selection) {
            delete_selection(buffer, view_state);
            return;
        }

        String *line    = &buffer->lines.data[view_state->cursor_y];
        int effective_x = clamp_utf8_byte_index(*line, view_state->cursor_x);

        if (effective_x >= line->count) {
            if (view_state->cursor_y + 1 < buffer->lines.count) {
                record_and_apply_edit(buffer, view_state, effective_x, view_state->cursor_y, string_from_cstring("\n"), (String) { 0 }, view_state->cursor_x, view_state->cursor_y, effective_x, view_state->cursor_y, BATCH_NONE, 0, 0, false);
            }

            return;
        }

        int end_index   = find_next_token_index(*line, effective_x);
        String old_text = string_clone(slice(*line, effective_x, end_index - effective_x));

        record_and_apply_edit(buffer, view_state, effective_x, view_state->cursor_y, old_text, (String) { 0 }, effective_x, view_state->cursor_y, effective_x, view_state->cursor_y, BATCH_NONE, 0, 0, false);
        return;
    }

    Multi_Cursor_Edit_Session session = begin_multi_cursor_edit(buffer, view_state, BATCH_NONE);
    Deletion_Range *ranges            = memory_allocate_uninitialized(temporary_allocator, (s64)session.cursor_count * (s64)sizeof(Deletion_Range));
    int range_count                   = 0;

    for (int i = 0; i < session.cursor_count; i++) {
        Cursor_State *cursor = &session.cursors[i].cursor;

        if (cursor->has_selection) {
            int start_x = 0;
            int start_y = 0;
            int end_x   = 0;
            int end_y   = 0;

            get_cursor_state_selection_range(buffer, cursor, &start_x, &start_y, &end_x, &end_y);
            ranges[range_count++] = (Deletion_Range) { start_x, start_y, end_x, end_y };
            continue;
        }

        String *line    = &buffer->lines.data[cursor->y];
        int effective_x = clamp_utf8_byte_index(*line, cursor->x);

        if (effective_x >= line->count) {
            if (cursor->y + 1 < buffer->lines.count) {
                ranges[range_count++] = (Deletion_Range) { effective_x, cursor->y, 0, cursor->y + 1 };
            }
        } else {
            int end_index         = find_next_token_index(*line, effective_x);
            ranges[range_count++] = (Deletion_Range) { effective_x, cursor->y, end_index, cursor->y };
        }
    }

    apply_merged_deletion_ranges(&session, ranges, range_count);
    finish_multi_cursor_edit(&session);
}

void cursor_begin_or_keep_selection(Cursor_State *cursor, bool extend_selection) {
    if (extend_selection) {
        if (!cursor->has_selection) {
            cursor->has_selection      = true;
            cursor->selection_anchor_x = cursor->x;
            cursor->selection_anchor_y = cursor->y;
        }
    } else {
        cursor->has_selection = false;
    }
}

void cursor_collapse_empty_selection(Cursor_State *cursor) {
    if (cursor->has_selection &&
        cursor->x == cursor->selection_anchor_x &&
        cursor->y == cursor->selection_anchor_y) {
        cursor->has_selection = false;
    }
}

void begin_or_keep_selection(View_Buffer_State *view_state, bool extend_selection) {
    if (extend_selection) {
        if (!view_state->has_selection) {
            view_state->has_selection                = true;
            view_state->selection_anchor_x           = view_state->cursor_x;
            view_state->selection_anchor_y           = view_state->cursor_y;
            view_state->occurrence_match_whole_word  = false;
        }
    } else {
        view_state->has_selection               = false;
        view_state->occurrence_match_whole_word = false;
    }
}

void collapse_empty_selection(View_Buffer_State *view_state) {
    if (view_state->has_selection &&
        view_state->cursor_x == view_state->selection_anchor_x &&
        view_state->cursor_y == view_state->selection_anchor_y) {
        view_state->has_selection = false;
    }
}

int find_closest_extra_cursor_for_retraction(const View_Buffer_State *view_state, int removed_y, int retract_direction) {
    int best_index = -1;
    int best_y     = 0;

    for (int i = 0; i < view_state->extra_cursors.count; i++) {
        int candidate_y   = view_state->extra_cursors.data[i].y;
        bool in_direction = (retract_direction < 0) ? (candidate_y < removed_y) : (candidate_y > removed_y);

        if (!in_direction) continue;

        if (best_index == -1 || (retract_direction < 0 && candidate_y > best_y) || (retract_direction > 0 && candidate_y < best_y)) {
            best_index = i;
            best_y     = candidate_y;
        }
    }

    if (best_index == -1 && view_state->extra_cursors.count > 0) {
        best_index = view_state->extra_cursors.count - 1;
    }

    return best_index;
}

void add_cursor_vertical(int delta) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    buffer->batch_kind            = BATCH_NONE;
    view_state->manual_scroll     = false;

    assert(buffer->lines.count > 0);

    clamp_vertical_cursor_tracking(view_state);

    int before_x                    = view_state->cursor_x;
    int before_y                    = view_state->cursor_y;
    Array_Cursor_State extra_before = clone_cursor_state_array(&view_state->extra_cursors);
    int vertical_direction_before   = view_state->vertical_cursor_direction;
    int vertical_steps_before       = view_state->vertical_cursor_steps;

    if (view_state->vertical_cursor_direction != 0 && view_state->vertical_cursor_direction == -delta && view_state->vertical_cursor_steps > 0 && view_state->extra_cursors.count > 0) {
        int replacement_index    = find_closest_extra_cursor_for_retraction(view_state, view_state->cursor_y, delta);
        Cursor_State replacement = view_state->extra_cursors.data[replacement_index];

        array_cursor_state_remove(&view_state->extra_cursors, replacement_index);
        set_primary_cursor_state(view_state, replacement);

        view_state->vertical_cursor_steps -= 1;

        clamp_vertical_cursor_tracking(view_state);
        normalize_and_merge_cursors(buffer, view_state);

        record_cursor_state_operation(buffer, view_state, before_x, before_y, extra_before, vertical_direction_before, vertical_steps_before);

        return;
    }

    int tab_width = get_buffer_tab_width(buffer);

    if (!view_state->has_preferred_column) {
        view_state->preferred_column     = line_byte_to_render_column_with_tab_width(buffer->lines.data[view_state->cursor_y], view_state->cursor_x, tab_width);
        view_state->has_preferred_column = true;
    }

    int desired_column = view_state->preferred_column;
    int target_y       = view_state->cursor_y + delta;

    while (target_y >= 0 && target_y < buffer->lines.count && view_state_has_cursor_on_line(view_state, target_y)) {
        target_y += delta;
    }

    if (target_y < 0 || target_y >= buffer->lines.count) {
        array_cursor_state_free(&extra_before);
        return;
    }

    int target_x                  = line_render_column_to_byte_with_tab_width(buffer->lines.data[target_y], desired_column, tab_width);
    Cursor_State previous_primary = get_primary_cursor_state(view_state);

    array_cursor_state_add(&view_state->extra_cursors, previous_primary);

    set_primary_cursor_state(view_state, (Cursor_State) {
        .x                    = target_x,
        .y                    = target_y,
        .has_selection        = false,
        .preferred_column     = desired_column,
        .has_preferred_column = true,
    });

    normalize_and_merge_cursors(buffer, view_state);

    if (view_state->vertical_cursor_direction == delta) {
        view_state->vertical_cursor_steps += 1;
    } else {
        view_state->vertical_cursor_direction = delta;
        view_state->vertical_cursor_steps     = 1;
    }

    clamp_vertical_cursor_tracking(view_state);

    record_cursor_state_operation(buffer, view_state, before_x, before_y, extra_before, vertical_direction_before, vertical_steps_before);
}

void add_cursor_above(void) {
    add_cursor_vertical(-1);
}

void add_cursor_below(void) {
    add_cursor_vertical(1);
}

bool toggle_or_add_cursor_at(Buffer *buffer, View_Buffer_State *view_state, int target_x, int target_y) {
    assert(buffer->lines.count > 0);

    int clamped_y             = MIN(MAX(0, target_y), buffer->lines.count - 1);
    int clamped_x             = MIN(MAX(0, target_x), buffer->lines.data[clamped_y].count);
    buffer->batch_kind        = BATCH_NONE;
    view_state->manual_scroll = false;

    reset_cursor_preferred_columns(view_state);

    int before_x                    = view_state->cursor_x;
    int before_y                    = view_state->cursor_y;
    Array_Cursor_State extra_before = clone_cursor_state_array(&view_state->extra_cursors);
    int vertical_direction_before   = view_state->vertical_cursor_direction;
    int vertical_steps_before       = view_state->vertical_cursor_steps;

    if (!view_state->has_selection && view_state->cursor_x == clamped_x && view_state->cursor_y == clamped_y) {
        if (view_state->extra_cursors.count > 0) {
            Cursor_State replacement = view_state->extra_cursors.data[view_state->extra_cursors.count - 1];

            view_state->extra_cursors.count -= 1;

            set_primary_cursor_state(view_state, replacement);
            reset_vertical_cursor_tracking(view_state);
            normalize_and_merge_cursors(buffer, view_state);
            record_cursor_state_operation(buffer, view_state, before_x, before_y, extra_before, vertical_direction_before, vertical_steps_before);
        } else {
            array_cursor_state_free(&extra_before);
        }

        return false;
    }

    for (int i = 0; i < view_state->extra_cursors.count; i++) {
        Cursor_State *extra = &view_state->extra_cursors.data[i];

        if (!extra->has_selection && extra->x == clamped_x && extra->y == clamped_y) {
            array_cursor_state_remove(&view_state->extra_cursors, i);
            reset_vertical_cursor_tracking(view_state);
            record_cursor_state_operation(buffer, view_state, before_x, before_y, extra_before, vertical_direction_before, vertical_steps_before);

            return false;
        }
    }

    Cursor_State previous_primary = get_primary_cursor_state(view_state);

    array_cursor_state_add(&view_state->extra_cursors, previous_primary);

    set_primary_cursor_state(view_state, (Cursor_State) {
        .x = clamped_x,
        .y = clamped_y,
    });

    reset_vertical_cursor_tracking(view_state);
    normalize_and_merge_cursors(buffer, view_state);
    record_cursor_state_operation(buffer, view_state, before_x, before_y, extra_before, vertical_direction_before, vertical_steps_before);

    return true;
}

typedef enum {
    SELECTION_COLLAPSE_NONE,
    SELECTION_COLLAPSE_START,
    SELECTION_COLLAPSE_END,
} Selection_Collapse_Mode;

typedef void (*Cursor_Move_Step_Procedure)(const Buffer *buffer, Cursor_State *cursor, int argument);

void apply_cursor_movement(bool extend_selection, bool preserve_preferred_column, Selection_Collapse_Mode collapse_mode, int argument, Cursor_Move_Step_Procedure step_procedure) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    buffer->batch_kind            = BATCH_NONE;

    if (!preserve_preferred_column) {
        reset_cursor_preferred_columns(view_state);
    }

    assert(buffer->lines.count > 0);

    Indexed_Cursor single_cursor = {
        .cursor     = get_primary_cursor_state(view_state),
        .is_primary = true,
    };

    Indexed_Cursor *cursors = &single_cursor;
    int cursor_count        = 1 + view_state->extra_cursors.count;

    if (cursor_count > 1) {
        cursors    = memory_allocate_uninitialized(temporary_allocator, sizeof(Indexed_Cursor) * (s64)cursor_count);
        cursors[0] = single_cursor;

        for (int i = 0; i < view_state->extra_cursors.count; i++) {
            cursors[i + 1] = (Indexed_Cursor) {
                .cursor     = view_state->extra_cursors.data[i],
                .is_primary = false,
            };
        }
    }

    for (int i = 0; i < cursor_count; i++) {
        Cursor_State *cursor = &cursors[i].cursor;

        if (!extend_selection && collapse_mode != SELECTION_COLLAPSE_NONE && cursor_has_non_empty_selection(*cursor)) {
            int start_x = 0;
            int start_y = 0;
            int end_x   = 0;
            int end_y   = 0;

            get_cursor_state_selection_range(buffer, cursor, &start_x, &start_y, &end_x, &end_y);

            if (collapse_mode == SELECTION_COLLAPSE_START) {
                cursor->x = start_x;
                cursor->y = start_y;
            } else {
                cursor->x = end_x;
                cursor->y = end_y;
            }

            cursor->has_selection = false;

            continue;
        }

        cursor_begin_or_keep_selection(cursor, extend_selection);
        step_procedure(buffer, cursor, argument);
        cursor_collapse_empty_selection(cursor);
    }

    if (cursor_count == 1) {
        set_primary_cursor_state(view_state, cursors[0].cursor);
    } else {
        write_back_sorted_merged_cursors(buffer, view_state, cursors, cursor_count);
    }

    clamp_vertical_cursor_tracking(view_state);
}

int get_gutter_width_for_width(const Buffer *buffer, int view_width);
int get_line_visual_rows_with_tab_width(String line, int text_width, int tab_width);
void get_view_bounds(int view_index, int *output_start_x, int *output_width);

void cursor_step_vertical(const Buffer *buffer, Cursor_State *cursor, int delta) {
    int tab_width = get_buffer_tab_width(buffer);

    if (settings.line_wrap && (delta == 1 || delta == -1) && views.count > 0) {
        int view_start_x = 0;
        int view_width   = window_width;

        get_view_bounds(current_view, &view_start_x, &view_width);

        int gutter_width = get_gutter_width_for_width(buffer, view_width);
        int text_width   = MAX(1, view_width - gutter_width);
        String line      = buffer->lines.data[cursor->y];
        int render_column = line_byte_to_render_column_with_tab_width(line, cursor->x, tab_width);

        if (!cursor->has_preferred_column) {
            cursor->preferred_column     = render_column;
            cursor->has_preferred_column = true;
        }

        int wrap_row      = render_column / text_width;
        int total_rows    = get_line_visual_rows_with_tab_width(line, text_width, tab_width);
        int target_column = cursor->preferred_column % text_width;
        int next_wrap     = wrap_row + delta;

        if (next_wrap >= 0 && next_wrap < total_rows) {
            cursor->x = line_render_column_to_byte_with_tab_width(line, next_wrap * text_width + target_column, tab_width);
            return;
        }

        int target_y = cursor->y + delta;

        if (target_y < 0) {
            cursor->y = 0;
            cursor->x = 0;
            return;
        }

        if (target_y >= buffer->lines.count) {
            cursor->y = buffer->lines.count - 1;
            cursor->x = buffer->lines.data[cursor->y].count;
            return;
        }

        String target_line       = buffer->lines.data[target_y];
        int target_total_rows    = get_line_visual_rows_with_tab_width(target_line, text_width, tab_width);
        int landing_wrap_row     = (delta > 0) ? 0 : (target_total_rows - 1);

        cursor->y = target_y;
        cursor->x = line_render_column_to_byte_with_tab_width(target_line, landing_wrap_row * text_width + target_column, tab_width);
        return;
    }

    if (!cursor->has_preferred_column) {
        cursor->preferred_column     = line_byte_to_render_column_with_tab_width(buffer->lines.data[cursor->y], cursor->x, tab_width);
        cursor->has_preferred_column = true;
    }

    int maximum_y = MAX(0, buffer->lines.count - 1);
    int target_y  = cursor->y + delta;

    cursor->y = MIN(maximum_y, MAX(0, target_y));
    cursor->x = line_render_column_to_byte_with_tab_width(buffer->lines.data[cursor->y], cursor->preferred_column, tab_width);
}

void cursor_step_left(const Buffer *buffer, Cursor_State *cursor, int unused_argument) {
    UNUSED(unused_argument);

    if (cursor->x > 0) {
        cursor->x = previous_utf8_character_index(buffer->lines.data[cursor->y], cursor->x);
    } else if (cursor->y > 0) {
        cursor->y -= 1;
        cursor->x  = buffer->lines.data[cursor->y].count;
    }
}

void cursor_step_right(const Buffer *buffer, Cursor_State *cursor, int unused_argument) {
    UNUSED(unused_argument);

    String *line = &buffer->lines.data[cursor->y];

    if (cursor->x < line->count) {
        cursor->x = next_utf8_character_index(*line, cursor->x);
    } else if (cursor->y + 1 < buffer->lines.count) {
        cursor->y += 1;
        cursor->x  = 0;
    }
}

void cursor_step_token_left(const Buffer *buffer, Cursor_State *cursor, int unused_argument) {
    UNUSED(unused_argument);

    String line  = buffer->lines.data[cursor->y];
    int cursor_x = MIN(MAX(0, cursor->x), line.count);

    if (cursor_x > 0) {
        cursor->x = find_previous_token_index(line, cursor_x);
    } else if (cursor->y > 0) {
        cursor->y -= 1;
        cursor->x  = buffer->lines.data[cursor->y].count;
    }
}

void cursor_step_token_right(const Buffer *buffer, Cursor_State *cursor, int unused_argument) {
    UNUSED(unused_argument);

    String line  = buffer->lines.data[cursor->y];
    int cursor_x = MIN(MAX(0, cursor->x), line.count);

    if (cursor_x < line.count) {
        cursor->x = find_next_token_index(line, cursor_x);
    } else if (cursor->y + 1 < buffer->lines.count) {
        cursor->y += 1;
        cursor->x  = 0;
    }
}

void cursor_step_start_of_line(const Buffer *buffer, Cursor_State *cursor, int unused_argument) {
    UNUSED(unused_argument);

    String line              = buffer->lines.data[cursor->y];
    int first_non_whitespace = count_line_indentation_before_column(line, line.count);

    if (cursor->x == first_non_whitespace) {
        cursor->x = 0;
    } else {
        cursor->x = first_non_whitespace;
    }
}

void cursor_step_end_of_line(const Buffer *buffer, Cursor_State *cursor, int unused_argument) {
    UNUSED(unused_argument);
    cursor->x = buffer->lines.data[cursor->y].count;
}

void cursor_step_start_of_file(const Buffer *buffer, Cursor_State *cursor, int unused_argument) {
    UNUSED(buffer);
    UNUSED(unused_argument);

    cursor->y = 0;
    cursor->x = 0;
}

void cursor_step_end_of_file(const Buffer *buffer, Cursor_State *cursor, int unused_argument) {
    UNUSED(unused_argument);

    cursor->y = buffer->lines.count - 1;
    cursor->x = buffer->lines.data[cursor->y].count;
}

void move_cursor_vertical_with_selection(int delta, bool extend_selection) {
    apply_cursor_movement(extend_selection, true, SELECTION_COLLAPSE_NONE, delta, cursor_step_vertical);
}

void move_cursor_vertical(int delta) {
    move_cursor_vertical_with_selection(delta, false);
}

void move_cursor_up(void) {
    move_cursor_vertical(-1);
}

void move_cursor_down(void) {
    move_cursor_vertical(1);
}

void select_up(void) {
    move_cursor_vertical_with_selection(-1, true);
}

void select_down(void) {
    move_cursor_vertical_with_selection(1, true);
}

void move_cursor_left_with_selection(bool extend_selection) {
    apply_cursor_movement(extend_selection, false, SELECTION_COLLAPSE_START, 0, cursor_step_left);
}

void move_cursor_left(void) {
    move_cursor_left_with_selection(false);
}

void select_left(void) {
    move_cursor_left_with_selection(true);
}

void move_cursor_right_with_selection(bool extend_selection) {
    apply_cursor_movement(extend_selection, false, SELECTION_COLLAPSE_END, 0, cursor_step_right);
}

void move_cursor_right(void) {
    move_cursor_right_with_selection(false);
}

void select_right(void) {
    move_cursor_right_with_selection(true);
}

void move_cursor_token_left_with_selection(bool extend_selection) {
    apply_cursor_movement(extend_selection, false, SELECTION_COLLAPSE_NONE, 0, cursor_step_token_left);
}

void move_cursor_token_left(void) {
    move_cursor_token_left_with_selection(false);
}

void select_token_left(void) {
    move_cursor_token_left_with_selection(true);
}

void move_cursor_token_right_with_selection(bool extend_selection) {
    apply_cursor_movement(extend_selection, false, SELECTION_COLLAPSE_NONE, 0, cursor_step_token_right);
}

void move_cursor_token_right(void) {
    move_cursor_token_right_with_selection(false);
}

void select_token_right(void) {
    move_cursor_token_right_with_selection(true);
}

void move_cursor_to_start_of_line_with_selection(bool extend_selection) {
    apply_cursor_movement(extend_selection, false, SELECTION_COLLAPSE_NONE, 0, cursor_step_start_of_line);
}

void move_cursor_to_start_of_line(void) {
    move_cursor_to_start_of_line_with_selection(false);
}

void select_to_start_of_line(void) {
    move_cursor_to_start_of_line_with_selection(true);
}

void move_cursor_to_end_of_line_with_selection(bool extend_selection) {
    apply_cursor_movement(extend_selection, false, SELECTION_COLLAPSE_NONE, 0, cursor_step_end_of_line);
}

void move_cursor_to_end_of_line(void) {
    move_cursor_to_end_of_line_with_selection(false);
}

void select_to_end_of_line(void) {
    move_cursor_to_end_of_line_with_selection(true);
}

void move_cursor_to_start_of_file_with_selection(bool extend_selection) {
    apply_cursor_movement(extend_selection, false, SELECTION_COLLAPSE_NONE, 0, cursor_step_start_of_file);
}

void move_cursor_to_start_of_file(void) {
    move_cursor_to_start_of_file_with_selection(false);
}

void select_to_start_of_file(void) {
    move_cursor_to_start_of_file_with_selection(true);
}

void move_cursor_to_end_of_file_with_selection(bool extend_selection) {
    apply_cursor_movement(extend_selection, false, SELECTION_COLLAPSE_NONE, 0, cursor_step_end_of_file);
}

void move_cursor_to_end_of_file(void) {
    move_cursor_to_end_of_file_with_selection(false);
}

void select_to_end_of_file(void) {
    move_cursor_to_end_of_file_with_selection(true);
}

void delete_right(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    assert(view_state->cursor_y >= 0 && view_state->cursor_y < buffer->lines.count);

    if (!view_state_has_multiple_cursors(view_state)) {
        if (view_state->has_selection) {
            delete_selection(buffer, view_state);
            return;
        }

        String *line    = &buffer->lines.data[view_state->cursor_y];
        int effective_x = MIN(view_state->cursor_x, line->count);

        if (effective_x < line->count) {
            int next_index       = next_utf8_character_index(*line, effective_x);
            String old_character = string_clone(slice(*line, effective_x, next_index - effective_x));

            record_and_apply_edit(buffer, view_state, effective_x, view_state->cursor_y, old_character, string_new(), effective_x, view_state->cursor_y, effective_x, view_state->cursor_y, BATCH_DELETE_RIGHT, effective_x, view_state->cursor_y, false);

            return;
        }

        if (view_state->cursor_y + 1 < buffer->lines.count) {
            record_and_apply_edit(buffer, view_state, effective_x, view_state->cursor_y, string_from_cstring("\n"), string_new(), view_state->cursor_x, view_state->cursor_y, effective_x, view_state->cursor_y, BATCH_NONE, 0, 0, false);
        }

        return;
    }

    Multi_Cursor_Edit_Session session = begin_multi_cursor_edit(buffer, view_state, BATCH_DELETE_RIGHT);

    for (int i = session.cursor_count - 1; i >= 0; i--) {
        Cursor_State *cursor = &session.cursors[i].cursor;

        if (cursor->has_selection) {
            cursor_delete_selection_in_session(&session, i);
            continue;
        }

        String *line    = &buffer->lines.data[cursor->y];
        int effective_x = MIN(cursor->x, line->count);

        if (effective_x < line->count) {
            int next_index       = next_utf8_character_index(*line, effective_x);
            String old_character = string_clone(slice(*line, effective_x, next_index - effective_x));

            apply_multi_cursor_step(&session, i, effective_x, cursor->y, old_character, string_new(), effective_x, cursor->y);
        } else if (cursor->y + 1 < buffer->lines.count) {
            apply_multi_cursor_step(&session, i, effective_x, cursor->y, string_from_cstring("\n"), string_new(), effective_x, cursor->y);
        }
    }

    finish_multi_cursor_edit(&session);
}

int get_page_step(void) {
    return MAX(1, (get_view_content_height() * 9) / 10);
}

void move_cursor_one_page_up(void) {
    move_cursor_vertical(-get_page_step());
}

void move_cursor_one_page_down(void) {
    move_cursor_vertical(get_page_step());
}

void select_page_up(void) {
    move_cursor_vertical_with_selection(-get_page_step(), true);
}

void select_page_down(void) {
    move_cursor_vertical_with_selection(get_page_step(), true);
}

String build_tab_spaces_at_column(String line, int byte_index, int tab_width) {
    int render_column = line_byte_to_render_column_with_tab_width(line, byte_index, tab_width);
    int space_count   = tab_width - (render_column % tab_width);
    String spaces     = string_new_with_capacity(space_count);

    for (int i = 0; i < space_count; i++) {
        string_append_byte(&spaces, ' ');
    }

    return spaces;
}

void insert_tab_spaces(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    assert(view_state->cursor_y >= 0 && view_state->cursor_y < buffer->lines.count);

    int tab_width = get_buffer_tab_width(buffer);

    if (!view_state_has_multiple_cursors(view_state)) {
        bool replaced_selection = view_state->has_selection;

        if (replaced_selection) {
            delete_selection(buffer, view_state);
        }

        String *line  = &buffer->lines.data[view_state->cursor_y];
        int insert_at = MIN(view_state->cursor_x, line->count);
        String spaces = build_tab_spaces_at_column(*line, insert_at, tab_width);

        record_and_apply_edit(buffer, view_state, insert_at, view_state->cursor_y, string_new(), spaces, view_state->cursor_x, view_state->cursor_y, insert_at + spaces.count, view_state->cursor_y, BATCH_NONE, insert_at + spaces.count, view_state->cursor_y, replaced_selection);
        return;
    }

    Multi_Cursor_Edit_Session session = begin_multi_cursor_edit(buffer, view_state, BATCH_NONE);

    for (int i = session.cursor_count - 1; i >= 0; i--) {
        Cursor_State *cursor = &session.cursors[i].cursor;
        String old_text      = string_new();
        int start_x          = MIN(cursor->x, buffer->lines.data[cursor->y].count);
        int start_y          = cursor->y;

        if (cursor->has_selection) {
            int end_x = 0;
            int end_y = 0;

            get_cursor_state_selection_range(buffer, cursor, &start_x, &start_y, &end_x, &end_y);
            string_free(&old_text);

            old_text = get_range_text(buffer, start_x, start_y, end_x, end_y);
        }

        String spaces = build_tab_spaces_at_column(buffer->lines.data[start_y], start_x, tab_width);

        apply_multi_cursor_step(&session, i, start_x, start_y, old_text, spaces, start_x + spaces.count, start_y);
    }

    finish_multi_cursor_edit(&session);
}

void insert_character(char character) {
    if (character == '\n' || character == '\r') {
        insert_new_line();
        return;
    }

    if ((u8)character < 32 && character != '\t') {
        return;
    }

    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    assert(view_state->cursor_y >= 0 && view_state->cursor_y < buffer->lines.count);

    if (character == '\t' && get_buffer_insert_spaces(buffer)) {
        insert_tab_spaces();
        return;
    }

    Batch_Kind kind = is_ascii_space(character) ? BATCH_INSERT_SPACE : BATCH_INSERT_WORD;

    if (!view_state_has_multiple_cursors(view_state)) {
        bool replaced_selection = view_state->has_selection;

        if (replaced_selection) {
            delete_selection(buffer, view_state);
        }

        String *line         = &buffer->lines.data[view_state->cursor_y];
        int insert_at        = MIN(view_state->cursor_x, line->count);
        String new_character = string_new_with_capacity(1);

        string_append_byte(&new_character, (u8)character);

        record_and_apply_edit(buffer, view_state, insert_at, view_state->cursor_y, string_new(), new_character, view_state->cursor_x, view_state->cursor_y, insert_at + 1, view_state->cursor_y, kind, insert_at + 1, view_state->cursor_y, replaced_selection);
        return;
    }

    Multi_Cursor_Edit_Session session = begin_multi_cursor_edit(buffer, view_state, kind);

    for (int i = session.cursor_count - 1; i >= 0; i--) {
        Cursor_State *cursor = &session.cursors[i].cursor;
        String old_text      = string_new();
        int start_x          = MIN(cursor->x, buffer->lines.data[cursor->y].count);
        int start_y          = cursor->y;

        if (cursor->has_selection) {
            int end_x = 0;
            int end_y = 0;

            get_cursor_state_selection_range(buffer, cursor, &start_x, &start_y, &end_x, &end_y);
            string_free(&old_text);

            old_text = get_range_text(buffer, start_x, start_y, end_x, end_y);
        }

        String new_character = string_new_with_capacity(1);

        string_append_byte(&new_character, (u8)character);
        apply_multi_cursor_step(&session, i, start_x, start_y, old_text, new_character, start_x + 1, start_y);
    }

    finish_multi_cursor_edit(&session);
}

void insert_utf8_text(String text) {
    if (text.count <= 0) return;

    if (text.count == 1) {
        insert_character((char)text.data[0]);
        return;
    }

    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    assert(view_state->cursor_y >= 0 && view_state->cursor_y < buffer->lines.count);

    Batch_Kind kind = BATCH_INSERT_WORD;

    if (!view_state_has_multiple_cursors(view_state)) {
        bool replaced_selection = view_state->has_selection;

        if (replaced_selection) {
            delete_selection(buffer, view_state);
        }

        String *line    = &buffer->lines.data[view_state->cursor_y];
        int insert_at   = MIN(view_state->cursor_x, line->count);
        String new_text = string_clone(text);

        record_and_apply_edit(buffer, view_state, insert_at, view_state->cursor_y, string_new(), new_text, view_state->cursor_x, view_state->cursor_y, insert_at + text.count, view_state->cursor_y, kind, insert_at + text.count, view_state->cursor_y, replaced_selection);

        return;
    }

    Multi_Cursor_Edit_Session session = begin_multi_cursor_edit(buffer, view_state, kind);

    for (int i = session.cursor_count - 1; i >= 0; i--) {
        Cursor_State *cursor = &session.cursors[i].cursor;
        String old_text      = string_new();
        int start_x          = MIN(cursor->x, buffer->lines.data[cursor->y].count);
        int start_y          = cursor->y;

        if (cursor->has_selection) {
            int end_x = 0;
            int end_y = 0;

            get_cursor_state_selection_range(buffer, cursor, &start_x, &start_y, &end_x, &end_y);
            string_free(&old_text);

            old_text = get_range_text(buffer, start_x, start_y, end_x, end_y);
        }

        String new_text = string_clone(text);

        apply_multi_cursor_step(&session, i, start_x, start_y, old_text, new_text, start_x + text.count, start_y);
    }

    finish_multi_cursor_edit(&session);
}

void get_indented_line_range(const Buffer *buffer, const View_Buffer_State *view_state, int *output_first_line, int *output_last_line) {
    if (view_state->has_selection) {
        int start_x = 0;
        int start_y = 0;
        int end_x   = 0;
        int end_y   = 0;

        get_selection_range(buffer, view_state, &start_x, &start_y, &end_x, &end_y);

        *output_first_line = start_y;
        *output_last_line  = (end_y > start_y && end_x == 0) ? (end_y - 1) : end_y;

        return;
    }

    *output_first_line = view_state->cursor_y;
    *output_last_line  = view_state->cursor_y;
}

int count_unindent_bytes(String line, int tab_width) {
    if (line.count == 0) {
        return 0;
    }

    if (line.data[0] == '\t') {
        return 1;
    }

    int space_count = 0;

    while (space_count < line.count && space_count < tab_width && line.data[space_count] == ' ') {
        space_count++;
    }

    if (space_count > 0 && space_count < tab_width && space_count < line.count && line.data[space_count] == '\t') {
        return space_count + 1;
    }

    return space_count;
}

void apply_line_indentation_edit(Buffer *buffer, View_Buffer_State *view_state, int first_line, String old_text, String new_text, int cursor_delta_x, int anchor_delta_x) {
    int old_cursor_x   = view_state->cursor_x;
    int old_cursor_y   = view_state->cursor_y;
    int old_anchor_x   = view_state->selection_anchor_x;
    int old_anchor_y   = view_state->selection_anchor_y;
    bool had_selection = view_state->has_selection;
    int new_cursor_x   = MAX(0, old_cursor_x + cursor_delta_x);
    int new_anchor_x   = MAX(0, old_anchor_x + anchor_delta_x);

    record_and_apply_edit(buffer, view_state, 0, first_line, old_text, new_text, old_cursor_x, old_cursor_y, new_cursor_x, old_cursor_y, BATCH_NONE, new_cursor_x, old_cursor_y, false);

    if (had_selection) {
        view_state->has_selection      = true;
        view_state->selection_anchor_x = new_anchor_x;
        view_state->selection_anchor_y = old_anchor_y;

        collapse_empty_selection(view_state);
    }
}

void shift_cursors_x_on_line(Indexed_Cursor *cursors, int cursor_count, int line_index, int delta_x) {
    for (int i = 0; i < cursor_count; i++) {
        Cursor_State *cursor = &cursors[i].cursor;

        if (cursor->y == line_index) {
            cursor->x = MAX(0, cursor->x + delta_x);
        }

        if (cursor->has_selection && cursor->selection_anchor_y == line_index) {
            cursor->selection_anchor_x = MAX(0, cursor->selection_anchor_x + delta_x);
        }

        cursor_collapse_empty_selection(cursor);
    }
}

void indent_selected_lines(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    assert(view_state->cursor_y >= 0 && view_state->cursor_y < buffer->lines.count);

    bool use_spaces        = get_buffer_insert_spaces(buffer);
    int indent_unit_length = use_spaces ? get_buffer_tab_width(buffer) : 1;
    char indent_byte       = use_spaces ? ' ' : '\t';

    if (!view_state_has_multiple_cursors(view_state)) {
        int first_line = 0;
        int last_line  = 0;

        get_indented_line_range(buffer, view_state, &first_line, &last_line);
        assert(first_line >= 0 && last_line < buffer->lines.count && first_line <= last_line);

        int end_x           = buffer->lines.data[last_line].count;
        String old_text     = get_range_text(buffer, 0, first_line, end_x, last_line);
        String new_text     = string_new_with_capacity(old_text.count + (last_line - first_line + 1) * indent_unit_length);
        bool any_changed    = false;
        int added_on_cursor = 0;
        int added_on_anchor = 0;

        for (int line_index = first_line; line_index <= last_line; line_index++) {
            if (line_index > first_line) {
                string_append_byte(&new_text, '\n');
            }

            String line        = buffer->lines.data[line_index];
            bool should_indent = (first_line == last_line) || (line.count > 0);

            if (should_indent) {
                for (int i = 0; i < indent_unit_length; i++) {
                    string_append_byte(&new_text, (u8)indent_byte);
                }

                any_changed = true;

                if (line_index == view_state->cursor_y) {
                    added_on_cursor = indent_unit_length;
                }

                if (view_state->has_selection && line_index == view_state->selection_anchor_y) {
                    added_on_anchor = indent_unit_length;
                }
            }

            string_append(&new_text, line);
        }

        if (!any_changed) {
            string_free(&old_text);
            string_free(&new_text);
            return;
        }

        apply_line_indentation_edit(buffer, view_state, first_line, old_text, new_text, added_on_cursor, added_on_anchor);
        return;
    }

    Multi_Cursor_Edit_Session session = begin_multi_cursor_edit(buffer, view_state, BATCH_NONE);
    int target_line_count             = 0;
    int *target_lines                 = collect_unique_cursor_lines(buffer, session.cursors, session.cursor_count, true, &target_line_count);

    for (int k = target_line_count - 1; k >= 0; k--) {
        int line_index = target_lines[k];

        if (line_index < 0 || line_index >= buffer->lines.count) continue;

        String line          = buffer->lines.data[line_index];
        bool has_single_line = false;

        for (int i = 0; i < session.cursor_count; i++) {
            int first_line = 0;
            int last_line  = 0;

            get_cursor_state_spanned_line_range(buffer, &session.cursors[i].cursor, &first_line, &last_line);

            if (first_line == line_index && last_line == line_index) {
                has_single_line = true;
                break;
            }
        }

        if (line.count == 0 && !has_single_line) continue;

        String indent_text = string_new_with_capacity(indent_unit_length);

        for (int i = 0; i < indent_unit_length; i++) {
            string_append_byte(&indent_text, (u8)indent_byte);
        }

        shift_cursors_x_on_line(session.cursors, session.cursor_count, line_index, indent_unit_length);
        record_multi_cursor_operation(&session, 0, line_index, string_new(), indent_text, view_state->cursor_x, view_state->cursor_y);
    }

    finish_multi_cursor_edit(&session);
}

void indent_or_insert_tab(void) {
    View_Buffer_State *view_state = get_current_view_state();
    bool any_selection            = view_state->has_selection;

    for (int i = 0; !any_selection && i < view_state->extra_cursors.count; i++) {
        if (view_state->extra_cursors.data[i].has_selection) {
            any_selection = true;
        }
    }

    if (any_selection) {
        indent_selected_lines();
        return;
    }

    insert_character('\t');
}

void unindent_lines(void) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    assert(view_state->cursor_y >= 0 && view_state->cursor_y < buffer->lines.count);

    int tab_width = get_buffer_tab_width(buffer);
    if (!view_state_has_multiple_cursors(view_state)) {
        int first_line = 0;
        int last_line  = 0;

        get_indented_line_range(buffer, view_state, &first_line, &last_line);
        assert(first_line >= 0 && last_line < buffer->lines.count && first_line <= last_line);

        int end_x             = buffer->lines.data[last_line].count;
        String old_text       = get_range_text(buffer, 0, first_line, end_x, last_line);
        String new_text       = string_new_with_capacity(old_text.count);
        bool any_changed      = false;
        int removed_on_cursor = 0;
        int removed_on_anchor = 0;

        for (int line_index = first_line; line_index <= last_line; line_index++) {
            if (line_index > first_line) {
                string_append_byte(&new_text, '\n');
            }

            String line       = buffer->lines.data[line_index];
            int removed_count = count_unindent_bytes(line, tab_width);

            if (removed_count > 0) {
                any_changed = true;

                if (line_index == view_state->cursor_y) {
                    removed_on_cursor = removed_count;
                }

                if (view_state->has_selection && line_index == view_state->selection_anchor_y) {
                    removed_on_anchor = removed_count;
                }
            }

            string_append(&new_text, slice(line, removed_count, line.count - removed_count));
        }

        if (!any_changed) {
            string_free(&old_text);
            string_free(&new_text);
            return;
        }

        apply_line_indentation_edit(buffer, view_state, first_line, old_text, new_text, -removed_on_cursor, -removed_on_anchor);
        return;
    }

    Multi_Cursor_Edit_Session session = begin_multi_cursor_edit(buffer, view_state, BATCH_NONE);
    int target_line_count             = 0;
    int *target_lines                 = collect_unique_cursor_lines(buffer, session.cursors, session.cursor_count, true, &target_line_count);

    for (int k = target_line_count - 1; k >= 0; k--) {
        int line_index = target_lines[k];

        if (line_index < 0 || line_index >= buffer->lines.count) continue;

        String line       = buffer->lines.data[line_index];
        int removed_count = count_unindent_bytes(line, tab_width);

        if (removed_count <= 0) continue;

        String old_text = string_clone(slice(line, 0, removed_count));

        shift_cursors_x_on_line(session.cursors, session.cursor_count, line_index, -removed_count);
        record_multi_cursor_operation(&session, 0, line_index, old_text, string_new(), view_state->cursor_x, view_state->cursor_y);
    }

    finish_multi_cursor_edit(&session);
}

bool get_buffer_comment_delimiters(Buffer *buffer, const char **output_single_line, const char **output_multiline_start, const char **output_multiline_end);

int line_first_non_whitespace_byte(String line) {
    int byte_index = 0;

    while (byte_index < line.count && (line.data[byte_index] == ' ' || line.data[byte_index] == '\t')) {
        byte_index += 1;
    }

    return byte_index;
}

int line_last_non_whitespace_end_byte(String line) {
    int end_byte = line.count;

    while (end_byte > 0 && (line.data[end_byte - 1] == ' ' || line.data[end_byte - 1] == '\t')) {
        end_byte -= 1;
    }

    return end_byte;
}

bool string_matches_cstring_at(String text, int offset, const char *pattern, int pattern_length) {
    if (offset < 0 || pattern_length <= 0 || offset + pattern_length > text.count) {
        return false;
    }

    return memcmp(text.data + offset, pattern, (size_t)pattern_length) == 0;
}

int line_leading_whitespace_column(String line, int byte_limit, int tab_width) {
    int effective_tab_width = MAX(1, tab_width);
    int limit               = MIN(byte_limit, line.count);
    int column              = 0;

    for (int i = 0; i < limit; i++) {
        if (line.data[i] == '\t') {
            column += effective_tab_width - (column % effective_tab_width);
        } else if (line.data[i] == ' ') {
            column += 1;
        } else {
            break;
        }
    }

    return column;
}

int line_leading_whitespace_byte_for_column(String line, int target_column, int tab_width) {
    int effective_tab_width  = MAX(1, tab_width);
    int first_non_whitespace = line_first_non_whitespace_byte(line);
    int byte_index           = 0;
    int column               = 0;

    while (byte_index < first_non_whitespace) {
        if (line.data[byte_index] == ' ') {
            if (column + 1 > target_column) break;

            column     += 1;
            byte_index += 1;
        } else if (line.data[byte_index] == '\t') {
            int next_column = column + (effective_tab_width - (column % effective_tab_width));

            if (next_column > target_column) break;

            column      = next_column;
            byte_index += 1;
        } else {
            break;
        }
    }

    return byte_index;
}

int shift_coordinate_for_line_edit(int coordinate, int edit_x, int removed_length, int inserted_length, bool move_at_boundary) {
    if (removed_length > 0) {
        if (coordinate <= edit_x) return coordinate;
        if (coordinate >= edit_x + removed_length) return coordinate - removed_length;

        return edit_x;
    }

    if (inserted_length > 0) {
        if (move_at_boundary ? (coordinate >= edit_x) : (coordinate > edit_x)) {
            return coordinate + inserted_length;
        }

        return coordinate;
    }

    return coordinate;
}

void shift_cursors_for_line_edit(Indexed_Cursor *cursors, int cursor_count, int line_index, int edit_x, int removed_length, int inserted_length, bool move_at_boundary) {
    for (int i = 0; i < cursor_count; i++) {
        Cursor_State *cursor = &cursors[i].cursor;

        if (cursor->y == line_index) {
            cursor->x = shift_coordinate_for_line_edit(cursor->x, edit_x, removed_length, inserted_length, move_at_boundary);
        }

        if (cursor->has_selection && cursor->selection_anchor_y == line_index) {
            cursor->selection_anchor_x = shift_coordinate_for_line_edit(cursor->selection_anchor_x, edit_x, removed_length, inserted_length, move_at_boundary);
        }

        cursor_collapse_empty_selection(cursor);
    }
}

void toggle_comment(void) {
    Buffer *buffer                    = get_current_buffer();
    View_Buffer_State *view_state     = get_current_view_state();
    const char *single_line_comment   = NULL;
    const char *multiline_start       = NULL;
    const char *multiline_end         = NULL;

    if (!get_buffer_comment_delimiters(buffer, &single_line_comment, &multiline_start, &multiline_end)) {
        return;
    }

    Multi_Cursor_Edit_Session session = begin_multi_cursor_edit(buffer, view_state, BATCH_NONE);
    int target_line_count             = 0;
    int *target_lines                 = collect_unique_cursor_lines(buffer, session.cursors, session.cursor_count, true, &target_line_count);

    if (target_line_count <= 0) {
        finish_multi_cursor_edit(&session);
        return;
    }

    if (single_line_comment != NULL) {
        int prefix_length              = (int)strlen(single_line_comment);
        int tab_width                  = get_buffer_tab_width(buffer);
        bool has_non_blank_line        = false;
        bool all_non_blank_commented   = true;
        int minimum_indentation_column = -1;

        for (int i = 0; i < target_line_count; i++) {
            int line_index           = target_lines[i];
            String line              = buffer->lines.data[line_index];
            int first_non_whitespace = line_first_non_whitespace_byte(line);

            if (first_non_whitespace >= line.count) continue;

            has_non_blank_line = true;

            if (!string_matches_cstring_at(line, first_non_whitespace, single_line_comment, prefix_length)) {
                all_non_blank_commented = false;
            }

            int indentation_column     = line_leading_whitespace_column(line, first_non_whitespace, tab_width);
            minimum_indentation_column = (minimum_indentation_column < 0) ? indentation_column : MIN(minimum_indentation_column, indentation_column);
        }

        if (has_non_blank_line && all_non_blank_commented) {
            for (int i = target_line_count - 1; i >= 0; i--) {
                int line_index           = target_lines[i];
                String line              = buffer->lines.data[line_index];
                int first_non_whitespace = line_first_non_whitespace_byte(line);

                if (first_non_whitespace >= line.count) continue;
                if (!string_matches_cstring_at(line, first_non_whitespace, single_line_comment, prefix_length)) continue;

                int remove_length = prefix_length;

                if (first_non_whitespace + remove_length < line.count && line.data[first_non_whitespace + remove_length] == ' ') {
                    remove_length += 1;
                }

                String old_text = string_clone(slice(line, first_non_whitespace, remove_length));

                shift_cursors_for_line_edit(session.cursors, session.cursor_count, line_index, first_non_whitespace, remove_length, 0, false);
                record_multi_cursor_operation(&session, first_non_whitespace, line_index, old_text, string_new(), view_state->cursor_x, view_state->cursor_y);
            }
        } else {
            for (int i = target_line_count - 1; i >= 0; i--) {
                int line_index           = target_lines[i];
                String line              = buffer->lines.data[line_index];
                int first_non_whitespace = line_first_non_whitespace_byte(line);

                if (has_non_blank_line && first_non_whitespace >= line.count) continue;

                int insert_x         = has_non_blank_line ? line_leading_whitespace_byte_for_column(line, minimum_indentation_column, tab_width) : line.count;
                String inserted_text = string_new_with_capacity(prefix_length + 1);

                string_append_cstring(&inserted_text, single_line_comment);
                string_append_byte(&inserted_text, ' ');

                shift_cursors_for_line_edit(session.cursors, session.cursor_count, line_index, insert_x, 0, inserted_text.count, true);
                record_multi_cursor_operation(&session, insert_x, line_index, string_new(), inserted_text, view_state->cursor_x, view_state->cursor_y);
            }
        }

        finish_multi_cursor_edit(&session);
        return;
    }

    int start_length  = (int)strlen(multiline_start);
    int end_length    = (int)strlen(multiline_end);
    int run_end_index = target_line_count - 1;

    while (run_end_index >= 0) {
        int run_start_index = run_end_index;

        while (run_start_index > 0 && target_lines[run_start_index - 1] == target_lines[run_start_index] - 1) {
            run_start_index -= 1;
        }

        int run_first_line       = target_lines[run_start_index];
        int run_last_line        = target_lines[run_end_index];
        int first_non_blank_line = -1;
        int last_non_blank_line  = -1;

        for (int line_index = run_first_line; line_index <= run_last_line; line_index++) {
            String line = buffer->lines.data[line_index];

            if (line_first_non_whitespace_byte(line) < line.count) {
                if (first_non_blank_line < 0) {
                    first_non_blank_line = line_index;
                }

                last_non_blank_line = line_index;
            }
        }

        if (first_non_blank_line < 0) {
            int edit_first_line  = run_first_line;
            int edit_last_line   = run_last_line;
            int start_x          = buffer->lines.data[edit_first_line].count;
            int end_x            = buffer->lines.data[edit_last_line].count;
            String suffix_text   = string_new_with_capacity(end_length + 1);
            String prefix_text   = string_new_with_capacity(start_length + 1);

            string_append_byte(&suffix_text, ' ');
            string_append_cstring(&suffix_text, multiline_end);
            string_append_cstring(&prefix_text, multiline_start);
            string_append_byte(&prefix_text, ' ');

            shift_cursors_for_line_edit(session.cursors, session.cursor_count, edit_last_line, end_x, 0, suffix_text.count, false);
            record_multi_cursor_operation(&session, end_x, edit_last_line, string_new(), suffix_text, view_state->cursor_x, view_state->cursor_y);

            shift_cursors_for_line_edit(session.cursors, session.cursor_count, edit_first_line, start_x, 0, prefix_text.count, true);
            record_multi_cursor_operation(&session, start_x, edit_first_line, string_new(), prefix_text, view_state->cursor_x, view_state->cursor_y);
        } else {
            String first_line    = buffer->lines.data[first_non_blank_line];
            String last_line     = buffer->lines.data[last_non_blank_line];
            int start_x          = line_first_non_whitespace_byte(first_line);
            int end_x            = line_last_non_whitespace_end_byte(last_line);
            bool has_start       = string_matches_cstring_at(first_line, start_x, multiline_start, start_length);
            bool has_end         = (end_x >= end_length) && string_matches_cstring_at(last_line, end_x - end_length, multiline_end, end_length);
            bool non_overlapping = (first_non_blank_line != last_non_blank_line) || (start_x + start_length <= end_x - end_length);

            if (has_start && has_end && non_overlapping) {
                int prefix_remove_length = start_length;

                if (first_non_blank_line == last_non_blank_line) {
                    if (start_x + prefix_remove_length < end_x - end_length && first_line.data[start_x + prefix_remove_length] == ' ') {
                        prefix_remove_length += 1;
                    }
                } else if (start_x + prefix_remove_length < first_line.count && first_line.data[start_x + prefix_remove_length] == ' ') {
                    prefix_remove_length += 1;
                }

                int suffix_remove_start  = end_x - end_length;
                int suffix_remove_length = end_length;
                int minimum_suffix_start = (first_non_blank_line == last_non_blank_line) ? (start_x + prefix_remove_length) : 0;

                if (suffix_remove_start > minimum_suffix_start && last_line.data[suffix_remove_start - 1] == ' ') {
                    suffix_remove_start  -= 1;
                    suffix_remove_length += 1;
                }

                String removed_suffix = string_clone(slice(last_line, suffix_remove_start, suffix_remove_length));
                String removed_prefix = string_clone(slice(first_line, start_x, prefix_remove_length));

                shift_cursors_for_line_edit(session.cursors, session.cursor_count, last_non_blank_line, suffix_remove_start, suffix_remove_length, 0, false);
                record_multi_cursor_operation(&session, suffix_remove_start, last_non_blank_line, removed_suffix, string_new(), view_state->cursor_x, view_state->cursor_y);

                shift_cursors_for_line_edit(session.cursors, session.cursor_count, first_non_blank_line, start_x, prefix_remove_length, 0, false);
                record_multi_cursor_operation(&session, start_x, first_non_blank_line, removed_prefix, string_new(), view_state->cursor_x, view_state->cursor_y);
            } else {
                String suffix_text = string_new_with_capacity(end_length + 1);
                String prefix_text = string_new_with_capacity(start_length + 1);

                string_append_byte(&suffix_text, ' ');
                string_append_cstring(&suffix_text, multiline_end);
                string_append_cstring(&prefix_text, multiline_start);
                string_append_byte(&prefix_text, ' ');

                shift_cursors_for_line_edit(session.cursors, session.cursor_count, last_non_blank_line, end_x, 0, suffix_text.count, false);
                record_multi_cursor_operation(&session, end_x, last_non_blank_line, string_new(), suffix_text, view_state->cursor_x, view_state->cursor_y);

                shift_cursors_for_line_edit(session.cursors, session.cursor_count, first_non_blank_line, start_x, 0, prefix_text.count, true);
                record_multi_cursor_operation(&session, start_x, first_non_blank_line, string_new(), prefix_text, view_state->cursor_x, view_state->cursor_y);
            }
        }

        run_end_index = run_start_index - 1;
    }

    finish_multi_cursor_edit(&session);
}

void move_lines(int delta) {
    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();

    if (buffer->lines.count <= 1) return;

    Multi_Cursor_Edit_Session session = begin_multi_cursor_edit(buffer, view_state, BATCH_NONE);
    int target_line_count             = 0;
    int *target_lines                 = collect_unique_cursor_lines(buffer, session.cursors, session.cursor_count, true, &target_line_count);

    if (target_line_count <= 0) {
        finish_multi_cursor_edit(&session);
        return;
    }

    int *cursor_first_lines = memory_allocate_uninitialized(temporary_allocator, sizeof(int) * (s64)session.cursor_count);
    int *cursor_last_lines  = memory_allocate_uninitialized(temporary_allocator, sizeof(int) * (s64)session.cursor_count);

    for (int i = 0; i < session.cursor_count; i++) {
        get_cursor_state_spanned_line_range(buffer, &session.cursors[i].cursor, &cursor_first_lines[i], &cursor_last_lines[i]);
    }

    if (delta < 0) {
        int run_start_index = 0;

        while (run_start_index < target_line_count) {
            int run_end_index = run_start_index;

            while (run_end_index + 1 < target_line_count && target_lines[run_end_index + 1] == target_lines[run_end_index] + 1) {
                run_end_index += 1;
            }

            int run_first_line = target_lines[run_start_index];
            int run_last_line  = target_lines[run_end_index];

            if (run_first_line > 0) {
                int removed_line_index = run_first_line - 1;
                int removed_length     = buffer->lines.data[removed_line_index].count;
                String removed_line    = string_clone(buffer->lines.data[removed_line_index]);
                String delete_text     = string_clone(removed_line);
                string_append_byte(&delete_text, '\n');

                record_multi_cursor_operation(&session, 0, removed_line_index, delete_text, (String) { 0 }, 0, removed_line_index);

                int insert_after_line = run_last_line - 1;
                int insert_x          = buffer->lines.data[insert_after_line].count;
                String insert_text    = string_from_cstring("\n");
                string_append(&insert_text, removed_line);
                string_free(&removed_line);

                record_multi_cursor_operation(&session, insert_x, insert_after_line, (String) { 0 }, insert_text, view_state->cursor_x, view_state->cursor_y);

                for (int i = 0; i < session.cursor_count; i++) {
                    if (cursor_first_lines[i] >= run_first_line && cursor_last_lines[i] <= run_last_line) {
                        Cursor_State *cursor = &session.cursors[i].cursor;

                        cursor->y -= 1;

                        if (cursor->has_selection) {
                            cursor->selection_anchor_y -= 1;
                        }
                    }
                }

                UNUSED(removed_length);
            }

            run_start_index = run_end_index + 1;
        }
    } else if (delta > 0) {
        int run_end_index = target_line_count - 1;

        while (run_end_index >= 0) {
            int run_start_index = run_end_index;

            while (run_start_index > 0 && target_lines[run_start_index - 1] == target_lines[run_start_index] - 1) {
                run_start_index -= 1;
            }

            int run_first_line = target_lines[run_start_index];
            int run_last_line  = target_lines[run_end_index];

            if (run_last_line < buffer->lines.count - 1) {
                int moved_line_index = run_last_line + 1;
                int previous_length  = buffer->lines.data[run_last_line].count;
                String moved_line    = string_clone(buffer->lines.data[moved_line_index]);
                String delete_text   = string_from_cstring("\n");
                string_append(&delete_text, moved_line);

                record_multi_cursor_operation(&session, previous_length, run_last_line, delete_text, (String) { 0 }, previous_length, run_last_line);

                String insert_text = string_clone(moved_line);
                string_append_byte(&insert_text, '\n');
                string_free(&moved_line);

                record_multi_cursor_operation(&session, 0, run_first_line, (String) { 0 }, insert_text, view_state->cursor_x, view_state->cursor_y);

                for (int i = 0; i < session.cursor_count; i++) {
                    if (cursor_first_lines[i] >= run_first_line && cursor_last_lines[i] <= run_last_line) {
                        Cursor_State *cursor = &session.cursors[i].cursor;

                        cursor->y += 1;

                        if (cursor->y >= buffer->lines.count) {
                            cursor->y = buffer->lines.count - 1;
                            cursor->x = buffer->lines.data[cursor->y].count;
                        }

                        if (cursor->has_selection) {
                            cursor->selection_anchor_y += 1;

                            if (cursor->selection_anchor_y >= buffer->lines.count) {
                                cursor->selection_anchor_y = buffer->lines.count - 1;
                                cursor->selection_anchor_x = buffer->lines.data[cursor->selection_anchor_y].count;
                            }
                        }
                    }
                }
            }

            run_end_index = run_start_index - 1;
        }
    }

    finish_multi_cursor_edit(&session);
}

void move_lines_up(void) {
    move_lines(-1);
}

void move_lines_down(void) {
    move_lines(1);
}

void duplicate_line(void) {
    Buffer *buffer                    = get_current_buffer();
    View_Buffer_State *view_state     = get_current_view_state();
    Multi_Cursor_Edit_Session session = begin_multi_cursor_edit(buffer, view_state, BATCH_NONE);

    for (int i = session.cursor_count - 1; i >= 0; i--) {
        Cursor_State *cursor = &session.cursors[i].cursor;

        if (cursor->has_selection) {
            int start_x = 0;
            int start_y = 0;
            int end_x   = 0;
            int end_y   = 0;

            get_cursor_state_selection_range(buffer, cursor, &start_x, &start_y, &end_x, &end_y);

            if (start_x == end_x && start_y == end_y) {
                cursor->has_selection = false;
            } else {
                bool cursor_at_end  = (compare_buffer_positions(cursor->x, cursor->y, cursor->selection_anchor_x, cursor->selection_anchor_y) >= 0);
                String selected     = get_range_text(buffer, start_x, start_y, end_x, end_y);
                int inserted_end_x  = 0;
                int inserted_end_y  = 0;

                compute_text_end_position(end_x, end_y, selected, &inserted_end_x, &inserted_end_y);
                record_multi_cursor_operation(&session, end_x, end_y, string_new(), selected, inserted_end_x, inserted_end_y);

                if (cursor_at_end) {
                    cursor->selection_anchor_x = end_x;
                    cursor->selection_anchor_y = end_y;
                    cursor->x                  = inserted_end_x;
                    cursor->y                  = inserted_end_y;
                } else {
                    cursor->selection_anchor_x = inserted_end_x;
                    cursor->selection_anchor_y = inserted_end_y;
                    cursor->x                  = end_x;
                    cursor->y                  = end_y;
                }

                cursor->has_selection        = true;
                cursor->has_preferred_column = false;

                for (int j = i + 1; j < session.cursor_count; j++) {
                    adjust_cursor_state_for_edit(&session.cursors[j].cursor, end_x, end_y, inserted_end_x, inserted_end_y);
                }

                continue;
            }
        }

        int target_y    = MIN(MAX(0, cursor->y), buffer->lines.count - 1);
        int group_start = i;

        while (group_start > 0 && !session.cursors[group_start - 1].cursor.has_selection && session.cursors[group_start - 1].cursor.y == target_y) {
            group_start -= 1;
        }

        String line          = buffer->lines.data[target_y];
        String inserted_text = string_new_with_capacity(line.count + 1);

        string_append_byte(&inserted_text, '\n');
        string_append(&inserted_text, line);

        record_multi_cursor_operation(&session, line.count, target_y, string_new(), inserted_text, cursor->x, target_y + 1);

        for (int cursor_index = group_start; cursor_index <= i; cursor_index++) {
            session.cursors[cursor_index].cursor.y                    = target_y + 1;
            session.cursors[cursor_index].cursor.has_preferred_column = false;
        }

        for (int j = i + 1; j < session.cursor_count; j++) {
            Cursor_State *following_cursor = &session.cursors[j].cursor;

            if (following_cursor->y > target_y) {
                following_cursor->y += 1;
            }

            if (following_cursor->has_selection && following_cursor->selection_anchor_y > target_y) {
                following_cursor->selection_anchor_y += 1;
            }
        }

        i = group_start;
    }

    finish_multi_cursor_edit(&session);
}

