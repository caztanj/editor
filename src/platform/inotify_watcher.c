#include <sys/inotify.h>

typedef struct inotify_directory_watch {
    int watch_descriptor;
    String canonical_directory;
} Inotify_Directory_Watch;

ARRAY_OF(Inotify_Directory_Watch, inotify_directory_watch, Inotify_Directory_Watch)

typedef struct inotify_watched_file {
    int watch_descriptor;
    String basename;
} Inotify_Watched_File;

ARRAY_OF(Inotify_Watched_File, inotify_watched_file, Inotify_Watched_File)

typedef struct inotify_pending_file {
    int directory_index;
    String basename;
} Inotify_Pending_File;

ARRAY_OF(Inotify_Pending_File, inotify_pending_file, Inotify_Pending_File)

struct file_watcher_state {
    int file_descriptor;
    bool event_ready;
    Array_Inotify_Directory_Watch directory_watches;
    Array_Inotify_Watched_File watched_files;
    Array_Int removed_watch_descriptors;
};

#define inotify_file_descriptor           (active_editor_context->file_watcher_state->file_descriptor)
#define inotify_file_watcher_event_ready  (active_editor_context->file_watcher_state->event_ready)
#define inotify_directory_watches         (active_editor_context->file_watcher_state->directory_watches)
#define inotify_watched_files             (active_editor_context->file_watcher_state->watched_files)
#define inotify_removed_watch_descriptors (active_editor_context->file_watcher_state->removed_watch_descriptors)

void platform_file_watcher_reset_state(File_Watcher_State *state) {
    if (!state) return;

    *state                 = (File_Watcher_State) { 0 };
    state->file_descriptor = -1;
}

int posix_file_watcher_get_poll_descriptor(void) {
    return inotify_file_descriptor;
}

void posix_file_watcher_mark_event_ready(void) {
    inotify_file_watcher_event_ready = true;
}

void inotify_split_parent_and_basename(String path, String *output_parent, String *output_basename) {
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

    if (last_slash == -1) {
        *output_parent   = string_from_constant_cstring(".");
        *output_basename = path;
    } else if (last_slash == 0) {
        *output_parent   = string_from_constant_cstring("/");
        *output_basename = slice(path, 1, path.count - 1);
    } else {
        *output_parent   = slice(path, 0, last_slash);
        *output_basename = slice(path, last_slash + 1, path.count - last_slash - 1);
    }
}

void inotify_clear_watched_files(void) {
    for (int i = 0; i < inotify_watched_files.count; i++) {
        string_free(&inotify_watched_files.data[i].basename);
    }

    inotify_watched_files.count = 0;
}

void platform_file_watcher_initialize(void) {
    if (!active_editor_context->enable_file_watcher) return;
    if (inotify_file_descriptor >= 0) return;

    inotify_file_descriptor          = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    inotify_file_watcher_event_ready = false;
}

void platform_file_watcher_shutdown(void) {
    if (inotify_file_descriptor >= 0) {
        for (int i = 0; i < inotify_directory_watches.count; i++) {
            inotify_rm_watch(inotify_file_descriptor, inotify_directory_watches.data[i].watch_descriptor);
        }

        close(inotify_file_descriptor);
        inotify_file_descriptor = -1;
    }

    for (int i = 0; i < inotify_directory_watches.count; i++) {
        string_free(&inotify_directory_watches.data[i].canonical_directory);
    }

    array_inotify_directory_watch_free(&inotify_directory_watches);

    inotify_clear_watched_files();
    array_inotify_watched_file_free(&inotify_watched_files);
    array_int_free(&inotify_removed_watch_descriptors);

    inotify_file_watcher_event_ready = false;
}

void inotify_append_desired_target(String file_path, Array_String *desired_directories, Array_Inotify_Pending_File *pending_files) {
    String raw_parent = { 0 };
    String basename   = { 0 };

    inotify_split_parent_and_basename(file_path, &raw_parent, &basename);

    if (basename.count <= 0) return;

    String canonical_parent = platform_resolve_canonical_path(raw_parent, temporary_allocator);

    if (canonical_parent.count <= 0) {
        canonical_parent = raw_parent;
    }

    int directory_index = -1;

    for (int i = 0; i < desired_directories->count; i++) {
        if (posix_strings_equal(desired_directories->data[i], canonical_parent)) {
            directory_index = i;
            break;
        }
    }

    if (directory_index < 0) {
        directory_index = desired_directories->count;
        array_string_add(desired_directories, canonical_parent);
    }

    array_inotify_pending_file_add(pending_files, (Inotify_Pending_File) {
        .directory_index = directory_index,
        .basename        = basename,
    });
}

void platform_file_watcher_sync_paths(const String *paths, int path_count) {
    if (inotify_file_descriptor < 0) return;

    inotify_clear_watched_files();

    Array_String desired_directories         = array_string_new_with_allocator(temporary_allocator);
    Array_Inotify_Pending_File pending_files = array_inotify_pending_file_new_with_allocator(temporary_allocator);

    for (int i = 0; i < path_count; i++) {
        if (paths[i].count <= 0) continue;

        inotify_append_desired_target(paths[i], &desired_directories, &pending_files);

        char *path_cstring = to_cstring_with_allocator(paths[i], temporary_allocator);

        if (platform_is_symbolic_link(path_cstring)) {
            String resolved_target = platform_resolve_canonical_path(paths[i], temporary_allocator);

            if (resolved_target.count > 0 && !posix_strings_equal(resolved_target, paths[i])) {
                inotify_append_desired_target(resolved_target, &desired_directories, &pending_files);
            }
        }
    }

    int *desired_watch_descriptors = NULL;

    if (desired_directories.count > 0) {
        desired_watch_descriptors = memory_allocate_uninitialized(temporary_allocator, (s64)desired_directories.count * (s64)sizeof(int));
    }

    u32 watch_mask = IN_CLOSE_WRITE | IN_MODIFY | IN_MOVED_TO | IN_MOVED_FROM | IN_DELETE | IN_CREATE | IN_ATTRIB | IN_DELETE_SELF | IN_MOVE_SELF;

    for (int directory_index = 0; directory_index < desired_directories.count; directory_index++) {
        String canonical_directory = desired_directories.data[directory_index];
        int watch_descriptor       = -1;

        for (int i = 0; i < inotify_directory_watches.count; i++) {
            if (posix_strings_equal(inotify_directory_watches.data[i].canonical_directory, canonical_directory)) {
                watch_descriptor = inotify_directory_watches.data[i].watch_descriptor;
                break;
            }
        }

        if (watch_descriptor >= 0) {
            desired_watch_descriptors[directory_index] = watch_descriptor;
            continue;
        }

        char *directory_cstring = to_cstring_with_allocator(canonical_directory, temporary_allocator);
        watch_descriptor        = inotify_add_watch(inotify_file_descriptor, directory_cstring, watch_mask);

        desired_watch_descriptors[directory_index] = watch_descriptor;

        if (watch_descriptor < 0) continue;

        bool descriptor_exists = false;

        for (int i = 0; i < inotify_directory_watches.count; i++) {
            if (inotify_directory_watches.data[i].watch_descriptor == watch_descriptor) {
                descriptor_exists = true;
                break;
            }
        }

        if (!descriptor_exists) {
            array_inotify_directory_watch_add(&inotify_directory_watches, (Inotify_Directory_Watch) {
                .watch_descriptor    = watch_descriptor,
                .canonical_directory = string_clone(canonical_directory),
            });
        }
    }

    for (int i = inotify_directory_watches.count - 1; i >= 0; i--) {
        int watch_descriptor = inotify_directory_watches.data[i].watch_descriptor;
        bool still_needed    = false;

        for (int directory_index = 0; directory_index < desired_directories.count; directory_index++) {
            if (desired_watch_descriptors[directory_index] == watch_descriptor) {
                still_needed = true;
                break;
            }
        }

        if (!still_needed) {
            inotify_rm_watch(inotify_file_descriptor, watch_descriptor);
            array_int_add(&inotify_removed_watch_descriptors, watch_descriptor);
            string_free(&inotify_directory_watches.data[i].canonical_directory);
            array_inotify_directory_watch_remove(&inotify_directory_watches, i);
        }
    }

    for (int pending_index = 0; pending_index < pending_files.count; pending_index++) {
        Inotify_Pending_File *pending = &pending_files.data[pending_index];
        int watch_descriptor          = desired_watch_descriptors[pending->directory_index];

        if (watch_descriptor < 0) continue;

        bool already_watched = false;

        for (int i = 0; i < inotify_watched_files.count; i++) {
            Inotify_Watched_File *existing = &inotify_watched_files.data[i];

            if (existing->watch_descriptor == watch_descriptor && posix_strings_equal(existing->basename, pending->basename)) {
                already_watched = true;
                break;
            }
        }

        if (!already_watched) {
            array_inotify_watched_file_add(&inotify_watched_files, (Inotify_Watched_File) {
                .watch_descriptor = watch_descriptor,
                .basename         = string_clone(pending->basename),
            });
        }
    }
}

bool platform_file_watcher_has_pending_events(void) {
    if (inotify_file_watcher_event_ready) {
        return true;
    }

    if (inotify_file_descriptor < 0) {
        return false;
    }

    struct pollfd poll_descriptor = {
        .fd     = inotify_file_descriptor,
        .events = POLLIN,
    };

    if (poll(&poll_descriptor, 1, 0) > 0 && (poll_descriptor.revents & POLLIN) != 0) {
        inotify_file_watcher_event_ready = true;
        return true;
    }

    return false;
}

bool platform_file_watcher_consume_events(void) {
    inotify_file_watcher_event_ready = false;

    if (inotify_file_descriptor < 0) return false;

    bool relevant = false;
    _Alignas(struct inotify_event) u8 event_buffer[4096];

    for (;;) {
        ssize_t bytes_read = read(inotify_file_descriptor, event_buffer, sizeof(event_buffer));

        if (bytes_read <= 0) {
            if (bytes_read == -1 && errno == EINTR) continue;
            break;
        }

        ssize_t offset = 0;

        while (offset < bytes_read) {
            const struct inotify_event *event = (const struct inotify_event *)(const void *)(event_buffer + offset);

            if ((event->mask & IN_IGNORED) != 0) {
                bool self_removed = false;

                for (int i = inotify_removed_watch_descriptors.count - 1; i >= 0; i--) {
                    if (inotify_removed_watch_descriptors.data[i] == event->wd) {
                        array_int_remove(&inotify_removed_watch_descriptors, i);
                        self_removed = true;
                        break;
                    }
                }

                for (int i = inotify_directory_watches.count - 1; i >= 0; i--) {
                    if (inotify_directory_watches.data[i].watch_descriptor == event->wd) {
                        string_free(&inotify_directory_watches.data[i].canonical_directory);
                        array_inotify_directory_watch_remove(&inotify_directory_watches, i);
                    }
                }

                if (!self_removed) {
                    relevant = true;
                }
            } else if ((event->mask & (IN_Q_OVERFLOW | IN_DELETE_SELF | IN_MOVE_SELF)) != 0) {
                relevant = true;
            } else if (event->len > 0) {
                int name_length = (int)strlen(event->name);

                for (int i = 0; i < inotify_watched_files.count; i++) {
                    Inotify_Watched_File *watched = &inotify_watched_files.data[i];

                    if (watched->watch_descriptor == event->wd && watched->basename.count == name_length && memcmp(watched->basename.data, event->name, (size_t)name_length) == 0) {
                        relevant = true;
                        break;
                    }
                }
            }

            offset += (ssize_t)(sizeof(struct inotify_event) + event->len);
        }
    }

    return relevant;
}

bool platform_file_watcher_is_watching(void) {
    return inotify_file_descriptor >= 0 && inotify_watched_files.count > 0;
}
