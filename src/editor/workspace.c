#define MAXIMUM_DIRECTORY_DEPTH              64
#define MAXIMUM_FOLDER_SEARCH_MATCHES        2000
#define MAXIMUM_SEARCH_FILE_BYTES            (4 * 1024 * 1024)
#define MAXIMUM_FOLDER_PREVIEW_BYTES         512
#define MAXIMUM_RECENTLY_OPENED_FILES        32
#define MAXIMUM_FILE_EXPLORER_FILTER_RESULTS 2000

typedef struct directory_identity {
    u64 device_id;
    u64 inode_number;
} Directory_Identity;

typedef struct gitignore_rule {
    String base_directory;
    String pattern;
    bool negated;
    bool directory_only;
    bool match_full_path;
} Gitignore_Rule;

ARRAY_OF(Gitignore_Rule, gitignore_rule, Gitignore_Rule)

typedef struct directory_item {
    String name;
    String relative_path;
    String full_path;
    bool is_directory;
    bool is_symbolic_link;
} Directory_Item;

ARRAY_OF(Directory_Item, directory_item, Directory_Item)

typedef struct file_tree_entry {
    String name;
    String relative_path;
    String full_path;
    int depth;
    int parent_index;
    bool is_directory;
    bool is_expanded;
    bool has_children;
} File_Tree_Entry;

ARRAY_OF(File_Tree_Entry, file_tree_entry, File_Tree_Entry)

typedef struct folder_file_entry {
    String relative_path;
    String full_path;
    u64 search_character_mask;
} Folder_File_Entry;

ARRAY_OF(Folder_File_Entry, folder_file_entry, Folder_File_Entry)

typedef struct folder_search_match {
    String file_path;
    String display_path;
    String line_preview;
    const Syntax_Definition *syntax;
    Syntax_Line_State syntax_state;
    int x;
    int preview_match_x;
    int y;
    int length;
    int score;
    int file_index;
} Folder_Search_Match;

ARRAY_OF(Folder_Search_Match, folder_search_match, Folder_Search_Match)

typedef struct workspace_file_list {
    atomic_int reference_count;
    Array_Folder_File_Entry entries;
} Workspace_File_List;

typedef struct folder_search_open_buffer_entry {
    String normalized_path;
    String basename;
    String original_basename;
    Array_String lines;
    const Syntax_Definition *syntax;
    u64 device_id;
    u64 inode_number;
    bool has_file_identity;
} Folder_Search_Open_Buffer_Entry;

typedef struct folder_search_open_buffers {
    atomic_int reference_count;
    Folder_Search_Open_Buffer_Entry *entries;
    int entry_count;
} Folder_Search_Open_Buffers;

typedef struct file_explorer_index_job {
    Editor_Context *context;
    u64 generation;
    String root_directory;
} File_Explorer_Index_Job;

typedef struct file_explorer_boost_context {
    String active_file_path;
    String active_directory_path;
    Array_String recent_file_paths;
} File_Explorer_Boost_Context;

typedef struct file_explorer_filter_job {
    Editor_Context *context;
    u64 generation;
    String query;
    String path_query;
    Array_Int candidate_subset;
    bool has_candidate_subset;
    File_Explorer_Boost_Context boost_context;
    Workspace_File_List *file_list;
} File_Explorer_Filter_Job;

typedef enum {
    FOLDER_DIALOG_ENTRY_CURRENT,
    FOLDER_DIALOG_ENTRY_PARENT,
    FOLDER_DIALOG_ENTRY_SUBDIRECTORY,
} Folder_Dialog_Entry_Kind;

typedef struct folder_dialog_entry {
    Folder_Dialog_Entry_Kind kind;
    String name;
    String full_path;
} Folder_Dialog_Entry;

ARRAY_OF(Folder_Dialog_Entry, folder_dialog_entry, Folder_Dialog_Entry)

typedef enum {
    SAVE_AS_FOCUS_FILENAME,
    SAVE_AS_FOCUS_FILTER,
} Save_As_Focus;

typedef struct save_as_index_job {
    Editor_Context *context;
    u64 generation;
    String root_directory;
} Save_As_Index_Job;

typedef struct save_as_filter_job {
    Editor_Context *context;
    u64 generation;
    String query;
    Workspace_File_List *directory_list;
} Save_As_Filter_Job;

typedef struct folder_search_index_job {
    Editor_Context *context;
    u64 session_id;
    String root_directory;
} Folder_Search_Index_Job;

typedef struct folder_search_job {
    Editor_Context *context;
    u64 generation;
    String query;
    bool case_sensitive;
    bool whole_word;
    bool syntax_highlighting_enabled;
    Workspace_File_List *file_list;
    Folder_Search_Open_Buffers *open_buffers;

    atomic_int next_file_index;
    atomic_int remaining_workers;
    atomic_int match_cutoff_file_index;

    Platform_Mutex *merge_mutex;
    Array_Folder_Search_Match merged_matches;
    bool has_minimum_score;
    int minimum_score;
    u64 last_publish_time_milliseconds;
    u64 next_snapshot_sequence;
} Folder_Search_Job;

struct workspace_state {
    String workspace_directory;

    Array_File_Tree_Entry file_tree_entries;
    Array_String expanded_directories;
    int file_explorer_index;
    Dialog_Scroll_State file_explorer_scroll;
    String file_explorer_query;
    Text_Input file_explorer_text_input;
    Workspace_File_List *file_explorer_files;
    Workspace_File_List *file_explorer_displayed_files;
    Array_Int file_explorer_filtered_entries;
    bool file_explorer_filtered_truncated;
    String file_explorer_last_completed_path_query;
    bool file_explorer_last_filter_complete;
    bool file_explorer_indexing;
    bool file_explorer_filtering;
    Array_String recently_opened_file_paths;

    atomic_uint_fast64_t active_file_explorer_index_generation;
    atomic_uint_fast64_t active_file_explorer_filter_generation;
    Platform_Mutex *file_explorer_result_mutex;
    bool file_explorer_has_published_files;
    u64 file_explorer_published_files_generation;
    Workspace_File_List *file_explorer_published_files;
    bool file_explorer_has_published_filter;
    u64 file_explorer_published_filter_generation;
    Array_Int file_explorer_published_filter_entries;
    bool file_explorer_published_filter_truncated;
    String file_explorer_published_filter_path_query;
    Workspace_File_List *file_explorer_published_filter_files;

    String folder_dialog_directory;
    String folder_dialog_display_directory;
    String folder_dialog_cached_directory;
    Array_String folder_dialog_cached_subdirectories;
    bool folder_dialog_cache_valid;
    bool folder_dialog_directory_readable;
    Array_Folder_Dialog_Entry folder_dialog_entries;
    int folder_dialog_index;
    Dialog_Scroll_State folder_dialog_scroll;
    String folder_dialog_query;
    Text_Input folder_dialog_text_input;
    String folder_dialog_error;
    String pending_open_folder_path;

    String save_as_input;
    Text_Input save_as_text_input;
    String save_as_filter_query;
    Text_Input save_as_filter_text_input;
    String save_as_error;
    Save_As_Action save_as_action;
    bool save_as_is_save_as;
    Save_As_Focus save_as_focus;
    Array_File_Tree_Entry save_as_directory_tree;
    Array_String save_as_expanded_directories;
    String save_as_selected_directory_relative;
    int save_as_selected_index;
    Dialog_Scroll_State save_as_scroll;
    Workspace_File_List *save_as_directories;
    Workspace_File_List *save_as_displayed_directories;
    Array_Int save_as_filtered_entries;
    bool save_as_indexing;
    bool save_as_filtering;
    Overwrite_Choice overwrite_dialog_choice;
    String save_as_pending_overwrite_path;

    atomic_uint_fast64_t active_save_as_index_generation;
    atomic_uint_fast64_t active_save_as_filter_generation;
    Platform_Mutex *save_as_result_mutex;
    bool save_as_has_published_directories;
    u64 save_as_published_directories_generation;
    Workspace_File_List *save_as_published_directories;
    bool save_as_has_published_filter;
    u64 save_as_published_filter_generation;
    Array_Int save_as_published_filter_entries;
    Workspace_File_List *save_as_published_filter_directories;

    Workspace_File_List *folder_search_file_list;
    Workspace_File_List *folder_search_displayed_file_list;
    Folder_Search_Open_Buffers *folder_search_open_buffers;
    Array_Folder_Search_Match folder_search_matches;
    int folder_search_selected_index;
    Dialog_Scroll_State folder_search_scroll;
    Saved_Search_List_Position folder_search_saved_position;
    bool folder_search_indexing;
    bool folder_search_in_progress;
    u64 folder_search_displayed_generation;

    atomic_uint_fast64_t active_folder_search_session_id;
    atomic_uint_fast64_t active_folder_search_generation;
    Platform_Mutex *folder_search_result_mutex;
    bool folder_search_has_published_file_list;
    u64 folder_search_published_file_list_session_id;
    Workspace_File_List *folder_search_published_file_list;
    bool folder_search_has_published_matches;
    u64 folder_search_published_matches_generation;
    u64 folder_search_published_snapshot_sequence;
    bool folder_search_published_matches_final;
    Array_Folder_Search_Match folder_search_published_matches;
    Workspace_File_List *folder_search_published_matches_file_list;
};

#define workspace_directory                          (active_editor_context->workspace_state->workspace_directory)
#define file_tree_entries                            (active_editor_context->workspace_state->file_tree_entries)
#define expanded_directories                         (active_editor_context->workspace_state->expanded_directories)
#define file_explorer_index                          (active_editor_context->workspace_state->file_explorer_index)
#define file_explorer_scroll                         (active_editor_context->workspace_state->file_explorer_scroll)
#define file_explorer_query                          (active_editor_context->workspace_state->file_explorer_query)
#define file_explorer_text_input                     (active_editor_context->workspace_state->file_explorer_text_input)
#define file_explorer_files                          (active_editor_context->workspace_state->file_explorer_files)
#define file_explorer_displayed_files                (active_editor_context->workspace_state->file_explorer_displayed_files)
#define file_explorer_filtered_entries               (active_editor_context->workspace_state->file_explorer_filtered_entries)
#define file_explorer_filtered_truncated             (active_editor_context->workspace_state->file_explorer_filtered_truncated)
#define file_explorer_last_completed_path_query      (active_editor_context->workspace_state->file_explorer_last_completed_path_query)
#define file_explorer_last_filter_complete           (active_editor_context->workspace_state->file_explorer_last_filter_complete)
#define file_explorer_indexing                       (active_editor_context->workspace_state->file_explorer_indexing)
#define file_explorer_filtering                      (active_editor_context->workspace_state->file_explorer_filtering)
#define recently_opened_file_paths                   (active_editor_context->workspace_state->recently_opened_file_paths)
#define active_file_explorer_index_generation        (active_editor_context->workspace_state->active_file_explorer_index_generation)
#define active_file_explorer_filter_generation       (active_editor_context->workspace_state->active_file_explorer_filter_generation)
#define file_explorer_result_mutex                   (active_editor_context->workspace_state->file_explorer_result_mutex)
#define file_explorer_has_published_files            (active_editor_context->workspace_state->file_explorer_has_published_files)
#define file_explorer_published_files_generation     (active_editor_context->workspace_state->file_explorer_published_files_generation)
#define file_explorer_published_files                (active_editor_context->workspace_state->file_explorer_published_files)
#define file_explorer_has_published_filter           (active_editor_context->workspace_state->file_explorer_has_published_filter)
#define file_explorer_published_filter_generation    (active_editor_context->workspace_state->file_explorer_published_filter_generation)
#define file_explorer_published_filter_entries       (active_editor_context->workspace_state->file_explorer_published_filter_entries)
#define file_explorer_published_filter_truncated     (active_editor_context->workspace_state->file_explorer_published_filter_truncated)
#define file_explorer_published_filter_path_query    (active_editor_context->workspace_state->file_explorer_published_filter_path_query)
#define file_explorer_published_filter_files         (active_editor_context->workspace_state->file_explorer_published_filter_files)
#define folder_dialog_directory                      (active_editor_context->workspace_state->folder_dialog_directory)
#define folder_dialog_display_directory              (active_editor_context->workspace_state->folder_dialog_display_directory)
#define folder_dialog_cached_directory               (active_editor_context->workspace_state->folder_dialog_cached_directory)
#define folder_dialog_cached_subdirectories          (active_editor_context->workspace_state->folder_dialog_cached_subdirectories)
#define folder_dialog_cache_valid                    (active_editor_context->workspace_state->folder_dialog_cache_valid)
#define folder_dialog_directory_readable               (active_editor_context->workspace_state->folder_dialog_directory_readable)
#define folder_dialog_entries                        (active_editor_context->workspace_state->folder_dialog_entries)
#define folder_dialog_index                          (active_editor_context->workspace_state->folder_dialog_index)
#define folder_dialog_scroll                         (active_editor_context->workspace_state->folder_dialog_scroll)
#define folder_dialog_query                          (active_editor_context->workspace_state->folder_dialog_query)
#define folder_dialog_text_input                     (active_editor_context->workspace_state->folder_dialog_text_input)
#define folder_dialog_error                          (active_editor_context->workspace_state->folder_dialog_error)
#define pending_open_folder_path                     (active_editor_context->workspace_state->pending_open_folder_path)
#define save_as_input                                (active_editor_context->workspace_state->save_as_input)
#define save_as_text_input                           (active_editor_context->workspace_state->save_as_text_input)
#define save_as_filter_query                         (active_editor_context->workspace_state->save_as_filter_query)
#define save_as_filter_text_input                    (active_editor_context->workspace_state->save_as_filter_text_input)
#define save_as_error                                (active_editor_context->workspace_state->save_as_error)
#define save_as_action                               (active_editor_context->workspace_state->save_as_action)
#define save_as_is_save_as                           (active_editor_context->workspace_state->save_as_is_save_as)
#define save_as_focus                                (active_editor_context->workspace_state->save_as_focus)
#define save_as_directory_tree                       (active_editor_context->workspace_state->save_as_directory_tree)
#define save_as_expanded_directories                 (active_editor_context->workspace_state->save_as_expanded_directories)
#define save_as_selected_directory_relative          (active_editor_context->workspace_state->save_as_selected_directory_relative)
#define save_as_selected_index                       (active_editor_context->workspace_state->save_as_selected_index)
#define save_as_scroll                               (active_editor_context->workspace_state->save_as_scroll)
#define save_as_directories                          (active_editor_context->workspace_state->save_as_directories)
#define save_as_displayed_directories                (active_editor_context->workspace_state->save_as_displayed_directories)
#define save_as_filtered_entries                     (active_editor_context->workspace_state->save_as_filtered_entries)
#define save_as_indexing                             (active_editor_context->workspace_state->save_as_indexing)
#define save_as_filtering                            (active_editor_context->workspace_state->save_as_filtering)
#define overwrite_dialog_choice                      (active_editor_context->workspace_state->overwrite_dialog_choice)
#define save_as_pending_overwrite_path               (active_editor_context->workspace_state->save_as_pending_overwrite_path)
#define active_save_as_index_generation              (active_editor_context->workspace_state->active_save_as_index_generation)
#define active_save_as_filter_generation             (active_editor_context->workspace_state->active_save_as_filter_generation)
#define save_as_result_mutex                         (active_editor_context->workspace_state->save_as_result_mutex)
#define save_as_has_published_directories            (active_editor_context->workspace_state->save_as_has_published_directories)
#define save_as_published_directories_generation     (active_editor_context->workspace_state->save_as_published_directories_generation)
#define save_as_published_directories                (active_editor_context->workspace_state->save_as_published_directories)
#define save_as_has_published_filter                 (active_editor_context->workspace_state->save_as_has_published_filter)
#define save_as_published_filter_generation          (active_editor_context->workspace_state->save_as_published_filter_generation)
#define save_as_published_filter_entries             (active_editor_context->workspace_state->save_as_published_filter_entries)
#define save_as_published_filter_directories         (active_editor_context->workspace_state->save_as_published_filter_directories)
#define folder_search_file_list                      (active_editor_context->workspace_state->folder_search_file_list)
#define folder_search_displayed_file_list            (active_editor_context->workspace_state->folder_search_displayed_file_list)
#define folder_search_open_buffers                   (active_editor_context->workspace_state->folder_search_open_buffers)
#define folder_search_matches                        (active_editor_context->workspace_state->folder_search_matches)
#define folder_search_selected_index                 (active_editor_context->workspace_state->folder_search_selected_index)
#define folder_search_scroll                         (active_editor_context->workspace_state->folder_search_scroll)
#define folder_search_saved_position                 (active_editor_context->workspace_state->folder_search_saved_position)
#define folder_search_indexing                       (active_editor_context->workspace_state->folder_search_indexing)
#define folder_search_in_progress                    (active_editor_context->workspace_state->folder_search_in_progress)
#define folder_search_displayed_generation           (active_editor_context->workspace_state->folder_search_displayed_generation)
#define active_folder_search_session_id              (active_editor_context->workspace_state->active_folder_search_session_id)
#define active_folder_search_generation              (active_editor_context->workspace_state->active_folder_search_generation)
#define folder_search_result_mutex                   (active_editor_context->workspace_state->folder_search_result_mutex)
#define folder_search_has_published_file_list        (active_editor_context->workspace_state->folder_search_has_published_file_list)
#define folder_search_published_file_list_session_id (active_editor_context->workspace_state->folder_search_published_file_list_session_id)
#define folder_search_published_file_list            (active_editor_context->workspace_state->folder_search_published_file_list)
#define folder_search_has_published_matches          (active_editor_context->workspace_state->folder_search_has_published_matches)
#define folder_search_published_matches_generation   (active_editor_context->workspace_state->folder_search_published_matches_generation)
#define folder_search_published_snapshot_sequence    (active_editor_context->workspace_state->folder_search_published_snapshot_sequence)
#define folder_search_published_matches_final        (active_editor_context->workspace_state->folder_search_published_matches_final)
#define folder_search_published_matches              (active_editor_context->workspace_state->folder_search_published_matches)
#define folder_search_published_matches_file_list    (active_editor_context->workspace_state->folder_search_published_matches_file_list)

bool is_directory_path(const char *path) {
    if (!path || path[0] == '\0') return false;

    Platform_File_Info info = platform_get_file_info(path);

    return info.exists && info.is_directory;
}

void set_workspace_directory(const char *path) {
    string_free(&workspace_directory);

    if (!path || path[0] == '\0') {
        workspace_directory = string_from_cstring(".");
        return;
    }

    int length = (int)strlen(path);

    while (length > 1 && platform_is_path_separator((u8)path[length - 1])) {
        length -= 1;
    }

    workspace_directory = string_new_uninitialized_with_capacity_and_allocator(length, default_allocator);

    memcpy(workspace_directory.data, path, (size_t)length);

    workspace_directory.count = length;
}

String join_path_with_allocator(String base, String child, Allocator allocator) {
    if (base.count == 0 || (base.count == 1 && base.data[0] == '.')) {
        return string_clone_with_allocator(child, allocator);
    }

    if (child.count == 0) {
        return string_clone_with_allocator(base, allocator);
    }

    bool base_ends_with_slash = (base.data[base.count - 1] == '/');
    int extra_slash           = base_ends_with_slash ? 0 : 1;
    String joined             = string_new_uninitialized_with_capacity_and_allocator(base.count + extra_slash + child.count, allocator);

    string_append(&joined, base);

    if (!base_ends_with_slash) {
        string_append_byte(&joined, '/');
    }

    string_append(&joined, child);

    return joined;
}

String strip_leading_dot_slash(String path) {
    while (path.count >= 2 && path.data[0] == '.' && path.data[1] == '/') {
        path = slice(path, 2, path.count - 2);
    }

    return path;
}

String get_path_basename(String path) {
    for (int i = path.count - 1; i >= 0; i--) {
        if (path.data[i] == '/') {
            return slice(path, i + 1, path.count - i - 1);
        }
    }

    return path;
}

String normalize_lexical_path_temporary(String path) {
    if (path.count <= 0) return (String) { 0 };

    bool is_absolute      = platform_is_absolute_path(path);
    Array_String segments = array_string_new_with_allocator(temporary_allocator);
    int index             = 0;

    while (index < path.count) {
        while (index < path.count && platform_is_path_separator(path.data[index])) {
            index += 1;
        }

        if (index >= path.count) break;

        int start = index;

        while (index < path.count && !platform_is_path_separator(path.data[index])) {
            index += 1;
        }

        String segment = slice(path, start, index - start);

        if (string_equals_cstring(segment, ".")) {
            continue;
        }

        if (string_equals_cstring(segment, "..")) {
            if (segments.count > 0 && !string_equals_cstring(segments.data[segments.count - 1], "..")) {
                segments.count -= 1;
            } else if (!is_absolute) {
                array_string_add(&segments, segment);
            }

            continue;
        }

        array_string_add(&segments, segment);
    }

    String result = string_new_with_capacity_and_allocator(path.count + 2, temporary_allocator);

    if (is_absolute) {
        string_append_byte(&result, '/');
    }

    for (int i = 0; i < segments.count; i++) {
        if (i > 0) {
            string_append_byte(&result, '/');
        }

        string_append(&result, segments.data[i]);
    }

    if (!is_absolute && segments.count == 0) {
        string_append_byte(&result, '.');
    }

    return result;
}

String resolve_comparable_path_temporary(String path) {
    if (path.count <= 0) return (String) { 0 };

    char *path_cstring                  = to_cstring_with_allocator(path, temporary_allocator);
    Platform_File_Info file_information = platform_get_file_info(path_cstring);

    if (file_information.exists) {
        String canonical = platform_resolve_canonical_path(path, temporary_allocator);

        if (canonical.count > 0) {
            return normalize_lexical_path_temporary(canonical);
        }
    }

    int last_separator = -1;

    for (int i = path.count - 1; i >= 0; i--) {
        if (platform_is_path_separator(path.data[i])) {
            last_separator = i;
            break;
        }
    }

    String parent   = (last_separator == -1) ? string_from_constant_cstring(".") : ((last_separator == 0) ? string_from_constant_cstring("/") : slice(path, 0, last_separator));
    String basename = (last_separator == -1) ? path : slice(path, last_separator + 1, path.count - last_separator - 1);

    String resolved_parent = platform_resolve_canonical_path(parent, temporary_allocator);
    String combined        = (basename.count > 0) ? join_path_with_allocator(resolved_parent, basename, temporary_allocator) : resolved_parent;

    return normalize_lexical_path_temporary(combined);
}

int find_open_buffer_by_path(String path) {
    if (path.count <= 0) return -1;

    String comparable_target              = resolve_comparable_path_temporary(path);
    char *target_cstring                  = to_cstring_with_allocator(path, temporary_allocator);
    Platform_File_Info target_information = platform_get_file_info(target_cstring);

    for (int i = 0; i < buffers.count; i++) {
        String existing_filename = buffers.data[i].filename;

        if (existing_filename.count == 0) continue;

        String comparable_existing = resolve_comparable_path_temporary(existing_filename);

        if (comparable_existing.count > 0 && strings_equal(comparable_existing, comparable_target)) {
            return i;
        }

        if (target_information.exists) {
            char *existing_cstring                  = to_cstring_with_allocator(existing_filename, temporary_allocator);
            Platform_File_Info existing_information = platform_get_file_info(existing_cstring);

            if (existing_information.exists && existing_information.device_id == target_information.device_id && existing_information.inode_number == target_information.inode_number) {
                return i;
            }
        }
    }

    return -1;
}

String get_path_parent_directory_slice(String path) {
    int effective_length = path.count;

    while (effective_length > 0 && platform_is_path_separator(path.data[effective_length - 1])) {
        effective_length -= 1;
    }

    for (int i = effective_length - 1; i >= 0; i--) {
        if (platform_is_path_separator(path.data[i])) {
            return (i == 0) ? slice(path, 0, 1) : slice(path, 0, i);
        }
    }

    return (String) { 0 };
}

void record_recently_opened_file_path(String path) {
    if (path.count <= 0) return;

    String normalized = normalize_lexical_path_temporary(path);

    if (normalized.count <= 0) return;

    for (int i = 0; i < recently_opened_file_paths.count; i++) {
        if (strings_equal(recently_opened_file_paths.data[i], normalized)) {
            if (i == 0) return;

            String existing = recently_opened_file_paths.data[i];
            array_string_remove(&recently_opened_file_paths, i);
            array_string_insert(&recently_opened_file_paths, existing, 0);

            return;
        }
    }

    array_string_insert(&recently_opened_file_paths, string_clone(normalized), 0);

    while (recently_opened_file_paths.count > MAXIMUM_RECENTLY_OPENED_FILES) {
        int last_index = recently_opened_file_paths.count - 1;
        string_free(&recently_opened_file_paths.data[last_index]);
        recently_opened_file_paths.count -= 1;
    }
}

void free_recently_opened_file_paths(void) {
    for (int i = 0; i < recently_opened_file_paths.count; i++) {
        string_free(&recently_opened_file_paths.data[i]);
    }

    array_string_free(&recently_opened_file_paths);
}

void free_file_explorer_boost_context(File_Explorer_Boost_Context *context) {
    string_free(&context->active_file_path);
    string_free(&context->active_directory_path);

    for (int i = 0; i < context->recent_file_paths.count; i++) {
        string_free(&context->recent_file_paths.data[i]);
    }

    array_string_free(&context->recent_file_paths);
}

void append_unique_boost_path(Array_String *recent_file_paths, String path) {
    if (path.count <= 0 || recent_file_paths->count >= MAXIMUM_RECENTLY_OPENED_FILES) return;

    String normalized = normalize_lexical_path_temporary(path);

    if (normalized.count <= 0) return;

    for (int i = 0; i < recent_file_paths->count; i++) {
        if (strings_equal(recent_file_paths->data[i], normalized)) return;
    }

    array_string_add(recent_file_paths, string_clone(normalized));
}

File_Explorer_Boost_Context build_file_explorer_boost_context(void) {
    File_Explorer_Boost_Context context = { 0 };

    if (buffers.count > 0 && current_buffer >= 0 && current_buffer < buffers.count) {
        String active_filename = buffers.data[current_buffer].filename;

        if (active_filename.count > 0) {
            String normalized_active = normalize_lexical_path_temporary(active_filename);

            if (normalized_active.count > 0) {
                context.active_file_path = string_clone(normalized_active);

                String parent_directory = get_path_parent_directory_slice(normalized_active);

                if (parent_directory.count > 0) {
                    context.active_directory_path = string_clone(parent_directory);
                }
            }
        }
    }

    if (views.count > 0 && current_view >= 0 && current_view < views.count) {
        View *active_view = &views.data[current_view];

        for (int i = active_view->buffer_stack.count - 1; i >= 0; i--) {
            int buffer_index = active_view->buffer_stack.data[i].buffer_index;

            if (buffer_index < 0 || buffer_index >= buffers.count) continue;

            append_unique_boost_path(&context.recent_file_paths, buffers.data[buffer_index].filename);
        }
    }

    for (int i = 0; i < buffers.count; i++) {
        append_unique_boost_path(&context.recent_file_paths, buffers.data[i].filename);
    }

    for (int i = 0; i < recently_opened_file_paths.count; i++) {
        append_unique_boost_path(&context.recent_file_paths, recently_opened_file_paths.data[i]);
    }

    return context;
}

int compute_file_explorer_context_boost(const Folder_File_Entry *entry, const File_Explorer_Boost_Context *context) {
    if (!entry || !context || entry->full_path.count <= 0) return 0;

    int boost         = 0;
    String normalized = normalize_lexical_path_temporary(entry->full_path);

    if (context->active_file_path.count > 0 && (strings_equal(entry->full_path, context->active_file_path) || strings_equal(normalized, context->active_file_path))) {
        boost += 4;
    } else {
        for (int i = 0; i < context->recent_file_paths.count; i++) {
            String recent_path = context->recent_file_paths.data[i];

            if (strings_equal(entry->full_path, recent_path) || strings_equal(normalized, recent_path)) {
                int rank_boost = 24 - i * 2;
                boost         += MAX(8, rank_boost);
                break;
            }
        }
    }

    if (context->active_directory_path.count > 0) {
        String entry_directory = get_path_parent_directory_slice(normalized);

        if (entry_directory.count > 0 && strings_equal(entry_directory, context->active_directory_path)) {
            boost += 10;
        }
    }

    return boost;
}

bool is_incremental_fuzzy_query_extension(String previous_query, String next_query) {
    if (previous_query.count <= 0 || next_query.count < previous_query.count) return false;

    return memcmp(previous_query.data, next_query.data, (size_t)previous_query.count) == 0;
}

bool open_file_path_with_status(String path, Platform_File_Read_Status *output_status, int *output_error_number) {
    if (output_status != NULL) {
        *output_status = PLATFORM_FILE_READ_OK;
    }

    if (output_error_number != NULL) {
        *output_error_number = 0;
    }

    int existing = find_open_buffer_by_path(path);

    if (existing != -1) {
        push_buffer_to_current_view(existing);
        record_recently_opened_file_path(buffers.data[existing].filename);
        return true;
    }

    bool replace_initial_empty_buffer = (buffers.count == 1 && views.count == 1 && buffers.data[0].filename.count == 0 && !buffers.data[0].dirty && buffers.data[0].lines.count == 1 && buffers.data[0].lines.data[0].count == 0);

    int error_number                 = 0;
    Platform_File_Read_Status status = new_buffer_from_file(path, &error_number);

    if (status != PLATFORM_FILE_READ_OK) {
        if (output_status != NULL) {
            *output_status = status;
        }

        if (output_error_number != NULL) {
            *output_error_number = error_number;
        }

        return false;
    }

    if (replace_initial_empty_buffer && buffers.count == 2) {
        free_buffer(&buffers.data[0]);
        array_buffer_remove(&buffers, 0);

        clear_view_buffer_stack(&views.data[0]);
        array_view_buffer_state_add(&views.data[0].buffer_stack, (View_Buffer_State) { .buffer_index = 0 });

        current_buffer = 0;
    }

    record_recently_opened_file_path(path);

    return true;
}

bool open_file_path(String path) {
    return open_file_path_with_status(path, NULL, NULL);
}

bool match_character_class(const char **pattern_pointer, char candidate) {
    const char *pattern = *pattern_pointer;

    if (*pattern != '[' || candidate == '\0' || candidate == '/') return false;

    const char *cursor = pattern + 1;
    bool negated       = false;

    if (*cursor == '!' || *cursor == '^') {
        negated = true;
        cursor += 1;
    }

    bool matched   = false;
    bool first     = true;

    while (*cursor != '\0' && (*cursor != ']' || first)) {
        first = false;

        char range_start = *cursor;

        if (range_start == '\\' && cursor[1] != '\0') {
            cursor     += 1;
            range_start = *cursor;
        }

        cursor += 1;

        if (cursor[0] == '-' && cursor[1] != '\0' && cursor[1] != ']') {
            cursor += 1;

            char range_end = *cursor;

            if (range_end == '\\' && cursor[1] != '\0') {
                cursor   += 1;
                range_end = *cursor;
            }

            cursor += 1;

            if ((u8)candidate >= (u8)range_start && (u8)candidate <= (u8)range_end) {
                matched = true;
            }
        } else {
            if (candidate == range_start) {
                matched = true;
            }
        }
    }

    if (*cursor != ']') {
        return candidate == '[';
    }

    *pattern_pointer = cursor + 1;

    return negated ? !matched : matched;
}

bool match_character_class_slice(const u8 *pattern, int pattern_length, int *pattern_index, u8 candidate) {
    int cursor = *pattern_index + 1;

    if (cursor >= pattern_length) return false;

    bool negated = false;

    if (pattern[cursor] == '!' || pattern[cursor] == '^') {
        negated = true;
        cursor += 1;
    }

    bool matched = false;
    bool first   = true;

    while (cursor < pattern_length && (pattern[cursor] != ']' || first)) {
        first = false;

        u8 range_start = pattern[cursor];

        if (range_start == '\\' && cursor + 1 < pattern_length) {
            cursor     += 1;
            range_start = pattern[cursor];
        }

        cursor += 1;

        if (cursor + 1 < pattern_length && pattern[cursor] == '-' && pattern[cursor + 1] != ']') {
            cursor += 1;

            u8 range_end = pattern[cursor];

            if (range_end == '\\' && cursor + 1 < pattern_length) {
                cursor   += 1;
                range_end = pattern[cursor];
            }

            cursor += 1;

            if (candidate >= range_start && candidate <= range_end) {
                matched = true;
            }
        } else {
            if (candidate == range_start) {
                matched = true;
            }
        }
    }

    if (cursor >= pattern_length || pattern[cursor] != ']') {
        return candidate == '[';
    }

    *pattern_index = cursor + 1;

    return negated ? !matched : matched;
}

bool glob_match_slice(const u8 *pattern, int pattern_length, const u8 *text, int text_length) {
    int pattern_index = 0;
    int text_index    = 0;

    int single_star_pattern_index = -1;
    int single_star_text_index    = -1;

    int double_star_pattern_index = -1;
    int double_star_text_index    = -1;
    bool double_star_requires_slash = false;

    while (text_index < text_length) {
        if (pattern_index + 1 < pattern_length && pattern[pattern_index] == '*' && pattern[pattern_index + 1] == '*') {
            if (pattern_index + 2 < pattern_length && pattern[pattern_index + 2] == '/') {
                pattern_index             += 3;
                double_star_pattern_index  = pattern_index;
                double_star_text_index     = text_index;
                double_star_requires_slash = true;
            } else {
                pattern_index += 2;

                while (pattern_index < pattern_length && pattern[pattern_index] == '*') {
                    pattern_index += 1;
                }

                if (pattern_index >= pattern_length) return true;

                double_star_pattern_index  = pattern_index;
                double_star_text_index     = text_index;
                double_star_requires_slash = false;
            }

            single_star_pattern_index = -1;
            continue;
        }

        if (pattern_index < pattern_length && pattern[pattern_index] == '*') {
            while (pattern_index < pattern_length && pattern[pattern_index] == '*') {
                pattern_index += 1;
            }

            single_star_pattern_index = pattern_index;
            single_star_text_index    = text_index;
            continue;
        }

        if (pattern_index < pattern_length) {
            u8 pattern_byte = pattern[pattern_index];
            u8 text_byte    = text[text_index];

            if (pattern_byte == '?') {
                if (text_byte != '/') {
                    pattern_index += 1;
                    text_index    += 1;
                    continue;
                }
            } else if (pattern_byte == '[') {
                int saved_pattern_index = pattern_index;
                int next_pattern_index  = pattern_index;

                if (match_character_class_slice(pattern, pattern_length, &next_pattern_index, text_byte)) {
                    pattern_index = (next_pattern_index == saved_pattern_index) ? (pattern_index + 1) : next_pattern_index;
                    text_index   += 1;
                    continue;
                }

                if (next_pattern_index == saved_pattern_index && text_byte == '[') {
                    pattern_index += 1;
                    text_index    += 1;
                    continue;
                }
            } else {
                int literal_index = pattern_index;

                if (pattern_byte == '\\' && pattern_index + 1 < pattern_length) {
                    literal_index = pattern_index + 1;
                    pattern_byte  = pattern[literal_index];
                }

                if (pattern_byte == text_byte) {
                    pattern_index = literal_index + 1;
                    text_index   += 1;
                    continue;
                }
            }
        }

        if (single_star_pattern_index >= 0 && single_star_text_index < text_length && text[single_star_text_index] != '/') {
            single_star_text_index += 1;
            pattern_index           = single_star_pattern_index;
            text_index              = single_star_text_index;
            continue;
        }

        if (double_star_pattern_index >= 0 && double_star_text_index < text_length) {
            if (double_star_requires_slash) {
                int scan_index = double_star_text_index;

                while (scan_index < text_length && text[scan_index] != '/') {
                    scan_index += 1;
                }

                if (scan_index < text_length) {
                    double_star_text_index    = scan_index + 1;
                    pattern_index             = double_star_pattern_index;
                    text_index                = double_star_text_index;
                    single_star_pattern_index = -1;
                    continue;
                }
            } else {
                double_star_text_index   += 1;
                pattern_index             = double_star_pattern_index;
                text_index                = double_star_text_index;
                single_star_pattern_index = -1;
                continue;
            }
        }

        return false;
    }

    while (pattern_index < pattern_length) {
        if (pattern_index + 2 < pattern_length && pattern[pattern_index] == '*' && pattern[pattern_index + 1] == '*' && pattern[pattern_index + 2] == '/') {
            pattern_index += 3;
            continue;
        }

        if (pattern[pattern_index] == '*') {
            pattern_index += 1;
            continue;
        }

        break;
    }

    return pattern_index >= pattern_length;
}

void free_gitignore_rules_from(Array_Gitignore_Rule *rules, int start_index) {
    for (int i = start_index; i < rules->count; i++) {
        string_free(&rules->data[i].base_directory);
        string_free(&rules->data[i].pattern);
    }

    rules->count = start_index;
}

void parse_gitignore_line(Array_Gitignore_Rule *rules, String raw_line, String relative_directory) {
    if (raw_line.count > 0 && raw_line.data[raw_line.count - 1] == '\r') {
        raw_line.count -= 1;
    }

    while (raw_line.count > 0 && (raw_line.data[raw_line.count - 1] == ' ' || raw_line.data[raw_line.count - 1] == '\t')) {
        if (raw_line.count >= 2 && raw_line.data[raw_line.count - 2] == '\\') {
            break;
        }

        raw_line.count -= 1;
    }

    if (raw_line.count == 0 || raw_line.data[0] == '#') {
        return;
    }

    bool negated = false;

    if (raw_line.data[0] == '!') {
        negated  = true;
        raw_line = slice(raw_line, 1, raw_line.count - 1);
    }

    if (raw_line.count >= 2 && raw_line.data[0] == '\\' && (raw_line.data[1] == '#' || raw_line.data[1] == '!')) {
        raw_line = slice(raw_line, 1, raw_line.count - 1);
    }

    if (raw_line.count == 0) return;

    bool directory_only = false;

    if (raw_line.data[raw_line.count - 1] == '/') {
        if (raw_line.count < 2 || raw_line.data[raw_line.count - 2] != '\\') {
            directory_only = true;

            while (raw_line.count > 0 && raw_line.data[raw_line.count - 1] == '/') {
                raw_line.count -= 1;
            }
        }
    }

    if (raw_line.count == 0) return;

    bool match_full_path = false;

    if (raw_line.data[0] == '/') {
        match_full_path = true;
        raw_line        = slice(raw_line, 1, raw_line.count - 1);
    } else if (find_index_from_left(raw_line, '/') != -1) {
        match_full_path = true;
    }

    if (raw_line.count == 0) return;

    Gitignore_Rule rule = {
        .base_directory  = string_clone(relative_directory),
        .pattern         = string_clone(raw_line),
        .negated         = negated,
        .directory_only  = directory_only,
        .match_full_path = match_full_path,
    };

    array_gitignore_rule_add(rules, rule);
}

void load_gitignore_rules_from_directory(Array_Gitignore_Rule *rules, String directory_path, String relative_directory) {
    String gitignore_name = string_from_constant_cstring(".gitignore");
    String gitignore_path = join_path_with_allocator(directory_path, gitignore_name, temporary_allocator);

    Read_Entire_File_Result result = read_entire_file_with_allocator(gitignore_path, temporary_allocator);

    if (result.error) return;

    Array_String lines = split_with_allocator(result.content, '\n', temporary_allocator);

    for (int i = 0; i < lines.count; i++) {
        parse_gitignore_line(rules, lines.data[i], relative_directory);
    }
}

bool is_path_ignored_by_gitignore(Array_Gitignore_Rule *rules, String relative_path, bool is_directory) {
    String basename = get_path_basename(relative_path);

    if (basename.count == 4 && memcmp(basename.data, ".git", 4) == 0) {
        return true;
    }

    bool ignored = false;

    for (int i = 0; i < rules->count; i++) {
        Gitignore_Rule *rule = &rules->data[i];
        String subpath       = relative_path;

        if (rule->base_directory.count > 0) {
            if (relative_path.count <= rule->base_directory.count) continue;
            if (memcmp(relative_path.data, rule->base_directory.data, (size_t)rule->base_directory.count) != 0) continue;
            if (relative_path.data[rule->base_directory.count] != '/') continue;

            int offset = rule->base_directory.count + 1;
            subpath    = slice(relative_path, offset, relative_path.count - offset);
        }

        if (rule->directory_only && !is_directory) continue;

        String target = rule->match_full_path ? subpath : get_path_basename(subpath);

        if (glob_match_slice(rule->pattern.data, rule->pattern.count, target.data, target.count)) {
            ignored = !rule->negated;
        }
    }

    return ignored;
}

int compare_strings_case_insensitive(String left, String right) {
    int limit = MIN(left.count, right.count);

    for (int i = 0; i < limit; i++) {
        char left_lower  = ascii_to_lower((char)left.data[i]);
        char right_lower = ascii_to_lower((char)right.data[i]);

        if (left_lower != right_lower) {
            return (u8)left_lower < (u8)right_lower ? -1 : 1;
        }
    }

    if (left.count != right.count) {
        return left.count < right.count ? -1 : 1;
    }

    for (int i = 0; i < limit; i++) {
        if (left.data[i] != right.data[i]) {
            return left.data[i] < right.data[i] ? -1 : 1;
        }
    }

    return 0;
}

int compare_directory_items(const void *left_pointer, const void *right_pointer) {
    const Directory_Item *left  = (const Directory_Item *)left_pointer;
    const Directory_Item *right = (const Directory_Item *)right_pointer;

    if (left->is_directory != right->is_directory) {
        return left->is_directory ? -1 : 1;
    }

    return compare_strings_case_insensitive(left->name, right->name);
}

void load_directory_gitignore_and_items_filtered(String directory_path, String relative_directory, bool directories_only, Array_Gitignore_Rule *rules, Array_Directory_Item *items) {
    char *directory_cstring                    = to_cstring_with_allocator(directory_path, temporary_allocator);
    Array_Platform_Directory_Entry raw_entries = array_platform_directory_entry_new_with_allocator(temporary_allocator);

    if (!platform_list_directory(directory_cstring, temporary_allocator, &raw_entries)) return;

    for (int i = 0; i < raw_entries.count; i++) {
        Platform_Directory_Entry *entry = &raw_entries.data[i];

        if (entry->is_regular_file && string_equals_cstring(entry->name, ".gitignore")) {
            load_gitignore_rules_from_directory(rules, directory_path, relative_directory);
            break;
        }
    }

    for (int i = 0; i < raw_entries.count; i++) {
        Platform_Directory_Entry *entry = &raw_entries.data[i];

        if (directories_only) {
            if (!entry->is_directory) continue;
        } else {
            if (!entry->is_directory && !entry->is_regular_file) continue;
        }

        if (string_equals_cstring(entry->name, ".") || string_equals_cstring(entry->name, "..") || string_equals_cstring(entry->name, ".git")) {
            continue;
        }

        String name          = entry->name;
        String relative_path = join_path_with_allocator(relative_directory, name, temporary_allocator);
        String full_path     = join_path_with_allocator(directory_path, name, temporary_allocator);

        if (is_path_ignored_by_gitignore(rules, relative_path, entry->is_directory)) {
            continue;
        }

        array_directory_item_add(items, (Directory_Item) {
            .name             = name,
            .relative_path    = relative_path,
            .full_path        = full_path,
            .is_directory     = entry->is_directory,
            .is_symbolic_link = entry->is_symbolic_link,
        });
    }

    if (items->count > 1) {
        qsort(items->data, (size_t)items->count, sizeof(Directory_Item), compare_directory_items);
    }
}

void load_directory_gitignore_and_items(String directory_path, String relative_directory, Array_Gitignore_Rule *rules, Array_Directory_Item *items) {
    load_directory_gitignore_and_items_filtered(directory_path, relative_directory, false, rules, items);
}

bool ancestor_stack_contains_directory(const Directory_Identity *ancestors, int ancestor_count, Directory_Identity candidate) {
    for (int i = 0; i < ancestor_count; i++) {
        if (ancestors[i].device_id == candidate.device_id && ancestors[i].inode_number == candidate.inode_number) {
            return true;
        }
    }

    return false;
}

int find_expanded_directory_index(String relative_path) {
    for (int i = 0; i < expanded_directories.count; i++) {
        if (strings_equal(expanded_directories.data[i], relative_path)) {
            return i;
        }
    }

    return -1;
}

void expand_directory_path(String relative_path) {
    if (find_expanded_directory_index(relative_path) != -1) return;
    array_string_add(&expanded_directories, string_clone(relative_path));
}

void collapse_directory_path(String relative_path) {
    int index = find_expanded_directory_index(relative_path);

    if (index == -1) return;

    string_free(&expanded_directories.data[index]);
    array_string_remove(&expanded_directories, index);
}

void free_file_tree_entries(void) {
    for (int i = 0; i < file_tree_entries.count; i++) {
        string_free(&file_tree_entries.data[i].name);
        string_free(&file_tree_entries.data[i].relative_path);
        string_free(&file_tree_entries.data[i].full_path);
    }

    file_tree_entries.count = 0;
}

void collect_file_tree_directory(String directory_path, String relative_directory, int depth, int parent_index, Array_Gitignore_Rule *rules, Directory_Identity *ancestors, int ancestor_count) {
    if (depth > MAXIMUM_DIRECTORY_DEPTH) return;

    Temporary_Storage_Mark directory_mark = temporary_storage_mark();
    int saved_rule_count                  = rules->count;
    Array_Directory_Item items            = array_directory_item_new_with_allocator(temporary_allocator);

    load_directory_gitignore_and_items(directory_path, relative_directory, rules, &items);

    for (int i = 0; i < items.count; i++) {
        Directory_Item *item = &items.data[i];
        bool can_recurse     = item->is_directory && !item->is_symbolic_link;
        bool is_expanded     = can_recurse && (find_expanded_directory_index(item->relative_path) != -1);

        int entry_index = file_tree_entries.count;

        array_file_tree_entry_add(&file_tree_entries, (File_Tree_Entry) {
            .name          = string_clone(item->name),
            .relative_path = string_clone(item->relative_path),
            .full_path     = string_clone(item->full_path),
            .depth         = depth,
            .parent_index  = parent_index,
            .is_directory  = item->is_directory,
            .is_expanded   = is_expanded,
        });

        if (is_expanded && ancestor_count <= MAXIMUM_DIRECTORY_DEPTH) {
            char *child_cstring                  = to_cstring_with_allocator(item->full_path, temporary_allocator);
            Platform_File_Info child_information = platform_get_file_info(child_cstring);
            Directory_Identity child_identity    = { child_information.device_id, child_information.inode_number };

            if (child_information.exists && !ancestor_stack_contains_directory(ancestors, ancestor_count, child_identity)) {
                ancestors[ancestor_count] = child_identity;
                collect_file_tree_directory(item->full_path, item->relative_path, depth + 1, entry_index, rules, ancestors, ancestor_count + 1);
            }
        }
    }

    free_gitignore_rules_from(rules, saved_rule_count);
    temporary_storage_restore(directory_mark);
}

void rebuild_file_explorer_entries(bool preserve_selection) {
    String selected_relative_path = { 0 };

    if (preserve_selection && file_explorer_index >= 0 && file_explorer_index < file_tree_entries.count) {
        selected_relative_path = string_clone_with_allocator(file_tree_entries.data[file_explorer_index].relative_path, temporary_allocator);
    }

    free_file_tree_entries();

    if (workspace_directory.count == 0) {
        set_workspace_directory(".");
    }

    Array_Gitignore_Rule rules = { 0 };
    Directory_Identity ancestors[MAXIMUM_DIRECTORY_DEPTH + 2];
    int ancestor_count                  = 0;
    char *root_cstring                  = to_cstring_with_allocator(workspace_directory, temporary_allocator);
    Platform_File_Info root_information = platform_get_file_info(root_cstring);

    if (root_information.exists) {
        ancestors[ancestor_count++] = (Directory_Identity) { root_information.device_id, root_information.inode_number };
    }

    collect_file_tree_directory(workspace_directory, (String) { 0 }, 0, -1, &rules, ancestors, ancestor_count);
    free_gitignore_rules_from(&rules, 0);
    array_gitignore_rule_free(&rules);

    if (file_tree_entries.count == 0) {
        file_explorer_index = 0;

        dialog_scroll_reset(&file_explorer_scroll);

        return;
    }

    if (preserve_selection && selected_relative_path.count > 0) {
        for (int i = 0; i < file_tree_entries.count; i++) {
            if (strings_equal(file_tree_entries.data[i].relative_path, selected_relative_path)) {
                file_explorer_index = i;
                return;
            }
        }
    }

    file_explorer_index = MIN(MAX(0, file_explorer_index), file_tree_entries.count - 1);
}

void free_folder_file_entries(Array_Folder_File_Entry *entries) {
    for (int i = 0; i < entries->count; i++) {
        string_free(&entries->data[i].relative_path);
        string_free(&entries->data[i].full_path);
    }

    entries->count = 0;
}

bool collect_workspace_files_recursive(String directory_path, String relative_directory, int depth, Array_Gitignore_Rule *rules, Directory_Identity *ancestors, int ancestor_count, Array_Folder_File_Entry *output_files, atomic_uint_fast64_t *cancellation_generation, u64 expected_generation) {
    if (depth > MAXIMUM_DIRECTORY_DEPTH) return true;
    if (cancellation_generation != NULL && atomic_load(cancellation_generation) != expected_generation) return false;

    Temporary_Storage_Mark directory_mark = temporary_storage_mark();
    int saved_rule_count                  = rules->count;
    Array_Directory_Item items            = array_directory_item_new_with_allocator(temporary_allocator);

    load_directory_gitignore_and_items(directory_path, relative_directory, rules, &items);

    bool completed = true;

    for (int i = 0; i < items.count; i++) {
        if ((i & 63) == 0 && cancellation_generation != NULL && atomic_load(cancellation_generation) != expected_generation) {
            completed = false;
            break;
        }

        Directory_Item *item = &items.data[i];

        if (item->is_directory) {
            if (item->is_symbolic_link) continue;
            if (ancestor_count > MAXIMUM_DIRECTORY_DEPTH) continue;

            char *child_cstring                   = to_cstring_with_allocator(item->full_path, temporary_allocator);
            Platform_File_Info child_information  = platform_get_file_info(child_cstring);
            Directory_Identity child_identity     = { child_information.device_id, child_information.inode_number };

            if (!child_information.exists || ancestor_stack_contains_directory(ancestors, ancestor_count, child_identity)) {
                continue;
            }

            ancestors[ancestor_count] = child_identity;

            if (!collect_workspace_files_recursive(item->full_path, item->relative_path, depth + 1, rules, ancestors, ancestor_count + 1, output_files, cancellation_generation, expected_generation)) {
                completed = false;
                break;
            }
        } else {
            array_folder_file_entry_add(output_files, (Folder_File_Entry) {
                .relative_path         = string_clone(item->relative_path),
                .full_path             = string_clone(item->full_path),
                .search_character_mask = compute_fuzzy_ascii_bitmask(item->relative_path.data, item->relative_path.count),
            });
        }
    }

    free_gitignore_rules_from(rules, saved_rule_count);
    temporary_storage_restore(directory_mark);

    return completed;
}

bool collect_workspace_files_from_directory(String root_directory, Array_Folder_File_Entry *output_files, atomic_uint_fast64_t *cancellation_generation, u64 expected_generation) {
    free_folder_file_entries(output_files);

    String resolved_root       = (root_directory.count > 0) ? root_directory : string_from_constant_cstring(".");
    Array_Gitignore_Rule rules = { 0 };
    Directory_Identity ancestors[MAXIMUM_DIRECTORY_DEPTH + 2];
    int ancestor_count                   = 0;
    char *root_cstring                   = to_cstring_with_allocator(resolved_root, temporary_allocator);
    Platform_File_Info root_information  = platform_get_file_info(root_cstring);

    if (root_information.exists) {
        ancestors[ancestor_count++] = (Directory_Identity) { root_information.device_id, root_information.inode_number };
    }

    bool completed = collect_workspace_files_recursive(resolved_root, (String) { 0 }, 0, &rules, ancestors, ancestor_count, output_files, cancellation_generation, expected_generation);

    free_gitignore_rules_from(&rules, 0);
    array_gitignore_rule_free(&rules);

    return completed;
}

void collect_workspace_files(Array_Folder_File_Entry *output_files) {
    if (workspace_directory.count == 0) {
        set_workspace_directory(".");
    }

    collect_workspace_files_from_directory(workspace_directory, output_files, NULL, 0);
}

Workspace_File_List *create_workspace_file_list(void) {
    Workspace_File_List *list = calloc(1, sizeof(Workspace_File_List));
    assert(list != NULL);

    atomic_init(&list->reference_count, 1);

    return list;
}

void retain_workspace_file_list(Workspace_File_List *list) {
    if (!list) return;
    atomic_fetch_add(&list->reference_count, 1);
}

void release_workspace_file_list(Workspace_File_List *list) {
    if (!list) return;

    if (atomic_fetch_sub(&list->reference_count, 1) != 1) return;

    free_folder_file_entries(&list->entries);
    array_folder_file_entry_free(&list->entries);
    free(list);
}

int get_file_explorer_entry_count(void) {
    if (file_explorer_query.count > 0) {
        return file_explorer_filtered_entries.count;
    }

    return file_tree_entries.count;
}

typedef struct file_match_candidate {
    int file_index;
    int score;
    int directory_depth;
    int path_length;
} File_Match_Candidate;

int compare_file_match_candidates(const void *left_pointer, const void *right_pointer) {
    const File_Match_Candidate *left  = (const File_Match_Candidate *)left_pointer;
    const File_Match_Candidate *right = (const File_Match_Candidate *)right_pointer;

    if (left->score != right->score) {
        return (left->score > right->score) ? -1 : 1;
    }

    if (left->directory_depth != right->directory_depth) {
        return (left->directory_depth < right->directory_depth) ? -1 : 1;
    }

    if (left->path_length != right->path_length) {
        return (left->path_length < right->path_length) ? -1 : 1;
    }

    if (left->file_index != right->file_index) {
        return (left->file_index < right->file_index) ? -1 : 1;
    }

    return 0;
}

void partition_top_k_file_match_candidates(File_Match_Candidate *candidates, int candidate_count, int top_count) {
    if (top_count <= 0 || top_count >= candidate_count) return;

    int left  = 0;
    int right = candidate_count - 1;

    while (left < right) {
        int middle = left + (right - left) / 2;

        if (compare_file_match_candidates(&candidates[middle], &candidates[left]) < 0) {
            File_Match_Candidate temporary_candidate = candidates[left];
            candidates[left]                         = candidates[middle];
            candidates[middle]                       = temporary_candidate;
        }

        if (compare_file_match_candidates(&candidates[right], &candidates[left]) < 0) {
            File_Match_Candidate temporary_candidate = candidates[left];
            candidates[left]                         = candidates[right];
            candidates[right]                        = temporary_candidate;
        }

        if (compare_file_match_candidates(&candidates[middle], &candidates[right]) < 0) {
            File_Match_Candidate temporary_candidate = candidates[middle];
            candidates[middle]                       = candidates[right];
            candidates[right]                        = temporary_candidate;
        }

        File_Match_Candidate pivot = candidates[middle];
        int store_index            = left;

        candidates[middle] = candidates[right];
        candidates[right]  = pivot;

        for (int i = left; i < right; i++) {
            if (compare_file_match_candidates(&candidates[i], &pivot) < 0) {
                File_Match_Candidate temporary_candidate = candidates[store_index];
                candidates[store_index]                  = candidates[i];
                candidates[i]                            = temporary_candidate;
                store_index                             += 1;
            }
        }

        candidates[right]       = candidates[store_index];
        candidates[store_index] = pivot;

        if (store_index == top_count) {
            break;
        } else if (store_index < top_count) {
            left = store_index + 1;
        } else {
            right = store_index - 1;
        }
    }
}

void file_explorer_index_worker_procedure(void *user_data) {
    File_Explorer_Index_Job *job     = (File_Explorer_Index_Job *)user_data;
    Editor_Context *previous_context = active_editor_context;
    active_editor_context            = job->context;

    Workspace_File_List *list = create_workspace_file_list();

    bool completed = collect_workspace_files_from_directory(job->root_directory, &list->entries, &active_file_explorer_index_generation, job->generation);

    if (completed) {
        platform_mutex_lock(file_explorer_result_mutex);

        bool still_current = (atomic_load(&active_file_explorer_index_generation) == job->generation) &&
                             (!file_explorer_has_published_files || job->generation >= file_explorer_published_files_generation);

        if (still_current) {
            if (file_explorer_has_published_files) {
                release_workspace_file_list(file_explorer_published_files);
            }

            file_explorer_published_files            = list;
            file_explorer_published_files_generation = job->generation;
            file_explorer_has_published_files        = true;

            platform_mutex_unlock(file_explorer_result_mutex);
            platform_wakeup_main_thread();
        } else {
            platform_mutex_unlock(file_explorer_result_mutex);
            release_workspace_file_list(list);
        }
    } else {
        release_workspace_file_list(list);
    }

    string_free(&job->root_directory);
    free(job);

    active_editor_context = previous_context;
}

void file_explorer_filter_worker_procedure(void *user_data) {
    File_Explorer_Filter_Job *job    = (File_Explorer_Filter_Job *)user_data;
    Editor_Context *previous_context = active_editor_context;
    active_editor_context            = job->context;

    Array_Folder_File_Entry *entries = &job->file_list->entries;
    bool cancelled                   = false;

    File_Match_Candidate *candidates = NULL;
    int candidate_count              = 0;
    bool result_truncated            = false;
    int total_source_items           = job->has_candidate_subset ? job->candidate_subset.count : entries->count;
    u64 query_mask                   = compute_fuzzy_query_ascii_bitmask(job->path_query);

    if (job->path_query.count > 0 && total_source_items > 0) {
        candidates = memory_allocate_uninitialized(temporary_allocator, sizeof(File_Match_Candidate) * (s64)total_source_items);

        for (int step = 0; step < total_source_items; step++) {
            if ((step & 255) == 0 && atomic_load(&active_file_explorer_filter_generation) != job->generation) {
                cancelled = true;
                break;
            }

            int file_index = job->has_candidate_subset ? job->candidate_subset.data[step] : step;

            if (file_index < 0 || file_index >= entries->count) continue;

            Folder_File_Entry *entry = &entries->data[file_index];

            if ((entry->search_character_mask & query_mask) != query_mask) continue;

            Temporary_Storage_Mark entry_mark = temporary_storage_mark();
            String basename                   = get_path_basename(entry->relative_path);
            int score                         = 0;
            bool matched                      = fuzzy_match_file_path(entry->relative_path, basename, job->path_query, &score);

            if (matched) {
                score += compute_file_explorer_context_boost(entry, &job->boost_context);
            }

            temporary_storage_restore(entry_mark);

            if (!matched) continue;

            candidates[candidate_count++] = (File_Match_Candidate) {
                .file_index      = file_index,
                .score           = score,
                .directory_depth = count_path_directory_depth(entry->relative_path),
                .path_length     = entry->relative_path.count,
            };
        }
    }

    if (!cancelled && atomic_load(&active_file_explorer_filter_generation) == job->generation) {
        int result_count = candidate_count;

        if (candidate_count > MAXIMUM_FILE_EXPLORER_FILTER_RESULTS) {
            partition_top_k_file_match_candidates(candidates, candidate_count, MAXIMUM_FILE_EXPLORER_FILTER_RESULTS);
            result_count     = MAXIMUM_FILE_EXPLORER_FILTER_RESULTS;
            result_truncated = true;
        }

        if (result_count > 1) {
            qsort(candidates, (size_t)result_count, sizeof(File_Match_Candidate), compare_file_match_candidates);
        }

        Array_Int filtered = { 0 };

        if (result_count > 0) {
            array_int_ensure_capacity(&filtered, result_count);

            for (int i = 0; i < result_count; i++) {
                array_int_add(&filtered, candidates[i].file_index);
            }
        }

        String published_path_query = string_clone(job->path_query);

        platform_mutex_lock(file_explorer_result_mutex);

        bool still_current = (atomic_load(&active_file_explorer_filter_generation) == job->generation) &&
                             (!file_explorer_has_published_filter || job->generation >= file_explorer_published_filter_generation);

        if (still_current) {
            if (file_explorer_has_published_filter) {
                array_int_free(&file_explorer_published_filter_entries);
                string_free(&file_explorer_published_filter_path_query);
                release_workspace_file_list(file_explorer_published_filter_files);
            }

            retain_workspace_file_list(job->file_list);

            file_explorer_published_filter_entries    = filtered;
            file_explorer_published_filter_truncated  = result_truncated;
            file_explorer_published_filter_path_query = published_path_query;
            file_explorer_published_filter_files      = job->file_list;
            file_explorer_published_filter_generation = job->generation;
            file_explorer_has_published_filter        = true;

            platform_mutex_unlock(file_explorer_result_mutex);
            platform_wakeup_main_thread();
        } else {
            platform_mutex_unlock(file_explorer_result_mutex);
            array_int_free(&filtered);
            string_free(&published_path_query);
        }
    }

    string_free(&job->query);
    string_free(&job->path_query);
    array_int_free(&job->candidate_subset);
    free_file_explorer_boost_context(&job->boost_context);
    release_workspace_file_list(job->file_list);
    free(job);

    active_editor_context = previous_context;
}

void cancel_background_file_explorer(void) {
    atomic_fetch_add(&active_file_explorer_index_generation, 1);
    atomic_fetch_add(&active_file_explorer_filter_generation, 1);

    file_explorer_indexing  = false;
    file_explorer_filtering = false;

    if (file_explorer_result_mutex != NULL) {
        platform_mutex_lock(file_explorer_result_mutex);

        if (file_explorer_has_published_files) {
            release_workspace_file_list(file_explorer_published_files);

            file_explorer_published_files     = NULL;
            file_explorer_has_published_files = false;
        }
        if (file_explorer_has_published_filter) {
            array_int_free(&file_explorer_published_filter_entries);
            string_free(&file_explorer_published_filter_path_query);
            release_workspace_file_list(file_explorer_published_filter_files);

            file_explorer_published_filter_files     = NULL;
            file_explorer_published_filter_truncated = false;
            file_explorer_has_published_filter       = false;
        }

        platform_mutex_unlock(file_explorer_result_mutex);
    }
}

void rebuild_file_explorer_filtered_entries(void) {
    u64 generation = atomic_fetch_add(&active_file_explorer_filter_generation, 1) + 1;

    if (file_explorer_result_mutex != NULL) {
        platform_mutex_lock(file_explorer_result_mutex);

        if (file_explorer_has_published_filter) {
            array_int_free(&file_explorer_published_filter_entries);
            string_free(&file_explorer_published_filter_path_query);
            release_workspace_file_list(file_explorer_published_filter_files);

            file_explorer_published_filter_files     = NULL;
            file_explorer_published_filter_truncated = false;
            file_explorer_has_published_filter       = false;
        }

        platform_mutex_unlock(file_explorer_result_mutex);
    }

    String path_query = { 0 };
    parse_file_explorer_query(file_explorer_query, &path_query, NULL, NULL, NULL);

    if (file_explorer_query.count == 0 || path_query.count == 0) {
        file_explorer_filtered_entries.count          = 0;
        file_explorer_filtered_truncated              = false;
        file_explorer_last_completed_path_query.count = 0;
        file_explorer_last_filter_complete            = false;

        release_workspace_file_list(file_explorer_displayed_files);

        file_explorer_displayed_files = NULL;
        file_explorer_index           = 0;
        file_explorer_filtering       = false;

        dialog_scroll_reset(&file_explorer_scroll);

        return;
    }

    if (file_explorer_files == NULL) {
        file_explorer_filtering = true;
        return;
    }

    file_explorer_filtering = true;

    File_Explorer_Filter_Job *job = calloc(1, sizeof(File_Explorer_Filter_Job));
    assert(job != NULL);

    job->context       = active_editor_context;
    job->generation    = generation;
    job->query         = string_clone(file_explorer_query);
    job->path_query    = string_clone(path_query);
    job->boost_context = build_file_explorer_boost_context();
    job->file_list     = file_explorer_files;

    if (file_explorer_displayed_files == file_explorer_files &&
        file_explorer_last_filter_complete &&
        file_explorer_filtered_entries.count > 0 &&
        is_incremental_fuzzy_query_extension(file_explorer_last_completed_path_query, path_query)) {
        array_int_ensure_capacity(&job->candidate_subset, file_explorer_filtered_entries.count);

        for (int i = 0; i < file_explorer_filtered_entries.count; i++) {
            array_int_add(&job->candidate_subset, file_explorer_filtered_entries.data[i]);
        }

        job->has_candidate_subset = true;
    }

    retain_workspace_file_list(job->file_list);
    thread_pool_submit(&global_thread_pool, file_explorer_filter_worker_procedure, job);
}

void open_file_explorer(void) {
    editor_mode                                   = MODE_FILE_EXPLORER;
    file_explorer_query.count                     = 0;
    file_explorer_filtered_entries.count          = 0;
    file_explorer_filtered_truncated              = false;
    file_explorer_last_completed_path_query.count = 0;
    file_explorer_last_filter_complete            = false;

    text_input_reset_keeping_text(&file_explorer_text_input);

    cancel_background_file_explorer();
    release_workspace_file_list(file_explorer_files);
    release_workspace_file_list(file_explorer_displayed_files);

    file_explorer_files           = NULL;
    file_explorer_displayed_files = NULL;

    rebuild_file_explorer_entries(true);

    if (workspace_directory.count == 0) {
        set_workspace_directory(".");
    }

    u64 generation         = atomic_load(&active_file_explorer_index_generation);
    file_explorer_indexing = true;

    File_Explorer_Index_Job *job = calloc(1, sizeof(File_Explorer_Index_Job));
    assert(job != NULL);

    job->context        = active_editor_context;
    job->generation     = generation;
    job->root_directory = string_clone(workspace_directory);

    thread_pool_submit(&global_thread_pool, file_explorer_index_worker_procedure, job);
}

void close_file_explorer(void) {
    editor_mode                                   = MODE_NORMAL;
    file_explorer_filtered_entries.count          = 0;
    file_explorer_filtered_truncated              = false;
    file_explorer_last_completed_path_query.count = 0;
    file_explorer_last_filter_complete            = false;

    cancel_background_file_explorer();
    release_workspace_file_list(file_explorer_files);
    release_workspace_file_list(file_explorer_displayed_files);

    file_explorer_files           = NULL;
    file_explorer_displayed_files = NULL;
}

void file_explorer_move_selection(int delta) {
    wrap_list_selection_index(&file_explorer_index, get_file_explorer_entry_count(), delta);
    dialog_scroll_follow_selection(&file_explorer_scroll);
}

void file_explorer_expand_selected(void) {
    if (file_explorer_query.count > 0) return;
    if (file_tree_entries.count == 0) return;

    file_explorer_index    = MIN(MAX(0, file_explorer_index), file_tree_entries.count - 1);
    File_Tree_Entry *entry = &file_tree_entries.data[file_explorer_index];

    if (!entry->is_directory) return;

    if (!entry->is_expanded) {
        expand_directory_path(entry->relative_path);
        rebuild_file_explorer_entries(true);
    } else if (file_explorer_index + 1 < file_tree_entries.count && file_tree_entries.data[file_explorer_index + 1].parent_index == file_explorer_index) {
        file_explorer_index += 1;
    }

    dialog_scroll_follow_selection(&file_explorer_scroll);
}

void file_explorer_collapse_or_parent(void) {
    if (file_explorer_query.count > 0) return;
    if (file_tree_entries.count == 0) return;

    file_explorer_index    = MIN(MAX(0, file_explorer_index), file_tree_entries.count - 1);
    File_Tree_Entry *entry = &file_tree_entries.data[file_explorer_index];

    if (entry->is_directory && entry->is_expanded) {
        collapse_directory_path(entry->relative_path);
        rebuild_file_explorer_entries(true);
    } else if (entry->parent_index >= 0) {
        file_explorer_index = entry->parent_index;
    }

    dialog_scroll_follow_selection(&file_explorer_scroll);
}

void file_explorer_activate_selected(void) {
    if (file_explorer_query.count > 0) {
        if (file_explorer_filtered_entries.count == 0 || file_explorer_displayed_files == NULL) return;

        file_explorer_index = MIN(MAX(0, file_explorer_index), file_explorer_filtered_entries.count - 1);
        int file_index      = file_explorer_filtered_entries.data[file_explorer_index];

        if (file_index < 0 || file_index >= file_explorer_displayed_files->entries.count) return;

        String path_query = { 0 };
        bool has_location = false;
        int line_number   = 1;
        int column_number = 1;

        parse_file_explorer_query(file_explorer_query, &path_query, &has_location, &line_number, &column_number);

        Folder_File_Entry *entry         = &file_explorer_displayed_files->entries.data[file_index];
        String target_path               = string_clone_with_allocator(entry->full_path, temporary_allocator);
        String display_name              = string_clone_with_allocator(entry->relative_path, temporary_allocator);
        Platform_File_Read_Status status = PLATFORM_FILE_READ_OK;
        int error_number                 = 0;
        bool opened                      = open_file_path_with_status(target_path, &status, &error_number);

        close_file_explorer();

        if (!opened) {
            open_file_open_error_dialog(display_name, status, error_number);
            return;
        }

        if (has_location) {
            move_current_cursor_to_line_and_column(line_number, column_number);
        }

        return;
    }

    if (file_tree_entries.count == 0) return;

    file_explorer_index    = MIN(MAX(0, file_explorer_index), file_tree_entries.count - 1);
    File_Tree_Entry *entry = &file_tree_entries.data[file_explorer_index];

    if (entry->is_directory) {
        if (entry->is_expanded) {
            collapse_directory_path(entry->relative_path);
        } else {
            expand_directory_path(entry->relative_path);
        }

        rebuild_file_explorer_entries(true);

        return;
    }

    String target_path               = string_clone_with_allocator(entry->full_path, temporary_allocator);
    String display_name              = string_clone_with_allocator(entry->relative_path, temporary_allocator);
    Platform_File_Read_Status status = PLATFORM_FILE_READ_OK;
    int error_number                 = 0;
    bool opened                      = open_file_path_with_status(target_path, &status, &error_number);

    close_file_explorer();

    if (!opened) {
        open_file_open_error_dialog(display_name, status, error_number);
    }
}

bool save_workspace_session(void);
bool load_workspace_session(void);
void clear_all_editor_session_containers(void);
void cancel_all_background_git_jobs(void);
void reset_transient_input_state(void);
void reset_cached_search_display_metrics(void);
void cleanup_save_as_resources(void);
void free_save_as_expanded_directories(void);
void clear_folder_search_state(void);
void cancel_all_background_searches(void);

typedef struct folder_dialog_match_candidate {
    int subdirectory_index;
    int score;
} Folder_Dialog_Match_Candidate;

int compare_folder_dialog_subdirectory_names(const void *left_pointer, const void *right_pointer) {
    const String *left  = (const String *)left_pointer;
    const String *right = (const String *)right_pointer;

    return compare_strings_case_insensitive(*left, *right);
}

int compare_folder_dialog_match_candidates(const void *left_pointer, const void *right_pointer) {
    const Folder_Dialog_Match_Candidate *left  = (const Folder_Dialog_Match_Candidate *)left_pointer;
    const Folder_Dialog_Match_Candidate *right = (const Folder_Dialog_Match_Candidate *)right_pointer;

    if (left->score != right->score) {
        return (left->score > right->score) ? -1 : 1;
    }

    String left_name  = folder_dialog_cached_subdirectories.data[left->subdirectory_index];
    String right_name = folder_dialog_cached_subdirectories.data[right->subdirectory_index];

    return compare_strings_case_insensitive(left_name, right_name);
}

void set_owned_string(String *destination, String source) {
    if (destination->capacity == 0) {
        if (source.count == 0) {
            destination->count = 0;
            return;
        }

        *destination = string_clone(source);
        return;
    }

    destination->count = 0;

    if (source.count > 0) {
        string_append(destination, source);
    }
}

void set_folder_dialog_error(const char *message) {
    if (!message || message[0] == '\0') {
        folder_dialog_error.count = 0;
        return;
    }

    set_owned_string(&folder_dialog_error, string_from_constant_cstring((char *)message));
}

void free_folder_dialog_entries(void) {
    for (int i = 0; i < folder_dialog_entries.count; i++) {
        string_free(&folder_dialog_entries.data[i].name);
        string_free(&folder_dialog_entries.data[i].full_path);
    }

    folder_dialog_entries.count = 0;
}

void free_folder_dialog_cached_subdirectories(void) {
    for (int i = 0; i < folder_dialog_cached_subdirectories.count; i++) {
        string_free(&folder_dialog_cached_subdirectories.data[i]);
    }

    folder_dialog_cached_subdirectories.count = 0;
    folder_dialog_cache_valid                 = false;
}

String format_directory_for_display_temporary(String path) {
    if (path.count <= 0) {
        return string_from_constant_cstring(".");
    }

    String home = platform_get_home_directory(temporary_allocator);

    if (home.count > 0) {
        int effective_home_length = home.count;

        while (effective_home_length > 1 && platform_is_path_separator(home.data[effective_home_length - 1])) {
            effective_home_length -= 1;
        }

        String normalized_home = slice(home, 0, effective_home_length);

        if (effective_home_length > 1 && path.count >= effective_home_length && memcmp(path.data, normalized_home.data, (size_t)effective_home_length) == 0) {
            if (path.count == effective_home_length) {
                return string_from_constant_cstring("~");
            }

            if (platform_is_path_separator(path.data[effective_home_length])) {
                String remainder = slice(path, effective_home_length, path.count - effective_home_length);
                String formatted = string_new_with_capacity_and_allocator(1 + remainder.count, temporary_allocator);

                string_append_byte(&formatted, '~');
                string_append(&formatted, remainder);

                return formatted;
            }
        }
    }

    return path;
}

String expand_folder_dialog_path_temporary(String raw_path, String base_directory) {
    String trimmed  = trim_string(raw_path);
    String expanded = trimmed;

    if (trimmed.count == 0) {
        return normalize_lexical_path_temporary(base_directory);
    }

    if (trimmed.data[0] == '~' && (trimmed.count == 1 || platform_is_path_separator(trimmed.data[1]))) {
        String home = platform_get_home_directory(temporary_allocator);

        if (home.count > 0) {
            if (trimmed.count == 1) {
                expanded = home;
            } else {
                String remainder = slice(trimmed, 2, trimmed.count - 2);
                expanded         = join_path_with_allocator(home, remainder, temporary_allocator);
            }
        }
    }

    if (platform_is_absolute_path(expanded)) {
        return normalize_lexical_path_temporary(expanded);
    }

    String resolved_base = (base_directory.count > 0) ? base_directory : string_from_constant_cstring("/");
    String combined      = join_path_with_allocator(resolved_base, expanded, temporary_allocator);

    return normalize_lexical_path_temporary(combined);
}

void parse_folder_dialog_query(String query, String *output_browse_directory, String *output_filter, bool *output_path_mode, bool *output_exact_tilde) {
    if (output_path_mode != NULL) {
        *output_path_mode = false;
    }

    if (output_exact_tilde != NULL) {
        *output_exact_tilde = false;
    }

    String base_directory = (folder_dialog_directory.count > 0) ? folder_dialog_directory : string_from_constant_cstring("/");
    String trimmed        = trim_string(query);

    if (trimmed.count == 0) {
        if (output_browse_directory != NULL) *output_browse_directory = base_directory;
        if (output_filter != NULL) *output_filter = (String) { 0 };
        return;
    }

    if (string_equals_cstring(trimmed, "~")) {
        String home = platform_get_home_directory(temporary_allocator);

        if (home.count > 0) {
            if (output_browse_directory != NULL) *output_browse_directory = normalize_lexical_path_temporary(home);
            if (output_filter != NULL) *output_filter = (String) { 0 };
            if (output_path_mode != NULL) *output_path_mode = true;
            if (output_exact_tilde != NULL) *output_exact_tilde = true;
            return;
        }
    }

    bool has_separator = false;
    int last_separator = -1;

    for (int i = 0; i < trimmed.count; i++) {
        if (platform_is_path_separator(trimmed.data[i])) {
            has_separator  = true;
            last_separator = i;
        }
    }

    if (has_separator || string_equals_cstring(trimmed, "..")) {
        if (output_path_mode != NULL) {
            *output_path_mode = true;
        }

        if (string_equals_cstring(trimmed, "..")) {
            if (output_browse_directory != NULL) *output_browse_directory = expand_folder_dialog_path_temporary(trimmed, base_directory);
            if (output_filter != NULL) *output_filter = (String) { 0 };
            return;
        }

        if (last_separator == trimmed.count - 1) {
            if (output_browse_directory != NULL) *output_browse_directory = expand_folder_dialog_path_temporary(trimmed, base_directory);
            if (output_filter != NULL) *output_filter = (String) { 0 };
            return;
        }

        String prefix = (last_separator == 0) ? string_from_constant_cstring("/") : slice(trimmed, 0, last_separator);

        if (output_browse_directory != NULL) *output_browse_directory = expand_folder_dialog_path_temporary(prefix, base_directory);
        if (output_filter != NULL) *output_filter = slice(trimmed, last_separator + 1, trimmed.count - last_separator - 1);
        return;
    }

    if (output_browse_directory != NULL) *output_browse_directory = base_directory;
    if (output_filter != NULL) *output_filter = trimmed;
}

void ensure_folder_dialog_directory_cached(String directory) {
    if (folder_dialog_cache_valid && strings_equal(folder_dialog_cached_directory, directory)) {
        return;
    }

    free_folder_dialog_cached_subdirectories();
    set_owned_string(&folder_dialog_cached_directory, directory);

    folder_dialog_cache_valid        = true;
    folder_dialog_directory_readable = false;

    char *directory_cstring             = to_cstring_with_allocator(directory, temporary_allocator);
    Platform_File_Info file_information = platform_get_file_info(directory_cstring);

    if (!file_information.exists || !file_information.is_directory) {
        return;
    }

    Array_Platform_Directory_Entry raw_entries = array_platform_directory_entry_new_with_allocator(temporary_allocator);

    if (!platform_list_directory(directory_cstring, temporary_allocator, &raw_entries)) {
        return;
    }

    folder_dialog_directory_readable = true;

    for (int i = 0; i < raw_entries.count; i++) {
        Platform_Directory_Entry *raw_entry = &raw_entries.data[i];

        if (!raw_entry->is_directory) continue;
        if (raw_entry->name.count == 0) continue;
        if (string_equals_cstring(raw_entry->name, ".") || string_equals_cstring(raw_entry->name, "..")) continue;

        array_string_add(&folder_dialog_cached_subdirectories, string_clone(raw_entry->name));
    }

    if (folder_dialog_cached_subdirectories.count > 1) {
        qsort(folder_dialog_cached_subdirectories.data, (size_t)folder_dialog_cached_subdirectories.count, sizeof(String), compare_folder_dialog_subdirectory_names);
    }
}

void rebuild_folder_dialog_entries(String select_subdirectory_name) {
    String browse_directory = { 0 };
    String filter           = { 0 };

    parse_folder_dialog_query(folder_dialog_query, &browse_directory, &filter, NULL, NULL);
    set_owned_string(&folder_dialog_display_directory, browse_directory);
    ensure_folder_dialog_directory_cached(browse_directory);
    free_folder_dialog_entries();

    if (!folder_dialog_directory_readable) {
        folder_dialog_index = 0;
        dialog_scroll_reset(&folder_dialog_scroll);
        return;
    }

    bool show_hidden = (filter.count > 0 && filter.data[0] == '.');

    if (filter.count == 0) {
        array_folder_dialog_entry_add(&folder_dialog_entries, (Folder_Dialog_Entry) {
            .kind      = FOLDER_DIALOG_ENTRY_CURRENT,
            .name      = string_from_cstring("."),
            .full_path = string_clone(browse_directory),
        });

        if (!string_equals_cstring(browse_directory, "/")) {
            String parent_directory = get_path_parent_directory_slice(browse_directory);

            if (parent_directory.count > 0) {
                array_folder_dialog_entry_add(&folder_dialog_entries, (Folder_Dialog_Entry) {
                    .kind      = FOLDER_DIALOG_ENTRY_PARENT,
                    .name      = string_from_cstring(".."),
                    .full_path = string_clone(parent_directory),
                });
            }
        }

        for (int i = 0; i < folder_dialog_cached_subdirectories.count; i++) {
            String name = folder_dialog_cached_subdirectories.data[i];

            if (!show_hidden && name.count > 0 && name.data[0] == '.') continue;

            array_folder_dialog_entry_add(&folder_dialog_entries, (Folder_Dialog_Entry) {
                .kind      = FOLDER_DIALOG_ENTRY_SUBDIRECTORY,
                .name      = string_clone(name),
                .full_path = join_path_with_allocator(browse_directory, name, default_allocator),
            });
        }

        folder_dialog_index = 0;

        if (select_subdirectory_name.count > 0) {
            for (int i = 0; i < folder_dialog_entries.count; i++) {
                if (folder_dialog_entries.data[i].kind == FOLDER_DIALOG_ENTRY_SUBDIRECTORY && strings_equal(folder_dialog_entries.data[i].name, select_subdirectory_name)) {
                    folder_dialog_index = i;
                    break;
                }
            }
        }
    } else {
        Folder_Dialog_Match_Candidate *candidates = NULL;
        int candidate_count                       = 0;

        if (folder_dialog_cached_subdirectories.count > 0) {
            candidates = memory_allocate_uninitialized(temporary_allocator, (s64)folder_dialog_cached_subdirectories.count * (s64)sizeof(Folder_Dialog_Match_Candidate));
        }

        for (int i = 0; i < folder_dialog_cached_subdirectories.count; i++) {
            String name = folder_dialog_cached_subdirectories.data[i];

            if (!show_hidden && name.count > 0 && name.data[0] == '.') continue;

            String display_label = string_new_with_capacity_and_allocator(name.count + 2, temporary_allocator);

            string_append(&display_label, name);
            string_append_byte(&display_label, '/');

            int score = 0;

            if (!fuzzy_match_file_path(display_label, name, filter, &score)) continue;

            candidates[candidate_count++] = (Folder_Dialog_Match_Candidate) {
                .subdirectory_index = i,
                .score              = score,
            };
        }

        if (candidate_count > 1) {
            qsort(candidates, (size_t)candidate_count, sizeof(Folder_Dialog_Match_Candidate), compare_folder_dialog_match_candidates);
        }

        for (int i = 0; i < candidate_count; i++) {
            String name = folder_dialog_cached_subdirectories.data[candidates[i].subdirectory_index];

            array_folder_dialog_entry_add(&folder_dialog_entries, (Folder_Dialog_Entry) {
                .kind      = FOLDER_DIALOG_ENTRY_SUBDIRECTORY,
                .name      = string_clone(name),
                .full_path = join_path_with_allocator(browse_directory, name, default_allocator),
            });
        }

        folder_dialog_index = 0;
    }

    dialog_scroll_reset(&folder_dialog_scroll);

    if (folder_dialog_index > 0) {
        dialog_scroll_follow_selection(&folder_dialog_scroll);
    }
}

void open_folder_dialog(void) {
    if (!active_editor_context->detached_mode) return;

    editor_mode = MODE_OPEN_FOLDER;

    String initial_directory = platform_resolve_canonical_path(workspace_directory, temporary_allocator);

    if (initial_directory.count == 0) {
        initial_directory = platform_get_current_working_directory(temporary_allocator);
    }

    if (initial_directory.count == 0) {
        initial_directory = string_from_constant_cstring("/");
    }

    initial_directory = normalize_lexical_path_temporary(initial_directory);

    set_owned_string(&folder_dialog_directory, initial_directory);

    folder_dialog_query.count = 0;
    folder_dialog_error.count = 0;
    folder_dialog_cache_valid = false;

    text_input_reset_keeping_text(&folder_dialog_text_input);
    rebuild_folder_dialog_entries((String) { 0 });
}

void close_folder_dialog(void) {
    folder_dialog_error.count = 0;
    editor_mode               = MODE_NORMAL;
}

void folder_dialog_move_selection(int delta) {
    wrap_list_selection_index(&folder_dialog_index, folder_dialog_entries.count, delta);
    dialog_scroll_follow_selection(&folder_dialog_scroll);
    folder_dialog_error.count = 0;
}

void folder_dialog_navigate_to(String target_directory, String select_subdirectory_name) {
    String canonical = platform_resolve_canonical_path(target_directory, temporary_allocator);

    if (canonical.count == 0) {
        canonical = normalize_lexical_path_temporary(target_directory);
    } else {
        canonical = normalize_lexical_path_temporary(canonical);
    }

    set_owned_string(&folder_dialog_directory, canonical);

    folder_dialog_query.count = 0;
    folder_dialog_error.count = 0;

    text_input_reset_keeping_text(&folder_dialog_text_input);
    rebuild_folder_dialog_entries(select_subdirectory_name);
}

void folder_dialog_navigate_up(void) {
    String current = (folder_dialog_display_directory.count > 0) ? folder_dialog_display_directory : folder_dialog_directory;

    if (current.count == 0 || string_equals_cstring(current, "/")) return;

    String parent        = get_path_parent_directory_slice(current);
    String previous_name = string_clone_with_allocator(get_path_basename(current), temporary_allocator);

    if (parent.count > 0) {
        folder_dialog_navigate_to(parent, previous_name);
    }
}

void folder_dialog_navigate_into_selected(void) {
    if (folder_dialog_entries.count == 0) return;

    folder_dialog_index        = MIN(MAX(0, folder_dialog_index), folder_dialog_entries.count - 1);
    Folder_Dialog_Entry *entry = &folder_dialog_entries.data[folder_dialog_index];

    if (entry->kind == FOLDER_DIALOG_ENTRY_SUBDIRECTORY) {
        String target = string_clone_with_allocator(entry->full_path, temporary_allocator);
        folder_dialog_navigate_to(target, (String) { 0 });
        return;
    }

    if (entry->kind == FOLDER_DIALOG_ENTRY_PARENT) {
        folder_dialog_navigate_up();
        return;
    }

    if (folder_dialog_query.count > 0 && folder_dialog_display_directory.count > 0) {
        String target = string_clone_with_allocator(folder_dialog_display_directory, temporary_allocator);
        folder_dialog_navigate_to(target, (String) { 0 });
    }
}

void cancel_pending_open_folder(void) {
    reset_quit_discard_flags();
    pending_open_folder_path.count = 0;
    editor_mode                    = MODE_NORMAL;
}

void finish_open_folder_workspace_switch(void) {
    String target_path             = string_clone_with_allocator(pending_open_folder_path, temporary_allocator);
    pending_open_folder_path.count = 0;

    if (target_path.count == 0) {
        editor_mode = MODE_NORMAL;
        return;
    }

    save_workspace_session();

    cancel_all_background_searches();
    cancel_all_background_git_jobs();
    clear_folder_search_state();

    search_matches.count                           = 0;
    search_match_count                             = 0;
    search_match_index                             = 0;
    search_selected_index                          = -1;
    search_matches_truncated                       = false;
    find_in_buffers_saved_position.query.count     = 0;
    find_in_buffers_saved_position.restore_pending = false;
    folder_search_saved_position.query.count       = 0;
    folder_search_saved_position.restore_pending   = false;

    release_buffer_search_snapshot(active_buffer_search_snapshot);
    active_buffer_search_snapshot = NULL;

    reset_cached_search_display_metrics();

    for (int i = 0; i < file_tree_entries.count; i++) {
        string_free(&file_tree_entries.data[i].name);
        string_free(&file_tree_entries.data[i].relative_path);
        string_free(&file_tree_entries.data[i].full_path);
    }

    file_tree_entries.count = 0;

    release_workspace_file_list(file_explorer_files);
    release_workspace_file_list(file_explorer_displayed_files);

    file_explorer_files                           = NULL;
    file_explorer_displayed_files                 = NULL;
    file_explorer_filtered_entries.count          = 0;
    file_explorer_filtered_truncated              = false;
    file_explorer_last_completed_path_query.count = 0;
    file_explorer_last_filter_complete            = false;
    file_explorer_query.count                     = 0;

    cleanup_save_as_resources();

    for (int i = 0; i < save_as_expanded_directories.count; i++) {
        string_free(&save_as_expanded_directories.data[i]);
    }

    save_as_expanded_directories.count        = 0;
    save_as_selected_directory_relative.count = 0;

    for (int i = 0; i < recently_opened_file_paths.count; i++) {
        string_free(&recently_opened_file_paths.data[i]);
    }

    recently_opened_file_paths.count = 0;

    reset_transient_input_state();
    clear_all_editor_session_containers();

    char *target_cstring = to_cstring_with_allocator(target_path, temporary_allocator);

    if (platform_set_current_working_directory(target_cstring)) {
        set_workspace_directory(".");
    } else {
        set_workspace_directory(target_cstring);
    }

    bool session_loaded = load_workspace_session();

    sync_open_buffer_file_watches();

    if (!session_loaded || buffers.count == 0) {
        new_buffer();
        open_file_explorer();
    } else {
        editor_mode = MODE_NORMAL;
    }
}

void advance_open_folder_dialog_or_finish(void) {
    int next_dirty = find_next_dirty_buffer_for_quit();

    if (next_dirty != -1) {
        push_buffer_to_current_view(next_dirty);
        editor_mode        = MODE_CONFIRM_OPEN_FOLDER;
        quit_dialog_choice = QUIT_CHOICE_SAVE;
    } else {
        finish_open_folder_workspace_switch();
    }
}

void request_open_folder_workspace(String target_path) {
    char *target_cstring                  = to_cstring_with_allocator(target_path, temporary_allocator);
    Platform_File_Info target_information = platform_get_file_info(target_cstring);

    if (!target_information.exists) {
        set_folder_dialog_error("Folder does not exist");
        return;
    }

    if (!target_information.is_directory) {
        set_folder_dialog_error("Target path is not a directory");
        return;
    }

    String canonical_target  = normalize_lexical_path_temporary(platform_resolve_canonical_path(target_path, temporary_allocator));
    String canonical_current = normalize_lexical_path_temporary(platform_resolve_canonical_path(workspace_directory, temporary_allocator));

    if (canonical_target.count > 0 && strings_equal(canonical_target, canonical_current)) {
        close_folder_dialog();
        return;
    }

    set_owned_string(&pending_open_folder_path, canonical_target);
    close_folder_dialog();
    reset_quit_discard_flags();
    advance_open_folder_dialog_or_finish();
}

void folder_dialog_activate_selected(void) {
    if (folder_dialog_entries.count > 0) {
        folder_dialog_index        = MIN(MAX(0, folder_dialog_index), folder_dialog_entries.count - 1);
        Folder_Dialog_Entry *entry = &folder_dialog_entries.data[folder_dialog_index];

        if (entry->kind == FOLDER_DIALOG_ENTRY_PARENT) {
            folder_dialog_navigate_up();
            return;
        }

        String target_path = string_clone_with_allocator(entry->full_path, temporary_allocator);
        request_open_folder_workspace(target_path);
        return;
    }

    String trimmed = trim_string(folder_dialog_query);

    if (trimmed.count == 0) {
        set_folder_dialog_error("Folder does not exist");
        return;
    }

    String base_directory = (folder_dialog_directory.count > 0) ? folder_dialog_directory : string_from_constant_cstring("/");
    String resolved_path  = expand_folder_dialog_path_temporary(trimmed, base_directory);

    request_open_folder_workspace(resolved_path);
}

int find_save_as_expanded_directory_index(String relative_path) {
    for (int i = 0; i < save_as_expanded_directories.count; i++) {
        if (strings_equal(save_as_expanded_directories.data[i], relative_path)) {
            return i;
        }
    }

    return -1;
}

void expand_save_as_directory_path(String relative_path) {
    if (relative_path.count == 0) return;
    if (find_save_as_expanded_directory_index(relative_path) != -1) return;

    array_string_add(&save_as_expanded_directories, string_clone(relative_path));
}

void collapse_save_as_directory_path(String relative_path) {
    int index = find_save_as_expanded_directory_index(relative_path);

    if (index == -1) return;

    string_free(&save_as_expanded_directories.data[index]);
    array_string_remove(&save_as_expanded_directories, index);
}

void free_save_as_expanded_directories(void) {
    for (int i = 0; i < save_as_expanded_directories.count; i++) {
        string_free(&save_as_expanded_directories.data[i]);
    }

    array_string_free(&save_as_expanded_directories);
}

void free_save_as_directory_tree(void) {
    for (int i = 0; i < save_as_directory_tree.count; i++) {
        string_free(&save_as_directory_tree.data[i].name);
        string_free(&save_as_directory_tree.data[i].relative_path);
        string_free(&save_as_directory_tree.data[i].full_path);
    }

    save_as_directory_tree.count = 0;
}

void collect_save_as_directory_tree(String directory_path, String relative_directory, int depth, int parent_index, Array_Gitignore_Rule *rules, Directory_Identity *ancestors, int ancestor_count, const Array_Directory_Item *preloaded_items) {
    if (depth > MAXIMUM_DIRECTORY_DEPTH) return;

    Temporary_Storage_Mark directory_mark = temporary_storage_mark();
    int saved_rule_count                  = rules->count;
    Array_Directory_Item loaded_items     = { 0 };
    const Array_Directory_Item *items     = preloaded_items;

    if (items == NULL) {
        loaded_items = array_directory_item_new_with_allocator(temporary_allocator);
        load_directory_gitignore_and_items_filtered(directory_path, relative_directory, true, rules, &loaded_items);
        items = &loaded_items;
    }

    for (int i = 0; i < items->count; i++) {
        Directory_Item *item = &items->data[i];

        if (!item->is_directory) continue;

        bool can_recurse                     = !item->is_symbolic_link && depth < MAXIMUM_DIRECTORY_DEPTH && ancestor_count <= MAXIMUM_DIRECTORY_DEPTH;
        bool is_expanded_requested           = can_recurse && (find_save_as_expanded_directory_index(item->relative_path) != -1);
        int child_rule_count                 = rules->count;
        Array_Directory_Item child_items     = { 0 };
        bool has_children                    = false;
        bool has_valid_identity              = false;
        Directory_Identity child_identity    = { 0 };

        if (can_recurse) {
            char *child_cstring                  = to_cstring_with_allocator(item->full_path, temporary_allocator);
            Platform_File_Info child_information = platform_get_file_info(child_cstring);

            if (child_information.exists) {
                child_identity = (Directory_Identity) { child_information.device_id, child_information.inode_number };

                if (!ancestor_stack_contains_directory(ancestors, ancestor_count, child_identity)) {
                    has_valid_identity = true;
                    child_items        = array_directory_item_new_with_allocator(temporary_allocator);

                    load_directory_gitignore_and_items_filtered(item->full_path, item->relative_path, true, rules, &child_items);
                    has_children = (child_items.count > 0);
                }
            }
        }

        bool is_expanded = is_expanded_requested && has_children && has_valid_identity;
        int entry_index  = save_as_directory_tree.count;

        array_file_tree_entry_add(&save_as_directory_tree, (File_Tree_Entry) {
            .name          = string_clone(item->name),
            .relative_path = string_clone(item->relative_path),
            .full_path     = string_clone(item->full_path),
            .depth         = depth,
            .parent_index  = parent_index,
            .is_directory  = true,
            .is_expanded   = is_expanded,
            .has_children  = has_children,
        });

        if (is_expanded) {
            ancestors[ancestor_count] = child_identity;
            collect_save_as_directory_tree(item->full_path, item->relative_path, depth + 1, entry_index, rules, ancestors, ancestor_count + 1, &child_items);
        }

        free_gitignore_rules_from(rules, child_rule_count);
    }

    free_gitignore_rules_from(rules, saved_rule_count);
    temporary_storage_restore(directory_mark);
}

void rebuild_save_as_directory_tree(bool preserve_selection) {
    String selected_relative_path = { 0 };

    if (preserve_selection && save_as_selected_index >= 0 && save_as_selected_index < save_as_directory_tree.count) {
        selected_relative_path = string_clone_with_allocator(save_as_directory_tree.data[save_as_selected_index].relative_path, temporary_allocator);
    }

    free_save_as_directory_tree();

    if (workspace_directory.count == 0) {
        set_workspace_directory(".");
    }

    array_file_tree_entry_add(&save_as_directory_tree, (File_Tree_Entry) {
        .name          = string_from_cstring("."),
        .relative_path = (String) { 0 },
        .full_path     = string_clone(workspace_directory),
        .depth         = 0,
        .parent_index  = -1,
        .is_directory  = true,
        .is_expanded   = false,
    });

    Array_Gitignore_Rule rules = { 0 };
    Directory_Identity ancestors[MAXIMUM_DIRECTORY_DEPTH + 2];
    int ancestor_count                   = 0;
    char *root_cstring                   = to_cstring_with_allocator(workspace_directory, temporary_allocator);
    Platform_File_Info root_information  = platform_get_file_info(root_cstring);

    if (root_information.exists) {
        ancestors[ancestor_count++] = (Directory_Identity) { root_information.device_id, root_information.inode_number };
    }

    collect_save_as_directory_tree(workspace_directory, (String) { 0 }, 0, -1, &rules, ancestors, ancestor_count, NULL);
    free_gitignore_rules_from(&rules, 0);
    array_gitignore_rule_free(&rules);

    if (save_as_directory_tree.count == 0) {
        save_as_selected_index = 0;

        dialog_scroll_reset(&save_as_scroll);

        return;
    }

    if (preserve_selection) {
        for (int i = 0; i < save_as_directory_tree.count; i++) {
            if (strings_equal(save_as_directory_tree.data[i].relative_path, selected_relative_path)) {
                save_as_selected_index = i;
                return;
            }
        }
    }

    save_as_selected_index = MIN(MAX(0, save_as_selected_index), save_as_directory_tree.count - 1);
}

void expand_save_as_ancestor_directories(String relative_directory) {
    for (int i = 0; i < relative_directory.count; i++) {
        if (relative_directory.data[i] == '/') {
            expand_save_as_directory_path(slice(relative_directory, 0, i));
        }
    }
}

void set_save_as_selected_directory_relative(String relative_directory) {
    if (relative_directory.count == 0) {
        save_as_selected_directory_relative.count = 0;
        return;
    }

    if (save_as_selected_directory_relative.capacity == 0) {
        save_as_selected_directory_relative = string_new();
    } else {
        save_as_selected_directory_relative.count = 0;
    }

    string_append(&save_as_selected_directory_relative, relative_directory);
}

void save_as_sync_selected_directory(bool user_changed_folder) {
    String relative_directory = { 0 };

    if (save_as_filter_query.count > 0) {
        if (save_as_filtered_entries.count == 0 || save_as_displayed_directories == NULL) return;

        save_as_selected_index = MIN(MAX(0, save_as_selected_index), save_as_filtered_entries.count - 1);
        int directory_index    = save_as_filtered_entries.data[save_as_selected_index];

        if (directory_index < 0 || directory_index >= save_as_displayed_directories->entries.count) return;

        relative_directory = save_as_displayed_directories->entries.data[directory_index].relative_path;
    } else {
        if (save_as_directory_tree.count == 0) return;

        save_as_selected_index = MIN(MAX(0, save_as_selected_index), save_as_directory_tree.count - 1);
        relative_directory     = save_as_directory_tree.data[save_as_selected_index].relative_path;
    }

    set_save_as_selected_directory_relative(relative_directory);

    if (user_changed_folder) {
        String trimmed       = trim_string(save_as_input);
        bool starts_with_dot = (trimmed.count >= 3 && trimmed.data[0] == '.' && trimmed.data[1] == '.' && platform_is_path_separator(trimmed.data[2]));

        if (platform_is_absolute_path(trimmed) || starts_with_dot) {
            String basename    = string_clone_with_allocator(get_path_basename(trimmed), temporary_allocator);
            save_as_input.count = 0;

            string_append(&save_as_input, basename);
            text_input_reset_keeping_text(&save_as_text_input);
        }
    }
}

bool save_as_reveal_directory_in_tree(String relative_directory) {
    expand_save_as_ancestor_directories(relative_directory);
    rebuild_save_as_directory_tree(false);

    if (relative_directory.count == 0) {
        save_as_selected_index = 0;
        set_save_as_selected_directory_relative((String) { 0 });

        return true;
    }

    for (int i = 0; i < save_as_directory_tree.count; i++) {
        if (strings_equal(save_as_directory_tree.data[i].relative_path, relative_directory)) {
            save_as_selected_index = i;
            set_save_as_selected_directory_relative(relative_directory);

            return true;
        }
    }

    return false;
}

bool collect_workspace_directories_recursive(String directory_path, String relative_directory, int depth, Array_Gitignore_Rule *rules, Directory_Identity *ancestors, int ancestor_count, Array_Folder_File_Entry *output_directories, atomic_uint_fast64_t *cancellation_generation, u64 expected_generation) {
    if (depth > MAXIMUM_DIRECTORY_DEPTH) return true;
    if (cancellation_generation != NULL && atomic_load(cancellation_generation) != expected_generation) return false;

    Temporary_Storage_Mark directory_mark = temporary_storage_mark();
    int saved_rule_count                  = rules->count;
    Array_Directory_Item items            = array_directory_item_new_with_allocator(temporary_allocator);

    load_directory_gitignore_and_items_filtered(directory_path, relative_directory, true, rules, &items);

    bool completed = true;

    for (int i = 0; i < items.count; i++) {
        if ((i & 63) == 0 && cancellation_generation != NULL && atomic_load(cancellation_generation) != expected_generation) {
            completed = false;
            break;
        }

        Directory_Item *item = &items.data[i];

        if (!item->is_directory || item->is_symbolic_link) continue;
        if (ancestor_count > MAXIMUM_DIRECTORY_DEPTH) continue;

        char *child_cstring                  = to_cstring_with_allocator(item->full_path, temporary_allocator);
        Platform_File_Info child_information = platform_get_file_info(child_cstring);
        Directory_Identity child_identity    = { child_information.device_id, child_information.inode_number };

        if (!child_information.exists || ancestor_stack_contains_directory(ancestors, ancestor_count, child_identity)) {
            continue;
        }

        array_folder_file_entry_add(output_directories, (Folder_File_Entry) {
            .relative_path         = string_clone(item->relative_path),
            .full_path             = string_clone(item->full_path),
            .search_character_mask = compute_fuzzy_ascii_bitmask(item->relative_path.data, item->relative_path.count) | compute_fuzzy_ascii_bitmask((const u8 *)"/", 1),
        });

        ancestors[ancestor_count] = child_identity;

        if (!collect_workspace_directories_recursive(item->full_path, item->relative_path, depth + 1, rules, ancestors, ancestor_count + 1, output_directories, cancellation_generation, expected_generation)) {
            completed = false;
            break;
        }
    }

    free_gitignore_rules_from(rules, saved_rule_count);
    temporary_storage_restore(directory_mark);

    return completed;
}

bool collect_workspace_directories_from_directory(String root_directory, Array_Folder_File_Entry *output_directories, atomic_uint_fast64_t *cancellation_generation, u64 expected_generation) {
    free_folder_file_entries(output_directories);

    String resolved_root = (root_directory.count > 0) ? root_directory : string_from_constant_cstring(".");

    array_folder_file_entry_add(output_directories, (Folder_File_Entry) {
        .relative_path         = (String) { 0 },
        .full_path             = string_clone(resolved_root),
        .search_character_mask = compute_fuzzy_ascii_bitmask((const u8 *)"./", 2),
    });

    Array_Gitignore_Rule rules = { 0 };
    Directory_Identity ancestors[MAXIMUM_DIRECTORY_DEPTH + 2];
    int ancestor_count                   = 0;
    char *root_cstring                   = to_cstring_with_allocator(resolved_root, temporary_allocator);
    Platform_File_Info root_information  = platform_get_file_info(root_cstring);

    if (root_information.exists) {
        ancestors[ancestor_count++] = (Directory_Identity) { root_information.device_id, root_information.inode_number };
    }

    bool completed = collect_workspace_directories_recursive(resolved_root, (String) { 0 }, 0, &rules, ancestors, ancestor_count, output_directories, cancellation_generation, expected_generation);

    free_gitignore_rules_from(&rules, 0);
    array_gitignore_rule_free(&rules);

    return completed;
}

void save_as_index_worker_procedure(void *user_data) {
    Save_As_Index_Job *job           = (Save_As_Index_Job *)user_data;
    Editor_Context *previous_context = active_editor_context;
    active_editor_context            = job->context;

    Workspace_File_List *list = create_workspace_file_list();
    bool completed            = collect_workspace_directories_from_directory(job->root_directory, &list->entries, &active_save_as_index_generation, job->generation);

    if (completed) {
        platform_mutex_lock(save_as_result_mutex);

        bool still_current = (atomic_load(&active_save_as_index_generation) == job->generation) &&
                             (!save_as_has_published_directories || job->generation >= save_as_published_directories_generation);

        if (still_current) {
            if (save_as_has_published_directories) {
                release_workspace_file_list(save_as_published_directories);
            }

            save_as_published_directories            = list;
            save_as_published_directories_generation = job->generation;
            save_as_has_published_directories        = true;

            platform_mutex_unlock(save_as_result_mutex);
            platform_wakeup_main_thread();
        } else {
            platform_mutex_unlock(save_as_result_mutex);
            release_workspace_file_list(list);
        }
    } else {
        release_workspace_file_list(list);
    }

    string_free(&job->root_directory);
    free(job);

    active_editor_context = previous_context;
}

void save_as_filter_worker_procedure(void *user_data) {
    Save_As_Filter_Job *job          = (Save_As_Filter_Job *)user_data;
    Editor_Context *previous_context = active_editor_context;
    active_editor_context            = job->context;

    Array_Folder_File_Entry *entries = &job->directory_list->entries;
    bool cancelled                   = false;
    File_Match_Candidate *candidates = NULL;
    int candidate_count              = 0;

    if (job->query.count > 0 && entries->count > 0) {
        candidates     = memory_allocate_uninitialized(temporary_allocator, sizeof(File_Match_Candidate) * (s64)entries->count);
        u64 query_mask = compute_fuzzy_query_ascii_bitmask(job->query);

        for (int i = 0; i < entries->count; i++) {
            if ((i & 255) == 0 && atomic_load(&active_save_as_filter_generation) != job->generation) {
                cancelled = true;
                break;
            }

            Folder_File_Entry *entry = &entries->data[i];

            if ((entry->search_character_mask & query_mask) != query_mask) continue;

            Temporary_Storage_Mark entry_mark = temporary_storage_mark();
            String display_path               = { 0 };

            if (entry->relative_path.count == 0) {
                display_path = string_from_constant_cstring("./");
            } else {
                display_path = string_new_with_capacity_and_allocator(entry->relative_path.count + 2, temporary_allocator);
                string_append(&display_path, entry->relative_path);
                string_append_byte(&display_path, '/');
            }

            String basename = (entry->relative_path.count == 0) ? string_from_constant_cstring("./") : get_path_basename(entry->relative_path);
            int score       = 0;
            bool matched    = fuzzy_match_file_path(display_path, basename, job->query, &score);

            temporary_storage_restore(entry_mark);

            if (!matched) continue;

            candidates[candidate_count++] = (File_Match_Candidate) {
                .file_index      = i,
                .score           = score,
                .directory_depth = count_path_directory_depth(entry->relative_path),
                .path_length     = display_path.count,
            };
        }
    }

    if (!cancelled && atomic_load(&active_save_as_filter_generation) == job->generation) {
        if (candidate_count > 1) {
            qsort(candidates, (size_t)candidate_count, sizeof(File_Match_Candidate), compare_file_match_candidates);
        }

        Array_Int filtered = { 0 };

        if (candidate_count > 0) {
            array_int_ensure_capacity(&filtered, candidate_count);

            for (int i = 0; i < candidate_count; i++) {
                array_int_add(&filtered, candidates[i].file_index);
            }
        }

        platform_mutex_lock(save_as_result_mutex);

        bool still_current = (atomic_load(&active_save_as_filter_generation) == job->generation) &&
                             (!save_as_has_published_filter || job->generation >= save_as_published_filter_generation);

        if (still_current) {
            if (save_as_has_published_filter) {
                array_int_free(&save_as_published_filter_entries);
                release_workspace_file_list(save_as_published_filter_directories);
            }

            retain_workspace_file_list(job->directory_list);

            save_as_published_filter_entries     = filtered;
            save_as_published_filter_directories = job->directory_list;
            save_as_published_filter_generation  = job->generation;
            save_as_has_published_filter         = true;

            platform_mutex_unlock(save_as_result_mutex);
            platform_wakeup_main_thread();
        } else {
            platform_mutex_unlock(save_as_result_mutex);
            array_int_free(&filtered);
        }
    }

    string_free(&job->query);
    release_workspace_file_list(job->directory_list);
    free(job);

    active_editor_context = previous_context;
}

void cancel_background_save_as(void) {
    atomic_fetch_add(&active_save_as_index_generation, 1);
    atomic_fetch_add(&active_save_as_filter_generation, 1);

    save_as_indexing  = false;
    save_as_filtering = false;

    if (save_as_result_mutex != NULL) {
        platform_mutex_lock(save_as_result_mutex);

        if (save_as_has_published_directories) {
            release_workspace_file_list(save_as_published_directories);

            save_as_published_directories     = NULL;
            save_as_has_published_directories = false;
        }

        if (save_as_has_published_filter) {
            array_int_free(&save_as_published_filter_entries);
            release_workspace_file_list(save_as_published_filter_directories);

            save_as_published_filter_directories = NULL;
            save_as_has_published_filter         = false;
        }

        platform_mutex_unlock(save_as_result_mutex);
    }
}

void cleanup_save_as_resources(void) {
    cancel_background_save_as();
    release_workspace_file_list(save_as_directories);
    release_workspace_file_list(save_as_displayed_directories);

    save_as_directories            = NULL;
    save_as_displayed_directories  = NULL;
    save_as_filtered_entries.count = 0;
    save_as_error.count            = 0;

    free_save_as_directory_tree();
}

void rebuild_save_as_filtered_entries(void) {
    u64 generation = atomic_fetch_add(&active_save_as_filter_generation, 1) + 1;

    if (save_as_result_mutex != NULL) {
        platform_mutex_lock(save_as_result_mutex);

        if (save_as_has_published_filter) {
            array_int_free(&save_as_published_filter_entries);
            release_workspace_file_list(save_as_published_filter_directories);

            save_as_published_filter_directories = NULL;
            save_as_has_published_filter         = false;
        }

        platform_mutex_unlock(save_as_result_mutex);
    }

    if (save_as_filter_query.count == 0) {
        save_as_filtered_entries.count = 0;

        release_workspace_file_list(save_as_displayed_directories);

        save_as_displayed_directories = NULL;
        save_as_selected_index        = 0;
        save_as_filtering             = false;

        dialog_scroll_reset(&save_as_scroll);
        save_as_sync_selected_directory(false);

        return;
    }

    if (save_as_directories == NULL) {
        save_as_filtering = true;
        return;
    }

    save_as_filtering = true;

    Save_As_Filter_Job *job = calloc(1, sizeof(Save_As_Filter_Job));
    assert(job != NULL);

    job->context        = active_editor_context;
    job->generation     = generation;
    job->query          = string_clone(save_as_filter_query);
    job->directory_list = save_as_directories;

    retain_workspace_file_list(job->directory_list);
    thread_pool_submit(&global_thread_pool, save_as_filter_worker_procedure, job);
}

int get_save_as_entry_count(void) {
    if (save_as_filter_query.count > 0) {
        return save_as_filtered_entries.count;
    }

    return save_as_directory_tree.count;
}

void set_save_as_error(const char *message) {
    if (save_as_error.capacity == 0) {
        save_as_error = string_new();
    } else {
        save_as_error.count = 0;
    }

    string_append_cstring(&save_as_error, message);
}

void open_save_as_dialog(Save_As_Action action, bool is_save_as) {
    Buffer *buffer      = get_current_buffer();
    editor_mode         = MODE_SAVE_AS;
    save_as_action      = action;
    save_as_is_save_as  = is_save_as;
    save_as_focus      = SAVE_AS_FOCUS_FILENAME;

    dialog_scroll_reset(&save_as_scroll);

    if (save_as_input.capacity == 0) {
        save_as_input = string_new();
    } else {
        save_as_input.count = 0;
    }

    if (save_as_filter_query.capacity == 0) {
        save_as_filter_query = string_new();
    } else {
        save_as_filter_query.count = 0;
    }

    save_as_error.count                  = 0;
    save_as_filtered_entries.count       = 0;
    save_as_pending_overwrite_path.count = 0;

    cancel_background_save_as();
    release_workspace_file_list(save_as_directories);
    release_workspace_file_list(save_as_displayed_directories);

    save_as_directories           = NULL;
    save_as_displayed_directories = NULL;

    if (workspace_directory.count == 0) {
        set_workspace_directory(".");
    }

    if (buffer->filename.count > 0) {
        int last_separator = -1;

        for (int i = buffer->filename.count - 1; i >= 0; i--) {
            if (platform_is_path_separator(buffer->filename.data[i])) {
                last_separator = i;
                break;
            }
        }

        String parent_directory = { 0 };
        String basename         = buffer->filename;

        if (last_separator >= 0) {
            parent_directory = (last_separator == 0) ? slice(buffer->filename, 0, 1) : slice(buffer->filename, 0, last_separator);
            basename         = slice(buffer->filename, last_separator + 1, buffer->filename.count - last_separator - 1);
        }

        String canonical_workspace = platform_resolve_canonical_path(workspace_directory, temporary_allocator);
        String resolved_parent     = (parent_directory.count > 0) ? parent_directory : string_from_constant_cstring(".");
        String canonical_parent    = platform_resolve_canonical_path(resolved_parent, temporary_allocator);
        bool inside_workspace      = false;
        String relative_directory  = { 0 };

        if (canonical_workspace.count > 0) {
            if (strings_equal(canonical_parent, canonical_workspace)) {
                inside_workspace   = true;
                relative_directory = (String) { 0 };
            } else if (canonical_workspace.count == 1 && platform_is_path_separator(canonical_workspace.data[0]) && canonical_parent.count > 1 && platform_is_path_separator(canonical_parent.data[0])) {
                inside_workspace   = true;
                relative_directory = slice(canonical_parent, 1, canonical_parent.count - 1);
            } else if (canonical_parent.count > canonical_workspace.count + 1 && memcmp(canonical_parent.data, canonical_workspace.data, (size_t)canonical_workspace.count) == 0 && platform_is_path_separator(canonical_parent.data[canonical_workspace.count])) {
                inside_workspace   = true;
                relative_directory = slice(canonical_parent, canonical_workspace.count + 1, canonical_parent.count - canonical_workspace.count - 1);
            }
        }

        if (inside_workspace) {
            if (save_as_reveal_directory_in_tree(relative_directory)) {
                string_append(&save_as_input, basename);
            } else {
                save_as_selected_index = 0;
                set_save_as_selected_directory_relative((String) { 0 });

                String relative_path = join_path_with_allocator(relative_directory, basename, temporary_allocator);

                string_append(&save_as_input, relative_path);
            }
        } else {
            rebuild_save_as_directory_tree(false);

            save_as_selected_index = 0;
            set_save_as_selected_directory_relative((String) { 0 });
            string_append(&save_as_input, buffer->filename);
        }
    } else {
        rebuild_save_as_directory_tree(false);

        save_as_selected_index = 0;
        set_save_as_selected_directory_relative((String) { 0 });
    }

    text_input_reset_keeping_text(&save_as_text_input);
    text_input_reset_keeping_text(&save_as_filter_text_input);

    u64 generation   = atomic_load(&active_save_as_index_generation);
    save_as_indexing = true;

    Save_As_Index_Job *job = calloc(1, sizeof(Save_As_Index_Job));
    assert(job != NULL);

    job->context        = active_editor_context;
    job->generation     = generation;
    job->root_directory = string_clone(workspace_directory);

    thread_pool_submit(&global_thread_pool, save_as_index_worker_procedure, job);
}

void save_as_move_selection(int delta) {
    int entry_count = get_save_as_entry_count();

    if (entry_count <= 0) return;

    wrap_list_selection_index(&save_as_selected_index, entry_count, delta);
    save_as_sync_selected_directory(true);
    dialog_scroll_follow_selection(&save_as_scroll);
}

void save_as_expand_selected(void) {
    if (save_as_filter_query.count > 0) return;
    if (save_as_directory_tree.count == 0) return;

    save_as_selected_index = MIN(MAX(0, save_as_selected_index), save_as_directory_tree.count - 1);
    File_Tree_Entry *entry = &save_as_directory_tree.data[save_as_selected_index];

    if (entry->relative_path.count == 0 || !entry->has_children) return;

    if (!entry->is_expanded) {
        expand_save_as_directory_path(entry->relative_path);
        rebuild_save_as_directory_tree(true);
    } else if (save_as_selected_index + 1 < save_as_directory_tree.count && save_as_directory_tree.data[save_as_selected_index + 1].parent_index == save_as_selected_index) {
        save_as_selected_index += 1;
    }

    save_as_sync_selected_directory(true);
    dialog_scroll_follow_selection(&save_as_scroll);
}

void save_as_collapse_or_parent(void) {
    if (save_as_filter_query.count > 0) return;
    if (save_as_directory_tree.count == 0) return;

    save_as_selected_index = MIN(MAX(0, save_as_selected_index), save_as_directory_tree.count - 1);
    File_Tree_Entry *entry = &save_as_directory_tree.data[save_as_selected_index];

    if (entry->relative_path.count == 0) return;

    if (entry->is_expanded) {
        collapse_save_as_directory_path(entry->relative_path);
        rebuild_save_as_directory_tree(true);
    } else if (entry->parent_index >= 0) {
        save_as_selected_index = entry->parent_index;
    } else {
        save_as_selected_index = 0;
    }

    save_as_sync_selected_directory(true);
    dialog_scroll_follow_selection(&save_as_scroll);
}

void save_as_accept_selected_folder(void) {
    if (save_as_filter_query.count > 0) {
        if (save_as_filtered_entries.count > 0 && save_as_displayed_directories != NULL) {
            save_as_selected_index = MIN(MAX(0, save_as_selected_index), save_as_filtered_entries.count - 1);
            int directory_index    = save_as_filtered_entries.data[save_as_selected_index];

            if (directory_index >= 0 && directory_index < save_as_displayed_directories->entries.count) {
                String chosen_relative = string_clone_with_allocator(save_as_displayed_directories->entries.data[directory_index].relative_path, temporary_allocator);

                save_as_filter_query.count = 0;
                text_input_reset_keeping_text(&save_as_filter_text_input);
                rebuild_save_as_filtered_entries();
                save_as_reveal_directory_in_tree(chosen_relative);
                save_as_sync_selected_directory(true);
                dialog_scroll_follow_selection(&save_as_scroll);
            }
        }
    }

    save_as_focus = SAVE_AS_FOCUS_FILENAME;
}

void save_as_click_entry(int clicked_index) {
    int entry_count = get_save_as_entry_count();

    if (clicked_index < 0 || clicked_index >= entry_count) return;

    if (save_as_filter_query.count > 0) {
        save_as_selected_index = clicked_index;
        save_as_accept_selected_folder();

        return;
    }

    File_Tree_Entry *entry = &save_as_directory_tree.data[clicked_index];

    if (entry->relative_path.count > 0 && entry->has_children) {
        if (clicked_index != save_as_selected_index) {
            save_as_selected_index = clicked_index;

            if (!entry->is_expanded) {
                expand_save_as_directory_path(entry->relative_path);
                rebuild_save_as_directory_tree(true);
            }
        } else {
            if (entry->is_expanded) {
                collapse_save_as_directory_path(entry->relative_path);
            } else {
                expand_save_as_directory_path(entry->relative_path);
            }

            rebuild_save_as_directory_tree(true);
        }
    } else {
        save_as_selected_index = clicked_index;
    }

    save_as_sync_selected_directory(true);
}

void cancel_save_as(void) {
    bool was_save_all    = (save_as_action == SAVE_AS_ACTION_SAVE_ALL);
    bool was_open_folder = (save_as_action == SAVE_AS_ACTION_OPEN_FOLDER);

    if (save_as_action == SAVE_AS_ACTION_QUIT) {
        reset_quit_discard_flags();
    } else if (was_open_folder) {
        cancel_pending_open_folder();
    }

    save_as_action                       = SAVE_AS_ACTION_NONE;
    save_as_pending_overwrite_path.count = 0;

    cleanup_save_as_resources();

    if (was_save_all) {
        cancel_save_all_sequence();
    } else {
        editor_mode = MODE_NORMAL;
    }
}

bool execute_save_as_to_path(String target_path) {
    int last_separator = -1;

    for (int i = target_path.count - 1; i >= 0; i--) {
        if (platform_is_path_separator(target_path.data[i])) {
            last_separator = i;
            break;
        }
    }

    if (last_separator > 0) {
        String parent_path                    = slice(target_path, 0, last_separator);
        char *parent_cstring                  = to_cstring_with_allocator(parent_path, temporary_allocator);
        Platform_File_Info parent_information = platform_get_file_info(parent_cstring);

        if (parent_information.exists && !parent_information.is_directory) {
            set_save_as_error("Parent path is not a directory");
            return false;
        }

        if (!parent_information.exists) {
            if (!ensure_directory_exists(parent_cstring)) {
                set_save_as_error("Could not create directory");
                return false;
            }
        }
    }

    Buffer *buffer                    = get_current_buffer();
    String previous_filename          = buffer->filename;
    int previous_untitled_number      = buffer->untitled_number;
    bool previous_detection_cached    = buffer->syntax_detection_cached;

    buffer->filename                = string_clone(target_path);
    buffer->untitled_number         = 0;
    buffer->syntax_detection_cached = false;

    if (!save()) {
        string_free(&buffer->filename);

        buffer->filename                = previous_filename;
        buffer->untitled_number         = previous_untitled_number;
        buffer->syntax_detection_cached = previous_detection_cached;

        char error_buffer[320];

        snprintf(error_buffer, sizeof(error_buffer), "Could not save file: %s", get_save_error_reason(last_save_error_number));
        set_save_as_error(error_buffer);

        return false;
    }

    record_recently_opened_file_path(buffer->filename);
    string_free(&previous_filename);

    save_as_pending_overwrite_path.count = 0;

    cleanup_save_as_resources();

    Save_As_Action action = save_as_action;
    save_as_action        = SAVE_AS_ACTION_NONE;

    if (action == SAVE_AS_ACTION_CLOSE) {
        close_current_buffer();
        editor_mode = MODE_NORMAL;
    } else if (action == SAVE_AS_ACTION_QUIT) {
        advance_quit_dialog_or_finish();
    } else if (action == SAVE_AS_ACTION_OPEN_FOLDER) {
        advance_open_folder_dialog_or_finish();
    } else if (action == SAVE_AS_ACTION_SAVE_ALL) {
        (void)advance_save_all();
    } else {
        editor_mode = MODE_NORMAL;
    }

    return true;
}

void confirm_overwrite_with_choice(Overwrite_Choice choice) {
    if (choice == OVERWRITE_CHOICE_OVERWRITE) {
        String target_path                   = string_clone_with_allocator(save_as_pending_overwrite_path, temporary_allocator);
        save_as_pending_overwrite_path.count = 0;

        if (!execute_save_as_to_path(target_path)) {
            editor_mode = MODE_SAVE_AS;
        }

        return;
    }

    save_as_pending_overwrite_path.count = 0;
    editor_mode                          = MODE_SAVE_AS;
}

void confirm_save_as(void) {
    String trimmed = trim_string(save_as_input);

    if (trimmed.count == 0) {
        set_save_as_error("Filename cannot be empty");
        return;
    }

    if (platform_is_path_separator(trimmed.data[trimmed.count - 1])) {
        set_save_as_error("Filename cannot end with '/'");
        return;
    }

    if (string_equals_cstring(trimmed, ".") || string_equals_cstring(trimmed, "..")) {
        set_save_as_error("Invalid filename");
        return;
    }

    String target_path = { 0 };

    if (platform_is_absolute_path(trimmed)) {
        target_path = trimmed;
    } else {
        String cleaned = strip_leading_dot_slash(trimmed);

        if (cleaned.count == 0 || string_equals_cstring(cleaned, ".") || string_equals_cstring(cleaned, "..")) {
            set_save_as_error("Invalid filename");
            return;
        }

        String selected_directory_full = join_path_with_allocator(workspace_directory, save_as_selected_directory_relative, temporary_allocator);
        target_path                    = join_path_with_allocator(selected_directory_full, cleaned, temporary_allocator);
    }

    char *target_cstring                  = to_cstring_with_allocator(target_path, temporary_allocator);
    Platform_File_Info target_information = platform_get_file_info(target_cstring);

    if (target_information.exists && target_information.is_directory) {
        set_save_as_error("Target path is a directory");
        return;
    }

    int existing_buffer_index = find_open_buffer_by_path(target_path);

    if (existing_buffer_index != -1 && existing_buffer_index != current_buffer) {
        set_save_as_error("File is already open in another buffer");
        return;
    }

    if (target_information.exists) {
        if (save_as_pending_overwrite_path.capacity == 0) {
            save_as_pending_overwrite_path = string_new();
        } else {
            save_as_pending_overwrite_path.count = 0;
        }

        string_append(&save_as_pending_overwrite_path, target_path);

        overwrite_dialog_choice = OVERWRITE_CHOICE_CANCEL;
        editor_mode             = MODE_CONFIRM_OVERWRITE;

        return;
    }

    (void)execute_save_as_to_path(target_path);
}

void free_folder_search_match(Folder_Search_Match *match) {
    string_free(&match->line_preview);
}

void free_folder_search_match_array(Array_Folder_Search_Match *matches) {
    for (int i = 0; i < matches->count; i++) {
        free_folder_search_match(&matches->data[i]);
    }

    array_folder_search_match_free(matches);
}

void clear_folder_search_matches(void) {
    for (int i = 0; i < folder_search_matches.count; i++) {
        free_folder_search_match(&folder_search_matches.data[i]);
    }

    folder_search_matches.count = 0;
}

Folder_Search_Open_Buffers *create_folder_search_open_buffers(void) {
    int open_count = 0;

    for (int i = 0; i < buffers.count; i++) {
        if (buffers.data[i].filename.count > 0) {
            open_count += 1;
        }
    }

    if (open_count == 0) return NULL;

    Folder_Search_Open_Buffers *open_buffers = calloc(1, sizeof(Folder_Search_Open_Buffers));
    assert(open_buffers != NULL);

    atomic_init(&open_buffers->reference_count, 1);
    open_buffers->entries = calloc((size_t)open_count, sizeof(Folder_Search_Open_Buffer_Entry));
    assert(open_buffers->entries != NULL);

    int entry_index = 0;

    for (int i = 0; i < buffers.count; i++) {
        Buffer *buffer = &buffers.data[i];

        if (buffer->filename.count == 0) continue;

        Folder_Search_Open_Buffer_Entry *entry = &open_buffers->entries[entry_index++];
        String comparable_path                 = resolve_comparable_path_temporary(buffer->filename);
        char *filename_cstring                 = to_cstring_with_allocator(buffer->filename, temporary_allocator);
        Platform_File_Info file_information    = platform_get_file_info(filename_cstring);

        entry->normalized_path   = string_clone(comparable_path);
        entry->basename          = string_clone(get_path_basename(comparable_path));
        entry->original_basename = string_clone(get_path_basename(buffer->filename));
        entry->syntax            = settings.syntax_highlighting ? find_syntax_for_buffer(buffer) : NULL;
        entry->has_file_identity = file_information.exists;
        entry->device_id         = file_information.device_id;
        entry->inode_number      = file_information.inode_number;

        array_string_ensure_capacity(&entry->lines, buffer->lines.count);

        for (int y = 0; y < buffer->lines.count; y++) {
            array_string_add(&entry->lines, string_clone(buffer->lines.data[y]));
        }
    }

    open_buffers->entry_count = entry_index;

    return open_buffers;
}

void retain_folder_search_open_buffers(Folder_Search_Open_Buffers *open_buffers) {
    if (!open_buffers) return;

    atomic_fetch_add(&open_buffers->reference_count, 1);
}

void release_folder_search_open_buffers(Folder_Search_Open_Buffers *open_buffers) {
    if (!open_buffers) return;

    if (atomic_fetch_sub(&open_buffers->reference_count, 1) != 1) return;

    for (int i = 0; i < open_buffers->entry_count; i++) {
        Folder_Search_Open_Buffer_Entry *entry = &open_buffers->entries[i];

        string_free(&entry->normalized_path);
        string_free(&entry->basename);
        string_free(&entry->original_basename);

        for (int y = 0; y < entry->lines.count; y++) {
            string_free(&entry->lines.data[y]);
        }

        array_string_free(&entry->lines);
    }

    free(open_buffers->entries);
    free(open_buffers);
}

Folder_Search_Open_Buffer_Entry *find_folder_search_open_buffer(Folder_Search_Open_Buffers *open_buffers, String path) {
    if (!open_buffers) return NULL;

    String target_basename = get_path_basename(path);
    bool basename_matched  = false;

    for (int i = 0; i < open_buffers->entry_count; i++) {
        Folder_Search_Open_Buffer_Entry *entry = &open_buffers->entries[i];

        if (strings_equal(entry->basename, target_basename) || strings_equal(entry->original_basename, target_basename)) {
            basename_matched = true;
            break;
        }
    }

    if (!basename_matched) return NULL;

    String comparable_target              = resolve_comparable_path_temporary(path);
    char *target_cstring                  = to_cstring_with_allocator(path, temporary_allocator);
    Platform_File_Info target_information = platform_get_file_info(target_cstring);

    for (int i = 0; i < open_buffers->entry_count; i++) {
        Folder_Search_Open_Buffer_Entry *entry = &open_buffers->entries[i];

        if (strings_equal(entry->normalized_path, comparable_target)) {
            return entry;
        }

        if (target_information.exists && entry->has_file_identity && entry->device_id == target_information.device_id && entry->inode_number == target_information.inode_number) {
            return entry;
        }
    }

    return NULL;
}

void cancel_background_folder_search(bool cancel_index) {
    if (cancel_index) {
        atomic_fetch_add(&active_folder_search_session_id, 1);
        folder_search_indexing = false;
    }

    atomic_fetch_add(&active_folder_search_generation, 1);
    folder_search_in_progress = false;

    if (folder_search_result_mutex != NULL) {
        platform_mutex_lock(folder_search_result_mutex);

        if (cancel_index && folder_search_has_published_file_list) {
            release_workspace_file_list(folder_search_published_file_list);
            folder_search_published_file_list     = NULL;
            folder_search_has_published_file_list = false;
        }

        if (folder_search_has_published_matches) {
            free_folder_search_match_array(&folder_search_published_matches);
            release_workspace_file_list(folder_search_published_matches_file_list);
            folder_search_published_matches_file_list = NULL;
            folder_search_has_published_matches       = false;
            folder_search_published_snapshot_sequence = 0;
        }

        platform_mutex_unlock(folder_search_result_mutex);
    }
}

void clear_displayed_folder_search_matches(void) {
    clear_folder_search_matches();
    release_workspace_file_list(folder_search_displayed_file_list);
    folder_search_displayed_file_list  = NULL;
    folder_search_displayed_generation = 0;
    folder_search_selected_index       = -1;
    search_has_match                   = false;
    search_match_count                 = 0;
    search_match_index                 = 0;

    dialog_scroll_reset(&folder_search_scroll);
}

void clear_folder_search_state(void) {
    clear_displayed_folder_search_matches();
    release_workspace_file_list(folder_search_file_list);
    release_folder_search_open_buffers(folder_search_open_buffers);
    folder_search_file_list    = NULL;
    folder_search_open_buffers = NULL;
}

int compare_folder_search_matches(const void *left_pointer, const void *right_pointer) {
    const Folder_Search_Match *left  = (const Folder_Search_Match *)left_pointer;
    const Folder_Search_Match *right = (const Folder_Search_Match *)right_pointer;

    if (left->score != right->score) {
        return (left->score > right->score) ? -1 : 1;
    }

    if (left->file_index != right->file_index) {
        return (left->file_index < right->file_index) ? -1 : 1;
    }

    if (left->y != right->y) {
        return (left->y < right->y) ? -1 : 1;
    }

    if (left->x != right->x) {
        return (left->x < right->x) ? -1 : 1;
    }


    return 0;
}

void prune_folder_search_match_array(Array_Folder_Search_Match *matches, bool *has_minimum_score, int *minimum_score) {
    if (matches->count > 1) {
        qsort(matches->data, (size_t)matches->count, sizeof(Folder_Search_Match), compare_folder_search_matches);
    }

    if (matches->count > MAXIMUM_FOLDER_SEARCH_MATCHES) {
        for (int i = MAXIMUM_FOLDER_SEARCH_MATCHES; i < matches->count; i++) {
            free_folder_search_match(&matches->data[i]);
        }

        matches->count = MAXIMUM_FOLDER_SEARCH_MATCHES;
    }

    if (matches->count >= MAXIMUM_FOLDER_SEARCH_MATCHES) {
        *has_minimum_score = true;
        *minimum_score     = matches->data[MAXIMUM_FOLDER_SEARCH_MATCHES - 1].score;
    }
}

Array_Folder_Search_Match clone_folder_search_match_array(const Array_Folder_Search_Match *source) {
    Array_Folder_Search_Match clone = { 0 };

    if (source->count <= 0) return clone;

    array_folder_search_match_ensure_capacity(&clone, source->count);

    for (int i = 0; i < source->count; i++) {
        Folder_Search_Match match = source->data[i];
        match.line_preview        = string_clone(match.line_preview);
        array_folder_search_match_add(&clone, match);
    }

    return clone;
}

String make_borrowed_string_slice(String source) {
    return (String) {
        .data  = source.data,
        .count = source.count,
        .flags = STRING_CONSTANT,
    };
}

const Syntax_Definition *resolve_syntax_for_folder_file(bool syntax_highlighting_enabled, String display_path, String file_path, String first_line) {
    if (!syntax_highlighting_enabled) return NULL;

    const Syntax_Definition *syntax = find_syntax_for_filename(display_path);

    if (syntax == NULL) {
        syntax = find_syntax_for_filename(file_path);
    }

    if (syntax == NULL && first_line.count > 0) {
        syntax = find_syntax_for_shebang(first_line);
    }

    return syntax;
}

String clone_bounded_folder_preview(String line, int match_x, int match_length, int *output_preview_match_x) {
    if (line.count <= MAXIMUM_FOLDER_PREVIEW_BYTES) {
        if (output_preview_match_x != NULL) *output_preview_match_x = match_x;
        return string_clone(line);
    }

    int clamped_x      = MIN(MAX(0, match_x), line.count);
    int clamped_length = MIN(MAX(0, match_length), line.count - clamped_x);
    int margin         = (MAXIMUM_FOLDER_PREVIEW_BYTES - clamped_length) / 2;

    if (margin < 0) margin = 0;

    int start_offset = MAX(0, clamped_x - margin);
    int end_offset   = MIN(line.count, start_offset + MAXIMUM_FOLDER_PREVIEW_BYTES);

    if (end_offset - start_offset < MAXIMUM_FOLDER_PREVIEW_BYTES) {
        start_offset = MAX(0, end_offset - MAXIMUM_FOLDER_PREVIEW_BYTES);
    }

    while (start_offset > 0 && start_offset < clamped_x && (line.data[start_offset] & 0xC0) == 0x80) {
        start_offset -= 1;
    }

    while (end_offset < line.count && end_offset > clamped_x + clamped_length && (line.data[end_offset] & 0xC0) == 0x80) {
        end_offset -= 1;
    }

    if (output_preview_match_x != NULL) {
        *output_preview_match_x = clamped_x - start_offset;
    }

    return string_clone(slice(line, start_offset, end_offset - start_offset));
}

void update_folder_search_cutoff(Folder_Search_Job *job) {
    if (job->merged_matches.count >= MAXIMUM_FOLDER_SEARCH_MATCHES) {
        int cutoff_file_index = job->merged_matches.data[MAXIMUM_FOLDER_SEARCH_MATCHES - 1].file_index;
        int current_cutoff    = atomic_load(&job->match_cutoff_file_index);

        while (cutoff_file_index < current_cutoff) {
            if (atomic_compare_exchange_weak(&job->match_cutoff_file_index, &current_cutoff, cutoff_file_index)) {
                break;
            }
        }
    }
}

bool scan_open_buffer_for_folder_matches(Folder_Search_Job *job, int file_index, Folder_File_Entry *file_entry, Folder_Search_Open_Buffer_Entry *open_buffer, Array_Folder_Search_Match *local_matches, bool *has_minimum_score, int *minimum_score) {
    String borrowed_file_path    = make_borrowed_string_slice(file_entry->full_path);
    String borrowed_display_path = make_borrowed_string_slice(file_entry->relative_path);

    for (int y = 0; y < open_buffer->lines.count; y++) {
        if ((y & 255) == 0 && atomic_load(&active_folder_search_generation) != job->generation) {
            return false;
        }

        if (file_index > atomic_load(&job->match_cutoff_file_index)) {
            return true;
        }

        String line  = open_buffer->lines.data[y];
        int position = 0;

        while (position <= line.count - job->query.count) {
            int hit = find_subbytes_forward_with_options(line.data, line.count, job->query.data, job->query.count, position, job->case_sensitive, job->whole_word);

            if (hit == -1) break;

            int preview_match_x = 0;
            String preview      = clone_bounded_folder_preview(line, hit, job->query.count, &preview_match_x);

            array_folder_search_match_add(local_matches, (Folder_Search_Match) {
                .file_path       = borrowed_file_path,
                .display_path    = borrowed_display_path,
                .line_preview    = preview,
                .syntax          = open_buffer->syntax,
                .syntax_state    = (Syntax_Line_State) { 0 },
                .x               = hit,
                .preview_match_x = preview_match_x,
                .y               = y,
                .length          = job->query.count,
                .score           = 0,
                .file_index      = file_index,
            });

            if (local_matches->count >= MAXIMUM_FOLDER_SEARCH_MATCHES * 2) {
                prune_folder_search_match_array(local_matches, has_minimum_score, minimum_score);
            }

            position = hit + 1;
        }
    }

    return true;
}

bool scan_disk_file_for_folder_matches(Folder_Search_Job *job, int file_index, Folder_File_Entry *file_entry, u8 **read_buffer, int *read_buffer_capacity, Array_Folder_Search_Match *local_matches, bool *has_minimum_score, int *minimum_score) {
    char *full_cstring               = to_cstring_with_allocator(file_entry->full_path, temporary_allocator);
    int byte_count                   = 0;
    Platform_File_Read_Status status = platform_read_file_into_buffer(full_cstring, MAXIMUM_SEARCH_FILE_BYTES, read_buffer, read_buffer_capacity, &byte_count);

    if (status != PLATFORM_FILE_READ_OK || byte_count <= 0) {
        return true;
    }

    if (bytes_look_binary(*read_buffer, byte_count)) {
        return true;
    }

    String borrowed_file_path       = make_borrowed_string_slice(file_entry->full_path);
    String borrowed_display_path    = make_borrowed_string_slice(file_entry->relative_path);
    const Syntax_Definition *syntax = NULL;
    bool syntax_resolved            = false;
    String first_line               = { 0 };

    const u8 *cursor = *read_buffer;
    int remaining    = byte_count;
    int line_index   = 0;

    while (remaining > 0) {
        if ((line_index & 255) == 0 && atomic_load(&active_folder_search_generation) != job->generation) {
            return false;
        }

        if (file_index > atomic_load(&job->match_cutoff_file_index)) {
            return true;
        }

        const u8 *newline = memchr(cursor, '\n', (size_t)remaining);
        int line_length   = newline ? (int)(newline - cursor) : remaining;
        int trimmed_count = line_length;

        if (trimmed_count > 0 && cursor[trimmed_count - 1] == '\r') {
            trimmed_count -= 1;
        }

        String line = {
            .data  = (u8 *)(uintptr_t)cursor,
            .count = trimmed_count,
        };

        if (line_index == 0) {
            first_line = line;
        }

        int position = 0;

        while (position <= line.count - job->query.count) {
            int hit = find_subbytes_forward_with_options(line.data, line.count, job->query.data, job->query.count, position, job->case_sensitive, job->whole_word);

            if (hit == -1) break;

            if (!syntax_resolved) {
                syntax = resolve_syntax_for_folder_file(job->syntax_highlighting_enabled, file_entry->relative_path, file_entry->full_path, first_line);
                syntax_resolved = true;
            }

            int preview_match_x = 0;
            String preview      = clone_bounded_folder_preview(line, hit, job->query.count, &preview_match_x);

            array_folder_search_match_add(local_matches, (Folder_Search_Match) {
                .file_path       = borrowed_file_path,
                .display_path    = borrowed_display_path,
                .line_preview    = preview,
                .syntax          = syntax,
                .syntax_state    = (Syntax_Line_State) { 0 },
                .x               = hit,
                .preview_match_x = preview_match_x,
                .y               = line_index,
                .length          = job->query.count,
                .score           = 0,
                .file_index      = file_index,
            });

            if (local_matches->count >= MAXIMUM_FOLDER_SEARCH_MATCHES * 2) {
                prune_folder_search_match_array(local_matches, has_minimum_score, minimum_score);
            }

            position = hit + 1;
        }

        if (!newline) break;

        int advance = line_length + 1;
        cursor     += advance;
        remaining  -= advance;
        line_index += 1;
    }

    return true;
}

void folder_search_index_worker_procedure(void *user_data) {
    Folder_Search_Index_Job *job     = (Folder_Search_Index_Job *)user_data;
    Editor_Context *previous_context = active_editor_context;
    active_editor_context            = job->context;

    Workspace_File_List *list = create_workspace_file_list();

    bool completed = collect_workspace_files_from_directory(job->root_directory, &list->entries, &active_folder_search_session_id, job->session_id);

    if (completed) {
        platform_mutex_lock(folder_search_result_mutex);

        bool still_current = (atomic_load(&active_folder_search_session_id) == job->session_id) &&
                             (!folder_search_has_published_file_list || job->session_id >= folder_search_published_file_list_session_id);

        if (still_current) {
            if (folder_search_has_published_file_list) {
                release_workspace_file_list(folder_search_published_file_list);
            }

            folder_search_published_file_list            = list;
            folder_search_published_file_list_session_id = job->session_id;
            folder_search_has_published_file_list        = true;

            platform_mutex_unlock(folder_search_result_mutex);
            platform_wakeup_main_thread();
        } else {
            platform_mutex_unlock(folder_search_result_mutex);
            release_workspace_file_list(list);
        }
    } else {
        release_workspace_file_list(list);
    }

    string_free(&job->root_directory);
    free(job);

    active_editor_context = previous_context;
}

void folder_search_scan_worker_procedure(void *user_data) {
    Folder_Search_Job *job           = (Folder_Search_Job *)user_data;
    Editor_Context *previous_context = active_editor_context;
    active_editor_context            = job->context;

    Array_Folder_File_Entry *files          = &job->file_list->entries;
    Array_Folder_Search_Match local_matches = { 0 };
    u8 *read_buffer                         = NULL;
    int read_buffer_capacity                = 0;
    bool has_minimum_score                  = false;
    int minimum_score                       = 0;
    bool cancelled                          = false;

    for (;;) {
        if (atomic_load(&active_folder_search_generation) != job->generation) {
            cancelled = true;
            break;
        }

        int batch_start = atomic_fetch_add(&job->next_file_index, 8);
        if (batch_start >= files->count) break;

        int batch_end = MIN(batch_start + 8, files->count);

        for (int file_index = batch_start; file_index < batch_end; file_index++) {
            if (atomic_load(&active_folder_search_generation) != job->generation) {
                cancelled = true;
                break;
            }

            if (file_index > atomic_load(&job->match_cutoff_file_index)) {
                break;
            }

            Folder_File_Entry *entry                 = &files->data[file_index];
            Folder_Search_Open_Buffer_Entry *open_buffer = find_folder_search_open_buffer(job->open_buffers, entry->full_path);

            if (open_buffer != NULL) {
                if (!scan_open_buffer_for_folder_matches(job, file_index, entry, open_buffer, &local_matches, &has_minimum_score, &minimum_score)) {
                    cancelled = true;
                    break;
                }
            } else {
                if (!scan_disk_file_for_folder_matches(job, file_index, entry, &read_buffer, &read_buffer_capacity, &local_matches, &has_minimum_score, &minimum_score)) {
                    cancelled = true;
                    break;
                }
            }

            reset_temporary_storage();
        }

        if (cancelled) break;

        Array_Folder_Search_Match snapshot_matches = { 0 };
        bool should_publish                        = false;
        u64 snapshot_sequence                      = 0;

        platform_mutex_lock(job->merge_mutex);

        if (local_matches.count > 0) {
            array_folder_search_match_ensure_capacity(&job->merged_matches, job->merged_matches.count + local_matches.count);

            for (int i = 0; i < local_matches.count; i++) {
                array_folder_search_match_add(&job->merged_matches, local_matches.data[i]);
            }

            local_matches.count = 0;

            if (job->merged_matches.count >= MAXIMUM_FOLDER_SEARCH_MATCHES * 2) {
                prune_folder_search_match_array(&job->merged_matches, &job->has_minimum_score, &job->minimum_score);
                update_folder_search_cutoff(job);
            }
        }

        has_minimum_score = job->has_minimum_score;
        minimum_score     = job->minimum_score;

        u64 now = platform_get_time_milliseconds();

        if (now - job->last_publish_time_milliseconds >= 40 && atomic_load(&active_folder_search_generation) == job->generation) {
            prune_folder_search_match_array(&job->merged_matches, &job->has_minimum_score, &job->minimum_score);
            update_folder_search_cutoff(job);

            has_minimum_score                   = job->has_minimum_score;
            minimum_score                       = job->minimum_score;
            snapshot_matches                    = clone_folder_search_match_array(&job->merged_matches);
            snapshot_sequence                   = ++job->next_snapshot_sequence;
            job->last_publish_time_milliseconds = now;
            should_publish                      = true;
        }

        platform_mutex_unlock(job->merge_mutex);

        if (should_publish) {
            platform_mutex_lock(folder_search_result_mutex);

            bool still_current = (atomic_load(&active_folder_search_generation) == job->generation) &&
                                 (!folder_search_has_published_matches ||
                                  job->generation > folder_search_published_matches_generation ||
                                  (job->generation == folder_search_published_matches_generation &&
                                   !folder_search_published_matches_final &&
                                   snapshot_sequence > folder_search_published_snapshot_sequence));

            if (still_current) {
                if (folder_search_has_published_matches) {
                    free_folder_search_match_array(&folder_search_published_matches);
                    release_workspace_file_list(folder_search_published_matches_file_list);
                }

                retain_workspace_file_list(job->file_list);

                folder_search_published_matches            = snapshot_matches;
                folder_search_published_matches_generation = job->generation;
                folder_search_published_snapshot_sequence  = snapshot_sequence;
                folder_search_published_matches_final      = false;
                folder_search_published_matches_file_list  = job->file_list;
                folder_search_has_published_matches        = true;

                platform_mutex_unlock(folder_search_result_mutex);
                platform_wakeup_main_thread();
            } else {
                platform_mutex_unlock(folder_search_result_mutex);
                free_folder_search_match_array(&snapshot_matches);
            }
        }
    }

    free_folder_search_match_array(&local_matches);
    free(read_buffer);

    int remaining = atomic_fetch_sub(&job->remaining_workers, 1) - 1;

    if (remaining == 0) {
        if (atomic_load(&active_folder_search_generation) == job->generation) {
            prune_folder_search_match_array(&job->merged_matches, &job->has_minimum_score, &job->minimum_score);
            update_folder_search_cutoff(job);

            u64 final_sequence = ++job->next_snapshot_sequence;

            platform_mutex_lock(folder_search_result_mutex);

            bool still_current = (atomic_load(&active_folder_search_generation) == job->generation) &&
                                 (!folder_search_has_published_matches || job->generation >= folder_search_published_matches_generation);

            if (still_current) {
                if (folder_search_has_published_matches) {
                    free_folder_search_match_array(&folder_search_published_matches);
                    release_workspace_file_list(folder_search_published_matches_file_list);
                }

                retain_workspace_file_list(job->file_list);

                folder_search_published_matches            = job->merged_matches;
                folder_search_published_matches_generation = job->generation;
                folder_search_published_snapshot_sequence  = final_sequence;
                folder_search_published_matches_final      = true;
                folder_search_published_matches_file_list  = job->file_list;
                folder_search_has_published_matches        = true;

                platform_mutex_unlock(folder_search_result_mutex);
                platform_wakeup_main_thread();
            } else {
                platform_mutex_unlock(folder_search_result_mutex);
                free_folder_search_match_array(&job->merged_matches);
            }
        } else {
            free_folder_search_match_array(&job->merged_matches);
        }

        string_free(&job->query);
        release_workspace_file_list(job->file_list);
        release_folder_search_open_buffers(job->open_buffers);
        platform_mutex_destroy(job->merge_mutex);
        free(job);
    }

    active_editor_context = previous_context;
}

void start_folder_search_scan_job(void) {
    u64 generation = atomic_load(&active_folder_search_generation);

    if (search_query.count == 0) {
        folder_search_in_progress = false;
        return;
    }

    if (folder_search_file_list == NULL) {
        folder_search_in_progress = true;
        return;
    }

    int file_count = folder_search_file_list->entries.count;

    if (file_count == 0) {
        clear_displayed_folder_search_matches();
        folder_search_in_progress = false;
        return;
    }

    int worker_count          = MIN(thread_pool_get_worker_count(&global_thread_pool), MAX(1, (file_count + 7) / 8));
    folder_search_in_progress = true;

    Folder_Search_Job *job = calloc(1, sizeof(Folder_Search_Job));
    assert(job != NULL);

    job->context                     = active_editor_context;
    job->generation                  = generation;
    job->query                       = string_clone(search_query);
    job->case_sensitive              = search_case_sensitive;
    job->whole_word                  = search_whole_word;
    job->syntax_highlighting_enabled = settings.syntax_highlighting;
    job->file_list                   = folder_search_file_list;
    job->open_buffers                = folder_search_open_buffers;

    retain_workspace_file_list(job->file_list);
    retain_folder_search_open_buffers(job->open_buffers);

    atomic_init(&job->next_file_index, 0);
    atomic_init(&job->remaining_workers, worker_count);
    atomic_init(&job->match_cutoff_file_index, INT32_MAX);

    job->merge_mutex                    = platform_mutex_create();
    job->last_publish_time_milliseconds = platform_get_time_milliseconds();
    job->next_snapshot_sequence         = 0;

    for (int i = 0; i < worker_count; i++) {
        thread_pool_submit(&global_thread_pool, folder_search_scan_worker_procedure, job);
    }
}

void update_find_in_folder_matches(void) {
    folder_search_saved_position.restore_pending = false;
    cancel_background_folder_search(false);

    if (search_query.count == 0) {
        clear_displayed_folder_search_matches();
        return;
    }

    start_folder_search_scan_job();
}

void open_find_in_folder(void) {
    prepare_find_session(MODE_FIND_IN_FOLDER);
    cancel_background_folder_search(true);
    clear_folder_search_state();
    prepare_saved_search_list_position(&folder_search_saved_position, search_query, !search_query_from_selection);

    if (workspace_directory.count == 0) {
        set_workspace_directory(".");
    }

    folder_search_open_buffers = create_folder_search_open_buffers();
    folder_search_indexing     = true;
    folder_search_in_progress  = (search_query.count > 0);

    Folder_Search_Index_Job *job = calloc(1, sizeof(Folder_Search_Index_Job));
    assert(job != NULL);

    job->context        = active_editor_context;
    job->session_id     = atomic_load(&active_folder_search_session_id);
    job->root_directory = string_clone(workspace_directory);

    thread_pool_submit(&global_thread_pool, folder_search_index_worker_procedure, job);
}

void find_in_folder_move_selection(int delta) {
    if (folder_search_matches.count == 0) return;

    folder_search_saved_position.restore_pending = false;

    wrap_list_selection_index(&folder_search_selected_index, folder_search_matches.count, delta);
    dialog_scroll_follow_selection(&folder_search_scroll);

    search_match_index = folder_search_selected_index + 1;
}

void confirm_find_in_folder(void) {
    editor_mode = MODE_NORMAL;
    cancel_background_folder_search(true);
    save_search_list_position(&folder_search_saved_position, search_query, folder_search_selected_index, &folder_search_scroll);

    if (folder_search_matches.count == 0 || folder_search_selected_index < 0 || folder_search_selected_index >= folder_search_matches.count) {
        clear_folder_search_state();
        return;
    }

    Folder_Search_Match *match = &folder_search_matches.data[folder_search_selected_index];
    String target_path         = string_clone_with_allocator(match->file_path, temporary_allocator);
    String display_name        = string_clone_with_allocator(match->display_path, temporary_allocator);
    int match_x                = match->x;
    int match_y                = match->y;
    int match_length           = match->length;

    clear_folder_search_state();

    Platform_File_Read_Status status = PLATFORM_FILE_READ_OK;
    int error_number                 = 0;

    if (!open_file_path_with_status(target_path, &status, &error_number)) {
        open_file_open_error_dialog(display_name, status, error_number);
        return;
    }

    Buffer *target                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();
    int clamped_y                 = MIN(MAX(0, match_y), target->lines.count - 1);
    int clamped_x                 = MIN(MAX(0, match_x), target->lines.data[clamped_y].count);

    before_find_cursor_x = view_state->cursor_x;
    before_find_cursor_y = view_state->cursor_y;

    apply_search_match_range(target, view_state, clamped_x, clamped_y, match_length);
    record_find_jump_operation(target, view_state);
    center_cursor_in_viewport(target, view_state);
}

void cancel_find_in_folder(void) {
    editor_mode = MODE_NORMAL;
    cancel_background_folder_search(true);
    save_search_list_position(&folder_search_saved_position, search_query, folder_search_selected_index, &folder_search_scroll);
    clear_folder_search_state();
}

bool poll_background_file_explorer_results(void) {
    if (!file_explorer_result_mutex) return false;

    bool has_files                 = false;
    u64 files_generation           = 0;
    Workspace_File_List *file_list = NULL;

    bool has_filter                    = false;
    u64 filter_generation              = 0;
    Array_Int filter_entries           = { 0 };
    bool filter_truncated              = false;
    String filter_path_query           = { 0 };
    Workspace_File_List *filter_files  = NULL;

    platform_mutex_lock(file_explorer_result_mutex);

    if (file_explorer_has_published_files) {
        has_files                         = true;
        files_generation                  = file_explorer_published_files_generation;
        file_list                         = file_explorer_published_files;
        file_explorer_published_files     = NULL;
        file_explorer_has_published_files = false;
    }

    if (file_explorer_has_published_filter) {
        has_filter                                = true;
        filter_generation                         = file_explorer_published_filter_generation;
        filter_entries                            = file_explorer_published_filter_entries;
        filter_truncated                          = file_explorer_published_filter_truncated;
        filter_path_query                         = file_explorer_published_filter_path_query;
        filter_files                              = file_explorer_published_filter_files;
        file_explorer_published_filter_entries    = (Array_Int) { 0 };
        file_explorer_published_filter_truncated  = false;
        file_explorer_published_filter_path_query = (String) { 0 };
        file_explorer_published_filter_files      = NULL;
        file_explorer_has_published_filter        = false;
    }

    platform_mutex_unlock(file_explorer_result_mutex);

    bool changed = false;

    if (has_files) {
        if (editor_mode == MODE_FILE_EXPLORER && files_generation == atomic_load(&active_file_explorer_index_generation)) {
            release_workspace_file_list(file_explorer_files);

            file_explorer_files                = file_list;
            file_explorer_indexing             = false;
            file_explorer_last_filter_complete = false;
            changed                            = true;

            if (file_explorer_query.count > 0) {
                rebuild_file_explorer_filtered_entries();
            }
        } else {
            release_workspace_file_list(file_list);
        }
    }

    if (has_filter) {
        if (editor_mode == MODE_FILE_EXPLORER && filter_generation == atomic_load(&active_file_explorer_filter_generation) && file_explorer_query.count > 0) {
            array_int_free(&file_explorer_filtered_entries);
            file_explorer_filtered_entries   = filter_entries;
            file_explorer_filtered_truncated = filter_truncated;

            string_free(&file_explorer_last_completed_path_query);
            file_explorer_last_completed_path_query = filter_path_query;
            file_explorer_last_filter_complete      = !filter_truncated;

            release_workspace_file_list(file_explorer_displayed_files);
            file_explorer_displayed_files = filter_files;

            file_explorer_index     = 0;
            file_explorer_filtering = false;
            changed                 = true;

            dialog_scroll_reset(&file_explorer_scroll);
        } else {
            array_int_free(&filter_entries);
            string_free(&filter_path_query);
            release_workspace_file_list(filter_files);
        }
    }

    return changed;
}

bool poll_background_save_as_results(void) {
    if (!save_as_result_mutex) return false;

    bool has_directories                 = false;
    u64 directories_generation           = 0;
    Workspace_File_List *directory_list  = NULL;

    bool has_filter                         = false;
    u64 filter_generation                   = 0;
    Array_Int filter_entries                = { 0 };
    Workspace_File_List *filter_directories = NULL;

    platform_mutex_lock(save_as_result_mutex);

    if (save_as_has_published_directories) {
        has_directories                    = true;
        directories_generation             = save_as_published_directories_generation;
        directory_list                     = save_as_published_directories;
        save_as_published_directories      = NULL;
        save_as_has_published_directories  = false;
    }

    if (save_as_has_published_filter) {
        has_filter                           = true;
        filter_generation                    = save_as_published_filter_generation;
        filter_entries                       = save_as_published_filter_entries;
        filter_directories                   = save_as_published_filter_directories;
        save_as_published_filter_entries     = (Array_Int) { 0 };
        save_as_published_filter_directories = NULL;
        save_as_has_published_filter         = false;
    }

    platform_mutex_unlock(save_as_result_mutex);

    bool changed = false;

    if (has_directories) {
        if ((editor_mode == MODE_SAVE_AS || editor_mode == MODE_CONFIRM_OVERWRITE) && directories_generation == atomic_load(&active_save_as_index_generation)) {
            release_workspace_file_list(save_as_directories);

            save_as_directories = directory_list;
            save_as_indexing    = false;
            changed             = true;

            if (save_as_filter_query.count > 0) {
                rebuild_save_as_filtered_entries();
            }
        } else {
            release_workspace_file_list(directory_list);
        }
    }

    if (has_filter) {
        if ((editor_mode == MODE_SAVE_AS || editor_mode == MODE_CONFIRM_OVERWRITE) && filter_generation == atomic_load(&active_save_as_filter_generation) && save_as_filter_query.count > 0) {
            array_int_free(&save_as_filtered_entries);
            save_as_filtered_entries = filter_entries;

            release_workspace_file_list(save_as_displayed_directories);
            save_as_displayed_directories = filter_directories;

            save_as_selected_index = 0;
            save_as_filtering      = false;
            changed                = true;

            dialog_scroll_reset(&save_as_scroll);

            if (save_as_filtered_entries.count > 0) {
                save_as_sync_selected_directory(true);
            }
        } else {
            array_int_free(&filter_entries);
            release_workspace_file_list(filter_directories);
        }
    }

    return changed;
}

bool poll_background_folder_search_results(void) {
    if (!folder_search_result_mutex) return false;

    bool has_file_list             = false;
    u64 file_list_session_id       = 0;
    Workspace_File_List *file_list = NULL;

    bool has_matches                     = false;
    u64 matches_generation               = 0;
    bool matches_final                   = false;
    Array_Folder_Search_Match matches    = { 0 };
    Workspace_File_List *matches_files   = NULL;

    platform_mutex_lock(folder_search_result_mutex);

    if (folder_search_has_published_file_list) {
        has_file_list                         = true;
        file_list_session_id                  = folder_search_published_file_list_session_id;
        file_list                             = folder_search_published_file_list;
        folder_search_published_file_list     = NULL;
        folder_search_has_published_file_list = false;
    }

    if (folder_search_has_published_matches) {
        has_matches                               = true;
        matches_generation                        = folder_search_published_matches_generation;
        matches_final                             = folder_search_published_matches_final;
        matches                                   = folder_search_published_matches;
        matches_files                             = folder_search_published_matches_file_list;
        folder_search_published_matches           = (Array_Folder_Search_Match) { 0 };
        folder_search_published_matches_file_list = NULL;
        folder_search_has_published_matches       = false;
    }

    platform_mutex_unlock(folder_search_result_mutex);

    bool changed = false;

    if (has_file_list) {
        if (editor_mode == MODE_FIND_IN_FOLDER && file_list_session_id == atomic_load(&active_folder_search_session_id)) {
            release_workspace_file_list(folder_search_file_list);

            folder_search_file_list = file_list;
            folder_search_indexing  = false;
            changed                 = true;

            if (search_query.count > 0) {
                start_folder_search_scan_job();
            } else {
                folder_search_in_progress = false;
            }
        } else {
            release_workspace_file_list(file_list);
        }
    }

    if (has_matches) {
        if (editor_mode == MODE_FIND_IN_FOLDER && matches_generation == atomic_load(&active_folder_search_generation)) {
            bool is_new_generation = (folder_search_displayed_generation != matches_generation);

            if (!matches_final && matches.count == 0 && is_new_generation && folder_search_matches.count > 0) {
                free_folder_search_match_array(&matches);
                release_workspace_file_list(matches_files);
                folder_search_in_progress = true;
            } else {
                clear_folder_search_matches();
                array_folder_search_match_free(&folder_search_matches);
                release_workspace_file_list(folder_search_displayed_file_list);

                folder_search_matches              = matches;
                folder_search_displayed_file_list  = matches_files;
                folder_search_displayed_generation = matches_generation;
                folder_search_in_progress          = !matches_final;
                changed                            = true;

                search_match_count = folder_search_matches.count;

                if (folder_search_matches.count > 0) {
                    if (is_new_generation || folder_search_saved_position.restore_pending) {
                        apply_saved_search_list_position(&folder_search_saved_position, folder_search_matches.count, matches_final, &folder_search_selected_index, &folder_search_scroll);
                    } else if (folder_search_selected_index < 0 || folder_search_selected_index >= folder_search_matches.count) {
                        folder_search_selected_index = 0;
                    }

                    search_match_index = folder_search_selected_index + 1;
                    search_has_match   = true;
                } else {
                    if (matches_final) {
                        folder_search_saved_position.restore_pending = false;
                    }

                    folder_search_selected_index = -1;
                    search_match_index           = 0;
                    search_has_match             = false;

                    dialog_scroll_reset(&folder_search_scroll);
                }
            }
        } else {
            free_folder_search_match_array(&matches);
            release_workspace_file_list(matches_files);
        }
    }

    return changed;
}

void initialize_background_search_state(void) {
    initialize_background_buffer_search();

    if (file_explorer_result_mutex == NULL) {
        file_explorer_result_mutex = platform_mutex_create();
    }

    if (save_as_result_mutex == NULL) {
        save_as_result_mutex = platform_mutex_create();
    }

    if (folder_search_result_mutex == NULL) {
        folder_search_result_mutex = platform_mutex_create();
    }
}

void cancel_all_background_searches(void) {
    cancel_background_buffer_search();
    cancel_background_file_explorer();
    cancel_background_save_as();
    cancel_background_folder_search(true);
}

bool poll_background_search_results(void) {
    bool changed = false;

    if (poll_background_buffer_search_results()) changed = true;
    if (poll_background_file_explorer_results()) changed = true;
    if (poll_background_save_as_results()) changed = true;
    if (poll_background_folder_search_results()) changed = true;

    return changed;
}

void shutdown_background_search_state(void) {
    cancel_all_background_searches();

    clear_folder_search_state();
    array_folder_search_match_free(&folder_search_matches);

    array_int_free(&file_explorer_filtered_entries);
    string_free(&file_explorer_last_completed_path_query);
    free_recently_opened_file_paths();
    release_workspace_file_list(file_explorer_files);
    release_workspace_file_list(file_explorer_displayed_files);
    file_explorer_files           = NULL;
    file_explorer_displayed_files = NULL;

    cleanup_save_as_resources();
    array_int_free(&save_as_filtered_entries);
    array_file_tree_entry_free(&save_as_directory_tree);
    free_save_as_expanded_directories();
    string_free(&save_as_selected_directory_relative);
    string_free(&save_as_pending_overwrite_path);
    string_free(&save_as_input);
    string_free(&save_as_filter_query);
    string_free(&save_as_error);

    if (file_explorer_result_mutex != NULL) {
        platform_mutex_destroy(file_explorer_result_mutex);
        file_explorer_result_mutex = NULL;
    }

    if (save_as_result_mutex != NULL) {
        platform_mutex_destroy(save_as_result_mutex);
        save_as_result_mutex = NULL;
    }

    if (folder_search_result_mutex != NULL) {
        platform_mutex_destroy(folder_search_result_mutex);
        folder_search_result_mutex = NULL;
    }

    shutdown_background_buffer_search();
}

void free_workspace_module_resources(void) {
    for (int i = 0; i < file_tree_entries.count; i++) {
        string_free(&file_tree_entries.data[i].name);
        string_free(&file_tree_entries.data[i].relative_path);
        string_free(&file_tree_entries.data[i].full_path);
    }

    array_file_tree_entry_free(&file_tree_entries);

    for (int i = 0; i < expanded_directories.count; i++) {
        string_free(&expanded_directories.data[i]);
    }

    array_string_free(&expanded_directories);
    free_folder_dialog_entries();
    array_folder_dialog_entry_free(&folder_dialog_entries);
    free_folder_dialog_cached_subdirectories();
    array_string_free(&folder_dialog_cached_subdirectories);
    string_free(&folder_dialog_directory);
    string_free(&folder_dialog_display_directory);
    string_free(&folder_dialog_cached_directory);
    string_free(&folder_dialog_query);
    string_free(&folder_dialog_error);
    string_free(&pending_open_folder_path);
    string_free(&folder_search_saved_position.query);
    string_free(&file_explorer_query);
    string_free(&workspace_directory);
}
