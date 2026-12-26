#include <dirent.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <spawn.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

extern char **environ;

struct platform_thread {
    pthread_t handle;
    Platform_Thread_Procedure procedure;
    void *user_data;
};

struct platform_mutex {
    pthread_mutex_t handle;
};

struct platform_condition_variable {
    pthread_cond_t handle;
};

#if !defined(EDITOR_HEADLESS_LIBRARY)
struct termios posix_original_terminal_attributes;

bool posix_raw_mode_enabled = false;

volatile sig_atomic_t posix_window_resized = 0;

int posix_resize_pipe_file_descriptors[2] = { -1, -1 };

u8 posix_input_buffer[4096];

int posix_input_buffer_offset = 0;
int posix_input_buffer_count  = 0;
#endif

#define posix_wakeup_pipe_file_descriptors (active_editor_context->wakeup_pipe_file_descriptors)
#define posix_wakeup_pending               (active_editor_context->wakeup_pending)

int  posix_file_watcher_get_poll_descriptor(void);
void posix_file_watcher_mark_event_ready(void);

#if defined(__APPLE__) && defined(EDITOR_ENABLE_RAYLIB)
static u64 posix_last_cocoa_pump_milliseconds = 0;
bool raylib_macos_cocoa_is_active_in_process(void);
bool raylib_macos_has_open_window(void);
void raylib_macos_pump_events(void);
#endif

static atomic_uint_fast64_t posix_atomic_temp_file_counter = 0;

bool posix_strings_equal(String left, String right) {
    if (left.count != right.count) return false;
    if (left.count == 0)           return true;

    return memcmp(left.data, right.data, (size_t)left.count) == 0;
}

bool posix_create_cloexec_pipe(int pipe_file_descriptors[2]) {
#if defined(__linux__) || defined(__OpenBSD__)
    if (pipe2(pipe_file_descriptors, O_CLOEXEC) != 0) {
        pipe_file_descriptors[0] = -1;
        pipe_file_descriptors[1] = -1;
        return false;
    }

    return true;
#else
    if (pipe(pipe_file_descriptors) != 0) {
        pipe_file_descriptors[0] = -1;
        pipe_file_descriptors[1] = -1;
        return false;
    }

    for (int i = 0; i < 2; i++) {
        int descriptor_flags = fcntl(pipe_file_descriptors[i], F_GETFD, 0);

        if (descriptor_flags >= 0) {
            fcntl(pipe_file_descriptors[i], F_SETFD, descriptor_flags | FD_CLOEXEC);
        }
    }

    return true;
#endif
}

void posix_configure_pipe_descriptors(int pipe_file_descriptors[2]) {
    if (!posix_create_cloexec_pipe(pipe_file_descriptors)) {
        return;
    }

    for (int i = 0; i < 2; i++) {
        int file_descriptor = pipe_file_descriptors[i];
        int status_flags    = fcntl(file_descriptor, F_GETFL, 0);

        if (status_flags >= 0) {
            fcntl(file_descriptor, F_SETFL, status_flags | O_NONBLOCK);
        }
    }
}

void posix_close_pipe_descriptors(int pipe_file_descriptors[2]) {
    for (int i = 0; i < 2; i++) {
        if (pipe_file_descriptors[i] >= 0) {
            close(pipe_file_descriptors[i]);
            pipe_file_descriptors[i] = -1;
        }
    }
}

#if !defined(EDITOR_HEADLESS_LIBRARY)
void posix_handle_window_resize(int signal_number) {
    UNUSED(signal_number);

    int saved_errno = errno;

    posix_window_resized = 1;

    if (posix_resize_pipe_file_descriptors[1] >= 0) {
        u8 marker       = 1;
        ssize_t written = write(posix_resize_pipe_file_descriptors[1], &marker, 1);

        UNUSED(written);
    }

    errno = saved_errno;
}

void posix_install_window_resize_handler(void) {
    posix_configure_pipe_descriptors(posix_resize_pipe_file_descriptors);

    struct sigaction action = { 0 };

    action.sa_handler = posix_handle_window_resize;

    sigemptyset(&action.sa_mask);

    action.sa_flags = 0;

    sigaction(SIGWINCH, &action, NULL);
}

void posix_uninstall_window_resize_handler(void) {
    struct sigaction action = { 0 };

    action.sa_handler = SIG_DFL;

    sigemptyset(&action.sa_mask);
    sigaction(SIGWINCH, &action, NULL);

    posix_close_pipe_descriptors(posix_resize_pipe_file_descriptors);

    posix_window_resized = 0;
}
#endif

void posix_install_wakeup_pipe(void) {
    if (posix_wakeup_pipe_file_descriptors[0] >= 0) return;

    posix_configure_pipe_descriptors(posix_wakeup_pipe_file_descriptors);

    if (atomic_load(&posix_wakeup_pending) && posix_wakeup_pipe_file_descriptors[1] >= 0) {
        u8 marker       = 1;
        ssize_t written = write(posix_wakeup_pipe_file_descriptors[1], &marker, 1);

        UNUSED(written);
    }
}

void posix_uninstall_wakeup_pipe(void) {
    posix_close_pipe_descriptors(posix_wakeup_pipe_file_descriptors);
}

static bool posix_broken_pipe_signal_ignored = false;

void posix_ignore_broken_pipe_signal(void) {
    if (posix_broken_pipe_signal_ignored) return;

    struct sigaction action = { 0 };

    action.sa_handler = SIG_IGN;

    sigemptyset(&action.sa_mask);

    action.sa_flags = 0;

    sigaction(SIGPIPE, &action, NULL);

    posix_broken_pipe_signal_ignored = true;
}

#if !defined(EDITOR_HEADLESS_LIBRARY)
void platform_terminal_enable_raw_mode(void) {
    posix_ignore_broken_pipe_signal();

    posix_input_buffer_offset = 0;
    posix_input_buffer_count  = 0;

    if (tcgetattr(STDIN_FILENO, &posix_original_terminal_attributes) == 0) {
        posix_raw_mode_enabled = true;

        struct termios raw_mode = posix_original_terminal_attributes;

        raw_mode.c_iflag &= ~(tcflag_t)(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
        raw_mode.c_oflag &= ~(tcflag_t)(OPOST);
        raw_mode.c_cflag |= (tcflag_t)(CS8);
        raw_mode.c_lflag &= ~(tcflag_t)(ECHO | ICANON | IEXTEN | ISIG);

        raw_mode.c_cc[VMIN]  = 0;
        raw_mode.c_cc[VTIME] = 0;

        tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw_mode);
    }

    posix_install_window_resize_handler();
    posix_install_wakeup_pipe();
}

void platform_terminal_disable_raw_mode(void) {
    posix_input_buffer_offset = 0;
    posix_input_buffer_count  = 0;

    posix_uninstall_window_resize_handler();

    if (posix_raw_mode_enabled) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &posix_original_terminal_attributes);
        posix_raw_mode_enabled = false;
    }
}

bool platform_terminal_get_window_size(int *output_width, int *output_height) {
    struct winsize terminal_window_size;

    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &terminal_window_size) != 0) {
        return false;
    }

    if (terminal_window_size.ws_col > 0 && output_width != NULL) {
        *output_width = (int)terminal_window_size.ws_col;
    }

    if (terminal_window_size.ws_row > 0 && output_height != NULL) {
        *output_height = (int)terminal_window_size.ws_row;
    }

    return true;
}

bool platform_terminal_consume_window_resize(void) {
    if (posix_window_resized == 0) return false;

    posix_window_resized = 0;

    if (posix_resize_pipe_file_descriptors[0] >= 0) {
        u8 discard_buffer[64];

        for (;;) {
            ssize_t bytes_read = read(posix_resize_pipe_file_descriptors[0], discard_buffer, sizeof(discard_buffer));

            if (bytes_read > 0) {
                continue;
            }

            if (bytes_read == -1 && errno == EINTR) {
                continue;
            }

            break;
        }
    }

    return true;
}

void platform_terminal_write(const void *bytes, int byte_count) {
    if (!bytes || byte_count <= 0) return;

    const u8 *cursor = (const u8 *)bytes;
    int remaining    = byte_count;

    while (remaining > 0) {
        ssize_t written = write(STDOUT_FILENO, cursor, (size_t)remaining);

        if (written > 0) {
            cursor    += written;
            remaining -= (int)written;
            continue;
        }

        if (written == -1 && errno == EINTR) {
            continue;
        }

        break;
    }
}

bool platform_terminal_has_buffered_input(void) {
    return posix_input_buffer_offset < posix_input_buffer_count;
}

bool platform_terminal_has_pending_input(void) {
    if (posix_input_buffer_offset < posix_input_buffer_count) {
        return true;
    }

    struct pollfd stdin_poll = {
        .fd     = STDIN_FILENO,
        .events = POLLIN,
    };

    if (poll(&stdin_poll, 1, 0) <= 0 || (stdin_poll.revents & POLLIN) == 0) {
        return false;
    }

    ssize_t bytes_read = read(STDIN_FILENO, posix_input_buffer, sizeof(posix_input_buffer));
    if (bytes_read > 0) {
        posix_input_buffer_offset = 0;
        posix_input_buffer_count  = (int)bytes_read;
        return true;
    }

    return false;
}

Platform_Read_Result platform_terminal_read_byte(u8 *output_byte, int timeout_milliseconds) {
    if (posix_input_buffer_offset < posix_input_buffer_count) {
        *output_byte = posix_input_buffer[posix_input_buffer_offset++];
        return PLATFORM_READ_BYTE;
    }

    int poll_timeout = (timeout_milliseconds < 0) ? -1 : timeout_milliseconds;

    struct pollfd poll_file_descriptors[4];

    nfds_t poll_count = 0;

    poll_file_descriptors[poll_count++] = (struct pollfd) {
        .fd     = STDIN_FILENO,
        .events = POLLIN,
    };

    int resize_descriptor_index       = -1;
    int wakeup_descriptor_index       = -1;
    int file_watcher_descriptor_index = -1;

    if (poll_timeout < 0) {
        if (posix_resize_pipe_file_descriptors[0] >= 0) {
            resize_descriptor_index = (int)poll_count;

            poll_file_descriptors[poll_count++] = (struct pollfd) {
                .fd     = posix_resize_pipe_file_descriptors[0],
                .events = POLLIN,
            };
        }
        if (posix_wakeup_pipe_file_descriptors[0] >= 0) {
            wakeup_descriptor_index = (int)poll_count;

            poll_file_descriptors[poll_count++] = (struct pollfd) {
                .fd     = posix_wakeup_pipe_file_descriptors[0],
                .events = POLLIN,
            };
        }

        int watcher_descriptor = posix_file_watcher_get_poll_descriptor();

        if (watcher_descriptor >= 0) {
            file_watcher_descriptor_index = (int)poll_count;

            poll_file_descriptors[poll_count++] = (struct pollfd) {
                .fd     = watcher_descriptor,
                .events = POLLIN,
            };
        }
    }

    int ready = 0;

    for (;;) {
        int effective_timeout = poll_timeout;
#if defined(__APPLE__) && defined(EDITOR_ENABLE_RAYLIB)
        bool pump_cocoa = (poll_timeout < 0 && raylib_macos_cocoa_is_active_in_process() && raylib_macos_has_open_window());

        if (pump_cocoa) {
            u64 now = platform_get_time_milliseconds();
            if (posix_last_cocoa_pump_milliseconds == 0 || now - posix_last_cocoa_pump_milliseconds >= 100) {
                raylib_macos_pump_events();
                posix_last_cocoa_pump_milliseconds = now;
            }
            effective_timeout = 100;
        }
#endif
        ready = poll(poll_file_descriptors, poll_count, effective_timeout);
#if defined(__APPLE__) && defined(EDITOR_ENABLE_RAYLIB)
        if (ready == 0 && pump_cocoa) {
            continue;
        }
#endif
        break;
    }

    if (ready < 0) {
        if (errno != EINTR && errno != EAGAIN) return PLATFORM_READ_EOF_OR_ERROR;
        return PLATFORM_READ_TIMEOUT;
    }

    if (ready == 0) return PLATFORM_READ_TIMEOUT;

    bool auxiliary_ready = false;

    if (resize_descriptor_index >= 0 && (poll_file_descriptors[resize_descriptor_index].revents & POLLIN) != 0) {
        posix_window_resized = 1;
        auxiliary_ready      = true;
    }

    if (wakeup_descriptor_index >= 0 && (poll_file_descriptors[wakeup_descriptor_index].revents & POLLIN) != 0) {
        atomic_store(&posix_wakeup_pending, true);
        auxiliary_ready = true;
    }

    if (file_watcher_descriptor_index >= 0 && (poll_file_descriptors[file_watcher_descriptor_index].revents & POLLIN) != 0) {
        posix_file_watcher_mark_event_ready();
        auxiliary_ready = true;
    }

    if (auxiliary_ready && (poll_file_descriptors[0].revents & (POLLIN | POLLHUP | POLLERR)) == 0) {
        return PLATFORM_READ_TIMEOUT;
    }

    ssize_t bytes_read = read(STDIN_FILENO, posix_input_buffer, sizeof(posix_input_buffer));

    if (bytes_read > 0) {
        posix_input_buffer_count  = (int)bytes_read;
        posix_input_buffer_offset = 1;
        *output_byte              = posix_input_buffer[0];

        return PLATFORM_READ_BYTE;
    }

    if (bytes_read == -1 && (errno == EAGAIN || errno == EINTR)) {
        return PLATFORM_READ_TIMEOUT;
    }

    return PLATFORM_READ_EOF_OR_ERROR;
}

static void posix_write_all_to_descriptor(int file_descriptor, const u8 *bytes, size_t byte_count) {
    size_t written_total = 0;

    while (written_total < byte_count) {
        ssize_t written = write(file_descriptor, bytes + written_total, byte_count - written_total);

        if (written > 0) {
            written_total += (size_t)written;
            continue;
        }

        if (written == -1 && errno == EINTR) {
            continue;
        }

        break;
    }
}

Platform_Detach_Begin_Result platform_detach_begin(Platform_Detach_Handle *output_handle) {
    if (!output_handle) return PLATFORM_DETACH_FAILED;

    *output_handle = (Platform_Detach_Handle) {
        .status_write_file_descriptor = -1,
        .active                       = false,
    };

    int status_pipe[2] = { -1, -1 };

    if (!posix_create_cloexec_pipe(status_pipe)) {
        fprintf(stderr, "Error: failed to create detach status pipe: %s\n", strerror(errno));
        return PLATFORM_DETACH_FAILED;
    }

    pid_t process_id = fork();

    if (process_id < 0) {
        int saved_errno = errno;

        posix_close_pipe_descriptors(status_pipe);
        fprintf(stderr, "Error: failed to detach process: %s\n", strerror(saved_errno));

        return PLATFORM_DETACH_FAILED;
    }

    if (process_id > 0) {
        close(status_pipe[1]);

        u8 response[512];
        size_t bytes_received = 0;

        while (bytes_received < sizeof(response)) {
            ssize_t bytes_read = read(status_pipe[0], response + bytes_received, sizeof(response) - bytes_received);

            if (bytes_read > 0) {
                bytes_received += (size_t)bytes_read;
                continue;
            }

            if (bytes_read == -1 && errno == EINTR) {
                continue;
            }

            break;
        }

        close(status_pipe[0]);

        if (bytes_received >= 1 && response[0] == 0) {
            return PLATFORM_DETACH_PARENT_OK;
        }

        int child_status = 0;

        while (waitpid(process_id, &child_status, 0) == -1 && errno == EINTR) {
        }

        if (bytes_received > 1) {
            size_t message_length = bytes_received - 1;

            fwrite(response + 1, 1, message_length, stderr);

            if (response[bytes_received - 1] != '\n') {
                fputc('\n', stderr);
            }
        } else {
            fprintf(stderr, "Error: detached process exited before initializing window\n");
        }

        return PLATFORM_DETACH_PARENT_ERROR;
    }

    close(status_pipe[0]);

    (void)setsid();

    struct sigaction action = { 0 };

    action.sa_handler = SIG_IGN;

    sigemptyset(&action.sa_mask);

    action.sa_flags = 0;

    sigaction(SIGHUP, &action, NULL);

    output_handle->status_write_file_descriptor = status_pipe[1];
    output_handle->active                       = true;

    return PLATFORM_DETACH_CHILD;
}

void platform_detach_complete(Platform_Detach_Handle *handle) {
    if (!handle || !handle->active) return;

    int null_file_descriptor = open("/dev/null", O_RDWR);

    if (null_file_descriptor >= 0) {
        dup2(null_file_descriptor, STDIN_FILENO);
        dup2(null_file_descriptor, STDOUT_FILENO);
        dup2(null_file_descriptor, STDERR_FILENO);

        if (null_file_descriptor > STDERR_FILENO) {
            close(null_file_descriptor);
        }
    }

    u8 ok_byte = 0;

    posix_write_all_to_descriptor(handle->status_write_file_descriptor, &ok_byte, 1);
    close(handle->status_write_file_descriptor);

    handle->status_write_file_descriptor = -1;
    handle->active                       = false;
}

void platform_detach_fail(Platform_Detach_Handle *handle, const char *error_message) {
    if (!handle || !handle->active) return;

    u8 error_byte = 1;

    posix_write_all_to_descriptor(handle->status_write_file_descriptor, &error_byte, 1);

    if (error_message && error_message[0] != '\0') {
        posix_write_all_to_descriptor(handle->status_write_file_descriptor, (const u8 *)error_message, strlen(error_message));
    }

    close(handle->status_write_file_descriptor);

    handle->status_write_file_descriptor = -1;
    handle->active                       = false;
}
#endif

u64 platform_get_time_milliseconds(void) {
    struct timespec time_spec;

    clock_gettime(CLOCK_MONOTONIC, &time_spec);

    return (u64)time_spec.tv_sec * UINT64_C(1000) + (u64)(time_spec.tv_nsec / 1000000);
}

bool platform_format_local_timestamp(s64 epoch_seconds, char *output, int output_capacity) {
    if (!output || output_capacity <= 0) return false;

    output[0] = '\0';

    time_t timestamp    = (time_t)epoch_seconds;
    struct tm local_time = { 0 };

    if (localtime_r(&timestamp, &local_time) == NULL) return false;

    return strftime(output, (size_t)output_capacity, "%Y-%m-%d %H:%M:%S", &local_time) > 0;
}

u64 platform_get_process_id(void) {
    return (u64)getpid();
}

int platform_get_processor_count(void) {
    long count = sysconf(_SC_NPROCESSORS_ONLN);

    if (count < 1) return 1;

    return (int)count;
}

static void *posix_thread_entry(void *argument) {
    Platform_Thread *thread   = (Platform_Thread *)argument;
    Temporary_Storage storage = create_temporary_storage(DEFAULT_TEMPORARY_STORAGE_SIZE);

    set_thread_temporary_storage(&storage);

    thread->procedure(thread->user_data);

    set_thread_temporary_storage(NULL);
    destroy_temporary_storage(&storage);

    return NULL;
}

Platform_Thread *platform_thread_create(Platform_Thread_Procedure procedure, void *user_data) {
    assert(procedure != NULL);

    Platform_Thread *thread = malloc(sizeof(Platform_Thread));
    assert(thread != NULL);

    thread->procedure = procedure;
    thread->user_data = user_data;

    int result = pthread_create(&thread->handle, NULL, posix_thread_entry, thread);

    if (result != 0) {
        fprintf(stderr, "Fatal error: pthread_create failed with error %d\n", result);
        free(thread);
        abort();
    }

    return thread;
}

void platform_thread_join(Platform_Thread *thread) {
    if (!thread) return;

    pthread_join(thread->handle, NULL);
    free(thread);
}

Platform_Mutex *platform_mutex_create(void) {
    Platform_Mutex *mutex = malloc(sizeof(Platform_Mutex));
    assert(mutex != NULL);

    int result = pthread_mutex_init(&mutex->handle, NULL);

    if (result != 0) {
        fprintf(stderr, "Fatal error: pthread_mutex_init failed with error %d\n", result);
        free(mutex);
        abort();
    }

    return mutex;
}

void platform_mutex_destroy(Platform_Mutex *mutex) {
    if (!mutex) return;

    pthread_mutex_destroy(&mutex->handle);
    free(mutex);
}

void platform_mutex_lock(Platform_Mutex *mutex) {
    assert(mutex != NULL);
    pthread_mutex_lock(&mutex->handle);
}

void platform_mutex_unlock(Platform_Mutex *mutex) {
    assert(mutex != NULL);
    pthread_mutex_unlock(&mutex->handle);
}

Platform_Condition_Variable *platform_condition_variable_create(void) {
    Platform_Condition_Variable *condition_variable = malloc(sizeof(Platform_Condition_Variable));
    assert(condition_variable != NULL);

    int result = pthread_cond_init(&condition_variable->handle, NULL);

    if (result != 0) {
        fprintf(stderr, "Fatal error: pthread_cond_init failed with error %d\n", result);
        free(condition_variable);
        abort();
    }

    return condition_variable;
}

void platform_condition_variable_destroy(Platform_Condition_Variable *condition_variable) {
    if (!condition_variable) return;

    pthread_cond_destroy(&condition_variable->handle);
    free(condition_variable);
}

void platform_condition_variable_wait(Platform_Condition_Variable *condition_variable, Platform_Mutex *mutex) {
    assert(condition_variable != NULL && mutex != NULL);
    pthread_cond_wait(&condition_variable->handle, &mutex->handle);
}

void platform_condition_variable_signal(Platform_Condition_Variable *condition_variable) {
    assert(condition_variable != NULL);
    pthread_cond_signal(&condition_variable->handle);
}

void platform_condition_variable_broadcast(Platform_Condition_Variable *condition_variable) {
    assert(condition_variable != NULL);
    pthread_cond_broadcast(&condition_variable->handle);
}

void platform_wakeup_initialize(void) {
    posix_install_wakeup_pipe();
}

void platform_wakeup_shutdown(void) {
    posix_uninstall_wakeup_pipe();
}

void platform_wakeup_main_thread(void) {
    if (!atomic_exchange(&posix_wakeup_pending, true)) {
        if (posix_wakeup_pipe_file_descriptors[1] >= 0) {
            u8 marker       = 1;
            ssize_t written = write(posix_wakeup_pipe_file_descriptors[1], &marker, 1);
            UNUSED(written);
        }

        if (active_editor_context->on_wakeup != NULL) {
            active_editor_context->on_wakeup(active_editor_context->user_data);
        }
    }
}

bool platform_consume_main_thread_wakeup(void) {
    if (!atomic_load(&posix_wakeup_pending)) return false;

    if (posix_wakeup_pipe_file_descriptors[0] >= 0) {
        u8 discard_buffer[64];

        for (;;) {
            ssize_t bytes_read = read(posix_wakeup_pipe_file_descriptors[0], discard_buffer, sizeof(discard_buffer));

            if (bytes_read > 0) {
                continue;
            }

            if (bytes_read == -1 && errno == EINTR) {
                continue;
            }

            break;
        }
    }

    atomic_exchange(&posix_wakeup_pending, false);

    return true;
}

int platform_wakeup_get_poll_descriptor(void) {
    return posix_wakeup_pipe_file_descriptors[0];
}

int platform_file_watcher_get_poll_descriptor(void) {
    return posix_file_watcher_get_poll_descriptor();
}

bool platform_wait_for_wakeup_or_timeout(int timeout_milliseconds) {
    if (atomic_load(&posix_wakeup_pending) || platform_file_watcher_has_pending_events()) {
        return true;
    }

    struct pollfd poll_file_descriptors[2];

    nfds_t poll_count                 = 0;
    int wakeup_descriptor_index       = -1;
    int file_watcher_descriptor_index = -1;

    if (posix_wakeup_pipe_file_descriptors[0] >= 0) {
        wakeup_descriptor_index = (int)poll_count;

        poll_file_descriptors[poll_count++] = (struct pollfd) {
            .fd     = posix_wakeup_pipe_file_descriptors[0],
            .events = POLLIN,
        };
    }

    int watcher_descriptor = posix_file_watcher_get_poll_descriptor();

    if (watcher_descriptor >= 0) {
        file_watcher_descriptor_index = (int)poll_count;

        poll_file_descriptors[poll_count++] = (struct pollfd) {
            .fd     = watcher_descriptor,
            .events = POLLIN,
        };
    }

    int poll_timeout = (timeout_milliseconds < 0) ? -1 : timeout_milliseconds;
    int ready        = poll((poll_count > 0) ? poll_file_descriptors : NULL, poll_count, poll_timeout);

    if (ready <= 0) {
        return false;
    }

    bool awakened = false;

    if (wakeup_descriptor_index >= 0 && (poll_file_descriptors[wakeup_descriptor_index].revents & POLLIN) != 0) {
        atomic_store(&posix_wakeup_pending, true);
        awakened = true;
    }

    if (file_watcher_descriptor_index >= 0 && (poll_file_descriptors[file_watcher_descriptor_index].revents & POLLIN) != 0) {
        posix_file_watcher_mark_event_ready();
        awakened = true;
    }

    return awakened;
}

bool platform_is_path_separator(u8 byte) {
    return byte == '/';
}

bool platform_is_absolute_path(String path) {
    return path.count > 0 && path.data[0] == '/';
}

char *posix_build_application_subdirectory(const char *environment_variable, const char *fallback_home_prefix, const char *subdirectory_suffix, Allocator allocator) {
    const char *base_path = getenv(environment_variable);

    if (base_path && base_path[0] != '\0') {
        int base_length   = (int)strlen(base_path);
        int suffix_length = (int)strlen(subdirectory_suffix);
        s64 total_size    = (s64)base_length + 1 + (s64)suffix_length + 1;
        char *buffer      = memory_allocate_uninitialized(allocator, total_size);

        snprintf(buffer, (size_t)total_size, "%s/%s", base_path, subdirectory_suffix);

        return buffer;
    }

    const char *home = getenv("HOME");

    if (!home || home[0] == '\0') return NULL;

    int home_length   = (int)strlen(home);
    int prefix_length = (int)strlen(fallback_home_prefix);
    int suffix_length = (int)strlen(subdirectory_suffix);
    s64 total_size    = (s64)home_length + 1 + (s64)prefix_length + 1 + (s64)suffix_length + 1;
    char *buffer      = memory_allocate_uninitialized(allocator, total_size);

    snprintf(buffer, (size_t)total_size, "%s/%s/%s", home, fallback_home_prefix, subdirectory_suffix);

    return buffer;
}

char *platform_get_config_directory(Allocator allocator) {
#if defined(__APPLE__)
    return posix_build_application_subdirectory("XDG_CONFIG_HOME", "Library/Application Support", "editor", allocator);
#else
    return posix_build_application_subdirectory("XDG_CONFIG_HOME", ".config", "editor", allocator);
#endif
}

char *platform_get_cache_directory(Allocator allocator) {
#if defined(__APPLE__)
    return posix_build_application_subdirectory("XDG_CACHE_HOME", "Library/Caches", "editor", allocator);
#else
    return posix_build_application_subdirectory("XDG_CACHE_HOME", ".cache", "editor", allocator);
#endif
}

String platform_get_home_directory(Allocator allocator) {
    const char *home = getenv("HOME");

    if (!home || home[0] == '\0') {
        return (String) { 0 };
    }

    return string_clone_with_allocator(string_from_constant_cstring(home), allocator);
}

String platform_get_current_working_directory(Allocator allocator) {
    char buffer[4096];

    if (getcwd(buffer, sizeof(buffer)) == NULL) {
        return (String) { 0 };
    }

    return string_clone_with_allocator(string_from_constant_cstring(buffer), allocator);
}

bool platform_set_current_working_directory(const char *path) {
    if (!path || path[0] == '\0') return false;

    return chdir(path) == 0;
}

String platform_resolve_canonical_path(String path, Allocator allocator) {
    String target = (path.count > 0) ? path : string_from_constant_cstring(".");
    char *cstring = memory_allocate_uninitialized(temporary_allocator, (s64)target.count + 1);

    if (target.count > 0) {
        memcpy(cstring, target.data, (size_t)target.count);
    }

    cstring[target.count] = '\0';

    char *resolved = realpath(cstring, NULL);

    if (resolved) {
        String canonical = string_clone_with_allocator(string_from_constant_cstring(resolved), allocator);

        free(resolved);

        return canonical;
    }

    if (platform_is_absolute_path(target)) {
        return string_clone_with_allocator(target, allocator);
    }

    String current_working_directory = platform_get_current_working_directory(temporary_allocator);

    if (current_working_directory.count > 0) {
        if (target.count == 1 && target.data[0] == '.') {
            return string_clone_with_allocator(current_working_directory, allocator);
        }

        bool ends_with_separator = platform_is_path_separator(current_working_directory.data[current_working_directory.count - 1]);
        int separator_bytes      = ends_with_separator ? 0 : 1;
        String joined            = string_new_uninitialized_with_capacity_and_allocator(current_working_directory.count + separator_bytes + target.count, allocator);

        string_append(&joined, current_working_directory);

        if (!ends_with_separator) {
            string_append_byte(&joined, '/');
        }

        string_append(&joined, target);

        return joined;
    }

    return string_clone_with_allocator(target, allocator);
}

FILE *platform_open_file(const char *path, const char *mode) {
    if (!path || !mode || mode[0] == '\0') return NULL;

    bool has_plus = (strchr(mode, '+') != NULL);
    int open_flags = 0;

    if (mode[0] == 'r') {
        open_flags = has_plus ? O_RDWR : O_RDONLY;
    } else if (mode[0] == 'w') {
        open_flags = (has_plus ? O_RDWR : O_WRONLY) | O_CREAT | O_TRUNC;
    } else if (mode[0] == 'a') {
        open_flags = (has_plus ? O_RDWR : O_WRONLY) | O_CREAT | O_APPEND;
    } else {
        return fopen(path, mode);
    }

    int file_descriptor = -1;

    do {
        file_descriptor = open(path, open_flags | O_CLOEXEC, 0666);
    } while (file_descriptor == -1 && errno == EINTR);

    if (file_descriptor < 0) return NULL;

    FILE *file = fdopen(file_descriptor, mode);

    if (!file) {
        close(file_descriptor);
        return NULL;
    }

    return file;
}

Platform_File_Read_Status platform_read_file_into_buffer(const char *path, s64 maximum_bytes, u8 **buffer, int *buffer_capacity, int *output_byte_count) {
    if (!path || path[0] == '\0' || !buffer || !buffer_capacity || !output_byte_count) {
        return PLATFORM_FILE_READ_ERROR;
    }

    *output_byte_count = 0;

    int file_descriptor = -1;

    do {
        file_descriptor = open(path, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
    } while (file_descriptor == -1 && errno == EINTR);

    if (file_descriptor < 0) return PLATFORM_FILE_READ_ERROR;

    struct stat file_status;

    if (fstat(file_descriptor, &file_status) != 0) {
        close(file_descriptor);
        return PLATFORM_FILE_READ_ERROR;
    }

    if (S_ISREG(file_status.st_mode) == 0) {
        close(file_descriptor);
        return PLATFORM_FILE_READ_NOT_REGULAR_FILE;
    }

    s64 file_size = (s64)file_status.st_size;

    if (file_size < 0 || file_size > INT32_MAX || (maximum_bytes >= 0 && file_size > maximum_bytes)) {
        close(file_descriptor);
        return PLATFORM_FILE_READ_TOO_LARGE;
    }

    int initial_capacity = (file_size > 0) ? (int)file_size : 8192;

    if (maximum_bytes >= 0 && initial_capacity > (int)MIN(maximum_bytes, (s64)INT32_MAX)) {
        initial_capacity = (int)MIN(maximum_bytes, (s64)INT32_MAX);
    }

    if (initial_capacity > *buffer_capacity) {
        int new_capacity = MAX(*buffer_capacity > 0 ? *buffer_capacity : 65536, initial_capacity);
        u8 *resized      = memory_resize(default_allocator, *buffer, (s64)*buffer_capacity, (s64)new_capacity);

        *buffer          = resized;
        *buffer_capacity = new_capacity;
    }

    s64 limit_bytes = (maximum_bytes >= 0) ? MIN(maximum_bytes, (s64)INT32_MAX) : (s64)INT32_MAX;
    int total_read  = 0;

    for (;;) {
        if (total_read >= *buffer_capacity) {
            if ((s64)total_read >= limit_bytes) {
                u8 probe_byte      = 0;
                ssize_t probe_read = read(file_descriptor, &probe_byte, 1);

                if (probe_read > 0) {
                    close(file_descriptor);
                    return PLATFORM_FILE_READ_TOO_LARGE;
                }

                if (probe_read == -1 && errno == EINTR) {
                    continue;
                }

                if (probe_read == 0) {
                    break;
                }

                close(file_descriptor);
                return PLATFORM_FILE_READ_ERROR;
            }

            s64 doubled_capacity = (*buffer_capacity > 0) ? ((s64)*buffer_capacity * 2) : 65536;
            int new_capacity     = (int)MIN(doubled_capacity, limit_bytes + 1);

            if (new_capacity <= *buffer_capacity) {
                new_capacity = *buffer_capacity + 1;
            }

            *buffer          = memory_resize(default_allocator, *buffer, (s64)*buffer_capacity, (s64)new_capacity);
            *buffer_capacity = new_capacity;
        }

        int remaining_space = *buffer_capacity - total_read;
        ssize_t bytes_read  = read(file_descriptor, *buffer + total_read, (size_t)remaining_space);

        if (bytes_read > 0) {
            total_read += (int)bytes_read;

            if ((s64)total_read > limit_bytes) {
                close(file_descriptor);
                return PLATFORM_FILE_READ_TOO_LARGE;
            }

            continue;
        }

        if (bytes_read == 0) {
            break;
        }

        if (errno == EINTR) {
            continue;
        }

        close(file_descriptor);
        return PLATFORM_FILE_READ_ERROR;
    }

    close(file_descriptor);
    *output_byte_count = total_read;

    return PLATFORM_FILE_READ_OK;
}

Platform_File_Read_Status platform_read_text_file(const char *path, Allocator allocator, bool reject_binary, String *output_content, int *output_error_number) {
    if (output_error_number != NULL) {
        *output_error_number = 0;
    }

    if (!path || path[0] == '\0' || !output_content) {
        return PLATFORM_FILE_READ_ERROR;
    }

    int file_descriptor = -1;

    do {
        file_descriptor = open(path, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
    } while (file_descriptor == -1 && errno == EINTR);

    if (file_descriptor < 0) {
        int saved_errno = errno;

        if (output_error_number != NULL) {
            *output_error_number = saved_errno;
        }

        if (saved_errno == ENOENT)                         return PLATFORM_FILE_READ_NOT_FOUND;
        if (saved_errno == EACCES || saved_errno == EPERM) return PLATFORM_FILE_READ_PERMISSION_DENIED;
        if (saved_errno == EISDIR)                         return PLATFORM_FILE_READ_IS_DIRECTORY;

        return PLATFORM_FILE_READ_ERROR;
    }

    struct stat file_status;

    if (fstat(file_descriptor, &file_status) != 0) {
        if (output_error_number != NULL) {
            *output_error_number = errno;
        }

        close(file_descriptor);
        return PLATFORM_FILE_READ_ERROR;
    }

    if (S_ISDIR(file_status.st_mode) != 0) {
        close(file_descriptor);
        return PLATFORM_FILE_READ_IS_DIRECTORY;
    }

    if (S_ISREG(file_status.st_mode) == 0) {
        close(file_descriptor);
        return PLATFORM_FILE_READ_NOT_REGULAR_FILE;
    }

    s64 file_size = (s64)file_status.st_size;

    if (file_size < 0 || file_size > INT32_MAX) {
        close(file_descriptor);
        return PLATFORM_FILE_READ_TOO_LARGE;
    }

    u8 probe_buffer[BINARY_FILE_PROBE_BYTES];
    int prefix_read          = 0;
    bool reached_end_of_file = false;

    if (reject_binary) {
        int probe_target = BINARY_FILE_PROBE_BYTES;

        while (prefix_read < probe_target) {
            ssize_t bytes_read = read(file_descriptor, probe_buffer + prefix_read, (size_t)(probe_target - prefix_read));

            if (bytes_read > 0) {
                prefix_read += (int)bytes_read;
                continue;
            }

            if (bytes_read == 0) {
                reached_end_of_file = true;
                break;
            }

            if (errno == EINTR) {
                continue;
            }

            if (output_error_number != NULL) {
                *output_error_number = errno;
            }

            close(file_descriptor);
            return PLATFORM_FILE_READ_ERROR;
        }

        if (bytes_look_binary(probe_buffer, prefix_read)) {
            close(file_descriptor);
            return PLATFORM_FILE_READ_BINARY;
        }

        if (reached_end_of_file) {
            close(file_descriptor);

            if (prefix_read == 0) {
                *output_content = (String) { 0 };
                return PLATFORM_FILE_READ_OK;
            }

            String content = string_new_uninitialized_with_capacity_and_allocator(prefix_read, allocator);

            memcpy(content.data, probe_buffer, (size_t)prefix_read);

            content.count   = prefix_read;
            *output_content = content;

            return PLATFORM_FILE_READ_OK;
        }
    }

    int initial_capacity = (file_size > prefix_read) ? (int)file_size : MAX(prefix_read, 4096);
    String content       = string_new_uninitialized_with_capacity_and_allocator(initial_capacity, allocator);

    if (prefix_read > 0) {
        memcpy(content.data, probe_buffer, (size_t)prefix_read);
        content.count = prefix_read;
    }

    u8 chunk_buffer[8192];

    for (;;) {
        int remaining_capacity = content.capacity - content.count;
        u8 *read_target        = (remaining_capacity > 0) ? (content.data + content.count) : chunk_buffer;
        size_t read_size       = (remaining_capacity > 0) ? (size_t)remaining_capacity : sizeof(chunk_buffer);
        ssize_t bytes_read     = read(file_descriptor, read_target, read_size);

        if (bytes_read > 0) {
            if ((s64)content.count + (s64)bytes_read > (s64)INT32_MAX) {
                if (allocator.procedure == default_allocator.procedure) {
                    string_free(&content);
                }

                close(file_descriptor);
                return PLATFORM_FILE_READ_TOO_LARGE;
            }

            if (remaining_capacity > 0) {
                content.count += (int)bytes_read;
            } else {
                string_append_bytes(&content, chunk_buffer, (int)bytes_read);
            }

            continue;
        }

        if (bytes_read == 0) {
            break;
        }

        if (errno == EINTR) {
            continue;
        }

        if (output_error_number != NULL) {
            *output_error_number = errno;
        }

        if (allocator.procedure == default_allocator.procedure) {
            string_free(&content);
        }

        close(file_descriptor);
        return PLATFORM_FILE_READ_ERROR;
    }

    close(file_descriptor);

    if (content.count == 0) {
        if (allocator.procedure == default_allocator.procedure) {
            string_free(&content);
        }

        *output_content = (String) { 0 };
        return PLATFORM_FILE_READ_OK;
    }

    *output_content = content;

    return PLATFORM_FILE_READ_OK;
}

bool platform_read_entire_file(const char *path, Allocator allocator, String *output_content) {
    return platform_read_text_file(path, allocator, false, output_content, NULL) == PLATFORM_FILE_READ_OK;
}

Platform_File_Info platform_get_file_info(const char *path) {
    Platform_File_Info result = { 0 };

    if (!path || path[0] == '\0') return result;

    struct stat file_status;

    if (stat(path, &file_status) != 0) return result;

    result.exists          = true;
    result.is_directory    = (S_ISDIR(file_status.st_mode) != 0);
    result.is_regular_file = (S_ISREG(file_status.st_mode) != 0);
    result.byte_size       = (s64)file_status.st_size;

#if defined(__APPLE__)
    result.modified_time_seconds     = (s64)file_status.st_mtimespec.tv_sec;
    result.modified_time_nanoseconds = (s64)file_status.st_mtimespec.tv_nsec;
#else
    result.modified_time_seconds     = (s64)file_status.st_mtim.tv_sec;
    result.modified_time_nanoseconds = (s64)file_status.st_mtim.tv_nsec;
#endif

    result.device_id                 = (u64)file_status.st_dev;
    result.inode_number              = (u64)file_status.st_ino;

    return result;
}

bool platform_list_directory(const char *directory_path, Allocator allocator, Array_Platform_Directory_Entry *output_entries) {
    if (!directory_path || directory_path[0] == '\0' || !output_entries) return false;

    DIR *directory_stream = opendir(directory_path);

    if (!directory_stream) return false;

    int directory_length = (int)strlen(directory_path);
    bool needs_separator = (directory_length > 0 && directory_path[directory_length - 1] != '/');

    struct dirent *directory_entry = NULL;

    while ((directory_entry = readdir(directory_stream)) != NULL) {
        if (strcmp(directory_entry->d_name, ".") == 0 || strcmp(directory_entry->d_name, "..") == 0) {
            continue;
        }

        bool is_directory     = false;
        bool is_regular_file  = false;
        bool is_symbolic_link = false;

#if defined(DT_DIR) && defined(DT_REG) && defined(DT_LNK)
        if (directory_entry->d_type == DT_DIR) {
            is_directory = true;
        } else if (directory_entry->d_type == DT_REG) {
            is_regular_file = true;
        } else {
            if (directory_entry->d_type == DT_LNK) {
                is_symbolic_link = true;
            }

            int name_length = (int)strlen(directory_entry->d_name);
            s64 full_size   = (s64)directory_length + (needs_separator ? 1 : 0) + (s64)name_length + 1;
            char *full_path = memory_allocate_uninitialized(temporary_allocator, full_size);

            snprintf(full_path, (size_t)full_size, needs_separator ? "%s/%s" : "%s%s", directory_path, directory_entry->d_name);

            if (!is_symbolic_link) {
                is_symbolic_link = platform_is_symbolic_link(full_path);
            }

            Platform_File_Info file_information = platform_get_file_info(full_path);

            if (!file_information.exists) continue;

            is_directory    = file_information.is_directory;
            is_regular_file = file_information.is_regular_file;
        }
#else
        {
            int name_length = (int)strlen(directory_entry->d_name);
            s64 full_size   = (s64)directory_length + (needs_separator ? 1 : 0) + (s64)name_length + 1;
            char *full_path = memory_allocate_uninitialized(temporary_allocator, full_size);

            snprintf(full_path, (size_t)full_size, needs_separator ? "%s/%s" : "%s%s", directory_path, directory_entry->d_name);

            is_symbolic_link = platform_is_symbolic_link(full_path);

            Platform_File_Info file_information = platform_get_file_info(full_path);

            if (!file_information.exists) continue;

            is_directory    = file_information.is_directory;
            is_regular_file = file_information.is_regular_file;
        }
#endif

        array_platform_directory_entry_add(output_entries, (Platform_Directory_Entry) {
            .name             = string_from_cstring_with_allocator(directory_entry->d_name, allocator),
            .is_directory     = is_directory,
            .is_regular_file  = is_regular_file,
            .is_symbolic_link = is_symbolic_link,
        });
    }

    closedir(directory_stream);

    return true;
}

bool platform_create_directory(const char *path) {
    if (!path || path[0] == '\0') return false;

    if (mkdir(path, 0755) == 0) return true;

    if (errno == EEXIST || errno == EACCES || errno == EROFS || errno == EPERM || errno == EISDIR) {
        return platform_get_file_info(path).is_directory;
    }

    return false;
}

bool platform_delete_file(const char *path) {
    if (!path || path[0] == '\0') return false;
    return unlink(path) == 0;
}

bool platform_replace_file(const char *source_path, const char *destination_path) {
    if (!source_path || !destination_path) return false;
    return rename(source_path, destination_path) == 0;
}

bool platform_copy_file_permissions(const char *source_path, const char *destination_path) {
    if (!source_path || !destination_path) return false;

    struct stat file_status;

    if (stat(source_path, &file_status) != 0) return false;

    return chmod(destination_path, file_status.st_mode & 07777) == 0;
}

bool platform_is_symbolic_link(const char *path) {
    if (!path || path[0] == '\0') return false;

    struct stat file_status;

    if (lstat(path, &file_status) != 0) return false;

    return S_ISLNK(file_status.st_mode) != 0;
}

bool platform_atomic_file_writer_begin(Platform_Atomic_File_Writer *writer, const char *destination_path, bool preserve_existing_permissions, int *output_error_number) {
    if (output_error_number != NULL) {
        *output_error_number = 0;
    }

    if (!writer || !destination_path || destination_path[0] == '\0') {
        if (output_error_number != NULL) *output_error_number = EINVAL;
        return false;
    }

    *writer = (Platform_Atomic_File_Writer) {
        .file_descriptor = -1,
    };

    int destination_length = (int)strlen(destination_path);
    s64 temporary_capacity = (s64)destination_length + 64;
    char *temporary_path   = memory_allocate_uninitialized(default_allocator, temporary_capacity);
    int file_descriptor    = -1;

    for (int attempt = 0; attempt < 32; attempt++) {
        u64 counter = atomic_fetch_add(&posix_atomic_temp_file_counter, 1);

        snprintf(temporary_path, (size_t)temporary_capacity, "%s.temporary.%llu.%llu", destination_path, (unsigned long long)getpid(), (unsigned long long)counter);

        do {
            file_descriptor = open(temporary_path, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
        } while (file_descriptor == -1 && errno == EINTR);

        if (file_descriptor >= 0) break;
        if (errno != EEXIST)      break;
    }

    if (file_descriptor < 0) {
        int saved_errno = errno;

        if (output_error_number != NULL) *output_error_number = saved_errno;

        memory_free(default_allocator, temporary_path);
        return false;
    }

    if (preserve_existing_permissions) {
        struct stat existing_status;

        if (stat(destination_path, &existing_status) == 0 && S_ISREG(existing_status.st_mode) != 0) {
            (void)fchmod(file_descriptor, existing_status.st_mode & 0777);
        }
    }

    char *destination_copy = memory_allocate_uninitialized(default_allocator, (s64)destination_length + 1);
    memcpy(destination_copy, destination_path, (size_t)destination_length + 1);

    writer->file_descriptor  = file_descriptor;
    writer->temporary_path   = temporary_path;
    writer->destination_path = destination_copy;
    writer->active           = true;

    return true;
}

bool platform_atomic_file_writer_write(Platform_Atomic_File_Writer *writer, const void *bytes, s64 byte_count, int *output_error_number) {
    if (output_error_number != NULL) {
        *output_error_number = 0;
    }

    if (!writer || !writer->active || writer->file_descriptor < 0) {
        if (output_error_number != NULL) *output_error_number = EINVAL;
        return false;
    }

    if (!bytes || byte_count <= 0) return true;

    const u8 *cursor = (const u8 *)bytes;
    s64 remaining    = byte_count;

    while (remaining > 0) {
        size_t chunk_size = (remaining > (s64)SSIZE_MAX) ? (size_t)SSIZE_MAX : (size_t)remaining;
        ssize_t written   = write(writer->file_descriptor, cursor, chunk_size);

        if (written > 0) {
            cursor    += written;
            remaining -= (s64)written;
            continue;
        }

        if (written == -1 && errno == EINTR) {
            continue;
        }

        if (output_error_number != NULL) {
            *output_error_number = (written == -1) ? errno : EIO;
        }

        return false;
    }

    return true;
}

void platform_atomic_file_writer_abort(Platform_Atomic_File_Writer *writer) {
    if (!writer) return;

    if (writer->file_descriptor >= 0) {
        close(writer->file_descriptor);
        writer->file_descriptor = -1;
    }

    if (writer->temporary_path != NULL) {
        unlink(writer->temporary_path);
        memory_free(default_allocator, writer->temporary_path);
        writer->temporary_path = NULL;
    }

    if (writer->destination_path != NULL) {
        memory_free(default_allocator, writer->destination_path);
        writer->destination_path = NULL;
    }

    writer->active = false;
}

bool platform_atomic_file_writer_commit(Platform_Atomic_File_Writer *writer, int *output_error_number) {
    if (output_error_number != NULL) {
        *output_error_number = 0;
    }

    if (!writer || !writer->active || writer->file_descriptor < 0) {
        if (output_error_number != NULL) *output_error_number = EINVAL;
        return false;
    }

    int saved_errno = 0;
    bool succeeded  = true;

    while (fsync(writer->file_descriptor) != 0) {
        if (errno == EINTR) continue;
        if (errno == EINVAL || errno == EROFS || errno == ENOTSUP) break;

        saved_errno = errno;
        succeeded   = false;
        break;
    }

    if (close(writer->file_descriptor) != 0) {
        if (saved_errno == 0) saved_errno = errno;
        succeeded = false;
    }

    writer->file_descriptor = -1;

    if (succeeded) {
        if (rename(writer->temporary_path, writer->destination_path) != 0) {
            saved_errno = errno;
            succeeded   = false;
        }
    }

    if (!succeeded) {
        unlink(writer->temporary_path);

        if (output_error_number != NULL) {
            *output_error_number = saved_errno;
        }
    }

    memory_free(default_allocator, writer->temporary_path);
    memory_free(default_allocator, writer->destination_path);

    writer->temporary_path   = NULL;
    writer->destination_path = NULL;
    writer->active           = false;

    return succeeded;
}

bool platform_write_file_atomically(const char *destination_path, const u8 *bytes, s64 byte_count, bool preserve_existing_permissions, int *output_error_number) {
    Platform_Atomic_File_Writer writer = { 0 };

    if (!platform_atomic_file_writer_begin(&writer, destination_path, preserve_existing_permissions, output_error_number)) {
        return false;
    }

    if (!platform_atomic_file_writer_write(&writer, bytes, byte_count, output_error_number)) {
        platform_atomic_file_writer_abort(&writer);
        return false;
    }

    return platform_atomic_file_writer_commit(&writer, output_error_number);
}

#define POSIX_CLIPBOARD_INACTIVITY_TIMEOUT_MILLISECONDS 500
#define POSIX_CLIPBOARD_TOTAL_TIMEOUT_MILLISECONDS      5000
#define POSIX_CLIPBOARD_MAXIMUM_READ_BYTES              (64 * 1024 * 1024)

bool posix_has_non_empty_environment_variable(const char *name) {
    const char *value = getenv(name);
    return value != NULL && value[0] != '\0';
}

bool platform_is_remote_terminal_session(void) {
    return posix_has_non_empty_environment_variable("SSH_CONNECTION") || posix_has_non_empty_environment_variable("SSH_TTY");
}

bool posix_is_executable_regular_file(const char *path) {
    if (access(path, X_OK) != 0) return false;

    Platform_File_Info file_information = platform_get_file_info(path);

    return file_information.exists && !file_information.is_directory;
}

bool posix_find_executable_in_path(const char *executable_name) {
    if (!executable_name || executable_name[0] == '\0') return false;

    if (strchr(executable_name, '/') != NULL) {
        return posix_is_executable_regular_file(executable_name);
    }

    const char *path_environment = getenv("PATH");

    if (!path_environment || path_environment[0] == '\0') return false;

    int executable_length     = (int)strlen(executable_name);
    const char *segment_start = path_environment;

    for (;;) {
        const char *separator = strchr(segment_start, ':');
        int directory_length  = separator ? (int)(separator - segment_start) : (int)strlen(segment_start);

        const char *directory_string = segment_start;

        if (directory_length == 0) {
            directory_string = ".";
            directory_length = 1;
        }

        bool needs_separator = (directory_string[directory_length - 1] != '/');
        s64 full_size        = (s64)directory_length + (needs_separator ? 1 : 0) + (s64)executable_length + 1;
        char *candidate_path = memory_allocate_uninitialized(temporary_allocator, full_size);

        memcpy(candidate_path, directory_string, (size_t)directory_length);

        int write_offset = directory_length;

        if (needs_separator) {
            candidate_path[write_offset++] = '/';
        }

        memcpy(candidate_path + write_offset, executable_name, (size_t)executable_length);
        candidate_path[write_offset + executable_length] = '\0';

        if (posix_is_executable_regular_file(candidate_path)) {
            return true;
        }

        if (!separator) break;

        segment_start = separator + 1;
    }

    return false;
}

bool posix_configure_clipboard_pipe(int pipe_file_descriptors[2], int nonblocking_index) {
    if (!posix_create_cloexec_pipe(pipe_file_descriptors)) {
        return false;
    }

    int nonblocking_descriptor = pipe_file_descriptors[nonblocking_index];
    int status_flags           = fcntl(nonblocking_descriptor, F_GETFL, 0);

    if (status_flags >= 0) {
        fcntl(nonblocking_descriptor, F_SETFL, status_flags | O_NONBLOCK);
    }

    return true;
}

bool posix_spawn_process_with_pipes(char *const arguments[], int child_stdin_descriptor, int child_stdout_descriptor, int close_after_dup_first, int close_after_dup_second, pid_t *output_process_id) {
    if (!arguments || !arguments[0] || !output_process_id) return false;

    posix_spawn_file_actions_t file_actions;
    posix_spawnattr_t spawn_attributes;

    if (posix_spawn_file_actions_init(&file_actions) != 0) {
        return false;
    }

    if (posix_spawnattr_init(&spawn_attributes) != 0) {
        posix_spawn_file_actions_destroy(&file_actions);
        return false;
    }

    bool configured = true;

    if (child_stdin_descriptor >= 0) {
        if (child_stdin_descriptor != STDIN_FILENO) {
            configured = configured && (posix_spawn_file_actions_adddup2(&file_actions, child_stdin_descriptor, STDIN_FILENO) == 0);
        }
    } else {
        configured = configured && (posix_spawn_file_actions_addopen(&file_actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0) == 0);
    }

    if (child_stdout_descriptor >= 0) {
        if (child_stdout_descriptor != STDOUT_FILENO) {
            configured = configured && (posix_spawn_file_actions_adddup2(&file_actions, child_stdout_descriptor, STDOUT_FILENO) == 0);
        }
    } else {
        configured = configured && (posix_spawn_file_actions_addopen(&file_actions, STDOUT_FILENO, "/dev/null", O_WRONLY, 0) == 0);
    }

    configured = configured && (posix_spawn_file_actions_addopen(&file_actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0) == 0);

    if (close_after_dup_first > STDERR_FILENO) {
        configured = configured && (posix_spawn_file_actions_addclose(&file_actions, close_after_dup_first) == 0);
    }

    if (close_after_dup_second > STDERR_FILENO && close_after_dup_second != close_after_dup_first) {
        configured = configured && (posix_spawn_file_actions_addclose(&file_actions, close_after_dup_second) == 0);
    }

    sigset_t default_signals;
    sigemptyset(&default_signals);
    sigaddset(&default_signals, SIGPIPE);
    sigaddset(&default_signals, SIGWINCH);

    configured = configured && (posix_spawnattr_setsigdefault(&spawn_attributes, &default_signals) == 0);
    configured = configured && (posix_spawnattr_setpgroup(&spawn_attributes, 0) == 0);
    configured = configured && (posix_spawnattr_setflags(&spawn_attributes, POSIX_SPAWN_SETSIGDEF | POSIX_SPAWN_SETPGROUP) == 0);

    int spawn_result = -1;

    if (configured) {
        spawn_result = posix_spawnp(output_process_id, arguments[0], &file_actions, &spawn_attributes, arguments, environ);
    }

    posix_spawnattr_destroy(&spawn_attributes);
    posix_spawn_file_actions_destroy(&file_actions);

    return spawn_result == 0;
}

int posix_compute_remaining_timeout_milliseconds(u64 inactivity_start, u64 total_start) {
    u64 now                  = platform_get_time_milliseconds();
    s64 inactivity_remaining = POSIX_CLIPBOARD_INACTIVITY_TIMEOUT_MILLISECONDS - (s64)(now - inactivity_start);
    s64 total_remaining      = POSIX_CLIPBOARD_TOTAL_TIMEOUT_MILLISECONDS - (s64)(now - total_start);
    s64 remaining            = MIN(inactivity_remaining, total_remaining);

    if (remaining <= 0) return 0;
    if (remaining > INT32_MAX) return INT32_MAX;

    return (int)remaining;
}

bool posix_wait_for_child_process(pid_t child_process_id, int timeout_milliseconds, int *output_status) {
    u64 start_time = platform_get_time_milliseconds();
    int status     = 0;

    for (;;) {
        pid_t wait_result = waitpid(child_process_id, &status, WNOHANG);

        if (wait_result == child_process_id) {
            if (output_status) *output_status = status;
            return true;
        }

        if (wait_result == -1) {
            if (errno == EINTR) continue;
            return false;
        }

        if ((s64)(platform_get_time_milliseconds() - start_time) >= timeout_milliseconds) {
            kill(-child_process_id, SIGKILL);
            kill(child_process_id, SIGKILL);

            while (waitpid(child_process_id, &status, 0) == -1 && errno == EINTR) {
            }

            return false;
        }

        poll(NULL, 0, 5);
    }
}

bool posix_run_clipboard_write_command(char *const arguments[], String text) {
    posix_ignore_broken_pipe_signal();

    int input_pipe[2] = { -1, -1 };

    if (!posix_configure_clipboard_pipe(input_pipe, 1)) {
        return false;
    }

    pid_t child_process_id = -1;

    if (!posix_spawn_process_with_pipes(arguments, input_pipe[0], -1, input_pipe[0], input_pipe[1], &child_process_id)) {
        posix_close_pipe_descriptors(input_pipe);
        return false;
    }

    close(input_pipe[0]);
    input_pipe[0] = -1;

    bool write_succeeded = true;
    int written_offset   = 0;
    u64 total_start      = platform_get_time_milliseconds();
    u64 inactivity_start = total_start;

    while (written_offset < text.count) {
        int timeout_milliseconds = posix_compute_remaining_timeout_milliseconds(inactivity_start, total_start);

        if (timeout_milliseconds <= 0) {
            write_succeeded = false;
            break;
        }

        struct pollfd poll_descriptor = {
            .fd     = input_pipe[1],
            .events = POLLOUT,
        };

        int ready = poll(&poll_descriptor, 1, timeout_milliseconds);

        if (ready < 0) {
            if (errno == EINTR) continue;
            write_succeeded = false;
            break;
        }

        if (ready == 0) {
            write_succeeded = false;
            break;
        }

        if (poll_descriptor.revents & (POLLERR | POLLHUP | POLLNVAL)) {
            write_succeeded = false;
            break;
        }

        ssize_t bytes_written = write(input_pipe[1], text.data + written_offset, (size_t)(text.count - written_offset));

        if (bytes_written > 0) {
            written_offset  += (int)bytes_written;
            inactivity_start = platform_get_time_milliseconds();
            continue;
        }

        if (bytes_written == -1 && (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)) {
            continue;
        }

        write_succeeded = false;
        break;
    }

    close(input_pipe[1]);
    input_pipe[1] = -1;

    int child_status = 0;
    bool waited      = posix_wait_for_child_process(child_process_id, write_succeeded ? POSIX_CLIPBOARD_INACTIVITY_TIMEOUT_MILLISECONDS : 0, &child_status);

    return write_succeeded && waited && WIFEXITED(child_status) && WEXITSTATUS(child_status) == 0;
}

bool posix_run_clipboard_read_command(char *const arguments[], Allocator allocator, String *output_text) {
    int output_pipe[2] = { -1, -1 };

    if (!posix_configure_clipboard_pipe(output_pipe, 0)) {
        return false;
    }

    pid_t child_process_id = -1;

    if (!posix_spawn_process_with_pipes(arguments, -1, output_pipe[1], output_pipe[0], output_pipe[1], &child_process_id)) {
        posix_close_pipe_descriptors(output_pipe);
        return false;
    }

    close(output_pipe[1]);
    output_pipe[1] = -1;

    String result        = string_new_with_allocator(allocator);
    bool read_succeeded  = true;
    u64 total_start      = platform_get_time_milliseconds();
    u64 inactivity_start = total_start;

    for (;;) {
        int timeout_milliseconds = posix_compute_remaining_timeout_milliseconds(inactivity_start, total_start);

        if (timeout_milliseconds <= 0) {
            read_succeeded = false;
            break;
        }

        struct pollfd poll_descriptor = {
            .fd     = output_pipe[0],
            .events = POLLIN,
        };

        int ready = poll(&poll_descriptor, 1, timeout_milliseconds);

        if (ready < 0) {
            if (errno == EINTR) continue;
            read_succeeded = false;
            break;
        }

        if (ready == 0) {
            read_succeeded = false;
            break;
        }

        if (poll_descriptor.revents & (POLLERR | POLLNVAL)) {
            read_succeeded = false;
            break;
        }

        u8 read_buffer[4096];
        ssize_t bytes_read = read(output_pipe[0], read_buffer, sizeof(read_buffer));

        if (bytes_read > 0) {
            if ((s64)result.count + (s64)bytes_read > POSIX_CLIPBOARD_MAXIMUM_READ_BYTES) {
                read_succeeded = false;
                break;
            }

            string_append_bytes(&result, read_buffer, (int)bytes_read);
            inactivity_start = platform_get_time_milliseconds();
            continue;
        }

        if (bytes_read == 0) {
            break;
        }

        if (errno == EINTR) {
            continue;
        }

        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            if (poll_descriptor.revents & POLLHUP) {
                break;
            }

            continue;
        }

        read_succeeded = false;
        break;
    }

    close(output_pipe[0]);
    output_pipe[0] = -1;

    int child_status = 0;
    bool waited      = posix_wait_for_child_process(child_process_id, read_succeeded ? POSIX_CLIPBOARD_INACTIVITY_TIMEOUT_MILLISECONDS : 0, &child_status);

    if (read_succeeded && waited && WIFEXITED(child_status) && WEXITSTATUS(child_status) == 0) {
        *output_text = result;
        return true;
    }

    string_free(&result);

    return false;
}

#if defined(__linux__)
bool posix_is_windows_subsystem_for_linux(void) {
    return posix_has_non_empty_environment_variable("WSL_DISTRO_NAME") || posix_has_non_empty_environment_variable("WSL_INTEROP");
}
#endif

bool platform_clipboard_set_text(String text) {
#if defined(__APPLE__)
    if (posix_find_executable_in_path("pbcopy")) {
        char *arguments[] = { "pbcopy", NULL };
        return posix_run_clipboard_write_command(arguments, text);
    }

    return false;
#elif defined(__linux__) || defined(__OpenBSD__)
    if (posix_has_non_empty_environment_variable("WAYLAND_DISPLAY") && posix_find_executable_in_path("wl-copy")) {
        char *arguments[] = { "wl-copy", NULL };
        if (posix_run_clipboard_write_command(arguments, text)) return true;
    }

    if (posix_has_non_empty_environment_variable("DISPLAY")) {
        if (posix_find_executable_in_path("xclip")) {
            char *arguments[] = { "xclip", "-selection", "clipboard", "-in", NULL };
            if (posix_run_clipboard_write_command(arguments, text)) return true;
        }

        if (posix_find_executable_in_path("xsel")) {
            char *arguments[] = { "xsel", "--clipboard", "--input", NULL };
            if (posix_run_clipboard_write_command(arguments, text)) return true;
        }
    }

#if defined(__linux__)
    if (posix_is_windows_subsystem_for_linux()) {
        if (posix_find_executable_in_path("win32yank.exe")) {
            char *arguments[] = { "win32yank.exe", "-i", "--crlf", NULL };
            if (posix_run_clipboard_write_command(arguments, text)) return true;
        }

        if (posix_find_executable_in_path("clip.exe")) {
            char *arguments[] = { "clip.exe", NULL };
            if (posix_run_clipboard_write_command(arguments, text)) return true;
        }
    }
#endif

    return false;
#else
    UNUSED(text);
    return false;
#endif
}

bool platform_clipboard_get_text(Allocator allocator, String *output_text) {
    if (!output_text) return false;

    *output_text = (String) { 0 };

#if defined(__APPLE__)
    if (posix_find_executable_in_path("pbpaste")) {
        char *arguments[] = { "pbpaste", NULL };
        return posix_run_clipboard_read_command(arguments, allocator, output_text);
    }

    return false;
#elif defined(__linux__) || defined(__OpenBSD__)
    if (posix_has_non_empty_environment_variable("WAYLAND_DISPLAY") && posix_find_executable_in_path("wl-paste")) {
        char *arguments[] = { "wl-paste", "--no-newline", NULL };
        if (posix_run_clipboard_read_command(arguments, allocator, output_text)) return true;
    }

    if (posix_has_non_empty_environment_variable("DISPLAY")) {
        if (posix_find_executable_in_path("xclip")) {
            char *arguments[] = { "xclip", "-selection", "clipboard", "-out", NULL };
            if (posix_run_clipboard_read_command(arguments, allocator, output_text)) return true;
        }

        if (posix_find_executable_in_path("xsel")) {
            char *arguments[] = { "xsel", "--clipboard", "--output", NULL };
            if (posix_run_clipboard_read_command(arguments, allocator, output_text)) return true;
        }
    }

#if defined(__linux__)
    if (posix_is_windows_subsystem_for_linux()) {
        if (posix_find_executable_in_path("win32yank.exe")) {
            char *arguments[] = { "win32yank.exe", "-o", "--lf", NULL };
            if (posix_run_clipboard_read_command(arguments, allocator, output_text)) return true;
        }

        if (posix_find_executable_in_path("powershell.exe")) {
            char *arguments[] = {
                "powershell.exe",
                "-NoProfile",
                "-NonInteractive",
                "-Command",
                "[Console]::OutputEncoding = [System.Text.Encoding]::UTF8; [Console]::Out.Write((Get-Clipboard -Raw))",
                NULL,
            };
            if (posix_run_clipboard_read_command(arguments, allocator, output_text)) return true;
        }
    }
#endif

    return false;
#else
    UNUSED(allocator);
    return false;
#endif
}

bool platform_run_command_capture_stdout(const char *working_directory, char *const arguments[], s64 maximum_bytes, int timeout_milliseconds, Allocator allocator, String *output_stdout, int *output_exit_code) {
    if (output_stdout != NULL) {
        *output_stdout = (String) { 0 };
    }

    if (output_exit_code != NULL) {
        *output_exit_code = -1;
    }

    if (!arguments || !arguments[0] || !output_stdout) {
        return false;
    }

    assert(working_directory == NULL || working_directory[0] == '\0');
    UNUSED(working_directory);

    int output_pipe[2] = { -1, -1 };

    if (!posix_configure_clipboard_pipe(output_pipe, 0)) {
        return false;
    }

    pid_t child_process_id = -1;

    if (!posix_spawn_process_with_pipes(arguments, -1, output_pipe[1], output_pipe[0], output_pipe[1], &child_process_id)) {
        posix_close_pipe_descriptors(output_pipe);
        return false;
    }

    close(output_pipe[1]);
    output_pipe[1] = -1;

    String result       = string_new_with_allocator(allocator);
    bool read_succeeded = true;
    u64 deadline        = platform_get_time_milliseconds() + (u64)MAX(100, timeout_milliseconds);

    for (;;) {
        u64 now = platform_get_time_milliseconds();

        if (now >= deadline) {
            read_succeeded = false;
            break;
        }

        s64 remaining            = (s64)(deadline - now);
        int remaining_timeout    = (remaining > INT32_MAX) ? INT32_MAX : (int)remaining;
        struct pollfd descriptor = {
            .fd     = output_pipe[0],
            .events = POLLIN,
        };

        int ready = poll(&descriptor, 1, remaining_timeout);

        if (ready < 0) {
            if (errno == EINTR) continue;
            read_succeeded = false;
            break;
        }

        if (ready == 0) {
            read_succeeded = false;
            break;
        }

        if (descriptor.revents & (POLLERR | POLLNVAL)) {
            read_succeeded = false;
            break;
        }

        u8 read_buffer[8192];
        ssize_t bytes_read = read(output_pipe[0], read_buffer, sizeof(read_buffer));

        if (bytes_read > 0) {
            if (maximum_bytes >= 0 && (s64)result.count + (s64)bytes_read > maximum_bytes) {
                read_succeeded = false;
                break;
            }

            string_append_bytes(&result, read_buffer, (int)bytes_read);
            continue;
        }

        if (bytes_read == 0) {
            break;
        }

        if (errno == EINTR) {
            continue;
        }

        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            if (descriptor.revents & POLLHUP) {
                break;
            }

            continue;
        }

        read_succeeded = false;
        break;
    }

    close(output_pipe[0]);
    output_pipe[0] = -1;

    int child_status = 0;
    bool waited      = posix_wait_for_child_process(child_process_id, read_succeeded ? 500 : 0, &child_status);

    if (!read_succeeded || !waited || !WIFEXITED(child_status)) {
        if (allocator.procedure == default_allocator.procedure) {
            string_free(&result);
        }

        return false;
    }

    *output_stdout = result;

    if (output_exit_code != NULL) {
        *output_exit_code = WEXITSTATUS(child_status);
    }

    return true;
}

#if defined(__linux__)
#include "inotify_watcher.c"
#elif defined(__APPLE__) || defined(__OpenBSD__)
#include "kqueue_watcher.c"
#endif
