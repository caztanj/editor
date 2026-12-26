#include "core.c"

const Renderer *const renderers[] = {
    &terminal_renderer,
#if defined(EDITOR_ENABLE_RAYLIB)
    &raylib_renderer,
#endif
};

const int renderer_count = (int)(sizeof(renderers) / sizeof(renderers[0]));

int get_renderer_count(void) {
    return renderer_count;
}

int get_active_renderer_index(void) {
    return active_renderer_index;
}

const char *get_renderer_label(int index) {
    if (index < 0 || index >= renderer_count) return "";

    return renderers[index]->label;
}

int find_renderer_index_by_name(const char *name) {
    if (!name) return -1;

    for (int i = 0; i < renderer_count; i++) {
        if (strcmp(renderers[i]->name, name) == 0) {
            return i;
        }
    }

    return -1;
}

typedef enum {
    CLI_PARSE_CONTINUE,
    CLI_PARSE_EXIT_OK,
    CLI_PARSE_EXIT_ERROR,
} Cli_Parse_Status;

typedef struct cli_options {
    int initial_renderer_index;
    bool detached;
    char **positional_arguments;
    int positional_count;
} Cli_Options;

typedef struct parsed_file_location {
    char *path;
    bool has_line;
    int line_number;
    bool has_column;
    int column_number;
} Parsed_File_Location;

void print_cli_usage(const char *program_name) {
    const char *display_name = (program_name && program_name[0] != '\0') ? program_name : "editor";

    printf("Usage: %s [options] [--] [file[:line[:column]] | directory ...]\n\n", display_name);
    printf("Options:\n");
    printf("  -h, --help      Show this help message and exit\n");
    printf("  -v, --version   Show version information and exit\n");
    printf("  --terminal      Start with the terminal renderer\n");
#if defined(EDITOR_ENABLE_RAYLIB)
    printf("  --raylib        Start with the Raylib graphical renderer\n");
    printf("  --detached      Detach from the terminal (requires --raylib)\n");
#endif
    printf("  --              Treat remaining arguments as file or directory paths\n\n");
    printf("Examples:\n");
    printf("  %s main.c:42\n", display_name);
    printf("  %s main.c:42:10\n", display_name);
    printf("  %s -- -file.txt\n", display_name);
}

Cli_Parse_Status parse_cli_arguments(int argc, char *argv[], Allocator allocator, Cli_Options *output_options) {
    const char *display_name = (argc > 0 && argv[0] && argv[0][0] != '\0') ? argv[0] : "editor";

    *output_options = (Cli_Options) {
        .initial_renderer_index = 0,
        .positional_arguments   = memory_allocate(allocator, (s64)MAX(1, argc) * (s64)sizeof(char *)),
        .positional_count       = 0,
    };

    bool end_of_options = false;

    for (int i = 1; i < argc; i++) {
        char *argument = argv[i];

        if (!argument) continue;

        if (!end_of_options) {
            if (strcmp(argument, "--") == 0) {
                end_of_options = true;
                continue;
            }

            if (strcmp(argument, "-h") == 0 || strcmp(argument, "--help") == 0) {
                print_cli_usage(display_name);
                return CLI_PARSE_EXIT_OK;
            }

            if (strcmp(argument, "-v") == 0 || strcmp(argument, "--version") == 0) {
                printf("editor version %s\n", EDITOR_VERSION);
                return CLI_PARSE_EXIT_OK;
            }

            if (strcmp(argument, "--terminal") == 0) {
                int found_index = find_renderer_index_by_name("terminal");

                if (found_index >= 0) {
                    output_options->initial_renderer_index = found_index;
                }

                continue;
            }

            if (strcmp(argument, "--raylib") == 0) {
                int found_index = find_renderer_index_by_name("raylib");

                if (found_index < 0) {
                    fprintf(stderr, "Error: '--raylib' is not available in this build\n");
                    return CLI_PARSE_EXIT_ERROR;
                }

                output_options->initial_renderer_index = found_index;
                continue;
            }

            if (strcmp(argument, "--detached") == 0) {
                output_options->detached = true;
                continue;
            }

            if (argument[0] == '-' && argument[1] != '\0') {
                fprintf(stderr, "Error: unknown option '%s'\n", argument);
                fprintf(stderr, "Try '%s --help' for more information.\n", display_name);
                return CLI_PARSE_EXIT_ERROR;
            }
        }

        output_options->positional_arguments[output_options->positional_count++] = argument;
    }

    if (output_options->detached) {
        int raylib_index = find_renderer_index_by_name("raylib");

        if (raylib_index < 0) {
            fprintf(stderr, "Error: '--detached' requires '--raylib', which is not available in this build\n");
            return CLI_PARSE_EXIT_ERROR;
        }

        if (output_options->initial_renderer_index != raylib_index) {
            fprintf(stderr, "Error: '--detached' can only be used together with '--raylib'\n");
            return CLI_PARSE_EXIT_ERROR;
        }
    }

    return CLI_PARSE_CONTINUE;
}

bool is_existing_regular_or_non_directory_path(String path) {
    if (path.count <= 0) return false;

    char *path_cstring                  = to_cstring_with_allocator(path, temporary_allocator);
    Platform_File_Info file_information = platform_get_file_info(path_cstring);

    return file_information.exists && !file_information.is_directory;
}

Parsed_File_Location parse_file_location_argument(const char *argument, Allocator allocator) {
    Parsed_File_Location result = {
        .path = (char *)argument,
    };

    if (!argument || argument[0] == '\0') return result;
    if (platform_get_file_info(argument).exists) return result;

    String text = string_from_constant_cstring((char *)argument);

    if (text.count > 0 && text.data[text.count - 1] == ':') {
        text.count -= 1;
    }

    int last_colon = -1;

    for (int i = text.count - 1; i >= 0; i--) {
        if (text.data[i] == ':') {
            last_colon = i;
            break;
        }
    }

    if (last_colon <= 0 || last_colon >= text.count - 1) return result;

    String last_part = slice(text, last_colon + 1, text.count - last_colon - 1);
    int last_value   = 0;

    if (!parse_strict_unsigned_integer(last_part, 100000000, &last_value) || last_value <= 0) {
        return result;
    }

    int previous_colon = -1;

    for (int i = last_colon - 1; i >= 0; i--) {
        if (text.data[i] == ':') {
            previous_colon = i;
            break;
        }
    }

    if (previous_colon > 0) {
        String middle_part = slice(text, previous_colon + 1, last_colon - previous_colon - 1);
        int middle_value   = 0;

        if (parse_strict_unsigned_integer(middle_part, 100000000, &middle_value) && middle_value > 0) {
            String candidate_path = slice(text, 0, previous_colon);

            if (is_existing_regular_or_non_directory_path(candidate_path)) {
                result.path          = to_cstring_with_allocator(candidate_path, allocator);
                result.has_line      = true;
                result.line_number   = middle_value;
                result.has_column    = true;
                result.column_number = last_value;

                return result;
            }
        }
    }

    String candidate_path = slice(text, 0, last_colon);

    if (is_existing_regular_or_non_directory_path(candidate_path)) {
        result.path        = to_cstring_with_allocator(candidate_path, allocator);
        result.has_line    = true;
        result.line_number = last_value;
    }

    return result;
}

void request_renderer_switch(int target_index) {
    if (active_editor_context != NULL && active_editor_context->detached_mode) return;
    if (target_index < 0 || target_index >= renderer_count) return;
    if (target_index == active_renderer_index) return;

    pending_renderer_index = target_index;
}

bool switch_active_renderer(int target_index) {
    if (target_index < 0 || target_index >= renderer_count) return false;

    const Renderer *previous_renderer   = active_renderer;
    int previous_index                  = active_renderer_index;
    const Renderer *next_renderer       = renderers[target_index];
    int selected_setting_descriptor_index = (editor_mode == MODE_SETTINGS) ? get_visible_setting_descriptor_index(settings_dialog_index) : -1;

    if (previous_renderer != NULL && previous_renderer->shutdown != NULL) {
        previous_renderer->shutdown();
    }

    if (next_renderer->initialize != NULL && !next_renderer->initialize()) {
        if (previous_renderer != NULL && previous_renderer->initialize != NULL && previous_renderer->initialize()) {
            active_renderer       = previous_renderer;
            active_renderer_index = previous_index;

            reset_transient_input_state();

            if (active_renderer->get_viewport_size != NULL) {
                active_renderer->get_viewport_size(&window_width, &window_height);
            }
        } else {
            active_renderer = NULL;
        }

        return false;
    }

    active_renderer       = next_renderer;
    active_renderer_index = target_index;

    if (editor_mode == MODE_SETTINGS) {
        int next_visible_index    = find_visible_setting_index_for_descriptor(selected_setting_descriptor_index);
        int visible_setting_count = get_visible_setting_count();

        if (next_visible_index >= 0) {
            settings_dialog_index = next_visible_index;
        } else if (visible_setting_count > 0) {
            settings_dialog_index = MIN(MAX(0, settings_dialog_index), visible_setting_count - 1);
        } else {
            settings_dialog_index = 0;
        }

        dialog_scroll_follow_selection(&settings_dialog_scroll);
    }

    reset_transient_input_state();

    if (active_renderer->get_viewport_size != NULL) {
        active_renderer->get_viewport_size(&window_width, &window_height);
    }

    return true;
}

bool apply_pending_renderer_switch(void) {
    if (pending_renderer_index < 0) return false;

    int target_index       = pending_renderer_index;
    pending_renderer_index = -1;

    return switch_active_renderer(target_index);
}

typedef struct pending_cli_cursor_location {
    int buffer_index;
    int line_number;
    int column_number;
} Pending_Cli_Cursor_Location;

bool open_file(char *filename) {
    String filename_string = string_from_constant_cstring(filename);
    int existing           = find_open_buffer_by_path(filename_string);

    if (existing != -1) {
        push_buffer_to_current_view(existing);
        reset_temporary_storage();
        return true;
    }

    int error_number                 = 0;
    Platform_File_Read_Status status = new_buffer_from_file(filename_string, &error_number);

    if (status == PLATFORM_FILE_READ_OK) {
        reset_temporary_storage();
        return true;
    }

    if (status == PLATFORM_FILE_READ_NOT_FOUND) {
        new_buffer();

        Buffer *buffer                  = get_current_buffer();
        buffer->filename                = string_from_cstring(filename);
        buffer->untitled_number         = 0;
        buffer->syntax_detection_cached = false;

        schedule_buffer_git_refresh(buffer);
        sync_open_buffer_file_watches();
        reset_temporary_storage();

        return true;
    }

    fprintf(stderr, "Error: cannot open '%s': %s\n", filename, get_file_read_error_reason(status, error_number));
    reset_temporary_storage();

    return false;
}

bool open_cli_file_argument(const char *argument, Pending_Cli_Cursor_Location *output_location, bool *output_has_location) {
    if (output_has_location != NULL) {
        *output_has_location = false;
    }

    Parsed_File_Location location = parse_file_location_argument(argument, temporary_allocator);
    bool opened                   = open_file(location.path);

    if (opened && location.has_line && output_location != NULL && output_has_location != NULL) {
        *output_location = (Pending_Cli_Cursor_Location) {
            .buffer_index  = current_buffer,
            .line_number   = location.line_number,
            .column_number = location.has_column ? location.column_number : 1,
        };
        *output_has_location = true;
    }

    reset_temporary_storage();

    return opened;
}

void apply_pending_cli_cursor_locations(const Pending_Cli_Cursor_Location *locations, int location_count) {
    if (!locations || location_count <= 0 || views.count <= 0) return;

    View *active_view = get_current_view();

    for (int i = 0; i < location_count; i++) {
        Pending_Cli_Cursor_Location location = locations[i];

        if (location.buffer_index < 0 || location.buffer_index >= buffers.count) continue;

        Buffer *buffer                = &buffers.data[location.buffer_index];
        View_Buffer_State *view_state = find_view_buffer_state(active_view, location.buffer_index);

        if (!view_state || buffer->lines.count <= 0) continue;

        int target_y      = MIN(MAX(0, location.line_number - 1), buffer->lines.count - 1);
        String line       = buffer->lines.data[target_y];
        int target_column = MAX(0, location.column_number - 1);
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
}

int main(int argc, char *argv[]) {
    Cli_Options cli_options     = { 0 };
    Cli_Parse_Status cli_status = parse_cli_arguments(argc, argv, default_allocator, &cli_options);

    if (cli_status == CLI_PARSE_EXIT_OK) {
        memory_free(default_allocator, cli_options.positional_arguments);
        return 0;
    }

    if (cli_status == CLI_PARSE_EXIT_ERROR) {
        memory_free(default_allocator, cli_options.positional_arguments);
        return 1;
    }

    Platform_Detach_Handle detach_handle = {
        .status_write_file_descriptor = -1,
        .active                       = false,
    };

    if (cli_options.detached) {
        Platform_Detach_Begin_Result detach_result = platform_detach_begin(&detach_handle);

        if (detach_result == PLATFORM_DETACH_PARENT_OK) {
            memory_free(default_allocator, cli_options.positional_arguments);
            return 0;
        }

        if (detach_result != PLATFORM_DETACH_CHILD) {
            memory_free(default_allocator, cli_options.positional_arguments);
            return 1;
        }
    }

    Editor_Context *context = editor_context_create_internal();

    if (!context) {
        memory_free(default_allocator, cli_options.positional_arguments);
        platform_detach_fail(&detach_handle, "Error: out of memory initializing editor context\n");

        if (!cli_options.detached) {
            fprintf(stderr, "Error: out of memory initializing editor context\n");
        }

        return 1;
    }

    context->enable_user_settings = true;
    context->enable_sessions      = true;
    context->enable_git           = true;
    context->enable_file_watcher  = true;
    context->detached_mode        = cli_options.detached;

    active_editor_context    = context;
    thread_temporary_storage = context->temporary_storage;

    load_settings();
    load_user_keybindings();
    reset_temporary_storage();

    initialize_background_search_state();
    initialize_background_git_state();
    platform_wakeup_initialize();
    platform_file_watcher_initialize();
    thread_pool_initialize(&global_thread_pool, 0);

    bool opened_directory = false;

    for (int i = 0; i < cli_options.positional_count; i++) {
        if (is_directory_path(cli_options.positional_arguments[i])) {
            set_workspace_directory(cli_options.positional_arguments[i]);
            opened_directory = true;
        }
    }

    if (!opened_directory) {
        set_workspace_directory(".");
    }

    load_workspace_session();
    reset_temporary_storage();

    Pending_Cli_Cursor_Location *pending_cli_locations = NULL;
    int pending_cli_location_count                     = 0;

    if (cli_options.positional_count > 0) {
        pending_cli_locations = memory_allocate_uninitialized(default_allocator, (s64)cli_options.positional_count * (s64)sizeof(Pending_Cli_Cursor_Location));
    }

    for (int i = cli_options.positional_count - 1; i >= 0; i--) {
        if (!is_directory_path(cli_options.positional_arguments[i])) {
            Pending_Cli_Cursor_Location pending_location = { 0 };
            bool has_pending_location                    = false;

            open_cli_file_argument(cli_options.positional_arguments[i], &pending_location, &has_pending_location);

            if (has_pending_location && pending_cli_locations != NULL) {
                pending_cli_locations[pending_cli_location_count++] = pending_location;
            }
        }
    }

    memory_free(default_allocator, cli_options.positional_arguments);
    cli_options.positional_arguments = NULL;
    cli_options.positional_count     = 0;

    if (cli_options.detached) {
        if (!switch_active_renderer(cli_options.initial_renderer_index)) {
            platform_detach_fail(&detach_handle, "Error: failed to initialize Raylib renderer\n");
            memory_free(default_allocator, pending_cli_locations);
            editor_context_destroy_internal(context);
            return 1;
        }

        platform_detach_complete(&detach_handle);
    } else if (!switch_active_renderer(cli_options.initial_renderer_index)) {
        if (cli_options.initial_renderer_index == 0 || !switch_active_renderer(0)) {
            memory_free(default_allocator, pending_cli_locations);
            editor_context_destroy_internal(context);
            return 1;
        }
    }

    apply_pending_cli_cursor_locations(pending_cli_locations, pending_cli_location_count);
    memory_free(default_allocator, pending_cli_locations);
    pending_cli_locations      = NULL;
    pending_cli_location_count = 0;

    if (buffers.count == 0) {
        new_buffer();
        if (opened_directory) {
            open_file_explorer();
        }
    }

    bool needs_redraw        = true;
    int last_rendered_width  = -1;
    int last_rendered_height = -1;

    while (!quit) {
        if (pending_renderer_index >= 0) {
            (void)apply_pending_renderer_switch();
            last_rendered_width  = -1;
            last_rendered_height = -1;
            needs_redraw         = true;
        }

        if (active_renderer == NULL) {
            quit = true;
            break;
        }

        if (active_renderer->get_viewport_size != NULL) {
            active_renderer->get_viewport_size(&window_width, &window_height);
        }

        if (poll_background_search_results()) {
            needs_redraw = true;
        }

        if (poll_background_git_results()) {
            needs_redraw = true;
        }

        if (platform_file_watcher_has_pending_events()) {
            if (poll_external_file_changes()) {
                needs_redraw = true;
            }
        }

        if (update_active_dialog_scroll_animation()) {
            needs_redraw = true;
        }

        if (update_editor_scroll_animations()) {
            needs_redraw = true;
        }

        if (needs_redraw || window_width != last_rendered_width || window_height != last_rendered_height) {
            render_one_frame(active_renderer);

            last_rendered_width  = window_width;
            last_rendered_height = window_height;
            needs_redraw         = false;
        }

        Input_Event event = { 0 };

        if (active_renderer->poll_event(&event, true)) {
            if (process_input_event(&event)) {
                needs_redraw = true;
            }

            int batched_events = 0;

            while (!quit && pending_renderer_index < 0 && active_renderer->has_pending_events != NULL && active_renderer->has_pending_events() && batched_events < 256) {
                reset_temporary_storage();

                Input_Event batched_event = { 0 };

                if (!active_renderer->poll_event(&batched_event, false)) break;

                if (process_input_event(&batched_event)) {
                    needs_redraw = true;
                }

                batched_events += 1;
            }
        }

        reset_temporary_storage();
    }

    editor_context_destroy_internal(context);

    return 0;
}
