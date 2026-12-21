#define GIT_MAXIMUM_HEAD_FILE_BYTES    (32 * 1024 * 1024)
#define GIT_COMMAND_TIMEOUT_MILLISECONDS 3000
#define GIT_MAXIMUM_DIFF_DISTANCE      1024

typedef struct git_refresh_job {
    Editor_Context *context;
    u64 buffer_id;
    u64 refresh_generation;
    u64 global_generation;
    String repository_root;
    String git_directory;
    String relative_path;
} Git_Refresh_Job;

typedef struct git_refresh_result {
    u64 buffer_id;
    u64 refresh_generation;
    u64 global_generation;
    String repository_root;
    String git_directory;
    String relative_path;
    String branch_name;
    String head_raw_content;
    Array_String head_lines;
    u64 *head_line_hashes;
    int head_line_hash_count;

    s64 head_file_modified_time_seconds;
    s64 head_file_modified_time_nanoseconds;
    s64 head_file_byte_size;
    s64 index_file_modified_time_seconds;
    s64 index_file_modified_time_nanoseconds;
    s64 index_file_byte_size;
    s64 head_log_modified_time_seconds;
    s64 head_log_modified_time_nanoseconds;
    s64 head_log_byte_size;

    Git_File_Status status;
    bool in_repository;
} Git_Refresh_Result;

ARRAY_OF(Git_Refresh_Result, git_refresh_result, Git_Refresh_Result)

struct git_state {
    Platform_Mutex *result_mutex;
    Array_Git_Refresh_Result pending_results;
    atomic_uint_fast64_t active_global_generation;
};

#define git_result_mutex              (active_editor_context->git_state->result_mutex)
#define pending_git_results           (active_editor_context->git_state->pending_results)
#define active_git_global_generation  (active_editor_context->git_state->active_global_generation)

u64 hash_git_line(String line) {
    u64 hash = 14695981039346656037ULL;

    for (int i = 0; i < line.count; i++) {
        hash ^= (u64)line.data[i];
        hash *= 1099511628211ULL;
    }

    return hash;
}

bool git_lines_equal(String left, u64 left_hash, String right, u64 right_hash) {
    if (left_hash != right_hash)   return false;
    if (left.count != right.count) return false;
    if (left.count == 0)           return true;

    return memcmp(left.data, right.data, (size_t)left.count) == 0;
}

void free_git_refresh_result(Git_Refresh_Result *result) {
    if (!result) return;

    string_free(&result->repository_root);
    string_free(&result->git_directory);
    string_free(&result->relative_path);
    string_free(&result->branch_name);
    array_string_free(&result->head_lines);
    string_free(&result->head_raw_content);
    free(result->head_line_hashes);

    *result = (Git_Refresh_Result) { 0 };
}

void free_buffer_git_state(Buffer *buffer) {
    if (!buffer) return;

    u64 preserved_generation = buffer->git.refresh_generation + 1;

    string_free(&buffer->git.repository_root);
    string_free(&buffer->git.git_directory);
    string_free(&buffer->git.relative_path);
    string_free(&buffer->git.branch_name);
    array_string_free(&buffer->git.head_lines);
    string_free(&buffer->git.head_raw_content);
    free(buffer->git.head_line_hashes);
    free(buffer->git.line_markers);
    free(buffer->git.buffer_line_hashes);
    free(buffer->git.diff_trace_pool);

    buffer->git                    = (Buffer_Git_State) { 0 };
    buffer->git.refresh_generation = preserved_generation;
}

String join_git_path_with_allocator(String base_path, const char *suffix, Allocator allocator) {
    String result = string_new_with_capacity_and_allocator(base_path.count + (int)strlen(suffix) + 2, allocator);

    if (base_path.count > 0) {
        string_append_bytes(&result, base_path.data, base_path.count);

        if (!platform_is_path_separator(base_path.data[base_path.count - 1])) {
            string_append_byte(&result, '/');
        }
    }

    string_append_cstring(&result, suffix);

    return result;
}

String resolve_file_path_for_git(String file_path, Allocator allocator) {
    if (file_path.count <= 0) return (String) { 0 };

    char *file_path_cstring              = to_cstring_with_allocator(file_path, temporary_allocator);
    Platform_File_Info file_information  = platform_get_file_info(file_path_cstring);

    if (file_information.exists) {
        String canonical = platform_resolve_canonical_path(file_path, allocator);

        if (canonical.count > 0) {
            return canonical;
        }
    }

    int last_separator = -1;

    for (int i = file_path.count - 1; i >= 0; i--) {
        if (platform_is_path_separator(file_path.data[i])) {
            last_separator = i;
            break;
        }
    }

    String parent_path = { 0 };
    String base_name   = { 0 };

    if (last_separator < 0) {
        parent_path = string_from_constant_cstring(".");
        base_name   = file_path;
    } else if (last_separator == 0) {
        parent_path = string_from_constant_cstring("/");
        base_name   = slice(file_path, 1, file_path.count - 1);
    } else {
        parent_path = slice(file_path, 0, last_separator);
        base_name   = slice(file_path, last_separator + 1, file_path.count - (last_separator + 1));
    }

    String canonical_parent = platform_resolve_canonical_path(parent_path, temporary_allocator);

    if (canonical_parent.count <= 0 || base_name.count <= 0) {
        return (String) { 0 };
    }

    String resolved = string_new_with_capacity_and_allocator(canonical_parent.count + base_name.count + 2, allocator);

    string_append_bytes(&resolved, canonical_parent.data, canonical_parent.count);

    if (!platform_is_path_separator(canonical_parent.data[canonical_parent.count - 1])) {
        string_append_byte(&resolved, '/');
    }

    string_append_bytes(&resolved, base_name.data, base_name.count);

    return resolved;
}

String resolve_git_directory_pointer_file(String directory_path, String dot_git_file_path, Allocator allocator) {
    Read_Entire_File_Result file_result = read_entire_file_with_allocator(dot_git_file_path, temporary_allocator);

    if (file_result.error || file_result.content.count <= 0) {
        return (String) { 0 };
    }

    int line_end = file_result.content.count;

    for (int i = 0; i < file_result.content.count; i++) {
        if (file_result.content.data[i] == '\n' || file_result.content.data[i] == '\r') {
            line_end = i;
            break;
        }
    }

    String first_line = slice(file_result.content, 0, line_end);
    const char *prefix = "gitdir:";
    int prefix_length  = (int)strlen(prefix);

    if (first_line.count < prefix_length || memcmp(first_line.data, prefix, (size_t)prefix_length) != 0) {
        return (String) { 0 };
    }

    int target_start = prefix_length;

    while (target_start < first_line.count && (first_line.data[target_start] == ' ' || first_line.data[target_start] == '\t')) {
        target_start += 1;
    }

    int target_end = first_line.count;

    while (target_end > target_start && (first_line.data[target_end - 1] == ' ' || first_line.data[target_end - 1] == '\t')) {
        target_end -= 1;
    }

    String raw_target = slice(first_line, target_start, target_end - target_start);

    if (raw_target.count <= 0) return (String) { 0 };

    String candidate = raw_target;

    if (!platform_is_absolute_path(raw_target)) {
        String combined = string_new_with_capacity_and_allocator(directory_path.count + raw_target.count + 2, temporary_allocator);

        string_append_bytes(&combined, directory_path.data, directory_path.count);

        if (!platform_is_path_separator(directory_path.data[directory_path.count - 1])) {
            string_append_byte(&combined, '/');
        }

        string_append_bytes(&combined, raw_target.data, raw_target.count);
        candidate = combined;
    }

    String canonical = platform_resolve_canonical_path(candidate, allocator);

    if (canonical.count > 0) {
        return canonical;
    }

    return string_clone_with_allocator(candidate, allocator);
}

bool find_git_repository_for_path(String file_path, Allocator allocator, String *output_repository_root, String *output_git_directory, String *output_relative_path) {
    if (output_repository_root) *output_repository_root = (String) { 0 };
    if (output_git_directory)   *output_git_directory   = (String) { 0 };
    if (output_relative_path)   *output_relative_path   = (String) { 0 };

    String resolved_file = resolve_file_path_for_git(file_path, temporary_allocator);

    if (resolved_file.count <= 0) return false;

    int scan_end = resolved_file.count;

    for (;;) {
        int separator_index = -1;

        for (int i = scan_end - 1; i >= 0; i--) {
            if (platform_is_path_separator(resolved_file.data[i])) {
                separator_index = i;
                break;
            }
        }

        if (separator_index < 0) break;

        int directory_length        = (separator_index == 0) ? 1 : separator_index;
        String candidate_directory  = slice(resolved_file, 0, directory_length);
        String dot_git_path         = join_git_path_with_allocator(candidate_directory, ".git", temporary_allocator);
        char *dot_git_cstring       = to_cstring_with_allocator(dot_git_path, temporary_allocator);
        Platform_File_Info dot_git_information = platform_get_file_info(dot_git_cstring);

        if (dot_git_information.exists && (dot_git_information.is_directory || dot_git_information.is_regular_file)) {
            String resolved_git_directory = dot_git_information.is_directory
                ? string_clone_with_allocator(dot_git_path, allocator)
                : resolve_git_directory_pointer_file(candidate_directory, dot_git_path, allocator);

            if (resolved_git_directory.count > 0) {
                int relative_start = (directory_length == 1 && platform_is_path_separator(candidate_directory.data[0])) ? 1 : (directory_length + 1);
                String relative    = (relative_start < resolved_file.count)
                    ? slice(resolved_file, relative_start, resolved_file.count - relative_start)
                    : (String) { 0 };

                if (output_repository_root) *output_repository_root = string_clone_with_allocator(candidate_directory, allocator);
                if (output_git_directory) {
                    *output_git_directory = resolved_git_directory;
                } else {
                    string_free(&resolved_git_directory);
                }
                if (output_relative_path)   *output_relative_path   = string_clone_with_allocator(relative, allocator);

                return true;
            }
        }

        if (separator_index == 0) break;

        scan_end = separator_index;
    }

    return false;
}

bool read_git_branch_name(String git_directory, Allocator allocator, String *output_branch_name) {
    if (output_branch_name) *output_branch_name = (String) { 0 };
    if (git_directory.count <= 0 || !output_branch_name) return false;

    String head_path               = join_git_path_with_allocator(git_directory, "HEAD", temporary_allocator);
    Read_Entire_File_Result result = read_entire_file_with_allocator(head_path, temporary_allocator);

    if (result.error || result.content.count <= 0) return false;

    int end = result.content.count;

    while (end > 0 && (result.content.data[end - 1] == '\n' || result.content.data[end - 1] == '\r' || result.content.data[end - 1] == ' ' || result.content.data[end - 1] == '\t')) {
        end -= 1;
    }

    String trimmed            = slice(result.content, 0, end);
    const char *heads_prefix  = "ref: refs/heads/";
    int heads_prefix_length   = (int)strlen(heads_prefix);

    if (trimmed.count > heads_prefix_length && memcmp(trimmed.data, heads_prefix, (size_t)heads_prefix_length) == 0) {
        *output_branch_name = string_clone_with_allocator(slice(trimmed, heads_prefix_length, trimmed.count - heads_prefix_length), allocator);
        return true;
    }

    const char *generic_ref_prefix = "ref: ";
    int generic_ref_prefix_length  = (int)strlen(generic_ref_prefix);

    if (trimmed.count > generic_ref_prefix_length && memcmp(trimmed.data, generic_ref_prefix, (size_t)generic_ref_prefix_length) == 0) {
        *output_branch_name = string_clone_with_allocator(slice(trimmed, generic_ref_prefix_length, trimmed.count - generic_ref_prefix_length), allocator);
        return true;
    }

    if (trimmed.count >= 7) {
        char detached_buffer[32];
        int detached_length = snprintf(detached_buffer, sizeof(detached_buffer), "detached at %.7s", (const char *)trimmed.data);

        if (detached_length > 0) {
            *output_branch_name = string_from_cstring_with_allocator(detached_buffer, allocator);
            return true;
        }
    }

    return false;
}

void capture_git_metadata_timestamps(String git_directory, s64 *head_seconds, s64 *head_nanoseconds, s64 *head_size, s64 *index_seconds, s64 *index_nanoseconds, s64 *index_size, s64 *head_log_seconds, s64 *head_log_nanoseconds, s64 *head_log_size) {
    if (head_seconds)      *head_seconds      = 0;
    if (head_nanoseconds)  *head_nanoseconds  = 0;
    if (head_size)         *head_size         = 0;
    if (index_seconds)     *index_seconds     = 0;
    if (index_nanoseconds) *index_nanoseconds = 0;
    if (index_size)        *index_size        = 0;
    if (head_log_seconds)  *head_log_seconds  = 0;
    if (head_log_nanoseconds) *head_log_nanoseconds = 0;
    if (head_log_size)     *head_log_size     = 0;

    if (git_directory.count <= 0) return;

    String head_path                     = join_git_path_with_allocator(git_directory, "HEAD", temporary_allocator);
    char *head_cstring                   = to_cstring_with_allocator(head_path, temporary_allocator);
    Platform_File_Info head_information  = platform_get_file_info(head_cstring);

    if (head_information.exists) {
        if (head_seconds)     *head_seconds     = head_information.modified_time_seconds;
        if (head_nanoseconds) *head_nanoseconds = head_information.modified_time_nanoseconds;
        if (head_size)        *head_size        = head_information.byte_size;
    }

    String index_path                    = join_git_path_with_allocator(git_directory, "index", temporary_allocator);
    char *index_cstring                  = to_cstring_with_allocator(index_path, temporary_allocator);
    Platform_File_Info index_information = platform_get_file_info(index_cstring);

    if (index_information.exists) {
        if (index_seconds)     *index_seconds     = index_information.modified_time_seconds;
        if (index_nanoseconds) *index_nanoseconds = index_information.modified_time_nanoseconds;
        if (index_size)        *index_size        = index_information.byte_size;
    }

    String head_log_path                    = join_git_path_with_allocator(git_directory, "logs/HEAD", temporary_allocator);
    char *head_log_cstring                  = to_cstring_with_allocator(head_log_path, temporary_allocator);
    Platform_File_Info head_log_information = platform_get_file_info(head_log_cstring);

    if (head_log_information.exists) {
        if (head_log_seconds)     *head_log_seconds     = head_log_information.modified_time_seconds;
        if (head_log_nanoseconds) *head_log_nanoseconds = head_log_information.modified_time_nanoseconds;
        if (head_log_size)        *head_log_size        = head_log_information.byte_size;
    }
}

bool git_file_info_differs(const Platform_File_Info *file_information, s64 previous_seconds, s64 previous_nanoseconds, s64 previous_size) {
    if (!file_information->exists) {
        return previous_seconds != 0 || previous_nanoseconds != 0 || previous_size != 0;
    }

    return file_information->modified_time_seconds != previous_seconds || file_information->modified_time_nanoseconds != previous_nanoseconds || file_information->byte_size != previous_size;
}

void initialize_background_git_state(void) {
    if (!git_result_mutex) {
        git_result_mutex = platform_mutex_create();
    }
}

void cancel_all_background_git_jobs(void) {
    atomic_fetch_add(&active_git_global_generation, 1);
}

void shutdown_background_git_state(void) {
    cancel_all_background_git_jobs();

    if (git_result_mutex) {
        platform_mutex_lock(git_result_mutex);

        for (int i = 0; i < pending_git_results.count; i++) {
            free_git_refresh_result(&pending_git_results.data[i]);
        }

        array_git_refresh_result_free(&pending_git_results);
        platform_mutex_unlock(git_result_mutex);
        platform_mutex_destroy(git_result_mutex);

        git_result_mutex = NULL;
    } else {
        for (int i = 0; i < pending_git_results.count; i++) {
            free_git_refresh_result(&pending_git_results.data[i]);
        }

        array_git_refresh_result_free(&pending_git_results);
    }
}

void free_git_refresh_job(Git_Refresh_Job *job) {
    if (!job) return;

    string_free(&job->repository_root);
    string_free(&job->git_directory);
    string_free(&job->relative_path);
    free(job);
}

void git_refresh_worker_procedure(void *user_data) {
    Git_Refresh_Job *job = (Git_Refresh_Job *)user_data;

    if (!job) return;

    Editor_Context *previous_context = active_editor_context;
    active_editor_context            = job->context;

    if (atomic_load(&active_git_global_generation) != job->global_generation) {
        free_git_refresh_job(job);
        active_editor_context = previous_context;
        return;
    }

    Git_Refresh_Result result = {
        .buffer_id          = job->buffer_id,
        .refresh_generation = job->refresh_generation,
        .global_generation  = job->global_generation,
        .repository_root    = string_clone(job->repository_root),
        .git_directory      = string_clone(job->git_directory),
        .relative_path      = string_clone(job->relative_path),
        .in_repository      = true,
    };

    read_git_branch_name(job->git_directory, default_allocator, &result.branch_name);

    char *repository_cstring  = to_cstring_with_allocator(job->repository_root, temporary_allocator);
    String show_specification = string_new_with_capacity_and_allocator(job->relative_path.count + 8, temporary_allocator);

    string_append_cstring(&show_specification, "HEAD:");
    string_append_bytes(&show_specification, job->relative_path.data, job->relative_path.count);

    char *show_specification_cstring = to_cstring_with_allocator(show_specification, temporary_allocator);
    char *show_arguments[]           = { "git", "-C", repository_cstring, "show", show_specification_cstring, NULL };
    String head_output               = { 0 };
    int exit_code                    = -1;

    if (platform_run_command_capture_stdout(NULL, show_arguments, GIT_MAXIMUM_HEAD_FILE_BYTES, GIT_COMMAND_TIMEOUT_MILLISECONDS, default_allocator, &head_output, &exit_code)) {
        if (exit_code == 0) {
            result.status           = GIT_FILE_STATUS_TRACKED;
            result.head_raw_content = head_output;
            result.head_lines       = build_borrowed_lines_from_content(result.head_raw_content, NULL);

            if (result.head_lines.count > 0) {
                result.head_line_hash_count = result.head_lines.count;
                result.head_line_hashes     = malloc((size_t)result.head_lines.count * sizeof(u64));

                if (result.head_line_hashes != NULL) {
                    for (int i = 0; i < result.head_lines.count; i++) {
                        result.head_line_hashes[i] = hash_git_line(result.head_lines.data[i]);
                    }
                } else {
                    result.head_line_hash_count = 0;
                }
            }
        } else {
            string_free(&head_output);

            char *relative_cstring        = to_cstring_with_allocator(job->relative_path, temporary_allocator);
            char *check_ignore_arguments[] = { "git", "-C", repository_cstring, "check-ignore", "-q", "--", relative_cstring, NULL };
            String ignore_output          = { 0 };
            int ignore_exit_code          = -1;

            if (platform_run_command_capture_stdout(NULL, check_ignore_arguments, 4096, GIT_COMMAND_TIMEOUT_MILLISECONDS, temporary_allocator, &ignore_output, &ignore_exit_code)) {
                if (ignore_exit_code == 0) {
                    result.status = GIT_FILE_STATUS_IGNORED;
                } else if (ignore_exit_code == 1) {
                    result.status = GIT_FILE_STATUS_UNTRACKED;
                } else {
                    result.status = GIT_FILE_STATUS_NONE;
                }
            } else {
                result.status = GIT_FILE_STATUS_NONE;
            }
        }
    } else {
        string_free(&head_output);
        result.status = GIT_FILE_STATUS_NONE;
    }

    capture_git_metadata_timestamps(
        job->git_directory,
        &result.head_file_modified_time_seconds,
        &result.head_file_modified_time_nanoseconds,
        &result.head_file_byte_size,
        &result.index_file_modified_time_seconds,
        &result.index_file_modified_time_nanoseconds,
        &result.index_file_byte_size,
        &result.head_log_modified_time_seconds,
        &result.head_log_modified_time_nanoseconds,
        &result.head_log_byte_size
    );

    free_git_refresh_job(job);

    if (atomic_load(&active_git_global_generation) != result.global_generation || !git_result_mutex) {
        free_git_refresh_result(&result);
        active_editor_context = previous_context;
        return;
    }

    platform_mutex_lock(git_result_mutex);
    array_git_refresh_result_add(&pending_git_results, result);
    platform_mutex_unlock(git_result_mutex);

    platform_wakeup_main_thread();

    active_editor_context = previous_context;
}

Buffer *find_buffer_by_id(u64 buffer_id) {
    for (int i = 0; i < buffers.count; i++) {
        if (buffers.data[i].id == buffer_id) {
            return &buffers.data[i];
        }
    }

    return NULL;
}

void ensure_buffer_git_marker_capacity(Buffer *buffer, int line_count) {
    if (line_count <= buffer->git.line_marker_capacity) return;

    int new_capacity = MAX(line_count, MAX(64, buffer->git.line_marker_capacity * 2));
    u8 *resized      = memory_resize(default_allocator, buffer->git.line_markers, (s64)buffer->git.line_marker_capacity, (s64)new_capacity);

    buffer->git.line_markers         = resized;
    buffer->git.line_marker_capacity = new_capacity;
}

void ensure_buffer_git_hash_capacity(Buffer *buffer, int line_count) {
    if (line_count <= buffer->git.buffer_line_hash_capacity) return;

    int new_capacity = MAX(line_count, MAX(64, buffer->git.buffer_line_hash_capacity * 2));
    u64 *resized     = memory_resize(default_allocator, buffer->git.buffer_line_hashes, (s64)buffer->git.buffer_line_hash_capacity * (s64)sizeof(u64), (s64)new_capacity * (s64)sizeof(u64));

    buffer->git.buffer_line_hashes        = resized;
    buffer->git.buffer_line_hash_capacity = new_capacity;
}

void ensure_buffer_git_trace_pool_capacity(Buffer *buffer, int required_entries) {
    if (required_entries <= buffer->git.diff_trace_pool_capacity) return;

    int new_capacity = MAX(required_entries, MAX(1024, buffer->git.diff_trace_pool_capacity * 2));
    int *resized     = memory_resize(default_allocator, buffer->git.diff_trace_pool, (s64)buffer->git.diff_trace_pool_capacity * (s64)sizeof(int), (s64)new_capacity * (s64)sizeof(int));

    buffer->git.diff_trace_pool          = resized;
    buffer->git.diff_trace_pool_capacity = new_capacity;
}

void mark_buffer_git_diff_dirty(Buffer *buffer) {
    if (!buffer) return;

    buffer->git.diff_dirty = true;
}

void record_git_hunk_markers(Buffer *buffer, int hunk_new_start, int delete_count, int insert_count) {
    int paired = MIN(delete_count, insert_count);

    for (int i = 0; i < paired; i++) {
        int line_index = hunk_new_start + i;

        if (line_index >= 0 && line_index < buffer->lines.count) {
            buffer->git.line_markers[line_index] |= GIT_LINE_FLAG_MODIFIED;
            buffer->git.modified_line_count      += 1;
        }
    }

    for (int i = paired; i < insert_count; i++) {
        int line_index = hunk_new_start + i;

        if (line_index >= 0 && line_index < buffer->lines.count) {
            buffer->git.line_markers[line_index] |= GIT_LINE_FLAG_ADDED;
            buffer->git.added_line_count         += 1;
        }
    }

    if (delete_count > paired) {
        buffer->git.deleted_line_count += (delete_count - paired);

        if (insert_count == 0) {
            if (hunk_new_start > 0 && hunk_new_start - 1 < buffer->lines.count) {
                buffer->git.line_markers[hunk_new_start - 1] |= GIT_LINE_FLAG_DELETED_BELOW;
            } else if (buffer->lines.count > 0) {
                buffer->git.line_markers[0] |= GIT_LINE_FLAG_DELETED_ABOVE;
            }
        }
    }
}

typedef enum {
    GIT_DIFF_OPERATION_EQUAL = 0,
    GIT_DIFF_OPERATION_DELETE,
    GIT_DIFF_OPERATION_INSERT,
} Git_Diff_Operation;

void ensure_buffer_git_diff_up_to_date(Buffer *buffer) {
    if (!buffer || !buffer->git.diff_dirty) return;

    buffer->git.diff_dirty          = false;
    buffer->git.added_line_count    = 0;
    buffer->git.modified_line_count = 0;
    buffer->git.deleted_line_count  = 0;

    int new_count = buffer->lines.count;

    ensure_buffer_git_marker_capacity(buffer, new_count);
    buffer->git.line_marker_count = new_count;

    if (new_count > 0) {
        memset(buffer->git.line_markers, 0, (size_t)new_count);
    }

    if (buffer->git.status == GIT_FILE_STATUS_UNTRACKED) {
        int mark_count = new_count;

        if (mark_count > 1 && buffer->lines.data[mark_count - 1].count == 0) {
            mark_count -= 1;
        } else if (mark_count == 1 && buffer->lines.data[0].count == 0) {
            mark_count = 0;
        }

        for (int i = 0; i < mark_count; i++) {
            buffer->git.line_markers[i] = GIT_LINE_FLAG_ADDED;
        }

        buffer->git.added_line_count = mark_count;

        return;
    }

    if (buffer->git.status != GIT_FILE_STATUS_TRACKED || new_count <= 0) {
        return;
    }

    int old_count         = buffer->git.head_lines.count;
    const u64 *old_hashes = buffer->git.head_line_hashes;

    ensure_buffer_git_hash_capacity(buffer, new_count);
    u64 *new_hashes = buffer->git.buffer_line_hashes;

    for (int i = 0; i < new_count; i++) {
        new_hashes[i] = hash_git_line(buffer->lines.data[i]);
    }

    int minimum_count = MIN(old_count, new_count);
    int common_prefix = 0;

    while (common_prefix < minimum_count) {
        u64 old_hash = old_hashes ? old_hashes[common_prefix] : hash_git_line(buffer->git.head_lines.data[common_prefix]);

        if (!git_lines_equal(buffer->git.head_lines.data[common_prefix], old_hash, buffer->lines.data[common_prefix], new_hashes[common_prefix])) {
            break;
        }

        common_prefix += 1;
    }

    int common_suffix = 0;

    while (common_prefix + common_suffix < minimum_count) {
        int old_index = old_count - 1 - common_suffix;
        int new_index = new_count - 1 - common_suffix;
        u64 old_hash  = old_hashes ? old_hashes[old_index] : hash_git_line(buffer->git.head_lines.data[old_index]);

        if (!git_lines_equal(buffer->git.head_lines.data[old_index], old_hash, buffer->lines.data[new_index], new_hashes[new_index])) {
            break;
        }

        common_suffix += 1;
    }

    int old_middle_count = old_count - common_prefix - common_suffix;
    int new_middle_count = new_count - common_prefix - common_suffix;

    if (old_middle_count <= 0 && new_middle_count <= 0) {
        return;
    }

    if (old_middle_count <= 0 || new_middle_count <= 0) {
        record_git_hunk_markers(buffer, common_prefix, MAX(0, old_middle_count), MAX(0, new_middle_count));
        return;
    }

    int maximum_distance   = MIN(old_middle_count + new_middle_count, GIT_MAXIMUM_DIFF_DISTANCE);
    int frontier_size      = 2 * maximum_distance + 1;
    int required_pool_size = (maximum_distance + 1) * (maximum_distance + 1);
    int *frontier          = memory_allocate_uninitialized(temporary_allocator, (s64)frontier_size * (s64)sizeof(int));

    ensure_buffer_git_trace_pool_capacity(buffer, required_pool_size);
    int *trace_pool = buffer->git.diff_trace_pool;

    for (int i = 0; i < frontier_size; i++) {
        frontier[i] = -1;
    }

    frontier[maximum_distance + 1] = 0;

    int found_distance = -1;

    for (int distance = 0; distance <= maximum_distance; distance++) {
        int *snapshot = trace_pool + (distance * distance);

        for (int diagonal = -distance; diagonal <= distance; diagonal++) {
            snapshot[diagonal + distance] = frontier[diagonal + maximum_distance];
        }

        for (int diagonal = -distance; diagonal <= distance; diagonal += 2) {
            int offset = diagonal + maximum_distance;
            int line_x = 0;

            if (diagonal == -distance || (diagonal != distance && frontier[offset - 1] < frontier[offset + 1])) {
                line_x = frontier[offset + 1];
            } else {
                line_x = frontier[offset - 1] + 1;
            }

            int line_y = line_x - diagonal;

            while (line_x < old_middle_count && line_y < new_middle_count) {
                int old_index = common_prefix + line_x;
                int new_index = common_prefix + line_y;
                u64 old_hash  = old_hashes ? old_hashes[old_index] : hash_git_line(buffer->git.head_lines.data[old_index]);

                if (!git_lines_equal(buffer->git.head_lines.data[old_index], old_hash, buffer->lines.data[new_index], new_hashes[new_index])) {
                    break;
                }

                line_x += 1;
                line_y += 1;
            }

            frontier[offset] = line_x;

            if (line_x >= old_middle_count && line_y >= new_middle_count) {
                found_distance = distance;
                break;
            }
        }

        if (found_distance >= 0) break;
    }

    if (found_distance >= 0) {
        int maximum_operations = old_middle_count + new_middle_count;
        u8 *reverse_operations = memory_allocate_uninitialized(temporary_allocator, (s64)maximum_operations);

        int operation_count = 0;
        int line_x          = old_middle_count;
        int line_y          = new_middle_count;

        for (int step = found_distance; step > 0; step--) {
            int *previous_frontier = trace_pool + (step * step);
            int diagonal           = line_x - line_y;
            bool moved_down        = (diagonal == -step || (diagonal != step && previous_frontier[(diagonal - 1) + step] < previous_frontier[(diagonal + 1) + step]));
            int previous_diagonal  = moved_down ? (diagonal + 1) : (diagonal - 1);
            int previous_x         = previous_frontier[previous_diagonal + step];
            int previous_y         = previous_x - previous_diagonal;

            while (line_x > previous_x && line_y > previous_y) {
                reverse_operations[operation_count++] = GIT_DIFF_OPERATION_EQUAL;
                line_x                               -= 1;
                line_y                               -= 1;
            }

            if (line_x > previous_x) {
                reverse_operations[operation_count++] = GIT_DIFF_OPERATION_DELETE;
                line_x                               -= 1;
            } else if (line_y > previous_y) {
                reverse_operations[operation_count++] = GIT_DIFF_OPERATION_INSERT;
                line_y                               -= 1;
            }
        }

        while (line_x > 0 && line_y > 0) {
            reverse_operations[operation_count++] = GIT_DIFF_OPERATION_EQUAL;
            line_x                               -= 1;
            line_y                               -= 1;
        }

        while (line_x > 0) {
            reverse_operations[operation_count++] = GIT_DIFF_OPERATION_DELETE;
            line_x                               -= 1;
        }

        while (line_y > 0) {
            reverse_operations[operation_count++] = GIT_DIFF_OPERATION_INSERT;
            line_y                               -= 1;
        }

        int current_new_row = common_prefix;
        int hunk_new_start  = common_prefix;
        int hunk_deletes    = 0;
        int hunk_inserts    = 0;

        for (int index = operation_count - 1; index >= 0; index--) {
            u8 operation = reverse_operations[index];

            if (operation == GIT_DIFF_OPERATION_EQUAL) {
                if (hunk_deletes > 0 || hunk_inserts > 0) {
                    record_git_hunk_markers(buffer, hunk_new_start, hunk_deletes, hunk_inserts);
                    hunk_deletes = 0;
                    hunk_inserts = 0;
                }

                current_new_row += 1;
                hunk_new_start   = current_new_row;
            } else if (operation == GIT_DIFF_OPERATION_DELETE) {
                if (hunk_deletes == 0 && hunk_inserts == 0) {
                    hunk_new_start = current_new_row;
                }

                hunk_deletes += 1;
            } else if (operation == GIT_DIFF_OPERATION_INSERT) {
                if (hunk_deletes == 0 && hunk_inserts == 0) {
                    hunk_new_start = current_new_row;
                }

                hunk_inserts    += 1;
                current_new_row += 1;
            }
        }

        if (hunk_deletes > 0 || hunk_inserts > 0) {
            record_git_hunk_markers(buffer, hunk_new_start, hunk_deletes, hunk_inserts);
        }
    } else {
        record_git_hunk_markers(buffer, common_prefix, old_middle_count, new_middle_count);
    }
}

void schedule_buffer_git_refresh(Buffer *buffer) {
    if (!buffer) return;
    if (!active_editor_context->enable_git) return;

    if (buffer->filename.count <= 0) {
        free_buffer_git_state(buffer);
        return;
    }

    if (!settings.git_indicators) {
        return;
    }

    String repository_root = { 0 };
    String git_directory   = { 0 };
    String relative_path   = { 0 };

    if (!find_git_repository_for_path(buffer->filename, default_allocator, &repository_root, &git_directory, &relative_path) || relative_path.count <= 0) {
        string_free(&repository_root);
        string_free(&git_directory);
        string_free(&relative_path);
        free_buffer_git_state(buffer);
        return;
    }

    String branch_name = { 0 };
    read_git_branch_name(git_directory, default_allocator, &branch_name);

    string_free(&buffer->git.repository_root);
    string_free(&buffer->git.git_directory);
    string_free(&buffer->git.relative_path);
    string_free(&buffer->git.branch_name);

    buffer->git.repository_root = repository_root;
    buffer->git.git_directory   = git_directory;
    buffer->git.relative_path   = relative_path;
    buffer->git.branch_name     = branch_name;
    buffer->git.in_repository   = true;
    buffer->git.refresh_generation += 1;

    capture_git_metadata_timestamps(
        buffer->git.git_directory,
        &buffer->git.head_file_modified_time_seconds,
        &buffer->git.head_file_modified_time_nanoseconds,
        &buffer->git.head_file_byte_size,
        &buffer->git.index_file_modified_time_seconds,
        &buffer->git.index_file_modified_time_nanoseconds,
        &buffer->git.index_file_byte_size,
        &buffer->git.head_log_modified_time_seconds,
        &buffer->git.head_log_modified_time_nanoseconds,
        &buffer->git.head_log_byte_size
    );

    if (!global_thread_pool.initialized) {
        buffer->git.loading = false;
        return;
    }

    Git_Refresh_Job *job = calloc(1, sizeof(Git_Refresh_Job));
    assert(job != NULL);

    job->context            = active_editor_context;
    job->buffer_id          = buffer->id;
    job->refresh_generation = buffer->git.refresh_generation;
    job->global_generation  = atomic_load(&active_git_global_generation);
    job->repository_root    = string_clone(buffer->git.repository_root);
    job->git_directory      = string_clone(buffer->git.git_directory);
    job->relative_path      = string_clone(buffer->git.relative_path);

    buffer->git.loading = true;

    thread_pool_submit(&global_thread_pool, git_refresh_worker_procedure, job);
}

bool poll_background_git_results(void) {
    if (!git_result_mutex) return false;

    Array_Git_Refresh_Result drained = array_git_refresh_result_new_with_allocator(temporary_allocator);

    platform_mutex_lock(git_result_mutex);

    for (int i = 0; i < pending_git_results.count; i++) {
        array_git_refresh_result_add(&drained, pending_git_results.data[i]);
    }

    pending_git_results.count = 0;
    platform_mutex_unlock(git_result_mutex);

    if (drained.count == 0) return false;

    u64 current_global_generation = atomic_load(&active_git_global_generation);
    bool applied_any              = false;

    for (int i = 0; i < drained.count; i++) {
        Git_Refresh_Result *result = &drained.data[i];

        if (result->global_generation != current_global_generation) {
            free_git_refresh_result(result);
            continue;
        }

        Buffer *buffer = find_buffer_by_id(result->buffer_id);

        if (!buffer || buffer->git.refresh_generation != result->refresh_generation) {
            free_git_refresh_result(result);
            continue;
        }

        string_free(&buffer->git.repository_root);
        string_free(&buffer->git.git_directory);
        string_free(&buffer->git.relative_path);
        string_free(&buffer->git.branch_name);
        array_string_free(&buffer->git.head_lines);
        string_free(&buffer->git.head_raw_content);
        free(buffer->git.head_line_hashes);

        buffer->git.repository_root                     = result->repository_root;
        buffer->git.git_directory                       = result->git_directory;
        buffer->git.relative_path                       = result->relative_path;
        buffer->git.branch_name                         = result->branch_name;
        buffer->git.head_raw_content                    = result->head_raw_content;
        buffer->git.head_lines                          = result->head_lines;
        buffer->git.head_line_hashes                    = result->head_line_hashes;
        buffer->git.head_line_hash_count                = result->head_line_hash_count;
        buffer->git.head_file_modified_time_seconds     = result->head_file_modified_time_seconds;
        buffer->git.head_file_modified_time_nanoseconds = result->head_file_modified_time_nanoseconds;
        buffer->git.head_file_byte_size                 = result->head_file_byte_size;
        buffer->git.index_file_modified_time_seconds    = result->index_file_modified_time_seconds;
        buffer->git.index_file_modified_time_nanoseconds = result->index_file_modified_time_nanoseconds;
        buffer->git.index_file_byte_size                = result->index_file_byte_size;
        buffer->git.head_log_modified_time_seconds      = result->head_log_modified_time_seconds;
        buffer->git.head_log_modified_time_nanoseconds  = result->head_log_modified_time_nanoseconds;
        buffer->git.head_log_byte_size                  = result->head_log_byte_size;
        buffer->git.status                              = result->status;
        buffer->git.in_repository                       = result->in_repository;
        buffer->git.loading                             = false;
        buffer->git.diff_dirty                          = true;

        ensure_buffer_git_diff_up_to_date(buffer);

        *result     = (Git_Refresh_Result) { 0 };
        applied_any = true;
    }

    if (applied_any) {
        sync_open_buffer_file_watches();
    }

    return applied_any;
}

void append_git_watch_paths(Array_String *watched_paths) {
    if (!watched_paths || !settings.git_indicators) return;

    Array_String seen_git_directories = array_string_new_with_allocator(temporary_allocator);

    for (int i = 0; i < buffers.count; i++) {
        Buffer *buffer = &buffers.data[i];

        if (!buffer->git.in_repository || buffer->git.git_directory.count <= 0) continue;

        bool already_seen = false;

        for (int seen_index = 0; seen_index < seen_git_directories.count; seen_index++) {
            if (strings_equal(seen_git_directories.data[seen_index], buffer->git.git_directory)) {
                already_seen = true;
                break;
            }
        }

        if (already_seen) continue;

        array_string_add(&seen_git_directories, buffer->git.git_directory);

        String head_path  = join_git_path_with_allocator(buffer->git.git_directory, "HEAD", temporary_allocator);
        String index_path = join_git_path_with_allocator(buffer->git.git_directory, "index", temporary_allocator);

        array_string_add(watched_paths, head_path);
        array_string_add(watched_paths, index_path);

        String head_log_path = join_git_path_with_allocator(buffer->git.git_directory, "logs/HEAD", temporary_allocator);
        char *head_log_cstring = to_cstring_with_allocator(head_log_path, temporary_allocator);

        if (platform_get_file_info(head_log_cstring).exists) {
            array_string_add(watched_paths, head_log_path);
        }
    }
}

bool refresh_git_for_external_changes(void) {
    if (!settings.git_indicators) return false;

    typedef struct checked_git_repository {
        String git_directory;
        Platform_File_Info head_information;
        Platform_File_Info index_information;
        Platform_File_Info head_log_information;
    } Checked_Git_Repository;

    Checked_Git_Repository *checked_repositories = NULL;
    int checked_count                            = 0;

    if (buffers.count > 0) {
        checked_repositories = memory_allocate_uninitialized(temporary_allocator, (s64)buffers.count * (s64)sizeof(Checked_Git_Repository));
    }

    bool refreshed = false;

    for (int i = 0; i < buffers.count; i++) {
        Buffer *buffer = &buffers.data[i];

        if (!buffer->git.in_repository || buffer->git.git_directory.count <= 0) continue;

        Checked_Git_Repository *repository = NULL;

        for (int repository_index = 0; repository_index < checked_count; repository_index++) {
            if (strings_equal(checked_repositories[repository_index].git_directory, buffer->git.git_directory)) {
                repository = &checked_repositories[repository_index];
                break;
            }
        }

        if (!repository) {
            String head_path     = join_git_path_with_allocator(buffer->git.git_directory, "HEAD", temporary_allocator);
            String index_path    = join_git_path_with_allocator(buffer->git.git_directory, "index", temporary_allocator);
            String head_log_path = join_git_path_with_allocator(buffer->git.git_directory, "logs/HEAD", temporary_allocator);

            repository = &checked_repositories[checked_count++];
            *repository = (Checked_Git_Repository) {
                .git_directory        = buffer->git.git_directory,
                .head_information     = platform_get_file_info(to_cstring_with_allocator(head_path, temporary_allocator)),
                .index_information    = platform_get_file_info(to_cstring_with_allocator(index_path, temporary_allocator)),
                .head_log_information = platform_get_file_info(to_cstring_with_allocator(head_log_path, temporary_allocator)),
            };
        }

        bool head_changed =
            git_file_info_differs(&repository->head_information, buffer->git.head_file_modified_time_seconds, buffer->git.head_file_modified_time_nanoseconds, buffer->git.head_file_byte_size) ||
            git_file_info_differs(&repository->head_log_information, buffer->git.head_log_modified_time_seconds, buffer->git.head_log_modified_time_nanoseconds, buffer->git.head_log_byte_size);

        bool index_changed =
            git_file_info_differs(&repository->index_information, buffer->git.index_file_modified_time_seconds, buffer->git.index_file_modified_time_nanoseconds, buffer->git.index_file_byte_size);

        if (head_changed) {
            schedule_buffer_git_refresh(buffer);
            refreshed = true;
        } else if (index_changed) {
            buffer->git.index_file_modified_time_seconds     = repository->index_information.exists ? repository->index_information.modified_time_seconds : 0;
            buffer->git.index_file_modified_time_nanoseconds = repository->index_information.exists ? repository->index_information.modified_time_nanoseconds : 0;
            buffer->git.index_file_byte_size                 = repository->index_information.exists ? repository->index_information.byte_size : 0;

            if (buffer->git.status != GIT_FILE_STATUS_TRACKED) {
                schedule_buffer_git_refresh(buffer);
                refreshed = true;
            }
        }
    }

    return refreshed;
}

void handle_git_indicators_setting_changed(void) {
    if (settings.git_indicators) {
        for (int i = 0; i < buffers.count; i++) {
            schedule_buffer_git_refresh(&buffers.data[i]);
        }
    }

    sync_open_buffer_file_watches();
}

bool format_buffer_git_info(Buffer *buffer, char *output, int output_capacity) {
    if (!buffer || buffer->filename.count <= 0 || !output || output_capacity <= 0) {
        return false;
    }

    if (!buffer->git.in_repository) {
        String repository_root = { 0 };
        String git_directory   = { 0 };
        String relative_path   = { 0 };

        if (!find_git_repository_for_path(buffer->filename, default_allocator, &repository_root, &git_directory, &relative_path)) {
            string_free(&repository_root);
            string_free(&git_directory);
            string_free(&relative_path);
            return false;
        }

        buffer->git.repository_root = repository_root;
        buffer->git.git_directory   = git_directory;
        buffer->git.relative_path   = relative_path;
        buffer->git.in_repository   = true;
    }

    ensure_buffer_git_diff_up_to_date(buffer);

    const char *branch_label = (buffer->git.branch_name.count > 0)
        ? to_cstring_with_allocator(buffer->git.branch_name, temporary_allocator)
        : "unknown";

    if (buffer->git.status == GIT_FILE_STATUS_UNTRACKED) {
        snprintf(output, (size_t)output_capacity, "%s (untracked)", branch_label);
        return true;
    }

    if (buffer->git.status == GIT_FILE_STATUS_IGNORED) {
        snprintf(output, (size_t)output_capacity, "%s (ignored)", branch_label);
        return true;
    }

    if (buffer->git.status != GIT_FILE_STATUS_TRACKED) {
        snprintf(output, (size_t)output_capacity, "%s", branch_label);
        return true;
    }

    int added    = buffer->git.added_line_count;
    int modified = buffer->git.modified_line_count;
    int deleted  = buffer->git.deleted_line_count;

    if (added == 0 && modified == 0 && deleted == 0) {
        snprintf(output, (size_t)output_capacity, "%s (clean)", branch_label);
        return true;
    }

    char details[96] = { 0 };
    int offset       = 0;

    if (added > 0) {
        offset += snprintf(details + offset, sizeof(details) - (size_t)offset, "%s+%d", (offset > 0) ? " " : "", added);
    }

    if (modified > 0 && offset < (int)sizeof(details)) {
        offset += snprintf(details + offset, sizeof(details) - (size_t)offset, "%s~%d", (offset > 0) ? " " : "", modified);
    }

    if (deleted > 0 && offset < (int)sizeof(details)) {
        snprintf(details + offset, sizeof(details) - (size_t)offset, "%s-%d", (offset > 0) ? " " : "", deleted);
    }

    snprintf(output, (size_t)output_capacity, "%s (%s)", branch_label, details);

    return true;
}

typedef struct git_hunk_range {
    int start_row;
    int end_row;
} Git_Hunk_Range;

void jump_to_git_change(int direction) {
    if (buffers.count == 0 || !settings.git_indicators) return;

    Buffer *buffer                = get_current_buffer();
    View_Buffer_State *view_state = get_current_view_state();

    ensure_buffer_git_diff_up_to_date(buffer);

    if (buffer->git.line_marker_count <= 0 || !buffer->git.line_markers) return;

    int line_count = MIN(buffer->lines.count, buffer->git.line_marker_count);

    if (line_count <= 0) return;

    Git_Hunk_Range *hunks = memory_allocate_uninitialized(temporary_allocator, (s64)line_count * (s64)sizeof(Git_Hunk_Range));
    int hunk_count        = 0;
    int row               = 0;

    while (row < line_count) {
        if (buffer->git.line_markers[row] == GIT_LINE_FLAG_NONE) {
            row += 1;
            continue;
        }

        int start_row = row;

        while (row + 1 < line_count && buffer->git.line_markers[row + 1] != GIT_LINE_FLAG_NONE) {
            row += 1;
        }

        hunks[hunk_count++] = (Git_Hunk_Range) {
            .start_row = start_row,
            .end_row   = row,
        };

        row += 1;
    }

    if (hunk_count == 0) return;

    int cursor_row = MIN(MAX(0, view_state->cursor_y), line_count - 1);
    int target_row = hunks[0].start_row;

    if (direction >= 0) {
        bool found = false;

        for (int i = 0; i < hunk_count; i++) {
            if (hunks[i].start_row > cursor_row) {
                target_row = hunks[i].start_row;
                found      = true;
                break;
            }
        }

        if (!found) {
            target_row = hunks[0].start_row;
        }
    } else {
        bool found = false;

        for (int i = hunk_count - 1; i >= 0; i--) {
            if (hunks[i].end_row < cursor_row) {
                target_row = hunks[i].start_row;
                found      = true;
                break;
            }
        }

        if (!found) {
            target_row = hunks[hunk_count - 1].start_row;
        }
    }

    clear_extra_cursors(view_state);
    reset_cursor_preferred_columns(view_state);

    view_state->has_selection = false;
    view_state->cursor_y      = MIN(MAX(0, target_row), MAX(0, buffer->lines.count - 1));
    view_state->cursor_x      = 0;

    center_cursor_in_viewport(buffer, view_state);
}

void jump_to_next_git_change(void) {
    jump_to_git_change(1);
}

void jump_to_previous_git_change(void) {
    jump_to_git_change(-1);
}
