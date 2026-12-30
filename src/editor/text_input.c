u64 get_time_milliseconds(void) {
    return platform_get_time_milliseconds();
}

void text_input_free_history(Text_Input *input) {
    if (!input) return;

    for (int i = 0; i < input->history.count; i++) {
        string_free(&input->history.data[i].old_text);
        string_free(&input->history.data[i].new_text);
    }

    array_text_input_operation_free(&input->history);

    input->undo_count    = 0;
    input->next_group_id = 0;
    input->batch_kind    = BATCH_NONE;
}

void text_input_reset_keeping_text(Text_Input *input) {
    if (!input) return;

    text_input_free_history(input);

    input->has_selection      = false;
    input->selection_anchor_x = 0;
    input->cursor_x           = input->text ? input->text->count : 0;
}

void text_input_get_selection_range(const Text_Input *input, int *start_x, int *end_x) {
    int text_count = input->text->count;
    int anchor_x   = MIN(MAX(0, input->selection_anchor_x), text_count);
    int cursor_x   = MIN(MAX(0, input->cursor_x), text_count);

    if (anchor_x <= cursor_x) {
        *start_x = anchor_x;
        *end_x   = cursor_x;
    } else {
        *start_x = cursor_x;
        *end_x   = anchor_x;
    }
}

void text_input_begin_or_keep_selection(Text_Input *input, bool extend_selection) {
    if (extend_selection) {
        if (!input->has_selection) {
            input->has_selection      = true;
            input->selection_anchor_x = input->cursor_x;
        }
    } else {
        input->has_selection = false;
    }
}

void text_input_collapse_empty_selection(Text_Input *input) {
    if (input->has_selection && input->cursor_x == input->selection_anchor_x) {
        input->has_selection = false;
    }
}

int text_input_previous_character_index(String text, int cursor_x) {
    return previous_utf8_character_index(text, cursor_x);
}

int text_input_next_character_index(String text, int cursor_x) {
    return next_utf8_character_index(text, cursor_x);
}

void text_input_apply_edit(Text_Input *input, int start_x, String old_text, String new_text) {
    if (input->text->capacity == 0) {
        *input->text = string_new();
    }

    int clamped_start = MIN(MAX(0, start_x), input->text->count);
    int remove_count  = MIN(old_text.count, input->text->count - clamped_start);
    int new_count     = input->text->count - remove_count + new_text.count;

    if (new_count > input->text->count) {
        string_ensure_capacity(input->text, new_count);
    }

    int tail_start = clamped_start + remove_count;
    int tail_count = input->text->count - tail_start;

    if (tail_count > 0 && new_text.count != remove_count) {
        memmove(input->text->data + clamped_start + new_text.count, input->text->data + tail_start, (size_t)tail_count);
    }

    if (new_text.count > 0) {
        memcpy(input->text->data + clamped_start, new_text.data, (size_t)new_text.count);
    }

    input->text->count = new_count;
}

void text_input_record_and_apply_edit(Text_Input *input, int start_x, String old_text, String new_text, int cursor_x_before, int cursor_x_after, Batch_Kind kind, int next_batch_x) {
    if (input->undo_count < input->history.count) {
        for (int i = input->undo_count; i < input->history.count; i++) {
            string_free(&input->history.data[i].old_text);
            string_free(&input->history.data[i].new_text);
        }

        input->history.count = input->undo_count;
    }

    bool is_text_edit = (old_text.count > 0 || new_text.count > 0);
    u64 now           = get_time_milliseconds();
    u64 group_id      = 0;

    if (kind != BATCH_NONE && kind == input->batch_kind && input->undo_count > 0 && ((kind == BATCH_INSERT_WORD || kind == BATCH_INSERT_SPACE) ? (start_x == input->batch_last_x) : (cursor_x_before == input->batch_last_x)) && (now - input->batch_last_time_milliseconds) <= UNDO_BATCH_TIMEOUT_MILLISECONDS) {
        group_id = input->history.data[input->undo_count - 1].group_id;
    } else {
        input->next_group_id += 1;
        group_id = input->next_group_id;
    }

    if (is_text_edit) {
        text_input_apply_edit(input, start_x, old_text, new_text);
    }

    bool coalesced = false;

    if ((kind == BATCH_INSERT_WORD || kind == BATCH_INSERT_SPACE) && input->undo_count > 0) {
        Text_Input_Operation *last = &input->history.data[input->undo_count - 1];

        if (last->group_id == group_id && last->old_text.count == 0 && old_text.count == 0 && last->start_x + last->new_text.count == start_x) {
            string_append(&last->new_text, new_text);

            last->cursor_x_after = cursor_x_after;

            string_free(&old_text);
            string_free(&new_text);

            coalesced = true;
        }
    }

    if (!coalesced) {
        Text_Input_Operation operation = {
            .start_x         = start_x,
            .old_text        = old_text,
            .new_text        = new_text,
            .cursor_x_before = cursor_x_before,
            .cursor_x_after  = cursor_x_after,
            .group_id        = group_id,
        };

        array_text_input_operation_add(&input->history, operation);

        input->undo_count = input->history.count;
    }

    input->cursor_x                     = cursor_x_after;
    input->has_selection                = false;
    input->batch_kind                   = kind;
    input->batch_last_x                 = next_batch_x;
    input->batch_last_time_milliseconds = now;
}

void text_input_move_cursor_left(Text_Input *input, bool extend_selection) {
    input->batch_kind = BATCH_NONE;

    if (input->has_selection && !extend_selection) {
        int start_x = 0;
        int end_x   = 0;

        text_input_get_selection_range(input, &start_x, &end_x);

        input->cursor_x      = start_x;
        input->has_selection = false;

        return;
    }

    text_input_begin_or_keep_selection(input, extend_selection);

    input->cursor_x = text_input_previous_character_index(*input->text, input->cursor_x);

    text_input_collapse_empty_selection(input);
}

void text_input_move_cursor_right(Text_Input *input, bool extend_selection) {
    input->batch_kind = BATCH_NONE;

    if (input->has_selection && !extend_selection) {
        int start_x = 0;
        int end_x   = 0;
        text_input_get_selection_range(input, &start_x, &end_x);
        input->cursor_x      = end_x;
        input->has_selection = false;
        return;
    }

    text_input_begin_or_keep_selection(input, extend_selection);

    input->cursor_x = text_input_next_character_index(*input->text, input->cursor_x);

    text_input_collapse_empty_selection(input);
}

void text_input_move_cursor_to_start(Text_Input *input, bool extend_selection) {
    input->batch_kind = BATCH_NONE;

    text_input_begin_or_keep_selection(input, extend_selection);

    input->cursor_x = 0;

    text_input_collapse_empty_selection(input);
}

void text_input_move_cursor_to_end(Text_Input *input, bool extend_selection) {
    input->batch_kind = BATCH_NONE;

    text_input_begin_or_keep_selection(input, extend_selection);

    input->cursor_x = input->text->count;

    text_input_collapse_empty_selection(input);
}

void text_input_select_word(Text_Input *input) {
    input->batch_kind = BATCH_NONE;

    String text = *input->text;

    if (text.count == 0) {
        input->has_selection = false;
        return;
    }

    int cursor_x = MIN(MAX(0, input->cursor_x), text.count);
    int anchor   = -1;

    if (cursor_x < text.count && is_word_character(text.data[cursor_x])) {
        anchor = cursor_x;
    } else if (cursor_x > 0 && is_word_character(text.data[cursor_x - 1])) {
        anchor = cursor_x - 1;
    } else if (cursor_x < text.count) {
        anchor = cursor_x;
    } else {
        anchor = text.count - 1;
    }

    int start = anchor;
    int end   = anchor + 1;

    if (is_word_character(text.data[anchor])) {
        while (start > 0 && is_word_character(text.data[start - 1])) start -= 1;
        while (end < text.count && is_word_character(text.data[end])) end += 1;
    } else if (is_ascii_space((char)text.data[anchor])) {
        while (start > 0 && is_ascii_space((char)text.data[start - 1])) start -= 1;
        while (end < text.count && is_ascii_space((char)text.data[end])) end += 1;
    } else {
        start = text_input_previous_character_index(text, anchor + 1);
        end   = text_input_next_character_index(text, anchor);
    }

    input->has_selection      = true;
    input->selection_anchor_x = start;
    input->cursor_x           = end;
}

void text_input_move_cursor_token_left(Text_Input *input, bool extend_selection) {
    input->batch_kind = BATCH_NONE;

    text_input_begin_or_keep_selection(input, extend_selection);

    input->cursor_x = find_previous_token_index(*input->text, input->cursor_x);

    text_input_collapse_empty_selection(input);
}

void text_input_move_cursor_token_right(Text_Input *input, bool extend_selection) {
    input->batch_kind = BATCH_NONE;

    text_input_begin_or_keep_selection(input, extend_selection);

    input->cursor_x = find_next_token_index(*input->text, input->cursor_x);

    text_input_collapse_empty_selection(input);
}

void text_input_select_all(Text_Input *input) {
    input->batch_kind = BATCH_NONE;

    if (input->text->count == 0) {
        input->cursor_x      = 0;
        input->has_selection = false;
        return;
    }

    input->has_selection      = true;
    input->selection_anchor_x = 0;
    input->cursor_x           = input->text->count;
}

bool text_input_delete_selection(Text_Input *input) {
    if (!input->has_selection) return false;

    int start_x = 0;
    int end_x   = 0;

    text_input_get_selection_range(input, &start_x, &end_x);

    if (end_x <= start_x) {
        input->cursor_x      = start_x;
        input->has_selection = false;
        return false;
    }

    String old_text = string_clone(slice(*input->text, start_x, end_x - start_x));

    text_input_record_and_apply_edit(input, start_x, old_text, string_new(), input->cursor_x, start_x, BATCH_NONE, 0);
    return true;
}

bool text_input_insert_character(Text_Input *input, char character) {
    if (input->has_selection) {
        int start_x = 0;
        int end_x   = 0;

        text_input_get_selection_range(input, &start_x, &end_x);

        String old_text = string_clone(slice(*input->text, start_x, end_x - start_x));
        String new_text = string_new();

        string_append_byte(&new_text, (u8)character);

        text_input_record_and_apply_edit(input, start_x, old_text, new_text, input->cursor_x, start_x + 1, BATCH_NONE, 0);
        return true;
    }

    int cursor_x    = MIN(MAX(0, input->cursor_x), input->text->count);
    String new_text = string_new();

    string_append_byte(&new_text, (u8)character);

    Batch_Kind kind = (character == ' ' || character == '\t') ? BATCH_INSERT_SPACE : BATCH_INSERT_WORD;

    text_input_record_and_apply_edit(input, cursor_x, string_new(), new_text, cursor_x, cursor_x + 1, kind, cursor_x + 1);

    return true;
}

bool text_input_insert_utf8_text(Text_Input *input, String text) {
    if (text.count <= 0) return false;

    if (text.count == 1) {
        return text_input_insert_character(input, (char)text.data[0]);
    }

    if (input->has_selection) {
        int start_x = 0;
        int end_x   = 0;

        text_input_get_selection_range(input, &start_x, &end_x);

        String old_text = string_clone(slice(*input->text, start_x, end_x - start_x));
        String new_text = string_clone(text);

        text_input_record_and_apply_edit(input, start_x, old_text, new_text, input->cursor_x, start_x + text.count, BATCH_NONE, 0);

        return true;
    }

    int cursor_x    = MIN(MAX(0, input->cursor_x), input->text->count);
    String new_text = string_clone(text);

    text_input_record_and_apply_edit(input, cursor_x, string_new(), new_text, cursor_x, cursor_x + text.count, BATCH_INSERT_WORD, cursor_x + text.count);

    return true;
}

bool text_input_delete_left_with_step(Text_Input *input, bool by_token) {
    if (input->has_selection) {
        return text_input_delete_selection(input);
    }

    int cursor_x = MIN(MAX(0, input->cursor_x), input->text->count);

    if (cursor_x <= 0) {
        input->cursor_x = 0;
        return false;
    }

    int delete_start = by_token ? find_previous_token_index(*input->text, cursor_x) : text_input_previous_character_index(*input->text, cursor_x);
    String old_text  = string_clone(slice(*input->text, delete_start, cursor_x - delete_start));
    Batch_Kind kind  = by_token ? BATCH_NONE : BATCH_DELETE_LEFT;

    text_input_record_and_apply_edit(input, delete_start, old_text, string_new(), cursor_x, delete_start, kind, delete_start);
    return true;
}

bool text_input_delete_left(Text_Input *input) {
    return text_input_delete_left_with_step(input, false);
}

bool text_input_delete_token_left(Text_Input *input) {
    return text_input_delete_left_with_step(input, true);
}

bool text_input_delete_right_with_step(Text_Input *input, bool by_token) {
    if (input->has_selection) {
        return text_input_delete_selection(input);
    }

    int cursor_x = MIN(MAX(0, input->cursor_x), input->text->count);

    if (cursor_x >= input->text->count) {
        input->cursor_x = input->text->count;
        return false;
    }

    int delete_end  = by_token ? find_next_token_index(*input->text, cursor_x) : text_input_next_character_index(*input->text, cursor_x);
    String old_text = string_clone(slice(*input->text, cursor_x, delete_end - cursor_x));
    Batch_Kind kind = by_token ? BATCH_NONE : BATCH_DELETE_RIGHT;

    text_input_record_and_apply_edit(input, cursor_x, old_text, string_new(), cursor_x, cursor_x, kind, cursor_x);

    return true;
}

bool text_input_delete_right(Text_Input *input) {
    return text_input_delete_right_with_step(input, false);
}

bool text_input_delete_token_right(Text_Input *input) {
    return text_input_delete_right_with_step(input, true);
}

bool text_input_delete_all(Text_Input *input) {
    if (input->text->count == 0) {
        input->has_selection = false;
        input->cursor_x      = 0;

        return false;
    }

    String old_text = string_clone(*input->text);

    text_input_record_and_apply_edit(input, 0, old_text, string_new(), input->cursor_x, 0, BATCH_NONE, 0);

    return true;
}

bool text_input_undo(Text_Input *input) {
    if (input->undo_count == 0) return false;

    u64 target_group = input->history.data[input->undo_count - 1].group_id;

    while (input->undo_count > 0 && input->history.data[input->undo_count - 1].group_id == target_group) {
        Text_Input_Operation *operation = &input->history.data[input->undo_count - 1];

        text_input_apply_edit(input, operation->start_x, operation->new_text, operation->old_text);

        input->cursor_x    = operation->cursor_x_before;
        input->undo_count -= 1;
    }

    input->has_selection = false;
    input->batch_kind    = BATCH_NONE;

    return true;
}

bool text_input_redo(Text_Input *input) {
    if (input->undo_count >= input->history.count) return false;

    u64 target_group = input->history.data[input->undo_count].group_id;

    while (input->undo_count < input->history.count && input->history.data[input->undo_count].group_id == target_group) {
        Text_Input_Operation *operation = &input->history.data[input->undo_count];

        text_input_apply_edit(input, operation->start_x, operation->old_text, operation->new_text);

        input->cursor_x    = operation->cursor_x_after;
        input->undo_count += 1;
    }

    input->has_selection = false;
    input->batch_kind    = BATCH_NONE;

    return true;
}

void text_input_copy(const Text_Input *input) {
    if (!input->has_selection) return;

    int start_x = 0;
    int end_x   = 0;

    text_input_get_selection_range(input, &start_x, &end_x);

    if (end_x <= start_x) return;

    set_clipboard_text(slice(*input->text, start_x, end_x - start_x));
}

bool text_input_cut(Text_Input *input) {
    if (input->has_selection) {
        text_input_copy(input);
        return text_input_delete_selection(input);
    }

    if (input->text->count == 0) return false;

    set_clipboard_text(*input->text);

    return text_input_delete_all(input);
}

bool text_input_paste_text(Text_Input *input, String text) {
    if (text.count == 0) return false;

    int trimmed_count = text.count;

    while (trimmed_count > 0 && (text.data[trimmed_count - 1] == '\n' || text.data[trimmed_count - 1] == '\r')) {
        trimmed_count -= 1;
    }

    String sanitized = string_new_with_capacity(MAX(1, trimmed_count));

    for (int i = 0; i < trimmed_count; i++) {
        u8 byte = text.data[i];

        if (byte == '\0') continue;

        if (byte == '\r') {
            if (i + 1 < trimmed_count && text.data[i + 1] == '\n') continue;
            string_append_byte(&sanitized, ' ');
        } else if (byte == '\n') {
            string_append_byte(&sanitized, ' ');
        } else {
            string_append_byte(&sanitized, byte);
        }
    }

    if (sanitized.count == 0 && !input->has_selection) {
        string_free(&sanitized);
        return false;
    }

    int start_x     = MIN(MAX(0, input->cursor_x), input->text->count);
    String old_text = string_new();

    if (input->has_selection) {
        int end_x = 0;

        text_input_get_selection_range(input, &start_x, &end_x);
        string_free(&old_text);

        old_text = string_clone(slice(*input->text, start_x, end_x - start_x));
    }

    int after_x = start_x + sanitized.count;
    text_input_record_and_apply_edit(input, start_x, old_text, sanitized, input->cursor_x, after_x, BATCH_NONE, 0);
    return true;
}

bool text_input_paste(Text_Input *input) {
    return text_input_paste_text(input, get_clipboard_text_temporary());
}

