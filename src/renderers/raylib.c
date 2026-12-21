#include <math.h>

#define MOUSE_BUTTON_LEFT   RAYLIB_MOUSE_BUTTON_LEFT
#define MOUSE_BUTTON_RIGHT  RAYLIB_MOUSE_BUTTON_RIGHT
#define MOUSE_BUTTON_MIDDLE RAYLIB_MOUSE_BUTTON_MIDDLE
#include <raylib.h>
#undef MOUSE_BUTTON_LEFT
#undef MOUSE_BUTTON_RIGHT
#undef MOUSE_BUTTON_MIDDLE

#define RAYLIB_EVENT_QUEUE_CAPACITY      128
#define RAYLIB_BASE_FONT_SIZE            18
#define RAYLIB_MAXIMUM_FONT_CODEPOINTS   4096
#define RAYLIB_WIDE_CONTINUATION_CODEPOINT (-1)
#define RAYLIB_MAXIMUM_COMBINING_MARKS   3
#define RAYLIB_BUTTON_MASK_LEFT          (1u << 0)
#define RAYLIB_BUTTON_MASK_MIDDLE        (1u << 1)
#define RAYLIB_BUTTON_MASK_RIGHT         (1u << 2)

#if defined(__APPLE__)
void raylib_macos_prepare_before_init(void);
void raylib_macos_after_init(void);
void raylib_macos_before_close_window(void);
void raylib_macos_after_close_window(void);
#endif

typedef struct raylib_cell {
    int codepoint;
    int combining_codepoints[RAYLIB_MAXIMUM_COMBINING_MARKS];
    u8 combining_count;
    u8 style;
    u8 background_style;
    bool has_background_style;
    bool line_highlighted;
} Raylib_Cell;

typedef struct raylib_surface {
    Raylib_Cell *cells;
    int width;
    int height;
    Surface_Clip_Rect clip;
    int cursor_x;
    int cursor_y;
    bool cursor_visible;
} Raylib_Surface;

typedef struct raylib_font_glyph_cache {
    int ascii_indices[128];
    int *hash_keys;
    int *hash_values;
    int hash_capacity;
    bool initialized;
} Raylib_Font_Glyph_Cache;

typedef struct raylib_codepoint_set {
    int *keys;
    int capacity;
    int count;
} Raylib_Codepoint_Set;

Font raylib_font                         = { 0 };
Font raylib_bold_font                    = { 0 };
Raylib_Font_Glyph_Cache raylib_font_glyph_cache      = { 0 };
Raylib_Font_Glyph_Cache raylib_bold_font_glyph_cache = { 0 };
bool raylib_has_custom_font              = false;
bool raylib_has_bold_font                = false;
int  raylib_configured_font_size         = RAYLIB_BASE_FONT_SIZE;
int  raylib_font_size                    = RAYLIB_BASE_FONT_SIZE;
int  raylib_raster_font_size             = RAYLIB_BASE_FONT_SIZE;
int  raylib_cell_width                   = 10;
int  raylib_cell_height                  = 22;
float raylib_display_scale               = 1.0f;
float raylib_framebuffer_scale           = 1.0f;
float raylib_logical_scale               = 1.0f;
float raylib_font_optical_center_y       = 0.0f;
float raylib_bold_font_optical_center_y  = 0.0f;

Array_Int raylib_extra_codepoints        = { 0 };
Array_Int raylib_missing_codepoints      = { 0 };
Array_Int raylib_pending_codepoints      = { 0 };
Raylib_Codepoint_Set raylib_extra_codepoint_set   = { 0 };
Raylib_Codepoint_Set raylib_missing_codepoint_set = { 0 };
Raylib_Codepoint_Set raylib_pending_codepoint_set = { 0 };
bool raylib_needs_font_reload            = false;
bool raylib_needs_redraw_after_font_reload = false;

Raylib_Cell *raylib_persistent_base_cells                = NULL;
Theme_Resolved_Style *raylib_persistent_base_resolved    = NULL;
int raylib_persistent_base_capacity                      = 0;
Raylib_Cell *raylib_persistent_panel_cells               = NULL;
Theme_Resolved_Style *raylib_persistent_panel_resolved   = NULL;
int raylib_persistent_panel_capacity                     = 0;
Theme_Resolved_Style *raylib_persistent_region_resolved  = NULL;
int raylib_persistent_region_resolved_capacity           = 0;

bool raylib_close_requested              = false;
int  raylib_previous_screen_width        = 0;
int  raylib_previous_screen_height       = 0;
int  raylib_previous_viewport_width      = 0;
int  raylib_previous_viewport_height     = 0;
u8   raylib_held_buttons_mask            = 0;
Mouse_Button raylib_primary_drag_button  = MOUSE_BUTTON_NONE;
int  raylib_last_mouse_cell_x       = -1;
int  raylib_last_mouse_cell_y       = -1;
int  raylib_last_mouse_pixel_x      = -1;
int  raylib_last_mouse_pixel_y      = -1;
float raylib_last_mouse_position_x  = -1.0f;
float raylib_last_mouse_position_y  = -1.0f;
int  raylib_last_hover_mouse_x      = -1;
int  raylib_last_hover_mouse_y      = -1;
bool raylib_was_hovering_dialog              = false;
bool raylib_was_hovering_editor_scrollbar    = false;
bool raylib_dragging_editor_text             = false;
int  raylib_current_mouse_cursor             = MOUSE_CURSOR_DEFAULT;
bool raylib_previous_window_minimized        = false;
u64  raylib_last_animation_poll_milliseconds = 0;
u64  raylib_last_drag_autoscroll_milliseconds = 0;

bool raylib_has_native_wakeup = false;

#if defined(__linux__) || defined(__APPLE__) || defined(__OpenBSD__)
extern void glfwPostEmptyEvent(void);

Platform_Thread *raylib_file_watcher_wakeup_thread = NULL;
int raylib_file_watcher_stop_pipe[2]               = { -1, -1 };
atomic_bool raylib_file_watcher_wakeup_stop        = false;

void raylib_post_native_empty_event(void) {
    if (atomic_load(&raylib_file_watcher_wakeup_stop)) return;

    glfwPostEmptyEvent();
}

void raylib_file_watcher_wakeup_thread_procedure(void *user_data) {
    Editor_Context *context = (Editor_Context *)user_data;

    if (!context) return;

    Editor_Context *previous_context = active_editor_context;
    active_editor_context            = context;

    while (!atomic_load(&raylib_file_watcher_wakeup_stop)) {
        struct pollfd poll_descriptors[3];
        nfds_t poll_count = 0;
        int stop_index    = -1;
        int watcher_index = -1;
        int wakeup_index  = -1;

        if (raylib_file_watcher_stop_pipe[0] >= 0) {
            stop_index = (int)poll_count;

            poll_descriptors[poll_count++] = (struct pollfd) {
                .fd     = raylib_file_watcher_stop_pipe[0],
                .events = POLLIN,
            };
        }

        int watcher_descriptor = platform_file_watcher_get_poll_descriptor();

        if (watcher_descriptor >= 0) {
            watcher_index = (int)poll_count;

            poll_descriptors[poll_count++] = (struct pollfd) {
                .fd     = watcher_descriptor,
                .events = POLLIN,
            };
        }

        int wakeup_descriptor = platform_wakeup_get_poll_descriptor();

        if (wakeup_descriptor >= 0) {
            wakeup_index = (int)poll_count;

            poll_descriptors[poll_count++] = (struct pollfd) {
                .fd     = wakeup_descriptor,
                .events = POLLIN,
            };
        }

        if (poll_count == 0) break;

        int ready = poll(poll_descriptors, poll_count, -1);

        if (atomic_load(&raylib_file_watcher_wakeup_stop)) break;
        if (ready <= 0) continue;

        if (stop_index >= 0 && (poll_descriptors[stop_index].revents & (POLLIN | POLLERR | POLLHUP)) != 0) {
            break;
        }

        bool posted_wakeup        = false;
        int cooldown_milliseconds = 0;

        if (wakeup_index >= 0) {
            short wakeup_returned_events = poll_descriptors[wakeup_index].revents;

            if ((wakeup_returned_events & POLLIN) != 0) {
                raylib_post_native_empty_event();
                posted_wakeup = true;
            }

            if ((wakeup_returned_events & (POLLIN | POLLERR | POLLHUP | POLLNVAL)) != 0) {
                cooldown_milliseconds = 8;
            }
        }

        if (watcher_index >= 0) {
            short watcher_returned_events = poll_descriptors[watcher_index].revents;

            if (!posted_wakeup && (watcher_returned_events & POLLIN) != 0) {
                raylib_post_native_empty_event();
            }

            if ((watcher_returned_events & (POLLIN | POLLERR | POLLHUP | POLLNVAL)) != 0) {
                cooldown_milliseconds = 250;
            }
        }

        if (cooldown_milliseconds > 0 && raylib_file_watcher_stop_pipe[0] >= 0) {
            struct pollfd cooldown_poll = {
                .fd     = raylib_file_watcher_stop_pipe[0],
                .events = POLLIN,
            };

            (void)poll(&cooldown_poll, 1, cooldown_milliseconds);
        }
    }

    active_editor_context = previous_context;
}

void raylib_shutdown_native_wakeup(void) {
    raylib_has_native_wakeup = false;

    atomic_store(&raylib_file_watcher_wakeup_stop, true);

    if (raylib_file_watcher_stop_pipe[1] >= 0) {
        u8 stop_marker  = 1;
        ssize_t written = write(raylib_file_watcher_stop_pipe[1], &stop_marker, 1);

        UNUSED(written);
    }

    if (raylib_file_watcher_wakeup_thread != NULL) {
        platform_thread_join(raylib_file_watcher_wakeup_thread);
        raylib_file_watcher_wakeup_thread = NULL;
    }

    for (int i = 0; i < 2; i++) {
        if (raylib_file_watcher_stop_pipe[i] >= 0) {
            close(raylib_file_watcher_stop_pipe[i]);
            raylib_file_watcher_stop_pipe[i] = -1;
        }
    }
}

void raylib_initialize_native_wakeup(void) {
    raylib_shutdown_native_wakeup();

    if (!active_editor_context) return;

    if (platform_file_watcher_get_poll_descriptor() < 0 && platform_wakeup_get_poll_descriptor() < 0) return;

    if (pipe(raylib_file_watcher_stop_pipe) != 0) {
        raylib_file_watcher_stop_pipe[0] = -1;
        raylib_file_watcher_stop_pipe[1] = -1;
        return;
    }

    for (int i = 0; i < 2; i++) {
        int file_descriptor  = raylib_file_watcher_stop_pipe[i];
        int status_flags     = fcntl(file_descriptor, F_GETFL, 0);
        int descriptor_flags = fcntl(file_descriptor, F_GETFD, 0);

        if (status_flags >= 0) {
            fcntl(file_descriptor, F_SETFL, status_flags | O_NONBLOCK);
        }

        if (descriptor_flags >= 0) {
            fcntl(file_descriptor, F_SETFD, descriptor_flags | FD_CLOEXEC);
        }
    }

    atomic_store(&raylib_file_watcher_wakeup_stop, false);

    raylib_has_native_wakeup          = true;
    raylib_file_watcher_wakeup_thread = platform_thread_create(raylib_file_watcher_wakeup_thread_procedure, active_editor_context);
}
#else
void raylib_initialize_native_wakeup(void) {
    raylib_has_native_wakeup = false;
}

void raylib_shutdown_native_wakeup(void) {
    raylib_has_native_wakeup = false;
}
#endif

void raylib_set_mouse_cursor(int cursor) {
    if (!IsWindowReady() || cursor == raylib_current_mouse_cursor) return;

    SetMouseCursor(cursor);
    raylib_current_mouse_cursor = cursor;
}

Input_Event raylib_event_queue[RAYLIB_EVENT_QUEUE_CAPACITY];
int raylib_event_queue_head  = 0;
int raylib_event_queue_count = 0;

void raylib_clear_event_queue(void) {
    for (int i = 0; i < raylib_event_queue_count; i++) {
        int slot_index     = (raylib_event_queue_head + i) % RAYLIB_EVENT_QUEUE_CAPACITY;
        Input_Event *event = &raylib_event_queue[slot_index];

        if (event->kind == INPUT_EVENT_PASTE) {
            string_free(&event->pasted_text);
        }
    }

    raylib_event_queue_head  = 0;
    raylib_event_queue_count = 0;
}

void raylib_enqueue_event(Input_Event event) {
    if (raylib_event_queue_count >= RAYLIB_EVENT_QUEUE_CAPACITY) {
        if (event.kind == INPUT_EVENT_PASTE) {
            string_free(&event.pasted_text);
        }

        return;
    }

    int tail_index                 = (raylib_event_queue_head + raylib_event_queue_count) % RAYLIB_EVENT_QUEUE_CAPACITY;
    raylib_event_queue[tail_index] = event;
    raylib_event_queue_count      += 1;
}

bool raylib_dequeue_event(Input_Event *output_event) {
    if (raylib_event_queue_count <= 0) return false;

    *output_event           = raylib_event_queue[raylib_event_queue_head];
    raylib_event_queue_head = (raylib_event_queue_head + 1) % RAYLIB_EVENT_QUEUE_CAPACITY;
    raylib_event_queue_count -= 1;

    return true;
}

void raylib_enqueue_key_event(int key) {
    if (key == 0) return;

    raylib_enqueue_event((Input_Event) {
        .kind = INPUT_EVENT_KEY,
        .key  = key,
    });
}

void raylib_enqueue_hover_event_deduplicated(void) {
    for (int i = 0; i < raylib_event_queue_count; i++) {
        int slot_index = (raylib_event_queue_head + i) % RAYLIB_EVENT_QUEUE_CAPACITY;

        if (raylib_event_queue[slot_index].kind == INPUT_EVENT_HOVER) {
            return;
        }
    }

    raylib_enqueue_event((Input_Event) { .kind = INPUT_EVENT_HOVER });
}

u32 raylib_hash_codepoint(int codepoint) {
    u32 value = (u32)codepoint;
    value    ^= value >> 16;
    value    *= 0x7feb352du;
    value    ^= value >> 15;
    value    *= 0x846ca68bu;
    value    ^= value >> 16;

    return value;
}

void raylib_codepoint_set_free(Raylib_Codepoint_Set *set) {
    if (!set) return;

    memory_free(default_allocator, set->keys);
    *set = (Raylib_Codepoint_Set) { 0 };
}

void raylib_codepoint_set_clear(Raylib_Codepoint_Set *set) {
    if (!set || !set->keys || set->capacity <= 0) {
        if (set) set->count = 0;
        return;
    }

    memset(set->keys, 0, sizeof(int) * (size_t)set->capacity);
    set->count = 0;
}

void raylib_codepoint_set_grow(Raylib_Codepoint_Set *set, int minimum_capacity) {
    int new_capacity = MAX(64, set->capacity * 2);

    while (new_capacity < minimum_capacity) {
        new_capacity *= 2;
    }

    int *new_keys = memory_allocate_uninitialized(default_allocator, (s64)sizeof(int) * (s64)new_capacity);
    memset(new_keys, 0, sizeof(int) * (size_t)new_capacity);

    int mask = new_capacity - 1;

    for (int i = 0; i < set->capacity; i++) {
        int key = set->keys[i];

        if (key == 0) continue;

        int slot = (int)(raylib_hash_codepoint(key) & (u32)mask);

        while (new_keys[slot] != 0) {
            slot = (slot + 1) & mask;
        }

        new_keys[slot] = key;
    }

    memory_free(default_allocator, set->keys);
    set->keys     = new_keys;
    set->capacity = new_capacity;
}

bool raylib_codepoint_set_contains(const Raylib_Codepoint_Set *set, int codepoint) {
    if (!set || !set->keys || set->capacity <= 0 || codepoint <= 0) return false;

    int mask = set->capacity - 1;
    int slot = (int)(raylib_hash_codepoint(codepoint) & (u32)mask);

    for (;;) {
        int key = set->keys[slot];

        if (key == 0)         return false;
        if (key == codepoint) return true;

        slot = (slot + 1) & mask;
    }
}

bool raylib_codepoint_set_insert(Raylib_Codepoint_Set *set, int codepoint) {
    if (!set || codepoint <= 0) return false;

    if (set->capacity == 0 || (set->count + 1) * 10 >= set->capacity * 7) {
        raylib_codepoint_set_grow(set, MAX(64, set->count * 2 + 16));
    }

    int mask = set->capacity - 1;
    int slot = (int)(raylib_hash_codepoint(codepoint) & (u32)mask);

    for (;;) {
        int key = set->keys[slot];

        if (key == codepoint) return false;

        if (key == 0) {
            set->keys[slot] = codepoint;
            set->count     += 1;
            return true;
        }

        slot = (slot + 1) & mask;
    }
}

void raylib_codepoint_set_rebuild_from_array(Raylib_Codepoint_Set *set, const Array_Int *array) {
    raylib_codepoint_set_clear(set);

    if (!array || array->count <= 0) return;

    for (int i = 0; i < array->count; i++) {
        raylib_codepoint_set_insert(set, array->data[i]);
    }
}

void raylib_font_glyph_cache_free(Raylib_Font_Glyph_Cache *cache) {
    if (!cache) return;

    memory_free(default_allocator, cache->hash_keys);
    memory_free(default_allocator, cache->hash_values);

    *cache = (Raylib_Font_Glyph_Cache) { 0 };
}

void raylib_font_glyph_cache_build(Raylib_Font_Glyph_Cache *cache, Font font) {
    raylib_font_glyph_cache_free(cache);

    for (int i = 0; i < 128; i++) {
        cache->ascii_indices[i] = -1;
    }

    if (font.glyphCount <= 0 || font.glyphs == NULL) {
        cache->initialized = true;
        return;
    }

    int hash_capacity = 64;

    while (hash_capacity < font.glyphCount * 2) {
        hash_capacity *= 2;
    }

    cache->hash_keys   = memory_allocate_uninitialized(default_allocator, (s64)sizeof(int) * (s64)hash_capacity);
    cache->hash_values = memory_allocate_uninitialized(default_allocator, (s64)sizeof(int) * (s64)hash_capacity);

    memset(cache->hash_keys, 0, sizeof(int) * (size_t)hash_capacity);
    cache->hash_capacity = hash_capacity;

    int mask = hash_capacity - 1;

    for (int i = 0; i < font.glyphCount; i++) {
        int codepoint = font.glyphs[i].value;

        if (codepoint <= 0) continue;

        if (codepoint < 128) {
            cache->ascii_indices[codepoint] = i;
            continue;
        }

        int slot = (int)(raylib_hash_codepoint(codepoint) & (u32)mask);

        while (cache->hash_keys[slot] != 0 && cache->hash_keys[slot] != codepoint) {
            slot = (slot + 1) & mask;
        }

        cache->hash_keys[slot]   = codepoint;
        cache->hash_values[slot] = i;
    }

    cache->initialized = true;
}

int raylib_font_glyph_cache_lookup(const Raylib_Font_Glyph_Cache *cache, int codepoint) {
    if (!cache || !cache->initialized || codepoint <= 0) return -1;

    if (codepoint < 128) {
        return cache->ascii_indices[codepoint];
    }

    if (!cache->hash_keys || cache->hash_capacity <= 0) return -1;

    int mask = cache->hash_capacity - 1;
    int slot = (int)(raylib_hash_codepoint(codepoint) & (u32)mask);

    for (;;) {
        int key = cache->hash_keys[slot];

        if (key == 0)         return -1;
        if (key == codepoint) return cache->hash_values[slot];

        slot = (slot + 1) & mask;
    }
}

bool raylib_font_has_codepoint(Font font, int codepoint) {
    if (font.glyphCount <= 0 || font.glyphs == NULL || font.recs == NULL) return false;

    int glyph_index = -1;

    if (font.texture.id == raylib_font.texture.id && raylib_font_glyph_cache.initialized) {
        glyph_index = raylib_font_glyph_cache_lookup(&raylib_font_glyph_cache, codepoint);
    } else if (font.texture.id == raylib_bold_font.texture.id && raylib_bold_font_glyph_cache.initialized) {
        glyph_index = raylib_font_glyph_cache_lookup(&raylib_bold_font_glyph_cache, codepoint);
    } else {
        glyph_index = GetGlyphIndex(font, codepoint);

        if (glyph_index >= 0 && glyph_index < font.glyphCount && font.glyphs[glyph_index].value != codepoint) {
            glyph_index = -1;
        }
    }

    if (glyph_index < 0 || glyph_index >= font.glyphCount) return false;

    return font.recs[glyph_index].width > 0.0f;
}

void raylib_note_unloaded_codepoint(int codepoint) {
    if (!raylib_has_custom_font || codepoint <= 0x7E || codepoint > 0x10FFFF) return;
    if (raylib_codepoint_set_contains(&raylib_missing_codepoint_set, codepoint)) return;
    if (raylib_codepoint_set_contains(&raylib_extra_codepoint_set, codepoint))   return;
    if (raylib_codepoint_set_contains(&raylib_pending_codepoint_set, codepoint)) return;
    if (raylib_font_has_codepoint(raylib_font, codepoint))                       return;
    if (raylib_extra_codepoints.count + raylib_pending_codepoints.count >= RAYLIB_MAXIMUM_FONT_CODEPOINTS - 600) return;

    raylib_codepoint_set_insert(&raylib_pending_codepoint_set, codepoint);
    array_int_add(&raylib_pending_codepoints, codepoint);

    raylib_needs_font_reload = true;
}

int raylib_build_font_codepoints(int *output_codepoints, int maximum_codepoints) {
    int count = 0;

    int seen_capacity = 8192;
    int *seen_keys    = memory_allocate_uninitialized(temporary_allocator, (s64)sizeof(int) * (s64)seen_capacity);
    memset(seen_keys, 0, sizeof(int) * (size_t)seen_capacity);
    int seen_mask     = seen_capacity - 1;

    for (int codepoint = 0x0020; codepoint <= 0x007E && count < maximum_codepoints; codepoint++) {
        output_codepoints[count++] = codepoint;
    }

    for (int codepoint = 0x00A0; codepoint <= 0x00FF && count < maximum_codepoints; codepoint++) {
        output_codepoints[count++] = codepoint;
    }

    for (int codepoint = 0x0100; codepoint <= 0x017F && count < maximum_codepoints; codepoint++) {
        output_codepoints[count++] = codepoint;
    }

    for (int codepoint = 0x2010; codepoint <= 0x2027 && count < maximum_codepoints; codepoint++) {
        output_codepoints[count++] = codepoint;
    }

    for (int codepoint = 0x2190; codepoint <= 0x2199 && count < maximum_codepoints; codepoint++) {
        output_codepoints[count++] = codepoint;
    }

    static const int math_and_symbol_codepoints[] = {
        0x2212, 0x221A, 0x221E, 0x2248, 0x2260, 0x2264, 0x2265,
        0x25B8, 0x25BE, 0x25C6, 0x25CF, 0x25CB,
    };

    for (int i = 0; i < (int)(sizeof(math_and_symbol_codepoints) / sizeof(math_and_symbol_codepoints[0])) && count < maximum_codepoints; i++) {
        output_codepoints[count++] = math_and_symbol_codepoints[i];
    }

    for (int codepoint = 0x2500; codepoint <= 0x257F && count < maximum_codepoints; codepoint++) {
        output_codepoints[count++] = codepoint;
    }

    for (int codepoint = 0x2580; codepoint <= 0x259F && count < maximum_codepoints; codepoint++) {
        output_codepoints[count++] = codepoint;
    }

    for (int i = 0; i < count; i++) {
        int slot = (int)(raylib_hash_codepoint(output_codepoints[i]) & (u32)seen_mask);

        while (seen_keys[slot] != 0) {
            slot = (slot + 1) & seen_mask;
        }

        seen_keys[slot] = output_codepoints[i];
    }

    for (int i = 0; i < raylib_extra_codepoints.count && count < maximum_codepoints; i++) {
        int codepoint = raylib_extra_codepoints.data[i];

        if (codepoint <= 0) continue;

        int slot       = (int)(raylib_hash_codepoint(codepoint) & (u32)seen_mask);
        bool duplicate = false;

        for (;;) {
            int key = seen_keys[slot];

            if (key == 0)         break;
            if (key == codepoint) { duplicate = true; break; }

            slot = (slot + 1) & seen_mask;
        }

        if (!duplicate) {
            seen_keys[slot]            = codepoint;
            output_codepoints[count++] = codepoint;
        }
    }

    return count;
}

void raylib_unload_fonts(void) {
    raylib_font_glyph_cache_free(&raylib_font_glyph_cache);
    raylib_font_glyph_cache_free(&raylib_bold_font_glyph_cache);

    if (raylib_has_custom_font) {
        UnloadFont(raylib_font);
        raylib_has_custom_font = false;
    }

    if (raylib_has_bold_font) {
        UnloadFont(raylib_bold_font);
        raylib_has_bold_font = false;
    }

    raylib_font                        = (Font) { 0 };
    raylib_bold_font                   = (Font) { 0 };
    raylib_font_optical_center_y       = 0.0f;
    raylib_bold_font_optical_center_y  = 0.0f;
}

void raylib_compute_display_scales(float *output_display_scale, float *output_framebuffer_scale, float *output_logical_scale) {
    Vector2 window_scale = GetWindowScaleDPI();
    float display_scale  = MAX(window_scale.x, window_scale.y);

    if (display_scale < 1.0f || display_scale > 4.0f) {
        display_scale = 1.0f;
    }

    int screen_width        = GetScreenWidth();
    int render_width        = GetRenderWidth();
    float framebuffer_scale = 1.0f;

    if (screen_width > 0 && render_width > 0) {
        framebuffer_scale = (float)render_width / (float)screen_width;

        if (framebuffer_scale < 1.0f || framebuffer_scale > 4.0f) {
            framebuffer_scale = 1.0f;
        }
    }

    float logical_scale = display_scale / framebuffer_scale;

    if (logical_scale < 1.0f || logical_scale > 4.0f) {
        logical_scale = 1.0f;
    }

    if (output_display_scale != NULL) {
        *output_display_scale = display_scale;
    }

    if (output_framebuffer_scale != NULL) {
        *output_framebuffer_scale = framebuffer_scale;
    }

    if (output_logical_scale != NULL) {
        *output_logical_scale = logical_scale;
    }
}

typedef struct raylib_font_candidate {
    const char *path;
    int face_index;
} Raylib_Font_Candidate;

static u16 raylib_read_be16(const u8 *bytes) {
    return (u16)(((u16)bytes[0] << 8) | (u16)bytes[1]);
}

static u32 raylib_read_be32(const u8 *bytes) {
    return ((u32)bytes[0] << 24) | ((u32)bytes[1] << 16) | ((u32)bytes[2] << 8) | (u32)bytes[3];
}

static void raylib_write_be32(u8 *bytes, u32 value) {
    bytes[0] = (u8)((value >> 24) & 0xFFu);
    bytes[1] = (u8)((value >> 16) & 0xFFu);
    bytes[2] = (u8)((value >> 8) & 0xFFu);
    bytes[3] = (u8)(value & 0xFFu);
}

static bool raylib_path_has_extension_case_insensitive(const char *path, const char *extension) {
    if (!path || !extension) return false;

    size_t path_length      = strlen(path);
    size_t extension_length = strlen(extension);

    if (path_length < extension_length) return false;

    const char *suffix = path + (path_length - extension_length);

    for (size_t i = 0; i < extension_length; i++) {
        char left  = suffix[i];
        char right = extension[i];

        if (left >= 'A' && left <= 'Z')   left  = (char)(left - 'A' + 'a');
        if (right >= 'A' && right <= 'Z') right = (char)(right - 'A' + 'a');

        if (left != right) return false;
    }

    return true;
}

static unsigned char *raylib_extract_ttc_face_to_ttf(const unsigned char *data, int data_size, int face_index, int *output_size) {
    if (output_size != NULL) {
        *output_size = 0;
    }

    if (!data || data_size < 12 || face_index < 0) return NULL;
    if (memcmp(data, "ttcf", 4) != 0)              return NULL;

    u32 face_count = raylib_read_be32(data + 8);

    if ((u32)face_index >= face_count) return NULL;
    if ((u64)12 + (u64)face_count * 4u > (u64)data_size) return NULL;

    u32 sfnt_offset = raylib_read_be32(data + 12 + (u32)face_index * 4u);

    if (sfnt_offset > (u32)data_size || (u32)data_size - sfnt_offset < 12u) return NULL;

    u16 table_count = raylib_read_be16(data + sfnt_offset + 4u);
    u32 header_size = 12u + (u32)table_count * 16u;

    if ((u32)data_size - sfnt_offset < header_size) return NULL;

    u64 total_size = header_size;

    for (u16 i = 0; i < table_count; i++) {
        const u8 *record = data + sfnt_offset + 12u + (u32)i * 16u;
        u32 table_offset = raylib_read_be32(record + 8u);
        u32 table_length = raylib_read_be32(record + 12u);

        if (table_offset > (u32)data_size || (u32)data_size - table_offset < table_length) {
            return NULL;
        }

        u64 padded_length = ((u64)table_length + 3u) & ~(u64)3u;
        total_size       += padded_length;

        if (total_size > (u64)INT32_MAX) {
            return NULL;
        }
    }

    unsigned char *output = calloc(1, (size_t)total_size);

    if (!output) return NULL;

    memcpy(output, data + sfnt_offset, 12);

    u32 current_offset = header_size;

    for (u16 i = 0; i < table_count; i++) {
        const u8 *record    = data + sfnt_offset + 12u + (u32)i * 16u;
        u8 *output_record   = output + 12u + (u32)i * 16u;
        u32 table_offset    = raylib_read_be32(record + 8u);
        u32 table_length    = raylib_read_be32(record + 12u);

        memcpy(output_record, record, 16);
        raylib_write_be32(output_record + 8u, current_offset);

        if (table_length > 0) {
            memcpy(output + current_offset, data + table_offset, table_length);
        }

        current_offset += (table_length + 3u) & ~3u;
    }

    if (output_size != NULL) {
        *output_size = (int)total_size;
    }

    return output;
}

bool raylib_try_load_font_from_candidates(const Raylib_Font_Candidate *candidates, int candidate_count, const int *codepoints, int codepoint_count, int raster_font_size, Font *output_font) {
    Font default_font = GetFontDefault();

    for (int i = 0; i < candidate_count; i++) {
        const char *path = candidates[i].path;
        Platform_File_Info file_information = platform_get_file_info(path);

        if (!file_information.exists || !file_information.is_regular_file) continue;

        Font loaded = { 0 };

        if (raylib_path_has_extension_case_insensitive(path, ".ttc")) {
            int file_size            = 0;
            unsigned char *file_data = LoadFileData(path, &file_size);

            if (file_data != NULL) {
                int ttf_size            = 0;
                unsigned char *ttf_data = raylib_extract_ttc_face_to_ttf(file_data, file_size, candidates[i].face_index, &ttf_size);

                if (ttf_data != NULL) {
                    loaded = LoadFontFromMemory(".ttf", ttf_data, ttf_size, raster_font_size, codepoints, codepoint_count);
                    free(ttf_data);
                }

                UnloadFileData(file_data);
            }
        } else {
            loaded = LoadFontEx(path, raster_font_size, codepoints, codepoint_count);
        }

        bool is_custom_font = IsFontValid(loaded) && loaded.texture.id != 0 && loaded.texture.id != default_font.texture.id;

        if (is_custom_font) {
            bool exact_pixel_ratio = fabsf((float)raylib_font_size * raylib_framebuffer_scale - (float)raster_font_size) < 0.01f;

            SetTextureFilter(loaded.texture, exact_pixel_ratio ? TEXTURE_FILTER_POINT : TEXTURE_FILTER_BILINEAR);
            *output_font = loaded;

            return true;
        }

        if (loaded.texture.id != 0 && loaded.texture.id != default_font.texture.id) {
            UnloadFont(loaded);
        }
    }

    return false;
}

float raylib_compute_font_optical_center_y(Font font, float draw_font_size) {
    if (font.baseSize <= 0 || font.glyphCount <= 0 || font.glyphs == NULL || font.recs == NULL) {
        return draw_font_size * 0.5f;
    }

    static const int reference_codepoints[] = { 'A', 'H', 'M', 'X', '0', '5', '8', '9' };
    const int reference_count               = (int)(sizeof(reference_codepoints) / sizeof(reference_codepoints[0]));
    float scale                             = draw_font_size / (float)font.baseSize;
    float center_sum                        = 0.0f;
    int measured_count                      = 0;

    for (int i = 0; i < reference_count; i++) {
        int glyph_index = GetGlyphIndex(font, reference_codepoints[i]);

        if (glyph_index < 0 || glyph_index >= font.glyphCount) continue;
        if (font.glyphs[glyph_index].value != reference_codepoints[i]) continue;

        float glyph_height = font.recs[glyph_index].height;

        if (glyph_height <= 0.0f) continue;

        float glyph_top    = (float)font.glyphs[glyph_index].offsetY * scale;
        float glyph_center = glyph_top + glyph_height * scale * 0.5f;

        center_sum     += glyph_center;
        measured_count += 1;
    }

    if (measured_count <= 0) {
        return draw_font_size * 0.5f;
    }

    return center_sum / (float)measured_count;
}

void raylib_load_fonts(void) {
    raylib_unload_fonts();
    raylib_compute_display_scales(&raylib_display_scale, &raylib_framebuffer_scale, &raylib_logical_scale);

    raylib_configured_font_size = get_configured_font_size();
    raylib_font_size            = MAX(10, (int)roundf((float)raylib_configured_font_size * raylib_logical_scale));
    raylib_raster_font_size     = MAX(10, (int)roundf((float)raylib_font_size * raylib_framebuffer_scale));

    int *codepoints     = memory_allocate_uninitialized(temporary_allocator, (s64)sizeof(int) * (s64)RAYLIB_MAXIMUM_FONT_CODEPOINTS);
    int codepoint_count = raylib_build_font_codepoints(codepoints, RAYLIB_MAXIMUM_FONT_CODEPOINTS);

    static const Raylib_Font_Candidate regular_candidates[] = {
        { "/usr/share/fonts/Adwaita/AdwaitaMono-Regular.ttf", 0 },
        { "/usr/share/fonts/TTF/JetBrainsMono-Regular.ttf", 0 },
        { "/usr/share/fonts/TTF/DejaVuSansMono.ttf", 0 },
        { "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf", 0 },
        { "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf", 0 },
        { "/usr/share/fonts/noto/NotoSansMono-Regular.ttf", 0 },
        { "/System/Library/Fonts/Menlo.ttc", 0 },
        { "/System/Library/Fonts/Monaco.ttf", 0 },
        { "/System/Library/Fonts/Supplemental/Courier New.ttf", 0 },
        { "/System/Library/Fonts/SFNSMono.ttf", 0 },
    };

    static const Raylib_Font_Candidate bold_candidates[] = {
        { "/usr/share/fonts/Adwaita/AdwaitaMono-Bold.ttf", 0 },
        { "/usr/share/fonts/TTF/JetBrainsMono-Bold.ttf", 0 },
        { "/usr/share/fonts/TTF/DejaVuSansMono-Bold.ttf", 0 },
        { "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf", 0 },
        { "/usr/share/fonts/truetype/liberation/LiberationMono-Bold.ttf", 0 },
        { "/usr/share/fonts/noto/NotoSansMono-Bold.ttf", 0 },
        { "/System/Library/Fonts/Menlo.ttc", 1 },
        { "/System/Library/Fonts/Supplemental/Courier New Bold.ttf", 0 },
    };

    raylib_has_custom_font = raylib_try_load_font_from_candidates(regular_candidates, (int)(sizeof(regular_candidates) / sizeof(regular_candidates[0])), codepoints, codepoint_count, raylib_raster_font_size, &raylib_font);

    if (!raylib_has_custom_font) {
        raylib_font = GetFontDefault();
    }

    raylib_has_bold_font = raylib_try_load_font_from_candidates(bold_candidates, (int)(sizeof(bold_candidates) / sizeof(bold_candidates[0])), codepoints, codepoint_count, raylib_raster_font_size, &raylib_bold_font);

    Vector2 glyph_size = MeasureTextEx(raylib_font, "M", (float)raylib_font_size, 0.0f);

    raylib_cell_width                  = MAX(6, (int)ceilf(glyph_size.x));
    raylib_cell_height                 = MAX(12, (int)ceilf((float)raylib_font_size * 1.25f));
    raylib_font_glyph_cache_build(&raylib_font_glyph_cache, raylib_font);

    if (raylib_has_bold_font) {
        raylib_font_glyph_cache_build(&raylib_bold_font_glyph_cache, raylib_bold_font);
    }

    raylib_codepoint_set_rebuild_from_array(&raylib_extra_codepoint_set, &raylib_extra_codepoints);
    raylib_codepoint_set_rebuild_from_array(&raylib_missing_codepoint_set, &raylib_missing_codepoints);
    raylib_codepoint_set_clear(&raylib_pending_codepoint_set);

    raylib_font_optical_center_y       = raylib_compute_font_optical_center_y(raylib_font, (float)raylib_font_size);
    raylib_bold_font_optical_center_y  = raylib_has_bold_font
        ? raylib_compute_font_optical_center_y(raylib_bold_font, (float)raylib_font_size)
        : raylib_font_optical_center_y;
}

bool raylib_sync_display_scale(void) {
    float next_display_scale     = 1.0f;
    float next_framebuffer_scale = 1.0f;
    float next_logical_scale     = 1.0f;

    raylib_compute_display_scales(&next_display_scale, &next_framebuffer_scale, &next_logical_scale);

    bool display_changed     = fabsf(next_display_scale - raylib_display_scale) > 0.01f;
    bool framebuffer_changed = fabsf(next_framebuffer_scale - raylib_framebuffer_scale) > 0.01f;
    bool logical_changed     = fabsf(next_logical_scale - raylib_logical_scale) > 0.01f;
    bool font_size_changed   = (get_configured_font_size() != raylib_configured_font_size);

    if (!display_changed && !framebuffer_changed && !logical_changed && !font_size_changed) {
        return false;
    }

    raylib_load_fonts();

    return true;
}

bool raylib_renderer_get_viewport_size(int *output_width, int *output_height) {
    if (!IsWindowReady()) return false;

    (void)raylib_sync_display_scale();

    int columns = MAX(1, GetScreenWidth() / MAX(1, raylib_cell_width));
    int rows    = MAX(1, GetScreenHeight() / MAX(1, raylib_cell_height));

    if (output_width != NULL) {
        *output_width = columns;
    }

    if (output_height != NULL) {
        *output_height = rows;
    }

    return true;
}

bool raylib_renderer_initialize(void) {
#if defined(__linux__)
    const char *display_environment = getenv("DISPLAY");
    const char *wayland_environment = getenv("WAYLAND_DISPLAY");
    bool has_display                = (display_environment != NULL && display_environment[0] != '\0');
    bool has_wayland                = (wayland_environment != NULL && wayland_environment[0] != '\0');

    if (!has_display && !has_wayland) {
        return false;
    }
#endif

#if defined(__APPLE__)
    raylib_macos_prepare_before_init();
#endif

    SetTraceLogLevel(LOG_NONE);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_WINDOW_HIGHDPI);
    InitWindow(1280, 800, "Editor");

    if (!IsWindowReady()) {
#if defined(__APPLE__)
        raylib_macos_after_close_window();
#endif
        return false;
    }

#if defined(__APPLE__)
    raylib_macos_after_init();
#endif

    SetExitKey(KEY_NULL);
    SetWindowMinSize(320, 200);
    DisableEventWaiting();
    raylib_initialize_native_wakeup();

    raylib_load_fonts();
    raylib_clear_event_queue();

    raylib_close_requested                  = false;
    raylib_previous_screen_width            = GetScreenWidth();
    raylib_previous_screen_height           = GetScreenHeight();
    raylib_previous_viewport_width          = 0;
    raylib_previous_viewport_height         = 0;
    (void)raylib_renderer_get_viewport_size(&raylib_previous_viewport_width, &raylib_previous_viewport_height);
    raylib_needs_font_reload                = false;
    raylib_needs_redraw_after_font_reload   = false;
    raylib_held_buttons_mask                = 0;
    raylib_primary_drag_button              = MOUSE_BUTTON_NONE;
    raylib_last_mouse_cell_x                = -1;
    raylib_last_mouse_cell_y                = -1;
    raylib_last_mouse_pixel_x               = -1;
    raylib_last_mouse_pixel_y               = -1;
    raylib_last_mouse_position_x            = -1.0f;
    raylib_last_mouse_position_y            = -1.0f;
    raylib_last_hover_mouse_x               = -1;
    raylib_last_hover_mouse_y               = -1;
    raylib_was_hovering_dialog              = false;
    raylib_was_hovering_editor_scrollbar    = false;
    raylib_dragging_editor_text             = false;
    raylib_current_mouse_cursor             = MOUSE_CURSOR_DEFAULT;
    raylib_previous_window_minimized        = IsWindowMinimized();
    raylib_last_animation_poll_milliseconds = 0;
    raylib_last_drag_autoscroll_milliseconds = 0;

    return true;
}

void raylib_renderer_shutdown(void) {
    raylib_clear_event_queue();
    raylib_unload_fonts();

    array_int_free(&raylib_extra_codepoints);
    array_int_free(&raylib_missing_codepoints);
    array_int_free(&raylib_pending_codepoints);
    raylib_codepoint_set_free(&raylib_extra_codepoint_set);
    raylib_codepoint_set_free(&raylib_missing_codepoint_set);
    raylib_codepoint_set_free(&raylib_pending_codepoint_set);

    memory_free(default_allocator, raylib_persistent_base_cells);
    memory_free(default_allocator, raylib_persistent_base_resolved);
    memory_free(default_allocator, raylib_persistent_panel_cells);
    memory_free(default_allocator, raylib_persistent_panel_resolved);
    memory_free(default_allocator, raylib_persistent_region_resolved);

    raylib_persistent_base_cells               = NULL;
    raylib_persistent_base_resolved            = NULL;
    raylib_persistent_base_capacity            = 0;
    raylib_persistent_panel_cells              = NULL;
    raylib_persistent_panel_resolved           = NULL;
    raylib_persistent_panel_capacity           = 0;
    raylib_persistent_region_resolved          = NULL;
    raylib_persistent_region_resolved_capacity = 0;

    raylib_needs_font_reload              = false;
    raylib_needs_redraw_after_font_reload = false;
    raylib_shutdown_native_wakeup();

    if (IsWindowReady()) {
#if defined(__APPLE__)
        raylib_macos_before_close_window();
#endif
        CloseWindow();
#if defined(__APPLE__)
        raylib_macos_after_close_window();
#endif
    }

    raylib_close_requested      = false;
    raylib_held_buttons_mask    = 0;
    raylib_primary_drag_button  = MOUSE_BUTTON_NONE;
    raylib_last_mouse_cell_x    = -1;
    raylib_last_mouse_cell_y    = -1;
    raylib_last_mouse_pixel_x   = -1;
    raylib_last_mouse_pixel_y   = -1;
    raylib_last_mouse_position_x = -1.0f;
    raylib_last_mouse_position_y = -1.0f;
    raylib_last_hover_mouse_x   = -1;
    raylib_last_hover_mouse_y   = -1;
    raylib_was_hovering_dialog              = false;
    raylib_was_hovering_editor_scrollbar    = false;
    raylib_dragging_editor_text             = false;
    raylib_current_mouse_cursor             = MOUSE_CURSOR_DEFAULT;
    raylib_previous_window_minimized        = false;
    raylib_last_animation_poll_milliseconds = 0;
    raylib_last_drag_autoscroll_milliseconds = 0;
}

bool raylib_is_key_triggered(int raylib_key) {
    return IsKeyPressed(raylib_key) || IsKeyPressedRepeat(raylib_key);
}

int raylib_screen_coordinate_to_cell_x_signed(float screen_x) {
    if (raylib_cell_width <= 0) return 0;
    return (int)floorf(screen_x / (float)raylib_cell_width);
}

int raylib_screen_coordinate_to_cell_y_signed(float screen_y) {
    if (raylib_cell_height <= 0) return 0;
    return (int)floorf(screen_y / (float)raylib_cell_height);
}

int raylib_screen_coordinate_to_cell_x(float screen_x) {
    return MIN(MAX(0, raylib_screen_coordinate_to_cell_x_signed(screen_x)), MAX(0, window_width - 1));
}

int raylib_screen_coordinate_to_cell_y(float screen_y) {
    return MAX(0, raylib_screen_coordinate_to_cell_y_signed(screen_y));
}

float raylib_canvas_width(void) {
    float screen_width = (float)GetScreenWidth();
    int render_width   = GetRenderWidth();

    if (render_width > 0 && raylib_framebuffer_scale > 0.01f) {
        float scaled_render_width = (float)render_width / raylib_framebuffer_scale;
        return MIN(screen_width, scaled_render_width);
    }

    return screen_width;
}

float raylib_scrollbar_width(void) {
    float stroke_thickness = MAX(1.0f, roundf(raylib_logical_scale));
    int maximum_width      = MAX(4, raylib_cell_width - (int)stroke_thickness);

    return MIN((float)MAX(4, (int)roundf(8.0f * raylib_logical_scale)), (float)maximum_width);
}

float raylib_scrollbar_right_edge_x(int track_x, bool in_dialog, int viewport_width) {
    float stroke_thickness = MAX(1.0f, roundf(raylib_logical_scale));

    if (in_dialog) {
        return (float)((track_x + 1) * raylib_cell_width) - stroke_thickness;
    }

    float edge_inset = MAX(3.0f, roundf(3.0f * raylib_logical_scale));

    if (track_x + 1 >= viewport_width) {
        return raylib_canvas_width() - edge_inset;
    }

    return (float)((track_x + 1) * raylib_cell_width) - edge_inset;
}

Rectangle raylib_scrollbar_hit_rectangle(int track_x, int track_y, int track_height, bool in_dialog, int viewport_width) {
    float scrollbar_width = raylib_scrollbar_width();
    float visual_right_x  = raylib_scrollbar_right_edge_x(track_x, in_dialog, viewport_width);
    float left_edge_x     = MIN((float)(track_x * raylib_cell_width), visual_right_x - scrollbar_width);
    float right_edge_x    = (!in_dialog && track_x + 1 >= viewport_width)
        ? raylib_canvas_width()
        : (float)((track_x + 1) * raylib_cell_width);

    return (Rectangle) {
        .x      = left_edge_x,
        .y      = (float)(track_y * raylib_cell_height),
        .width  = MAX(1.0f, right_edge_x - left_edge_x),
        .height = (float)(track_height * raylib_cell_height),
    };
}

bool raylib_point_in_editor_scrollbar_pixels(const Editor_Scrollbar_Layout *scrollbar, Vector2 mouse_position) {
    if (!scrollbar || !scrollbar->visible) return false;

    return CheckCollisionPointRec(mouse_position, raylib_scrollbar_hit_rectangle(scrollbar->track_x, scrollbar->track_y, scrollbar->track_height, false, window_width));
}

int raylib_compute_normal_mode_cursor(Vector2 mouse_position) {
    if (editor_scrollbar_dragging_view >= 0) return MOUSE_CURSOR_DEFAULT;
    if (raylib_dragging_editor_text)        return MOUSE_CURSOR_IBEAM;
    if (!IsCursorOnScreen())                 return MOUSE_CURSOR_DEFAULT;

    for (int view_index = 0; view_index < 2; view_index++) {
        if (raylib_point_in_editor_scrollbar_pixels(&editor_view_scrollbars[view_index], mouse_position)) {
            return MOUSE_CURSOR_DEFAULT;
        }
    }

    int content_height = get_view_content_height();

    if (content_height > 0 && window_height >= 2 && views.count > 0 && mouse_position.y >= (float)(content_height * raylib_cell_height)) {
        return MOUSE_CURSOR_POINTING_HAND;
    }

    if (content_height <= 0 || mouse_position.y < 0.0f || mouse_position.y >= (float)(content_height * raylib_cell_height)) {
        return MOUSE_CURSOR_DEFAULT;
    }

    int visible_view_count = (views.count >= 2 && window_width >= 3) ? 2 : ((views.count > 0) ? 1 : 0);

    for (int view_index = 0; view_index < visible_view_count; view_index++) {
        int view_start_x = 0;
        int view_width   = window_width;

        if (visible_view_count == 2) {
            get_view_bounds(view_index, &view_start_x, &view_width);
        }

        int actual_view_index = (visible_view_count == 2) ? view_index : current_view;
        Buffer *buffer        = (visible_view_count == 2) ? get_view_buffer(view_index) : get_current_buffer();
        int gutter_width      = get_gutter_width_for_width(buffer, view_width);
        float text_left       = (float)((view_start_x + gutter_width) * raylib_cell_width);
        float text_right      = (float)((view_start_x + view_width) * raylib_cell_width);

        if (view_index == visible_view_count - 1 && (actual_view_index < 0 || actual_view_index >= 2 || !editor_view_scrollbars[actual_view_index].visible)) {
            text_right = MAX(text_right, (float)GetScreenWidth());
        }

        if (mouse_position.x >= text_left && mouse_position.x < text_right) {
            return MOUSE_CURSOR_IBEAM;
        }
    }

    return MOUSE_CURSOR_DEFAULT;
}

void raylib_collect_mouse_events(bool shift, bool alt, bool control, bool command) {
    Vector2 mouse_position = GetMousePosition();
    int pixel_x            = (int)floorf(mouse_position.x);
    int pixel_y            = (int)floorf(mouse_position.y);
    int cell_x             = raylib_screen_coordinate_to_cell_x(mouse_position.x);
    int cell_y             = raylib_screen_coordinate_to_cell_y(mouse_position.y);
    float32 precise_x      = (raylib_cell_width > 0) ? (mouse_position.x / (float32)raylib_cell_width) : 0.0f;
    float32 precise_y      = (raylib_cell_height > 0) ? (mouse_position.y / (float32)raylib_cell_height) : 0.0f;

    static const int raylib_buttons[3] = {
        RAYLIB_MOUSE_BUTTON_LEFT,
        RAYLIB_MOUSE_BUTTON_MIDDLE,
        RAYLIB_MOUSE_BUTTON_RIGHT,
    };

    static const Mouse_Button editor_buttons[3] = {
        MOUSE_BUTTON_LEFT,
        MOUSE_BUTTON_MIDDLE,
        MOUSE_BUTTON_RIGHT,
    };

    static const u8 button_masks[3] = {
        RAYLIB_BUTTON_MASK_LEFT,
        RAYLIB_BUTTON_MASK_MIDDLE,
        RAYLIB_BUTTON_MASK_RIGHT,
    };

    for (int i = 0; i < 3; i++) {
        if (IsMouseButtonPressed(raylib_buttons[i])) {
            if (editor_buttons[i] == MOUSE_BUTTON_LEFT) {
                int content_height = get_view_content_height();
                bool on_scrollbar  = false;

                for (int view_index = 0; view_index < 2; view_index++) {
                    if (raylib_point_in_editor_scrollbar_pixels(&editor_view_scrollbars[view_index], mouse_position)) {
                        on_scrollbar = true;
                        break;
                    }
                }

                bool in_editor_content      = (editor_mode == MODE_NORMAL && !on_scrollbar && content_height > 0 && mouse_position.y >= 0.0f && mouse_position.y < (float)(content_height * raylib_cell_height));
                raylib_dragging_editor_text = in_editor_content;
            }

            raylib_held_buttons_mask    |= button_masks[i];
            raylib_primary_drag_button   = editor_buttons[i];
            raylib_last_mouse_cell_x     = cell_x;
            raylib_last_mouse_cell_y     = cell_y;
            raylib_last_mouse_pixel_x    = pixel_x;
            raylib_last_mouse_pixel_y    = pixel_y;
            raylib_last_mouse_position_x = mouse_position.x;
            raylib_last_mouse_position_y = mouse_position.y;

            raylib_enqueue_event((Input_Event) {
                .kind  = INPUT_EVENT_MOUSE,
                .mouse = (Mouse_Event) {
                    .kind                 = MOUSE_EVENT_PRESS,
                    .button               = editor_buttons[i],
                    .x                    = cell_x,
                    .y                    = cell_y,
                    .precise_x            = precise_x,
                    .precise_y            = precise_y,
                    .has_precise_position = true,
                    .shift                = shift,
                    .alt                  = alt,
                    .control              = control,
                    .command              = command,
                },
            });
        }
    }

    for (int i = 0; i < 3; i++) {
        if ((raylib_held_buttons_mask & button_masks[i]) == 0) continue;

        if (IsMouseButtonReleased(raylib_buttons[i])) {
            Mouse_Button released_button  = editor_buttons[i];
            raylib_held_buttons_mask     &= (u8)(~button_masks[i]);

            if (released_button == MOUSE_BUTTON_LEFT) {
                raylib_dragging_editor_text              = false;
                raylib_last_drag_autoscroll_milliseconds = 0;
            }

            if (raylib_primary_drag_button == released_button) {
                if ((raylib_held_buttons_mask & RAYLIB_BUTTON_MASK_LEFT) != 0) {
                    raylib_primary_drag_button = MOUSE_BUTTON_LEFT;
                } else if ((raylib_held_buttons_mask & RAYLIB_BUTTON_MASK_MIDDLE) != 0) {
                    raylib_primary_drag_button = MOUSE_BUTTON_MIDDLE;
                } else if ((raylib_held_buttons_mask & RAYLIB_BUTTON_MASK_RIGHT) != 0) {
                    raylib_primary_drag_button = MOUSE_BUTTON_RIGHT;
                } else {
                    raylib_primary_drag_button = MOUSE_BUTTON_NONE;
                }
            }

            raylib_last_mouse_cell_x     = cell_x;
            raylib_last_mouse_cell_y     = cell_y;
            raylib_last_mouse_pixel_x    = pixel_x;
            raylib_last_mouse_pixel_y    = pixel_y;
            raylib_last_mouse_position_x = mouse_position.x;
            raylib_last_mouse_position_y = mouse_position.y;

            raylib_enqueue_event((Input_Event) {
                .kind  = INPUT_EVENT_MOUSE,
                .mouse = (Mouse_Event) {
                    .kind                 = MOUSE_EVENT_RELEASE,
                    .button               = released_button,
                    .x                    = cell_x,
                    .y                    = cell_y,
                    .precise_x            = precise_x,
                    .precise_y            = precise_y,
                    .has_precise_position = true,
                    .shift                = shift,
                    .alt                  = alt,
                    .control              = control,
                    .command              = command,
                },
            });
        }
    }

    if (raylib_primary_drag_button != MOUSE_BUTTON_NONE && (fabsf(mouse_position.x - raylib_last_mouse_position_x) >= 0.5f || fabsf(mouse_position.y - raylib_last_mouse_position_y) >= 0.5f)) {
        int held_raylib_button = RAYLIB_MOUSE_BUTTON_LEFT;

        if (raylib_primary_drag_button == MOUSE_BUTTON_MIDDLE) {
            held_raylib_button = RAYLIB_MOUSE_BUTTON_MIDDLE;
        } else if (raylib_primary_drag_button == MOUSE_BUTTON_RIGHT) {
            held_raylib_button = RAYLIB_MOUSE_BUTTON_RIGHT;
        }

        if (IsMouseButtonDown(held_raylib_button)) {
            int drag_cell_x = raylib_dragging_editor_text ? raylib_screen_coordinate_to_cell_x_signed(mouse_position.x) : cell_x;
            int drag_cell_y = raylib_dragging_editor_text ? raylib_screen_coordinate_to_cell_y_signed(mouse_position.y) : cell_y;

            raylib_last_mouse_cell_x     = drag_cell_x;
            raylib_last_mouse_cell_y     = drag_cell_y;
            raylib_last_mouse_pixel_x    = pixel_x;
            raylib_last_mouse_pixel_y    = pixel_y;
            raylib_last_mouse_position_x = mouse_position.x;
            raylib_last_mouse_position_y = mouse_position.y;

            raylib_enqueue_event((Input_Event) {
                .kind  = INPUT_EVENT_MOUSE,
                .mouse = (Mouse_Event) {
                    .kind                 = MOUSE_EVENT_DRAG,
                    .button               = raylib_primary_drag_button,
                    .x                    = drag_cell_x,
                    .y                    = drag_cell_y,
                    .precise_x            = precise_x,
                    .precise_y            = precise_y,
                    .has_precise_position = true,
                    .shift                = shift,
                    .alt                  = alt,
                    .control              = control,
                    .command              = command,
                },
            });
        }
    }

    Vector2 wheel = GetMouseWheelMoveV();

    if (wheel.y > 0.0f) {
        raylib_enqueue_event((Input_Event) {
            .kind  = INPUT_EVENT_MOUSE,
            .mouse = (Mouse_Event) {
                .kind                 = MOUSE_EVENT_WHEEL_UP,
                .x                    = cell_x,
                .y                    = cell_y,
                .precise_x            = precise_x,
                .precise_y            = precise_y,
                .wheel_delta          = fabsf(wheel.y),
                .has_precise_position = true,
                .shift                = shift,
                .alt                  = alt,
                .control              = control,
                .command              = command,
            },
        });
    } else if (wheel.y < 0.0f) {
        raylib_enqueue_event((Input_Event) {
            .kind  = INPUT_EVENT_MOUSE,
            .mouse = (Mouse_Event) {
                .kind                 = MOUSE_EVENT_WHEEL_DOWN,
                .x                    = cell_x,
                .y                    = cell_y,
                .precise_x            = precise_x,
                .precise_y            = precise_y,
                .wheel_delta          = fabsf(wheel.y),
                .has_precise_position = true,
                .shift                = shift,
                .alt                  = alt,
                .control              = control,
                .command              = command,
            },
        });
    }

    if (wheel.x > 0.0f) {
        raylib_enqueue_event((Input_Event) {
            .kind  = INPUT_EVENT_MOUSE,
            .mouse = (Mouse_Event) {
                .kind                 = MOUSE_EVENT_WHEEL_LEFT,
                .x                    = cell_x,
                .y                    = cell_y,
                .precise_x            = precise_x,
                .precise_y            = precise_y,
                .wheel_delta          = fabsf(wheel.x),
                .has_precise_position = true,
                .shift                = shift,
                .alt                  = alt,
                .control              = control,
                .command              = command,
            },
        });
    } else if (wheel.x < 0.0f) {
        raylib_enqueue_event((Input_Event) {
            .kind  = INPUT_EVENT_MOUSE,
            .mouse = (Mouse_Event) {
                .kind                 = MOUSE_EVENT_WHEEL_RIGHT,
                .x                    = cell_x,
                .y                    = cell_y,
                .precise_x            = precise_x,
                .precise_y            = precise_y,
                .wheel_delta          = fabsf(wheel.x),
                .has_precise_position = true,
                .shift                = shift,
                .alt                  = alt,
                .control              = control,
                .command              = command,
            },
        });
    }

    bool cursor_on_screen = IsCursorOnScreen();

    if (editor_mode != MODE_NORMAL && active_dialog_layout.visible && raylib_held_buttons_mask == 0) {
        raylib_dragging_editor_text         = false;
        raylib_was_hovering_editor_scrollbar = false;

        bool in_or_near_dialog = (cursor_on_screen &&
                                  precise_x >= (float32)(active_dialog_layout.start_x - 1) &&
                                  precise_x <= (float32)(active_dialog_layout.start_x + active_dialog_layout.width + 2) &&
                                  precise_y >= (float32)(active_dialog_layout.start_y - 1) &&
                                  precise_y <= (float32)(active_dialog_layout.start_y + active_dialog_layout.height + 1));

        if ((in_or_near_dialog != raylib_was_hovering_dialog) || ((in_or_near_dialog || raylib_was_hovering_dialog) && (pixel_x != raylib_last_hover_mouse_x || pixel_y != raylib_last_hover_mouse_y))) {
            raylib_last_hover_mouse_x  = pixel_x;
            raylib_last_hover_mouse_y  = pixel_y;
            raylib_was_hovering_dialog = in_or_near_dialog;

            raylib_enqueue_hover_event_deduplicated();
        }
    } else if (editor_mode == MODE_NORMAL) {
        raylib_was_hovering_dialog = false;

        if (raylib_held_buttons_mask == 0) {
            raylib_dragging_editor_text    = false;
            bool hovering_editor_scrollbar = false;

            if (cursor_on_screen) {
                for (int view_index = 0; view_index < 2; view_index++) {
                    if (raylib_point_in_editor_scrollbar_pixels(&editor_view_scrollbars[view_index], mouse_position)) {
                        hovering_editor_scrollbar = true;
                        break;
                    }
                }
            }

            if ((hovering_editor_scrollbar != raylib_was_hovering_editor_scrollbar) || ((hovering_editor_scrollbar || raylib_was_hovering_editor_scrollbar) && (pixel_x != raylib_last_hover_mouse_x || pixel_y != raylib_last_hover_mouse_y))) {
                raylib_last_hover_mouse_x            = pixel_x;
                raylib_last_hover_mouse_y            = pixel_y;
                raylib_was_hovering_editor_scrollbar = hovering_editor_scrollbar;

                raylib_enqueue_hover_event_deduplicated();
            }
        }

        raylib_set_mouse_cursor(raylib_compute_normal_mode_cursor(mouse_position));
    } else {
        raylib_was_hovering_dialog           = false;
        raylib_was_hovering_editor_scrollbar = false;
        raylib_dragging_editor_text          = false;

        raylib_set_mouse_cursor(MOUSE_CURSOR_DEFAULT);
    }
}

int raylib_resolve_layout_ascii_character(int raylib_key, int fallback_ascii, bool shift) {
    const char *key_name = GetKeyName(raylib_key);

    if (key_name != NULL && key_name[0] != '\0') {
        if (key_name[1] != '\0') return 0;

        int character = (int)(u8)key_name[0];

        if (character < 33 || character > 126) return 0;

        if (character >= 'A' && character <= 'Z') {
            character = 'a' + (character - 'A');
        }

        if (shift) {
            if (character == ',') {
                character = ';';
            } else if (character == '.') {
                character = ':';
            } else if (character == '=') {
                character = '+';
            } else if (character == '7') {
                character = '/';
            }
        }

        return character;
    }

    if (shift) {
        if (fallback_ascii == ',') return ';';
        if (fallback_ascii == '.') return ':';
        if (fallback_ascii == '=') return '+';
        if (fallback_ascii == '7') return '/';
    }

    return fallback_ascii;
}

int raylib_apply_key_modifiers(int base_key, bool control, bool alt, bool shift, bool command) {
    int key = base_key;

    if (control) key |= KEY_MODIFIER_CONTROL;
    if (alt)     key |= KEY_MODIFIER_ALT;
    if (shift)   key |= KEY_MODIFIER_SHIFT;
    if (command) key |= KEY_MODIFIER_COMMAND;

    return key;
}

void raylib_collect_input_events(void) {
    if (!IsWindowReady()) return;

    if (WindowShouldClose()) {
        if (!raylib_close_requested) {
            raylib_close_requested = true;
            raylib_enqueue_event((Input_Event) { .kind = INPUT_EVENT_CLOSE_REQUEST });
        }
    } else {
        raylib_close_requested = false;
    }

    bool scale_changed           = raylib_sync_display_scale();
    bool window_minimized        = IsWindowMinimized();
    bool restored_from_minimized = (raylib_previous_window_minimized && !window_minimized);
    raylib_previous_window_minimized = window_minimized;

    int screen_width    = GetScreenWidth();
    int screen_height   = GetScreenHeight();
    int viewport_width  = 0;
    int viewport_height = 0;

    (void)raylib_renderer_get_viewport_size(&viewport_width, &viewport_height);

    bool viewport_changed = (viewport_width != raylib_previous_viewport_width || viewport_height != raylib_previous_viewport_height);

    if (scale_changed || restored_from_minimized || viewport_changed || IsWindowResized() || screen_width != raylib_previous_screen_width || screen_height != raylib_previous_screen_height) {
        raylib_previous_screen_width    = screen_width;
        raylib_previous_screen_height   = screen_height;
        raylib_previous_viewport_width  = viewport_width;
        raylib_previous_viewport_height = viewport_height;

        if (viewport_width > 0 && viewport_height > 0) {
            raylib_enqueue_event((Input_Event) {
                .kind            = INPUT_EVENT_RESIZE,
                .viewport_width  = viewport_width,
                .viewport_height = viewport_height,
            });
        }
    }

    int typed_codepoints[32];
    int typed_count = 0;

    for (;;) {
        int codepoint = GetCharPressed();

        if (codepoint <= 0) break;

        if (typed_count < (int)(sizeof(typed_codepoints) / sizeof(typed_codepoints[0]))) {
            typed_codepoints[typed_count++] = codepoint;
        }
    }

    bool shift     = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    bool control   = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    bool left_alt  = IsKeyDown(KEY_LEFT_ALT);
    bool right_alt = IsKeyDown(KEY_RIGHT_ALT);
    bool alt       = left_alt || right_alt;
    bool command   = IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER);

#if defined(__APPLE__)
    bool alt_for_shortcuts = alt;
#else
    bool alt_for_shortcuts = left_alt;
#endif

    bool capture_active                 = is_keybinding_capture_active();
    bool emit_typed_text_before_control = (!control && !command && (!alt_for_shortcuts || typed_count > 0));

    if (!capture_active && emit_typed_text_before_control && !alt_for_shortcuts && typed_count > 0) {
        for (int i = 0; i < typed_count; i++) {
            Input_Event text_event = { 0 };

            input_event_append_unicode_codepoint(&text_event, typed_codepoints[i]);

            if (text_event.kind == INPUT_EVENT_TEXT) {
                raylib_enqueue_event(text_event);
            }
        }

        typed_count = 0;
    }

    if (raylib_is_key_triggered(KEY_ESCAPE)) {
        raylib_enqueue_key_event('\x1b');
    }

    if (raylib_is_key_triggered(KEY_ENTER) || raylib_is_key_triggered(KEY_KP_ENTER)) {
        raylib_enqueue_key_event(raylib_apply_key_modifiers('\r', control, alt, shift, command));
    }

    if (raylib_is_key_triggered(KEY_TAB)) {
        raylib_enqueue_key_event(raylib_apply_key_modifiers('\t', control, alt, shift, command));
    }

    if (raylib_is_key_triggered(KEY_BACKSPACE)) {
        bool preserve_shift = shift && (capture_active || control || alt || command);
        raylib_enqueue_key_event(raylib_apply_key_modifiers(BACKSPACE, control, alt, preserve_shift, command));
    }

    if (raylib_is_key_triggered(KEY_DELETE)) {
        bool preserve_shift = shift && (capture_active || control || alt || command);
        raylib_enqueue_key_event(raylib_apply_key_modifiers(DELETE, control, alt, preserve_shift, command));
    }

    if (raylib_is_key_triggered(KEY_UP)) {
        raylib_enqueue_key_event(raylib_apply_key_modifiers(ARROW_UP, control, alt, shift, command));
    }

    if (raylib_is_key_triggered(KEY_DOWN)) {
        raylib_enqueue_key_event(raylib_apply_key_modifiers(ARROW_DOWN, control, alt, shift, command));
    }

    if (raylib_is_key_triggered(KEY_LEFT)) {
        raylib_enqueue_key_event(raylib_apply_key_modifiers(ARROW_LEFT, control, alt, shift, command));
    }

    if (raylib_is_key_triggered(KEY_RIGHT)) {
        raylib_enqueue_key_event(raylib_apply_key_modifiers(ARROW_RIGHT, control, alt, shift, command));
    }

    if (raylib_is_key_triggered(KEY_HOME)) {
        raylib_enqueue_key_event(raylib_apply_key_modifiers(HOME, control, alt, shift, command));
    }

    if (raylib_is_key_triggered(KEY_END)) {
        raylib_enqueue_key_event(raylib_apply_key_modifiers(END, control, alt, shift, command));
    }

    if (raylib_is_key_triggered(KEY_PAGE_UP)) {
        raylib_enqueue_key_event(raylib_apply_key_modifiers(PAGE_UP, control, alt, shift, command));
    }

    if (raylib_is_key_triggered(KEY_PAGE_DOWN)) {
        raylib_enqueue_key_event(raylib_apply_key_modifiers(PAGE_DOWN, control, alt, shift, command));
    }

    for (int function_key = KEY_F1; function_key <= KEY_F12; function_key++) {
        if (!raylib_is_key_triggered(function_key)) continue;

        int base_function_key = FUNCTION_KEY_1 + (function_key - KEY_F1);
        raylib_enqueue_key_event(raylib_apply_key_modifiers(base_function_key, control, alt, shift, command));
    }

    bool shortcut_emitted = false;

    if (control || command || alt_for_shortcuts) {
        if (raylib_is_key_triggered(KEY_SPACE)) {
            int candidate = raylib_apply_key_modifiers(' ', control, alt_for_shortcuts, shift, command);

            if (command || control || capture_active || find_action_for_key(candidate) != NULL) {
                raylib_enqueue_key_event(candidate);
                shortcut_emitted = true;
            }
        }

        for (int letter = KEY_A; letter <= KEY_Z; letter++) {
            if (!raylib_is_key_triggered(letter)) continue;

            int resolved_character = raylib_resolve_layout_ascii_character(letter, 'a' + (letter - KEY_A), false);

            if (resolved_character < 'a' || resolved_character > 'z') continue;

            int candidate = raylib_apply_key_modifiers(resolved_character, control, alt_for_shortcuts, shift, command);

            if (command || control || capture_active || find_action_for_key(candidate) != NULL) {
                raylib_enqueue_key_event(candidate);
                shortcut_emitted = true;
            }
        }

        static const struct {
            int raylib_key;
            int ascii_character;
            bool fixed_keypad;
        } symbol_shortcuts[] = {
            { KEY_APOSTROPHE,    '\'', false },
            { KEY_BACKSLASH,     '\\', false },
            { KEY_GRAVE,         '`',  false },
            { KEY_ZERO,          '0',  false },
            { KEY_ONE,           '1',  false },
            { KEY_TWO,           '2',  false },
            { KEY_THREE,         '3',  false },
            { KEY_FOUR,          '4',  false },
            { KEY_FIVE,          '5',  false },
            { KEY_SIX,           '6',  false },
            { KEY_SEVEN,         '7',  false },
            { KEY_EIGHT,         '8',  false },
            { KEY_NINE,          '9',  false },
            { KEY_SEMICOLON,     ';',  false },
            { KEY_COMMA,         ',',  false },
            { KEY_PERIOD,        '.',  false },
            { KEY_SLASH,         '/',  false },
            { KEY_MINUS,         '-',  false },
            { KEY_EQUAL,         '=',  false },
            { KEY_LEFT_BRACKET,  '[',  false },
            { KEY_RIGHT_BRACKET, ']',  false },
            { KEY_KP_0,          '0',  true  },
            { KEY_KP_DIVIDE,     '/',  true  },
            { KEY_KP_ADD,        '+',  true  },
            { KEY_KP_SUBTRACT,   '-',  true  },
            { KEY_KP_EQUAL,      '=',  true  },
        };

        for (int i = 0; i < (int)(sizeof(symbol_shortcuts) / sizeof(symbol_shortcuts[0])); i++) {
            int raylib_key = symbol_shortcuts[i].raylib_key;

            if (!raylib_is_key_triggered(raylib_key)) continue;

            int unshifted_character = symbol_shortcuts[i].fixed_keypad
                ? symbol_shortcuts[i].ascii_character
                : raylib_resolve_layout_ascii_character(raylib_key, symbol_shortcuts[i].ascii_character, false);
            int resolved_character  = symbol_shortcuts[i].fixed_keypad
                ? symbol_shortcuts[i].ascii_character
                : raylib_resolve_layout_ascii_character(raylib_key, symbol_shortcuts[i].ascii_character, shift);

            if (resolved_character == 0) continue;

            bool shift_consumed = shift && (resolved_character != unshifted_character);
            int candidate       = raylib_apply_key_modifiers(resolved_character, control, alt_for_shortcuts, shift && !shift_consumed, command);

            if (command || control || capture_active || find_action_for_key(candidate) != NULL) {
                raylib_enqueue_key_event(candidate);
                shortcut_emitted = true;
            }
        }
    }

    if (!capture_active && typed_count > 0 && !command && (!control || right_alt) && (!alt_for_shortcuts || !shortcut_emitted)) {
        for (int i = 0; i < typed_count; i++) {
            Input_Event text_event = { 0 };

            input_event_append_unicode_codepoint(&text_event, typed_codepoints[i]);

            if (text_event.kind == INPUT_EVENT_TEXT) {
                raylib_enqueue_event(text_event);
            }
        }
    }

    while (GetKeyPressed() != 0) {
    }

    raylib_collect_mouse_events(shift, alt, control, command);
}

bool raylib_renderer_has_pending_events(void) {
    return raylib_event_queue_count > 0 || raylib_needs_redraw_after_font_reload;
}

bool raylib_can_autoscroll_editor_drag(Vector2 mouse_position) {
    if (!raylib_dragging_editor_text || (raylib_held_buttons_mask & RAYLIB_BUTTON_MASK_LEFT) == 0 || editor_mode != MODE_NORMAL || views.count <= 0) {
        return false;
    }

    int content_height = get_view_content_height();

    if (content_height <= 0 || raylib_cell_height <= 0) return false;

    int get_mouse_drag_view(void);

    int target_view  = (views.count >= 2 && window_width >= 3) ? MIN(MAX(0, get_mouse_drag_view()), views.count - 1) : current_view;
    int view_start_x = 0;
    int view_width   = window_width;

    get_view_bounds(target_view, &view_start_x, &view_width);

    const Buffer *buffer                = get_view_buffer(target_view);
    const View_Buffer_State *view_state = get_view_buffer_state(target_view);

    if (!buffer || !view_state || buffer->lines.count <= 0) return false;

    int gutter_width = get_gutter_width_for_width(buffer, view_width);
    bool at_top      = (mouse_position.y <= (float)raylib_cell_height * 0.35f);
    bool at_bottom   = (mouse_position.y >= (float)(content_height * raylib_cell_height));
    bool at_left     = (!settings.line_wrap && view_state->column_offset > 0 && mouse_position.x < (float)((view_start_x + gutter_width) * raylib_cell_width));
    bool at_right    = (!settings.line_wrap && mouse_position.x >= (float)((view_start_x + view_width) * raylib_cell_width));

    if (at_left || at_right) return true;
    if (!at_top && !at_bottom) return false;

    if (at_top) {
        return view_state->row_offset > 0 || view_state->wrap_offset > 0 || view_state->visual_row_fraction > 0.0001;
    }

    if (!settings.line_wrap) {
        int maximum_row_offset = MAX(0, buffer->lines.count - content_height);
        return view_state->row_offset < maximum_row_offset;
    }

    int text_width = MAX(1, view_width - gutter_width);

    return can_scroll_wrapped_down(buffer, view_state, text_width, content_height);
}

bool raylib_renderer_poll_event(Input_Event *output_event, bool wait) {
    if (!output_event || !IsWindowReady()) return false;

    *output_event = (Input_Event) { 0 };

    for (;;) {
        if (raylib_dequeue_event(output_event)) {
            return true;
        }

        raylib_collect_input_events();

        if (raylib_dequeue_event(output_event)) {
            return true;
        }

        if (raylib_needs_redraw_after_font_reload) {
            raylib_needs_redraw_after_font_reload = false;
            output_event->kind                    = INPUT_EVENT_WAKEUP;

            return true;
        }

        bool has_background_work = thread_pool_has_active_work(&global_thread_pool);

        if (platform_consume_main_thread_wakeup() || platform_file_watcher_has_pending_events()) {
            output_event->kind = INPUT_EVENT_WAKEUP;
            return true;
        }

        if (!wait) {
            return false;
        }

        if (has_active_dialog_scroll_animation() || has_active_editor_scroll_animation()) {
            u64 now_milliseconds = platform_get_time_milliseconds();

            if (raylib_last_animation_poll_milliseconds > 0 && now_milliseconds >= raylib_last_animation_poll_milliseconds) {
                u64 elapsed_milliseconds = now_milliseconds - raylib_last_animation_poll_milliseconds;

                if (elapsed_milliseconds < 4) {
                    (void)platform_wait_for_wakeup_or_timeout((int)(4 - elapsed_milliseconds));
                }
            }

            raylib_last_animation_poll_milliseconds = platform_get_time_milliseconds();

            PollInputEvents();
            raylib_collect_input_events();

            if (raylib_dequeue_event(output_event)) {
                return true;
            }

            output_event->kind = INPUT_EVENT_WAKEUP;

            return true;
        }

        raylib_last_animation_poll_milliseconds = 0;

        if (raylib_can_autoscroll_editor_drag(GetMousePosition())) {
            u64 now_milliseconds = platform_get_time_milliseconds();

            if (raylib_last_drag_autoscroll_milliseconds > 0 && now_milliseconds >= raylib_last_drag_autoscroll_milliseconds) {
                u64 elapsed_milliseconds = now_milliseconds - raylib_last_drag_autoscroll_milliseconds;

                if (elapsed_milliseconds < 35) {
                    (void)platform_wait_for_wakeup_or_timeout((int)(35 - elapsed_milliseconds));
                }
            }

            raylib_last_drag_autoscroll_milliseconds = platform_get_time_milliseconds();

            PollInputEvents();
            raylib_collect_input_events();

            if (raylib_dequeue_event(output_event)) {
                return true;
            }

            Vector2 current_mouse = GetMousePosition();

            if (raylib_can_autoscroll_editor_drag(current_mouse)) {
                bool shift             = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
                bool alt               = IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT);
                bool control           = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
                bool command           = IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER);
                int drag_cell_x        = raylib_screen_coordinate_to_cell_x_signed(current_mouse.x);
                int drag_cell_y        = raylib_screen_coordinate_to_cell_y_signed(current_mouse.y);
                float32 drag_precise_x = (raylib_cell_width > 0) ? (current_mouse.x / (float32)raylib_cell_width) : 0.0f;
                float32 drag_precise_y = (raylib_cell_height > 0) ? (current_mouse.y / (float32)raylib_cell_height) : 0.0f;

                *output_event = (Input_Event) {
                    .kind  = INPUT_EVENT_MOUSE,
                    .mouse = (Mouse_Event) {
                        .kind                 = MOUSE_EVENT_DRAG,
                        .button               = MOUSE_BUTTON_LEFT,
                        .x                    = drag_cell_x,
                        .y                    = drag_cell_y,
                        .precise_x            = drag_precise_x,
                        .precise_y            = drag_precise_y,
                        .has_precise_position = true,
                        .shift                = shift,
                        .alt                  = alt,
                        .control              = control,
                        .command              = command,
                    },
                };

                return true;
            }
        }

        raylib_last_drag_autoscroll_milliseconds = 0;

        if (has_background_work && !raylib_has_native_wakeup) {
            (void)platform_wait_for_wakeup_or_timeout(8);
            PollInputEvents();
            continue;
        }

        if (!raylib_has_native_wakeup && !IsWindowFocused() && !IsCursorOnScreen() && platform_file_watcher_is_watching()) {
            (void)platform_wait_for_wakeup_or_timeout(1000);
            PollInputEvents();
            continue;
        }

        EnableEventWaiting();
        PollInputEvents();
        DisableEventWaiting();
    }
}

void raylib_surface_clear_orphaned_wide_neighbor(Raylib_Surface *surface, int x, int y) {
    if (x < 0 || x >= surface->width || y < 0 || y >= surface->height) return;

    Raylib_Cell *row = &surface->cells[y * surface->width];

    if (row[x].codepoint == RAYLIB_WIDE_CONTINUATION_CODEPOINT && x > 0) {
        row[x - 1].codepoint       = ' ';
        row[x - 1].combining_count = 0;
    }

    if (x + 1 < surface->width && row[x + 1].codepoint == RAYLIB_WIDE_CONTINUATION_CODEPOINT) {
        row[x + 1].codepoint       = ' ';
        row[x + 1].combining_count = 0;
    }
}

void raylib_surface_set_cell_with_background(Raylib_Surface *surface, int x, int y, int codepoint, Render_Style style, bool has_background_style, Render_Style background_style) {
    if (x < 0 || x >= surface->width || y < 0 || y >= surface->height) return;
    if (!surface_clip_contains(&surface->clip, x, y)) return;

    raylib_surface_clear_orphaned_wide_neighbor(surface, x, y);

    Raylib_Cell *cell          = &surface->cells[y * surface->width + x];
    cell->codepoint            = codepoint;
    cell->combining_count      = 0;
    cell->style                = style;
    cell->has_background_style = has_background_style;
    cell->background_style     = background_style;
    cell->line_highlighted     = false;
}

void raylib_surface_set_cell(Raylib_Surface *surface, int x, int y, int codepoint, Render_Style style) {
    raylib_surface_set_cell_with_background(surface, x, y, codepoint, style, false, RENDER_STYLE_NORMAL);
}

bool raylib_cell_is_vertical_border(const Raylib_Cell *cell) {
    int codepoint = cell->codepoint;

    return codepoint == '|' || codepoint == '+' || codepoint == 0x2502 || codepoint == 0x251C || codepoint == 0x2524 || codepoint == 0x256D || codepoint == 0x256E || codepoint == 0x2570 || codepoint == 0x256F;
}

void raylib_surface_clear(Raylib_Surface *surface, Render_Style style) {
    int total_cells = surface->width * surface->height;

    for (int i = 0; i < total_cells; i++) {
        surface->cells[i].codepoint            = ' ';
        surface->cells[i].combining_count      = 0;
        surface->cells[i].style                = style;
        surface->cells[i].has_background_style = false;
        surface->cells[i].background_style     = RENDER_STYLE_NORMAL;
        surface->cells[i].line_highlighted     = false;
    }
}

void raylib_surface_fill_rectangle(Raylib_Surface *surface, int start_x, int start_y, int width, int height, Render_Style style) {
    for (int y = start_y; y < start_y + height; y++) {
        for (int x = start_x; x < start_x + width; x++) {
            raylib_surface_set_cell(surface, x, y, ' ', style);
        }
    }
}

void raylib_surface_draw_box_border(Raylib_Surface *surface, int start_x, int start_y, int width, int height, Render_Style style) {
    if (width <= 0 || height <= 0) return;

    int right_x  = start_x + width - 1;
    int bottom_y = start_y + height - 1;

    for (int y = start_y; y <= bottom_y; y++) {
        for (int x = start_x; x <= right_x; x++) {
            bool on_left   = (x == start_x);
            bool on_right  = (x == right_x);
            bool on_top    = (y == start_y);
            bool on_bottom = (y == bottom_y);

            if (!on_left && !on_right && !on_top && !on_bottom) continue;

            int codepoint = ' ';

            if (on_top && on_left) {
                codepoint = 0x256D;
            } else if (on_top && on_right) {
                codepoint = 0x256E;
            } else if (on_bottom && on_left) {
                codepoint = 0x2570;
            } else if (on_bottom && on_right) {
                codepoint = 0x256F;
            } else if (on_top || on_bottom) {
                codepoint = 0x2500;
            } else {
                codepoint = 0x2502;
            }

            raylib_surface_set_cell(surface, x, y, codepoint, style);
        }
    }
}

void raylib_surface_draw_horizontal_line(Raylib_Surface *surface, int start_x, int y, int width, Render_Style style) {
    if (y < 0 || y >= surface->height || width <= 0) return;

    for (int offset = 0; offset < width; offset++) {
        int x         = start_x + offset;
        int codepoint = 0x2500;

        if (x >= 0 && x < surface->width) {
            Raylib_Cell *existing = &surface->cells[y * surface->width + x];

            if (offset == 0 && raylib_cell_is_vertical_border(existing)) {
                codepoint = 0x251C;
            } else if (offset == width - 1 && width > 1 && raylib_cell_is_vertical_border(existing)) {
                codepoint = 0x2524;
            }
        }

        raylib_surface_set_cell(surface, x, y, codepoint, style);
    }
}

void raylib_surface_draw_vertical_line(Raylib_Surface *surface, int x, int start_y, int height, Render_Style style) {
    for (int offset = 0; offset < height; offset++) {
        raylib_surface_set_cell(surface, x, start_y + offset, 0x2502, style);
    }
}

void raylib_surface_dim_backdrop(Raylib_Surface *surface) {
    int total_cells = surface->width * surface->height;

    for (int i = 0; i < total_cells; i++) {
        Raylib_Cell *cell = &surface->cells[i];

        cell->has_background_style = false;
        cell->background_style     = RENDER_STYLE_NORMAL;
        cell->line_highlighted     = false;

        bool is_empty_normal = surface_is_backdrop_empty_cell(cell->style, 1, (cell->codepoint == ' ') ? ' ' : 0);

        if (!is_empty_normal) {
            cell->style = RENDER_STYLE_DIM;
        }
    }
}

void raylib_surface_highlight_line(Raylib_Surface *surface, int start_x, int y, int width) {
    if (y < 0 || y >= surface->height || width <= 0) return;

    for (int x = start_x; x < start_x + width; x++) {
        if (x < 0 || x >= surface->width) continue;

        if (!surface_clip_contains(&surface->clip, x, y)) continue;

        Raylib_Cell *cell = &surface->cells[y * surface->width + x];

        if (surface_style_allows_line_highlight(cell->style)) {
            cell->line_highlighted = true;
        }
    }
}

void raylib_surface_draw_shadow(Raylib_Surface *surface, int start_x, int start_y, int width, int height, Render_Style style) {
    if (width <= 0 || height <= 0) return;

    int right_shadow_x = start_x + width;

    for (int y = start_y + 1; y < start_y + height; y++) {
        raylib_surface_set_cell(surface, right_shadow_x, y, 0x2591, style);
    }

    int bottom_shadow_y = start_y + height;

    for (int x = start_x + 1; x <= start_x + width; x++) {
        raylib_surface_set_cell(surface, x, bottom_shadow_y, 0x2591, style);
    }
}

int raylib_decode_utf8_codepoint(String text, int byte_index, int span) {
    int validated_length = 0;

    if (!validate_utf8_sequence(text, byte_index, &validated_length) || validated_length <= 0) {
        return '?';
    }

    int effective_span = (span > 0 && span <= validated_length) ? span : validated_length;
    u32 codepoint      = utf8_decode_codepoint(text, byte_index, effective_span);

    if (codepoint < 32 || codepoint == 127) {
        return ' ';
    }

    return (int)codepoint;
}

void raylib_surface_draw_text(Raylib_Surface *surface, int start_x, int y, String text, Render_Style style, bool has_background_style, Render_Style background_style) {
    if (y < 0 || y >= surface->height || text.count <= 0) return;

    int min_x = 0;
    int max_x = surface->width;

    if (!surface_clip_horizontal_bounds(&surface->clip, y, surface->width, &min_x, &max_x)) return;
    if (start_x >= max_x) return;

    int byte_index          = 0;
    int column              = 0;
    int last_written_cell_x = -1;

    while (byte_index < text.count) {
        int x = start_x + column;

        if (x >= max_x) break;

        int span = utf8_character_byte_count(text, byte_index);

        if (span <= 0) break;

        int codepoint     = raylib_decode_utf8_codepoint(text, byte_index, span);
        int display_width = unicode_codepoint_display_width((u32)codepoint);

        if (display_width == 0) {
            if (last_written_cell_x >= min_x && last_written_cell_x < max_x && codepoint > 0) {
                Raylib_Cell *target_cell = &surface->cells[y * surface->width + last_written_cell_x];

                if (target_cell->combining_count < RAYLIB_MAXIMUM_COMBINING_MARKS) {
                    target_cell->combining_codepoints[target_cell->combining_count++] = codepoint;
                }
            }

            byte_index += span;
            continue;
        }

        if (display_width == 2) {
            if (x + 1 >= max_x) {
                if (x >= min_x) {
                    raylib_surface_set_cell_with_background(surface, x, y, ' ', style, has_background_style, background_style);
                }

                break;
            }

            if (x >= min_x) {
                raylib_surface_set_cell_with_background(surface, x, y, codepoint, style, has_background_style, background_style);
                raylib_surface_set_cell_with_background(surface, x + 1, y, RAYLIB_WIDE_CONTINUATION_CODEPOINT, style, has_background_style, background_style);
                last_written_cell_x = x;
            } else if (x + 1 >= min_x) {
                raylib_surface_set_cell_with_background(surface, x + 1, y, ' ', style, has_background_style, background_style);
                last_written_cell_x = -1;
            } else {
                last_written_cell_x = -1;
            }

            byte_index += span;
            column     += 2;
            continue;
        }

        if (x >= min_x) {
            raylib_surface_set_cell_with_background(surface, x, y, codepoint, style, has_background_style, background_style);
            last_written_cell_x = x;
        } else {
            last_written_cell_x = -1;
        }

        byte_index += span;
        column     += 1;
    }
}

Color raylib_color_from_theme_rgb(Theme_Rgb_Color color, u8 alpha) {
    return (Color) { color.red, color.green, color.blue, alpha };
}

bool raylib_rgb_colors_equal(Theme_Rgb_Color left, Theme_Rgb_Color right) {
    return left.red == right.red && left.green == right.green && left.blue == right.blue;
}

bool raylib_draw_vector_glyph(int codepoint, int pixel_x, float pixel_y, int cell_width, int cell_height, Color color) {
    int integer_pixel_y  = (int)roundf(pixel_y);
    int stroke_thickness = MAX(1, (int)roundf(raylib_logical_scale));
    int half_stroke      = stroke_thickness / 2;
    int center_x         = pixel_x + cell_width / 2 - half_stroke;
    int center_y         = integer_pixel_y + cell_height / 2 - half_stroke;

    switch (codepoint) {
        case 0x2500: {
            DrawRectangle(pixel_x, center_y, cell_width, stroke_thickness, color);
            return true;
        }

        case 0x2502: {
            DrawRectangle(center_x, integer_pixel_y, stroke_thickness, cell_height, color);
            return true;
        }

        case 0x2503: {
            int heavy_thickness = stroke_thickness * 3;
            int heavy_x         = pixel_x + cell_width / 2 - heavy_thickness / 2;

            DrawRectangle(heavy_x, integer_pixel_y, heavy_thickness, cell_height, color);

            return true;
        }

        case 0x256D: {
            DrawRectangle(center_x, center_y, cell_width - (center_x - pixel_x), stroke_thickness, color);
            DrawRectangle(center_x, center_y, stroke_thickness, cell_height - (center_y - integer_pixel_y), color);
            return true;
        }

        case 0x256E: {
            DrawRectangle(pixel_x, center_y, center_x - pixel_x + stroke_thickness, stroke_thickness, color);
            DrawRectangle(center_x, center_y, stroke_thickness, cell_height - (center_y - integer_pixel_y), color);
            return true;
        }

        case 0x2570: {
            DrawRectangle(center_x, center_y, cell_width - (center_x - pixel_x), stroke_thickness, color);
            DrawRectangle(center_x, integer_pixel_y, stroke_thickness, center_y - integer_pixel_y + stroke_thickness, color);
            return true;
        }

        case 0x256F: {
            DrawRectangle(pixel_x, center_y, center_x - pixel_x + stroke_thickness, stroke_thickness, color);
            DrawRectangle(center_x, integer_pixel_y, stroke_thickness, center_y - integer_pixel_y + stroke_thickness, color);
            return true;
        }

        case 0x251C: {
            DrawRectangle(center_x, integer_pixel_y, stroke_thickness, cell_height, color);
            DrawRectangle(center_x, center_y, cell_width - (center_x - pixel_x), stroke_thickness, color);
            return true;
        }

        case 0x2524: {
            DrawRectangle(center_x, integer_pixel_y, stroke_thickness, cell_height, color);
            DrawRectangle(pixel_x, center_y, center_x - pixel_x + stroke_thickness, stroke_thickness, color);
            return true;
        }

        case 0x2591: {
            DrawRectangle(pixel_x, integer_pixel_y, cell_width, cell_height, (Color) { color.r, color.g, color.b, 96 });
            return true;
        }

        case 0x25B8: {
            float glyph_center_x = (float)pixel_x + (float)cell_width * 0.5f;
            float glyph_center_y = pixel_y + (float)cell_height * 0.5f;
            float half_height    = MAX(3.0f, (float)cell_height * 0.22f);
            float half_width     = MAX(3.0f, (float)cell_width * 0.28f);
            Vector2 top          = { glyph_center_x - half_width * 0.5f, glyph_center_y - half_height };
            Vector2 bottom       = { glyph_center_x - half_width * 0.5f, glyph_center_y + half_height };
            Vector2 tip          = { glyph_center_x + half_width,        glyph_center_y };

            DrawTriangle(top, bottom, tip, color);

            return true;
        }

        case 0x25BE: {
            float glyph_center_x = (float)pixel_x + (float)cell_width * 0.5f;
            float glyph_center_y = pixel_y + (float)cell_height * 0.5f;
            float half_width     = MAX(3.0f, (float)cell_height * 0.22f);
            float half_height    = MAX(2.5f, (float)cell_width * 0.25f);
            Vector2 left         = { glyph_center_x - half_width, glyph_center_y - half_height * 0.5f };
            Vector2 right        = { glyph_center_x + half_width, glyph_center_y - half_height * 0.5f };
            Vector2 tip          = { glyph_center_x,              glyph_center_y + half_height };

            DrawTriangle(left, tip, right, color);

            return true;
        }

        case 0x258E: {
            int bar_width = MAX(2, cell_width / 4);
            DrawRectangle(pixel_x + 1, integer_pixel_y, bar_width, cell_height, color);
            return true;
        }

        case 0x2581: {
            int bar_height = MAX(2, cell_height / 7);
            int bar_width  = MAX(5, (cell_width * 5) / 8);
            DrawRectangle(pixel_x + 1, integer_pixel_y + cell_height - bar_height, bar_width, bar_height, color);
            return true;
        }

        case 0x2594: {
            int bar_height = MAX(2, cell_height / 7);
            int bar_width  = MAX(5, (cell_width * 5) / 8);
            DrawRectangle(pixel_x + 1, integer_pixel_y, bar_width, bar_height, color);
            return true;
        }

        default:
            return false;
    }
}

float raylib_snap_to_framebuffer_pixel(float coordinate) {
    return floorf(coordinate * raylib_framebuffer_scale + 0.5f) / raylib_framebuffer_scale;
}

float raylib_centered_text_y(float top_y, float container_height, bool bold) {
    float optical_center_y = (bold && raylib_has_bold_font)
        ? raylib_bold_font_optical_center_y
        : raylib_font_optical_center_y;

    return top_y + container_height * 0.5f - optical_center_y;
}

void raylib_draw_cell_glyph(int codepoint, int pixel_x, float pixel_y, bool bold, Color foreground_color) {
    if (codepoint <= ' ') return;

    if (raylib_draw_vector_glyph(codepoint, pixel_x, pixel_y, raylib_cell_width, raylib_cell_height, foreground_color)) {
        return;
    }

    raylib_note_unloaded_codepoint(codepoint);

    bool use_bold                        = (bold && raylib_has_bold_font);
    Font draw_font                       = use_bold ? raylib_bold_font : raylib_font;
    const Raylib_Font_Glyph_Cache *cache = use_bold ? &raylib_bold_font_glyph_cache : &raylib_font_glyph_cache;
    float draw_x                         = raylib_snap_to_framebuffer_pixel((float)pixel_x);
    float draw_y                         = raylib_snap_to_framebuffer_pixel(raylib_centered_text_y(pixel_y, (float)raylib_cell_height, bold));
    int glyph_index                      = raylib_font_glyph_cache_lookup(cache, codepoint);

    if (glyph_index >= 0 && glyph_index < draw_font.glyphCount && draw_font.glyphs != NULL && draw_font.recs != NULL && draw_font.baseSize > 0) {
        float scale_factor = (float)raylib_font_size / (float)draw_font.baseSize;
        Rectangle source_rectangle = {
            draw_font.recs[glyph_index].x - (float)draw_font.glyphPadding,
            draw_font.recs[glyph_index].y - (float)draw_font.glyphPadding,
            draw_font.recs[glyph_index].width + 2.0f * (float)draw_font.glyphPadding,
            draw_font.recs[glyph_index].height + 2.0f * (float)draw_font.glyphPadding,
        };
        Rectangle destination_rectangle = {
            draw_x + (float)draw_font.glyphs[glyph_index].offsetX * scale_factor - (float)draw_font.glyphPadding * scale_factor,
            draw_y + (float)draw_font.glyphs[glyph_index].offsetY * scale_factor - (float)draw_font.glyphPadding * scale_factor,
            (draw_font.recs[glyph_index].width + 2.0f * (float)draw_font.glyphPadding) * scale_factor,
            (draw_font.recs[glyph_index].height + 2.0f * (float)draw_font.glyphPadding) * scale_factor,
        };

        DrawTexturePro(draw_font.texture, source_rectangle, destination_rectangle, (Vector2) { 0.0f, 0.0f }, 0.0f, foreground_color);
        return;
    }

    DrawTextCodepoint(draw_font, codepoint, (Vector2) { draw_x, draw_y }, (float)raylib_font_size, foreground_color);
}

void raylib_draw_cell_glyphs(const Raylib_Cell *cell, int pixel_x, float pixel_y, bool bold, Color foreground_color) {
    if (!cell || cell->codepoint <= ' ') return;

    raylib_draw_cell_glyph(cell->codepoint, pixel_x, pixel_y, bold, foreground_color);

    for (u8 i = 0; i < cell->combining_count && i < RAYLIB_MAXIMUM_COMBINING_MARKS; i++) {
        int mark = cell->combining_codepoints[i];

        if (mark > 0) {
            raylib_draw_cell_glyph(mark, pixel_x, pixel_y, bold, foreground_color);
        }
    }
}

void raylib_draw_cursor_block(const Theme *theme, const Raylib_Cell *cell, Theme_Resolved_Style cell_style, int pixel_x, float pixel_y, int width_cells) {
    Theme_Resolved_Style cursor_block_style = theme_get_cached_resolved_style(theme, RENDER_STYLE_SECONDARY_CURSOR);
    Theme_Rgb_Color block_color             = cursor_block_style.background;
    Theme_Rgb_Color glyph_color             = cursor_block_style.foreground;

    if (raylib_rgb_colors_equal(cell_style.background, block_color)) {
        block_color = cell_style.foreground;
        glyph_color = cell_style.background;
    }

    DrawRectangle(pixel_x, (int)roundf(pixel_y), raylib_cell_width * width_cells, raylib_cell_height, raylib_color_from_theme_rgb(block_color, 255));
    raylib_draw_cell_glyphs(cell, pixel_x, pixel_y, cell_style.bold, raylib_color_from_theme_rgb(glyph_color, 255));
}

#define RAYLIB_MAXIMUM_SCROLL_REGIONS   8
#define RAYLIB_MAXIMUM_SCROLLBARS       8
#define RAYLIB_MAXIMUM_SEPARATORS       8
#define RAYLIB_MAXIMUM_INPUT_FIELDS     8
#define RAYLIB_MAXIMUM_DIALOG_BUTTONS   8
#define RAYLIB_MAXIMUM_SETTING_CONTROLS 32
#define RAYLIB_MAXIMUM_STATUS_BARS      4
#define RAYLIB_MAXIMUM_SPLIT_DIVIDERS   4

typedef struct raylib_scroll_region {
    Raylib_Surface surface;
    bool *selected_rows;
    int clip_x;
    int clip_y;
    int clip_width;
    int clip_height;
    float32 sub_row_offset;
    Render_Style background_style;
    bool in_dialog;
    int gutter_width;
} Raylib_Scroll_Region;

typedef struct raylib_scrollbar_draw {
    int track_x;
    int track_y;
    int track_height;
    float32 thumb_offset_rows;
    float32 thumb_height_rows;
    Render_Style style;
    bool active;
    bool in_dialog;
} Raylib_Scrollbar_Draw;

typedef struct raylib_status_bar_draw {
    int x;
    int y;
    int width;
    Render_Style style;
    bool active;
    String filename;
    String position_text;
    bool dirty;
    u8 external_state;
} Raylib_Status_Bar_Draw;

typedef struct raylib_split_divider_draw {
    int x;
    int y;
    int height;
    Render_Style style;
} Raylib_Split_Divider_Draw;

typedef struct raylib_dialog_panel {
    Raylib_Surface surface;
    int x;
    int y;
    int width;
    int height;
    String title;
    String badge;
    bool dim_backdrop;
    bool has_footer;
} Raylib_Dialog_Panel;

typedef struct raylib_dialog_separator {
    int x;
    int y;
    int width;
    Render_Style style;
} Raylib_Dialog_Separator;

typedef struct raylib_dialog_input_field {
    int x;
    int y;
    int width;
    bool active;
    bool compact_vertical;
} Raylib_Dialog_Input_Field;

typedef struct raylib_dialog_button {
    int x;
    int y;
    int width;
    String label;
    bool active;
} Raylib_Dialog_Button;

typedef struct raylib_setting_control {
    int local_x;
    int local_y;
    int width;
    int region_index;
    String plain_value;
    bool selected;
    bool is_boolean;
    bool boolean_value;
} Raylib_Setting_Control;

bool raylib_color_is_dark(Theme_Rgb_Color color) {
    int luminance = (int)color.red * 299 + (int)color.green * 587 + (int)color.blue * 114;
    return luminance < 128000;
}

Color raylib_color_shift_brightness(Theme_Rgb_Color color, int delta, u8 alpha) {
    int red   = MIN(255, MAX(0, (int)color.red + delta));
    int green = MIN(255, MAX(0, (int)color.green + delta));
    int blue  = MIN(255, MAX(0, (int)color.blue + delta));

    return (Color) { (u8)red, (u8)green, (u8)blue, alpha };
}

Color raylib_color_blend(Theme_Rgb_Color first, Theme_Rgb_Color second, float factor, u8 alpha) {
    float clamped = MIN(MAX(0.0f, factor), 1.0f);
    int red       = (int)roundf((float)first.red + ((float)second.red - (float)first.red) * clamped);
    int green     = (int)roundf((float)first.green + ((float)second.green - (float)first.green) * clamped);
    int blue      = (int)roundf((float)first.blue + ((float)second.blue - (float)first.blue) * clamped);

    return (Color) { (u8)MIN(255, MAX(0, red)), (u8)MIN(255, MAX(0, green)), (u8)MIN(255, MAX(0, blue)), alpha };
}

float raylib_roundness_for_radius(Rectangle rectangle, float pixel_radius) {
    float shortest = MIN(rectangle.width, rectangle.height);

    if (shortest <= 0.0f) return 0.0f;

    return MIN(MAX(0.0f, (pixel_radius * 2.0f) / shortest), 1.0f);
}

void raylib_draw_rounded_box_with_border(Rectangle rectangle, float corner_radius, float border_thickness, Color fill_color, Color border_color) {
    const int segments = 24;
    float outer_roundness = raylib_roundness_for_radius(rectangle, corner_radius);

    DrawRectangleRounded(rectangle, outer_roundness, segments, border_color);

    Rectangle inner_rectangle = {
        .x      = rectangle.x + border_thickness,
        .y      = rectangle.y + border_thickness,
        .width  = rectangle.width - border_thickness * 2.0f,
        .height = rectangle.height - border_thickness * 2.0f,
    };

    if (inner_rectangle.width <= 0.0f || inner_rectangle.height <= 0.0f) return;

    float inner_radius    = MAX(0.0f, corner_radius - border_thickness);
    float inner_roundness = raylib_roundness_for_radius(inner_rectangle, inner_radius);

    DrawRectangleRounded(inner_rectangle, inner_roundness, segments, fill_color);
}

void raylib_compute_dialog_layout_metrics(float *output_header_height, float *output_input_gap, float *output_input_height) {
    float header_height = roundf((float)raylib_cell_height * 1.65f);
    float input_gap     = roundf((float)raylib_cell_height * 0.35f);
    float input_height  = roundf((float)raylib_cell_height * 1.48f);

    if ((((int)input_height - raylib_cell_height) & 1) != 0) {
        input_height += 1.0f;
    }

    if (output_header_height != NULL) {
        *output_header_height = header_height;
    }

    if (output_input_gap != NULL) {
        *output_input_gap = input_gap;
    }

    if (output_input_height != NULL) {
        *output_input_height = input_height;
    }
}

Rectangle raylib_compute_dialog_input_rectangle(const Raylib_Dialog_Panel *panel, const Raylib_Dialog_Input_Field *field, int field_index, float header_height, float input_gap, float input_height) {
    float horizontal_inset = 0.5f * (float)raylib_cell_width;

    return (Rectangle) {
        .x      = (float)(field->x * raylib_cell_width) + horizontal_inset,
        .y      = (float)(panel->y * raylib_cell_height) + header_height + input_gap + (float)field_index * (input_height + input_gap),
        .width  = MAX(8.0f, (float)(field->width * raylib_cell_width) - horizontal_inset * 2.0f),
        .height = input_height,
    };
}

float raylib_dialog_row_pixel_y(const Raylib_Dialog_Panel *panel, int local_y, const Raylib_Dialog_Input_Field *input_fields, int input_field_count, float header_height, float input_gap, float input_height, float footer_top_y, float footer_bottom_y, bool center_footer_row) {
    int cell_y = panel->y + local_y;

    for (int field_index = 0; field_index < input_field_count; field_index++) {
        if (input_fields[field_index].y == cell_y) {
            Rectangle input_rectangle = raylib_compute_dialog_input_rectangle(panel, &input_fields[field_index], field_index, header_height, input_gap, input_height);
            return input_rectangle.y + (input_rectangle.height - (float)raylib_cell_height) * 0.5f;
        }
    }

    if (center_footer_row && local_y == panel->height - 2) {
        return footer_top_y + ((footer_bottom_y - footer_top_y) - (float)raylib_cell_height) * 0.5f;
    }

    return (float)(cell_y * raylib_cell_height);
}

void raylib_draw_soft_drop_shadow(Rectangle panel_rectangle, float corner_radius) {
    const int layer_count = 16;
    float maximum_spread  = 26.0f * raylib_logical_scale;
    float maximum_drop_y  = 10.0f * raylib_logical_scale;

    for (int i = 0; i < layer_count; i++) {
        float progress = (float)(layer_count - i) / (float)layer_count;
        float spread   = maximum_spread * progress;
        float drop_y   = maximum_drop_y * progress;
        float falloff  = 1.0f - progress;
        u8 alpha       = (u8)MAX(1, (int)roundf(1.0f + falloff * falloff * 19.0f));

        Rectangle shadow_rectangle = {
            .x      = panel_rectangle.x - spread,
            .y      = panel_rectangle.y - spread * 0.55f + drop_y,
            .width  = panel_rectangle.width + spread * 2.0f,
            .height = panel_rectangle.height + spread * 1.45f,
        };

        float shadow_radius    = corner_radius + spread * 0.65f;
        float shadow_roundness = raylib_roundness_for_radius(shadow_rectangle, shadow_radius);

        DrawRectangleRounded(shadow_rectangle, shadow_roundness, 24, (Color) { 0, 0, 0, alpha });
    }
}

void raylib_draw_utf8_text(String text, float pixel_x, float pixel_y, bool bold, Color color) {
    if (text.count <= 0) return;

    int byte_index = 0;

    while (byte_index < text.count) {
        int span      = utf8_character_byte_count(text, byte_index);
        int codepoint = raylib_decode_utf8_codepoint(text, byte_index, span);

        raylib_note_unloaded_codepoint(codepoint);

        byte_index += span;
    }

    char *cstring    = to_cstring_with_allocator(text, temporary_allocator);
    Font draw_font   = (bold && raylib_has_bold_font) ? raylib_bold_font : raylib_font;
    float draw_x     = raylib_snap_to_framebuffer_pixel(pixel_x);
    float draw_y     = raylib_snap_to_framebuffer_pixel(pixel_y);
    Vector2 position = { draw_x, draw_y };

    DrawTextEx(draw_font, cstring, position, (float)raylib_font_size, 0.0f, color);
}

float raylib_measure_utf8_text_width(String text, bool bold) {
    if (text.count <= 0) return 0.0f;

    char *cstring  = to_cstring_with_allocator(text, temporary_allocator);
    Font draw_font = (bold && raylib_has_bold_font) ? raylib_bold_font : raylib_font;
    Vector2 size   = MeasureTextEx(draw_font, cstring, (float)raylib_font_size, 0.0f);

    return size.x;
}

void raylib_draw_chevron(float center_x, float center_y, float half_width, float half_height, bool points_right, float stroke_thickness, Color color) {
    float direction = points_right ? 1.0f : -1.0f;
    Vector2 tip     = { center_x + direction * half_width, center_y };
    Vector2 top     = { center_x - direction * half_width, center_y - half_height };
    Vector2 bottom  = { center_x - direction * half_width, center_y + half_height };

    DrawLineEx(top, tip, stroke_thickness, color);
    DrawLineEx(tip, bottom, stroke_thickness, color);
}

Theme_Rgb_Color raylib_scrollbar_highlight_color(Theme_Rgb_Color thumb_rgb, bool surface_is_dark) {
    if (surface_is_dark) {
        thumb_rgb.red   = (u8)(thumb_rgb.red + (255 - thumb_rgb.red) / 4);
        thumb_rgb.green = (u8)(thumb_rgb.green + (255 - thumb_rgb.green) / 4);
        thumb_rgb.blue  = (u8)(thumb_rgb.blue + (255 - thumb_rgb.blue) / 4);
    } else {
        thumb_rgb.red   = (u8)((thumb_rgb.red * 3) / 4);
        thumb_rgb.green = (u8)((thumb_rgb.green * 3) / 4);
        thumb_rgb.blue  = (u8)((thumb_rgb.blue * 3) / 4);
    }

    return thumb_rgb;
}

void raylib_draw_scrollbar_capsule_right_aligned(float right_edge_x, float top_y, float width, float height, float minimum_y, float maximum_y, Color color) {
    float scale             = (raylib_framebuffer_scale > 0.0f) ? raylib_framebuffer_scale : 1.0f;
    float snapped_width     = MAX(2.0f, roundf(width * scale)) / scale;
    float snapped_right     = floorf(right_edge_x * scale + 0.5f) / scale;
    float snapped_x         = snapped_right - snapped_width;
    float snapped_minimum_y = floorf(minimum_y * scale + 0.5f) / scale;
    float snapped_maximum_y = floorf(maximum_y * scale + 0.5f) / scale;
    float snapped_y         = floorf(top_y * scale + 0.5f) / scale;
    float snapped_bottom    = floorf((top_y + height) * scale + 0.5f) / scale;
    float snapped_height    = MAX(snapped_width, snapped_bottom - snapped_y);

    if (snapped_y + snapped_height > snapped_maximum_y) {
        snapped_y = MAX(snapped_minimum_y, snapped_maximum_y - snapped_height);
    }

    snapped_height = MIN(snapped_height, MAX(0.0f, snapped_maximum_y - snapped_y));

    if (snapped_height <= 0.0f) return;

    DrawRectangleRounded((Rectangle) { snapped_x, snapped_y, snapped_width, snapped_height }, 1.0f, 16, color);
}

void raylib_draw_scrollbar(const Theme *theme, const Raylib_Scrollbar_Draw *scrollbar, bool scrollbar_hovered, bool surface_is_dark, int viewport_width, Color track_color) {
    float right_edge_x    = raylib_scrollbar_right_edge_x(scrollbar->track_x, scrollbar->in_dialog, viewport_width);
    float scrollbar_width = raylib_scrollbar_width();
    float track_y         = (float)(scrollbar->track_y * raylib_cell_height);
    float track_height    = (float)(scrollbar->track_height * raylib_cell_height);
    float track_bottom    = track_y + track_height;

    raylib_draw_scrollbar_capsule_right_aligned(right_edge_x, track_y, scrollbar_width, track_height, track_y, track_bottom, track_color);

    Theme_Resolved_Style resolved = theme_resolve_style_rgb(theme, scrollbar->style, false, RENDER_STYLE_NORMAL, false);
    Theme_Rgb_Color thumb_rgb     = resolved.foreground;

    if (scrollbar->active || scrollbar_hovered) {
        thumb_rgb = raylib_scrollbar_highlight_color(thumb_rgb, surface_is_dark);
    }

    Color thumb_color  = raylib_color_from_theme_rgb(thumb_rgb, 255);
    float thumb_y      = track_y + scrollbar->thumb_offset_rows * (float)raylib_cell_height;
    float thumb_height = scrollbar->thumb_height_rows * (float)raylib_cell_height;
    float thumb_bottom = MIN(track_bottom, thumb_y + thumb_height);

    thumb_y      = MIN(MAX(track_y, thumb_y), track_bottom);
    thumb_height = MAX(0.0f, thumb_bottom - thumb_y);

    raylib_draw_scrollbar_capsule_right_aligned(right_edge_x, thumb_y, scrollbar_width, thumb_height, track_y, track_bottom, thumb_color);
}

void raylib_ensure_persistent_base_buffers(int required_cells) {
    if (required_cells <= raylib_persistent_base_capacity) return;

    s64 old_cells_bytes    = (s64)sizeof(Raylib_Cell) * (s64)raylib_persistent_base_capacity;
    s64 new_cells_bytes    = (s64)sizeof(Raylib_Cell) * (s64)required_cells;
    s64 old_resolved_bytes = (s64)sizeof(Theme_Resolved_Style) * (s64)raylib_persistent_base_capacity;
    s64 new_resolved_bytes = (s64)sizeof(Theme_Resolved_Style) * (s64)required_cells;

    raylib_persistent_base_cells    = memory_resize(default_allocator, raylib_persistent_base_cells, old_cells_bytes, new_cells_bytes);
    raylib_persistent_base_resolved = memory_resize(default_allocator, raylib_persistent_base_resolved, old_resolved_bytes, new_resolved_bytes);
    raylib_persistent_base_capacity = required_cells;
}

void raylib_ensure_persistent_panel_buffers(int required_cells) {
    if (required_cells <= raylib_persistent_panel_capacity) return;

    s64 old_cells_bytes    = (s64)sizeof(Raylib_Cell) * (s64)raylib_persistent_panel_capacity;
    s64 new_cells_bytes    = (s64)sizeof(Raylib_Cell) * (s64)required_cells;
    s64 old_resolved_bytes = (s64)sizeof(Theme_Resolved_Style) * (s64)raylib_persistent_panel_capacity;
    s64 new_resolved_bytes = (s64)sizeof(Theme_Resolved_Style) * (s64)required_cells;

    raylib_persistent_panel_cells    = memory_resize(default_allocator, raylib_persistent_panel_cells, old_cells_bytes, new_cells_bytes);
    raylib_persistent_panel_resolved = memory_resize(default_allocator, raylib_persistent_panel_resolved, old_resolved_bytes, new_resolved_bytes);
    raylib_persistent_panel_capacity = required_cells;
}

Theme_Resolved_Style *raylib_ensure_persistent_region_resolved_buffer(int required_cells) {
    if (required_cells > raylib_persistent_region_resolved_capacity) {
        s64 old_bytes = (s64)sizeof(Theme_Resolved_Style) * (s64)raylib_persistent_region_resolved_capacity;
        s64 new_bytes = (s64)sizeof(Theme_Resolved_Style) * (s64)required_cells;

        raylib_persistent_region_resolved          = memory_resize(default_allocator, raylib_persistent_region_resolved, old_bytes, new_bytes);
        raylib_persistent_region_resolved_capacity = required_cells;
    }

    return raylib_persistent_region_resolved;
}

void raylib_finish_pending_font_reload(void) {
    if (!raylib_needs_font_reload || raylib_pending_codepoints.count <= 0) return;

    int previous_extra_count = raylib_extra_codepoints.count;

    for (int i = 0; i < raylib_pending_codepoints.count; i++) {
        int codepoint = raylib_pending_codepoints.data[i];

        if (!raylib_codepoint_set_contains(&raylib_extra_codepoint_set, codepoint) && !raylib_codepoint_set_contains(&raylib_missing_codepoint_set, codepoint)) {
            raylib_codepoint_set_insert(&raylib_extra_codepoint_set, codepoint);
            array_int_add(&raylib_extra_codepoints, codepoint);
        }
    }

    raylib_pending_codepoints.count = 0;
    raylib_codepoint_set_clear(&raylib_pending_codepoint_set);
    raylib_needs_font_reload        = false;

    raylib_load_fonts();

    for (int i = raylib_extra_codepoints.count - 1; i >= previous_extra_count; i--) {
        int codepoint = raylib_extra_codepoints.data[i];

        if (!raylib_font_has_codepoint(raylib_font, codepoint)) {
            raylib_codepoint_set_insert(&raylib_missing_codepoint_set, codepoint);
            array_int_add(&raylib_missing_codepoints, codepoint);
            array_int_remove(&raylib_extra_codepoints, i);
        }
    }

    raylib_codepoint_set_rebuild_from_array(&raylib_extra_codepoint_set, &raylib_extra_codepoints);
    raylib_needs_redraw_after_font_reload = true;
    raylib_enqueue_event((Input_Event) { .kind = INPUT_EVENT_WAKEUP });

#if defined(__linux__) || defined(__APPLE__) || defined(__OpenBSD__)
    if (raylib_has_native_wakeup) {
        raylib_post_native_empty_event();
    }
#endif
}

void raylib_renderer_present(const Draw_Command_Buffer *command_buffer) {
    if (!IsWindowReady() || command_buffer->viewport_width <= 0 || command_buffer->viewport_height <= 0) {
        return;
    }

    raylib_needs_redraw_after_font_reload = false;

    if (raylib_sync_display_scale()) {
        raylib_needs_redraw_after_font_reload = true;
    }

    raylib_pending_codepoints.count = 0;
    raylib_codepoint_set_clear(&raylib_pending_codepoint_set);
    raylib_needs_font_reload        = false;

    int width       = command_buffer->viewport_width;
    int height      = command_buffer->viewport_height;
    int total_cells = width * height;

    raylib_previous_viewport_width  = width;
    raylib_previous_viewport_height = height;

    const Theme *theme = get_active_theme();

    raylib_ensure_persistent_base_buffers(total_cells);

    Raylib_Surface surface = {
        .width  = width,
        .height = height,
        .cells  = raylib_persistent_base_cells,
    };

    Raylib_Scroll_Region scroll_regions[RAYLIB_MAXIMUM_SCROLL_REGIONS];
    int scroll_region_count                  = 0;
    int active_scroll_region_index           = -1;
    Raylib_Scroll_Region *active_scroll_region = NULL;

    Raylib_Scrollbar_Draw scrollbars[RAYLIB_MAXIMUM_SCROLLBARS];
    int scrollbar_count = 0;

    Raylib_Dialog_Panel dialog_panel = { 0 };
    bool has_dialog_panel            = false;

    Raylib_Dialog_Separator separators[RAYLIB_MAXIMUM_SEPARATORS];
    int separator_count = 0;

    Raylib_Dialog_Input_Field input_fields[RAYLIB_MAXIMUM_INPUT_FIELDS];
    int input_field_count = 0;

    Raylib_Dialog_Button dialog_buttons[RAYLIB_MAXIMUM_DIALOG_BUTTONS];
    int dialog_button_count = 0;

    Raylib_Setting_Control setting_controls[RAYLIB_MAXIMUM_SETTING_CONTROLS];
    int setting_control_count = 0;

    Raylib_Status_Bar_Draw status_bars[RAYLIB_MAXIMUM_STATUS_BARS];
    int status_bar_count = 0;

    Raylib_Split_Divider_Draw split_dividers[RAYLIB_MAXIMUM_SPLIT_DIVIDERS];
    int split_divider_count = 0;

    bool starts_with_clear = (command_buffer->commands.count > 0 && command_buffer->commands.data[0].kind == DRAW_COMMAND_CLEAR);
    bool base_surface_dirty = false;

    if (!starts_with_clear) {
        raylib_surface_clear(&surface, RENDER_STYLE_NORMAL);
    }

    for (int i = 0; i < command_buffer->commands.count; i++) {
        const Draw_Command *command = &command_buffer->commands.data[i];

        Raylib_Surface *target_surface = &surface;
        int offset_x                   = 0;
        int offset_y                   = 0;

        if (active_scroll_region != NULL) {
            target_surface = &active_scroll_region->surface;
            offset_x       = active_scroll_region->clip_x;
            offset_y       = active_scroll_region->clip_y;
        } else if (has_dialog_panel) {
            target_surface = &dialog_panel.surface;
            offset_x       = dialog_panel.x;
            offset_y       = dialog_panel.y;
        }

        switch (command->kind) {
            case DRAW_COMMAND_CLEAR:
                raylib_surface_clear(&surface, command->style);
                break;

            case DRAW_COMMAND_RECTANGLE:
                raylib_surface_fill_rectangle(target_surface, command->x - offset_x, command->y - offset_y, command->width, command->height, command->style);
                if (target_surface == &surface) base_surface_dirty = true;
                break;

            case DRAW_COMMAND_BOX_BORDER:
                raylib_surface_draw_box_border(target_surface, command->x - offset_x, command->y - offset_y, command->width, command->height, command->style);
                if (target_surface == &surface) base_surface_dirty = true;
                break;

            case DRAW_COMMAND_HORIZONTAL_LINE:
                raylib_surface_draw_horizontal_line(target_surface, command->x - offset_x, command->y - offset_y, command->width, command->style);
                if (target_surface == &surface) base_surface_dirty = true;
                break;

            case DRAW_COMMAND_VERTICAL_LINE:
                raylib_surface_draw_vertical_line(target_surface, command->x - offset_x, command->y - offset_y, command->height, command->style);
                if (target_surface == &surface) base_surface_dirty = true;
                break;

            case DRAW_COMMAND_TEXT:
                raylib_surface_draw_text(target_surface, command->x - offset_x, command->y - offset_y, command->text, command->style, command->has_background_style, command->background_style);
                if (target_surface == &surface) base_surface_dirty = true;
                break;

            case DRAW_COMMAND_DIM_BACKDROP:
                raylib_surface_dim_backdrop(&surface);
                base_surface_dirty = true;
                break;

            case DRAW_COMMAND_SHADOW:
                raylib_surface_draw_shadow(&surface, command->x, command->y, command->width, command->height, command->style);
                base_surface_dirty = true;
                break;

            case DRAW_COMMAND_HIGHLIGHT_LINE:
                raylib_surface_highlight_line(target_surface, command->x - offset_x, command->y - offset_y, command->width);
                if (target_surface == &surface) base_surface_dirty = true;
                break;

            case DRAW_COMMAND_SET_CLIP:
                surface.clip = (Surface_Clip_Rect) {
                    .x      = command->x,
                    .y      = command->y,
                    .width  = command->width,
                    .height = command->height,
                    .active = true,
                };
                break;

            case DRAW_COMMAND_CLEAR_CLIP:
                surface.clip.active = false;
                break;

            case DRAW_COMMAND_SET_CURSOR:
                surface.cursor_x       = command->x;
                surface.cursor_y       = command->y;
                surface.cursor_visible = command->cursor_visible;
                break;

            case DRAW_COMMAND_BEGIN_SCROLL_REGION: {
                if (scroll_region_count >= RAYLIB_MAXIMUM_SCROLL_REGIONS || command->width <= 0 || command->height <= 0) {
                    active_scroll_region       = NULL;
                    active_scroll_region_index = -1;
                    break;
                }

                int region_width  = command->width;
                int region_height = command->height + 1;
                int region_cells  = region_width * region_height;

                active_scroll_region_index   = scroll_region_count;
                Raylib_Scroll_Region *region = &scroll_regions[scroll_region_count++];

                bool *selected_rows = memory_allocate_uninitialized(temporary_allocator, (s64)sizeof(bool) * (s64)region_height);
                memset(selected_rows, 0, sizeof(bool) * (size_t)region_height);

                *region = (Raylib_Scroll_Region) {
                    .surface = {
                        .width  = region_width,
                        .height = region_height,
                        .cells  = memory_allocate_uninitialized(temporary_allocator, (s64)sizeof(Raylib_Cell) * (s64)region_cells),
                    },
                    .selected_rows    = selected_rows,
                    .clip_x           = command->x,
                    .clip_y           = command->y,
                    .clip_width       = command->width,
                    .clip_height      = command->height,
                    .sub_row_offset   = command->offset_y,
                    .background_style = command->style,
                    .in_dialog        = has_dialog_panel,
                    .gutter_width     = command->gutter_width,
                };

                raylib_surface_clear(&region->surface, command->style);

                active_scroll_region = region;
            } break;

            case DRAW_COMMAND_END_SCROLL_REGION:
                active_scroll_region       = NULL;
                active_scroll_region_index = -1;
                break;

            case DRAW_COMMAND_SCROLLBAR: {
                if (scrollbar_count >= RAYLIB_MAXIMUM_SCROLLBARS) break;

                scrollbars[scrollbar_count++] = (Raylib_Scrollbar_Draw) {
                    .track_x           = command->x,
                    .track_y           = command->y,
                    .track_height      = command->height,
                    .thumb_offset_rows = command->offset_y,
                    .thumb_height_rows = command->thumb_height,
                    .style             = command->style,
                    .active            = command->active,
                    .in_dialog         = has_dialog_panel,
                };
            } break;

            case DRAW_COMMAND_DIALOG_PANEL: {
                if (command->width <= 0 || command->height <= 0) break;

                int panel_cells = command->width * command->height;

                raylib_ensure_persistent_panel_buffers(panel_cells);

                dialog_panel = (Raylib_Dialog_Panel) {
                    .surface = {
                        .width  = command->width,
                        .height = command->height,
                        .cells  = raylib_persistent_panel_cells,
                    },
                    .x            = command->x,
                    .y            = command->y,
                    .width        = command->width,
                    .height       = command->height,
                    .title        = command->text,
                    .badge        = command->secondary_text,
                    .dim_backdrop = command->dim_backdrop,
                    .has_footer   = command->has_footer,
                };

                raylib_surface_clear(&dialog_panel.surface, RENDER_STYLE_DIALOG_BACKGROUND);
                has_dialog_panel = true;
            } break;

            case DRAW_COMMAND_DIALOG_SEPARATOR: {
                if (separator_count >= RAYLIB_MAXIMUM_SEPARATORS) break;

                separators[separator_count++] = (Raylib_Dialog_Separator) {
                    .x     = command->x,
                    .y     = command->y,
                    .width = command->width,
                    .style = command->style,
                };
            } break;

            case DRAW_COMMAND_DIALOG_INPUT_FIELD: {
                if (input_field_count >= RAYLIB_MAXIMUM_INPUT_FIELDS) break;

                input_fields[input_field_count++] = (Raylib_Dialog_Input_Field) {
                    .x                = command->x,
                    .y                = command->y,
                    .width            = command->width,
                    .active           = command->active,
                    .compact_vertical = command->compact_vertical,
                };
            } break;

            case DRAW_COMMAND_DIALOG_SELECTED_ROW: {
                if (active_scroll_region != NULL) {
                    int local_y = command->y - active_scroll_region->clip_y;

                    if (local_y >= 0 && local_y < active_scroll_region->surface.height) {
                        active_scroll_region->selected_rows[local_y] = true;
                    }
                } else {
                    raylib_surface_fill_rectangle(target_surface, command->x - offset_x, command->y - offset_y, command->width, 1, command->style);
                }
            } break;

            case DRAW_COMMAND_DIALOG_BUTTON: {
                if (dialog_button_count >= RAYLIB_MAXIMUM_DIALOG_BUTTONS) break;

                dialog_buttons[dialog_button_count++] = (Raylib_Dialog_Button) {
                    .x      = command->x,
                    .y      = command->y,
                    .width  = command->width,
                    .label  = command->text,
                    .active = command->active,
                };
            } break;

            case DRAW_COMMAND_DIALOG_SETTING_VALUE: {
                if (active_scroll_region != NULL && setting_control_count < RAYLIB_MAXIMUM_SETTING_CONTROLS) {
                    setting_controls[setting_control_count++] = (Raylib_Setting_Control) {
                        .local_x       = command->x - active_scroll_region->clip_x,
                        .local_y       = command->y - active_scroll_region->clip_y,
                        .width         = command->width,
                        .region_index  = active_scroll_region_index,
                        .plain_value   = command->secondary_text,
                        .selected      = command->active,
                        .is_boolean    = command->setting_is_boolean,
                        .boolean_value = command->setting_boolean_value,
                    };
                } else {
                    raylib_surface_draw_text(target_surface, command->x - offset_x, command->y - offset_y, command->text, command->style, false, RENDER_STYLE_NORMAL);
                    if (target_surface == &surface) base_surface_dirty = true;
                }
            } break;

            case DRAW_COMMAND_STATUS_BAR: {
                if (status_bar_count >= RAYLIB_MAXIMUM_STATUS_BARS) break;

                status_bars[status_bar_count++] = (Raylib_Status_Bar_Draw) {
                    .x              = command->x,
                    .y              = command->y,
                    .width          = command->width,
                    .style          = command->style,
                    .active         = command->active,
                    .filename       = command->text,
                    .position_text  = command->secondary_text,
                    .dirty          = command->status_dirty,
                    .external_state = command->status_external_state,
                };
            } break;

            case DRAW_COMMAND_SPLIT_DIVIDER: {
                if (split_divider_count >= RAYLIB_MAXIMUM_SPLIT_DIVIDERS) break;

                split_dividers[split_divider_count++] = (Raylib_Split_Divider_Draw) {
                    .x      = command->x,
                    .y      = command->y,
                    .height = command->height,
                    .style  = command->style,
                };
            } break;
        }
    }

    Theme_Resolved_Style *resolved_cells = raylib_persistent_base_resolved;

    if (base_surface_dirty) {
        for (int i = 0; i < total_cells; i++) {
            Raylib_Cell *cell = &surface.cells[i];
            resolved_cells[i] = theme_resolve_style_rgb(theme, cell->style, cell->has_background_style, cell->background_style, cell->line_highlighted);
        }
    }

    Theme_Resolved_Style normal_style = theme_get_cached_resolved_style(theme, RENDER_STYLE_NORMAL);
    Color normal_background           = raylib_color_from_theme_rgb(normal_style.background, 255);

    BeginDrawing();
    ClearBackground(normal_background);

    float stroke_thickness   = MAX(1.0f, roundf(raylib_logical_scale));
    Vector2 mouse_position   = GetMousePosition();
    bool cursor_on_screen    = IsCursorOnScreen();
    int desired_cursor       = MOUSE_CURSOR_DEFAULT;
    bool normal_is_dark      = raylib_color_is_dark(normal_style.background);
    bool normal_cursor_drawn = false;

    for (int region_index = 0; region_index < scroll_region_count; region_index++) {
        Raylib_Scroll_Region *region = &scroll_regions[region_index];

        if (region->in_dialog) continue;

        int region_width  = region->surface.width;
        int region_height = region->surface.height;
        int region_cells  = region_width * region_height;

        Theme_Resolved_Style *region_resolved = raylib_ensure_persistent_region_resolved_buffer(region_cells);

        for (int i = 0; i < region_cells; i++) {
            Raylib_Cell *cell  = &region->surface.cells[i];
            region_resolved[i] = theme_resolve_style_rgb(theme, cell->style, cell->has_background_style, cell->background_style, cell->line_highlighted);
        }

        int clip_pixel_x      = region->clip_x * raylib_cell_width;
        int clip_pixel_y      = region->clip_y * raylib_cell_height;
        int clip_pixel_width  = (region->clip_x + region->clip_width >= width)
            ? MAX(region->clip_width * raylib_cell_width, (int)ceilf(raylib_canvas_width()) - clip_pixel_x)
            : (region->clip_width * raylib_cell_width);
        int clip_pixel_height = region->clip_height * raylib_cell_height;
        int pixel_shift_y     = (int)roundf(region->sub_row_offset * (float)raylib_cell_height);

        BeginScissorMode(clip_pixel_x, clip_pixel_y, clip_pixel_width, clip_pixel_height);

        if (region->gutter_width > 0) {
            int gutter_pixel_width = MIN(region->gutter_width, region->clip_width) * raylib_cell_width;

            if (gutter_pixel_width > 0) {
                Color gutter_background = raylib_color_shift_brightness(normal_style.background, normal_is_dark ? -4 : -5, 255);
                Color gutter_hairline   = raylib_color_blend(normal_style.background, normal_style.foreground, 0.14f, 255);
                float divider_x         = (float)(clip_pixel_x + gutter_pixel_width) - stroke_thickness * 0.5f;

                DrawRectangle(clip_pixel_x, clip_pixel_y, gutter_pixel_width, clip_pixel_height, gutter_background);
                DrawLineEx((Vector2) { divider_x, (float)clip_pixel_y }, (Vector2) { divider_x, (float)(clip_pixel_y + clip_pixel_height) }, stroke_thickness, gutter_hairline);
            }
        }

        for (int y = 0; y < region_height; y++) {
            int row_pixel_y = clip_pixel_y + y * raylib_cell_height - pixel_shift_y;
            int x           = 0;

            while (x < region_width) {
                Theme_Rgb_Color run_color = region_resolved[y * region_width + x].background;
                int run_start             = x;

                x += 1;

                while (x < region_width && raylib_rgb_colors_equal(region_resolved[y * region_width + x].background, run_color)) {
                    x += 1;
                }

                if (!raylib_rgb_colors_equal(run_color, normal_style.background)) {
                    int run_pixel_x     = clip_pixel_x + run_start * raylib_cell_width;
                    int run_pixel_width = (x == region_width && region->clip_x + region->clip_width >= width)
                        ? MAX((x - run_start) * raylib_cell_width, (clip_pixel_x + clip_pixel_width) - run_pixel_x)
                        : ((x - run_start) * raylib_cell_width);

                    DrawRectangle(run_pixel_x, row_pixel_y, run_pixel_width, raylib_cell_height, raylib_color_from_theme_rgb(run_color, 255));
                }
            }
        }

        for (int y = 0; y < region_height; y++) {
            int row_pixel_y = clip_pixel_y + y * raylib_cell_height - pixel_shift_y;

            for (int x = 0; x < region_width; x++) {
                Raylib_Cell *cell = &region->surface.cells[y * region_width + x];

                if (cell->codepoint <= ' ') continue;

                Theme_Resolved_Style resolved = region_resolved[y * region_width + x];
                Color foreground_color        = raylib_color_from_theme_rgb(resolved.foreground, 255);
                int pixel_x                   = clip_pixel_x + x * raylib_cell_width;

                raylib_draw_cell_glyphs(cell, pixel_x, (float)row_pixel_y, resolved.bold, foreground_color);
            }
        }

        if (!has_dialog_panel && surface.cursor_visible &&
            surface.cursor_x >= region->clip_x && surface.cursor_x < region->clip_x + region->clip_width &&
            surface.cursor_y >= region->clip_y && surface.cursor_y < region->clip_y + region->surface.height) {
            int cursor_local_x                     = surface.cursor_x - region->clip_x;
            int cursor_local_y                     = surface.cursor_y - region->clip_y;
            int cursor_cell_index                  = cursor_local_y * region_width + cursor_local_x;
            Raylib_Cell *cursor_cell               = &region->surface.cells[cursor_cell_index];
            Theme_Resolved_Style cursor_cell_style = region_resolved[cursor_cell_index];
            int cursor_pixel_x                     = surface.cursor_x * raylib_cell_width;
            int cursor_pixel_y                     = clip_pixel_y + cursor_local_y * raylib_cell_height - pixel_shift_y;
            int cursor_width_cells                 = (cursor_local_x + 1 < region_width && region->surface.cells[cursor_cell_index + 1].codepoint == RAYLIB_WIDE_CONTINUATION_CODEPOINT) ? 2 : 1;

            raylib_draw_cursor_block(theme, cursor_cell, cursor_cell_style, cursor_pixel_x, (float)cursor_pixel_y, cursor_width_cells);

            normal_cursor_drawn = true;
        }

        EndScissorMode();
    }

    for (int divider_index = 0; divider_index < split_divider_count; divider_index++) {
        Raylib_Split_Divider_Draw *divider = &split_dividers[divider_index];
        Theme_Resolved_Style divider_style = theme_resolve_style_rgb(theme, divider->style, false, RENDER_STYLE_NORMAL, false);
        Color divider_color                = raylib_color_blend(normal_style.background, divider_style.foreground, 0.35f, 255);
        float divider_x                    = (float)(divider->x * raylib_cell_width) + (float)raylib_cell_width * 0.5f;
        float divider_y                    = (float)(divider->y * raylib_cell_height);
        float divider_height               = (divider->y + divider->height >= height)
            ? MAX((float)(divider->height * raylib_cell_height), (float)GetScreenHeight() - divider_y)
            : (float)(divider->height * raylib_cell_height);

        DrawLineEx((Vector2) { divider_x, divider_y }, (Vector2) { divider_x, divider_y + divider_height }, stroke_thickness, divider_color);
    }

    Theme_Resolved_Style accent_style = theme_resolve_style_rgb(theme, RENDER_STYLE_DIALOG_TITLE, false, RENDER_STYLE_NORMAL, false);
    Color status_accent_color         = raylib_color_from_theme_rgb(accent_style.foreground, 255);

    for (int bar_index = 0; bar_index < status_bar_count; bar_index++) {
        Raylib_Status_Bar_Draw *status_bar = &status_bars[bar_index];
        Theme_Resolved_Style bar_style     = theme_resolve_style_rgb(theme, status_bar->style, false, RENDER_STYLE_NORMAL, false);
        float bar_x                        = (float)(status_bar->x * raylib_cell_width);
        float bar_y                        = (float)(status_bar->y * raylib_cell_height);
        float bar_width                    = (status_bar->x + status_bar->width >= width)
            ? MAX((float)(status_bar->width * raylib_cell_width), (float)GetScreenWidth() - bar_x)
            : (float)(status_bar->width * raylib_cell_width);
        float bar_height                   = (status_bar->y == height - 1)
            ? MAX((float)raylib_cell_height, (float)GetScreenHeight() - bar_y)
            : (float)raylib_cell_height;

        Color bar_background = (status_bar_count > 1 && !status_bar->active)
            ? raylib_color_blend(bar_style.background, normal_style.background, 0.35f, 255)
            : raylib_color_from_theme_rgb(bar_style.background, 255);
        Color bar_foreground = raylib_color_from_theme_rgb(bar_style.foreground, 255);
        Color hairline_color = raylib_color_blend(bar_style.background, bar_style.foreground, 0.18f, 255);

        DrawRectangle((int)roundf(bar_x), (int)roundf(bar_y), (int)roundf(bar_width), (int)roundf(bar_height), bar_background);
        DrawLineEx((Vector2) { bar_x, bar_y + stroke_thickness * 0.5f }, (Vector2) { bar_x + bar_width, bar_y + stroke_thickness * 0.5f }, stroke_thickness, hairline_color);

        if (status_bar_count > 1 && status_bar->active) {
            float indicator_height = MAX(2.0f, 2.0f * raylib_logical_scale);
            DrawRectangle((int)roundf(bar_x), (int)roundf(bar_y), (int)roundf(bar_width), (int)roundf(indicator_height), status_accent_color);
        }

        float horizontal_padding = MAX(8.0f, 0.9f * (float)raylib_cell_width);
        float left_limit_x       = bar_x + bar_width - horizontal_padding;

        if (status_bar->position_text.count > 0) {
            float position_width = raylib_measure_utf8_text_width(status_bar->position_text, false);
            float position_x     = bar_x + bar_width - horizontal_padding - position_width;

            if (position_x > bar_x + horizontal_padding) {
                float position_y = raylib_centered_text_y(bar_y, bar_height, false);

                raylib_draw_utf8_text(status_bar->position_text, position_x, position_y, false, bar_foreground);
                left_limit_x = position_x - horizontal_padding;
            }
        }

        int left_clip_width = MAX(0, (int)floorf(left_limit_x - bar_x));

        if (left_clip_width > 0) {
            BeginScissorMode((int)floorf(bar_x), (int)floorf(bar_y), left_clip_width, (int)ceilf(bar_height));

            float cursor_x = bar_x + horizontal_padding;

            if (status_bar->dirty) {
                float dot_radius = MAX(3.0f, 3.2f * raylib_logical_scale);

                DrawCircleV((Vector2) { cursor_x + dot_radius, bar_y + bar_height * 0.5f }, dot_radius, status_accent_color);
                cursor_x += dot_radius * 2.0f + 7.0f * raylib_logical_scale;
            }

            if (status_bar->filename.count > 0) {
                float filename_y     = raylib_centered_text_y(bar_y, bar_height, status_bar->active);
                float filename_width = raylib_measure_utf8_text_width(status_bar->filename, status_bar->active);

                raylib_draw_utf8_text(status_bar->filename, cursor_x, filename_y, status_bar->active, bar_foreground);
                cursor_x += filename_width + 10.0f * raylib_logical_scale;
            }

            if (status_bar->external_state != 0) {
                String badge_text      = (status_bar->external_state == 2) ? string_from_constant_cstring("deleted") : string_from_constant_cstring("changed");
                float badge_text_width = raylib_measure_utf8_text_width(badge_text, false);
                float badge_padding_x  = 7.0f * raylib_logical_scale;
                float badge_height     = MIN(bar_height - 4.0f * raylib_logical_scale, (float)raylib_font_size + 4.0f * raylib_logical_scale);
                float badge_width      = badge_text_width + badge_padding_x * 2.0f;

                if (cursor_x + badge_width <= left_limit_x) {
                    Rectangle badge_rectangle = {
                        .x      = cursor_x,
                        .y      = bar_y + (bar_height - badge_height) * 0.5f,
                        .width  = badge_width,
                        .height = badge_height,
                    };

                    Color badge_fill   = raylib_color_shift_brightness(bar_style.background, normal_is_dark ? 14 : -10, 255);
                    Color badge_border = raylib_color_blend(bar_style.background, bar_style.foreground, 0.30f, 255);
                    float badge_text_y = raylib_centered_text_y(badge_rectangle.y, badge_rectangle.height, false);

                    raylib_draw_rounded_box_with_border(badge_rectangle, badge_height * 0.5f, stroke_thickness, badge_fill, badge_border);
                    raylib_draw_utf8_text(badge_text, badge_rectangle.x + badge_padding_x, badge_text_y, false, bar_foreground);
                }
            }

            EndScissorMode();
        }
    }

    if (base_surface_dirty) {
        for (int y = 0; y < height; y++) {
            int pixel_y = y * raylib_cell_height;
            int x       = 0;

            while (x < width) {
                Theme_Rgb_Color run_color = resolved_cells[y * width + x].background;
                int run_start             = x;

                x += 1;

                while (x < width && raylib_rgb_colors_equal(resolved_cells[y * width + x].background, run_color)) {
                    x += 1;
                }

                if (!raylib_rgb_colors_equal(run_color, normal_style.background)) {
                    DrawRectangle(run_start * raylib_cell_width, pixel_y, (x - run_start) * raylib_cell_width, raylib_cell_height, raylib_color_from_theme_rgb(run_color, 255));
                }
            }
        }

        for (int y = 0; y < height; y++) {
            int pixel_y = y * raylib_cell_height;

            for (int x = 0; x < width; x++) {
                Raylib_Cell *cell = &surface.cells[y * width + x];

                if (cell->codepoint <= ' ') continue;

                Theme_Resolved_Style resolved = resolved_cells[y * width + x];
                Color foreground_color        = raylib_color_from_theme_rgb(resolved.foreground, 255);
                int pixel_x                   = x * raylib_cell_width;

                raylib_draw_cell_glyphs(cell, pixel_x, (float)pixel_y, resolved.bold, foreground_color);
            }
        }
    }

    Color editor_track_color = raylib_color_shift_brightness(normal_style.background, normal_is_dark ? 14 : -14, 255);

    for (int scrollbar_index = 0; scrollbar_index < scrollbar_count; scrollbar_index++) {
        Raylib_Scrollbar_Draw *scrollbar = &scrollbars[scrollbar_index];

        if (scrollbar->in_dialog) continue;

        Rectangle hit_rectangle = raylib_scrollbar_hit_rectangle(scrollbar->track_x, scrollbar->track_y, scrollbar->track_height, false, width);
        bool scrollbar_hovered  = cursor_on_screen && !has_dialog_panel && CheckCollisionPointRec(mouse_position, hit_rectangle);

        raylib_draw_scrollbar(theme, scrollbar, scrollbar_hovered, normal_is_dark, width, editor_track_color);
    }

    if (has_dialog_panel) {
        Theme_Resolved_Style dialog_background_style = theme_resolve_style_rgb(theme, RENDER_STYLE_DIALOG_BACKGROUND, false, RENDER_STYLE_NORMAL, false);
        Theme_Resolved_Style dialog_border_style     = theme_resolve_style_rgb(theme, RENDER_STYLE_DIALOG_BORDER, false, RENDER_STYLE_NORMAL, false);
        Theme_Resolved_Style dialog_title_style      = theme_resolve_style_rgb(theme, RENDER_STYLE_DIALOG_TITLE, false, RENDER_STYLE_NORMAL, false);
        Theme_Resolved_Style dialog_selected_style   = theme_resolve_style_rgb(theme, RENDER_STYLE_DIALOG_SELECTED, false, RENDER_STYLE_NORMAL, false);
        Theme_Resolved_Style dialog_muted_style      = theme_resolve_style_rgb(theme, RENDER_STYLE_DIALOG_MUTED, false, RENDER_STYLE_NORMAL, false);

        Theme_Rgb_Color dialog_surface_rgb = dialog_background_style.background;
        bool is_dark                       = raylib_color_is_dark(dialog_surface_rgb);

        if (raylib_rgb_colors_equal(dialog_surface_rgb, normal_style.background)) {
            int delta = is_dark ? 12 : -8;

            dialog_surface_rgb.red   = (u8)MIN(255, MAX(0, (int)dialog_surface_rgb.red + delta));
            dialog_surface_rgb.green = (u8)MIN(255, MAX(0, (int)dialog_surface_rgb.green + delta));
            dialog_surface_rgb.blue  = (u8)MIN(255, MAX(0, (int)dialog_surface_rgb.blue + delta));
        }

        Color card_color         = raylib_color_from_theme_rgb(dialog_surface_rgb, 255);
        Color header_color       = raylib_color_shift_brightness(dialog_surface_rgb, is_dark ? 8 : -6, 255);
        Color footer_color       = raylib_color_shift_brightness(dialog_surface_rgb, is_dark ? -6 : -4, 255);
        Color input_fill_color   = raylib_color_shift_brightness(dialog_surface_rgb, is_dark ? -11 : -10, 255);
        Color border_color       = raylib_color_blend(dialog_surface_rgb, dialog_border_style.foreground, 0.35f, 255);
        Color separator_color    = raylib_color_blend(dialog_surface_rgb, dialog_border_style.foreground, 0.20f, 255);
        Color accent_color       = raylib_color_from_theme_rgb(dialog_title_style.foreground, 255);
        Color focus_border_color = raylib_color_blend(dialog_surface_rgb, dialog_title_style.foreground, 0.72f, 255);
        Color hover_row_color    = raylib_color_blend(dialog_surface_rgb, dialog_selected_style.background, 0.38f, 255);
        Color badge_fill_color   = raylib_color_shift_brightness(dialog_surface_rgb, is_dark ? 16 : -12, 255);
        Color badge_border_color = raylib_color_blend(dialog_surface_rgb, dialog_border_style.foreground, 0.25f, 255);

        desired_cursor = MOUSE_CURSOR_DEFAULT;

        if (dialog_panel.dim_backdrop) {
            u8 backdrop_alpha = is_dark ? 118 : 64;
            DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color) { 0, 0, 0, backdrop_alpha });
        }

        Rectangle panel_rectangle = {
            .x      = (float)(dialog_panel.x * raylib_cell_width),
            .y      = (float)(dialog_panel.y * raylib_cell_height),
            .width  = (float)(dialog_panel.width * raylib_cell_width),
            .height = (float)(dialog_panel.height * raylib_cell_height),
        };

        float header_height = 0.0f;
        float input_gap     = 0.0f;
        float input_height  = 0.0f;

        raylib_compute_dialog_layout_metrics(&header_height, &input_gap, &input_height);

        float card_radius    = 10.0f * raylib_logical_scale;
        float card_roundness = raylib_roundness_for_radius(panel_rectangle, card_radius);

        raylib_draw_soft_drop_shadow(panel_rectangle, card_radius);
        DrawRectangleRounded(panel_rectangle, card_roundness, 24, border_color);

        Rectangle inner_panel_rectangle = {
            .x      = panel_rectangle.x + stroke_thickness,
            .y      = panel_rectangle.y + stroke_thickness,
            .width  = MAX(4.0f, panel_rectangle.width - stroke_thickness * 2.0f),
            .height = MAX(4.0f, panel_rectangle.height - stroke_thickness * 2.0f),
        };

        float inner_card_radius    = MAX(0.0f, card_radius - stroke_thickness);
        float inner_card_roundness = raylib_roundness_for_radius(inner_panel_rectangle, inner_card_radius);

        DrawRectangleRounded(inner_panel_rectangle, inner_card_roundness, 24, card_color);

        BeginScissorMode((int)inner_panel_rectangle.x, (int)inner_panel_rectangle.y, (int)inner_panel_rectangle.width, (int)MAX(1.0f, header_height - stroke_thickness));
        DrawRectangleRounded(inner_panel_rectangle, inner_card_roundness, 24, header_color);
        EndScissorMode();

        bool has_visible_footer = (dialog_panel.has_footer && dialog_panel.height >= 5);
        float footer_top_y      = (float)((dialog_panel.y + dialog_panel.height - 3) * raylib_cell_height) + ((dialog_button_count > 0) ? 0.0f : ((float)raylib_cell_height * 0.5f));
        float footer_bottom_y   = inner_panel_rectangle.y + inner_panel_rectangle.height;
        bool center_footer_row  = (has_visible_footer && dialog_button_count == 0);

        if (has_visible_footer) {
            int footer_scissor_top_y = (int)roundf(footer_top_y);
            int footer_height        = (int)roundf(footer_bottom_y) - footer_scissor_top_y;

            if (footer_height > 0) {
                BeginScissorMode((int)inner_panel_rectangle.x, footer_scissor_top_y, (int)inner_panel_rectangle.width, footer_height);
                DrawRectangleRounded(inner_panel_rectangle, inner_card_roundness, 24, footer_color);
                EndScissorMode();
            }
        }

        if (input_field_count == 0) {
            float header_line_y = panel_rectangle.y + header_height;
            DrawLineEx((Vector2) { inner_panel_rectangle.x, header_line_y }, (Vector2) { inner_panel_rectangle.x + inner_panel_rectangle.width, header_line_y }, stroke_thickness, separator_color);
        }

        if (is_dark) {
            float highlight_y = inner_panel_rectangle.y + 0.5f;
            DrawLineEx((Vector2) { inner_panel_rectangle.x + inner_card_radius, highlight_y }, (Vector2) { inner_panel_rectangle.x + inner_panel_rectangle.width - inner_card_radius, highlight_y }, stroke_thickness, (Color) { 255, 255, 255, 18 });
        }

        float inner_header_top    = inner_panel_rectangle.y;
        float inner_header_height = MAX(1.0f, header_height - stroke_thickness);
        float title_text_y        = raylib_centered_text_y(inner_header_top, inner_header_height, true);
        float title_x             = panel_rectangle.x + 1.5f * (float)raylib_cell_width;
        float badge_right_limit   = panel_rectangle.x + panel_rectangle.width - 1.5f * (float)raylib_cell_width;
        float badge_left_edge     = badge_right_limit;

        if (dialog_panel.badge.count > 0 && dialog_panel.width >= 8) {
            float badge_text_width = raylib_measure_utf8_text_width(dialog_panel.badge, false);
            float badge_padding_x  = 10.0f * raylib_logical_scale;
            float badge_height     = roundf(MIN(inner_header_height - 10.0f * raylib_logical_scale, (float)raylib_font_size + 8.0f * raylib_logical_scale));
            float badge_width      = badge_text_width + badge_padding_x * 2.0f;
            float badge_x          = badge_right_limit - badge_width;
            float title_width      = raylib_measure_utf8_text_width(dialog_panel.title, true);

            if (badge_x > title_x + title_width + 12.0f * raylib_logical_scale) {
                Rectangle badge_rectangle = {
                    .x      = badge_x,
                    .y      = roundf(inner_header_top + (inner_header_height - badge_height) * 0.5f),
                    .width  = badge_width,
                    .height = badge_height,
                };

                raylib_draw_rounded_box_with_border(badge_rectangle, badge_height * 0.5f, stroke_thickness, badge_fill_color, badge_border_color);

                Color badge_text_color = raylib_color_from_theme_rgb(dialog_muted_style.foreground, 255);
                float badge_text_y     = raylib_centered_text_y(badge_rectangle.y, badge_rectangle.height, false);

                raylib_draw_utf8_text(dialog_panel.badge, badge_x + badge_padding_x, badge_text_y, false, badge_text_color);

                badge_left_edge = badge_x - 8.0f * raylib_logical_scale;
            }
        }

        if (dialog_panel.title.count > 0 && dialog_panel.width >= 6) {
            int clip_title_width = MAX(0, (int)floorf(badge_left_edge - title_x));

            if (clip_title_width > 0) {
                BeginScissorMode((int)title_x, (int)panel_rectangle.y, clip_title_width, (int)header_height);
                raylib_draw_utf8_text(dialog_panel.title, title_x, title_text_y, true, accent_color);
                EndScissorMode();
            }
        }

        for (int s = 0; s < separator_count; s++) {
            Raylib_Dialog_Separator *separator = &separators[s];
            bool is_footer_separator           = (has_visible_footer && separator->y == dialog_panel.y + dialog_panel.height - 3);
            float line_y                       = is_footer_separator
                ? footer_top_y
                : ((float)((separator->y + 1) * raylib_cell_height) - roundf(0.26f * (float)raylib_cell_height));
            float line_start_x                 = inner_panel_rectangle.x;
            float line_end_x                   = inner_panel_rectangle.x + inner_panel_rectangle.width;

            DrawLineEx((Vector2) { line_start_x, line_y }, (Vector2) { line_end_x, line_y }, stroke_thickness, separator_color);
        }

        for (int field_index = 0; field_index < input_field_count; field_index++) {
            Raylib_Dialog_Input_Field *field = &input_fields[field_index];
            Rectangle input_rectangle        = raylib_compute_dialog_input_rectangle(&dialog_panel, field, field_index, header_height, input_gap, input_height);
            float border_width               = field->active ? MAX(2.0f, roundf(1.5f * raylib_logical_scale)) : stroke_thickness;
            Color input_border               = field->active ? focus_border_color : border_color;

            raylib_draw_rounded_box_with_border(input_rectangle, 7.0f * raylib_logical_scale, border_width, input_fill_color, input_border);

            if (cursor_on_screen && !dialog_scrollbar_dragging && CheckCollisionPointRec(mouse_position, input_rectangle)) {
                desired_cursor = MOUSE_CURSOR_IBEAM;
            }
        }

        int panel_cells = dialog_panel.surface.width * dialog_panel.surface.height;
        Theme_Resolved_Style *panel_resolved = raylib_persistent_panel_resolved;

        for (int i = 0; i < panel_cells; i++) {
            Raylib_Cell *cell = &dialog_panel.surface.cells[i];
            panel_resolved[i] = theme_resolve_style_rgb(theme, cell->style, cell->has_background_style, cell->background_style, cell->line_highlighted);
        }

        for (int y = 0; y < dialog_panel.surface.height; y++) {
            float row_pixel_y = raylib_dialog_row_pixel_y(&dialog_panel, y, input_fields, input_field_count, header_height, input_gap, input_height, footer_top_y, footer_bottom_y, center_footer_row);
            int pixel_y       = (int)roundf(row_pixel_y);
            int x             = 0;

            while (x < dialog_panel.surface.width) {
                Theme_Rgb_Color run_color = panel_resolved[y * dialog_panel.surface.width + x].background;
                int run_start             = x;

                x += 1;

                while (x < dialog_panel.surface.width && raylib_rgb_colors_equal(panel_resolved[y * dialog_panel.surface.width + x].background, run_color)) {
                    x += 1;
                }

                if (!raylib_rgb_colors_equal(run_color, dialog_background_style.background)) {
                    DrawRectangle((dialog_panel.x + run_start) * raylib_cell_width, pixel_y, (x - run_start) * raylib_cell_width, raylib_cell_height, raylib_color_from_theme_rgb(run_color, 255));
                }
            }
        }

        for (int y = 0; y < dialog_panel.surface.height; y++) {
            float row_pixel_y = raylib_dialog_row_pixel_y(&dialog_panel, y, input_fields, input_field_count, header_height, input_gap, input_height, footer_top_y, footer_bottom_y, center_footer_row);

            for (int x = 0; x < dialog_panel.surface.width; x++) {
                Raylib_Cell *cell = &dialog_panel.surface.cells[y * dialog_panel.surface.width + x];

                if (cell->codepoint <= ' ') continue;

                Theme_Resolved_Style resolved = panel_resolved[y * dialog_panel.surface.width + x];
                Color foreground_color        = raylib_color_from_theme_rgb(resolved.foreground, 255);
                int pixel_x                   = (dialog_panel.x + x) * raylib_cell_width;

                raylib_draw_cell_glyphs(cell, pixel_x, row_pixel_y, resolved.bold, foreground_color);
            }
        }

        bool hovering_any_scrollbar = false;

        for (int scrollbar_index = 0; scrollbar_index < scrollbar_count; scrollbar_index++) {
            Raylib_Scrollbar_Draw *scrollbar = &scrollbars[scrollbar_index];

            if (!scrollbar->in_dialog) continue;

            Rectangle hit_rectangle = raylib_scrollbar_hit_rectangle(scrollbar->track_x, scrollbar->track_y, scrollbar->track_height, true, width);

            if (scrollbar->active || (cursor_on_screen && CheckCollisionPointRec(mouse_position, hit_rectangle))) {
                hovering_any_scrollbar = true;
            }
        }

        for (int region_index = 0; region_index < scroll_region_count; region_index++) {
            Raylib_Scroll_Region *region = &scroll_regions[region_index];

            if (!region->in_dialog) continue;

            int region_width             = region->surface.width;
            int region_height            = region->surface.height;
            int region_cells             = region_width * region_height;

            Theme_Resolved_Style *region_resolved = raylib_ensure_persistent_region_resolved_buffer(region_cells);

            for (int i = 0; i < region_cells; i++) {
                Raylib_Cell *cell  = &region->surface.cells[i];
                region_resolved[i] = theme_resolve_style_rgb(theme, cell->style, cell->has_background_style, cell->background_style, cell->line_highlighted);
            }

            Theme_Rgb_Color region_background = theme_resolve_style_rgb(theme, region->background_style, false, RENDER_STYLE_NORMAL, false).background;
            int clip_pixel_x                  = region->clip_x * raylib_cell_width;
            int clip_pixel_y                  = region->clip_y * raylib_cell_height;
            int clip_pixel_width              = region->clip_width * raylib_cell_width;
            int clip_pixel_height             = region->clip_height * raylib_cell_height;
            int pixel_shift_y                 = (int)roundf(region->sub_row_offset * (float)raylib_cell_height);

            Rectangle clip_rectangle = {
                .x      = (float)clip_pixel_x,
                .y      = (float)clip_pixel_y,
                .width  = (float)clip_pixel_width,
                .height = (float)clip_pixel_height,
            };

            int hovered_local_row = -1;

            if (cursor_on_screen && !dialog_scrollbar_dragging && !hovering_any_scrollbar && CheckCollisionPointRec(mouse_position, clip_rectangle)) {
                float local_pixel_y = mouse_position.y - (float)clip_pixel_y + (float)pixel_shift_y;
                hovered_local_row   = (int)floorf(local_pixel_y / (float)raylib_cell_height);
            }

            BeginScissorMode(clip_pixel_x, clip_pixel_y, clip_pixel_width, clip_pixel_height);

            float pill_inset_x = 6.0f * raylib_logical_scale;
            float pill_width   = MAX(8.0f, (float)clip_pixel_width - pill_inset_x * 2.0f);
            float pill_height  = MAX(8.0f, (float)raylib_cell_height - 2.0f);
            float pill_radius  = 6.0f * raylib_logical_scale;

            for (int y = 0; y < region_height; y++) {
                int row_pixel_y = clip_pixel_y + y * raylib_cell_height - pixel_shift_y;

                Rectangle pill_rectangle = {
                    .x      = (float)clip_pixel_x + pill_inset_x,
                    .y      = (float)row_pixel_y + 1.0f,
                    .width  = pill_width,
                    .height = pill_height,
                };

                float pill_roundness = raylib_roundness_for_radius(pill_rectangle, pill_radius);

                if (region->selected_rows[y]) {
                    Color selected_fill = raylib_color_from_theme_rgb(dialog_selected_style.background, 255);

                    DrawRectangleRounded(pill_rectangle, pill_roundness, 16, selected_fill);

                    float accent_inset_y = roundf(3.0f * raylib_logical_scale);

                    Rectangle accent_bar = {
                        .x      = pill_rectangle.x + 1.0f,
                        .y      = pill_rectangle.y + accent_inset_y,
                        .width  = MAX(3.0f, 3.0f * raylib_logical_scale),
                        .height = MAX(4.0f, pill_rectangle.height - accent_inset_y * 2.0f),
                    };

                    DrawRectangleRounded(accent_bar, 1.0f, 8, accent_color);

                    if (y == hovered_local_row) {
                        desired_cursor = MOUSE_CURSOR_POINTING_HAND;
                    }
                } else if (y == hovered_local_row) {
                    bool has_row_content = false;

                    for (int x = 0; x < region_width; x++) {
                        if (region->surface.cells[y * region_width + x].codepoint > ' ') {
                            has_row_content = true;
                            break;
                        }
                    }

                    if (has_row_content) {
                        DrawRectangleRounded(pill_rectangle, pill_roundness, 16, hover_row_color);
                        desired_cursor = MOUSE_CURSOR_POINTING_HAND;
                    }
                }
            }

            for (int y = 0; y < region_height; y++) {
                int row_pixel_y = clip_pixel_y + y * raylib_cell_height - pixel_shift_y;
                int x           = 0;

                while (x < region_width) {
                    Theme_Rgb_Color run_color = region_resolved[y * region_width + x].background;
                    int run_start             = x;

                    x += 1;

                    while (x < region_width && raylib_rgb_colors_equal(region_resolved[y * region_width + x].background, run_color)) {
                        x += 1;
                    }

                    if (!raylib_rgb_colors_equal(run_color, region_background) && !raylib_rgb_colors_equal(run_color, dialog_selected_style.background)) {
                        DrawRectangle(clip_pixel_x + run_start * raylib_cell_width, row_pixel_y, (x - run_start) * raylib_cell_width, raylib_cell_height, raylib_color_from_theme_rgb(run_color, 255));
                    }
                }
            }

            for (int y = 0; y < region_height; y++) {
                int row_pixel_y = clip_pixel_y + y * raylib_cell_height - pixel_shift_y;

                for (int x = 0; x < region_width; x++) {
                    Raylib_Cell *cell = &region->surface.cells[y * region_width + x];

                    if (cell->codepoint <= ' ') continue;
                    if (x == 1 && region->selected_rows[y] && cell->codepoint == 0x25B8) continue;

                    Theme_Resolved_Style resolved = region_resolved[y * region_width + x];
                    Color foreground_color        = raylib_color_from_theme_rgb(resolved.foreground, 255);
                    int pixel_x                   = clip_pixel_x + x * raylib_cell_width;

                    raylib_draw_cell_glyphs(cell, pixel_x, (float)row_pixel_y, resolved.bold, foreground_color);
                }
            }

            for (int control_index = 0; control_index < setting_control_count; control_index++) {
                Raylib_Setting_Control *control = &setting_controls[control_index];

                if (control->region_index != region_index) continue;

                int row_pixel_y       = clip_pixel_y + control->local_y * raylib_cell_height - pixel_shift_y;
                float control_right_x = (float)(clip_pixel_x + (control->local_x + control->width) * raylib_cell_width);

                if (control->is_boolean) {
                    float checkbox_size   = MIN(roundf(18.0f * raylib_logical_scale), MAX(12.0f, (float)raylib_cell_height - 4.0f));
                    float checkbox_x      = raylib_snap_to_framebuffer_pixel(control_right_x - checkbox_size);
                    float checkbox_y      = raylib_snap_to_framebuffer_pixel((float)row_pixel_y + ((float)raylib_cell_height - checkbox_size) * 0.5f);
                    float checkbox_radius = 4.0f * raylib_logical_scale;

                    Rectangle checkbox_rectangle = {
                        .x      = checkbox_x,
                        .y      = checkbox_y,
                        .width  = checkbox_size,
                        .height = checkbox_size,
                    };

                    if (control->boolean_value) {
                        DrawRectangleRounded(checkbox_rectangle, raylib_roundness_for_radius(checkbox_rectangle, checkbox_radius), 16, accent_color);

                        Color checkmark_color = raylib_color_is_dark(dialog_title_style.foreground)
                            ? (Color) { 255, 255, 255, 255 }
                            : (is_dark ? raylib_color_from_theme_rgb(dialog_surface_rgb, 255) : (Color) { 24, 24, 28, 255 });

                        float checkmark_thickness = MAX(2.0f, roundf(2.0f * raylib_logical_scale));
                        Vector2 start_point       = { checkbox_x + checkbox_size * 0.24f, checkbox_y + checkbox_size * 0.53f };
                        Vector2 middle_point      = { checkbox_x + checkbox_size * 0.43f, checkbox_y + checkbox_size * 0.72f };
                        Vector2 end_point         = { checkbox_x + checkbox_size * 0.77f, checkbox_y + checkbox_size * 0.30f };

                        DrawLineEx(start_point, middle_point, checkmark_thickness, checkmark_color);
                        DrawLineEx(middle_point, end_point, checkmark_thickness, checkmark_color);
                        DrawCircleV(start_point, checkmark_thickness * 0.5f, checkmark_color);
                        DrawCircleV(middle_point, checkmark_thickness * 0.5f, checkmark_color);
                        DrawCircleV(end_point, checkmark_thickness * 0.5f, checkmark_color);
                    } else {
                        Color checkbox_border = control->selected ? accent_color : border_color;

                        raylib_draw_rounded_box_with_border(checkbox_rectangle, checkbox_radius, stroke_thickness, input_fill_color, checkbox_border);
                    }
                } else {
                    float pill_control_width  = MAX((float)(control->width * raylib_cell_width), 40.0f * raylib_logical_scale);
                    float pill_control_height = MAX(12.0f, (float)raylib_cell_height - 4.0f * raylib_logical_scale);
                    float pill_control_x      = control_right_x - pill_control_width;
                    float pill_control_y      = (float)row_pixel_y + ((float)raylib_cell_height - pill_control_height) * 0.5f;

                    Rectangle control_rectangle = {
                        .x      = pill_control_x,
                        .y      = pill_control_y,
                        .width  = pill_control_width,
                        .height = pill_control_height,
                    };

                    Color control_fill   = control->selected ? raylib_color_shift_brightness(dialog_surface_rgb, is_dark ? 22 : -18, 255) : input_fill_color;
                    Color control_border = control->selected ? accent_color : border_color;

                    raylib_draw_rounded_box_with_border(control_rectangle, 5.0f * raylib_logical_scale, stroke_thickness, control_fill, control_border);

                    Color chevron_color   = control->selected ? accent_color : raylib_color_from_theme_rgb(dialog_muted_style.foreground, 255);
                    float chevron_center_y = pill_control_y + pill_control_height * 0.5f;
                    float chevron_inset_x  = 9.0f * raylib_logical_scale;

                    raylib_draw_chevron(pill_control_x + chevron_inset_x, chevron_center_y, 2.5f * raylib_logical_scale, 3.5f * raylib_logical_scale, false, stroke_thickness, chevron_color);
                    raylib_draw_chevron(pill_control_x + pill_control_width - chevron_inset_x, chevron_center_y, 2.5f * raylib_logical_scale, 3.5f * raylib_logical_scale, true, stroke_thickness, chevron_color);

                    Theme_Rgb_Color value_text_rgb   = control->selected ? dialog_selected_style.foreground : dialog_background_style.foreground;
                    Theme_Rgb_Color control_fill_rgb = { control_fill.r, control_fill.g, control_fill.b };
                    bool fill_is_dark                = raylib_color_is_dark(control_fill_rgb);

                    if (raylib_color_is_dark(value_text_rgb) == fill_is_dark) {
                        value_text_rgb = dialog_background_style.foreground;

                        if (raylib_color_is_dark(value_text_rgb) == fill_is_dark) {
                            value_text_rgb = fill_is_dark ? (Theme_Rgb_Color) { 245, 247, 250 } : (Theme_Rgb_Color) { 24, 24, 28 };
                        }
                    }

                    Color value_text_color = raylib_color_from_theme_rgb(value_text_rgb, 255);
                    float value_text_width = raylib_measure_utf8_text_width(control->plain_value, false);
                    float value_text_x     = pill_control_x + (pill_control_width - value_text_width) * 0.5f;
                    float value_text_y     = raylib_centered_text_y(control_rectangle.y, control_rectangle.height, false);

                    raylib_draw_utf8_text(control->plain_value, value_text_x, value_text_y, false, value_text_color);
                }
            }

            EndScissorMode();
        }

        for (int button_index = 0; button_index < dialog_button_count; button_index++) {
            Raylib_Dialog_Button *button = &dialog_buttons[button_index];
            float vertical_padding       = roundf(2.0f * raylib_logical_scale);

            Rectangle button_rectangle = {
                .x      = (float)(button->x * raylib_cell_width),
                .y      = (float)(button->y * raylib_cell_height) - vertical_padding,
                .width  = (float)(button->width * raylib_cell_width),
                .height = (float)raylib_cell_height + vertical_padding * 2.0f,
            };

            bool button_hovered = cursor_on_screen && !dialog_scrollbar_dragging && CheckCollisionPointRec(mouse_position, button_rectangle);

            if (button_hovered) {
                desired_cursor = MOUSE_CURSOR_POINTING_HAND;
            }

            Color button_fill   = button->active ? raylib_color_from_theme_rgb(dialog_selected_style.background, 255) : (button_hovered ? hover_row_color : raylib_color_shift_brightness(dialog_surface_rgb, is_dark ? 14 : -10, 255));
            Color button_border = button->active ? accent_color : border_color;
            Color button_text   = button->active ? raylib_color_from_theme_rgb(dialog_selected_style.foreground, 255) : raylib_color_from_theme_rgb(dialog_background_style.foreground, 255);

            raylib_draw_rounded_box_with_border(button_rectangle, 6.0f * raylib_logical_scale, stroke_thickness, button_fill, button_border);

            float label_width = raylib_measure_utf8_text_width(button->label, button->active);
            float label_x     = button_rectangle.x + (button_rectangle.width - label_width) * 0.5f;
            float label_y     = raylib_centered_text_y(button_rectangle.y, button_rectangle.height, button->active);

            raylib_draw_utf8_text(button->label, label_x, label_y, button->active, button_text);
        }

        for (int scrollbar_index = 0; scrollbar_index < scrollbar_count; scrollbar_index++) {
            Raylib_Scrollbar_Draw *scrollbar = &scrollbars[scrollbar_index];

            if (!scrollbar->in_dialog) continue;

            Rectangle hit_rectangle = raylib_scrollbar_hit_rectangle(scrollbar->track_x, scrollbar->track_y, scrollbar->track_height, true, width);
            bool scrollbar_hovered  = cursor_on_screen && CheckCollisionPointRec(mouse_position, hit_rectangle);

            raylib_draw_scrollbar(theme, scrollbar, scrollbar_hovered, is_dark, width, (Color) { border_color.r, border_color.g, border_color.b, 115 });
        }

        if (surface.cursor_visible && surface.cursor_x >= 0 && surface.cursor_x < width && surface.cursor_y >= 0 && surface.cursor_y < height) {
            int cursor_local_x                     = surface.cursor_x - dialog_panel.x;
            int cursor_local_y                     = surface.cursor_y - dialog_panel.y;
            int cursor_pixel_x                     = surface.cursor_x * raylib_cell_width;
            float cursor_pixel_y                   = raylib_dialog_row_pixel_y(&dialog_panel, cursor_local_y, input_fields, input_field_count, header_height, input_gap, input_height, footer_top_y, footer_bottom_y, center_footer_row);
            Raylib_Cell fallback_cursor_cell       = { .codepoint = ' ' };
            const Raylib_Cell *cursor_cell_pointer = &fallback_cursor_cell;
            int cursor_width_cells                 = 1;
            Theme_Resolved_Style cursor_cell_style = dialog_background_style;

            if (cursor_local_x >= 0 && cursor_local_x < dialog_panel.surface.width && cursor_local_y >= 0 && cursor_local_y < dialog_panel.surface.height) {
                int panel_cell_index = cursor_local_y * dialog_panel.surface.width + cursor_local_x;
                cursor_cell_pointer  = &dialog_panel.surface.cells[panel_cell_index];
                cursor_cell_style    = panel_resolved[panel_cell_index];

                if (cursor_local_x + 1 < dialog_panel.surface.width && dialog_panel.surface.cells[panel_cell_index + 1].codepoint == RAYLIB_WIDE_CONTINUATION_CODEPOINT) {
                    cursor_width_cells = 2;
                }
            }

            raylib_draw_cursor_block(theme, cursor_cell_pointer, cursor_cell_style, cursor_pixel_x, cursor_pixel_y, cursor_width_cells);
        }

        raylib_set_mouse_cursor(desired_cursor);
    } else {
        if (!normal_cursor_drawn && surface.cursor_visible && surface.cursor_x >= 0 && surface.cursor_x < width && surface.cursor_y >= 0 && surface.cursor_y < height) {
            int cursor_cell_index                  = surface.cursor_y * width + surface.cursor_x;
            const Raylib_Cell *cursor_cell         = &surface.cells[cursor_cell_index];
            Theme_Resolved_Style cursor_cell_style = base_surface_dirty ? resolved_cells[cursor_cell_index] : normal_style;
            int cursor_pixel_x                     = surface.cursor_x * raylib_cell_width;
            int cursor_pixel_y                     = surface.cursor_y * raylib_cell_height;
            int cursor_width_cells                 = (surface.cursor_x + 1 < width && surface.cells[cursor_cell_index + 1].codepoint == RAYLIB_WIDE_CONTINUATION_CODEPOINT) ? 2 : 1;

            raylib_draw_cursor_block(theme, cursor_cell, cursor_cell_style, cursor_pixel_x, (float)cursor_pixel_y, cursor_width_cells);
        }

        raylib_set_mouse_cursor((editor_mode == MODE_NORMAL) ? raylib_compute_normal_mode_cursor(mouse_position) : MOUSE_CURSOR_DEFAULT);
    }

    EndDrawing();

    raylib_finish_pending_font_reload();
}

bool raylib_renderer_set_clipboard(String text) {
    if (!IsWindowReady()) return false;

    char *cstring = to_cstring_with_allocator(text, temporary_allocator);

    SetClipboardText(cstring);

    return true;
}

bool raylib_renderer_get_clipboard(Allocator allocator, String *output_text) {
    if (!IsWindowReady() || !output_text) return false;

    const char *clipboard_cstring = GetClipboardText();

    if (!clipboard_cstring || clipboard_cstring[0] == '\0') {
        return false;
    }

    *output_text = string_from_cstring_with_allocator((char *)clipboard_cstring, allocator);

    return true;
}

bool raylib_renderer_get_dialog_input_row_bounds(int panel_start_y, int field_index, float32 *output_minimum_y, float32 *output_maximum_y) {
    if (raylib_cell_height <= 0 || field_index < 0) return false;

    float header_height = 0.0f;
    float input_gap     = 0.0f;
    float input_height  = 0.0f;

    raylib_compute_dialog_layout_metrics(&header_height, &input_gap, &input_height);

    float top_pixel_y = (float)(panel_start_y * raylib_cell_height) + header_height + input_gap + (float)field_index * (input_height + input_gap);

    if (output_minimum_y != NULL) {
        *output_minimum_y = (float32)(top_pixel_y / (float)raylib_cell_height);
    }

    if (output_maximum_y != NULL) {
        *output_maximum_y = (float32)((top_pixel_y + input_height) / (float)raylib_cell_height);
    }

    return true;
}

const Renderer raylib_renderer = {
    .name                        = "raylib",
    .label                       = "Raylib",
    .supports_smooth_scroll      = true,
    .supports_font_size          = true,
    .uses_graphical_widgets      = true,
    .shows_editor_scrollbars     = true,
    .initialize                  = raylib_renderer_initialize,
    .shutdown                    = raylib_renderer_shutdown,
    .get_viewport_size           = raylib_renderer_get_viewport_size,
    .poll_event                  = raylib_renderer_poll_event,
    .has_pending_events          = raylib_renderer_has_pending_events,
    .present                     = raylib_renderer_present,
    .set_clipboard               = raylib_renderer_set_clipboard,
    .get_clipboard               = raylib_renderer_get_clipboard,
    .get_dialog_input_row_bounds = raylib_renderer_get_dialog_input_row_bounds,
};
