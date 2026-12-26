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

#include <assert.h>
#include <errno.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define UNUSED(value) ((void)(value))
#define UNREACHABLE   do { assert(false); abort(); } while (0)
#define UNIMPLEMENTED do { assert(false); abort(); } while (0)

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

#ifndef EDITOR_VERSION
#define EDITOR_VERSION "unknown"
#endif

#define u8  uint8_t
#define u16 uint16_t
#define u32 uint32_t
#define u64 uint64_t

#define s8  int8_t
#define s16 int16_t
#define s32 int32_t
#define s64 int64_t

#define float32 float
#define float64 double

typedef struct editor_context Editor_Context;

typedef struct temporary_storage Temporary_Storage;
typedef struct thread_pool Thread_Pool;
typedef struct theme_cache_state Theme_Cache_State;
typedef struct settings_state Settings_State;
typedef struct buffer_module_state Buffer_Module_State;
typedef struct search_module_state Search_Module_State;
typedef struct buffer_info_state Buffer_Info_State;
typedef struct workspace_state Workspace_State;
typedef struct git_state Git_State;
typedef struct actions_state Actions_State;
typedef struct draw_state Draw_State;
typedef struct input_state Input_State;
typedef struct file_watcher_state File_Watcher_State;
typedef struct renderer Renderer;

#if defined(EDITOR_HEADLESS_LIBRARY)
typedef struct editor_draw_command Editor_Draw_Command;
#endif

struct editor_context {
    bool should_quit;
    int viewport_width;
    int viewport_height;

    bool enable_user_settings;
    bool enable_sessions;
    bool enable_git;
    bool enable_file_watcher;
    bool detached_mode;

    char last_error[512];
    char buffer_name_scratch[1024];

    void (*on_wakeup)(void *user_data);
    bool (*on_set_clipboard)(const char *text, size_t length, void *user_data);
    bool (*on_get_clipboard)(char **output_text, size_t *output_length, void *user_data);
    void (*on_free_clipboard)(char *text, void *user_data);
    void *user_data;

    int wakeup_pipe_file_descriptors[2];
    atomic_bool wakeup_pending;

    Temporary_Storage *temporary_storage;
    Thread_Pool *thread_pool;
    Theme_Cache_State *theme_cache;
    Settings_State *settings_state;
    Buffer_Module_State *buffer_state;
    Search_Module_State *search_state;
    Buffer_Info_State *buffer_info_state;
    Workspace_State *workspace_state;
    Git_State *git_state;
    Actions_State *actions_state;
    Draw_State *draw_state;
    Input_State *input_state;
    File_Watcher_State *file_watcher_state;

    Renderer *host_renderer;

#if defined(EDITOR_HEADLESS_LIBRARY)
    Editor_Draw_Command *public_frame_commands;
    int public_frame_command_capacity;
    int public_frame_command_count;
    char *public_frame_text_arena;
    size_t public_frame_text_capacity;
    size_t public_frame_text_used;
#endif
};

static _Thread_local Editor_Context *active_editor_context = NULL;

#define quit          (active_editor_context->should_quit)
#define window_width  (active_editor_context->viewport_width)
#define window_height (active_editor_context->viewport_height)

#include "allocator.c"
#include "array.c"
#include "string.c"
#include "platform/platform.c"
#include "thread_pool.c"
#include "themes/themes.c"
#include "editor/settings.c"

#include "file.c"
#include "utf8.c"
#include "editor/buffer.c"
#include "editor/text_input.c"
#include "editor/undo.c"
#include "editor/search.c"
#include "editor/editing.c"
#include "editor/viewport.c"
#include "editor/buffer_info.c"
#include "syntax/syntax.c"
#include "editor/workspace.c"
#include "editor/session.c"
#include "editor/git.c"
#include "editor/actions.c"
#include "editor/draw.c"
#if !defined(EDITOR_HEADLESS_LIBRARY)
#include "renderers/surface.c"
#include "renderers/terminal_input.c"
#include "renderers/terminal.c"
#if defined(EDITOR_ENABLE_RAYLIB)
#include "renderers/raylib.c"
#endif
#endif
#include "editor/input.c"

Editor_Context *editor_context_create_internal(void) {
    Editor_Context *context = calloc(1, sizeof(Editor_Context));

    if (!context) return NULL;

    context->viewport_width                  = 80;
    context->viewport_height                 = 24;
    context->wakeup_pipe_file_descriptors[0] = -1;
    context->wakeup_pipe_file_descriptors[1] = -1;

    atomic_init(&context->wakeup_pending, false);

    context->temporary_storage  = calloc(1, sizeof(Temporary_Storage));
    context->thread_pool        = calloc(1, sizeof(Thread_Pool));
    context->theme_cache        = calloc(1, sizeof(Theme_Cache_State));
    context->settings_state     = calloc(1, sizeof(Settings_State));
    context->buffer_state       = calloc(1, sizeof(Buffer_Module_State));
    context->search_state       = calloc(1, sizeof(Search_Module_State));
    context->buffer_info_state  = calloc(1, sizeof(Buffer_Info_State));
    context->workspace_state    = calloc(1, sizeof(Workspace_State));
    context->git_state          = calloc(1, sizeof(Git_State));
    context->actions_state      = calloc(1, sizeof(Actions_State));
    context->draw_state         = calloc(1, sizeof(Draw_State));
    context->input_state        = calloc(1, sizeof(Input_State));
    context->file_watcher_state = calloc(1, sizeof(File_Watcher_State));
    context->host_renderer      = calloc(1, sizeof(Renderer));

    if (!context->temporary_storage || !context->thread_pool || !context->theme_cache ||
        !context->settings_state || !context->buffer_state || !context->search_state ||
        !context->buffer_info_state || !context->workspace_state || !context->git_state ||
        !context->actions_state || !context->draw_state || !context->input_state ||
        !context->file_watcher_state || !context->host_renderer) {
        free(context->temporary_storage);
        free(context->thread_pool);
        free(context->theme_cache);
        free(context->settings_state);
        free(context->buffer_state);
        free(context->search_state);
        free(context->buffer_info_state);
        free(context->workspace_state);
        free(context->git_state);
        free(context->actions_state);
        free(context->draw_state);
        free(context->input_state);
        free(context->file_watcher_state);
        free(context->host_renderer);
        free(context);
        return NULL;
    }

    *context->temporary_storage = create_temporary_storage(DEFAULT_TEMPORARY_STORAGE_SIZE);

    Editor_Context *previous_context = active_editor_context;
    active_editor_context            = context;

    settings = (Settings) {
        .line_numbers                     = false,
        .line_wrap                        = false,
        .syntax_highlighting              = true,
        .highlight_current_line           = true,
        .highlight_matching_brackets      = true,
        .git_indicators                   = true,
        .indent_guides                    = true,
        .insert_spaces                    = false,
        .tab_width                        = 4,
        .font_size                        = SETTING_FONT_SIZE_DEFAULT,
        .detect_indentation               = true,
        .trim_trailing_whitespace_on_save = TRIM_TRAILING_WHITESPACE_EXCEPT_CURSOR_LINE,
        .theme_index                      = 0,
    };

    next_untitled_number             = 1;
    next_buffer_id                   = 1;
    editor_mode                      = MODE_NORMAL;
    quit_dialog_choice               = QUIT_CHOICE_SAVE;
    external_change_dialog_choice    = EXTERNAL_CHANGE_CHOICE_OVERWRITE;
    external_change_follow_up_action = SAVE_AS_ACTION_NONE;
    search_selected_index            = -1;
    buffer_dialog_text_input.text    = &buffer_dialog_query;
    search_text_input.text           = &search_query;

    atomic_init(&next_save_temporary_file_id, 0);
    atomic_init(&active_buffer_search_generation, 0);

    goto_line_text_input.text         = &goto_line_query;
    set_syntax_dialog_text_input.text = &set_syntax_dialog_query;

    file_explorer_text_input.text  = &file_explorer_query;
    folder_dialog_text_input.text  = &folder_dialog_query;
    save_as_text_input.text        = &save_as_input;
    save_as_filter_text_input.text = &save_as_filter_query;
    save_as_action                 = SAVE_AS_ACTION_NONE;
    save_as_focus                  = SAVE_AS_FOCUS_FILENAME;
    overwrite_dialog_choice        = OVERWRITE_CHOICE_CANCEL;
    folder_search_selected_index   = -1;

    atomic_init(&active_file_explorer_index_generation, 0);
    atomic_init(&active_file_explorer_filter_generation, 0);
    atomic_init(&active_save_as_index_generation, 0);
    atomic_init(&active_save_as_filter_generation, 0);
    atomic_init(&active_folder_search_session_id, 0);
    atomic_init(&active_folder_search_generation, 0);

    atomic_init(&active_git_global_generation, 0);

    action_dialog_text_input.text      = &action_dialog_query;
    keybindings_dialog_text_input.text = &keybindings_dialog_query;
    keybindings_capture                = KEYBINDING_CAPTURE_NONE;
    keybindings_capture_action_id      = ACTION_NONE;
    keybindings_pending_conflict_owner = ACTION_NONE;

    pending_renderer_index                     = -1;
    editor_scrollbar_dragging_view             = -1;
    cached_find_in_buffers_match_count         = -1;
    cached_find_in_buffers_maximum_width_limit = -1;
    cached_find_in_folder_match_count          = -1;
    cached_find_in_folder_maximum_width_limit  = -1;

    mouse_drag_mode        = MOUSE_DRAG_MODE_CHARACTER;
    mouse_drag_last_cell_x = -1;
    mouse_drag_last_cell_y = -1;
    mouse_last_click_x     = -1;
    mouse_last_click_y     = -1;
    mouse_last_click_view  = -1;

    platform_file_watcher_reset_state(context->file_watcher_state);

    active_editor_context = previous_context;

    return context;
}

void editor_context_destroy_internal(Editor_Context *context) {
    if (!context) return;

    Editor_Context *previous_context             = active_editor_context;
    Temporary_Storage *previous_temporary_storage = thread_temporary_storage;

    active_editor_context    = context;
    thread_temporary_storage = context->temporary_storage;

    cancel_all_background_searches();
    cancel_all_background_git_jobs();
    thread_pool_shutdown(context->thread_pool);
    shutdown_background_git_state();
    shutdown_background_search_state();
    free_all_dialog_text_inputs();
    free_all_buffers_and_views();
    free_buffer_module_resources();
    free_buffer_info_module_resources();
    free_actions_module_resources();
    free_workspace_module_resources();

    if (active_renderer != NULL && active_renderer->shutdown != NULL) {
        active_renderer->shutdown();
        active_renderer = NULL;
    }

    platform_file_watcher_shutdown();
    platform_wakeup_shutdown();

    destroy_temporary_storage(context->temporary_storage);

#if defined(EDITOR_HEADLESS_LIBRARY)
    free(context->public_frame_commands);
    free(context->public_frame_text_arena);
#endif

    free(context->temporary_storage);
    free(context->thread_pool);
    free(context->theme_cache);
    free(context->settings_state);
    free(context->buffer_state);
    free(context->search_state);
    free(context->buffer_info_state);
    free(context->workspace_state);
    free(context->git_state);
    free(context->actions_state);
    free(context->draw_state);
    free(context->input_state);
    free(context->file_watcher_state);
    free(context->host_renderer);
    free(context);

    active_editor_context    = previous_context;
    thread_temporary_storage = previous_temporary_storage;
}
