typedef enum {
    PLATFORM_READ_BYTE,
    PLATFORM_READ_TIMEOUT,
    PLATFORM_READ_EOF_OR_ERROR,
} Platform_Read_Result;

typedef struct platform_file_info {
    bool exists;
    bool is_directory;
    bool is_regular_file;
    s64 byte_size;
    s64 modified_time_seconds;
    s64 modified_time_nanoseconds;
    u64 device_id;
    u64 inode_number;
} Platform_File_Info;

typedef struct platform_directory_entry {
    String name;
    bool is_directory;
    bool is_regular_file;
    bool is_symbolic_link;
} Platform_Directory_Entry;

typedef struct platform_atomic_file_writer {
    int file_descriptor;
    char *temporary_path;
    char *destination_path;
    bool active;
} Platform_Atomic_File_Writer;

typedef struct platform_thread Platform_Thread;
typedef struct platform_mutex Platform_Mutex;
typedef struct platform_condition_variable Platform_Condition_Variable;
typedef void (*Platform_Thread_Procedure)(void *user_data);

ARRAY_OF(Platform_Directory_Entry, platform_directory_entry, Platform_Directory_Entry)

typedef enum {
    PLATFORM_FILE_READ_OK,
    PLATFORM_FILE_READ_NOT_FOUND,
    PLATFORM_FILE_READ_PERMISSION_DENIED,
    PLATFORM_FILE_READ_IS_DIRECTORY,
    PLATFORM_FILE_READ_NOT_REGULAR_FILE,
    PLATFORM_FILE_READ_TOO_LARGE,
    PLATFORM_FILE_READ_BINARY,
    PLATFORM_FILE_READ_ERROR,
} Platform_File_Read_Status;

#define BINARY_FILE_PROBE_BYTES 8192

bool bytes_look_binary(const u8 *bytes, int byte_count) {
    if (!bytes || byte_count <= 0) return false;

    int probe_length = MIN(byte_count, BINARY_FILE_PROBE_BYTES);

    if (memchr(bytes, '\0', (size_t)probe_length) != NULL) {
        return true;
    }

    int control_byte_count = 0;

    for (int i = 0; i < probe_length; i++) {
        u8 byte = bytes[i];

        if ((byte < 0x20 && byte != '\t' && byte != '\n' && byte != '\r' && byte != '\f' && byte != '\v' && byte != 0x1B) || byte == 0x7F) {
            control_byte_count += 1;
        }
    }

    if (probe_length >= 16 && control_byte_count * 10 > probe_length) {
        return true;
    }

    return false;
}

void platform_terminal_enable_raw_mode(void);
void platform_terminal_disable_raw_mode(void);
bool platform_terminal_get_window_size(int *output_width, int *output_height);
bool platform_terminal_consume_window_resize(void);
void platform_terminal_write(const void *bytes, int byte_count);
bool platform_terminal_has_buffered_input(void);
bool platform_terminal_has_pending_input(void);
Platform_Read_Result platform_terminal_read_byte(u8 *output_byte, int timeout_milliseconds);

u64 platform_get_time_milliseconds(void);
bool platform_format_local_timestamp(s64 epoch_seconds, char *output, int output_capacity);
u64 platform_get_process_id(void);
int platform_get_processor_count(void);

Platform_Thread *platform_thread_create(Platform_Thread_Procedure procedure, void *user_data);
void platform_thread_join(Platform_Thread *thread);

Platform_Mutex *platform_mutex_create(void);
void platform_mutex_destroy(Platform_Mutex *mutex);
void platform_mutex_lock(Platform_Mutex *mutex);
void platform_mutex_unlock(Platform_Mutex *mutex);

Platform_Condition_Variable *platform_condition_variable_create(void);
void platform_condition_variable_destroy(Platform_Condition_Variable *condition_variable);
void platform_condition_variable_wait(Platform_Condition_Variable *condition_variable, Platform_Mutex *mutex);
void platform_condition_variable_signal(Platform_Condition_Variable *condition_variable);
void platform_condition_variable_broadcast(Platform_Condition_Variable *condition_variable);

void platform_wakeup_initialize(void);
void platform_wakeup_shutdown(void);
void platform_wakeup_main_thread(void);
bool platform_consume_main_thread_wakeup(void);
int platform_wakeup_get_poll_descriptor(void);
bool platform_wait_for_wakeup_or_timeout(int timeout_milliseconds);

bool platform_is_path_separator(u8 byte);
bool platform_is_absolute_path(String path);
char *platform_get_config_directory(Allocator allocator);
char *platform_get_cache_directory(Allocator allocator);
String platform_get_home_directory(Allocator allocator);
String platform_get_current_working_directory(Allocator allocator);
bool platform_set_current_working_directory(const char *path);
String platform_resolve_canonical_path(String path, Allocator allocator);

FILE *platform_open_file(const char *path, const char *mode);
Platform_File_Read_Status platform_read_file_into_buffer(const char *path, s64 maximum_bytes, u8 **buffer, int *buffer_capacity, int *output_byte_count);
Platform_File_Read_Status platform_read_text_file(const char *path, Allocator allocator, bool reject_binary, String *output_content, int *output_error_number);
bool platform_read_entire_file(const char *path, Allocator allocator, String *output_content);
Platform_File_Info platform_get_file_info(const char *path);
bool platform_list_directory(const char *directory_path, Allocator allocator, Array_Platform_Directory_Entry *output_entries);
bool platform_create_directory(const char *path);
bool platform_delete_file(const char *path);
bool platform_replace_file(const char *source_path, const char *destination_path);
bool platform_copy_file_permissions(const char *source_path, const char *destination_path);
bool platform_is_symbolic_link(const char *path);
bool platform_atomic_file_writer_begin(Platform_Atomic_File_Writer *writer, const char *destination_path, bool preserve_existing_permissions, int *output_error_number);
bool platform_atomic_file_writer_write(Platform_Atomic_File_Writer *writer, const void *bytes, s64 byte_count, int *output_error_number);
bool platform_atomic_file_writer_commit(Platform_Atomic_File_Writer *writer, int *output_error_number);
void platform_atomic_file_writer_abort(Platform_Atomic_File_Writer *writer);
bool platform_write_file_atomically(const char *destination_path, const u8 *bytes, s64 byte_count, bool preserve_existing_permissions, int *output_error_number);

void platform_file_watcher_initialize(void);
void platform_file_watcher_shutdown(void);
void platform_file_watcher_sync_paths(const String *paths, int path_count);
bool platform_file_watcher_has_pending_events(void);
bool platform_file_watcher_consume_events(void);
bool platform_file_watcher_is_watching(void);
int platform_file_watcher_get_poll_descriptor(void);

bool platform_is_remote_terminal_session(void);
bool platform_clipboard_set_text(String text);
bool platform_clipboard_get_text(Allocator allocator, String *output_text);
bool platform_run_command_capture_stdout(const char *working_directory, char *const arguments[], s64 maximum_bytes, int timeout_milliseconds, Allocator allocator, String *output_stdout, int *output_exit_code);

#if !defined(EDITOR_HEADLESS_LIBRARY)
typedef struct platform_detach_handle {
    int status_write_file_descriptor;
    bool active;
} Platform_Detach_Handle;

typedef enum {
    PLATFORM_DETACH_CHILD,
    PLATFORM_DETACH_PARENT_OK,
    PLATFORM_DETACH_PARENT_ERROR,
    PLATFORM_DETACH_FAILED,
} Platform_Detach_Begin_Result;

Platform_Detach_Begin_Result platform_detach_begin(Platform_Detach_Handle *output_handle);
void platform_detach_complete(Platform_Detach_Handle *handle);
void platform_detach_fail(Platform_Detach_Handle *handle, const char *error_message);
#endif

#if defined(__linux__) || defined(__APPLE__) || defined(__OpenBSD__)
#include "posix.c"
#elif defined(_WIN32)
#error "Windows platform is not implemented yet"
#else
#error "Unsupported platform"
#endif

#if !defined(EDITOR_HEADLESS_LIBRARY)
void enter_alternate_screen(void) {
    const char sequence[] = "\x1b[?1049h\x1b[>4;1m\x1b[>5u\x1b[?1000h\x1b[?1002h\x1b[?1006h\x1b[?2004h";
    platform_terminal_write(sequence, (int)(sizeof(sequence) - 1));
}

void leave_alternate_screen(void) {
    const char sequence[] = "\x1b[0m\x1b[?2004l\x1b[?1006l\x1b[?1002l\x1b[?1000l\x1b[<u\x1b[>4;0m\x1b[?1049l\x1b[?25h";
    platform_terminal_write(sequence, (int)(sizeof(sequence) - 1));
}

#define PLATFORM_TERMINAL_CLIPBOARD_MAXIMUM_BYTES (100 * 1024)

String encode_base64_with_allocator(String input, Allocator allocator) {
    if (input.count <= 0) {
        return string_new_with_allocator(allocator);
    }

    static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    int encoded_length = ((input.count + 2) / 3) * 4;
    String encoded     = string_new_uninitialized_with_capacity_and_allocator(encoded_length, allocator);

    for (int i = 0; i < input.count; i += 3) {
        int remaining  = input.count - i;
        u32 first_byte = input.data[i];
        u32 second_byte = (remaining > 1) ? input.data[i + 1] : 0;
        u32 third_byte  = (remaining > 2) ? input.data[i + 2] : 0;
        u32 combined_bits = (first_byte << 16) | (second_byte << 8) | third_byte;

        string_append_byte(&encoded, (u8)alphabet[(combined_bits >> 18) & 0x3F]);
        string_append_byte(&encoded, (u8)alphabet[(combined_bits >> 12) & 0x3F]);
        string_append_byte(&encoded, (remaining > 1) ? (u8)alphabet[(combined_bits >> 6) & 0x3F] : '=');
        string_append_byte(&encoded, (remaining > 2) ? (u8)alphabet[combined_bits & 0x3F] : '=');
    }

    return encoded;
}

void platform_terminal_set_clipboard(String text) {
    if (text.count < 0 || text.count > PLATFORM_TERMINAL_CLIPBOARD_MAXIMUM_BYTES) {
        return;
    }

    const char prefix[] = "\x1b]52;c;";
    const char suffix[] = "\x1b\\";

    String encoded  = encode_base64_with_allocator(text, temporary_allocator);
    int total_bytes = (int)(sizeof(prefix) - 1) + encoded.count + (int)(sizeof(suffix) - 1);
    String sequence = string_new_uninitialized_with_capacity_and_allocator(total_bytes, temporary_allocator);

    string_append_bytes(&sequence, prefix, (int)(sizeof(prefix) - 1));
    string_append(&sequence, encoded);
    string_append_bytes(&sequence, suffix, (int)(sizeof(suffix) - 1));

    platform_terminal_write(sequence.data, sequence.count);
}

void update_window_size(void) {
    int width  = window_width;
    int height = window_height;

    if (platform_terminal_get_window_size(&width, &height)) {
        window_width  = width;
        window_height = height;
    }
}

void enable_raw_mode(void) {
    platform_terminal_enable_raw_mode();
    enter_alternate_screen();
    update_window_size();
}

void disable_raw_mode(void) {
    leave_alternate_screen();
    platform_terminal_disable_raw_mode();
}

bool consume_window_resize(void) {
    if (!platform_terminal_consume_window_resize()) return false;

    update_window_size();

    return true;
}
#endif
