#include <sys/event.h>
#include <sys/types.h>

typedef struct kqueue_watched_directory {
    int file_descriptor;
    String directory_path;
    u64 device_id;
    u64 inode_number;
} Kqueue_Watched_Directory;

ARRAY_OF(Kqueue_Watched_Directory, kqueue_watched_directory, Kqueue_Watched_Directory)

typedef struct kqueue_watched_file {
    int file_descriptor;
    String path;
    u64 device_id;
    u64 inode_number;
} Kqueue_Watched_File;

ARRAY_OF(Kqueue_Watched_File, kqueue_watched_file, Kqueue_Watched_File)

struct file_watcher_state {
    int file_descriptor;
    bool event_ready;
    Array_Kqueue_Watched_Directory watched_directories;
    Array_Kqueue_Watched_File watched_files;
};

#define kqueue_file_descriptor          (active_editor_context->file_watcher_state->file_descriptor)
#define kqueue_file_watcher_event_ready (active_editor_context->file_watcher_state->event_ready)
#define kqueue_watched_directories      (active_editor_context->file_watcher_state->watched_directories)
#define kqueue_watched_files            (active_editor_context->file_watcher_state->watched_files)

void platform_file_watcher_reset_state(File_Watcher_State *state) {
    if (!state) return;

    *state                 = (File_Watcher_State) { 0 };
    state->file_descriptor = -1;
}

int posix_file_watcher_get_poll_descriptor(void) {
    return kqueue_file_descriptor;
}

void posix_file_watcher_mark_event_ready(void) {
    kqueue_file_watcher_event_ready = true;
}

String kqueue_extract_parent_directory(String path) {
    while (path.count >= 2 && path.data[0] == '.' && path.data[1] == '/') {
        path = slice(path, 2, path.count - 2);
    }

    int last_slash = -1;

    for (int i = path.count - 1; i >= 0; i--) {
        if (path.data[i] == '/') {
            last_slash = i;
            break;
        }
    }

    if (last_slash == -1) return string_from_constant_cstring(".");
    if (last_slash == 0)  return string_from_constant_cstring("/");

    return slice(path, 0, last_slash);
}

bool kqueue_register_vnode(int target_file_descriptor, unsigned int filter_flags) {
    if (kqueue_file_descriptor < 0 || target_file_descriptor < 0) return false;

    struct kevent change;

    EV_SET(&change, (uintptr_t)target_file_descriptor, EVFILT_VNODE, EV_ADD | EV_ENABLE | EV_CLEAR, filter_flags, 0, NULL);

    for (;;) {
        if (kevent(kqueue_file_descriptor, &change, 1, NULL, 0, NULL) == 0) {
            return true;
        }

        if (errno == EINTR) continue;

        return false;
    }
}

void kqueue_append_unique_string(Array_String *array, String value) {
    for (int i = 0; i < array->count; i++) {
        if (posix_strings_equal(array->data[i], value)) {
            return;
        }
    }

    array_string_add(array, value);
}

int kqueue_open_path_retrying(const char *path, int open_flags) {
    int file_descriptor = -1;

    do {
        file_descriptor = open(path, open_flags);
    } while (file_descriptor == -1 && errno == EINTR);

    return file_descriptor;
}

void platform_file_watcher_initialize(void) {
    if (!active_editor_context->enable_file_watcher) return;
    if (kqueue_file_descriptor >= 0) return;

    kqueue_file_descriptor          = kqueue();
    kqueue_file_watcher_event_ready = false;

    if (kqueue_file_descriptor >= 0) {
        int descriptor_flags = fcntl(kqueue_file_descriptor, F_GETFD, 0);

        if (descriptor_flags >= 0) {
            fcntl(kqueue_file_descriptor, F_SETFD, descriptor_flags | FD_CLOEXEC);
        }
    }
}

void platform_file_watcher_shutdown(void) {
    for (int i = 0; i < kqueue_watched_directories.count; i++) {
        if (kqueue_watched_directories.data[i].file_descriptor >= 0) {
            close(kqueue_watched_directories.data[i].file_descriptor);
        }

        string_free(&kqueue_watched_directories.data[i].directory_path);
    }

    array_kqueue_watched_directory_free(&kqueue_watched_directories);

    for (int i = 0; i < kqueue_watched_files.count; i++) {
        if (kqueue_watched_files.data[i].file_descriptor >= 0) {
            close(kqueue_watched_files.data[i].file_descriptor);
        }

        string_free(&kqueue_watched_files.data[i].path);
    }

    array_kqueue_watched_file_free(&kqueue_watched_files);

    if (kqueue_file_descriptor >= 0) {
        close(kqueue_file_descriptor);
        kqueue_file_descriptor = -1;
    }

    kqueue_file_watcher_event_ready = false;
}

void platform_file_watcher_sync_paths(const String *paths, int path_count) {
    if (kqueue_file_descriptor < 0) return;

#ifdef O_EVTONLY
    int directory_open_flags = O_EVTONLY | O_CLOEXEC;
    int file_open_flags      = O_EVTONLY | O_CLOEXEC;
#else
    int directory_open_flags = O_RDONLY | O_CLOEXEC | O_DIRECTORY | O_NONBLOCK;
    int file_open_flags      = O_RDONLY | O_CLOEXEC | O_NONBLOCK;
#endif

    Array_String desired_directories = array_string_new_with_allocator(temporary_allocator);
    Array_String desired_files       = array_string_new_with_allocator(temporary_allocator);

    for (int i = 0; i < path_count; i++) {
        if (paths[i].count <= 0) continue;

        kqueue_append_unique_string(&desired_files, paths[i]);
        kqueue_append_unique_string(&desired_directories, kqueue_extract_parent_directory(paths[i]));

        char *path_cstring = to_cstring_with_allocator(paths[i], temporary_allocator);

        if (platform_is_symbolic_link(path_cstring)) {
            String resolved_target = platform_resolve_canonical_path(paths[i], temporary_allocator);

            if (resolved_target.count > 0 && !posix_strings_equal(resolved_target, paths[i])) {
                kqueue_append_unique_string(&desired_files, resolved_target);
                kqueue_append_unique_string(&desired_directories, kqueue_extract_parent_directory(resolved_target));
            }
        }
    }

    for (int i = kqueue_watched_directories.count - 1; i >= 0; i--) {
        Kqueue_Watched_Directory *entry = &kqueue_watched_directories.data[i];
        bool keep                       = false;

        for (int directory_index = 0; directory_index < desired_directories.count; directory_index++) {
            if (!posix_strings_equal(entry->directory_path, desired_directories.data[directory_index])) {
                continue;
            }

            char *directory_cstring             = to_cstring_with_allocator(entry->directory_path, temporary_allocator);
            Platform_File_Info file_information = platform_get_file_info(directory_cstring);

            if (file_information.exists && file_information.device_id == entry->device_id && file_information.inode_number == entry->inode_number) {
                keep = true;
            }

            break;
        }

        if (!keep) {
            if (entry->file_descriptor >= 0) {
                close(entry->file_descriptor);
            }

            string_free(&entry->directory_path);
            array_kqueue_watched_directory_remove(&kqueue_watched_directories, i);
        }
    }

    for (int directory_index = 0; directory_index < desired_directories.count; directory_index++) {
        String directory_path = desired_directories.data[directory_index];
        bool already_watched  = false;

        for (int i = 0; i < kqueue_watched_directories.count; i++) {
            if (posix_strings_equal(kqueue_watched_directories.data[i].directory_path, directory_path)) {
                already_watched = true;
                break;
            }
        }

        if (already_watched) continue;

        char *directory_cstring = to_cstring_with_allocator(directory_path, temporary_allocator);
        int file_descriptor     = kqueue_open_path_retrying(directory_cstring, directory_open_flags);

        if (file_descriptor < 0) continue;

        struct stat file_status;

        if (fstat(file_descriptor, &file_status) != 0 || S_ISDIR(file_status.st_mode) == 0) {
            close(file_descriptor);
            continue;
        }

        if (!kqueue_register_vnode(file_descriptor, NOTE_WRITE | NOTE_RENAME | NOTE_DELETE | NOTE_EXTEND | NOTE_REVOKE)) {
            close(file_descriptor);
            continue;
        }

        array_kqueue_watched_directory_add(&kqueue_watched_directories, (Kqueue_Watched_Directory) {
            .file_descriptor = file_descriptor,
            .directory_path  = string_clone(directory_path),
            .device_id       = (u64)file_status.st_dev,
            .inode_number    = (u64)file_status.st_ino,
        });
    }

    for (int i = kqueue_watched_files.count - 1; i >= 0; i--) {
        Kqueue_Watched_File *entry = &kqueue_watched_files.data[i];
        bool keep                  = false;

        for (int file_index = 0; file_index < desired_files.count; file_index++) {
            if (!posix_strings_equal(entry->path, desired_files.data[file_index])) {
                continue;
            }

            char *file_cstring                  = to_cstring_with_allocator(entry->path, temporary_allocator);
            Platform_File_Info file_information = platform_get_file_info(file_cstring);

            if (file_information.exists && file_information.device_id == entry->device_id && file_information.inode_number == entry->inode_number) {
                keep = true;
            }

            break;
        }

        if (!keep) {
            if (entry->file_descriptor >= 0) {
                close(entry->file_descriptor);
            }

            string_free(&entry->path);
            array_kqueue_watched_file_remove(&kqueue_watched_files, i);
        }
    }

    for (int file_index = 0; file_index < desired_files.count; file_index++) {
        String file_path     = desired_files.data[file_index];
        bool already_watched = false;

        for (int i = 0; i < kqueue_watched_files.count; i++) {
            if (posix_strings_equal(kqueue_watched_files.data[i].path, file_path)) {
                already_watched = true;
                break;
            }
        }

        if (already_watched) continue;

        char *file_cstring  = to_cstring_with_allocator(file_path, temporary_allocator);
        int file_descriptor = kqueue_open_path_retrying(file_cstring, file_open_flags);

        if (file_descriptor < 0) continue;

        struct stat file_status;

        if (fstat(file_descriptor, &file_status) != 0 || S_ISREG(file_status.st_mode) == 0) {
            close(file_descriptor);
            continue;
        }

        if (!kqueue_register_vnode(file_descriptor, NOTE_DELETE | NOTE_WRITE | NOTE_EXTEND | NOTE_ATTRIB | NOTE_RENAME | NOTE_REVOKE)) {
            close(file_descriptor);
            continue;
        }

        array_kqueue_watched_file_add(&kqueue_watched_files, (Kqueue_Watched_File) {
            .file_descriptor = file_descriptor,
            .path            = string_clone(file_path),
            .device_id       = (u64)file_status.st_dev,
            .inode_number    = (u64)file_status.st_ino,
        });
    }
}

bool platform_file_watcher_has_pending_events(void) {
    if (kqueue_file_watcher_event_ready) {
        return true;
    }

    if (kqueue_file_descriptor < 0) {
        return false;
    }

    struct pollfd poll_descriptor = {
        .fd     = kqueue_file_descriptor,
        .events = POLLIN,
    };

    if (poll(&poll_descriptor, 1, 0) > 0 && (poll_descriptor.revents & POLLIN) != 0) {
        kqueue_file_watcher_event_ready = true;
        return true;
    }

    return false;
}

bool platform_file_watcher_consume_events(void) {
    kqueue_file_watcher_event_ready = false;

    if (kqueue_file_descriptor < 0) return false;

    struct timespec zero_timeout = { 0, 0 };
    struct kevent   events[64];
    bool            had_events   = false;

    for (;;) {
        int event_count = kevent(kqueue_file_descriptor, NULL, 0, events, 64, &zero_timeout);

        if (event_count > 0) {
            had_events = true;
            continue;
        }

        if (event_count == -1 && errno == EINTR) {
            continue;
        }

        break;
    }

    return had_events;
}

bool platform_file_watcher_is_watching(void) {
    return kqueue_file_descriptor >= 0 && (kqueue_watched_files.count > 0 || kqueue_watched_directories.count > 0);
}
