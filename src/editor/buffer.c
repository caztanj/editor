#define UNDO_BATCH_TIMEOUT_MILLISECONDS 1000
#define UNDO_MAXIMUM_OPERATIONS         10000
#define UNDO_MAXIMUM_BYTES              (64 * 1024 * 1024)

typedef struct syntax_definition Syntax_Definition;

typedef struct wrap_row_cache {
    u64 cached_edit_version;
    int cached_text_width;
    int cached_tab_width;
    int cached_line_count;
    int *prefix_visual_rows;
    int capacity;
    bool valid;
} Wrap_Row_Cache;

typedef enum {
    BATCH_NONE,
    BATCH_INSERT_WORD,
    BATCH_INSERT_SPACE,
    BATCH_DELETE_LEFT,
    BATCH_DELETE_RIGHT,
} Batch_Kind;

typedef struct cursor_state {
    int x;
    int y;
    int selection_anchor_x;
    int selection_anchor_y;
    int preferred_column;
    bool has_selection;
    bool has_preferred_column;
} Cursor_State;

ARRAY_OF(Cursor_State, cursor_state, Cursor_State)

typedef struct edit_operation {
    int start_x;
    int start_y;

    String old_text;
    String new_text;

    int cursor_x_before;
    int cursor_y_before;
    int cursor_x_after;
    int cursor_y_after;

    Array_Cursor_State extra_cursors_before;
    Array_Cursor_State extra_cursors_after;
    int vertical_cursor_direction_before;
    int vertical_cursor_steps_before;
    int vertical_cursor_direction_after;
    int vertical_cursor_steps_after;

    u64 group_id;
} Edit_Operation;

ARRAY_OF(Edit_Operation, edit_operation, Edit_Operation)

typedef enum {
    SYNTAX_STATE_NORMAL = 0,
    SYNTAX_STATE_MULTILINE_COMMENT,
    SYNTAX_STATE_MULTILINE_STRING,
    SYNTAX_STATE_CUSTOM,
} Syntax_State_Kind;

typedef struct syntax_line_state {
    u8 kind;
    u8 depth;
    u8 delimiter;
    u8 flags;
} Syntax_Line_State;

ARRAY_OF(Syntax_Line_State, syntax_line_state, Syntax_Line_State)

typedef enum {
    LINE_ENDING_LF = 0,
    LINE_ENDING_CRLF,
} Line_Ending;

#define GIT_LINE_FLAG_NONE          0
#define GIT_LINE_FLAG_ADDED         (1u << 0)
#define GIT_LINE_FLAG_MODIFIED      (1u << 1)
#define GIT_LINE_FLAG_DELETED_ABOVE (1u << 2)
#define GIT_LINE_FLAG_DELETED_BELOW (1u << 3)

typedef enum {
    GIT_FILE_STATUS_NONE = 0,
    GIT_FILE_STATUS_TRACKED,
    GIT_FILE_STATUS_UNTRACKED,
    GIT_FILE_STATUS_IGNORED,
} Git_File_Status;

typedef struct buffer_git_state {
    String repository_root;
    String git_directory;
    String relative_path;
    String branch_name;
    String head_raw_content;
    Array_String head_lines;
    u64 *head_line_hashes;
    int head_line_hash_count;

    u8 *line_markers;
    int line_marker_count;
    int line_marker_capacity;

    u64 *buffer_line_hashes;
    int buffer_line_hash_capacity;
    int *diff_trace_pool;
    int diff_trace_pool_capacity;

    int added_line_count;
    int modified_line_count;
    int deleted_line_count;

    s64 head_file_modified_time_seconds;
    s64 head_file_modified_time_nanoseconds;
    s64 head_file_byte_size;
    s64 index_file_modified_time_seconds;
    s64 index_file_modified_time_nanoseconds;
    s64 index_file_byte_size;
    s64 head_log_modified_time_seconds;
    s64 head_log_modified_time_nanoseconds;
    s64 head_log_byte_size;

    u64 refresh_generation;
    Git_File_Status status;
    bool in_repository;
    bool diff_dirty;
    bool loading;
} Buffer_Git_State;

typedef struct buffer {
    u64 id;
    Array_String lines;
    String raw_content;
    String filename;
    Array_Edit_Operation history;
    Array_Syntax_Line_State syntax_line_states;
    const Syntax_Definition *cached_syntax_definition;
    const Syntax_Definition *detected_syntax_definition;
    const Syntax_Definition *override_syntax_definition;
    Buffer_Git_State git;

    s64 total_byte_length;
    s64 history_byte_count;
    u64 edit_version;
    s64 saved_byte_length;
    u64 saved_content_hash_primary;
    u64 saved_content_hash_secondary;
    u64 next_group_id;
    u64 batch_last_time_milliseconds;

    s64 disk_byte_size;
    s64 disk_modified_time_seconds;
    s64 disk_modified_time_nanoseconds;
    u64 disk_device_id;
    u64 disk_inode_number;

    Line_Ending line_ending;
    Line_Ending saved_line_ending;

    int undo_count;
    int text_undo_count;
    int saved_text_undo_count;
    int saved_line_count;
    int batch_last_x;
    int batch_last_y;
    int untitled_number;
    int detected_tab_width;
    int syntax_valid_line_count;
    int syntax_dirty_start_line;
    int syntax_dirty_end_line;
    int edit_batch_depth;
    int borrowed_line_count;

    u8 batch_kind;
    bool syntax_has_dirty_range;
    bool syntax_override_active;
    bool syntax_detection_cached;
    bool dirty;
    bool dirty_update_pending;
    bool quit_discard_confirmed;
    bool save_all_handled;
    bool has_disk_state;
    bool deleted_on_disk;
    bool externally_modified;
    bool has_detected_indentation;
    bool detected_insert_spaces;
} Buffer;

typedef struct search_match {
    int buffer_index;
    int x;
    int y;
    int length;
    int score;
    int order;
} Search_Match;

ARRAY_OF(Search_Match, search_match, Search_Match)

typedef enum {
    MODE_NORMAL,
    MODE_CONFIRM_QUIT,
    MODE_CONFIRM_CLOSE,
    MODE_CONFIRM_OPEN_FOLDER,
    MODE_CONFIRM_EXTERNAL_CHANGE,
    MODE_CONFIRM_OVERWRITE,
    MODE_ERROR_DIALOG,
    MODE_SETTINGS,
    MODE_FIND,
    MODE_FIND_LIST,
    MODE_FIND_IN_BUFFERS,
    MODE_FIND_IN_FOLDER,
    MODE_BUFFER_LIST,
    MODE_FILE_EXPLORER,
    MODE_OPEN_FOLDER,
    MODE_SAVE_AS,
    MODE_ACTIONS,
    MODE_GOTO_LINE,
    MODE_BUFFER_INFO,
    MODE_SET_SYNTAX,
    MODE_KEYBINDINGS,
} Editor_Mode;

typedef enum {
    SAVE_AS_ACTION_NONE,
    SAVE_AS_ACTION_CLOSE,
    SAVE_AS_ACTION_QUIT,
    SAVE_AS_ACTION_OPEN_FOLDER,
    SAVE_AS_ACTION_SAVE_ALL,
} Save_As_Action;

typedef enum {
    QUIT_CHOICE_SAVE,
    QUIT_CHOICE_DISCARD,
    QUIT_CHOICE_CANCEL,
    QUIT_CHOICE_COUNT,
} Quit_Choice;

typedef enum {
    EXTERNAL_CHANGE_CHOICE_OVERWRITE,
    EXTERNAL_CHANGE_CHOICE_SECONDARY,
    EXTERNAL_CHANGE_CHOICE_CANCEL,
    EXTERNAL_CHANGE_CHOICE_COUNT,
} External_Change_Choice;

typedef enum {
    OVERWRITE_CHOICE_OVERWRITE,
    OVERWRITE_CHOICE_CANCEL,
    OVERWRITE_CHOICE_COUNT,
} Overwrite_Choice;

typedef struct text_input_operation {
    int start_x;
    String old_text;
    String new_text;

    int cursor_x_before;
    int cursor_x_after;

    u64 group_id;
} Text_Input_Operation;

ARRAY_OF(Text_Input_Operation, text_input_operation, Text_Input_Operation)

typedef struct text_input {
    String *text;
    int cursor_x;
    bool has_selection;
    int selection_anchor_x;

    Array_Text_Input_Operation history;
    int undo_count;
    u64 next_group_id;
    Batch_Kind batch_kind;
    int batch_last_x;
    u64 batch_last_time_milliseconds;
} Text_Input;

ARRAY_OF(Buffer, buffer, Buffer)

typedef struct view_buffer_state {
    int buffer_index;

    Array_Cursor_State extra_cursors;

    int cursor_x;
    int cursor_y;
    int render_column;
    int preferred_column;
    int row_offset;
    int wrap_offset;
    int column_offset;
    int screen_x;
    int screen_y;
    int selection_anchor_x;
    int selection_anchor_y;
    int vertical_cursor_direction;
    int vertical_cursor_steps;

    float64 visual_row_fraction;
    float64 pending_scroll_rows;
    u64 scroll_last_update_milliseconds;

    bool has_preferred_column;
    bool manual_scroll;
    bool has_selection;
    bool occurrence_match_whole_word;
    bool scroll_animating;

    Wrap_Row_Cache wrap_row_cache;
} View_Buffer_State;

ARRAY_OF(View_Buffer_State, view_buffer_state, View_Buffer_State)

typedef struct view {
    Array_View_Buffer_State buffer_stack;
} View;

ARRAY_OF(View, view, View)

typedef struct dialog_scroll_state {
    float64 position;
    float64 target_position;
    u64 last_update_milliseconds;
    bool manual_scroll;
    bool animating;
} Dialog_Scroll_State;

typedef struct saved_search_list_position {
    String query;
    int selected_index;
    float64 scroll_position;
    bool manual_scroll;
    bool restore_pending;
} Saved_Search_List_Position;

struct buffer_module_state {
    Array_Buffer buffers;
    int current_buffer;

    Array_View views;
    int current_view;
    int next_untitled_number;
    u64 next_buffer_id;

    Editor_Mode editor_mode;
    Quit_Choice quit_dialog_choice;
    External_Change_Choice external_change_dialog_choice;
    Save_As_Action external_change_follow_up_action;

    int settings_dialog_index;
    Dialog_Scroll_State settings_dialog_scroll;
    int buffer_dialog_index;
    Dialog_Scroll_State buffer_dialog_scroll;

    Array_Int buffer_dialog_entries;
    String buffer_dialog_query;
    Text_Input buffer_dialog_text_input;

    String clipboard;

    String search_query;
    Text_Input search_text_input;

    int before_find_cursor_x;
    int before_find_cursor_y;
    bool before_find_has_selection;
    int before_find_selection_anchor_x;
    int before_find_selection_anchor_y;

    int search_origin_x;
    int search_origin_y;
    int search_match_count;
    int search_match_index;
    bool search_has_match;
    bool search_matches_truncated;
    bool search_case_sensitive;
    bool search_whole_word;
    int search_maximum_location_width;
    Array_Search_Match search_matches;
    int search_selected_index;
    Dialog_Scroll_State search_list_scroll;

    bool search_query_from_selection;
    Saved_Search_List_Position find_in_buffers_saved_position;

    atomic_uint_fast64_t next_save_temporary_file_id;
    int last_save_error_number;

    char error_dialog_title[64];
    char error_dialog_message[128];
    char error_dialog_target[320];
    char error_dialog_detail[320];
    int save_all_failure_count;
    char save_all_first_failed_name[256];
    char save_all_first_failed_reason[256];
};

#define buffers                        (active_editor_context->buffer_state->buffers)
#define current_buffer                 (active_editor_context->buffer_state->current_buffer)
#define views                          (active_editor_context->buffer_state->views)
#define current_view                   (active_editor_context->buffer_state->current_view)
#define next_untitled_number           (active_editor_context->buffer_state->next_untitled_number)
#define next_buffer_id                 (active_editor_context->buffer_state->next_buffer_id)
#define editor_mode                    (active_editor_context->buffer_state->editor_mode)
#define quit_dialog_choice             (active_editor_context->buffer_state->quit_dialog_choice)
#define external_change_dialog_choice  (active_editor_context->buffer_state->external_change_dialog_choice)
#define external_change_follow_up_action (active_editor_context->buffer_state->external_change_follow_up_action)
#define settings_dialog_index          (active_editor_context->buffer_state->settings_dialog_index)
#define settings_dialog_scroll         (active_editor_context->buffer_state->settings_dialog_scroll)
#define buffer_dialog_index            (active_editor_context->buffer_state->buffer_dialog_index)
#define buffer_dialog_scroll           (active_editor_context->buffer_state->buffer_dialog_scroll)
#define buffer_dialog_entries          (active_editor_context->buffer_state->buffer_dialog_entries)
#define buffer_dialog_query            (active_editor_context->buffer_state->buffer_dialog_query)
#define buffer_dialog_text_input       (active_editor_context->buffer_state->buffer_dialog_text_input)
#define clipboard                      (active_editor_context->buffer_state->clipboard)
#define search_query                   (active_editor_context->buffer_state->search_query)
#define search_text_input              (active_editor_context->buffer_state->search_text_input)
#define before_find_cursor_x           (active_editor_context->buffer_state->before_find_cursor_x)
#define before_find_cursor_y           (active_editor_context->buffer_state->before_find_cursor_y)
#define before_find_has_selection      (active_editor_context->buffer_state->before_find_has_selection)
#define before_find_selection_anchor_x (active_editor_context->buffer_state->before_find_selection_anchor_x)
#define before_find_selection_anchor_y (active_editor_context->buffer_state->before_find_selection_anchor_y)
#define search_origin_x                (active_editor_context->buffer_state->search_origin_x)
#define search_origin_y                (active_editor_context->buffer_state->search_origin_y)
#define search_match_count             (active_editor_context->buffer_state->search_match_count)
#define search_match_index             (active_editor_context->buffer_state->search_match_index)
#define search_has_match               (active_editor_context->buffer_state->search_has_match)
#define search_matches_truncated       (active_editor_context->buffer_state->search_matches_truncated)
#define search_case_sensitive          (active_editor_context->buffer_state->search_case_sensitive)
#define search_whole_word              (active_editor_context->buffer_state->search_whole_word)
#define search_maximum_location_width  (active_editor_context->buffer_state->search_maximum_location_width)
#define search_matches                 (active_editor_context->buffer_state->search_matches)
#define search_selected_index          (active_editor_context->buffer_state->search_selected_index)
#define search_list_scroll             (active_editor_context->buffer_state->search_list_scroll)
#define search_query_from_selection    (active_editor_context->buffer_state->search_query_from_selection)
#define find_in_buffers_saved_position (active_editor_context->buffer_state->find_in_buffers_saved_position)
#define next_save_temporary_file_id    (active_editor_context->buffer_state->next_save_temporary_file_id)
#define last_save_error_number         (active_editor_context->buffer_state->last_save_error_number)
#define error_dialog_title             (active_editor_context->buffer_state->error_dialog_title)
#define error_dialog_message           (active_editor_context->buffer_state->error_dialog_message)
#define error_dialog_target            (active_editor_context->buffer_state->error_dialog_target)
#define error_dialog_detail            (active_editor_context->buffer_state->error_dialog_detail)
#define save_all_failure_count         (active_editor_context->buffer_state->save_all_failure_count)
#define save_all_first_failed_name     (active_editor_context->buffer_state->save_all_first_failed_name)
#define save_all_first_failed_reason   (active_editor_context->buffer_state->save_all_first_failed_reason)

u64 allocate_buffer_id(void) {
    return next_buffer_id++;
}

void free_buffer_git_state(Buffer *buffer);
void mark_buffer_git_diff_dirty(Buffer *buffer);
void schedule_buffer_git_refresh(Buffer *buffer);
void ensure_buffer_git_diff_up_to_date(Buffer *buffer);
void append_git_watch_paths(Array_String *watched_paths);
bool refresh_git_for_external_changes(void);
bool format_buffer_git_info(Buffer *buffer, char *output, int output_capacity);

bool view_state_has_cursor_on_line(const View_Buffer_State *view_state, int line_index);
Array_Cursor_State clone_cursor_state_array(const Array_Cursor_State *source);
void clear_extra_cursors(View_Buffer_State *view_state);
void normalize_and_merge_cursors(const Buffer *buffer, View_Buffer_State *view_state);
void reset_cursor_preferred_columns(View_Buffer_State *view_state);
void free_edit_history(Buffer *buffer);
void record_and_apply_edit(Buffer *buffer, View_Buffer_State *view_state, int start_x, int start_y, String old_text, String new_text, int cursor_x_before, int cursor_y_before, int cursor_x_after, int cursor_y_after, Batch_Kind kind, int next_batch_x, int next_batch_y, bool join_previous_group);
void update_find_list_matches(void);
void update_search_counts(Buffer *buffer, int active_x, int active_y);
void start_find_in_buffers_search(void);
int find_previous_token_index(String line, int cursor_x);
int find_next_token_index(String line, int cursor_x);

void dialog_scroll_reset(Dialog_Scroll_State *scroll_state) {
    if (!scroll_state) return;

    scroll_state->position                 = 0.0;
    scroll_state->target_position          = 0.0;
    scroll_state->last_update_milliseconds = 0;
    scroll_state->manual_scroll            = false;
    scroll_state->animating                = false;
}

void dialog_scroll_follow_selection(Dialog_Scroll_State *scroll_state) {
    if (!scroll_state) return;

    scroll_state->manual_scroll   = false;
    scroll_state->animating       = false;
    scroll_state->target_position = scroll_state->position;
}

void renderer_set_clipboard(String text);
bool renderer_get_clipboard(Allocator allocator, String *output_text);

void set_clipboard_text(String text) {
    String copy = string_clone(text);

    string_free(&clipboard);

    clipboard = copy;

    bool wrote_system_clipboard = platform_clipboard_set_text(clipboard);

    if (!wrote_system_clipboard || platform_is_remote_terminal_session()) {
        renderer_set_clipboard(clipboard);
    }
}

String normalize_pasted_line_endings_temporary(String text) {
    if (text.count == 0) return (String) { 0 };

    if (memchr(text.data, '\r', (size_t)text.count) == NULL && memchr(text.data, '\0', (size_t)text.count) == NULL) {
        return text;
    }

    String normalized = string_new_with_capacity_and_allocator(text.count, temporary_allocator);

    for (int i = 0; i < text.count; i++) {
        u8 byte = text.data[i];

        if (byte == '\0') continue;

        if (byte == '\r') {
            string_append_byte(&normalized, '\n');

            if (i + 1 < text.count && text.data[i + 1] == '\n') {
                i += 1;
            }

            continue;
        }

        string_append_byte(&normalized, byte);
    }

    return normalized;
}

String get_clipboard_text_temporary(void) {
    String system_text = { 0 };

    if (platform_clipboard_get_text(temporary_allocator, &system_text)) {
        return system_text;
    }

    if (renderer_get_clipboard(temporary_allocator, &system_text)) {
        return system_text;
    }

    return clipboard;
}

bool strings_equal(String left, String right) {
    if (left.count != right.count) return false;
    if (left.count == 0)           return true;

    return memcmp(left.data, right.data, (size_t)left.count) == 0;
}

void prepare_saved_search_list_position(Saved_Search_List_Position *saved, String current_query, bool allow_restore) {
    saved->restore_pending = allow_restore && current_query.count > 0 && strings_equal(current_query, saved->query);
}

void save_search_list_position(Saved_Search_List_Position *saved, String current_query, int selected_index, const Dialog_Scroll_State *scroll_state) {
    if (current_query.count == 0) {
        saved->query.count     = 0;
        saved->selected_index  = 0;
        saved->scroll_position = 0.0;
        saved->manual_scroll   = false;
        saved->restore_pending = false;

        return;
    }

    if (!saved->restore_pending) {
        if (!strings_equal(saved->query, current_query)) {
            string_free(&saved->query);
            saved->query = string_clone(current_query);
        }

        float64 effective_scroll = 0.0;

        if (scroll_state != NULL) {
            effective_scroll = scroll_state->animating ? scroll_state->target_position : scroll_state->position;
        }

        saved->selected_index  = MAX(0, selected_index);
        saved->scroll_position = MAX(0.0, effective_scroll);
        saved->manual_scroll   = (scroll_state != NULL) ? scroll_state->manual_scroll : false;
    }

    saved->restore_pending = false;
}

void apply_saved_search_list_position(Saved_Search_List_Position *saved, int match_count, bool is_final, int *output_selected_index, Dialog_Scroll_State *output_scroll_state) {
    if (match_count <= 0) {
        *output_selected_index = -1;

        dialog_scroll_reset(output_scroll_state);

        if (is_final) {
            saved->restore_pending = false;
        }

        return;
    }

    if (saved->restore_pending) {
        *output_selected_index = MIN(MAX(0, saved->selected_index), match_count - 1);

        if (output_scroll_state != NULL) {
            output_scroll_state->position                 = MAX(0.0, saved->scroll_position);
            output_scroll_state->target_position          = output_scroll_state->position;
            output_scroll_state->last_update_milliseconds = 0;
            output_scroll_state->manual_scroll            = saved->manual_scroll;
            output_scroll_state->animating                = false;
        }

        if (is_final) {
            saved->restore_pending = false;
        }

        return;
    }

    *output_selected_index = 0;

    dialog_scroll_reset(output_scroll_state);
}

void free_view_buffer_state(View_Buffer_State *view_state) {
    if (!view_state) return;

    array_cursor_state_free(&view_state->extra_cursors);
    free(view_state->wrap_row_cache.prefix_visual_rows);
    view_state->wrap_row_cache = (Wrap_Row_Cache) { 0 };
}

void clear_view_buffer_stack(View *view) {
    if (!view) return;

    for (int i = 0; i < view->buffer_stack.count; i++) {
        free_view_buffer_state(&view->buffer_stack.data[i]);
    }

    view->buffer_stack.count = 0;
}

void free_view(View *view) {
    if (!view) return;

    clear_view_buffer_stack(view);
    array_view_buffer_state_free(&view->buffer_stack);
}

int get_buffer_index(const Buffer *buffer) {
    if (!buffer || buffers.count <= 0) return -1;
    if (buffer < buffers.data || buffer >= buffers.data + buffers.count) return -1;

    return (int)(buffer - buffers.data);
}

View_Buffer_State *find_view_buffer_state(View *view, int buffer_index) {
    if (!view) return NULL;

    for (int i = 0; i < view->buffer_stack.count; i++) {
        if (view->buffer_stack.data[i].buffer_index == buffer_index) {
            return &view->buffer_stack.data[i];
        }
    }

    return NULL;
}

const View_Buffer_State *find_view_buffer_state_in_other_views(int buffer_index) {
    for (int view_index = 0; view_index < views.count; view_index++) {
        if (view_index == current_view) continue;

        View_Buffer_State *state = find_view_buffer_state(&views.data[view_index], buffer_index);

        if (state != NULL) {
            return state;
        }
    }

    return NULL;
}

View_Buffer_State make_initial_view_buffer_state(int buffer_index, const View_Buffer_State *source_state) {
    View_Buffer_State state = {
        .buffer_index = buffer_index,
    };

    if (source_state != NULL) {
        state.cursor_x            = source_state->cursor_x;
        state.cursor_y            = source_state->cursor_y;
        state.row_offset          = source_state->row_offset;
        state.wrap_offset         = source_state->wrap_offset;
        state.column_offset       = source_state->column_offset;
        state.manual_scroll       = source_state->manual_scroll;
        state.visual_row_fraction = source_state->visual_row_fraction;

        if (buffer_index >= 0 && buffer_index < buffers.count && buffers.data[buffer_index].lines.count > 0) {
            const Buffer *buffer = &buffers.data[buffer_index];

            state.cursor_y      = MIN(MAX(0, state.cursor_y), buffer->lines.count - 1);
            state.cursor_x      = clamp_utf8_byte_index(buffer->lines.data[state.cursor_y], state.cursor_x);
            state.row_offset    = MIN(MAX(0, state.row_offset), buffer->lines.count - 1);
            state.wrap_offset   = MAX(0, state.wrap_offset);
            state.column_offset = MAX(0, state.column_offset);
        }
    }

    return state;
}

View *ensure_current_view(void) {
    if (views.count == 0) {
        array_view_add(&views, (View) { 0 });
        current_view = 0;
    }

    assert(current_view >= 0 && current_view < views.count);

    return &views.data[current_view];
}

View *get_current_view(void) {
    return ensure_current_view();
}

void reset_views_if_buffers_empty(void) {
    if (buffers.count != 0) return;

    for (int i = 1; i < views.count; i++) {
        free_view(&views.data[i]);
    }

    if (views.count > 0) {
        views.count = 1;
        clear_view_buffer_stack(&views.data[0]);
    }

    current_view                = 0;
    next_untitled_number        = 1;
    buffer_dialog_entries.count = 0;
}

void get_view_bounds(int view_index, int *output_start_x, int *output_width) {
    if (views.count < 2 || window_width < 3) {
        *output_start_x = 0;
        *output_width   = window_width;
        return;
    }

    int left_width = (window_width - 1) / 2;

    if (view_index == 0) {
        *output_start_x = 0;
        *output_width   = left_width;
    } else {
        *output_start_x = left_width + 1;
        *output_width   = window_width - 1 - left_width;
    }
}

int get_current_view_width(void) {
    int start_x = 0;
    int width   = window_width;

    get_view_bounds(current_view, &start_x, &width);

    return width;
}

int get_view_content_height(void) {
    return MAX(1, window_height - 1);
}

int get_view_buffer_index(int view_index) {
    if (view_index >= 0 && view_index < views.count && views.data[view_index].buffer_stack.count > 0) {
        View *view = &views.data[view_index];
        return view->buffer_stack.data[view->buffer_stack.count - 1].buffer_index;
    }

    return current_buffer;
}

View_Buffer_State *get_view_buffer_state(int view_index) {
    assert(view_index >= 0 && view_index < views.count);

    View *view = &views.data[view_index];

    assert(view->buffer_stack.count > 0);

    return &view->buffer_stack.data[view->buffer_stack.count - 1];
}

View_Buffer_State *get_current_view_state(void) {
    View *view = ensure_current_view();

    assert(view->buffer_stack.count > 0);

    return &view->buffer_stack.data[view->buffer_stack.count - 1];
}

Buffer *get_view_buffer(int view_index) {
    int buffer_index = get_view_buffer_index(view_index);

    assert(buffer_index >= 0 && buffer_index < buffers.count);

    return &buffers.data[buffer_index];
}

bool view_contains_buffer(View *view, int buffer_index) {
    return find_view_buffer_state(view, buffer_index) != NULL;
}

bool is_buffer_open_in_other_view(int buffer_index) {
    for (int view_index = 0; view_index < views.count; view_index++) {
        if (view_index == current_view) continue;

        if (view_contains_buffer(&views.data[view_index], buffer_index)) {
            return true;
        }
    }

    return false;
}

void push_buffer_to_current_view(int buffer_index) {
    assert(buffer_index >= 0 && buffer_index < buffers.count);

    View *view         = ensure_current_view();
    int existing_index = -1;

    for (int i = view->buffer_stack.count - 1; i >= 0; i--) {
        if (view->buffer_stack.data[i].buffer_index == buffer_index) {
            existing_index = i;
            break;
        }
    }

    if (existing_index >= 0) {
        View_Buffer_State existing_state = view->buffer_stack.data[existing_index];

        array_view_buffer_state_remove(&view->buffer_stack, existing_index);
        array_view_buffer_state_add(&view->buffer_stack, existing_state);
    } else {
        const View_Buffer_State *other_state = find_view_buffer_state_in_other_views(buffer_index);
        View_Buffer_State initial_state      = make_initial_view_buffer_state(buffer_index, other_state);

        array_view_buffer_state_add(&view->buffer_stack, initial_state);
    }

    current_buffer = buffer_index;
}

void split_view(void) {
    ensure_current_view();

    if (buffers.count == 0) return;

    if (current_buffer >= 0 && current_buffer < buffers.count) {
        buffers.data[current_buffer].batch_kind = BATCH_NONE;
    }

    if (views.count == 1) {
        View_Buffer_State right_state = make_initial_view_buffer_state(current_buffer, get_current_view_state());
        View right_view               = { 0 };

        array_view_buffer_state_add(&right_view.buffer_stack, right_state);
        array_view_add(&views, right_view);

        current_view   = 1;
        current_buffer = views.data[1].buffer_stack.data[0].buffer_index;

        return;
    }

    View merged_view = views.data[current_view];

    for (int view_index = 0; view_index < views.count; view_index++) {
        if (view_index == current_view) continue;

        View *other_view = &views.data[view_index];

        for (int i = other_view->buffer_stack.count - 1; i >= 0; i--) {
            View_Buffer_State entry = other_view->buffer_stack.data[i];

            if (!view_contains_buffer(&merged_view, entry.buffer_index)) {
                array_view_buffer_state_insert(&merged_view.buffer_stack, entry, 0);
            } else {
                free_view_buffer_state(&entry);
            }
        }

        array_view_buffer_state_free(&other_view->buffer_stack);
    }

    views.data[0] = merged_view;
    views.count   = 1;
    current_view  = 0;

    if (views.data[0].buffer_stack.count > 0) {
        current_buffer = views.data[0].buffer_stack.data[views.data[0].buffer_stack.count - 1].buffer_index;
    }
}

void switch_view(void) {
    if (views.count < 2) return;

    if (buffers.count > 0 && current_buffer >= 0 && current_buffer < buffers.count) {
        buffers.data[current_buffer].batch_kind = BATCH_NONE;
    }

    current_view = (current_view + 1) % views.count;
    View *view   = &views.data[current_view];

    if (view->buffer_stack.count > 0) {
        current_buffer = view->buffer_stack.data[view->buffer_stack.count - 1].buffer_index;
    } else if (buffers.count > 0) {
        push_buffer_to_current_view(0);
    }
}

int find_view_at_screen_x(int screen_x) {
    if (views.count < 2 || window_width < 3) {
        return 0;
    }

    for (int view_index = 0; view_index < 2; view_index++) {
        int start_x = 0;
        int width   = 0;

        get_view_bounds(view_index, &start_x, &width);

        if (screen_x >= start_x && screen_x < start_x + width) {
            return view_index;
        }
    }

    return -1;
}

int find_subbytes_forward_case_insensitive(const u8 *haystack, int haystack_length, const u8 *needle, int needle_length, int start_at) {
    if (needle_length <= 0 || start_at < 0 || start_at + needle_length > haystack_length) return -1;

    int limit       = haystack_length - needle_length;
    char first_char = ascii_to_lower((char)needle[0]);

    for (int position = start_at; position <= limit; position++) {
        if (ascii_to_lower((char)haystack[position]) != first_char) continue;

        bool matched = true;

        for (int offset = 1; offset < needle_length; offset++) {
            if (ascii_to_lower((char)haystack[position + offset]) != ascii_to_lower((char)needle[offset])) {
                matched = false;
                break;
            }
        }

        if (matched) return position;
    }

    return -1;
}

void focus_view(int view_index) {
    if (view_index < 0 || view_index >= views.count || view_index == current_view) {
        return;
    }

    if (buffers.count > 0 && current_buffer >= 0 && current_buffer < buffers.count) {
        buffers.data[current_buffer].batch_kind = BATCH_NONE;
    }

    current_view = view_index;
    View *view   = &views.data[current_view];

    if (view->buffer_stack.count > 0) {
        current_buffer = view->buffer_stack.data[view->buffer_stack.count - 1].buffer_index;
    } else if (buffers.count > 0) {
        push_buffer_to_current_view(0);
    }
}

Buffer *get_current_buffer(void) {
    assert(buffers.count > 0);
    assert(current_buffer >= 0 && current_buffer < buffers.count);

    return &buffers.data[current_buffer];
}

s64 compute_buffer_byte_length(Buffer *buffer) {
    s64 newline_byte_count = (buffer->line_ending == LINE_ENDING_CRLF) ? 2 : 1;
    s64 byte_length        = (s64)MAX(0, buffer->lines.count - 1) * newline_byte_count;

    for (int i = 0; i < buffer->lines.count; i++) {
        byte_length += buffer->lines.data[i].count;
    }

    return byte_length;
}

void compute_buffer_content_hashes(Buffer *buffer, u64 *output_primary, u64 *output_secondary) {
    u64 primary   = UINT64_C(14695981039346656037);
    u64 secondary = UINT64_C(5381);

    for (int line_index = 0; line_index < buffer->lines.count; line_index++) {
        String line = buffer->lines.data[line_index];

        for (int i = 0; i < line.count; i++) {
            u64 byte = (u64)line.data[i];

            primary   = (primary ^ byte) * UINT64_C(1099511628211);
            secondary = ((secondary << 5) + secondary) ^ byte;
        }

        if (line_index + 1 < buffer->lines.count) {
            if (buffer->line_ending == LINE_ENDING_CRLF) {
                u64 carriage_return = (u64)'\r';

                primary   = (primary ^ carriage_return) * UINT64_C(1099511628211);
                secondary = ((secondary << 5) + secondary) ^ carriage_return;
            }

            u64 newline = (u64)'\n';

            primary     = (primary ^ newline) * UINT64_C(1099511628211);
            secondary   = ((secondary << 5) + secondary) ^ newline;
        }
    }

    *output_primary   = primary;
    *output_secondary = secondary;
}

void record_saved_buffer_state(Buffer *buffer) {
    buffer->saved_text_undo_count = buffer->text_undo_count;
    buffer->saved_line_count      = buffer->lines.count;
    buffer->saved_line_ending     = buffer->line_ending;
    buffer->total_byte_length     = compute_buffer_byte_length(buffer);
    buffer->saved_byte_length     = buffer->total_byte_length;

    compute_buffer_content_hashes(buffer, &buffer->saved_content_hash_primary, &buffer->saved_content_hash_secondary);

    buffer->dirty = false;
}

void begin_buffer_edit_batch(Buffer *buffer) {
    if (!buffer) return;
    buffer->edit_batch_depth += 1;
}

void update_buffer_dirty_state(Buffer *buffer);

void end_buffer_edit_batch(Buffer *buffer) {
    if (!buffer || buffer->edit_batch_depth <= 0) return;

    buffer->edit_batch_depth -= 1;

    if (buffer->edit_batch_depth == 0 && buffer->dirty_update_pending) {
        buffer->dirty_update_pending = false;
        update_buffer_dirty_state(buffer);
    }
}

void update_buffer_dirty_state(Buffer *buffer) {
    if (buffer->edit_batch_depth > 0) {
        buffer->dirty_update_pending = true;
        return;
    }

    if (buffer->deleted_on_disk) {
        buffer->dirty = true;
        return;
    }

    if (buffer->line_ending != buffer->saved_line_ending) {
        buffer->dirty = true;
        return;
    }

    if (buffer->text_undo_count == buffer->saved_text_undo_count) {
        buffer->dirty = false;
        return;
    }

    if (buffer->lines.count != buffer->saved_line_count) {
        buffer->dirty = true;
        return;
    }

    if (buffer->total_byte_length != buffer->saved_byte_length) {
        buffer->dirty = true;
        return;
    }

    u64 primary   = 0;
    u64 secondary = 0;

    compute_buffer_content_hashes(buffer, &primary, &secondary);

    buffer->dirty = (primary != buffer->saved_content_hash_primary || secondary != buffer->saved_content_hash_secondary);
}

bool get_buffer_insert_spaces(const Buffer *buffer) {
    if (settings.detect_indentation && buffer && buffer->has_detected_indentation) {
        return buffer->detected_insert_spaces;
    }

    return settings.insert_spaces;
}

int get_buffer_tab_width(const Buffer *buffer) {
    if (settings.detect_indentation && buffer && buffer->has_detected_indentation && buffer->detected_tab_width > 0) {
        return buffer->detected_tab_width;
    }

    return get_tab_width();
}

void detect_buffer_indentation(Buffer *buffer) {
    if (!buffer) return;

    buffer->has_detected_indentation = false;
    buffer->detected_insert_spaces   = false;
    buffer->detected_tab_width       = 0;

    int tab_indented_lines       = 0;
    int space_indented_lines     = 0;
    int previous_space_indent    = 0;
    int upward_votes[9]          = { 0 };
    int leading_space_counts[17] = { 0 };
    int maximum_lines            = MIN(buffer->lines.count, 1000);

    for (int line_index = 0; line_index < maximum_lines; line_index++) {
        String line      = buffer->lines.data[line_index];
        int indent_bytes = 0;

        while (indent_bytes < line.count && (line.data[indent_bytes] == ' ' || line.data[indent_bytes] == '\t')) {
            indent_bytes += 1;
        }

        if (indent_bytes == line.count) {
            continue;
        }

        if (line.data[0] == '\t') {
            tab_indented_lines    += 1;
            previous_space_indent  = 0;
            continue;
        }

        if (line.data[0] == ' ') {
            int space_count = 0;

            while (space_count < line.count && line.data[space_count] == ' ') {
                space_count += 1;
            }

            if (space_count < line.count && (line.data[space_count] == '\t' || line.data[space_count] == '*')) {
                continue;
            }

            if (space_count >= 2) {
                space_indented_lines += 1;

                if (space_count > previous_space_indent) {
                    int delta = space_count - previous_space_indent;

                    if (delta >= 2 && delta <= 8) {
                        upward_votes[delta] += 1;
                    }
                }

                if (space_count <= 16) {
                    leading_space_counts[space_count] += 1;
                }

                previous_space_indent = space_count;
            }
            continue;
        }

        previous_space_indent = 0;
    }

    if (tab_indented_lines == 0 && space_indented_lines == 0) {
        return;
    }

    buffer->has_detected_indentation = true;

    if (tab_indented_lines >= space_indented_lines) {
        buffer->detected_insert_spaces = false;
        buffer->detected_tab_width     = 0;
        return;
    }

    static const int candidate_widths[] = { 4, 2, 8, 3, 6, 5, 7 };
    int candidate_count                 = (int)(sizeof(candidate_widths) / sizeof(candidate_widths[0]));
    int best_width                      = 0;
    int best_votes                      = 0;

    for (int i = 0; i < candidate_count; i++) {
        int width = candidate_widths[i];

        if (upward_votes[width] > best_votes) {
            best_votes = upward_votes[width];
            best_width = width;
        }
    }

    if (best_width == 0) {
        for (int i = 0; i < candidate_count; i++) {
            int width = candidate_widths[i];

            if (leading_space_counts[width] > best_votes) {
                best_votes = leading_space_counts[width];
                best_width = width;
            }
        }
    }

    if (best_width == 0) {
        best_width = get_tab_width();
    }

    buffer->detected_insert_spaces = true;
    buffer->detected_tab_width     = best_width;
}

void new_buffer(void) {
    reset_views_if_buffers_empty();

    Array_String lines = array_string_new();

    array_string_add(&lines, string_new());

    array_buffer_add(&buffers, (Buffer) {
        .id              = allocate_buffer_id(),
        .lines           = lines,
        .untitled_number = next_untitled_number++,
    });

    record_saved_buffer_state(&buffers.data[buffers.count - 1]);
    push_buffer_to_current_view(buffers.count - 1);
}

void record_buffer_disk_state(Buffer *buffer) {
    if (!buffer) return;

    if (buffer->filename.count == 0) {
        buffer->has_disk_state                 = false;
        buffer->deleted_on_disk                = false;
        buffer->externally_modified            = false;
        buffer->disk_byte_size                 = 0;
        buffer->disk_modified_time_seconds     = 0;
        buffer->disk_modified_time_nanoseconds = 0;
        buffer->disk_device_id                 = 0;
        buffer->disk_inode_number              = 0;
        return;
    }

    char *cstring                       = to_cstring_with_allocator(buffer->filename, temporary_allocator);
    Platform_File_Info file_information = platform_get_file_info(cstring);

    if (!file_information.exists) {
        buffer->has_disk_state                 = false;
        buffer->deleted_on_disk                = false;
        buffer->externally_modified            = false;
        buffer->disk_byte_size                 = 0;
        buffer->disk_modified_time_seconds     = 0;
        buffer->disk_modified_time_nanoseconds = 0;
        buffer->disk_device_id                 = 0;
        buffer->disk_inode_number              = 0;
        return;
    }

    buffer->has_disk_state                 = true;
    buffer->deleted_on_disk                = false;
    buffer->externally_modified            = false;
    buffer->disk_byte_size                 = file_information.byte_size;
    buffer->disk_modified_time_seconds     = file_information.modified_time_seconds;
    buffer->disk_modified_time_nanoseconds = file_information.modified_time_nanoseconds;
    buffer->disk_device_id                 = file_information.device_id;
    buffer->disk_inode_number              = file_information.inode_number;
}

void sync_open_buffer_file_watches(void) {
    if (!active_editor_context->enable_file_watcher) return;

    Array_String watched_paths = array_string_new_with_allocator(temporary_allocator);

    for (int i = 0; i < buffers.count; i++) {
        if (buffers.data[i].filename.count > 0) {
            array_string_add(&watched_paths, buffers.data[i].filename);
        }
    }

    append_git_watch_paths(&watched_paths);

    platform_file_watcher_sync_paths(watched_paths.data, watched_paths.count);
}

Array_String build_borrowed_lines_from_content(String content, Line_Ending *output_line_ending) {
    Array_String lines = array_string_new();

    if (content.count == 0) {
        if (output_line_ending != NULL) {
            *output_line_ending = LINE_ENDING_LF;
        }

        array_string_add(&lines, (String) { .flags = STRING_BORROWED });
        return lines;
    }

    int line_count = 1;
    int position   = 0;

    while (position < content.count) {
        u8 *match = memchr(content.data + position, '\n', (size_t)(content.count - position));

        if (!match) break;

        line_count += 1;
        position    = (int)(match - content.data) + 1;
    }

    array_string_ensure_capacity(&lines, line_count);

    int crlf_count = 0;
    int lf_count   = 0;
    int line_start = 0;

    while (line_start < content.count) {
        u8 *match = memchr(content.data + line_start, '\n', (size_t)(content.count - line_start));

        if (!match) break;

        int line_end    = (int)(match - content.data);
        int line_length = line_end - line_start;

        if (line_length > 0 && content.data[line_end - 1] == '\r') {
            line_length -= 1;
            crlf_count  += 1;
        } else {
            lf_count += 1;
        }

        String line = (line_length > 0) ? (String) { .data = content.data + line_start, .count = line_length, .flags = STRING_BORROWED } : (String) { .flags = STRING_BORROWED };

        array_string_add(&lines, line);

        line_start = line_end + 1;
    }

    int trailing_length = content.count - line_start;
    String last_line    = (trailing_length > 0) ? (String) { .data = content.data + line_start, .count = trailing_length, .flags = STRING_BORROWED } : (String) { .flags = STRING_BORROWED };

    array_string_add(&lines, last_line);

    if (output_line_ending != NULL) {
        *output_line_ending = (crlf_count > 0 && crlf_count >= lf_count) ? LINE_ENDING_CRLF : LINE_ENDING_LF;
    }

    return lines;
}

void ensure_line_owned(String *line) {
    if (line->flags & STRING_BORROWED) {
        *line = string_clone(*line);
    }
}

int count_borrowed_buffer_lines(const Array_String *lines) {
    int count = 0;

    for (int i = 0; i < lines->count; i++) {
        if (lines->data[i].flags & STRING_BORROWED) {
            count += 1;
        }
    }

    return count;
}

Platform_File_Read_Status new_buffer_from_file(String filename, int *output_error_number) {
    if (output_error_number != NULL) {
        *output_error_number = 0;
    }

    reset_views_if_buffers_empty();

    Read_Entire_File_Result result = read_text_file(filename);

    if (result.error) {
        if (output_error_number != NULL) {
            *output_error_number = result.error_number;
        }

        return result.status;
    }

    Line_Ending detected_line_ending = LINE_ENDING_LF;
    Array_String lines               = build_borrowed_lines_from_content(result.content, &detected_line_ending);

    Buffer buffer = {
        .id                  = allocate_buffer_id(),
        .lines               = lines,
        .raw_content         = result.content,
        .borrowed_line_count = count_borrowed_buffer_lines(&lines),
        .filename            = string_clone(filename),
        .line_ending         = detected_line_ending,
    };

    array_buffer_add(&buffers, buffer);

    Buffer *loaded = &buffers.data[buffers.count - 1];

    record_saved_buffer_state(loaded);
    record_buffer_disk_state(loaded);
    detect_buffer_indentation(loaded);
    push_buffer_to_current_view(buffers.count - 1);
    schedule_buffer_git_refresh(loaded);
    sync_open_buffer_file_watches();

    return PLATFORM_FILE_READ_OK;
}

void format_buffer_display_name(Buffer *buffer, char *output, int output_capacity) {
    if (output_capacity <= 0) return;

    if (buffer->filename.count > 0) {
        snprintf(output, (size_t)output_capacity, "%.*s", buffer->filename.count, (const char *)buffer->filename.data);
    } else if (buffer->untitled_number > 0) {
        snprintf(output, (size_t)output_capacity, "Untitled %d", buffer->untitled_number);
    } else {
        snprintf(output, (size_t)output_capacity, "Untitled");
    }
}

#define FUZZY_MAXIMUM_DYNAMIC_QUERY   64
#define FUZZY_MAXIMUM_DYNAMIC_TEXT    512
#define FUZZY_SCORE_NEGATIVE_INFINITY (-1000000000)

bool buffer_matches_disk_bytes(const Buffer *buffer, const u8 *bytes, int byte_count) {
    if (!buffer)                  return false;
    if (buffer->lines.count == 0) return byte_count == 0;

    int offset = 0;

    for (int i = 0; i < buffer->lines.count; i++) {
        String line = buffer->lines.data[i];

        if (offset + line.count > byte_count) return false;

        if (line.count > 0 && memcmp(bytes + offset, line.data, (size_t)line.count) != 0) {
            return false;
        }

        offset += line.count;

        if (i + 1 < buffer->lines.count) {
            if (buffer->line_ending == LINE_ENDING_CRLF) {
                if (offset + 1 >= byte_count || bytes[offset] != '\r' || bytes[offset + 1] != '\n') return false;
                offset += 2;
            } else {
                if (offset >= byte_count || bytes[offset] != '\n') return false;
                offset += 1;
            }
        }
    }

    return offset == byte_count;
}

bool reload_buffer_from_disk_with_status(Buffer *buffer, Platform_File_Read_Status *output_status, int *output_error_number) {
    if (output_status != NULL) {
        *output_status = PLATFORM_FILE_READ_ERROR;
    }

    if (output_error_number != NULL) {
        *output_error_number = 0;
    }

    if (!buffer || buffer->filename.count == 0) return false;

    Read_Entire_File_Result result = read_text_file(buffer->filename);

    if (result.error) {
        if (output_status != NULL) {
            *output_status = result.status;
        }

        if (output_error_number != NULL) {
            *output_error_number = result.error_number;
        }

        return false;
    }

    String content                   = result.content;
    Line_Ending detected_line_ending = LINE_ENDING_LF;
    Array_String new_lines           = build_borrowed_lines_from_content(content, &detected_line_ending);

    free_edit_history(buffer);

    for (int i = 0; i < buffer->lines.count; i++) {
        string_free(&buffer->lines.data[i]);
    }

    array_string_free(&buffer->lines);
    string_free(&buffer->raw_content);

    buffer->lines                    = new_lines;
    buffer->raw_content              = content;
    buffer->line_ending              = detected_line_ending;
    buffer->undo_count               = 0;
    buffer->text_undo_count          = 0;
    buffer->batch_kind               = BATCH_NONE;
    buffer->syntax_valid_line_count  = 0;
    buffer->syntax_dirty_start_line  = 0;
    buffer->syntax_dirty_end_line    = 0;
    buffer->syntax_has_dirty_range   = false;
    buffer->syntax_detection_cached  = false;
    buffer->cached_syntax_definition = NULL;
    buffer->detected_syntax_definition = NULL;
    buffer->edit_version            += 1;

    buffer->borrowed_line_count = count_borrowed_buffer_lines(&buffer->lines);

    int buffer_index = get_buffer_index(buffer);

    if (buffer_index >= 0) {
        for (int view_index = 0; view_index < views.count; view_index++) {
            View *view = &views.data[view_index];

            for (int entry_index = 0; entry_index < view->buffer_stack.count; entry_index++) {
                View_Buffer_State *view_state = &view->buffer_stack.data[entry_index];

                if (view_state->buffer_index != buffer_index) continue;

                view_state->has_selection = false;

                clear_extra_cursors(view_state);
                reset_cursor_preferred_columns(view_state);

                view_state->cursor_y      = MIN(MAX(0, view_state->cursor_y), buffer->lines.count - 1);
                view_state->cursor_x      = clamp_utf8_byte_index(buffer->lines.data[view_state->cursor_y], view_state->cursor_x);
                view_state->row_offset    = MIN(MAX(0, view_state->row_offset), buffer->lines.count - 1);
                view_state->wrap_offset   = 0;
                view_state->column_offset = MAX(0, view_state->column_offset);
            }
        }
    }

    record_saved_buffer_state(buffer);
    record_buffer_disk_state(buffer);
    detect_buffer_indentation(buffer);
    schedule_buffer_git_refresh(buffer);

    if (buffers.count > 0) {
        if (buffer == get_current_buffer() && editor_mode == MODE_FIND_LIST) {
            update_find_list_matches();
        } else if (buffer == get_current_buffer() && editor_mode == MODE_FIND) {
            search_origin_y = MIN(MAX(0, search_origin_y), buffer->lines.count - 1);
            search_origin_x = clamp_utf8_byte_index(buffer->lines.data[search_origin_y], search_origin_x);
            update_search_counts(buffer, get_current_view_state()->cursor_x, get_current_view_state()->cursor_y);
        } else if (editor_mode == MODE_FIND_IN_BUFFERS) {
            start_find_in_buffers_search();
        }
    }

    if (output_status != NULL) {
        *output_status = PLATFORM_FILE_READ_OK;
    }

    return true;
}

bool reload_buffer_from_disk(Buffer *buffer) {
    return reload_buffer_from_disk_with_status(buffer, NULL, NULL);
}

void open_file_open_error_dialog(String display_name, Platform_File_Read_Status status, int error_number);

void reload_current_buffer(void) {
    if (buffers.count == 0) return;

    Buffer *buffer = get_current_buffer();

    if (buffer->filename.count == 0) return;

    Platform_File_Read_Status status = PLATFORM_FILE_READ_OK;
    int error_number                 = 0;

    if (!reload_buffer_from_disk_with_status(buffer, &status, &error_number)) {
        open_file_open_error_dialog(buffer->filename, status, error_number);
    }
}

bool check_buffer_external_disk_state(Buffer *buffer) {
    if (!buffer || buffer->filename.count == 0) return false;

    char *cstring                       = to_cstring_with_allocator(buffer->filename, temporary_allocator);
    Platform_File_Info file_information = platform_get_file_info(cstring);

    if (!file_information.exists) {
        if (!buffer->has_disk_state) {
            bool state_changed = buffer->deleted_on_disk || buffer->externally_modified;

            buffer->deleted_on_disk     = false;
            buffer->externally_modified = false;

            return state_changed;
        }

        bool state_changed = !buffer->deleted_on_disk || buffer->externally_modified || !buffer->dirty;

        buffer->deleted_on_disk     = true;
        buffer->externally_modified = false;
        buffer->dirty               = true;

        return state_changed;
    }

    bool state_changed = false;

    if (buffer->deleted_on_disk) {
        buffer->deleted_on_disk = false;

        update_buffer_dirty_state(buffer);

        state_changed = true;
    }

    if (buffer->has_disk_state && file_information.byte_size == buffer->disk_byte_size && file_information.modified_time_seconds == buffer->disk_modified_time_seconds && file_information.modified_time_nanoseconds == buffer->disk_modified_time_nanoseconds && file_information.device_id == buffer->disk_device_id && file_information.inode_number == buffer->disk_inode_number) {
        return state_changed;
    }

    Read_Entire_File_Result disk_read = read_text_file_with_allocator(buffer->filename, temporary_allocator);

    if (disk_read.status == PLATFORM_FILE_READ_BINARY) {
        if (!buffer->externally_modified) {
            buffer->externally_modified = true;
            state_changed               = true;
        }

        return state_changed;
    }

    if (disk_read.error) {
        return state_changed;
    }

    if (buffer_matches_disk_bytes(buffer, disk_read.content.data, disk_read.content.count)) {
        record_buffer_disk_state(buffer);
        return state_changed;
    }

    if (!buffer->dirty) {
        if (reload_buffer_from_disk(buffer)) {
            state_changed = true;
        }
    } else if (!buffer->externally_modified) {
        buffer->externally_modified = true;
        state_changed               = true;
    }

    return state_changed;
}

bool poll_external_file_changes(void) {
    if (!platform_file_watcher_consume_events()) return false;

    bool changed = false;

    for (int i = 0; i < buffers.count; i++) {
        if (check_buffer_external_disk_state(&buffers.data[i])) {
            changed = true;
        }
    }

    if (refresh_git_for_external_changes()) {
        changed = true;
    }

    sync_open_buffer_file_watches();

    return changed;
}

void cursor_collapse_empty_selection(Cursor_State *cursor);
void collapse_empty_selection(View_Buffer_State *view_state);

View_Buffer_State *find_preferred_view_buffer_state_for_buffer(const Buffer *buffer) {
    int buffer_index = get_buffer_index(buffer);

    if (buffer_index < 0) return NULL;

    if (current_view >= 0 && current_view < views.count) {
        View_Buffer_State *active_state = find_view_buffer_state(&views.data[current_view], buffer_index);

        if (active_state != NULL) {
            return active_state;
        }
    }

    for (int view_index = 0; view_index < views.count; view_index++) {
        View_Buffer_State *state = find_view_buffer_state(&views.data[view_index], buffer_index);

        if (state != NULL) {
            return state;
        }
    }

    return NULL;
}

void trim_buffer_trailing_whitespace_for_save(Buffer *buffer) {
    if (!buffer || buffer->lines.count <= 0) return;
    if (settings.trim_trailing_whitespace_on_save == TRIM_TRAILING_WHITESPACE_OFF) return;

    View_Buffer_State *view_state     = find_preferred_view_buffer_state_for_buffer(buffer);
    bool skip_cursor_lines            = (settings.trim_trailing_whitespace_on_save == TRIM_TRAILING_WHITESPACE_EXCEPT_CURSOR_LINE) && (view_state != NULL);
    int cursor_x_before               = view_state ? view_state->cursor_x : 0;
    int cursor_y_before               = view_state ? view_state->cursor_y : 0;
    bool had_selection                = view_state ? view_state->has_selection : false;
    int anchor_x_before               = view_state ? view_state->selection_anchor_x : 0;
    int anchor_y_before               = view_state ? view_state->selection_anchor_y : 0;
    int vertical_direction_before     = view_state ? view_state->vertical_cursor_direction : 0;
    int vertical_steps_before         = view_state ? view_state->vertical_cursor_steps : 0;
    bool manual_scroll_before         = view_state ? view_state->manual_scroll : false;
    Array_Cursor_State extra_before   = { 0 };
    int first_operation_index         = -1;

    begin_buffer_edit_batch(buffer);

    for (int line_index = 0; line_index < buffer->lines.count; line_index++) {
        if (skip_cursor_lines && view_state_has_cursor_on_line(view_state, line_index)) {
            continue;
        }

        String line     = buffer->lines.data[line_index];
        int content_end = line.count;

        if (content_end > 0 && line.data[content_end - 1] == '\r') {
            content_end -= 1;
        }

        int trimmed_end = content_end;

        while (trimmed_end > 0 && (line.data[trimmed_end - 1] == ' ' || line.data[trimmed_end - 1] == '\t')) {
            trimmed_end -= 1;
        }

        if (trimmed_end == content_end) continue;

        if (first_operation_index < 0 && view_state != NULL) {
            extra_before = clone_cursor_state_array(&view_state->extra_cursors);
        }

        String old_text = string_clone(slice(line, trimmed_end, content_end - trimmed_end));
        bool join_group = (first_operation_index >= 0);

        record_and_apply_edit(buffer, view_state, trimmed_end, line_index, old_text, (String) { 0 }, cursor_x_before, cursor_y_before, cursor_x_before, cursor_y_before, BATCH_NONE, 0, 0, join_group);

        if (first_operation_index < 0 && buffer->undo_count > 0) {
            first_operation_index = buffer->undo_count - 1;
        }
    }

    end_buffer_edit_batch(buffer);

    if (first_operation_index < 0) return;

    if (view_state == NULL) {
        array_cursor_state_free(&extra_before);
        return;
    }

    int primary_line_length = buffer->lines.data[MIN(MAX(0, cursor_y_before), buffer->lines.count - 1)].count;
    view_state->cursor_x    = MIN(cursor_x_before, primary_line_length);
    view_state->cursor_y    = cursor_y_before;

    if (had_selection) {
        int anchor_line_length         = buffer->lines.data[MIN(MAX(0, anchor_y_before), buffer->lines.count - 1)].count;
        view_state->has_selection      = true;
        view_state->selection_anchor_x = MIN(anchor_x_before, anchor_line_length);
        view_state->selection_anchor_y = anchor_y_before;
        collapse_empty_selection(view_state);
    }

    for (int i = 0; i < view_state->extra_cursors.count; i++) {
        Cursor_State *extra = &view_state->extra_cursors.data[i];
        int line_length     = buffer->lines.data[MIN(MAX(0, extra->y), buffer->lines.count - 1)].count;
        extra->x            = MIN(extra->x, line_length);

        if (extra->has_selection) {
            int anchor_line_length    = buffer->lines.data[MIN(MAX(0, extra->selection_anchor_y), buffer->lines.count - 1)].count;
            extra->selection_anchor_x = MIN(extra->selection_anchor_x, anchor_line_length);
            cursor_collapse_empty_selection(extra);
        }
    }

    normalize_and_merge_cursors(buffer, view_state);

    view_state->manual_scroll = manual_scroll_before;

    if (buffer->undo_count > 0) {
        Edit_Operation *first                   = &buffer->history.data[first_operation_index];
        first->extra_cursors_before             = extra_before;
        first->vertical_cursor_direction_before = vertical_direction_before;
        first->vertical_cursor_steps_before     = vertical_steps_before;

        Edit_Operation *last                    = &buffer->history.data[buffer->undo_count - 1];
        last->cursor_x_after                    = view_state->cursor_x;
        last->cursor_y_after                    = view_state->cursor_y;

        array_cursor_state_free(&last->extra_cursors_after);

        last->extra_cursors_after               = clone_cursor_state_array(&view_state->extra_cursors);
        last->vertical_cursor_direction_after   = view_state->vertical_cursor_direction;
        last->vertical_cursor_steps_after       = view_state->vertical_cursor_steps;
    } else {
        array_cursor_state_free(&extra_before);
    }
}

int compute_trimmed_line_length_for_save(const Buffer *buffer, const View_Buffer_State *view_state, int line_index, String line) {
    if (settings.trim_trailing_whitespace_on_save == TRIM_TRAILING_WHITESPACE_OFF) {
        return line.count;
    }

    bool skip_cursor_lines = (settings.trim_trailing_whitespace_on_save == TRIM_TRAILING_WHITESPACE_EXCEPT_CURSOR_LINE) && (view_state != NULL);

    if (skip_cursor_lines && view_state_has_cursor_on_line(view_state, line_index)) {
        return line.count;
    }

    int content_end = line.count;

    if (content_end > 0 && line.data[content_end - 1] == '\r') {
        content_end -= 1;
    }

    int trimmed_end = content_end;

    while (trimmed_end > 0 && (line.data[trimmed_end - 1] == ' ' || line.data[trimmed_end - 1] == '\t')) {
        trimmed_end -= 1;
    }

    UNUSED(buffer);
    return trimmed_end;
}

bool save_buffer_to_disk(Buffer *buffer) {
    last_save_error_number = 0;

    if (!buffer || buffer->filename.count == 0) {
        return false;
    }

    char *target_cstring  = to_cstring_with_allocator(buffer->filename, temporary_allocator);
    char *resolved_target = target_cstring;

    if (platform_is_symbolic_link(target_cstring)) {
        String canonical_path = platform_resolve_canonical_path(buffer->filename, temporary_allocator);

        if (canonical_path.count > 0) {
            resolved_target = to_cstring_with_allocator(canonical_path, temporary_allocator);
        }
    }

    Platform_Atomic_File_Writer writer = { 0 };
    int error_number                   = 0;

    if (!platform_atomic_file_writer_begin(&writer, resolved_target, true, &error_number)) {
        last_save_error_number = error_number;
        return false;
    }

    View_Buffer_State *view_state = find_preferred_view_buffer_state_for_buffer(buffer);
    const char *line_ending_bytes = (buffer->line_ending == LINE_ENDING_CRLF) ? "\r\n" : "\n";
    s64 line_ending_length        = (buffer->line_ending == LINE_ENDING_CRLF) ? 2 : 1;
    bool write_ok                 = true;

    for (int i = 0; i < buffer->lines.count; i++) {
        String line     = buffer->lines.data[i];
        int write_count = compute_trimmed_line_length_for_save(buffer, view_state, i, line);

        if (write_count > 0) {
            if (!platform_atomic_file_writer_write(&writer, line.data, (s64)write_count, &error_number)) {
                last_save_error_number = error_number;
                write_ok               = false;
                break;
            }
        }

        if (i + 1 < buffer->lines.count) {
            if (!platform_atomic_file_writer_write(&writer, line_ending_bytes, line_ending_length, &error_number)) {
                last_save_error_number = error_number;
                write_ok               = false;
                break;
            }
        }
    }

    if (!write_ok) {
        platform_atomic_file_writer_abort(&writer);
        return false;
    }

    if (!platform_atomic_file_writer_commit(&writer, &error_number)) {
        last_save_error_number = error_number;
        return false;
    }

    trim_buffer_trailing_whitespace_for_save(buffer);
    record_saved_buffer_state(buffer);
    record_buffer_disk_state(buffer);

    buffer->batch_kind = BATCH_NONE;

    if (!buffer->git.in_repository || buffer->git.status != GIT_FILE_STATUS_TRACKED) {
        schedule_buffer_git_refresh(buffer);
    }

    sync_open_buffer_file_watches();

    return true;
}

bool save(void) {
    return save_buffer_to_disk(get_current_buffer());
}

void toggle_current_buffer_line_ending(void) {
    if (buffers.count == 0) return;

    Buffer *buffer      = get_current_buffer();
    buffer->line_ending = (buffer->line_ending == LINE_ENDING_CRLF) ? LINE_ENDING_LF : LINE_ENDING_CRLF;

    update_buffer_dirty_state(buffer);
}

bool has_unsaved_changes(void) {
    for (int i = 0; i < buffers.count; i++) {
        if (buffers.data[i].dirty) return true;
    }

    return false;
}

const char *get_save_error_reason(int error_number) {
    if (error_number != 0) {
        const char *reason = strerror(error_number);

        if (reason != NULL && reason[0] != '\0') {
            return reason;
        }
    }

    return "Could not write file";
}

void reset_save_all_flags(void) {
    for (int i = 0; i < buffers.count; i++) {
        buffers.data[i].save_all_handled = false;
    }
}

void reset_save_all_failures(void) {
    save_all_failure_count          = 0;
    save_all_first_failed_name[0]   = '\0';
    save_all_first_failed_reason[0] = '\0';
}

void record_save_all_failure(Buffer *buffer, int error_number) {
    if (save_all_failure_count == 0) {
        format_buffer_display_name(buffer, save_all_first_failed_name, (int)sizeof(save_all_first_failed_name));
        snprintf(save_all_first_failed_reason, sizeof(save_all_first_failed_reason), "%s", get_save_error_reason(error_number));
    }

    save_all_failure_count += 1;
}

void open_single_save_error_dialog(Buffer *buffer, int error_number) {
    snprintf(error_dialog_title, sizeof(error_dialog_title), "Save Failed");
    snprintf(error_dialog_message, sizeof(error_dialog_message), "Could not save file.");
    format_buffer_display_name(buffer, error_dialog_target, (int)sizeof(error_dialog_target));
    snprintf(error_dialog_detail, sizeof(error_dialog_detail), "%s", get_save_error_reason(error_number));

    editor_mode = MODE_ERROR_DIALOG;
}

void open_save_all_error_dialog(void) {
    if (save_all_failure_count <= 1) {
        snprintf(error_dialog_title, sizeof(error_dialog_title), "Save Failed");
        snprintf(error_dialog_message, sizeof(error_dialog_message), "Could not save file.");
        snprintf(error_dialog_target, sizeof(error_dialog_target), "%s", save_all_first_failed_name);
        snprintf(error_dialog_detail, sizeof(error_dialog_detail), "%s", save_all_first_failed_reason);
    } else {
        int remaining = save_all_failure_count - 1;

        snprintf(error_dialog_title, sizeof(error_dialog_title), "Save All Failed");
        snprintf(error_dialog_message, sizeof(error_dialog_message), "Could not save %d files.", save_all_failure_count);
        snprintf(error_dialog_target, sizeof(error_dialog_target), "%s (+%d more)", save_all_first_failed_name, remaining);
        snprintf(error_dialog_detail, sizeof(error_dialog_detail), "%s", save_all_first_failed_reason);
    }

    reset_save_all_failures();

    editor_mode = MODE_ERROR_DIALOG;
}

void open_file_open_error_dialog(String display_name, Platform_File_Read_Status status, int error_number) {
    if (display_name.count > 0) {
        snprintf(error_dialog_target, sizeof(error_dialog_target), "%.*s", display_name.count, (const char *)display_name.data);
    } else {
        snprintf(error_dialog_target, sizeof(error_dialog_target), "Unknown file");
    }

    if (status == PLATFORM_FILE_READ_BINARY) {
        snprintf(error_dialog_title, sizeof(error_dialog_title), "Cannot Open File");
        snprintf(error_dialog_message, sizeof(error_dialog_message), "Cannot open binary file.");
        snprintf(error_dialog_detail, sizeof(error_dialog_detail), "Binary files are not supported.");
    } else {
        snprintf(error_dialog_title, sizeof(error_dialog_title), "Open Failed");
        snprintf(error_dialog_message, sizeof(error_dialog_message), "Could not open file.");
        snprintf(error_dialog_detail, sizeof(error_dialog_detail), "%s", get_file_read_error_reason(status, error_number));
    }

    editor_mode = MODE_ERROR_DIALOG;
}

void cancel_save_all_sequence(void) {
    reset_save_all_flags();

    if (save_all_failure_count > 0) {
        open_save_all_error_dialog();
    } else {
        editor_mode = MODE_NORMAL;
    }
}

bool open_external_change_dialog_if_needed(Buffer *buffer, Save_As_Action follow_up_action);
void open_save_as_dialog(Save_As_Action action, bool is_save_as);

bool advance_save_all(void) {
    for (int i = 0; i < buffers.count; i++) {
        Buffer *buffer = &buffers.data[i];

        if (!buffer->dirty || buffer->save_all_handled || buffer->filename.count == 0) continue;

        check_buffer_external_disk_state(buffer);

        if (buffer->externally_modified || buffer->deleted_on_disk) continue;

        buffer->save_all_handled = true;

        if (!save_buffer_to_disk(buffer)) {
            record_save_all_failure(buffer, last_save_error_number);
        }
    }

    for (int i = 0; i < buffers.count; i++) {
        Buffer *buffer = &buffers.data[i];

        if (!buffer->dirty || buffer->save_all_handled) continue;

        buffer->save_all_handled = true;

        if (buffer->filename.count == 0) {
            push_buffer_to_current_view(i);
            open_save_as_dialog(SAVE_AS_ACTION_SAVE_ALL, false);
            return false;
        }

        if (open_external_change_dialog_if_needed(buffer, SAVE_AS_ACTION_SAVE_ALL)) {
            push_buffer_to_current_view(i);
            return false;
        }

        if (!save_buffer_to_disk(buffer)) {
            record_save_all_failure(buffer, last_save_error_number);
        }
    }

    reset_save_all_flags();

    if (save_all_failure_count > 0) {
        open_save_all_error_dialog();
        return false;
    }

    editor_mode = MODE_NORMAL;

    return true;
}

bool save_all(void) {
    reset_save_all_flags();
    reset_save_all_failures();

    return advance_save_all();
}

void free_buffer(Buffer *buffer) {
    free_edit_history(buffer);
    free_buffer_git_state(buffer);

    for (int i = 0; i < buffer->lines.count; i++) {
        string_free(&buffer->lines.data[i]);
    }

    array_string_free(&buffer->lines);
    string_free(&buffer->raw_content);
    array_syntax_line_state_free(&buffer->syntax_line_states);
    string_free(&buffer->filename);
}

void free_all_buffers_and_views(void) {
    for (int i = 0; i < views.count; i++) {
        free_view(&views.data[i]);
    }

    array_view_free(&views);

    for (int i = 0; i < buffers.count; i++) {
        free_buffer(&buffers.data[i]);
    }

    array_buffer_free(&buffers);

    current_buffer = 0;
    current_view   = 0;
}

void free_buffer_module_resources(void) {
    array_int_free(&buffer_dialog_entries);
    string_free(&buffer_dialog_query);
    string_free(&clipboard);
    string_free(&search_query);
    string_free(&find_in_buffers_saved_position.query);
    array_search_match_free(&search_matches);
}

void close_current_buffer(void) {
    assert(buffers.count > 0);

    int closed_index = current_buffer;

    if (is_buffer_open_in_other_view(closed_index)) {
        View *active_view = ensure_current_view();

        for (int i = active_view->buffer_stack.count - 1; i >= 0; i--) {
            if (active_view->buffer_stack.data[i].buffer_index == closed_index) {
                free_view_buffer_state(&active_view->buffer_stack.data[i]);
                array_view_buffer_state_remove(&active_view->buffer_stack, i);
            }
        }
    } else {
        free_buffer(&buffers.data[closed_index]);
        array_buffer_remove(&buffers, closed_index);

        for (int view_index = 0; view_index < views.count; view_index++) {
            View *view = &views.data[view_index];

            for (int i = view->buffer_stack.count - 1; i >= 0; i--) {
                if (view->buffer_stack.data[i].buffer_index == closed_index) {
                    free_view_buffer_state(&view->buffer_stack.data[i]);
                    array_view_buffer_state_remove(&view->buffer_stack, i);
                } else if (view->buffer_stack.data[i].buffer_index > closed_index) {
                    view->buffer_stack.data[i].buffer_index -= 1;
                }
            }
        }
    }

    View *view = ensure_current_view();

    if (view->buffer_stack.count > 0) {
        current_buffer = view->buffer_stack.data[view->buffer_stack.count - 1].buffer_index;
    } else if (views.count > 1) {
        free_view(view);
        array_view_remove(&views, current_view);

        current_view = 0;

        View *remaining = &views.data[0];

        if (remaining->buffer_stack.count > 0) {
            current_buffer = remaining->buffer_stack.data[remaining->buffer_stack.count - 1].buffer_index;
        } else if (buffers.count > 0) {
            push_buffer_to_current_view(buffers.count - 1);
        } else {
            new_buffer();
        }
    } else if (buffers.count > 0) {
        push_buffer_to_current_view(buffers.count - 1);
    } else {
        new_buffer();
    }

    sync_open_buffer_file_watches();
}

void request_close_buffer(void) {
    if (is_buffer_open_in_other_view(current_buffer)) {
        close_current_buffer();
        return;
    }

    Buffer *buffer = get_current_buffer();

    if (buffer->dirty) {
        editor_mode        = MODE_CONFIRM_CLOSE;
        quit_dialog_choice = QUIT_CHOICE_SAVE;
    } else {
        close_current_buffer();
    }
}

void reset_quit_discard_flags(void) {
    for (int i = 0; i < buffers.count; i++) {
        buffers.data[i].quit_discard_confirmed = false;
    }
}

int count_dirty_buffers_for_quit(void) {
    int count = 0;

    for (int i = 0; i < buffers.count; i++) {
        if (buffers.data[i].dirty && !buffers.data[i].quit_discard_confirmed) {
            count += 1;
        }
    }

    return count;
}

int find_next_dirty_buffer_for_quit(void) {
    if (buffers.count == 0) return -1;

    if (current_buffer >= 0 && current_buffer < buffers.count) {
        Buffer *active = &buffers.data[current_buffer];
        if (active->dirty && !active->quit_discard_confirmed) {
            return current_buffer;
        }
    }

    View *view = ensure_current_view();

    for (int i = view->buffer_stack.count - 1; i >= 0; i--) {
        int buffer_index = view->buffer_stack.data[i].buffer_index;
        Buffer *buffer   = &buffers.data[buffer_index];

        if (buffer->dirty && !buffer->quit_discard_confirmed) {
            return buffer_index;
        }
    }

    for (int i = 0; i < buffers.count; i++) {
        if (buffers.data[i].dirty && !buffers.data[i].quit_discard_confirmed) {
            return i;
        }
    }

    return -1;
}

bool save_workspace_session(void);
void open_save_as_dialog(Save_As_Action action, bool is_save_as);
void advance_open_folder_dialog_or_finish(void);
void cancel_pending_open_folder(void);

void request_quit(void) {
    reset_quit_discard_flags();

    int dirty_index = find_next_dirty_buffer_for_quit();

    if (dirty_index != -1) {
        push_buffer_to_current_view(dirty_index);
        editor_mode        = MODE_CONFIRM_QUIT;
        quit_dialog_choice = QUIT_CHOICE_SAVE;
    } else {
        save_workspace_session();
        quit = true;
    }
}

void advance_quit_dialog_or_finish(void) {
    int next_dirty = find_next_dirty_buffer_for_quit();

    if (next_dirty != -1) {
        push_buffer_to_current_view(next_dirty);

        editor_mode        = MODE_CONFIRM_QUIT;
        quit_dialog_choice = QUIT_CHOICE_SAVE;
    } else {
        save_workspace_session();
        reset_quit_discard_flags();

        editor_mode = MODE_NORMAL;
        quit        = true;
    }
}

bool open_external_change_dialog_if_needed(Buffer *buffer, Save_As_Action follow_up_action) {
    if (!buffer || buffer->filename.count == 0) return false;

    check_buffer_external_disk_state(buffer);

    if (!buffer->externally_modified && !buffer->deleted_on_disk) {
        return false;
    }

    editor_mode                       = MODE_CONFIRM_EXTERNAL_CHANGE;
    external_change_dialog_choice     = EXTERNAL_CHANGE_CHOICE_OVERWRITE;
    external_change_follow_up_action  = follow_up_action;

    return true;
}

void confirm_external_change_with_choice(External_Change_Choice choice) {
    Buffer *buffer                    = get_current_buffer();
    Save_As_Action follow_up_action   = external_change_follow_up_action;
    external_change_follow_up_action  = SAVE_AS_ACTION_NONE;

    switch (choice) {
        case EXTERNAL_CHANGE_CHOICE_OVERWRITE: {
            if (!save_buffer_to_disk(buffer)) {
                if (follow_up_action == SAVE_AS_ACTION_SAVE_ALL) {
                    record_save_all_failure(buffer, last_save_error_number);
                    (void)advance_save_all();
                    return;
                }

                if (follow_up_action == SAVE_AS_ACTION_QUIT) {
                    reset_quit_discard_flags();
                } else if (follow_up_action == SAVE_AS_ACTION_OPEN_FOLDER) {
                    cancel_pending_open_folder();
                }

                open_single_save_error_dialog(buffer, last_save_error_number);

                return;
            }

            if (follow_up_action == SAVE_AS_ACTION_CLOSE) {
                close_current_buffer();
                editor_mode = MODE_NORMAL;
            } else if (follow_up_action == SAVE_AS_ACTION_QUIT) {
                advance_quit_dialog_or_finish();
            } else if (follow_up_action == SAVE_AS_ACTION_OPEN_FOLDER) {
                advance_open_folder_dialog_or_finish();
            } else if (follow_up_action == SAVE_AS_ACTION_SAVE_ALL) {
                (void)advance_save_all();
            } else {
                editor_mode = MODE_NORMAL;
            }
        } break;

        case EXTERNAL_CHANGE_CHOICE_SECONDARY: {
            if (buffer->deleted_on_disk) {
                open_save_as_dialog(follow_up_action, true);
            } else {
                Platform_File_Read_Status status = PLATFORM_FILE_READ_OK;
                int error_number                 = 0;
                bool reloaded                    = reload_buffer_from_disk_with_status(buffer, &status, &error_number);

                if (follow_up_action == SAVE_AS_ACTION_QUIT) {
                    reset_quit_discard_flags();
                } else if (follow_up_action == SAVE_AS_ACTION_OPEN_FOLDER) {
                    cancel_pending_open_folder();
                }

                if (follow_up_action == SAVE_AS_ACTION_SAVE_ALL) {
                    (void)advance_save_all();
                } else if (!reloaded) {
                    open_file_open_error_dialog(buffer->filename, status, error_number);
                } else {
                    editor_mode = MODE_NORMAL;
                }
            }
        } break;

        case EXTERNAL_CHANGE_CHOICE_CANCEL:
        default: {
            if (follow_up_action == SAVE_AS_ACTION_QUIT) {
                reset_quit_discard_flags();
            } else if (follow_up_action == SAVE_AS_ACTION_OPEN_FOLDER) {
                cancel_pending_open_folder();
            }

            if (follow_up_action == SAVE_AS_ACTION_SAVE_ALL) {
                cancel_save_all_sequence();
            } else {
                editor_mode = MODE_NORMAL;
            }
        } break;
    }
}

void request_save(void) {
    Buffer *buffer = get_current_buffer();

    if (buffer->filename.count == 0) {
        open_save_as_dialog(SAVE_AS_ACTION_NONE, false);
    } else if (!open_external_change_dialog_if_needed(buffer, SAVE_AS_ACTION_NONE)) {
        if (!save()) {
            open_single_save_error_dialog(buffer, last_save_error_number);
        }
    }
}

