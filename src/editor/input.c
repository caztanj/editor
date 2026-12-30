#define MOUSE_SCROLL_LINES                     3
#define MOUSE_HORIZONTAL_SCROLL_COLUMNS        4
#define MOUSE_MULTI_CLICK_TIMEOUT_MILLISECONDS 400

typedef enum {
    MOUSE_DRAG_MODE_CHARACTER = 0,
    MOUSE_DRAG_MODE_WORD,
    MOUSE_DRAG_MODE_LINE,
} Mouse_Drag_Mode;

struct input_state {
    bool mouse_dragging;
    bool mouse_drag_preserve_extra_cursors;
    Mouse_Drag_Mode mouse_drag_mode;
    int mouse_drag_view;
    int mouse_drag_last_cell_x;
    int mouse_drag_last_cell_y;
    int mouse_drag_anchor_start_x;
    int mouse_drag_anchor_start_y;
    int mouse_drag_anchor_end_x;
    int mouse_drag_anchor_end_y;
    u64 mouse_last_click_time_milliseconds;
    int mouse_last_click_x;
    int mouse_last_click_y;
    int mouse_last_click_view;
    int mouse_click_count;
    float32 editor_scrollbar_drag_grab_offset_rows;
};

#define mouse_dragging                          (active_editor_context->input_state->mouse_dragging)
#define mouse_drag_preserve_extra_cursors       (active_editor_context->input_state->mouse_drag_preserve_extra_cursors)
#define mouse_drag_mode                         (active_editor_context->input_state->mouse_drag_mode)
#define mouse_drag_view                         (active_editor_context->input_state->mouse_drag_view)
#define mouse_drag_last_cell_x                  (active_editor_context->input_state->mouse_drag_last_cell_x)
#define mouse_drag_last_cell_y                  (active_editor_context->input_state->mouse_drag_last_cell_y)
#define mouse_drag_anchor_start_x               (active_editor_context->input_state->mouse_drag_anchor_start_x)
#define mouse_drag_anchor_start_y               (active_editor_context->input_state->mouse_drag_anchor_start_y)
#define mouse_drag_anchor_end_x                 (active_editor_context->input_state->mouse_drag_anchor_end_x)
#define mouse_drag_anchor_end_y                 (active_editor_context->input_state->mouse_drag_anchor_end_y)
#define mouse_last_click_time_milliseconds      (active_editor_context->input_state->mouse_last_click_time_milliseconds)
#define mouse_last_click_x                      (active_editor_context->input_state->mouse_last_click_x)
#define mouse_last_click_y                      (active_editor_context->input_state->mouse_last_click_y)
#define mouse_last_click_view                   (active_editor_context->input_state->mouse_last_click_view)
#define mouse_click_count                       (active_editor_context->input_state->mouse_click_count)
#define editor_scrollbar_drag_grab_offset_rows  (active_editor_context->input_state->editor_scrollbar_drag_grab_offset_rows)

int get_mouse_drag_view(void) {
    return mouse_drag_view;
}

void cancel_editor_scrollbar_drag(void) {
    editor_scrollbar_dragging_view         = -1;
    editor_scrollbar_drag_grab_offset_rows = 0.0f;
}

void reset_transient_input_state(void) {
    mouse_dragging                         = false;
    mouse_drag_preserve_extra_cursors      = false;
    mouse_drag_mode                        = MOUSE_DRAG_MODE_CHARACTER;
    mouse_drag_view                        = 0;
    mouse_drag_last_cell_x                 = -1;
    mouse_drag_last_cell_y                 = -1;
    mouse_drag_anchor_start_x              = 0;
    mouse_drag_anchor_start_y              = 0;
    mouse_drag_anchor_end_x                = 0;
    mouse_drag_anchor_end_y                = 0;
    mouse_last_click_time_milliseconds     = 0;
    mouse_last_click_x                     = -1;
    mouse_last_click_y                     = -1;
    mouse_last_click_view                  = -1;
    mouse_click_count                      = 0;
    dialog_scrollbar_dragging              = false;
    dialog_scrollbar_drag_grab_offset_rows = 0.0f;
    cancel_editor_scrollbar_drag();
}

void confirm_quit_with_choice(Quit_Choice choice) {
    switch (choice) {
        case QUIT_CHOICE_SAVE: {
            Buffer *active = get_current_buffer();
            if (active->filename.count == 0) {
                open_save_as_dialog(SAVE_AS_ACTION_QUIT, false);
            } else if (open_external_change_dialog_if_needed(active, SAVE_AS_ACTION_QUIT)) {
                return;
            } else if (save()) {
                advance_quit_dialog_or_finish();
            } else {
                reset_quit_discard_flags();
                open_single_save_error_dialog(active, last_save_error_number);
            }
        } break;

        case QUIT_CHOICE_DISCARD: {
            Buffer *active                 = get_current_buffer();
            active->quit_discard_confirmed = true;
            advance_quit_dialog_or_finish();
        } break;

        case QUIT_CHOICE_CANCEL:
        default: {
            reset_quit_discard_flags();
            editor_mode = MODE_NORMAL;
        } break;
    }
}

void confirm_open_folder_with_choice(Quit_Choice choice) {
    switch (choice) {
        case QUIT_CHOICE_SAVE: {
            Buffer *active = get_current_buffer();

            if (active->filename.count == 0) {
                open_save_as_dialog(SAVE_AS_ACTION_OPEN_FOLDER, false);
            } else if (open_external_change_dialog_if_needed(active, SAVE_AS_ACTION_OPEN_FOLDER)) {
                return;
            } else if (save()) {
                advance_open_folder_dialog_or_finish();
            } else {
                cancel_pending_open_folder();
                open_single_save_error_dialog(active, last_save_error_number);
            }
        } break;

        case QUIT_CHOICE_DISCARD: {
            Buffer *active                 = get_current_buffer();
            active->quit_discard_confirmed = true;
            advance_open_folder_dialog_or_finish();
        } break;

        case QUIT_CHOICE_CANCEL:
        default: {
            cancel_pending_open_folder();
        } break;
    }
}

void confirm_close_with_choice(Quit_Choice choice) {
    switch (choice) {
        case QUIT_CHOICE_SAVE: {
            Buffer *active = get_current_buffer();

            if (active->filename.count == 0) {
                open_save_as_dialog(SAVE_AS_ACTION_CLOSE, false);
            } else if (open_external_change_dialog_if_needed(active, SAVE_AS_ACTION_CLOSE)) {
                return;
            } else if (save()) {
                close_current_buffer();
                editor_mode = MODE_NORMAL;
            } else {
                open_single_save_error_dialog(active, last_save_error_number);
            }
        } break;

        case QUIT_CHOICE_DISCARD: {
            close_current_buffer();
            editor_mode = MODE_NORMAL;
        } break;

        case QUIT_CHOICE_CANCEL:
        default: {
            editor_mode = MODE_NORMAL;
        } break;
    }
}

bool process_text_input_key(Text_Input *input, int key, bool allow_tab, bool *output_text_changed) {
    bool text_changed = false;
    bool handled      = false;

    const Action *action = find_action_for_key(key);
    if (action != NULL) {
        switch (action->id) {
            case ACTION_MOVE_CURSOR_LEFT:
                text_input_move_cursor_left(input, false);
                handled = true;
                break;

            case ACTION_MOVE_CURSOR_RIGHT:
                text_input_move_cursor_right(input, false);
                handled = true;
                break;

            case ACTION_SELECT_LEFT:
                text_input_move_cursor_left(input, true);
                handled = true;
                break;

            case ACTION_SELECT_RIGHT:
                text_input_move_cursor_right(input, true);
                handled = true;
                break;

            case ACTION_MOVE_TO_START_OF_LINE:
            case ACTION_MOVE_TO_START_OF_FILE:
                text_input_move_cursor_to_start(input, false);
                handled = true;
                break;

            case ACTION_MOVE_TO_END_OF_LINE:
            case ACTION_MOVE_TO_END_OF_FILE:
                text_input_move_cursor_to_end(input, false);
                handled = true;
                break;

            case ACTION_SELECT_TO_START_OF_LINE:
            case ACTION_SELECT_TO_START_OF_FILE:
                text_input_move_cursor_to_start(input, true);
                handled = true;
                break;

            case ACTION_SELECT_TO_END_OF_LINE:
            case ACTION_SELECT_TO_END_OF_FILE:
                text_input_move_cursor_to_end(input, true);
                handled = true;
                break;

            case ACTION_DELETE_LEFT:
                text_changed = text_input_delete_left(input);
                handled      = true;
                break;

            case ACTION_DELETE_TOKEN_LEFT:
                text_changed = text_input_delete_token_left(input);
                handled      = true;
                break;

            case ACTION_DELETE_RIGHT:
                text_changed = text_input_delete_right(input);
                handled      = true;
                break;

            case ACTION_DELETE_TOKEN_RIGHT:
                text_changed = text_input_delete_token_right(input);
                handled      = true;
                break;

            case ACTION_DELETE_LINE:
                text_changed = text_input_delete_all(input);
                handled      = true;
                break;

            case ACTION_UNDO:
                text_changed = text_input_undo(input);
                handled      = true;
                break;

            case ACTION_REDO:
                text_changed = text_input_redo(input);
                handled      = true;
                break;

            case ACTION_COPY:
                text_input_copy(input);
                handled = true;
                break;

            case ACTION_CUT:
                text_changed = text_input_cut(input);
                handled      = true;
                break;

            case ACTION_PASTE:
                text_changed = text_input_paste(input);
                handled      = true;
                break;

            case ACTION_SELECT_WORD:
                text_input_select_word(input);
                handled = true;
                break;

            case ACTION_SELECT_ALL:
                text_input_select_all(input);
                handled = true;
                break;

            case ACTION_MOVE_CURSOR_TOKEN_LEFT:
                text_input_move_cursor_token_left(input, false);
                handled = true;
                break;

            case ACTION_MOVE_CURSOR_TOKEN_RIGHT:
                text_input_move_cursor_token_right(input, false);
                handled = true;
                break;

            case ACTION_SELECT_TOKEN_LEFT:
                text_input_move_cursor_token_left(input, true);
                handled = true;
                break;

            case ACTION_SELECT_TOKEN_RIGHT:
                text_input_move_cursor_token_right(input, true);
                handled = true;
                break;

            case ACTION_INDENT:
                if (allow_tab) {
                    text_changed = text_input_insert_character(input, '\t');
                    handled      = true;
                }
                break;

            default:
                break;
        }
    }

    if (output_text_changed != NULL) {
        *output_text_changed = text_changed;
    }

    return handled;
}

void process_save_as_input(int key) {
    if (key == '\x1b' || key_triggers_action(key, ACTION_SAVE_AS)) {
        cancel_save_as();
        return;
    }

    if (key_triggers_action(key, ACTION_QUIT)) {
        cancel_save_as();
        request_quit();

        return;
    }

    switch (key) {
        case '\t':
        case SHIFT_TAB:
            save_as_focus       = (save_as_focus == SAVE_AS_FOCUS_FILENAME) ? SAVE_AS_FOCUS_FILTER : SAVE_AS_FOCUS_FILENAME;
            save_as_error.count = 0;

            return;

        case ARROW_UP:
            save_as_move_selection(-1);
            save_as_error.count = 0;

            return;

        case ARROW_DOWN:
            save_as_move_selection(1);
            save_as_error.count = 0;

            return;

        case PAGE_UP:
            save_as_move_selection(-5);
            save_as_error.count = 0;

            return;

        case PAGE_DOWN:
            save_as_move_selection(5);
            save_as_error.count = 0;

            return;

        case '\r':
            if (save_as_focus == SAVE_AS_FOCUS_FILENAME) {
                confirm_save_as();
            } else {
                save_as_accept_selected_folder();
            }

            return;

        case ARROW_RIGHT:
            if (save_as_filter_query.count == 0 && (save_as_focus == SAVE_AS_FOCUS_FILTER || save_as_input.count == 0 || (!save_as_text_input.has_selection && save_as_text_input.cursor_x >= save_as_input.count))) {
                save_as_expand_selected();
                save_as_error.count = 0;

                return;
            }

            break;

        case ARROW_LEFT:
            if (save_as_filter_query.count == 0 && (save_as_focus == SAVE_AS_FOCUS_FILTER || save_as_input.count == 0 || (!save_as_text_input.has_selection && save_as_text_input.cursor_x == 0))) {
                save_as_collapse_or_parent();
                save_as_error.count = 0;

                return;
            }

            break;
    }

    bool text_changed = false;

    if (save_as_focus == SAVE_AS_FOCUS_FILTER) {
        if (process_text_input_key(&save_as_filter_text_input, key, false, &text_changed) && text_changed) {
            save_as_error.count = 0;
            rebuild_save_as_filtered_entries();
        }
    } else {
        if (process_text_input_key(&save_as_text_input, key, false, &text_changed) && text_changed) {
            save_as_error.count = 0;
        }
    }
}

void process_confirm_dialog_input(int key, void (*confirm_callback)(Quit_Choice), Action_Id extra_cancel_action) {
    if (extra_cancel_action != ACTION_NONE && key_triggers_action(key, extra_cancel_action)) {
        confirm_callback(QUIT_CHOICE_CANCEL);
        return;
    }

    switch (key) {
        case ARROW_LEFT:
        case 'h':
            quit_dialog_choice = (quit_dialog_choice + QUIT_CHOICE_COUNT - 1) % QUIT_CHOICE_COUNT;
            break;

        case ARROW_RIGHT:
        case '\t':
        case 'l':
            quit_dialog_choice = (quit_dialog_choice + 1) % QUIT_CHOICE_COUNT;
            break;

        case '\r':
            confirm_callback(quit_dialog_choice);
            break;

        case 's':
        case 'S':
        case 'y':
        case 'Y':
            confirm_callback(QUIT_CHOICE_SAVE);
            break;

        case 'd':
        case 'D':
        case 'n':
        case 'N':
            confirm_callback(QUIT_CHOICE_DISCARD);
            break;

        case '\x1b':
        case 'c':
        case 'C':
            confirm_callback(QUIT_CHOICE_CANCEL);
            break;
    }
}

void process_confirm_quit_input(int key) {
    process_confirm_dialog_input(key, confirm_quit_with_choice, ACTION_QUIT);
}

void process_confirm_open_folder_input(int key) {
    if (key_triggers_action(key, ACTION_QUIT)) {
        cancel_pending_open_folder();
        request_quit();
        return;
    }

    process_confirm_dialog_input(key, confirm_open_folder_with_choice, ACTION_OPEN_FOLDER);
}

void process_confirm_close_input(int key) {
    if (key_triggers_action(key, ACTION_QUIT)) {
        editor_mode = MODE_NORMAL;

        request_quit();

        return;
    }

    process_confirm_dialog_input(key, confirm_close_with_choice, ACTION_CLOSE_BUFFER);
}

void process_confirm_external_change_input(int key) {
    if (key_triggers_action(key, ACTION_QUIT)) {
        confirm_external_change_with_choice(EXTERNAL_CHANGE_CHOICE_CANCEL);

        request_quit();

        return;
    }

    Buffer *active = get_current_buffer();

    switch (key) {
        case ARROW_LEFT:
        case 'h':
            external_change_dialog_choice = (external_change_dialog_choice + EXTERNAL_CHANGE_CHOICE_COUNT - 1) % EXTERNAL_CHANGE_CHOICE_COUNT;
            break;

        case ARROW_RIGHT:
        case '\t':
        case 'l':
            external_change_dialog_choice = (external_change_dialog_choice + 1) % EXTERNAL_CHANGE_CHOICE_COUNT;
            break;

        case '\r':
            confirm_external_change_with_choice(external_change_dialog_choice);
            break;

        case 'o':
        case 'O':
            confirm_external_change_with_choice(EXTERNAL_CHANGE_CHOICE_OVERWRITE);
            break;

        case 'r':
        case 'R':
            if (!active->deleted_on_disk) {
                confirm_external_change_with_choice(EXTERNAL_CHANGE_CHOICE_SECONDARY);
            }
            break;

        case 's':
        case 'S':
            if (active->deleted_on_disk) {
                confirm_external_change_with_choice(EXTERNAL_CHANGE_CHOICE_SECONDARY);
            }
            break;

        case '\x1b':
        case 'c':
        case 'C':
            confirm_external_change_with_choice(EXTERNAL_CHANGE_CHOICE_CANCEL);
            break;
    }
}

void process_confirm_overwrite_input(int key) {
    if (key_triggers_action(key, ACTION_QUIT)) {
        cancel_save_as();
        request_quit();

        return;
    }

    switch (key) {
        case ARROW_LEFT:
        case 'h':
        case SHIFT_TAB:
        case ARROW_RIGHT:
        case '\t':
        case 'l':
            overwrite_dialog_choice = (overwrite_dialog_choice + 1) % OVERWRITE_CHOICE_COUNT;
            break;

        case '\r':
            confirm_overwrite_with_choice(overwrite_dialog_choice);
            break;

        case 'o':
        case 'O':
        case 'y':
        case 'Y':
            confirm_overwrite_with_choice(OVERWRITE_CHOICE_OVERWRITE);
            break;

        case '\x1b':
        case 'c':
        case 'C':
        case 'n':
        case 'N':
            confirm_overwrite_with_choice(OVERWRITE_CHOICE_CANCEL);
            break;
    }
}

void process_error_dialog_input(int key) {
    if (key_triggers_action(key, ACTION_QUIT) || key_triggers_action(key, ACTION_CLOSE_BUFFER)) {
        editor_mode = MODE_NORMAL;
        return;
    }

    switch (key) {
        case '\r':
        case '\n':
        case '\x1b':
        case ' ':
        case 'o':
        case 'O':
            editor_mode = MODE_NORMAL;
            break;
    }
}

typedef void (*List_Dialog_Move_Procedure)(int delta);
typedef void (*List_Dialog_Action_Procedure)(void);

bool process_list_dialog_navigation_key(int key, Action_Id toggle_action, bool allow_tab_navigation, bool allow_page_navigation, List_Dialog_Move_Procedure move_procedure, List_Dialog_Action_Procedure confirm_procedure, List_Dialog_Action_Procedure cancel_procedure) {
    if (key_triggers_action(key, ACTION_QUIT)) {
        cancel_procedure();
        request_quit();
        return true;
    }

    if (toggle_action != ACTION_NONE && key_triggers_action(key, toggle_action)) {
        cancel_procedure();
        return true;
    }

    switch (key) {
        case ARROW_UP:
            move_procedure(-1);
            return true;

        case ARROW_DOWN:
            move_procedure(1);
            return true;

        case '\r':
            confirm_procedure();
            return true;

        case '\x1b':
            cancel_procedure();
            return true;
    }

    if (allow_tab_navigation) {
        if (key == SHIFT_TAB) {
            move_procedure(-1);
            return true;
        }

        if (key == '\t' || key == CONTROL_KEY('n')) {
            move_procedure(1);
            return true;
        }
    }

    if (allow_page_navigation) {
        if (key == PAGE_UP) {
            move_procedure(-5);
            return true;
        }

        if (key == PAGE_DOWN) {
            move_procedure(5);
            return true;
        }
    }

    return false;
}

void close_buffer_list_dialog(void) {
    editor_mode = MODE_NORMAL;
}

void process_buffer_list_input(int key) {
    if (process_list_dialog_navigation_key(key, ACTION_BUFFER_LIST, true, true, move_buffer_dialog_selection, switch_to_buffer_dialog_selection, close_buffer_list_dialog)) {
        return;
    }

    bool text_changed = false;

    if (process_text_input_key(&buffer_dialog_text_input, key, false, &text_changed) && text_changed) {
        rebuild_buffer_dialog_entries();

        if (buffer_dialog_query.count == 0 && buffer_dialog_entries.count > 1) {
            buffer_dialog_index = 1;
        }
    }
}

void process_settings_input(int key) {
    if (key_triggers_action(key, ACTION_OPEN_SETTINGS) || key_triggers_action(key, ACTION_QUIT)) {
        editor_mode = MODE_NORMAL;
        return;
    }

    int visible_setting_count = get_visible_setting_count();

    switch (key) {
        case ARROW_UP:
        case SHIFT_TAB:
        case 'k':
            if (visible_setting_count > 0) {
                int current_index     = MIN(MAX(0, settings_dialog_index), visible_setting_count - 1);
                settings_dialog_index = (current_index + visible_setting_count - 1) % visible_setting_count;
                dialog_scroll_follow_selection(&settings_dialog_scroll);
            }
            break;

        case ARROW_DOWN:
        case '\t':
        case 'j':
            if (visible_setting_count > 0) {
                int current_index     = MIN(MAX(0, settings_dialog_index), visible_setting_count - 1);
                settings_dialog_index = (current_index + 1) % visible_setting_count;
                dialog_scroll_follow_selection(&settings_dialog_scroll);
            }
            break;

        case '\r':
        case ' ': {
            int descriptor_index = get_visible_setting_descriptor_index(settings_dialog_index);

            if (descriptor_index >= 0) {
                toggle_setting(descriptor_index);
            }
        } break;

        case ARROW_LEFT:
        case 'h':
        case '-': {
            int descriptor_index = get_visible_setting_descriptor_index(settings_dialog_index);

            if (descriptor_index >= 0) {
                adjust_setting(descriptor_index, -1);
            }
        } break;

        case ARROW_RIGHT:
        case 'l':
        case '+':
        case '=': {
            int descriptor_index = get_visible_setting_descriptor_index(settings_dialog_index);

            if (descriptor_index >= 0) {
                adjust_setting(descriptor_index, 1);
            }
        } break;

        case '\x1b':
        case 'q':
            editor_mode = MODE_NORMAL;
            break;
    }
}

void process_find_input(int key) {
    if (key == '\x1b' || key_triggers_action(key, ACTION_FIND)) {
        close_find();
        return;
    }

    if (key_triggers_action(key, ACTION_QUIT)) {
        editor_mode = MODE_NORMAL;
        request_quit();
        return;
    }

    if (key == ALT_KEY('c')) {
        toggle_search_case_sensitive();
        return;
    }

    if (key == ALT_KEY('w')) {
        toggle_search_whole_word();
        return;
    }

    switch (key) {
        case '\r':
        case ARROW_DOWN:
            find_next_match();
            return;

        case ARROW_UP:
            find_previous_match();
            return;
    }

    bool text_changed = false;
    if (process_text_input_key(&search_text_input, key, true, &text_changed) && text_changed) {
        find_match_from(search_origin_x, search_origin_y);
    }
}

bool try_switch_popup_for_key(int key);

void process_goto_line_input(int key) {
    if (key == '\x1b') {
        cancel_goto_line();
        return;
    }

    if (key == '\r') {
        confirm_goto_line();
        return;
    }

    if (try_switch_popup_for_key(key)) {
        return;
    }

    bool text_changed = false;

    if (process_text_input_key(&goto_line_text_input, key, false, &text_changed) && text_changed) {
        update_goto_line_preview();
    }
}

void process_buffer_info_input(int key) {
    if (key == '\x1b' || key == '\r') {
        close_buffer_info();
        return;
    }

    if (key_triggers_action(key, ACTION_COPY)) {
        (void)copy_buffer_info_path();
        return;
    }

    if (try_switch_popup_for_key(key)) {
        return;
    }
}

void process_find_list_input(int key) {
    if (process_list_dialog_navigation_key(key, ACTION_FIND_LIST, false, false, find_list_move_selection, confirm_find_list, cancel_find_list)) {
        return;
    }

    if (key == ALT_KEY('c')) {
        toggle_search_case_sensitive();
        return;
    }

    if (key == ALT_KEY('w')) {
        toggle_search_whole_word();
        return;
    }

    bool text_changed = false;

    if (process_text_input_key(&search_text_input, key, true, &text_changed) && text_changed) {
        update_find_list_matches();
    }
}

void process_find_in_buffers_input(int key) {
    if (process_list_dialog_navigation_key(key, ACTION_NONE, true, true, find_in_buffers_move_selection, confirm_find_in_buffers, cancel_find_in_buffers)) {
        return;
    }

    if (key == ALT_KEY('c')) {
        toggle_search_case_sensitive();
        return;
    }

    if (key == ALT_KEY('w')) {
        toggle_search_whole_word();
        return;
    }

    bool text_changed = false;

    if (process_text_input_key(&search_text_input, key, false, &text_changed) && text_changed) {
        update_find_in_buffers_matches();
    }
}

void process_find_in_folder_input(int key) {
    if (process_list_dialog_navigation_key(key, ACTION_FIND_IN_FOLDER, true, true, find_in_folder_move_selection, confirm_find_in_folder, cancel_find_in_folder)) {
        return;
    }

    if (key == ALT_KEY('c')) {
        toggle_search_case_sensitive();
        return;
    }

    if (key == ALT_KEY('w')) {
        toggle_search_whole_word();
        return;
    }

    bool text_changed = false;

    if (process_text_input_key(&search_text_input, key, false, &text_changed) && text_changed) {
        update_find_in_folder_matches();
    }
}

void process_file_explorer_input(int key) {
    if (process_list_dialog_navigation_key(key, ACTION_OPEN_FILE_EXPLORER, true, true, file_explorer_move_selection, file_explorer_activate_selected, close_file_explorer)) {
        return;
    }

    switch (key) {
        case ARROW_RIGHT:
            if (file_explorer_query.count == 0) {
                file_explorer_expand_selected();
                return;
            }

            break;

        case ARROW_LEFT:
            if (file_explorer_query.count == 0) {
                file_explorer_collapse_or_parent();
                return;
            }

            break;
    }

    bool text_changed = false;

    if (process_text_input_key(&file_explorer_text_input, key, false, &text_changed) && text_changed) {
        rebuild_file_explorer_filtered_entries();
    }
}

void process_open_folder_input(int key) {
    if (process_list_dialog_navigation_key(key, ACTION_OPEN_FOLDER, true, true, folder_dialog_move_selection, folder_dialog_activate_selected, close_folder_dialog)) {
        return;
    }

    switch (key) {
        case ARROW_RIGHT:
            if (folder_dialog_query.count == 0 || (!folder_dialog_text_input.has_selection && folder_dialog_text_input.cursor_x >= folder_dialog_query.count)) {
                folder_dialog_navigate_into_selected();
                return;
            }

            break;

        case ARROW_LEFT:
            if (folder_dialog_query.count == 0 || (!folder_dialog_text_input.has_selection && folder_dialog_text_input.cursor_x == 0)) {
                folder_dialog_navigate_up();
                return;
            }

            break;

        case BACKSPACE:
            if (folder_dialog_query.count == 0) {
                folder_dialog_navigate_up();
                return;
            }

            break;

        case '\t':
            folder_dialog_navigate_into_selected();
            return;
    }

    bool text_changed = false;

    if (process_text_input_key(&folder_dialog_text_input, key, false, &text_changed) && text_changed) {
        folder_dialog_error.count = 0;
        rebuild_folder_dialog_entries((String) { 0 });
    }
}

void process_actions_input(int key) {
    if (process_list_dialog_navigation_key(key, ACTION_OPEN_ACTIONS, true, true, move_actions_dialog_selection, confirm_actions_dialog, close_actions_dialog)) {
        return;
    }

    bool text_changed = false;

    if (process_text_input_key(&action_dialog_text_input, key, false, &text_changed) && text_changed) {
        rebuild_action_dialog_entries();
    }
}

void process_set_syntax_input(int key) {
    if (process_list_dialog_navigation_key(key, ACTION_SET_SYNTAX, true, true, move_set_syntax_dialog_selection, confirm_set_syntax_dialog, close_set_syntax_dialog)) {
        return;
    }

    bool text_changed = false;

    if (process_text_input_key(&set_syntax_dialog_text_input, key, false, &text_changed) && text_changed) {
        rebuild_set_syntax_dialog_entries();
    }
}

void process_keybindings_input(int key) {
    if (keybindings_capture == KEYBINDING_CAPTURE_CONFIRM_CONFLICT) {
        if (key == '\r' || key == 'y' || key == 'Y') {
            Action_Id target_action_id = keybindings_capture_action_id;
            int pending_key            = keybindings_pending_conflict_key;
            bool add_mode              = keybindings_pending_conflict_add_mode;

            cancel_keybinding_capture();

            if (add_mode) {
                add_action_keybinding(target_action_id, pending_key);
            } else {
                replace_action_keybinding(target_action_id, pending_key);
            }

            if (keybindings_dialog_query.count > 0) {
                rebuild_keybindings_dialog_entries();
            }
        } else if (key == '\x1b' || key == 'n' || key == 'N') {
            cancel_keybinding_capture();
        }

        return;
    }

    if (keybindings_capture == KEYBINDING_CAPTURE_REPLACE || keybindings_capture == KEYBINDING_CAPTURE_ADD) {
        if (key == '\x1b') {
            cancel_keybinding_capture();
            return;
        }

        if (!is_bindable_keybinding_key(key)) {
            return;
        }

        const Action *existing = find_action_for_key(key);

        if (existing != NULL && existing->id != keybindings_capture_action_id) {
            keybindings_pending_conflict_key      = key;
            keybindings_pending_conflict_owner    = existing->id;
            keybindings_pending_conflict_add_mode = (keybindings_capture == KEYBINDING_CAPTURE_ADD);
            keybindings_capture                   = KEYBINDING_CAPTURE_CONFIRM_CONFLICT;
            return;
        }

        Action_Id target_action_id = keybindings_capture_action_id;
        bool add_mode              = (keybindings_capture == KEYBINDING_CAPTURE_ADD);

        cancel_keybinding_capture();

        if (add_mode) {
            add_action_keybinding(target_action_id, key);
        } else {
            replace_action_keybinding(target_action_id, key);
        }

        if (keybindings_dialog_query.count > 0) {
            rebuild_keybindings_dialog_entries();
        }

        return;
    }

    if (key_triggers_action(key, ACTION_QUIT)) {
        close_keybindings_dialog();
        request_quit();
        return;
    }

    if (key_triggers_action(key, ACTION_OPEN_KEYBINDINGS)) {
        close_keybindings_dialog();
        return;
    }

    switch (key) {
        case '\x1b':
            close_keybindings_dialog();
            return;

        case ARROW_UP:
        case SHIFT_TAB:
            move_keybindings_dialog_selection(-1);
            return;

        case ARROW_DOWN:
        case '\t':
            move_keybindings_dialog_selection(1);
            return;

        case PAGE_UP:
            move_keybindings_dialog_selection(-5);
            return;

        case PAGE_DOWN:
            move_keybindings_dialog_selection(5);
            return;

        case '\r':
            start_keybinding_capture(false);
            return;

        case SHIFT_ENTER:
            start_keybinding_capture(true);
            return;

        case ALT_DELETE:
        case ALT_BACKSPACE:
            if (keybindings_dialog_entries.count > 0) {
                keybindings_dialog_index = MIN(MAX(0, keybindings_dialog_index), keybindings_dialog_entries.count - 1);
                int action_index         = keybindings_dialog_entries.data[keybindings_dialog_index];

                if (action_index >= 0 && action_index < ACTION_COUNT) {
                    unbind_action_keybindings(actions[action_index].id);

                    if (keybindings_dialog_query.count > 0) {
                        rebuild_keybindings_dialog_entries();
                    }
                }
            }
            return;

        case ALT_KEY('r'):
            if (keybindings_dialog_entries.count > 0) {
                keybindings_dialog_index = MIN(MAX(0, keybindings_dialog_index), keybindings_dialog_entries.count - 1);
                int action_index         = keybindings_dialog_entries.data[keybindings_dialog_index];

                if (action_index >= 0 && action_index < ACTION_COUNT) {
                    reset_action_keybindings_to_default(actions[action_index].id);

                    if (keybindings_dialog_query.count > 0) {
                        rebuild_keybindings_dialog_entries();
                    }
                }
            }
            return;
    }

    bool text_changed = false;

    if (process_text_input_key(&keybindings_dialog_text_input, key, false, &text_changed) && text_changed) {
        rebuild_keybindings_dialog_entries();
    }
}

bool point_in_dialog_layout(int x, int y) {
    if (!active_dialog_layout.visible) return false;

    return x >= active_dialog_layout.start_x && x < active_dialog_layout.start_x + active_dialog_layout.width && y >= active_dialog_layout.start_y && y < active_dialog_layout.start_y + active_dialog_layout.height;
}

float32 mouse_event_precise_x(Mouse_Event event) {
    return event.has_precise_position ? event.precise_x : ((float32)event.x + 0.5f);
}

float32 mouse_event_precise_y(Mouse_Event event) {
    return event.has_precise_position ? event.precise_y : ((float32)event.y + 0.5f);
}

bool point_in_dialog_scrollbar(Mouse_Event event) {
    if (!active_dialog_layout.visible || !active_dialog_layout.has_scrollbar) return false;
    if (active_dialog_layout.list_viewport_rows <= 0)                         return false;

    float32 mouse_y = mouse_event_precise_y(event);

    if (mouse_y < (float32)active_dialog_layout.list_start_y || mouse_y >= (float32)(active_dialog_layout.list_start_y + active_dialog_layout.list_viewport_rows)) {
        return false;
    }

    if (event.has_precise_position) {
        float32 mouse_x = mouse_event_precise_x(event);
        return mouse_x >= (float32)active_dialog_layout.scrollbar_x && mouse_x <= (float32)(active_dialog_layout.scrollbar_x + 1);
    }

    return event.x == active_dialog_layout.scrollbar_x;
}

int dialog_list_index_at(Mouse_Event event) {
    if (!active_dialog_layout.visible || active_dialog_layout.list_viewport_rows <= 0 || active_dialog_layout.list_total_items <= 0) return -1;
    if (point_in_dialog_scrollbar(event))                                                                                             return -1;
    if (event.x < active_dialog_layout.list_row_start_x || event.x >= active_dialog_layout.list_row_end_x)                            return -1;

    float32 mouse_y = mouse_event_precise_y(event);

    if (mouse_y < (float32)active_dialog_layout.list_start_y || mouse_y >= (float32)(active_dialog_layout.list_start_y + active_dialog_layout.list_viewport_rows)) {
        return -1;
    }

    int index = floor_float64_to_int(active_dialog_layout.list_scroll_position + (float64)(mouse_y - (float32)active_dialog_layout.list_start_y));

    if (index < 0 || index >= active_dialog_layout.list_total_items) {
        return -1;
    }

    return index;
}

void set_active_dialog_scroll_position(float64 next_position, bool animate) {
    Dialog_Scroll_State *scroll_state = get_active_dialog_scroll_state();

    if (!scroll_state || !active_dialog_layout.visible) return;
    if (active_dialog_layout.list_viewport_rows <= 0)  return;

    float64 maximum_scroll   = (float64)MAX(0, active_dialog_layout.list_total_items - active_dialog_layout.list_viewport_rows);
    float64 clamped_position = MIN(MAX(0.0, next_position), maximum_scroll);

    if (editor_mode == MODE_FIND_IN_BUFFERS) {
        find_in_buffers_saved_position.restore_pending = false;
    } else if (editor_mode == MODE_FIND_IN_FOLDER) {
        folder_search_saved_position.restore_pending = false;
    }

    scroll_state->manual_scroll = true;

    if (animate && active_renderer_supports_smooth_scroll()) {
        u64 now = get_time_milliseconds();

        if (!scroll_state->animating) {
            scroll_state->last_update_milliseconds = (now > 16) ? (now - 16) : 0;
        }

        scroll_state->target_position = clamped_position;
        scroll_state->animating       = (absolute_float64(scroll_state->target_position - scroll_state->position) >= 0.005);

        if (!scroll_state->animating) {
            scroll_state->position = clamped_position;
        }
    } else {
        if (!active_renderer_supports_smooth_scroll()) {
            float64 quantized_position = (float64)(int)(clamped_position + 0.5);
            clamped_position           = MIN(MAX(0.0, quantized_position), maximum_scroll);
        }

        scroll_state->position        = clamped_position;
        scroll_state->target_position = clamped_position;
        scroll_state->animating       = false;
    }
}

void scroll_active_dialog(float64 delta_rows) {
    Dialog_Scroll_State *scroll_state = get_active_dialog_scroll_state();

    if (!scroll_state || !active_dialog_layout.visible) return;

    float64 base_position = scroll_state->animating ? scroll_state->target_position : scroll_state->position;

    set_active_dialog_scroll_position(base_position + delta_rows, active_renderer_supports_smooth_scroll());
}

void update_dialog_scrollbar_drag(Mouse_Event event) {
    if (!active_dialog_layout.visible || !active_dialog_layout.has_scrollbar) return;

    int viewport_rows = active_dialog_layout.list_viewport_rows;
    int total_items   = active_dialog_layout.list_total_items;

    if (viewport_rows <= 0 || total_items <= viewport_rows) return;

    float64 maximum_scroll       = (float64)(total_items - viewport_rows);
    float32 thumb_height         = active_dialog_layout.scrollbar_thumb_height_rows;
    float32 maximum_thumb_offset = MAX(0.0f, (float32)viewport_rows - thumb_height);

    if (maximum_thumb_offset <= 0.0001f) {
        set_active_dialog_scroll_position(0.0, false);
        return;
    }

    float32 mouse_y       = mouse_event_precise_y(event);
    float32 local_y       = mouse_y - (float32)active_dialog_layout.list_start_y;
    float32 thumb_offset  = MIN(MAX(0.0f, local_y - dialog_scrollbar_drag_grab_offset_rows), maximum_thumb_offset);
    float64 next_position = ((float64)thumb_offset / (float64)maximum_thumb_offset) * maximum_scroll;

    set_active_dialog_scroll_position(next_position, false);
}

bool begin_dialog_scrollbar_drag_if_hit(Mouse_Event event) {
    if (!point_in_dialog_scrollbar(event)) return false;

    float32 mouse_y      = mouse_event_precise_y(event);
    float32 local_y      = mouse_y - (float32)active_dialog_layout.list_start_y;
    float32 thumb_start  = active_dialog_layout.scrollbar_thumb_offset_rows;
    float32 thumb_height = active_dialog_layout.scrollbar_thumb_height_rows;
    float32 thumb_end    = thumb_start + thumb_height;

    dialog_scrollbar_dragging = true;

    if (local_y >= thumb_start && local_y <= thumb_end) {
        dialog_scrollbar_drag_grab_offset_rows = local_y - thumb_start;
    } else {
        dialog_scrollbar_drag_grab_offset_rows = thumb_height * 0.5f;
        update_dialog_scrollbar_drag(event);
    }

    return true;
}

void process_confirm_dialog_mouse_input(Mouse_Event event, void (*confirm_callback)(Quit_Choice)) {
    if (event.kind != MOUSE_EVENT_PRESS || event.button != MOUSE_BUTTON_LEFT) return;

    if (active_dialog_layout.visible && !point_in_dialog_layout(event.x, event.y)) {
        confirm_callback(QUIT_CHOICE_CANCEL);
        return;
    }

    if (!active_dialog_layout.visible) return;

    Confirm_Dialog_Button_Layout layout = get_confirm_dialog_button_layout(active_dialog_layout.width);

    if (event.y != active_dialog_layout.start_y + layout.button_row_offset) return;

    int local_x = event.x - active_dialog_layout.start_x;

    if (local_x >= layout.save_start_x && local_x <= layout.save_end_x) {
        confirm_callback(QUIT_CHOICE_SAVE);
    } else if (local_x >= layout.discard_start_x && local_x <= layout.discard_end_x) {
        confirm_callback(QUIT_CHOICE_DISCARD);
    } else if (local_x >= layout.cancel_start_x && local_x <= layout.cancel_end_x) {
        confirm_callback(QUIT_CHOICE_CANCEL);
    }
}

bool try_click_search_option_badge(Mouse_Event event) {
    if (!active_dialog_layout.visible || !active_dialog_layout.has_search_options) return false;
    if (event.y != active_dialog_layout.search_options_y)                          return false;

    if (event.x >= active_dialog_layout.case_option_start_x && event.x <= active_dialog_layout.case_option_end_x) {
        toggle_search_case_sensitive();
        return true;
    }

    if (event.x >= active_dialog_layout.word_option_start_x && event.x <= active_dialog_layout.word_option_end_x) {
        toggle_search_whole_word();
        return true;
    }

    return false;
}

void process_external_change_dialog_mouse_input(Mouse_Event event) {
    if (event.kind != MOUSE_EVENT_PRESS || event.button != MOUSE_BUTTON_LEFT) return;

    if (active_dialog_layout.visible && !point_in_dialog_layout(event.x, event.y)) {
        confirm_external_change_with_choice(EXTERNAL_CHANGE_CHOICE_CANCEL);
        return;
    }

    if (!active_dialog_layout.visible) return;

    Confirm_Dialog_Button_Layout layout = get_external_change_dialog_button_layout(active_dialog_layout.width, get_current_buffer()->deleted_on_disk);

    if (event.y != active_dialog_layout.start_y + layout.button_row_offset) return;

    int local_x = event.x - active_dialog_layout.start_x;

    if (local_x >= layout.save_start_x && local_x <= layout.save_end_x) {
        confirm_external_change_with_choice(EXTERNAL_CHANGE_CHOICE_OVERWRITE);
    } else if (local_x >= layout.discard_start_x && local_x <= layout.discard_end_x) {
        confirm_external_change_with_choice(EXTERNAL_CHANGE_CHOICE_SECONDARY);
    } else if (local_x >= layout.cancel_start_x && local_x <= layout.cancel_end_x) {
        confirm_external_change_with_choice(EXTERNAL_CHANGE_CHOICE_CANCEL);
    }
}

void process_overwrite_dialog_mouse_input(Mouse_Event event) {
    if (event.kind != MOUSE_EVENT_PRESS || event.button != MOUSE_BUTTON_LEFT) return;

    if (active_dialog_layout.visible && !point_in_dialog_layout(event.x, event.y)) {
        confirm_overwrite_with_choice(OVERWRITE_CHOICE_CANCEL);
        return;
    }

    if (!active_dialog_layout.visible) return;

    Two_Button_Dialog_Layout layout = get_overwrite_dialog_button_layout(active_dialog_layout.width);

    if (event.y != active_dialog_layout.start_y + layout.button_row_offset) return;

    int local_x = event.x - active_dialog_layout.start_x;

    if (local_x >= layout.confirm_start_x && local_x <= layout.confirm_end_x) {
        confirm_overwrite_with_choice(OVERWRITE_CHOICE_OVERWRITE);
    } else if (local_x >= layout.cancel_start_x && local_x <= layout.cancel_end_x) {
        confirm_overwrite_with_choice(OVERWRITE_CHOICE_CANCEL);
    }
}

void process_error_dialog_mouse_input(Mouse_Event event) {
    if (event.kind != MOUSE_EVENT_PRESS || event.button != MOUSE_BUTTON_LEFT) return;

    if (active_dialog_layout.visible && !point_in_dialog_layout(event.x, event.y)) {
        editor_mode = MODE_NORMAL;
        return;
    }

    if (!active_dialog_layout.visible) return;

    Single_Button_Dialog_Layout layout = get_error_dialog_button_layout(active_dialog_layout.width);

    if (event.y != active_dialog_layout.start_y + layout.button_row_offset) return;

    int local_x = event.x - active_dialog_layout.start_x;

    if (local_x >= layout.button_start_x && local_x <= layout.button_end_x) {
        editor_mode = MODE_NORMAL;
    }
}

void process_settings_dialog_mouse_input(Mouse_Event event) {
    if (event.kind != MOUSE_EVENT_PRESS || event.button != MOUSE_BUTTON_LEFT) return;

    if (active_dialog_layout.visible && !point_in_dialog_layout(event.x, event.y)) {
        editor_mode = MODE_NORMAL;
        return;
    }

    int clicked_index         = dialog_list_index_at(event);
    int visible_setting_count = get_visible_setting_count();

    if (clicked_index < 0 || clicked_index >= visible_setting_count) return;

    int descriptor_index = get_visible_setting_descriptor_index(clicked_index);

    if (descriptor_index < 0) return;

    settings_dialog_index                = clicked_index;
    const Setting_Descriptor *descriptor = &setting_descriptors[descriptor_index];

    if (descriptor->type == SETTING_INTEGER || descriptor->type == SETTING_THEME || descriptor->type == SETTING_CHOICE || descriptor->type == SETTING_RENDERER) {
        char value_buffer[64];

        format_setting_value(descriptor, value_buffer, (int)sizeof(value_buffer), true);

        int value_length  = (int)strlen(value_buffer);
        int value_start_x = active_dialog_layout.start_x + active_dialog_layout.width - 3 - value_length;

        if (event.x >= value_start_x && event.x < value_start_x + 4) {
            adjust_setting(descriptor_index, -1);
        } else if (event.x >= value_start_x + value_length - 4 && event.x < value_start_x + value_length) {
            adjust_setting(descriptor_index, 1);
        } else {
            toggle_setting(descriptor_index);
        }
    } else {
        toggle_setting(descriptor_index);
    }
}

void process_save_as_dialog_mouse_input(Mouse_Event event) {
    if (event.kind != MOUSE_EVENT_PRESS || event.button != MOUSE_BUTTON_LEFT) return;

    if (active_dialog_layout.visible && !point_in_dialog_layout(event.x, event.y)) {
        cancel_save_as();
        return;
    }

    if (!active_dialog_layout.visible) return;

    float32 mouse_y = mouse_event_precise_y(event);

    if (mouse_y >= active_dialog_layout.primary_input_minimum_y && mouse_y < active_dialog_layout.primary_input_maximum_y) {
        save_as_focus = SAVE_AS_FOCUS_FILENAME;
        return;
    }

    if (mouse_y >= active_dialog_layout.secondary_input_minimum_y && mouse_y < active_dialog_layout.secondary_input_maximum_y) {
        save_as_focus = SAVE_AS_FOCUS_FILTER;
        return;
    }

    int clicked_index = dialog_list_index_at(event);

    if (clicked_index >= 0 && clicked_index < get_save_as_entry_count()) {
        save_as_error.count = 0;
        save_as_click_entry(clicked_index);
    }
}

void process_dialog_mouse_input(Mouse_Event event) {
    if (event.kind == MOUSE_EVENT_RELEASE) {
        mouse_dragging            = false;
        mouse_drag_mode           = MOUSE_DRAG_MODE_CHARACTER;
        dialog_scrollbar_dragging = false;

        return;
    }

    if (event.kind == MOUSE_EVENT_DRAG && event.button == MOUSE_BUTTON_LEFT) {
        if (dialog_scrollbar_dragging) {
            update_dialog_scrollbar_drag(event);
        }

        return;
    }

    if (get_active_dialog_scroll_state() != NULL) {
        if (event.kind == MOUSE_EVENT_WHEEL_UP || event.kind == MOUSE_EVENT_WHEEL_DOWN) {
            float64 wheel_amount = (event.wheel_delta > 0.0f ? (float64)event.wheel_delta : 1.0) * (float64)MOUSE_SCROLL_LINES;

            scroll_active_dialog((event.kind == MOUSE_EVENT_WHEEL_DOWN) ? wheel_amount : -wheel_amount);

            return;
        }

        if (event.kind == MOUSE_EVENT_PRESS && event.button == MOUSE_BUTTON_LEFT) {
            if (begin_dialog_scrollbar_drag_if_hit(event)) {
                return;
            }
        }
    }

    switch (editor_mode) {
        case MODE_CONFIRM_QUIT:
            process_confirm_dialog_mouse_input(event, confirm_quit_with_choice);
            return;

        case MODE_CONFIRM_OPEN_FOLDER:
            process_confirm_dialog_mouse_input(event, confirm_open_folder_with_choice);
            return;

        case MODE_CONFIRM_CLOSE:
            process_confirm_dialog_mouse_input(event, confirm_close_with_choice);
            return;

        case MODE_CONFIRM_EXTERNAL_CHANGE:
            process_external_change_dialog_mouse_input(event);
            return;

        case MODE_CONFIRM_OVERWRITE:
            process_overwrite_dialog_mouse_input(event);
            return;

        case MODE_ERROR_DIALOG:
            process_error_dialog_mouse_input(event);
            return;

        case MODE_BUFFER_INFO:
            if (event.kind == MOUSE_EVENT_PRESS && event.button == MOUSE_BUTTON_LEFT) {
                if (!active_dialog_layout.visible || !point_in_dialog_layout(event.x, event.y)) {
                    close_buffer_info();
                }
            }
            return;

        case MODE_SETTINGS:
            process_settings_dialog_mouse_input(event);
            return;

        case MODE_BUFFER_LIST:
            if (event.kind == MOUSE_EVENT_PRESS && event.button == MOUSE_BUTTON_LEFT) {
                if (active_dialog_layout.visible && !point_in_dialog_layout(event.x, event.y)) {
                    editor_mode = MODE_NORMAL;
                    return;
                }

                int clicked_index = dialog_list_index_at(event);

                if (clicked_index >= 0 && clicked_index < buffer_dialog_entries.count) {
                    buffer_dialog_index = clicked_index;
                    switch_to_buffer_dialog_selection();
                }
            }
            return;

        case MODE_ACTIONS:
            if (event.kind == MOUSE_EVENT_PRESS && event.button == MOUSE_BUTTON_LEFT) {
                if (active_dialog_layout.visible && !point_in_dialog_layout(event.x, event.y)) {
                    close_actions_dialog();
                    return;
                }

                int clicked_index = dialog_list_index_at(event);

                if (clicked_index >= 0 && clicked_index < action_dialog_entries.count) {
                    action_dialog_index = clicked_index;
                    confirm_actions_dialog();
                }
            }
            return;

        case MODE_SET_SYNTAX:
            if (event.kind == MOUSE_EVENT_PRESS && event.button == MOUSE_BUTTON_LEFT) {
                if (active_dialog_layout.visible && !point_in_dialog_layout(event.x, event.y)) {
                    close_set_syntax_dialog();
                    return;
                }

                int clicked_index = dialog_list_index_at(event);

                if (clicked_index >= 0 && clicked_index < set_syntax_dialog_entries.count) {
                    set_syntax_dialog_index = clicked_index;
                    confirm_set_syntax_dialog();
                }
            }
            return;

        case MODE_KEYBINDINGS:
            if (event.kind == MOUSE_EVENT_PRESS && event.button == MOUSE_BUTTON_LEFT) {
                if (active_dialog_layout.visible && !point_in_dialog_layout(event.x, event.y)) {
                    if (keybindings_capture != KEYBINDING_CAPTURE_NONE) {
                        cancel_keybinding_capture();
                    } else {
                        close_keybindings_dialog();
                    }
                    return;
                }

                int clicked_index = dialog_list_index_at(event);

                if (clicked_index >= 0 && clicked_index < keybindings_dialog_entries.count) {
                    bool was_selected = (clicked_index == keybindings_dialog_index);

                    cancel_keybinding_capture();
                    keybindings_dialog_index = clicked_index;

                    if (was_selected || event.x >= active_dialog_layout.start_x + active_dialog_layout.width - 28) {
                        start_keybinding_capture(false);
                    }
                }
            }
            return;

        case MODE_FILE_EXPLORER:
            if (event.kind == MOUSE_EVENT_PRESS && event.button == MOUSE_BUTTON_LEFT) {
                if (active_dialog_layout.visible && !point_in_dialog_layout(event.x, event.y)) {
                    close_file_explorer();
                    return;
                }

                int clicked_index = dialog_list_index_at(event);

                if (clicked_index >= 0 && clicked_index < get_file_explorer_entry_count()) {
                    file_explorer_index = clicked_index;
                    file_explorer_activate_selected();
                }
            }
            return;

        case MODE_OPEN_FOLDER:
            if (event.kind == MOUSE_EVENT_PRESS && event.button == MOUSE_BUTTON_LEFT) {
                if (active_dialog_layout.visible && !point_in_dialog_layout(event.x, event.y)) {
                    close_folder_dialog();
                    return;
                }

                int clicked_index = dialog_list_index_at(event);

                if (clicked_index >= 0 && clicked_index < folder_dialog_entries.count) {
                    folder_dialog_index = clicked_index;
                    folder_dialog_activate_selected();
                }
            }
            return;

        case MODE_FIND:
            if (event.kind == MOUSE_EVENT_WHEEL_UP) {
                find_previous_match();
                return;
            }

            if (event.kind == MOUSE_EVENT_WHEEL_DOWN) {
                find_next_match();
                return;
            }

            if (event.kind == MOUSE_EVENT_PRESS && event.button == MOUSE_BUTTON_LEFT) {
                if (try_click_search_option_badge(event)) return;

                if (active_dialog_layout.visible && !point_in_dialog_layout(event.x, event.y)) {
                    close_find();
                }
            }
            return;

        case MODE_GOTO_LINE:
            if (event.kind == MOUSE_EVENT_PRESS && event.button == MOUSE_BUTTON_LEFT) {
                if (active_dialog_layout.visible && !point_in_dialog_layout(event.x, event.y)) {
                    cancel_goto_line();
                }
            }
            return;

        case MODE_FIND_LIST:
            if (event.kind == MOUSE_EVENT_PRESS && event.button == MOUSE_BUTTON_LEFT) {
                if (try_click_search_option_badge(event)) return;

                if (active_dialog_layout.visible && !point_in_dialog_layout(event.x, event.y)) {
                    cancel_find_list();
                    return;
                }

                int clicked_index = dialog_list_index_at(event);

                if (clicked_index >= 0 && clicked_index < search_matches.count) {
                    select_search_match_at_index(clicked_index);
                    confirm_find_list();
                }
            }
            return;

        case MODE_FIND_IN_BUFFERS:
            if (event.kind == MOUSE_EVENT_PRESS && event.button == MOUSE_BUTTON_LEFT) {
                if (try_click_search_option_badge(event)) return;

                if (active_dialog_layout.visible && !point_in_dialog_layout(event.x, event.y)) {
                    cancel_find_in_buffers();
                    return;
                }

                int clicked_index = dialog_list_index_at(event);

                if (clicked_index >= 0 && clicked_index < search_matches.count) {
                    find_in_buffers_saved_position.restore_pending = false;
                    search_selected_index                          = clicked_index;
                    search_match_index                             = clicked_index + 1;
                    confirm_find_in_buffers();
                }
            }
            return;

        case MODE_FIND_IN_FOLDER:
            if (event.kind == MOUSE_EVENT_PRESS && event.button == MOUSE_BUTTON_LEFT) {
                if (try_click_search_option_badge(event)) return;

                if (active_dialog_layout.visible && !point_in_dialog_layout(event.x, event.y)) {
                    cancel_find_in_folder();
                    return;
                }

                int clicked_index = dialog_list_index_at(event);

                if (clicked_index >= 0 && clicked_index < folder_search_matches.count) {
                    folder_search_saved_position.restore_pending = false;
                    folder_search_selected_index                 = clicked_index;
                    search_match_index                           = clicked_index + 1;
                    confirm_find_in_folder();
                }
            }
            return;

        case MODE_SAVE_AS:
            process_save_as_dialog_mouse_input(event);
            return;

        case MODE_NORMAL:
            return;
    }
}

int find_editor_scrollbar_at(Mouse_Event event) {
    if (!active_renderer_shows_editor_scrollbars()) return -1;

    float32 mouse_y = mouse_event_precise_y(event);
    float32 mouse_x = mouse_event_precise_x(event);

    for (int view_index = 0; view_index < 2; view_index++) {
        const Editor_Scrollbar_Layout *scrollbar = &editor_view_scrollbars[view_index];

        if (!scrollbar->visible || scrollbar->track_height <= 0) continue;

        if (mouse_y < (float32)scrollbar->track_y || mouse_y >= (float32)(scrollbar->track_y + scrollbar->track_height)) {
            continue;
        }

        if (event.has_precise_position) {
            bool is_rightmost_edge = (scrollbar->track_x + 1 >= window_width);

            if (mouse_x >= (float32)scrollbar->track_x - 0.35f && (is_rightmost_edge || mouse_x <= (float32)(scrollbar->track_x + 1))) {
                return view_index;
            }
        } else if (event.x == scrollbar->track_x) {
            return view_index;
        }
    }

    return -1;
}

void update_editor_scrollbar_drag(int view_index, Mouse_Event event) {
    if (view_index < 0 || view_index >= 2 || view_index >= views.count) {
        cancel_editor_scrollbar_drag();
        return;
    }

    const Editor_Scrollbar_Layout *scrollbar = &editor_view_scrollbars[view_index];

    if (!scrollbar->visible || scrollbar->track_height <= 0 || scrollbar->total_rows <= scrollbar->track_height) return;

    int view_start_x = 0;
    int view_width   = window_width;

    get_view_bounds(view_index, &view_start_x, &view_width);

    Buffer *buffer                = get_view_buffer(view_index);
    View_Buffer_State *view_state = get_view_buffer_state(view_index);

    float64 maximum_scroll       = (float64)(scrollbar->total_rows - scrollbar->track_height);
    float32 thumb_height         = scrollbar->thumb_height_rows;
    float32 maximum_thumb_offset = MAX(0.0f, (float32)scrollbar->track_height - thumb_height);

    if (maximum_thumb_offset <= 0.0001f) {
        set_buffer_viewport_scroll_position(buffer, view_state, 0.0, view_width);
        return;
    }

    float32 mouse_y       = mouse_event_precise_y(event);
    float32 local_y       = mouse_y - (float32)scrollbar->track_y;
    float32 thumb_offset  = MIN(MAX(0.0f, local_y - editor_scrollbar_drag_grab_offset_rows), maximum_thumb_offset);
    float64 next_position = ((float64)thumb_offset / (float64)maximum_thumb_offset) * maximum_scroll;

    set_buffer_viewport_scroll_position(buffer, view_state, next_position, view_width);
}

void process_normal_mouse_input(Mouse_Event event) {
    if (event.kind == MOUSE_EVENT_DRAG && editor_scrollbar_dragging_view >= 0) {
        update_editor_scrollbar_drag(editor_scrollbar_dragging_view, event);
        return;
    }

    if (event.kind == MOUSE_EVENT_RELEASE && editor_scrollbar_dragging_view >= 0) {
        cancel_editor_scrollbar_drag();
        return;
    }

    if (event.kind == MOUSE_EVENT_WHEEL_UP || event.kind == MOUSE_EVENT_WHEEL_DOWN || event.kind == MOUSE_EVENT_WHEEL_LEFT || event.kind == MOUSE_EVENT_WHEEL_RIGHT) {
        int view_index = find_view_at_screen_x(event.x);

        if (view_index < 0) view_index = current_view;

        int view_start_x = 0;
        int view_width   = window_width;

        get_view_bounds(view_index, &view_start_x, &view_width);

        Buffer *buffer                = get_view_buffer(view_index);
        View_Buffer_State *view_state = get_view_buffer_state(view_index);

        if (event.kind == MOUSE_EVENT_WHEEL_LEFT || (event.shift && event.kind == MOUSE_EVENT_WHEEL_UP)) {
            scroll_buffer_viewport_horizontal(view_state, -MOUSE_HORIZONTAL_SCROLL_COLUMNS);
        } else if (event.kind == MOUSE_EVENT_WHEEL_RIGHT || (event.shift && event.kind == MOUSE_EVENT_WHEEL_DOWN)) {
            scroll_buffer_viewport_horizontal(view_state, MOUSE_HORIZONTAL_SCROLL_COLUMNS);
        } else if (active_renderer_supports_smooth_scroll()) {
            float64 magnitude  = (event.wheel_delta > 0.0f) ? ((float64)event.wheel_delta * (float64)MOUSE_SCROLL_LINES) : (float64)MOUSE_SCROLL_LINES;
            float64 delta_rows = (event.kind == MOUSE_EVENT_WHEEL_UP) ? -magnitude : magnitude;

            scroll_buffer_viewport_smooth(buffer, view_state, delta_rows, view_width);
        } else if (event.kind == MOUSE_EVENT_WHEEL_UP) {
            scroll_buffer_viewport_vertical(buffer, view_state, -MOUSE_SCROLL_LINES, view_width);
        } else {
            scroll_buffer_viewport_vertical(buffer, view_state, MOUSE_SCROLL_LINES, view_width);
        }

        return;
    }

    if (event.kind == MOUSE_EVENT_PRESS && event.button == MOUSE_BUTTON_LEFT) {
        int scrollbar_view_index = find_editor_scrollbar_at(event);

        if (scrollbar_view_index >= 0) {
            focus_view(scrollbar_view_index);

            const Editor_Scrollbar_Layout *scrollbar = &editor_view_scrollbars[scrollbar_view_index];
            float32 mouse_y                          = mouse_event_precise_y(event);
            float32 local_y                          = mouse_y - (float32)scrollbar->track_y;
            float32 thumb_start                      = scrollbar->thumb_offset_rows;
            float32 thumb_height                     = scrollbar->thumb_height_rows;

            if (local_y >= thumb_start && local_y < thumb_start + thumb_height) {
                editor_scrollbar_drag_grab_offset_rows = local_y - thumb_start;
            } else {
                editor_scrollbar_drag_grab_offset_rows = thumb_height * 0.5f;
            }

            editor_scrollbar_dragging_view = scrollbar_view_index;
            mouse_dragging                 = false;
            mouse_drag_mode                = MOUSE_DRAG_MODE_CHARACTER;

            update_editor_scrollbar_drag(scrollbar_view_index, event);

            return;
        }

        int view_index = find_view_at_screen_x(event.x);

        if (view_index < 0) return;

        if (event.y >= get_view_content_height()) {
            focus_view(view_index);
            mouse_dragging    = false;
            mouse_drag_mode   = MOUSE_DRAG_MODE_CHARACTER;
            mouse_click_count = 0;
            open_buffer_info();
            return;
        }

        focus_view(view_index);

        Buffer *buffer                = get_current_buffer();
        View_Buffer_State *view_state = get_current_view_state();
        view_state->manual_scroll     = false;

        int target_x = 0;
        int target_y = 0;

        screen_position_to_buffer_position_precise(view_index, event.x, mouse_event_precise_y(event), &target_x, &target_y);

#if defined(__APPLE__)
        if (event.alt || event.command) {
#else
        if (event.alt) {
#endif
            bool added                        = toggle_or_add_cursor_at(buffer, view_state, target_x, target_y);
            mouse_dragging                    = added;
            mouse_drag_preserve_extra_cursors = added;
            mouse_drag_mode                   = MOUSE_DRAG_MODE_CHARACTER;
            mouse_drag_view                   = view_index;
            mouse_drag_last_cell_x            = event.x;
            mouse_drag_last_cell_y            = event.y;
            mouse_click_count                 = 0;

            return;
        }

        bool had_extra_cursors          = (view_state->extra_cursors.count > 0);
        int before_x                    = view_state->cursor_x;
        int before_y                    = view_state->cursor_y;
        Array_Cursor_State extra_before = had_extra_cursors ? clone_cursor_state_array(&view_state->extra_cursors) : (Array_Cursor_State) { 0 };
        int vertical_direction_before   = view_state->vertical_cursor_direction;
        int vertical_steps_before       = view_state->vertical_cursor_steps;

        clear_extra_cursors(view_state);
        reset_cursor_preferred_columns(view_state);

        mouse_drag_preserve_extra_cursors = false;

        if (event.shift) {
            begin_or_keep_selection(view_state, true);

            view_state->cursor_x = target_x;
            view_state->cursor_y = target_y;
            buffer->batch_kind   = BATCH_NONE;

            collapse_empty_selection(view_state);

            if (had_extra_cursors) {
                record_cursor_state_operation(buffer, view_state, before_x, before_y, extra_before, vertical_direction_before, vertical_steps_before);
            }

            mouse_dragging         = true;
            mouse_drag_mode        = MOUSE_DRAG_MODE_CHARACTER;
            mouse_drag_view        = view_index;
            mouse_drag_last_cell_x = event.x;
            mouse_drag_last_cell_y = event.y;
            mouse_click_count      = 0;

            return;
        }

        u64 now = get_time_milliseconds();

        if (mouse_last_click_view == view_index && mouse_last_click_x == event.x && mouse_last_click_y == event.y && now - mouse_last_click_time_milliseconds <= MOUSE_MULTI_CLICK_TIMEOUT_MILLISECONDS) {
            mouse_click_count = (mouse_click_count % 3) + 1;
        } else {
            mouse_click_count = 1;
        }

        mouse_last_click_time_milliseconds = now;
        mouse_last_click_x                 = event.x;
        mouse_last_click_y                 = event.y;
        mouse_last_click_view              = view_index;

        if (mouse_click_count == 1) {
            view_state->cursor_x      = target_x;
            view_state->cursor_y      = target_y;
            view_state->has_selection = false;
            buffer->batch_kind        = BATCH_NONE;
            mouse_dragging            = true;
            mouse_drag_mode           = MOUSE_DRAG_MODE_CHARACTER;
            mouse_drag_view           = view_index;
            mouse_drag_last_cell_x    = event.x;
            mouse_drag_last_cell_y    = event.y;
        } else if (mouse_click_count == 2) {
            view_state->cursor_x      = target_x;
            view_state->cursor_y      = target_y;
            view_state->has_selection = false;
            buffer->batch_kind        = BATCH_NONE;

            select_word();

            mouse_dragging            = true;
            mouse_drag_mode           = MOUSE_DRAG_MODE_WORD;
            mouse_drag_view           = view_index;
            mouse_drag_last_cell_x    = event.x;
            mouse_drag_last_cell_y    = event.y;
            mouse_drag_anchor_start_x = view_state->has_selection ? view_state->selection_anchor_x : view_state->cursor_x;
            mouse_drag_anchor_start_y = view_state->has_selection ? view_state->selection_anchor_y : view_state->cursor_y;
            mouse_drag_anchor_end_x   = view_state->cursor_x;
            mouse_drag_anchor_end_y   = view_state->cursor_y;
        } else {
            int clamped_target_y = MIN(MAX(0, target_y), buffer->lines.count - 1);

            buffer->batch_kind = BATCH_NONE;
            select_line_at(buffer, view_state, clamped_target_y);

            mouse_dragging            = true;
            mouse_drag_mode           = MOUSE_DRAG_MODE_LINE;
            mouse_drag_view           = view_index;
            mouse_drag_last_cell_x    = event.x;
            mouse_drag_last_cell_y    = event.y;
            mouse_drag_anchor_start_x = 0;
            mouse_drag_anchor_start_y = clamped_target_y;
            mouse_drag_anchor_end_x   = buffer->lines.data[clamped_target_y].count;
            mouse_drag_anchor_end_y   = clamped_target_y;
        }

        if (had_extra_cursors) {
            record_cursor_state_operation(buffer, view_state, before_x, before_y, extra_before, vertical_direction_before, vertical_steps_before);
        }

        return;
    }

    if (event.kind == MOUSE_EVENT_DRAG && event.button == MOUSE_BUTTON_LEFT) {
        if (!mouse_dragging) return;

        int view_index   = MIN(MAX(0, mouse_drag_view), views.count - 1);
        int view_start_x = 0;
        int view_width   = window_width;

        get_view_bounds(view_index, &view_start_x, &view_width);

        Buffer *buffer                = get_view_buffer(view_index);
        View_Buffer_State *view_state = get_view_buffer_state(view_index);
        int gutter_width              = get_gutter_width_for_width(buffer, view_width);
        int content_height            = get_view_content_height();
        float32 mouse_y               = mouse_event_precise_y(event);
        bool at_top_edge              = (event.y < 0) || (event.has_precise_position && mouse_y <= 0.35f);
        bool at_bottom_edge           = (event.y >= content_height);
        bool at_left_edge             = (!settings.line_wrap && event.x < view_start_x + gutter_width && view_state->column_offset > 0);
        bool at_right_edge            = (!settings.line_wrap && event.x >= view_start_x + view_width);

        if (!at_top_edge && !at_bottom_edge && !at_left_edge && !at_right_edge && event.x == mouse_drag_last_cell_x && event.y == mouse_drag_last_cell_y) {
            return;
        }

        mouse_drag_last_cell_x = event.x;
        mouse_drag_last_cell_y = event.y;

        focus_view(view_index);

        if (at_top_edge) {
            reset_view_smooth_scroll(view_state);
            scroll_buffer_viewport_vertical(buffer, view_state, -1, view_width);
        } else if (at_bottom_edge) {
            reset_view_smooth_scroll(view_state);
            scroll_buffer_viewport_vertical(buffer, view_state, 1, view_width);
        }

        if (at_left_edge) {
            scroll_buffer_viewport_horizontal(view_state, -1);
        } else if (at_right_edge) {
            scroll_buffer_viewport_horizontal(view_state, 1);
        }

        int target_x = 0;
        int target_y = 0;

        screen_position_to_buffer_position_precise(view_index, event.x, mouse_y, &target_x, &target_y);

        if (mouse_drag_mode == MOUSE_DRAG_MODE_WORD) {
            int clamped_target_y = MIN(MAX(0, target_y), buffer->lines.count - 1);
            int word_start_x     = 0;
            int word_end_x       = 0;

            (void)get_word_range_at(buffer, target_x, clamped_target_y, &word_start_x, &word_end_x);

            if (compare_buffer_positions(word_start_x, clamped_target_y, mouse_drag_anchor_start_x, mouse_drag_anchor_start_y) < 0) {
                view_state->selection_anchor_x = mouse_drag_anchor_end_x;
                view_state->selection_anchor_y = mouse_drag_anchor_end_y;
                view_state->cursor_x           = word_start_x;
                view_state->cursor_y           = clamped_target_y;
            } else {
                view_state->selection_anchor_x = mouse_drag_anchor_start_x;
                view_state->selection_anchor_y = mouse_drag_anchor_start_y;

                if (compare_buffer_positions(word_end_x, clamped_target_y, mouse_drag_anchor_end_x, mouse_drag_anchor_end_y) >= 0) {
                    view_state->cursor_x = word_end_x;
                    view_state->cursor_y = clamped_target_y;
                } else {
                    view_state->cursor_x = mouse_drag_anchor_end_x;
                    view_state->cursor_y = mouse_drag_anchor_end_y;
                }
            }

            view_state->has_selection = true;

            if (view_state->selection_anchor_x != mouse_drag_anchor_start_x ||
                view_state->selection_anchor_y != mouse_drag_anchor_start_y ||
                view_state->cursor_x != mouse_drag_anchor_end_x ||
                view_state->cursor_y != mouse_drag_anchor_end_y) {
                view_state->occurrence_match_whole_word = false;
            }
        } else if (mouse_drag_mode == MOUSE_DRAG_MODE_LINE) {
            int clamped_target_y = MIN(MAX(0, target_y), buffer->lines.count - 1);
            int anchor_y         = MIN(MAX(0, mouse_drag_anchor_start_y), buffer->lines.count - 1);

            if (clamped_target_y < anchor_y) {
                view_state->selection_anchor_x = buffer->lines.data[anchor_y].count;
                view_state->selection_anchor_y = anchor_y;
                view_state->cursor_x           = 0;
                view_state->cursor_y           = clamped_target_y;
            } else {
                view_state->selection_anchor_x = 0;
                view_state->selection_anchor_y = anchor_y;
                view_state->cursor_x           = buffer->lines.data[clamped_target_y].count;
                view_state->cursor_y           = clamped_target_y;
            }

            view_state->has_selection = true;
        } else {
            begin_or_keep_selection(view_state, true);

            view_state->cursor_x = target_x;
            view_state->cursor_y = target_y;
        }

        buffer->batch_kind        = BATCH_NONE;
        view_state->manual_scroll = false;

        reset_cursor_preferred_columns(view_state);
        collapse_empty_selection(view_state);

        return;
    }

    if (event.kind == MOUSE_EVENT_RELEASE) {
        if (mouse_drag_preserve_extra_cursors && buffers.count > 0) {
            normalize_and_merge_cursors(get_current_buffer(), get_current_view_state());
        }

        mouse_dragging                    = false;
        mouse_drag_mode                   = MOUSE_DRAG_MODE_CHARACTER;
        mouse_drag_preserve_extra_cursors = false;
    }
}

void process_mouse_input(Mouse_Event event) {
    if (editor_mode != MODE_NORMAL) {
        process_dialog_mouse_input(event);
        return;
    }

    process_normal_mouse_input(event);
}

bool try_switch_popup_for_key(int key) {
    if (editor_mode == MODE_NORMAL) return false;

    const Action *action = find_action_for_key(key);

    if (!action || !action->procedure) return false;

    Editor_Mode target_mode = popup_mode_for_action(action->id);

    if (target_mode != MODE_NORMAL) {
        if (target_mode == editor_mode) {
            close_active_popup();
            return true;
        }

        close_active_popup();
        action->procedure();

        return true;
    }

    if (action->id == ACTION_QUIT) {
        close_active_popup();
        request_quit();

        return true;
    }

    if (action->id == ACTION_CLOSE_BUFFER) {
        close_active_popup();
        request_close_buffer();

        return true;
    }

    return false;
}

void process_bracketed_paste_input(String pasted_text) {
    mouse_dragging                    = false;
    mouse_drag_mode                   = MOUSE_DRAG_MODE_CHARACTER;
    mouse_drag_preserve_extra_cursors = false;
    dialog_scrollbar_dragging         = false;

    if (buffers.count > 0) {
        get_current_view_state()->manual_scroll = false;
    }

    switch (editor_mode) {
        case MODE_NORMAL: {
            paste_text(pasted_text);
        } break;

        case MODE_SAVE_AS: {
            if (save_as_focus == SAVE_AS_FOCUS_FILTER) {
                if (text_input_paste_text(&save_as_filter_text_input, pasted_text)) {
                    save_as_error.count = 0;
                    rebuild_save_as_filtered_entries();
                }
            } else {
                if (text_input_paste_text(&save_as_text_input, pasted_text)) {
                    save_as_error.count = 0;
                }
            }
        } break;

        case MODE_BUFFER_LIST: {
            if (text_input_paste_text(&buffer_dialog_text_input, pasted_text)) {
                rebuild_buffer_dialog_entries();

                if (buffer_dialog_query.count == 0 && buffer_dialog_entries.count > 1) {
                    buffer_dialog_index = 1;
                }
            }
        } break;

        case MODE_FIND: {
            if (text_input_paste_text(&search_text_input, pasted_text)) {
                find_match_from(search_origin_x, search_origin_y);
            }
        } break;

        case MODE_FIND_LIST: {
            if (text_input_paste_text(&search_text_input, pasted_text)) {
                update_find_list_matches();
            }
        } break;

        case MODE_FIND_IN_BUFFERS: {
            if (text_input_paste_text(&search_text_input, pasted_text)) {
                update_find_in_buffers_matches();
            }
        } break;

        case MODE_FIND_IN_FOLDER: {
            if (text_input_paste_text(&search_text_input, pasted_text)) {
                update_find_in_folder_matches();
            }
        } break;

        case MODE_FILE_EXPLORER: {
            if (text_input_paste_text(&file_explorer_text_input, pasted_text)) {
                rebuild_file_explorer_filtered_entries();
            }
        } break;

        case MODE_OPEN_FOLDER: {
            if (text_input_paste_text(&folder_dialog_text_input, pasted_text)) {
                folder_dialog_error.count = 0;
                rebuild_folder_dialog_entries((String) { 0 });
            }
        } break;

        case MODE_ACTIONS: {
            if (text_input_paste_text(&action_dialog_text_input, pasted_text)) {
                rebuild_action_dialog_entries();
            }
        } break;

        case MODE_SET_SYNTAX: {
            if (text_input_paste_text(&set_syntax_dialog_text_input, pasted_text)) {
                rebuild_set_syntax_dialog_entries();
            }
        } break;

        case MODE_KEYBINDINGS: {
            if (keybindings_capture == KEYBINDING_CAPTURE_NONE && text_input_paste_text(&keybindings_dialog_text_input, pasted_text)) {
                rebuild_keybindings_dialog_entries();
            }
        } break;

        case MODE_GOTO_LINE: {
            if (text_input_paste_text(&goto_line_text_input, pasted_text)) {
                update_goto_line_preview();
            }
        } break;

        case MODE_CONFIRM_QUIT:
        case MODE_CONFIRM_OPEN_FOLDER:
        case MODE_CONFIRM_CLOSE:
        case MODE_CONFIRM_EXTERNAL_CHANGE:
        case MODE_CONFIRM_OVERWRITE:
        case MODE_ERROR_DIALOG:
        case MODE_SETTINGS:
        default: {
        } break;
    }
}

void process_text_input_event(String text) {
    if (text.count <= 0) return;

    mouse_dragging                    = false;
    mouse_drag_mode                   = MOUSE_DRAG_MODE_CHARACTER;
    mouse_drag_preserve_extra_cursors = false;
    dialog_scrollbar_dragging         = false;

    if (buffers.count > 0) {
        get_current_view_state()->manual_scroll = false;
    }

    switch (editor_mode) {
        case MODE_NORMAL: {
            insert_utf8_text(text);
        } break;

        case MODE_FIND: {
            if (text_input_insert_utf8_text(&search_text_input, text)) {
                find_match_from(search_origin_x, search_origin_y);
            }
        } break;

        case MODE_FIND_LIST: {
            if (text_input_insert_utf8_text(&search_text_input, text)) {
                update_find_list_matches();
            }
        } break;

        case MODE_FIND_IN_BUFFERS: {
            if (text_input_insert_utf8_text(&search_text_input, text)) {
                update_find_in_buffers_matches();
            }
        } break;

        case MODE_FIND_IN_FOLDER: {
            if (text_input_insert_utf8_text(&search_text_input, text)) {
                update_find_in_folder_matches();
            }
        } break;

        case MODE_BUFFER_LIST: {
            if (text_input_insert_utf8_text(&buffer_dialog_text_input, text)) {
                rebuild_buffer_dialog_entries();

                if (buffer_dialog_query.count == 0 && buffer_dialog_entries.count > 1) {
                    buffer_dialog_index = 1;
                }
            }
        } break;

        case MODE_FILE_EXPLORER: {
            if (text_input_insert_utf8_text(&file_explorer_text_input, text)) {
                rebuild_file_explorer_filtered_entries();
            }
        } break;

        case MODE_OPEN_FOLDER: {
            if (text_input_insert_utf8_text(&folder_dialog_text_input, text)) {
                folder_dialog_error.count = 0;
                rebuild_folder_dialog_entries((String) { 0 });
            }
        } break;

        case MODE_SAVE_AS: {
            if (save_as_focus == SAVE_AS_FOCUS_FILTER) {
                if (text_input_insert_utf8_text(&save_as_filter_text_input, text)) {
                    save_as_error.count = 0;
                    rebuild_save_as_filtered_entries();
                }
            } else {
                if (text_input_insert_utf8_text(&save_as_text_input, text)) {
                    save_as_error.count = 0;
                }
            }
        } break;

        case MODE_ACTIONS: {
            if (text_input_insert_utf8_text(&action_dialog_text_input, text)) {
                rebuild_action_dialog_entries();
            }
        } break;

        case MODE_SET_SYNTAX: {
            if (text_input_insert_utf8_text(&set_syntax_dialog_text_input, text)) {
                rebuild_set_syntax_dialog_entries();
            }
        } break;

        case MODE_KEYBINDINGS: {
            if (keybindings_capture == KEYBINDING_CAPTURE_CONFIRM_CONFLICT) {
                if (text.count == 1) {
                    int character = (int)text.data[0];

                    if (character == 'y' || character == 'Y' || character == 'n' || character == 'N') {
                        process_keybindings_input(character);
                    }
                }
            } else if (keybindings_capture == KEYBINDING_CAPTURE_NONE && text_input_insert_utf8_text(&keybindings_dialog_text_input, text)) {
                rebuild_keybindings_dialog_entries();
            }
        } break;

        case MODE_GOTO_LINE: {
            if (text_input_insert_utf8_text(&goto_line_text_input, text)) {
                update_goto_line_preview();
            }
        } break;

        case MODE_CONFIRM_QUIT: {
            if (text.count == 1) {
                process_confirm_quit_input((int)text.data[0]);
            }
        } break;

        case MODE_CONFIRM_OPEN_FOLDER: {
            if (text.count == 1) {
                process_confirm_open_folder_input((int)text.data[0]);
            }
        } break;

        case MODE_CONFIRM_CLOSE: {
            if (text.count == 1) {
                process_confirm_close_input((int)text.data[0]);
            }
        } break;

        case MODE_CONFIRM_EXTERNAL_CHANGE: {
            if (text.count == 1) {
                process_confirm_external_change_input((int)text.data[0]);
            }
        } break;

        case MODE_CONFIRM_OVERWRITE: {
            if (text.count == 1) {
                process_confirm_overwrite_input((int)text.data[0]);
            }
        } break;

        case MODE_ERROR_DIALOG: {
            if (text.count == 1) {
                process_error_dialog_input((int)text.data[0]);
            }
        } break;

        case MODE_SETTINGS: {
            if (text.count == 1) {
                process_settings_input((int)text.data[0]);
            }
        } break;

        default: {
        } break;
    }
}

bool process_input_event(Input_Event *event) {
    if (!event || quit) return false;

    switch (event->kind) {
        case INPUT_EVENT_NONE:
        case INPUT_EVENT_WAKEUP:
            return false;

        case INPUT_EVENT_HOVER:
            return true;

        case INPUT_EVENT_EOF:
            quit = true;
            return false;

        case INPUT_EVENT_CLOSE_REQUEST:
            request_quit();
            return true;

        case INPUT_EVENT_RESIZE:
            window_width  = event->viewport_width;
            window_height = event->viewport_height;
            cancel_editor_scrollbar_drag();

            return true;

        case INPUT_EVENT_MOUSE:
            process_mouse_input(event->mouse);
            return true;

        case INPUT_EVENT_PASTE:
            process_bracketed_paste_input(event->pasted_text);
            string_free(&event->pasted_text);

            return true;

        case INPUT_EVENT_TEXT: {
            String text = {
                .data  = event->utf8_bytes,
                .count = event->utf8_length,
            };

            process_text_input_event(text);

            return true;
        }

        case INPUT_EVENT_KEY:
            break;
    }

    int key = event->key;

    if (key == 0) return false;

    mouse_dragging                    = false;
    mouse_drag_mode                   = MOUSE_DRAG_MODE_CHARACTER;
    mouse_drag_preserve_extra_cursors = false;
    dialog_scrollbar_dragging         = false;
    cancel_editor_scrollbar_drag();

    if (buffers.count > 0) {
        get_current_view_state()->manual_scroll = false;
    }

    if (editor_mode == MODE_CONFIRM_QUIT) {
        process_confirm_quit_input(key);
        return true;
    }

    if (editor_mode == MODE_CONFIRM_OPEN_FOLDER) {
        process_confirm_open_folder_input(key);
        return true;
    }

    if (editor_mode == MODE_CONFIRM_CLOSE) {
        process_confirm_close_input(key);
        return true;
    }

    if (editor_mode == MODE_CONFIRM_EXTERNAL_CHANGE) {
        process_confirm_external_change_input(key);
        return true;
    }

    if (editor_mode == MODE_CONFIRM_OVERWRITE) {
        process_confirm_overwrite_input(key);
        return true;
    }

    if (editor_mode == MODE_ERROR_DIALOG) {
        process_error_dialog_input(key);
        return true;
    }

    if (editor_mode == MODE_KEYBINDINGS && keybindings_capture != KEYBINDING_CAPTURE_NONE) {
        process_keybindings_input(key);
        return true;
    }

    if (editor_mode != MODE_NORMAL && try_switch_popup_for_key(key)) {
        return true;
    }

    if (editor_mode == MODE_SETTINGS) {
        process_settings_input(key);
        return true;
    }

    if (editor_mode == MODE_BUFFER_INFO) {
        process_buffer_info_input(key);
        return true;
    }

    if (editor_mode == MODE_FIND) {
        process_find_input(key);
        return true;
    }

    if (editor_mode == MODE_FIND_LIST) {
        process_find_list_input(key);
        return true;
    }

    if (editor_mode == MODE_FIND_IN_BUFFERS) {
        process_find_in_buffers_input(key);
        return true;
    }

    if (editor_mode == MODE_FIND_IN_FOLDER) {
        process_find_in_folder_input(key);
        return true;
    }

    if (editor_mode == MODE_FILE_EXPLORER) {
        process_file_explorer_input(key);
        return true;
    }

    if (editor_mode == MODE_OPEN_FOLDER) {
        process_open_folder_input(key);
        return true;
    }

    if (editor_mode == MODE_BUFFER_LIST) {
        process_buffer_list_input(key);
        return true;
    }

    if (editor_mode == MODE_SAVE_AS) {
        process_save_as_input(key);
        return true;
    }

    if (editor_mode == MODE_ACTIONS) {
        process_actions_input(key);
        return true;
    }

    if (editor_mode == MODE_SET_SYNTAX) {
        process_set_syntax_input(key);
        return true;
    }

    if (editor_mode == MODE_KEYBINDINGS) {
        process_keybindings_input(key);
        return true;
    }

    if (editor_mode == MODE_GOTO_LINE) {
        process_goto_line_input(key);
        return true;
    }

    if (execute_action_for_key(key)) {
        return true;
    }

    if (key == '\t') {
        insert_character('\t');
    }

    return true;
}
