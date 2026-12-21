#define SESSION_FORMAT_VERSION             2
#define SESSION_FORMAT_VERSION_LEGACY      1
#define SESSION_MAXIMUM_BUFFERS            4096
#define SESSION_MAXIMUM_VIEWS              2
#define SESSION_MAXIMUM_STACK_ENTRIES      4096
#define SESSION_MAXIMUM_EXPANDED_ITEMS     4096
#define SESSION_MAXIMUM_STRING_BYTES       (1024 * 1024)

static const u8 session_file_magic[8] = { 'E', 'D', 'S', 'T', 'A', 'T', 'E', 0 };

typedef struct session_saved_buffer_record {
    String resolved_file_path;
    String display_filename;
    s32 untitled_number;
    s32 cursor_x;
    s32 cursor_y;
    s32 row_offset;
    s32 wrap_offset;
    s32 column_offset;
    bool manual_scroll;
    bool has_selection;
    s32 selection_anchor_x;
    s32 selection_anchor_y;
} Session_Saved_Buffer_Record;

typedef struct session_saved_view_entry {
    s32 buffer_index;
    s32 cursor_x;
    s32 cursor_y;
    s32 row_offset;
    s32 wrap_offset;
    s32 column_offset;
    bool manual_scroll;
    bool has_selection;
    s32 selection_anchor_x;
    s32 selection_anchor_y;
} Session_Saved_View_Entry;

typedef struct session_saved_view_record {
    Session_Saved_View_Entry *entries;
    int entry_count;
} Session_Saved_View_Record;

char *get_session_cache_directory_with_allocator(Allocator allocator) {
    char *base_cache_directory = platform_get_cache_directory(temporary_allocator);

    if (!base_cache_directory) return NULL;

    int base_length = (int)strlen(base_cache_directory);
    s64 total_size  = (s64)base_length + 10;
    char *buffer    = memory_allocate_uninitialized(allocator, total_size);

    snprintf(buffer, (size_t)total_size, "%s/sessions", base_cache_directory);

    return buffer;
}

String resolve_canonical_path_with_allocator(String path, Allocator allocator) {
    return platform_resolve_canonical_path(path, allocator);
}

void compute_session_path_hashes(String path, u64 *output_primary, u64 *output_secondary) {
    u64 primary   = UINT64_C(14695981039346656037);
    u64 secondary = UINT64_C(1099511628211);

    for (int i = 0; i < path.count; i++) {
        u64 byte  = (u64)path.data[i];
        primary   = (primary ^ byte) * UINT64_C(1099511628211);
        secondary = ((secondary << 5) + secondary + byte) ^ UINT64_C(0x9e3779b97f4a7c15);
    }

    *output_primary   = primary;
    *output_secondary = secondary;
}

char *get_workspace_session_path_with_allocator(String canonical_workspace, Allocator allocator) {
    char *cache_directory = get_session_cache_directory_with_allocator(temporary_allocator);

    if (!cache_directory || canonical_workspace.count == 0) return NULL;

    u64 primary   = 0;
    u64 secondary = 0;

    compute_session_path_hashes(canonical_workspace, &primary, &secondary);

    int directory_length = (int)strlen(cache_directory);
    s64 total_size       = (s64)directory_length + 1 + 16 + 1 + 16 + 8 + 1;
    char *output         = memory_allocate_uninitialized(allocator, total_size);

    snprintf(output, (size_t)total_size, "%s/%016llx_%016llx.session", cache_directory, (unsigned long long)primary, (unsigned long long)secondary);

    return output;
}

void session_append_u8(String *output, u8 value) {
    string_append_byte(output, value);
}

void session_append_u32(String *output, u32 value) {
    u8 bytes[4] = {
        (u8)(value & 0xffu),
        (u8)((value >> 8) & 0xffu),
        (u8)((value >> 16) & 0xffu),
        (u8)((value >> 24) & 0xffu),
    };

    string_append_bytes(output, bytes, 4);
}

void session_append_s32(String *output, s32 value) {
    session_append_u32(output, (u32)value);
}

void session_append_string(String *output, String text) {
    s32 length = (text.count > 0) ? (s32)text.count : 0;

    session_append_s32(output, length);

    if (length > 0) {
        string_append_bytes(output, text.data, length);
    }
}

bool session_read_u8(FILE *file, u8 *output_value) {
    return fread(output_value, 1, 1, file) == 1;
}

bool session_read_u32(FILE *file, u32 *output_value) {
    u8 bytes[4];

    if (fread(bytes, 1, 4, file) != 4) return false;

    *output_value = (u32)bytes[0] | ((u32)bytes[1] << 8) | ((u32)bytes[2] << 16) | ((u32)bytes[3] << 24);

    return true;
}

bool session_read_s32(FILE *file, s32 *output_value) {
    u32 raw_value = 0;

    if (!session_read_u32(file, &raw_value)) return false;

    *output_value = (s32)raw_value;

    return true;
}

bool session_read_string_with_allocator(FILE *file, int maximum_length, Allocator allocator, String *output_text) {
    s32 length = 0;

    if (!session_read_s32(file, &length))      return false;
    if (length < 0 || length > maximum_length) return false;

    if (length == 0) {
        *output_text = (String) { 0 };
        return true;
    }

    String text = string_new_uninitialized_with_capacity_and_allocator(length, allocator);

    if (fread(text.data, 1, (size_t)length, file) != (size_t)length) {
        if (allocator.procedure == default_allocator.procedure) {
            string_free(&text);
        }

        return false;
    }

    text.count   = length;
    *output_text = text;

    return true;
}

bool is_buffer_saved_in_session(const Buffer *buffer) {
    if (buffer->filename.count > 0)     return true;
    if (buffer->quit_discard_confirmed) return false;

    return true;
}

bool is_session_only_one_empty_buffer(void) {
    if (buffers.count == 0) return true;

    int saved_count      = 0;
    int first_saved      = -1;

    for (int i = 0; i < buffers.count; i++) {
        if (!is_buffer_saved_in_session(&buffers.data[i])) continue;

        saved_count += 1;

        if (first_saved == -1) {
            first_saved = i;
        }
    }

    if (saved_count == 0) return true;
    if (saved_count > 1)  return false;

    const Buffer *sole = &buffers.data[first_saved];

    return sole->filename.count == 0 && !sole->dirty && sole->lines.count == 1 && sole->lines.data[0].count == 0;
}

void delete_workspace_session(void) {
    if (!active_editor_context->enable_sessions) return;

    String canonical_workspace = resolve_canonical_path_with_allocator(workspace_directory, temporary_allocator);
    char *session_path         = get_workspace_session_path_with_allocator(canonical_workspace, temporary_allocator);

    if (session_path) {
        platform_delete_file(session_path);
    }
}

bool save_workspace_session(void) {
    if (!active_editor_context->enable_sessions) return false;

    String canonical_workspace = resolve_canonical_path_with_allocator(workspace_directory, temporary_allocator);
    char *cache_directory      = get_session_cache_directory_with_allocator(temporary_allocator);
    char *session_path         = get_workspace_session_path_with_allocator(canonical_workspace, temporary_allocator);

    if (!cache_directory || !session_path) return false;

    if (is_session_only_one_empty_buffer()) {
        platform_delete_file(session_path);
        return true;
    }

    if (!ensure_directory_exists(cache_directory)) return false;

    int *old_to_saved_index = memory_allocate_uninitialized(temporary_allocator, (s64)buffers.count * (s64)sizeof(int));
    int saved_buffer_count  = 0;

    for (int i = 0; i < buffers.count; i++) {
        if (is_buffer_saved_in_session(&buffers.data[i])) {
            old_to_saved_index[i] = saved_buffer_count++;
        } else {
            old_to_saved_index[i] = -1;
        }
    }

    String serialized = string_new_with_capacity_and_allocator(4096, temporary_allocator);

    string_append_bytes(&serialized, session_file_magic, (int)sizeof(session_file_magic));
    session_append_u32(&serialized, SESSION_FORMAT_VERSION);
    session_append_string(&serialized, canonical_workspace);
    session_append_s32(&serialized, (s32)next_untitled_number);
    session_append_s32(&serialized, (s32)current_view);
    session_append_s32(&serialized, (s32)saved_buffer_count);

    for (int i = 0; i < buffers.count; i++) {
        if (old_to_saved_index[i] < 0) continue;

        const Buffer *buffer      = &buffers.data[i];
        String resolved_file_path = { 0 };

        if (buffer->filename.count > 0) {
            resolved_file_path = resolve_canonical_path_with_allocator(buffer->filename, temporary_allocator);
        }

        session_append_string(&serialized, resolved_file_path);
        session_append_string(&serialized, buffer->filename);
        session_append_s32(&serialized, (s32)buffer->untitled_number);
    }

    int view_count = MIN(views.count, SESSION_MAXIMUM_VIEWS);
    session_append_s32(&serialized, (s32)view_count);

    for (int view_index = 0; view_index < view_count; view_index++) {
        const View *view = &views.data[view_index];
        int valid_count  = 0;

        for (int i = 0; i < view->buffer_stack.count; i++) {
            int raw_index = view->buffer_stack.data[i].buffer_index;

            if (raw_index >= 0 && raw_index < buffers.count && old_to_saved_index[raw_index] >= 0) {
                valid_count += 1;
            }
        }

        session_append_s32(&serialized, (s32)valid_count);

        for (int i = 0; i < view->buffer_stack.count; i++) {
            const View_Buffer_State *entry = &view->buffer_stack.data[i];
            int raw_index                  = entry->buffer_index;

            if (raw_index >= 0 && raw_index < buffers.count && old_to_saved_index[raw_index] >= 0) {
                session_append_s32(&serialized, (s32)old_to_saved_index[raw_index]);
                session_append_s32(&serialized, (s32)entry->cursor_x);
                session_append_s32(&serialized, (s32)entry->cursor_y);
                session_append_s32(&serialized, (s32)entry->row_offset);
                session_append_s32(&serialized, (s32)entry->wrap_offset);
                session_append_s32(&serialized, (s32)entry->column_offset);
                session_append_u8(&serialized, entry->manual_scroll ? 1 : 0);
                session_append_u8(&serialized, entry->has_selection ? 1 : 0);
                session_append_s32(&serialized, (s32)entry->selection_anchor_x);
                session_append_s32(&serialized, (s32)entry->selection_anchor_y);
            }
        }
    }

    session_append_s32(&serialized, (s32)expanded_directories.count);

    for (int i = 0; i < expanded_directories.count; i++) {
        session_append_string(&serialized, expanded_directories.data[i]);
    }

    return platform_write_file_atomically(session_path, serialized.data, (s64)serialized.count, false, NULL);
}

String compute_session_load_path(String canonical_workspace, String resolved_file_path, String display_filename, Allocator allocator) {
    if (canonical_workspace.count > 0 && resolved_file_path.count > canonical_workspace.count + 1 && memcmp(resolved_file_path.data, canonical_workspace.data, (size_t)canonical_workspace.count) == 0 && platform_is_path_separator(resolved_file_path.data[canonical_workspace.count])) {
        String relative_path = slice(resolved_file_path, canonical_workspace.count + 1, resolved_file_path.count - (canonical_workspace.count + 1));
        return join_path_with_allocator(workspace_directory, relative_path, allocator);
    }

    if (resolved_file_path.count > 0) {
        return resolved_file_path;
    }

    return display_filename;
}

void clear_all_editor_session_containers(void) {
    for (int i = 0; i < views.count; i++) {
        free_view(&views.data[i]);
    }

    views.count = 0;

    for (int i = 0; i < buffers.count; i++) {
        free_buffer(&buffers.data[i]);
    }

    buffers.count = 0;

    for (int i = 0; i < expanded_directories.count; i++) {
        string_free(&expanded_directories.data[i]);
    }

    expanded_directories.count = 0;

    current_buffer       = 0;
    current_view         = 0;
    next_untitled_number = 1;
}

void apply_saved_view_buffer_state(const Buffer *buffer, View_Buffer_State *view_state, const Session_Saved_View_Entry *entry) {
    assert(buffer->lines.count > 0);

    int clamped_y        = MIN(MAX(0, (int)entry->cursor_y), buffer->lines.count - 1);
    view_state->cursor_y = clamped_y;
    view_state->cursor_x = clamp_utf8_byte_index(buffer->lines.data[clamped_y], (int)entry->cursor_x);

    reset_cursor_preferred_columns(view_state);

    int maximum_row           = MAX(0, buffer->lines.count - 1);
    view_state->row_offset    = MIN(MAX(0, (int)entry->row_offset), maximum_row);
    view_state->wrap_offset   = MAX(0, (int)entry->wrap_offset);
    view_state->column_offset = MAX(0, (int)entry->column_offset);
    view_state->manual_scroll = entry->manual_scroll;
    view_state->has_selection = entry->has_selection;

    if (view_state->has_selection) {
        int anchor_y                   = MIN(MAX(0, (int)entry->selection_anchor_y), buffer->lines.count - 1);
        view_state->selection_anchor_y = anchor_y;
        view_state->selection_anchor_x = clamp_utf8_byte_index(buffer->lines.data[anchor_y], (int)entry->selection_anchor_x);

        collapse_empty_selection(view_state);
    }
}

bool load_workspace_session(void) {
    if (!active_editor_context->enable_sessions) return false;

    String canonical_workspace = resolve_canonical_path_with_allocator(workspace_directory, temporary_allocator);
    char *session_path         = get_workspace_session_path_with_allocator(canonical_workspace, temporary_allocator);

    if (!session_path) return false;

    FILE *file = platform_open_file(session_path, "rb");

    if (!file) return false;

    u8 magic[sizeof(session_file_magic)];
    u32 version = 0;

    if (fread(magic, 1, sizeof(magic), file) != sizeof(magic) || memcmp(magic, session_file_magic, sizeof(magic)) != 0 || !session_read_u32(file, &version)) {
        fclose(file);
        platform_delete_file(session_path);
        return false;
    }

    if (version > SESSION_FORMAT_VERSION) {
        fclose(file);
        return false;
    }

    if (version != SESSION_FORMAT_VERSION && version != SESSION_FORMAT_VERSION_LEGACY) {
        fclose(file);
        platform_delete_file(session_path);
        return false;
    }

    String saved_workspace = { 0 };

    if (!session_read_string_with_allocator(file, SESSION_MAXIMUM_STRING_BYTES, temporary_allocator, &saved_workspace)) {
        fclose(file);
        platform_delete_file(session_path);

        return false;
    }

    if (!strings_equal(saved_workspace, canonical_workspace)) {
        fclose(file);
        return false;
    }

    s32 saved_next_untitled_number = 1;
    s32 saved_current_view         = 0;
    s32 saved_buffer_count         = 0;

    if (!session_read_s32(file, &saved_next_untitled_number) || !session_read_s32(file, &saved_current_view) || !session_read_s32(file, &saved_buffer_count) || saved_buffer_count <= 0 || saved_buffer_count > SESSION_MAXIMUM_BUFFERS) {
        fclose(file);
        platform_delete_file(session_path);

        return false;
    }

    Session_Saved_Buffer_Record *saved_buffers = memory_allocate_uninitialized(temporary_allocator, (s64)saved_buffer_count * (s64)sizeof(Session_Saved_Buffer_Record));

    for (int i = 0; i < saved_buffer_count; i++) {
        Session_Saved_Buffer_Record *record = &saved_buffers[i];
        *record                             = (Session_Saved_Buffer_Record) { 0 };

        bool read_ok = session_read_string_with_allocator(file, SESSION_MAXIMUM_STRING_BYTES, temporary_allocator, &record->resolved_file_path);

        read_ok      = read_ok && session_read_string_with_allocator(file, SESSION_MAXIMUM_STRING_BYTES, temporary_allocator, &record->display_filename);
        read_ok      = read_ok && session_read_s32(file, &record->untitled_number);

        if (version == SESSION_FORMAT_VERSION_LEGACY) {
            u8 manual_scroll_byte = 0;
            u8 has_selection_byte = 0;

            read_ok = read_ok && session_read_s32(file, &record->cursor_x);
            read_ok = read_ok && session_read_s32(file, &record->cursor_y);
            read_ok = read_ok && session_read_s32(file, &record->row_offset);
            read_ok = read_ok && session_read_s32(file, &record->wrap_offset);
            read_ok = read_ok && session_read_s32(file, &record->column_offset);
            read_ok = read_ok && session_read_u8(file, &manual_scroll_byte);
            read_ok = read_ok && session_read_u8(file, &has_selection_byte);
            read_ok = read_ok && session_read_s32(file, &record->selection_anchor_x);
            read_ok = read_ok && session_read_s32(file, &record->selection_anchor_y);

            record->manual_scroll = (manual_scroll_byte != 0);
            record->has_selection = (has_selection_byte != 0);
        }

        if (!read_ok) {
            fclose(file);
            platform_delete_file(session_path);

            return false;
        }
    }

    s32 saved_view_count = 0;

    if (!session_read_s32(file, &saved_view_count) || saved_view_count < 0 || saved_view_count > SESSION_MAXIMUM_VIEWS) {
        fclose(file);
        platform_delete_file(session_path);

        return false;
    }

    Session_Saved_View_Record *saved_views = NULL;

    if (saved_view_count > 0) {
        saved_views = memory_allocate_uninitialized(temporary_allocator, (s64)saved_view_count * (s64)sizeof(Session_Saved_View_Record));
    }

    for (int view_index = 0; view_index < saved_view_count; view_index++) {
        s32 stack_count = 0;

        if (!session_read_s32(file, &stack_count) || stack_count < 0 || stack_count > SESSION_MAXIMUM_STACK_ENTRIES) {
            fclose(file);
            platform_delete_file(session_path);

            return false;
        }

        saved_views[view_index].entry_count = (int)stack_count;
        saved_views[view_index].entries     = NULL;

        if (stack_count > 0) {
            saved_views[view_index].entries = memory_allocate_uninitialized(temporary_allocator, (s64)stack_count * (s64)sizeof(Session_Saved_View_Entry));
        }

        for (int i = 0; i < stack_count; i++) {
            Session_Saved_View_Entry *entry = &saved_views[view_index].entries[i];
            *entry                          = (Session_Saved_View_Entry) { 0 };
            s32 buffer_index                = -1;

            if (!session_read_s32(file, &buffer_index) || buffer_index < 0 || buffer_index >= saved_buffer_count) {
                fclose(file);
                platform_delete_file(session_path);

                return false;
            }

            entry->buffer_index = buffer_index;

            if (version == SESSION_FORMAT_VERSION_LEGACY) {
                const Session_Saved_Buffer_Record *record = &saved_buffers[buffer_index];

                entry->cursor_x           = record->cursor_x;
                entry->cursor_y           = record->cursor_y;
                entry->row_offset         = record->row_offset;
                entry->wrap_offset        = record->wrap_offset;
                entry->column_offset      = record->column_offset;
                entry->manual_scroll      = record->manual_scroll;
                entry->has_selection      = record->has_selection;
                entry->selection_anchor_x = record->selection_anchor_x;
                entry->selection_anchor_y = record->selection_anchor_y;
            } else {
                u8 manual_scroll_byte = 0;
                u8 has_selection_byte = 0;

                bool read_ok = session_read_s32(file, &entry->cursor_x);
                read_ok      = read_ok && session_read_s32(file, &entry->cursor_y);
                read_ok      = read_ok && session_read_s32(file, &entry->row_offset);
                read_ok      = read_ok && session_read_s32(file, &entry->wrap_offset);
                read_ok      = read_ok && session_read_s32(file, &entry->column_offset);
                read_ok      = read_ok && session_read_u8(file, &manual_scroll_byte);
                read_ok      = read_ok && session_read_u8(file, &has_selection_byte);
                read_ok      = read_ok && session_read_s32(file, &entry->selection_anchor_x);
                read_ok      = read_ok && session_read_s32(file, &entry->selection_anchor_y);

                if (!read_ok) {
                    fclose(file);
                    platform_delete_file(session_path);

                    return false;
                }

                entry->manual_scroll = (manual_scroll_byte != 0);
                entry->has_selection = (has_selection_byte != 0);
            }
        }
    }

    s32 saved_expanded_count = 0;

    if (!session_read_s32(file, &saved_expanded_count) || saved_expanded_count < 0 || saved_expanded_count > SESSION_MAXIMUM_EXPANDED_ITEMS) {
        fclose(file);
        platform_delete_file(session_path);

        return false;
    }

    String *saved_expanded = NULL;

    if (saved_expanded_count > 0) {
        saved_expanded = memory_allocate_uninitialized(temporary_allocator, (s64)saved_expanded_count * (s64)sizeof(String));
    }

    for (int i = 0; i < saved_expanded_count; i++) {
        if (!session_read_string_with_allocator(file, SESSION_MAXIMUM_STRING_BYTES, temporary_allocator, &saved_expanded[i])) {
            fclose(file);
            platform_delete_file(session_path);

            return false;
        }
    }

    fclose(file);

    clear_all_editor_session_containers();

    typedef struct session_loaded_buffer_identity {
        String canonical_path;
        u64 device_id;
        u64 inode_number;
        bool has_file_identity;
        int buffer_index;
    } Session_Loaded_Buffer_Identity;

    Session_Loaded_Buffer_Identity *loaded_identities = memory_allocate_uninitialized(temporary_allocator, (s64)saved_buffer_count * (s64)sizeof(Session_Loaded_Buffer_Identity));
    int loaded_identity_count                         = 0;

    int *remapped_buffer_indices = memory_allocate_uninitialized(temporary_allocator, (s64)saved_buffer_count * (s64)sizeof(int));
    int highest_untitled_number  = 0;

    for (int i = 0; i < saved_buffer_count; i++) {
        Temporary_Storage_Mark loop_mark    = temporary_storage_mark();
        Session_Saved_Buffer_Record *record = &saved_buffers[i];
        remapped_buffer_indices[i]          = -1;

        if (record->resolved_file_path.count > 0 || record->display_filename.count > 0) {
            String load_path             = compute_session_load_path(canonical_workspace, record->resolved_file_path, record->display_filename, temporary_allocator);
            char *load_path_cstring      = to_cstring_with_allocator(load_path, temporary_allocator);
            Platform_File_Info file_information = platform_get_file_info(load_path_cstring);
            String canonical_load_path          = file_information.exists
                ? platform_resolve_canonical_path(load_path, temporary_allocator)
                : load_path;

            int existing = -1;

            for (int identity_index = 0; identity_index < loaded_identity_count; identity_index++) {
                const Session_Loaded_Buffer_Identity *identity = &loaded_identities[identity_index];

                if (file_information.exists && identity->has_file_identity && file_information.device_id == identity->device_id && file_information.inode_number == identity->inode_number) {
                    existing = identity->buffer_index;
                    break;
                }

                if (strings_equal(canonical_load_path, identity->canonical_path)) {
                    existing = identity->buffer_index;
                    break;
                }
            }

            if (existing != -1) {
                remapped_buffer_indices[i] = existing;
                temporary_storage_restore(loop_mark);
                continue;
            }

            Read_Entire_File_Result result = read_text_file(load_path);

            if (result.error) {
                temporary_storage_restore(loop_mark);
                continue;
            }

            Line_Ending detected_line_ending = LINE_ENDING_LF;
            Array_String lines               = build_borrowed_lines_from_content(result.content, &detected_line_ending);

            Buffer buffer = {
                .id                  = allocate_buffer_id(),
                .lines               = lines,
                .raw_content         = result.content,
                .borrowed_line_count = count_borrowed_buffer_lines(&lines),
                .filename            = string_clone(load_path),
                .line_ending         = detected_line_ending,
            };

            array_buffer_add(&buffers, buffer);

            Buffer *restored = &buffers.data[buffers.count - 1];

            record_saved_buffer_state(restored);
            record_buffer_disk_state(restored);
            detect_buffer_indentation(restored);
            schedule_buffer_git_refresh(restored);

            int new_buffer_index       = buffers.count - 1;
            remapped_buffer_indices[i] = new_buffer_index;

            String stored_canonical = string_clone_with_allocator(canonical_load_path, default_allocator);

            loaded_identities[loaded_identity_count++] = (Session_Loaded_Buffer_Identity) {
                .canonical_path    = stored_canonical,
                .device_id         = file_information.device_id,
                .inode_number      = file_information.inode_number,
                .has_file_identity = file_information.exists,
                .buffer_index      = new_buffer_index,
            };
        } else {
            Array_String lines = array_string_new();

            array_string_add(&lines, string_new());

            int restored_untitled = MAX(1, (int)record->untitled_number);

            if (restored_untitled > highest_untitled_number) {
                highest_untitled_number = restored_untitled;
            }

            Buffer buffer = {
                .id              = allocate_buffer_id(),
                .lines           = lines,
                .untitled_number = restored_untitled,
            };

            array_buffer_add(&buffers, buffer);

            Buffer *restored = &buffers.data[buffers.count - 1];

            record_saved_buffer_state(restored);

            remapped_buffer_indices[i] = buffers.count - 1;
        }

        temporary_storage_restore(loop_mark);
    }

    for (int identity_index = 0; identity_index < loaded_identity_count; identity_index++) {
        string_free(&loaded_identities[identity_index].canonical_path);
    }

    if (buffers.count == 0) {
        return false;
    }

    int target_restored_view_index = 0;

    for (int view_index = 0; view_index < saved_view_count; view_index++) {
        View view = { 0 };

        for (int i = 0; i < saved_views[view_index].entry_count; i++) {
            const Session_Saved_View_Entry *saved_entry = &saved_views[view_index].entries[i];
            int remapped                                = remapped_buffer_indices[saved_entry->buffer_index];

            if (remapped < 0) continue;

            if (!view_contains_buffer(&view, remapped)) {
                View_Buffer_State view_state = {
                    .buffer_index = remapped,
                };

                apply_saved_view_buffer_state(&buffers.data[remapped], &view_state, saved_entry);
                array_view_buffer_state_add(&view.buffer_stack, view_state);
            }
        }

        if (view.buffer_stack.count > 0) {
            array_view_add(&views, view);

            if (view_index == (int)saved_current_view) {
                target_restored_view_index = views.count - 1;
            }
        } else {
            free_view(&view);
        }
    }

    if (views.count == 0) {
        View fallback = { 0 };

        for (int i = 0; i < buffers.count; i++) {
            array_view_buffer_state_add(&fallback.buffer_stack, (View_Buffer_State) { .buffer_index = i });
        }

        array_view_add(&views, fallback);

        target_restored_view_index = 0;
    }

    current_view         = MIN(MAX(0, target_restored_view_index), views.count - 1);
    View *active_view    = &views.data[current_view];
    current_buffer       = active_view->buffer_stack.data[active_view->buffer_stack.count - 1].buffer_index;
    next_untitled_number = MAX(MAX(1, (int)saved_next_untitled_number), highest_untitled_number + 1);

    for (int i = 0; i < saved_expanded_count; i++) {
        array_string_add(&expanded_directories, string_clone(saved_expanded[i]));
    }

    editor_mode = MODE_NORMAL;

    sync_open_buffer_file_watches();

    return true;
}
