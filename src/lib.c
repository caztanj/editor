#if defined(__linux__)
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#elif defined(__APPLE__)
#ifndef _DARWIN_C_SOURCE
#define _DARWIN_C_SOURCE
#endif
#elif defined(__OpenBSD__)
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#ifndef _BSD_SOURCE
#define _BSD_SOURCE
#endif
#endif

#define EDITOR_HEADLESS_LIBRARY 1

#include "../include/editor.h"
#include "core.c"

#undef workspace_directory

_Static_assert((int)EDITOR_KEY_BACKSPACE == (int)BACKSPACE, "EDITOR_KEY_BACKSPACE mismatch");
_Static_assert((int)EDITOR_KEY_ARROW_UP == (int)ARROW_UP, "EDITOR_KEY_ARROW_UP mismatch");
_Static_assert((int)EDITOR_KEY_ARROW_DOWN == (int)ARROW_DOWN, "EDITOR_KEY_ARROW_DOWN mismatch");
_Static_assert((int)EDITOR_KEY_ARROW_LEFT == (int)ARROW_LEFT, "EDITOR_KEY_ARROW_LEFT mismatch");
_Static_assert((int)EDITOR_KEY_ARROW_RIGHT == (int)ARROW_RIGHT, "EDITOR_KEY_ARROW_RIGHT mismatch");
_Static_assert((int)EDITOR_KEY_HOME == (int)HOME, "EDITOR_KEY_HOME mismatch");
_Static_assert((int)EDITOR_KEY_END == (int)END, "EDITOR_KEY_END mismatch");
_Static_assert((int)EDITOR_KEY_DELETE == (int)DELETE, "EDITOR_KEY_DELETE mismatch");
_Static_assert((int)EDITOR_KEY_PAGE_UP == (int)PAGE_UP, "EDITOR_KEY_PAGE_UP mismatch");
_Static_assert((int)EDITOR_KEY_PAGE_DOWN == (int)PAGE_DOWN, "EDITOR_KEY_PAGE_DOWN mismatch");
_Static_assert((int)EDITOR_KEY_FUNCTION_1 == (int)FUNCTION_KEY_1, "EDITOR_KEY_FUNCTION_1 mismatch");
_Static_assert((int)EDITOR_KEY_FUNCTION_12 == (int)FUNCTION_KEY_12, "EDITOR_KEY_FUNCTION_12 mismatch");

_Static_assert((int)EDITOR_MOUSE_EVENT_NONE == (int)MOUSE_EVENT_NONE, "EDITOR_MOUSE_EVENT_NONE mismatch");
_Static_assert((int)EDITOR_MOUSE_EVENT_WHEEL_RIGHT == (int)MOUSE_EVENT_WHEEL_RIGHT, "EDITOR_MOUSE_EVENT_WHEEL_RIGHT mismatch");
_Static_assert((int)EDITOR_MOUSE_BUTTON_NONE == (int)MOUSE_BUTTON_NONE, "EDITOR_MOUSE_BUTTON_NONE mismatch");
_Static_assert((int)EDITOR_MOUSE_BUTTON_RIGHT == (int)MOUSE_BUTTON_RIGHT, "EDITOR_MOUSE_BUTTON_RIGHT mismatch");

_Static_assert((int)EDITOR_RENDER_STYLE_NORMAL == (int)RENDER_STYLE_NORMAL, "EDITOR_RENDER_STYLE_NORMAL mismatch");
_Static_assert((int)EDITOR_RENDER_STYLE_COUNT == (int)RENDER_STYLE_COUNT, "EDITOR_RENDER_STYLE_COUNT mismatch");

_Static_assert((int)EDITOR_DRAW_COMMAND_CLEAR == (int)DRAW_COMMAND_CLEAR, "EDITOR_DRAW_COMMAND_CLEAR mismatch");
_Static_assert((int)EDITOR_DRAW_COMMAND_SPLIT_DIVIDER == (int)DRAW_COMMAND_SPLIT_DIVIDER, "EDITOR_DRAW_COMMAND_SPLIT_DIVIDER mismatch");

int get_renderer_count(void) {
    return 1;
}

int get_active_renderer_index(void) {
    return 0;
}

const char *get_renderer_label(int index) {
    UNUSED(index);
    return "Headless";
}

void request_renderer_switch(int target_index) {
    UNUSED(target_index);
}

static bool host_renderer_set_clipboard(String text) {
    if (!active_editor_context || !active_editor_context->on_set_clipboard) return false;

    return active_editor_context->on_set_clipboard((const char *)text.data, (size_t)MAX(0, text.count), active_editor_context->user_data);
}

static bool host_renderer_get_clipboard(Allocator allocator, String *output_text) {
    if (!active_editor_context || !active_editor_context->on_get_clipboard || !output_text) return false;

    char *host_text    = NULL;
    size_t host_length = 0;

    if (!active_editor_context->on_get_clipboard(&host_text, &host_length, active_editor_context->user_data)) {
        return false;
    }

    if (host_text && host_length > 0) {
        String copied = string_new_uninitialized_with_capacity_and_allocator((int)host_length, allocator);

        memcpy(copied.data, host_text, host_length);
        copied.count = (int)host_length;
        *output_text = copied;
    } else {
        *output_text = (String) { 0 };
    }

    if (host_text && active_editor_context->on_free_clipboard) {
        active_editor_context->on_free_clipboard(host_text, active_editor_context->user_data);
    }

    return true;
}

static void editor_clear_error(Editor_Context *context) {
    if (!context) return;
    context->last_error[0] = '\0';
}

static void editor_set_error(Editor_Context *context, const char *message) {
    if (!context) return;
    snprintf(context->last_error, sizeof(context->last_error), "%s", message ? message : "");
}

#define EDITOR_ENTER_CONTEXT(context)                                             \
    Editor_Context *previous_context             = active_editor_context;         \
    Temporary_Storage *previous_temporary_storage = thread_temporary_storage;     \
    active_editor_context                        = (context);                     \
    thread_temporary_storage                     = (context)->temporary_storage

#define EDITOR_LEAVE_CONTEXT()                                                    \
    active_editor_context    = previous_context;                                  \
    thread_temporary_storage = previous_temporary_storage

static String normalize_text_for_buffer_memory(const char *utf8_text, size_t length, Allocator allocator) {
    if (!utf8_text || length == 0) return (String) { 0 };

    String source = {
        .data     = (u8 *)utf8_text,
        .count    = (int)length,
        .capacity = (int)length,
        .flags    = STRING_BORROWED,
    };

    String normalized = string_new_with_capacity_and_allocator((int)length, allocator);

    for (int i = 0; i < source.count; i++) {
        u8 byte = source.data[i];

        if (byte == '\0') continue;

        string_append_byte(&normalized, byte);
    }

    return normalized;
}

static void replace_buffer_contents_from_memory(Buffer *buffer, const char *utf8_text, size_t length) {
    assert(buffer != NULL);

    free_edit_history(buffer);
    mark_buffer_git_diff_dirty(buffer);

    for (int i = 0; i < buffer->lines.count; i++) {
        string_free(&buffer->lines.data[i]);
    }

    array_string_free(&buffer->lines);
    string_free(&buffer->raw_content);

    String content                   = normalize_text_for_buffer_memory(utf8_text, length, default_allocator);
    Line_Ending detected_line_ending = LINE_ENDING_LF;
    Array_String lines               = build_borrowed_lines_from_content(content, &detected_line_ending);

    buffer->lines               = lines;
    buffer->raw_content         = content;
    buffer->borrowed_line_count = count_borrowed_buffer_lines(&lines);
    buffer->line_ending         = detected_line_ending;
    buffer->syntax_valid_line_count  = 0;
    buffer->syntax_dirty_start_line  = 0;
    buffer->syntax_dirty_end_line    = 0;
    buffer->syntax_has_dirty_range   = false;
    buffer->cached_syntax_definition = NULL;
    buffer->edit_version += 1;

    record_saved_buffer_state(buffer);
    detect_buffer_indentation(buffer);

    for (int view_index = 0; view_index < views.count; view_index++) {
        View *view = &views.data[view_index];

        for (int i = 0; i < view->buffer_stack.count; i++) {
            View_Buffer_State *view_state = &view->buffer_stack.data[i];

            if (view_state->buffer_index >= 0 && &buffers.data[view_state->buffer_index] == buffer) {
                view_state->cursor_y      = 0;
                view_state->cursor_x      = 0;
                view_state->row_offset    = 0;
                view_state->wrap_offset   = 0;
                view_state->column_offset = 0;
                view_state->has_selection = false;
                clear_extra_cursors(view_state);
                reset_cursor_preferred_columns(view_state);
            }
        }
    }
}

static bool copy_public_frame_string(Editor_Context *context, String source, const char **output_pointer, int *output_length) {
    if (source.count <= 0 || source.data == NULL) {
        *output_pointer = "";
        *output_length  = 0;
        return true;
    }

    size_t byte_length = (size_t)source.count;
    char *destination  = context->public_frame_text_arena + context->public_frame_text_used;

    memcpy(destination, source.data, byte_length);
    destination[byte_length] = '\0';

    context->public_frame_text_used += byte_length + 1;
    *output_pointer                  = destination;
    *output_length                   = source.count;

    return true;
}

const char *editor_version(void) {
    return EDITOR_VERSION;
}

Editor_Config editor_default_config(void) {
    return (Editor_Config) {
        .viewport_width          = 80,
        .viewport_height         = 24,
        .workspace_directory     = NULL,
        .load_user_settings      = false,
        .enable_sessions         = false,
        .enable_git              = false,
        .enable_file_watcher     = false,
        .supports_smooth_scroll  = false,
        .uses_graphical_widgets  = false,
        .shows_editor_scrollbars = false,
    };
}

Editor_Context *editor_create(const Editor_Config *config) {
    Editor_Config resolved_config = config ? *config : editor_default_config();
    Editor_Context *context       = editor_context_create_internal();

    if (!context) return NULL;

    context->viewport_width       = MAX(1, resolved_config.viewport_width > 0 ? resolved_config.viewport_width : 80);
    context->viewport_height      = MAX(1, resolved_config.viewport_height > 0 ? resolved_config.viewport_height : 24);
    context->enable_user_settings = resolved_config.load_user_settings;
    context->enable_sessions      = resolved_config.enable_sessions;
    context->enable_git           = resolved_config.enable_git;
    context->enable_file_watcher  = resolved_config.enable_file_watcher;
    context->on_wakeup            = resolved_config.on_wakeup;
    context->on_set_clipboard     = resolved_config.on_set_clipboard;
    context->on_get_clipboard     = resolved_config.on_get_clipboard;
    context->on_free_clipboard    = resolved_config.on_free_clipboard;
    context->user_data            = resolved_config.user_data;

    *context->host_renderer = (Renderer) {
        .name                    = "headless",
        .label                   = "Headless",
        .supports_smooth_scroll  = resolved_config.supports_smooth_scroll,
        .supports_font_size      = false,
        .uses_graphical_widgets  = resolved_config.uses_graphical_widgets,
        .shows_editor_scrollbars = resolved_config.shows_editor_scrollbars,
        .set_clipboard           = resolved_config.on_set_clipboard ? host_renderer_set_clipboard : NULL,
        .get_clipboard           = resolved_config.on_get_clipboard ? host_renderer_get_clipboard : NULL,
    };

    EDITOR_ENTER_CONTEXT(context);

    active_renderer       = context->host_renderer;
    active_renderer_index = 0;

    load_settings();
    load_user_keybindings();

    initialize_background_search_state();
    initialize_background_git_state();
    platform_wakeup_initialize();
    platform_file_watcher_initialize();
    thread_pool_initialize(&global_thread_pool, 0);

    if (resolved_config.workspace_directory && resolved_config.workspace_directory[0] != '\0') {
        set_workspace_directory(resolved_config.workspace_directory);
    } else {
        set_workspace_directory(".");
    }

    load_workspace_session();

    if (buffers.count == 0) {
        new_buffer();
    }

    reset_temporary_storage();
    EDITOR_LEAVE_CONTEXT();

    return context;
}

void editor_destroy(Editor_Context *context) {
    editor_context_destroy_internal(context);
}

const char *editor_get_last_error(const Editor_Context *context) {
    if (!context) return "Null editor context";

    return context->last_error;
}

void editor_resize(Editor_Context *context, int width, int height) {
    if (!context) return;

    context->viewport_width  = MAX(1, width);
    context->viewport_height = MAX(1, height);
}

bool editor_push_key(Editor_Context *context, int key) {
    if (!context) return false;

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    Input_Event event = {
        .kind = INPUT_EVENT_KEY,
        .key  = key,
    };

    bool changed = process_input_event(&event);

    reset_temporary_storage();
    EDITOR_LEAVE_CONTEXT();

    return changed;
}

bool editor_push_text(Editor_Context *context, const char *utf8_text, size_t length) {
    if (!context || !utf8_text || length == 0) return false;

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    bool changed  = false;
    size_t offset = 0;

    while (offset < length) {
        size_t chunk_length = MIN(length - offset, sizeof(((Input_Event *)0)->utf8_bytes));

        while (chunk_length > 1 && offset + chunk_length < length && ((u8)utf8_text[offset + chunk_length] & 0xC0) == 0x80) {
            chunk_length -= 1;
        }

        Input_Event event = {
            .kind        = INPUT_EVENT_TEXT,
            .utf8_length = (int)chunk_length,
        };

        memcpy(event.utf8_bytes, utf8_text + offset, chunk_length);

        if (process_input_event(&event)) {
            changed = true;
        }

        offset += chunk_length;
    }

    reset_temporary_storage();
    EDITOR_LEAVE_CONTEXT();

    return changed;
}

bool editor_push_mouse(Editor_Context *context, const Editor_Mouse_Event *mouse_event) {
    if (!context || !mouse_event) return false;

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    Input_Event event = {
        .kind  = INPUT_EVENT_MOUSE,
        .mouse = {
            .kind                 = (Mouse_Event_Kind)mouse_event->kind,
            .button               = (Mouse_Button)mouse_event->button,
            .x                    = mouse_event->x,
            .y                    = mouse_event->y,
            .precise_x            = mouse_event->precise_x,
            .precise_y            = mouse_event->precise_y,
            .wheel_delta          = mouse_event->wheel_delta,
            .has_precise_position = mouse_event->has_precise_position,
            .shift                = mouse_event->shift,
            .alt                  = mouse_event->alt,
            .control              = mouse_event->control,
            .command              = mouse_event->command,
        },
    };

    bool changed = process_input_event(&event);

    reset_temporary_storage();
    EDITOR_LEAVE_CONTEXT();

    return changed;
}

bool editor_push_paste(Editor_Context *context, const char *utf8_text, size_t length) {
    if (!context || !utf8_text || length == 0) return false;

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    String pasted = {
        .data     = (u8 *)utf8_text,
        .count    = (int)length,
        .capacity = (int)length,
        .flags    = STRING_BORROWED,
    };

    Input_Event event = {
        .kind        = INPUT_EVENT_PASTE,
        .pasted_text = pasted,
    };

    bool changed = process_input_event(&event);

    reset_temporary_storage();
    EDITOR_LEAVE_CONTEXT();

    return changed;
}

bool editor_execute_action(Editor_Context *context, const char *action_name) {
    if (!context || !action_name) return false;

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    const Action *action = find_action_by_name(string_from_constant_cstring((char *)action_name));

    if (!action) {
        editor_set_error(context, "Unknown action name");
        EDITOR_LEAVE_CONTEXT();
        return false;
    }

    bool changed = execute_action(action->id);

    reset_temporary_storage();
    EDITOR_LEAVE_CONTEXT();

    return changed;
}

bool editor_poll_updates(Editor_Context *context) {
    if (!context) return false;

    EDITOR_ENTER_CONTEXT(context);

    bool changed = false;

    if (platform_consume_main_thread_wakeup()) {
        changed = true;
    }

    if (poll_background_search_results()) {
        changed = true;
    }

    if (poll_background_git_results()) {
        changed = true;
    }

    if (platform_file_watcher_has_pending_events()) {
        if (poll_external_file_changes()) {
            changed = true;
        }
    }

    if (update_active_dialog_scroll_animation()) {
        changed = true;
    }

    if (update_editor_scroll_animations()) {
        changed = true;
    }

    reset_temporary_storage();
    EDITOR_LEAVE_CONTEXT();

    return changed;
}

bool editor_needs_animation_frame(Editor_Context *context) {
    if (!context) return false;

    EDITOR_ENTER_CONTEXT(context);

    bool animating                    = false;
    Dialog_Scroll_State *scroll_state = get_active_dialog_scroll_state();

    if (scroll_state && scroll_state->animating) {
        animating = true;
    }

    if (!animating && editor_mode == MODE_NORMAL) {
        for (int view_index = 0; view_index < views.count && view_index < 2; view_index++) {
            View_Buffer_State *view_state = get_view_buffer_state(view_index);

            if (view_state && view_state->scroll_animating) {
                animating = true;
                break;
            }
        }
    }

    EDITOR_LEAVE_CONTEXT();

    return animating;
}

bool editor_wants_quit(const Editor_Context *context) {
    if (!context) return false;

    return context->should_quit;
}

void editor_clear_quit(Editor_Context *context) {
    if (!context) return;

    context->should_quit = false;
}

int editor_get_wakeup_descriptor(const Editor_Context *context) {
    if (!context) return -1;

    return context->wakeup_pipe_file_descriptors[0];
}

Editor_Frame editor_build_frame(Editor_Context *context) {
    Editor_Frame empty_frame = { 0 };

    if (!context) return empty_frame;

    EDITOR_ENTER_CONTEXT(context);

    Draw_Command_Buffer command_buffer = build_frame_draw_commands();
    int command_count                  = command_buffer.commands.count;

    if (command_count > context->public_frame_command_capacity) {
        int new_capacity                 = MAX(command_count, MAX(64, context->public_frame_command_capacity * 2));
        Editor_Draw_Command *new_commands = realloc(context->public_frame_commands, (size_t)new_capacity * sizeof(Editor_Draw_Command));

        if (!new_commands) {
            editor_set_error(context, "Out of memory allocating draw command buffer");
            reset_temporary_storage();
            EDITOR_LEAVE_CONTEXT();
            return empty_frame;
        }

        context->public_frame_commands         = new_commands;
        context->public_frame_command_capacity = new_capacity;
    }

    size_t required_text_bytes = 0;

    for (int i = 0; i < command_count; i++) {
        const Draw_Command *source = &command_buffer.commands.data[i];

        if (source->text.count > 0 && source->text.data != NULL) {
            required_text_bytes += (size_t)source->text.count + 1;
        }

        if (source->secondary_text.count > 0 && source->secondary_text.data != NULL) {
            required_text_bytes += (size_t)source->secondary_text.count + 1;
        }
    }

    if (required_text_bytes > context->public_frame_text_capacity) {
        size_t new_capacity = MAX(required_text_bytes, MAX((size_t)4096, context->public_frame_text_capacity * 2));
        char *new_arena     = realloc(context->public_frame_text_arena, new_capacity);

        if (!new_arena) {
            editor_set_error(context, "Out of memory allocating draw text arena");
            reset_temporary_storage();
            EDITOR_LEAVE_CONTEXT();
            return empty_frame;
        }

        context->public_frame_text_arena    = new_arena;
        context->public_frame_text_capacity = new_capacity;
    }

    context->public_frame_text_used  = 0;
    context->public_frame_command_count = command_count;

    for (int i = 0; i < command_count; i++) {
        const Draw_Command *source       = &command_buffer.commands.data[i];
        Editor_Draw_Command *destination = &context->public_frame_commands[i];

        *destination = (Editor_Draw_Command) {
            .x                     = source->x,
            .y                     = source->y,
            .width                 = source->width,
            .height                = source->height,
            .gutter_width          = source->gutter_width,
            .offset_y              = source->offset_y,
            .thumb_height          = source->thumb_height,
            .kind                  = source->kind,
            .style                 = source->style,
            .background_style      = source->background_style,
            .status_external_state = source->status_external_state,
            .has_background_style  = source->has_background_style,
            .cursor_visible        = source->cursor_visible,
            .active                = source->active,
            .dim_backdrop          = source->dim_backdrop,
            .has_footer            = source->has_footer,
            .compact_vertical      = source->compact_vertical,
            .setting_is_boolean    = source->setting_is_boolean,
            .setting_boolean_value = source->setting_boolean_value,
            .status_dirty          = source->status_dirty,
        };

        copy_public_frame_string(context, source->text, &destination->text, &destination->text_length);
        copy_public_frame_string(context, source->secondary_text, &destination->secondary_text, &destination->secondary_text_length);
    }

    Editor_Frame frame = {
        .viewport_width  = command_buffer.viewport_width,
        .viewport_height = command_buffer.viewport_height,
        .commands        = context->public_frame_commands,
        .command_count   = context->public_frame_command_count,
    };

    reset_temporary_storage();
    EDITOR_LEAVE_CONTEXT();

    return frame;
}

Editor_Resolved_Style editor_resolve_style_rgb(const Editor_Context *context, uint8_t style, bool has_background_style, uint8_t background_style, bool line_highlighted) {
    if (!context) {
        return (Editor_Resolved_Style) { 0 };
    }

    EDITOR_ENTER_CONTEXT((Editor_Context *)context);

    Theme_Resolved_Style resolved = theme_resolve_style_rgb(get_active_theme(), (Render_Style)style, has_background_style, (Render_Style)background_style, line_highlighted);

    EDITOR_LEAVE_CONTEXT();

    return (Editor_Resolved_Style) {
        .foreground = { resolved.foreground.red, resolved.foreground.green, resolved.foreground.blue },
        .background = { resolved.background.red, resolved.background.green, resolved.background.blue },
        .bold       = resolved.bold,
        .dim        = resolved.dim,
    };
}

int editor_new_buffer(Editor_Context *context) {
    if (!context) return -1;

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    new_buffer();

    int buffer_index = current_buffer;

    reset_temporary_storage();
    EDITOR_LEAVE_CONTEXT();

    return buffer_index;
}

int editor_open_file(Editor_Context *context, const char *path) {
    if (!context || !path || path[0] == '\0') return -1;

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    String filename = string_from_constant_cstring((char *)path);
    int existing    = find_open_buffer_by_path(filename);

    if (existing != -1) {
        push_buffer_to_current_view(existing);
        reset_temporary_storage();
        EDITOR_LEAVE_CONTEXT();
        return existing;
    }

    int error_number                 = 0;
    Platform_File_Read_Status status = new_buffer_from_file(filename, &error_number);

    if (status == PLATFORM_FILE_READ_OK) {
        int buffer_index = current_buffer;
        reset_temporary_storage();
        EDITOR_LEAVE_CONTEXT();
        return buffer_index;
    }

    if (status == PLATFORM_FILE_READ_NOT_FOUND) {
        new_buffer();

        Buffer *buffer                  = get_current_buffer();
        buffer->filename                = string_from_cstring((char *)path);
        buffer->untitled_number         = 0;
        buffer->syntax_detection_cached = false;

        schedule_buffer_git_refresh(buffer);
        sync_open_buffer_file_watches();

        int buffer_index = current_buffer;

        reset_temporary_storage();
        EDITOR_LEAVE_CONTEXT();
        return buffer_index;
    }

    editor_set_error(context, get_file_read_error_reason(status, error_number));
    reset_temporary_storage();
    EDITOR_LEAVE_CONTEXT();

    return -1;
}

int editor_open_memory(Editor_Context *context, const char *name, const char *utf8_text, size_t length) {
    if (!context) return -1;

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    new_buffer();

    Buffer *buffer = get_current_buffer();

    if (name && name[0] != '\0') {
        buffer->filename                = string_from_cstring((char *)name);
        buffer->untitled_number         = 0;
        buffer->syntax_detection_cached = false;
    }

    replace_buffer_contents_from_memory(buffer, utf8_text, length);

    int buffer_index = current_buffer;

    reset_temporary_storage();
    EDITOR_LEAVE_CONTEXT();

    return buffer_index;
}

bool editor_set_buffer_text(Editor_Context *context, int buffer_index, const char *utf8_text, size_t length) {
    if (!context) return false;

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    if (buffer_index < 0 || buffer_index >= buffers.count) {
        editor_set_error(context, "Buffer index out of range");
        EDITOR_LEAVE_CONTEXT();
        return false;
    }

    replace_buffer_contents_from_memory(&buffers.data[buffer_index], utf8_text, length);

    reset_temporary_storage();
    EDITOR_LEAVE_CONTEXT();

    return true;
}

bool editor_copy_buffer_text(Editor_Context *context, int buffer_index, char **output_text, size_t *output_length) {
    if (!context || !output_text) return false;

    *output_text = NULL;

    if (output_length) {
        *output_length = 0;
    }

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    if (buffer_index < 0 || buffer_index >= buffers.count) {
        editor_set_error(context, "Buffer index out of range");
        EDITOR_LEAVE_CONTEXT();
        return false;
    }

    const Buffer *buffer = &buffers.data[buffer_index];
    size_t total_bytes   = 0;

    for (int i = 0; i < buffer->lines.count; i++) {
        total_bytes += (size_t)buffer->lines.data[i].count;

        if (i + 1 < buffer->lines.count) {
            total_bytes += (buffer->line_ending == LINE_ENDING_CRLF) ? 2 : 1;
        }
    }

    char *result = malloc(total_bytes + 1);

    if (!result) {
        editor_set_error(context, "Out of memory copying buffer text");
        EDITOR_LEAVE_CONTEXT();
        return false;
    }

    size_t write_offset = 0;

    for (int i = 0; i < buffer->lines.count; i++) {
        String line = buffer->lines.data[i];

        if (line.count > 0) {
            memcpy(result + write_offset, line.data, (size_t)line.count);
            write_offset += (size_t)line.count;
        }

        if (i + 1 < buffer->lines.count) {
            if (buffer->line_ending == LINE_ENDING_CRLF) {
                result[write_offset++] = '\r';
            }

            result[write_offset++] = '\n';
        }
    }

    result[write_offset] = '\0';
    *output_text         = result;

    if (output_length) {
        *output_length = write_offset;
    }

    EDITOR_LEAVE_CONTEXT();

    return true;
}

void editor_free_string(char *text) {
    free(text);
}

bool editor_save_buffer(Editor_Context *context, int buffer_index) {
    if (!context) return false;

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    if (buffer_index < 0 || buffer_index >= buffers.count) {
        editor_set_error(context, "Buffer index out of range");
        EDITOR_LEAVE_CONTEXT();
        return false;
    }

    Buffer *buffer = &buffers.data[buffer_index];

    if (buffer->filename.count == 0) {
        editor_set_error(context, "Buffer has no filename");
        EDITOR_LEAVE_CONTEXT();
        return false;
    }

    bool saved = save_buffer_to_disk(buffer);

    if (!saved) {
        editor_set_error(context, get_save_error_reason(last_save_error_number));
    }

    reset_temporary_storage();
    EDITOR_LEAVE_CONTEXT();

    return saved;
}

bool editor_close_buffer(Editor_Context *context, int buffer_index) {
    if (!context) return false;

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    if (buffer_index < 0 || buffer_index >= buffers.count) {
        editor_set_error(context, "Buffer index out of range");
        EDITOR_LEAVE_CONTEXT();
        return false;
    }

    push_buffer_to_current_view(buffer_index);
    close_current_buffer();

    reset_temporary_storage();
    EDITOR_LEAVE_CONTEXT();

    return true;
}

int editor_get_buffer_count(const Editor_Context *context) {
    if (!context) return 0;

    EDITOR_ENTER_CONTEXT((Editor_Context *)context);
    int count = buffers.count;
    EDITOR_LEAVE_CONTEXT();

    return count;
}

int editor_get_current_buffer_index(const Editor_Context *context) {
    if (!context) return -1;

    EDITOR_ENTER_CONTEXT((Editor_Context *)context);
    int index = (buffers.count == 0) ? -1 : current_buffer;
    EDITOR_LEAVE_CONTEXT();

    return index;
}

bool editor_set_current_buffer_index(Editor_Context *context, int buffer_index) {
    if (!context) return false;

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    if (buffer_index < 0 || buffer_index >= buffers.count) {
        editor_set_error(context, "Buffer index out of range");
        EDITOR_LEAVE_CONTEXT();
        return false;
    }

    push_buffer_to_current_view(buffer_index);

    reset_temporary_storage();
    EDITOR_LEAVE_CONTEXT();

    return true;
}

const char *editor_get_buffer_name(Editor_Context *context, int buffer_index) {
    if (!context) return "";

    EDITOR_ENTER_CONTEXT(context);

    if (buffer_index < 0 || buffer_index >= buffers.count) {
        EDITOR_LEAVE_CONTEXT();
        return "";
    }

    format_buffer_display_name(&buffers.data[buffer_index], context->buffer_name_scratch, (int)sizeof(context->buffer_name_scratch));

    EDITOR_LEAVE_CONTEXT();

    return context->buffer_name_scratch;
}

bool editor_is_buffer_dirty(const Editor_Context *context, int buffer_index) {
    if (!context) return false;

    EDITOR_ENTER_CONTEXT((Editor_Context *)context);
    bool dirty = (buffer_index >= 0 && buffer_index < buffers.count) ? buffers.data[buffer_index].dirty : false;
    EDITOR_LEAVE_CONTEXT();

    return dirty;
}

int editor_get_buffer_line_count(const Editor_Context *context, int buffer_index) {
    if (!context) return 0;

    EDITOR_ENTER_CONTEXT((Editor_Context *)context);
    int line_count = (buffer_index >= 0 && buffer_index < buffers.count) ? buffers.data[buffer_index].lines.count : 0;
    EDITOR_LEAVE_CONTEXT();

    return line_count;
}

bool editor_set_buffer_syntax(Editor_Context *context, int buffer_index, const char *syntax_name) {
    if (!context) return false;

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    if (buffer_index < 0 || buffer_index >= buffers.count) {
        editor_set_error(context, "Buffer index out of range");
        EDITOR_LEAVE_CONTEXT();
        return false;
    }

    Buffer *buffer = &buffers.data[buffer_index];

    if (!syntax_name || syntax_name[0] == '\0' || strcmp(syntax_name, "auto") == 0) {
        set_buffer_syntax_override(buffer, -1);
        EDITOR_LEAVE_CONTEXT();
        return true;
    }

    if (strcmp(syntax_name, "plain") == 0 || strcmp(syntax_name, "none") == 0) {
        set_buffer_syntax_override(buffer, -2);
        EDITOR_LEAVE_CONTEXT();
        return true;
    }

    int syntax_total = get_syntax_definition_count();

    for (int i = 0; i < syntax_total; i++) {
        if (strcmp(get_syntax_definition_name(i), syntax_name) == 0) {
            set_buffer_syntax_override(buffer, i);
            EDITOR_LEAVE_CONTEXT();
            return true;
        }
    }

    editor_set_error(context, "Unknown syntax name");
    EDITOR_LEAVE_CONTEXT();

    return false;
}

bool editor_get_cursor(Editor_Context *context, Editor_Cursor_Position *output_position) {
    if (!context || !output_position) return false;

    EDITOR_ENTER_CONTEXT(context);

    if (buffers.count == 0 || views.count == 0) {
        EDITOR_LEAVE_CONTEXT();
        return false;
    }

    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();

    if (!buffer || !view_state) {
        EDITOR_LEAVE_CONTEXT();
        return false;
    }

    int line_index = MIN(MAX(0, view_state->cursor_y), MAX(0, buffer->lines.count - 1));
    int byte_index = (buffer->lines.count > 0) ? clamp_utf8_byte_index(buffer->lines.data[line_index], view_state->cursor_x) : 0;
    int column     = 0;

    if (buffer->lines.count > 0) {
        String line = buffer->lines.data[line_index];
        int offset  = 0;

        while (offset < byte_index) {
            int next_offset = next_utf8_character_index(line, offset);

            if (next_offset <= offset) break;

            offset = next_offset;
            column += 1;
        }
    }

    *output_position = (Editor_Cursor_Position) {
        .line       = line_index,
        .column     = column,
        .byte_index = byte_index,
    };

    EDITOR_LEAVE_CONTEXT();

    return true;
}

bool editor_set_cursor(Editor_Context *context, int line, int column) {
    if (!context) return false;

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    if (buffers.count == 0 || views.count == 0) {
        editor_set_error(context, "No active buffer");
        EDITOR_LEAVE_CONTEXT();
        return false;
    }

    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();

    if (!buffer || !view_state || buffer->lines.count <= 0) {
        editor_set_error(context, "No active buffer");
        EDITOR_LEAVE_CONTEXT();
        return false;
    }

    int target_y      = MIN(MAX(0, line), buffer->lines.count - 1);
    String line_text  = buffer->lines.data[target_y];
    int target_column = MAX(0, column);
    int target_x      = 0;

    for (int character_index = 0; character_index < target_column && target_x < line_text.count; character_index++) {
        int next_x = next_utf8_character_index(line_text, target_x);

        if (next_x <= target_x) break;

        target_x = next_x;
    }

    clear_extra_cursors(view_state);
    reset_cursor_preferred_columns(view_state);

    view_state->has_selection = false;
    view_state->cursor_y      = target_y;
    view_state->cursor_x      = target_x;

    center_cursor_in_viewport(buffer, view_state);

    EDITOR_LEAVE_CONTEXT();

    return true;
}

bool editor_set_workspace_directory(Editor_Context *context, const char *path) {
    if (!context || !path || path[0] == '\0') return false;

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    set_workspace_directory(path);

    reset_temporary_storage();
    EDITOR_LEAVE_CONTEXT();

    return true;
}

bool editor_set_theme(Editor_Context *context, const char *theme_name) {
    if (!context || !theme_name || theme_name[0] == '\0') return false;

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    int theme_index = find_theme_index_by_name(string_from_constant_cstring((char *)theme_name));

    if (theme_index < 0) {
        editor_set_error(context, "Unknown theme name");
        EDITOR_LEAVE_CONTEXT();
        return false;
    }

    settings.theme_index = theme_index;

    EDITOR_LEAVE_CONTEXT();

    return true;
}

bool editor_set_setting(Editor_Context *context, const char *key, const char *value) {
    if (!context || !key || !value) return false;

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    String value_string = trim_string(string_from_constant_cstring((char *)value));
    bool found          = false;
    bool applied        = false;

    for (int i = 0; i < setting_descriptor_count; i++) {
        const Setting_Descriptor *descriptor = &setting_descriptors[i];

        if (strcmp(descriptor->key, key) != 0) continue;

        found               = true;
        void *value_pointer = get_setting_value_pointer(descriptor);

        if (descriptor->type == SETTING_BOOLEAN) {
            if (string_equals_cstring(value_string, "true")) {
                *(bool *)value_pointer = true;
                applied                = true;
            } else if (string_equals_cstring(value_string, "false")) {
                *(bool *)value_pointer = false;
                applied                = true;
            }
        } else if (descriptor->type == SETTING_INTEGER) {
            int parsed_value = 0;

            if (parse_strict_unsigned_integer(value_string, descriptor->maximum_integer, &parsed_value)) {
                *(int *)value_pointer = MIN(MAX(parsed_value, descriptor->minimum_integer), descriptor->maximum_integer);
                applied               = true;
            }
        } else if (descriptor->type == SETTING_CHOICE) {
            int parsed_index = find_setting_choice_index_by_name(descriptor, value_string);

            if (parsed_index >= 0) {
                *(int *)value_pointer = parsed_index;
                applied               = true;
            }
        } else if (descriptor->type == SETTING_THEME) {
            int parsed_index = find_theme_index_by_name(value_string);

            if (parsed_index >= 0) {
                *(int *)value_pointer = parsed_index;
                applied               = true;
            }
        }

        if (applied && value_pointer == &settings.git_indicators) {
            handle_git_indicators_setting_changed();
        }

        break;
    }

    if (!found) {
        editor_set_error(context, "Unknown setting key");
    } else if (!applied) {
        editor_set_error(context, "Invalid setting value");
    }

    reset_temporary_storage();
    EDITOR_LEAVE_CONTEXT();

    return applied;
}

bool editor_set_keybinding(Editor_Context *context, const char *action_name, const char *shortcut, bool add_mode) {
    if (!context || !action_name || !shortcut) return false;

    EDITOR_ENTER_CONTEXT(context);
    editor_clear_error(context);

    const Action *action = find_action_by_name(string_from_constant_cstring((char *)action_name));

    if (!action) {
        editor_set_error(context, "Unknown action name");
        EDITOR_LEAVE_CONTEXT();
        return false;
    }

    int parsed_key = 0;

    if (!parse_keybinding_shortcut(string_from_constant_cstring((char *)shortcut), &parsed_key)) {
        editor_set_error(context, "Invalid keybinding shortcut");
        EDITOR_LEAVE_CONTEXT();
        return false;
    }

    if (add_mode) {
        add_action_keybinding(action->id, parsed_key);
    } else {
        replace_action_keybinding(action->id, parsed_key);
    }

    reset_temporary_storage();
    EDITOR_LEAVE_CONTEXT();

    return true;
}
